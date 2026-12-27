"""Authenticated real TCP -> gateway -> actual CAN application firmware.

All firmware handlers, discovery, topology, loader, VM and GPIO are real source.
Hardware/time/temperature/CAN arbitration are the established process boundary;
this is not radio, sensor conversion or native MCU timing evidence.
"""

import argparse
import heapq
import importlib
import importlib.util
import json
from pathlib import Path
import sys


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "proto-dir", "cli-dir", "peer-dir", "program-a", "program-b", "topology"):
        parser.add_argument("--" + key, required=True)
    parser.add_argument("--ble", action="store_true")
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir, str(Path(__file__).parent)]
    cli = importlib.import_module("flow_cli")
    proto = importlib.import_module("flow_pb2")
    peer = importlib.import_module("test_network_peer")
    radio = importlib.import_module("radio_network")
    spec = importlib.util.spec_from_file_location(
        "firmware_network_fixture",
        Path(__file__).parents[1] / "firmware_update" / "test_network.py",
    )
    fw = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fw)
    topology = cli.normalize_topology(json.loads(Path(args.topology).read_text()))
    remap = {topology["boards"][0]["unique_id"]: 100, topology["boards"][1]["unique_id"]: 200}
    for board in topology["boards"]:
        board["unique_id"] = remap[board["unique_id"]]
    for device in topology["devices"]:
        device["board"] = remap[device["board"]]
    for shared in topology["shared"]:
        shared["owner_board"] = remap[shared["owner_board"]]
        shared["subscribers"] = [remap[uid] for uid in shared["subscribers"]]
    network = radio.create_network(
        fw.Network, args.binary, peer.Board, transport="ble" if args.ble else "tcp"
    )
    notifications = []
    try:

        def open_client(board=0):
            client = network.open_radio(cli, proto, board=board, notify=notifications.append)
            assert client.hello().unique_id == (board or 100)
            return client

        client = open_client()
        old_session = client.auth.session
        client.apply_topology(topology)
        client = open_client(200)
        assert client.auth.session != old_session
        client.apply_topology(topology)
        client = open_client()
        client.load(args.program_a)
        client.request("start", timeout=12)
        client = open_client(200)
        client.load(args.program_b)
        client.request("start", timeout=12)
        client.request("subscribe", network=0x200, max_rate_hz=10, threshold=float("nan"))
        network.run_until(
            lambda: network.boards[1].state["temperature_quality"] == 0
            and peer.real(network.boards[1].state["temperature"]) == 23.5
            and network.boards[1].state["mode"] == 1,
            3000000,
            client,
        )
        target = network.boards[1]
        assert not peer.led_on(target)
        observed = []
        for temperature, expected in (
            (32.0, True),
            (28.0, False),
            (31.0, True),
            (-5.0, False),
            (29.0, True),
        ):
            network.command(network.a, f"TEMP {int(temperature*256)&65535}")
            network.run_until(
                lambda: network.a.state["temperature_quality"] == 0
                and peer.real(network.a.state["temperature"]) == temperature,
                600000,
                client,
            )
            network.run_until(
                lambda: peer.real(target.state["temperature"]) == temperature
                and target.state["temperature_quality"] == 0
                and target.state["mode"] == 1
                and peer.led_on(target) == expected
                and target.state["led"] == int(expected),
                50000,
                client,
            )
            assert target.state["gates"] == 0
            assert client.status()["running"], "remote VM stopped during radio/CAN requests"

            # GPIO propagation is faster than a 10 Hz subscription. Await the
            # actual signed notification while this input is still applied;
            # rapidly advancing all inputs can legitimately skip their samples.
            def notified_temperature():
                client.receive()
                return any(
                    message.target_board == 200
                    and message.WhichOneof("body") == "values"
                    and any(
                        value.network == 0x200 and value.real_value == temperature
                        for value in message.values.items
                    )
                    for message in notifications
                )

            network.run_until(notified_temperature, 600000, client)
            observed.append((temperature, expected))
        values = [
            value.real_value
            for message in notifications
            if message.target_board == 200 and message.WhichOneof("body") == "values"
            for value in message.values.items
            if value.network == 0x200
        ]
        assert values and any(value >= 31.0 for value in values), (values, len(notifications))
        # A CRC-valid but MAC-invalid remote Stop must never reach the CAN
        # application's dispatcher. A later fresh authenticated connection can
        # still read its running state; there is no unsigned fallback.
        malicious = proto.Frame(request_id=0x10203040, target_board=200)
        malicious.stop.SetInParent()
        signed = proto.Frame.FromString(client.auth.seal(malicious))
        signed.security = signed.security[:-1] + bytes([signed.security[-1] ^ 1])
        client.serial.write(cli.frame(signed.SerializeToString(deterministic=True)))
        network.run_for(20000)
        client = open_client(200)
        assert client.status()["running"], "bad MAC stopped remote VM"
        # Positive control: the same Stop body with a valid MAC really stops
        # that remote VM and isolates its row. Then explicitly restart it.
        client.request_id = client.request_id % 0xFFFFFFFF + 1
        stop_id = client.request_id
        valid = proto.Frame(request_id=stop_id, target_board=200)
        valid.stop.SetInParent()
        client._write_message(valid)
        deadline = network.clock() + 6
        while network.clock() < deadline:
            client.keepalive()
            reply = client.receive()
            if reply is not None and reply.request_id == stop_id:
                assert reply.WhichOneof("body") == "result" and reply.result.ok, reply
                break
        else:
            raise AssertionError("no signed remote Stop result")
        assert not client.status()["running"]
        assert client.read_rows()[2]["mode"] == 0
        client.request("start", timeout=12)
        network.run_until(
            lambda: target.state["temperature_quality"] == 0
            and peer.real(target.state["temperature"]) == 29.0
            and peer.led_on(target),
            3000000,
            client,
        )
        network.a.online = False
        network.pending = [item for item in network.pending if item[2] is not network.a]
        heapq.heapify(network.pending)
        if network.inflight and network.inflight[1] is network.a:
            network.inflight = None
        network.run_for(3100000)
        assert (
            target.state["temperature_quality"] == 2 and target.state["source_quality"] == 2
        ), target.state
        assert (
            not peer.led_on(target) and target.state["mode"] == 1 and target.state["gates"] == 0
        ), target.state
        assert (
            target.state["led"] == 0
            and target.state["led_quality"] == 0
            and target.devices[13] == (1, 0, 1)
        ), target.state
        print(
            json.dumps(
                dict(
                    authenticated_transport="ble" if args.ble else "tcp",
                    real_can_firmware_processes=3,
                    temperature_to_remote_led=observed,
                    signed_can_notifications=True,
                    bad_mac_remote_stop_rejected=True,
                    valid_stop_isolates_remote_row=True,
                    explicit_remote_restart=True,
                    source_loss_led_off=True,
                    physical_rf_or_timing_validated=False,
                ),
                sort_keys=True,
            )
        )
    except BaseException:
        print(
            "Radio application failure:",
            network.now,
            [(b.uid, b.state, b.logs[-10:]) for b in network.boards],
            file=sys.stderr,
        )
        raise
    finally:
        network.close()


if __name__ == "__main__":
    main()

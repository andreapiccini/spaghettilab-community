"""DEV-04/CAN-04: real A bytecode commands B driver/pin across CAN bytes.

Two independent complete firmware instances, modeled hardware and clocks.
No physical GPIO, CAN arbitration/ACK or sensor/MCU timing is proven.
"""

import argparse
import importlib
import json
import pathlib
import sys
from test_network import Network, Serial, led_on


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "program-a", "program-b", "topology", "proto-dir", "cli-dir"):
        parser.add_argument("--" + key, required=True)
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir]
    proto = importlib.import_module("flow_pb2")
    cli = importlib.import_module("flow_cli")
    topology = cli.normalize_topology(json.loads(pathlib.Path(args.topology).read_text()))
    uid_a = next(d["board"] for d in topology["devices"] if d["device_id"] == 7)
    uid_b = next(d["board"] for d in topology["devices"] if d["device_id"] == 13)
    network = Network(args.binary, uid_a, uid_b)
    try:

        def client(board=0):
            c = cli.Client(
                Serial(network), proto, notify=lambda _: None, clock=network.clock, board=board
            )
            assert c.hello().unique_id == (board or uid_a)
            return c

        c = client()
        network.run_for(3100000, c)
        c.apply_topology(topology)
        c = client(uid_b)
        c.apply_topology(topology)
        c.load(args.program_b)
        c.request("start", timeout=12)
        network.run_until(lambda: network.b.state["mode"] == 1, 1000000, c)
        assert not led_on(network.b), network.b.state
        before = c.read_rows()
        assert before[2]["mode"] == 4, before[2]
        c = client()
        c.load(args.program_a)
        c.request("start", timeout=12)
        network.run_until(
            lambda: led_on(network.b)
            and network.b.state["led"] == 1
            and network.a.state["source_quality_quality"] == 0
            and network.a.state["source_quality"] == 0,
            2000000,
            c,
        )
        assert network.b.state["gates"] == 0, network.b.state
        c = client(uid_b)
        rows = c.read_rows()
        assert rows[2]["mode"] == 4 and rows[2]["last_error"] == 0, rows[2]
        assert network.a.state["mode"] == 0, "A must not configure its own LED output"
        network.b.online = False
        network.pending = [item for item in network.pending if item[2] is not network.b]
        import heapq

        heapq.heapify(network.pending)
        if network.inflight and network.inflight[1] is network.b:
            network.inflight = None
        # Open local A control before waiting: the previous remote session is gone.
        c = client()
        lost_at = network.now
        network.run_until(
            lambda: network.a.state["source_quality_quality"] == 0
            and network.a.state["source_quality"] == 0x0602,
            500000,
            c,
        )
        assert network.a.health == (0, 0), network.a.health
        print(
            json.dumps(
                dict(
                    remote_vm_command_turns_b_pin_on=True,
                    remote_read_rows_returns_b=True,
                    b_off_returns_DEV_UNREACHABLE=True,
                    unreachable_after_disconnect_us=network.now - lost_at,
                    physical_gpio_and_can_proven=False,
                ),
                sort_keys=True,
            )
        )
    finally:
        network.close()


if __name__ == "__main__":
    main()

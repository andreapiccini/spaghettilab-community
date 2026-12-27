"""Actual three-process application under directed CAN delivery faults.

USB topology/load/start, TMP102 polling, VM, source leases and GPIO are production
paths. Board C remains a live clock witness; A publishes and B consumes. No clock,
Bus value, route or owner is injected. CAN completion/400us delivery is modeled;
this is not physical arbitration/ACK or MCU timing certification.
"""

import argparse
import importlib.util
import json
from pathlib import Path
import sys


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "proto-dir", "cli-dir", "peer-dir", "program-a", "program-b", "topology"):
        parser.add_argument("--" + key, required=True)
    parser.add_argument(
        "--fault", choices=("proof", "reverse", "partition", "source_reboot"), required=True
    )
    parser.add_argument("--mixed", action="store_true")
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir]
    import flow_cli as cli
    import flow_pb2 as proto
    import test_network_peer as peer

    spec = importlib.util.spec_from_file_location(
        "data_isolation_network", Path(__file__).parents[1] / "firmware_update" / "test_network.py"
    )
    fw = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fw)

    class Network(fw.Network):
        def __init__(self):
            self.cut = False
            self.dropped = 0
            self.delivered_data = 0
            self.delivered_events = 0
            self.last_wire = {}
            super().__init__(args.binary, peer.Board)

        def command(self, b, command):
            if command.startswith("CAN "):
                identifier = int(command.split()[1])
                source = identifier & 127
                a = self.boards[0] if self.boards else None
                target = self.boards[1] if len(self.boards) > 1 else None
                from_a = a is not None and source == a.state["node"]
                from_b = target is not None and source == target.state["node"]
                subject = None if identifier & (1 << 25) else (identifier >> 8) & 8191
                drop = self.cut and (
                    (args.fault == "proof" and from_a and b is target and subject == 2000)
                    or (args.fault == "reverse" and from_b and b is a)
                    or (
                        args.fault == "partition"
                        and ((from_a and b is target) or (from_b and b is a))
                    )
                    or (args.fault == "source_reboot" and (from_a or b is a))
                )
                if drop:
                    self.dropped += 1
                    return
                if self.cut and from_a and b is target and subject in (1042, 1043, 2000, 7168):
                    self.last_wire[subject] = (self.now, command)
                    if subject == 1042:
                        self.delivered_data += 1
                    if subject == 1043:
                        self.delivered_events += 1
            super().command(b, command)

    topology = cli.normalize_topology(json.loads(Path(args.topology).read_text()))
    remap = {topology["boards"][0]["unique_id"]: 100, topology["boards"][1]["unique_id"]: 200}
    for board in topology["boards"]:
        board["unique_id"] = remap[board["unique_id"]]
    for device in topology["devices"]:
        device["board"] = remap[device["board"]]
    for shared in topology["shared"]:
        shared["owner_board"] = remap[shared["owner_board"]]
        shared["subscribers"] = [remap[uid] for uid in shared["subscribers"]]
    if args.mixed:
        topology["shared"].append(
            dict(network=0x203, owner_board=100, subscribers=[200], can_channel=43)
        )
    n = Network()
    try:

        def client(board=0):
            c = cli.Client(peer.Serial(n), proto, clock=n.clock, board=board, notify=lambda _: None)
            assert c.hello().unique_id == (board or 100)
            return c

        c = client()
        n.run_for(4000000, c)
        c.apply_topology(topology)
        c = client(200)
        c.apply_topology(topology)
        c = client()
        c.load(args.program_a)
        c.request("start", timeout=12)
        c = client(200)
        c.load(args.program_b)
        c.request("start", timeout=12)
        target = n.boards[1]

        def topic(network):
            n.command(target, f"READ {network}")
            return target.topics[network]

        def event_received(value):
            bits, quality, _ = topic(0x204)
            return quality == 0 and peer.real(bits) == value

        def received(value, on):
            return (
                target.state["temperature_quality"] == 0
                and peer.real(target.state["temperature"]) == value
                and target.state["mode"] == 1
                and peer.led_on(target) == on
                and target.state["gates"] == 0
            )

        def change(value):
            n.command(n.a, f"TEMP {int(value*256)&65535}")

        change(32.0)
        n.run_until(lambda: received(32.0, True), 3000000, c)
        if args.mixed:
            n.run_until(lambda: event_received(32.0), 700000, c)
        retained = None
        if args.fault == "source_reboot":
            n.command(n.a, "CLOCK")
            retained = (n.now, n.a.common_clock[1])
        n.cut = True
        if args.fault == "source_reboot":
            previous = n.a.state["now"]
            n.command(n.a, "REBOOT")
            assert n.a.state["now"] < previous
            n.offset[n.a] = n.now - n.a.state["now"]
            n.a.usb.clear()
            c = client()
            n.run_for(300000, c)
            assert c.status()["running"], "persisted source did not resume after reboot"
        n.run_for(3300000, c)
        assert n.dropped > 0, (args.fault, n.dropped)
        # Dropping only B->A traffic also prevents B from renewing the existing
        # bidirectional full-topology proof. A's clock/data can still arrive,
        # but neither may bypass that separate production identity contract.
        assert target.state["temperature_quality"] != 0 and not peer.led_on(target), target.state
        if args.mixed:
            assert topic(0x203)[1] != 0, target.topics
            event_at = topic(0x204)[2]
        at = target.state["temperature_at"]
        change(28.0)
        n.run_for(700000, c)
        assert (
            peer.real(n.a.state["temperature"]) == 28.0 and n.a.state["temperature_quality"] == 0
        ), n.a.state
        assert (
            target.state["temperature_at"] == at and target.state["temperature_quality"] != 0
        ), target.state
        assert not peer.led_on(target) and target.state["gates"] == 0, target.state
        if args.mixed:
            assert topic(0x203)[1] != 0 and topic(0x204)[2] == event_at, target.topics
        if args.fault not in ("partition", "source_reboot"):
            assert n.delivered_data > 0, "fault accidentally removed data as well as proof"
            if args.mixed:
                assert n.delivered_events > 0, "no Event actually crossed the fault"
        n.cut = False
        change(29.0)
        n.run_until(lambda: received(29.0, True), 8000000 if retained else 5000000, c)
        if args.mixed:
            n.run_until(lambda: event_received(29.0), 700000, c)
        if retained:
            n.run_for(1500000, c)
        clocks = {}
        for b in n.boards:
            n.command(b, "CLOCK")
            clocks[b.uid] = b.common_clock
        assert all(clock[0] and clock[2] for clock in clocks.values()), clocks
        assert (
            max(clock[1] for clock in clocks.values()) - min(clock[1] for clock in clocks.values())
            < 10000
        ), clocks
        if retained:
            expected = retained[1] + n.now - retained[0]
            assert all(abs(clock[1] - expected) < 10000 for clock in clocks.values()), (
                clocks,
                expected,
            )
        assert not n.reboots, n.reboots
        print(
            json.dumps(
                {
                    "fault": args.fault,
                    "dropped_frames": n.dropped,
                    "data_delivered_during_fault": n.delivered_data,
                    "isolated_source_reboot": bool(retained),
                    "mixed_value_event": args.mixed,
                    "events_delivered_during_fault": n.delivered_events,
                    "real_application_recovered": True,
                    "clocks": clocks,
                    "physical_timing_validated": False,
                },
                sort_keys=True,
            )
        )
    except BaseException:
        print(
            "Data isolation failure:",
            args.fault,
            n.now,
            n.last_wire,
            [(b.uid, b.state, b.logs[-8:]) for b in n.boards],
            file=sys.stderr,
        )
        raise
    finally:
        n.close()


if __name__ == "__main__":
    main()

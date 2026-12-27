"""Three full firmware processes: unequal boots, gateway/follower reboot and loss.

Uses actual ClockWitness203/TimeSync7168 bytes and USB Client, never sets a clock,
Flow owner, route or handler. The existing cooperative model completes SIM TX
at capture, then models bus queuing/delivery;10ms is a scenario tolerance, not
physical precision, arbitration, ISR or SDK timing certification.
"""

import argparse
import importlib
import importlib.util
import pathlib
import sys


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "proto-dir", "cli-dir", "peer-dir", "firmware-dir"):
        parser.add_argument("--" + key, required=True)
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir]
    peer = importlib.import_module("test_network_peer")
    cli = importlib.import_module("flow_cli")
    proto = importlib.import_module("flow_pb2")
    spec = importlib.util.spec_from_file_location(
        "clock_firmware_network", pathlib.Path(args.firmware_dir) / "test_network.py"
    )
    fw = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fw)

    class Network(fw.Network):
        def __init__(self):
            self.drop_sync = False
            self.witness_queries = []
            self.sync_publications = []
            super().__init__(args.binary, peer.Board)

        def collect(self, b):
            kept = []
            for identifier, payload in b.can:
                if not identifier & (1 << 25) and (identifier >> 8) & 8191 == 7168:
                    self.sync_publications.append((b.uid, self.now))
                    if self.drop_sync:
                        continue
                if (
                    identifier & (1 << 25)
                    and identifier & (1 << 24)
                    and (identifier >> 14) & 511 == 203
                    and payload[-1] & 128
                ):
                    self.witness_queries.append((b.uid, self.now, (identifier >> 7) & 127))
                kept.append((identifier, payload))
            b.can[:] = kept
            super().collect(b)

        def clocks(self):
            result = {}
            for b in self.boards:
                self.command(b, "CLOCK")
                assert b.common_clock is not None
                mapped, common, fresh = b.common_clock
                result[b.uid] = (mapped, common, fresh, b.state["now"])
            return result

        def reboot(self, b):
            self.command(b, "REBOOT")
            self.offset[b] = self.now - b.state["now"]
            # Bytes buffered by the dead host USB session do not belong to a
            # fresh physical Client. No firmware response is rewritten.
            if b is self.a:
                b.usb.clear()

    network = Network()
    try:

        def client():
            result = cli.Client(
                peer.Serial(network), proto, clock=network.clock, notify=lambda _: None
            )
            assert result.hello(gateway_only=True).unique_id == 100
            return result

        host = client()
        network.run_for(6000000, host)
        before = network.clocks()
        assert all(v[0] and v[2] for v in before.values()), before
        assert len({v[3] for v in before.values()}) == 3, before
        assert (
            max(v[1] for v in before.values()) - min(v[1] for v in before.values()) < 10000
        ), before
        # Only the board with physical Flow is allowed to publish7168.
        assert {uid for uid, _ in network.sync_publications} == {100}, network.sync_publications
        old_world = network.now
        old_common = before[100][1]
        old_boot = before[100][3]
        network.reboot(network.a)
        assert network.a.state["now"] < old_boot
        immediate = network.clocks()
        assert not immediate[100][0] and immediate[200][0] and immediate[300][0], immediate
        queries = len(network.witness_queries)
        host = client()
        network.run_for(6000000, host)
        after = network.clocks()
        expected = old_common + network.now - old_world
        assert all(v[0] and v[2] for v in after.values()), after
        assert all(abs(v[1] - expected) < 10000 for v in after.values()), (before, after, expected)
        assert any(
            uid == 100 for uid, _, _ in network.witness_queries[queries:]
        ), network.witness_queries
        # A follower must reacquire from actual standard clock messages after
        # losing its local mapping on reboot; it cannot start a second epoch.
        old_world = network.now
        old_common = after[100][1]
        network.reboot(network.boards[1])
        immediate = network.clocks()
        assert not immediate[200][0], immediate
        network.run_for(3000000, host)
        after = network.clocks()
        expected = old_common + network.now - old_world
        assert all(v[0] and v[2] and abs(v[1] - expected) < 10000 for v in after.values()), (
            after,
            expected,
        )
        # Lost7168 packets preserve the selected epoch in holdover. Receiving
        # two consecutive valid packets restores freshness without a reboot.
        network.drop_sync = True
        network.run_for(4000000, host)
        held = network.clocks()
        assert (
            all(v[0] for v in held.values())
            and held[100][2]
            and not held[200][2]
            and not held[300][2]
        ), held
        old_world = network.now
        old_common = held[100][1]
        network.drop_sync = False
        network.run_for(3000000, host)
        resumed = network.clocks()
        expected = old_common + network.now - old_world
        assert all(v[0] and v[2] and abs(v[1] - expected) < 10000 for v in resumed.values()), (
            resumed,
            expected,
        )
        assert {uid for uid, _ in network.sync_publications} == {100}, network.sync_publications
        print(
            "Actual3-board ClockWitness/TimeSync: unequal boots, retained epoch across gateway/follower reboot, loss/holdover/reacquisition passed."
        )
    finally:
        network.close()


if __name__ == "__main__":
    main()

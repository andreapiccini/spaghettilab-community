"""Isolated gateway reboot must preserve surviving peers common time.
Actual firmware processes/USB/clock wire; SIM ACK/arbitration boundaries unchanged.
"""

from pathlib import Path
import sys, json, argparse

parser = argparse.ArgumentParser()
for key in ("binary", "proto-dir", "cli-dir", "peer-dir", "firmware-dir"):
    parser.add_argument("--" + key, required=True)
parser.add_argument("--independent-owners", action="store_true")
args = parser.parse_args()
sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir, args.firmware_dir]
import test_network_peer as peer
import test_network as fw
import flow_cli as cli
import flow_pb2 as proto


class Network(fw.Network):
    def __init__(self):
        self.cut = args.independent_owners
        self.dropped = 0
        super().__init__(args.binary, peer.Board)

    def command(self, b, command):
        if self.cut and b is self.boards[0] and command.startswith("CAN "):
            self.dropped += 1
            return
        super().command(b, command)

    def collect(self, b):
        if self.cut and b is self.boards[0]:
            self.dropped += len(b.can)
            b.can.clear()
        # A second physical USB Client is used only in the independent-domain case.
        # Preserve its actual returned bytes while retaining the base fixture's
        # assertion that all other unplugged peers produce none.
        if args.independent_owners and b is not self.boards[0] and b.uid == 200:
            returned = b.usb
            b.usb = bytearray()
            try:
                super().collect(b)
            finally:
                b.usb = returned
        else:
            super().collect(b)

    def clocks(self):
        out = {}
        for b in self.boards:
            self.command(b, "CLOCK")
            out[b.uid] = {"clock": b.common_clock, "local": b.state["now"], "node": b.state["node"]}
        return out


n = Network()
try:

    def client(board=None):
        if board is None:
            board = n.a

        class Serial:
            def write(self, packet):
                n.command(board, "USB " + packet.hex())
                return len(packet)

            def read(self, count):
                if not board.usb:
                    n.tick()
                result = bytes(board.usb[:count])
                del board.usb[:count]
                return result

        c = cli.Client(Serial(), proto, clock=n.clock, notify=lambda _: None)
        assert c.hello(gateway_only=True).unique_id == board.uid
        return c

    host = client()
    if args.independent_owners:
        second = client(n.boards[1])

        class Clients:
            def keepalive(self):
                host.keepalive()
                second.keepalive()

        both = Clients()
        n.run_for(7000000, both)
        before = n.clocks()
        assert all(v["clock"][0] and v["clock"][2] for v in before.values()), before
        # Each isolated component initialized through real physical USB authority.
        # Their boot phases differ; the larger surviving common time must prevail.
        assert abs(before[100]["clock"][1] - before[200]["clock"][1]) > 100000, before
        old = n.now
        base = max(v["clock"][1] for v in before.values())
        n.cut = False
        n.run_for(6000000, both)
        after = n.clocks()
        expected = base + n.now - old
        result = {
            "scenario": "independent physical Flow authorities",
            "before": before,
            "after": after,
            "expected_retained_common": expected,
            "retained_epoch": all(
                v["clock"][0] and v["clock"][2] and abs(v["clock"][1] - expected) < 10000
                for v in after.values()
            ),
            "boundary": "actual firmware/USB/CAN handlers; modeled capture completion/loss; not physical ACK/arbitration",
        }
        print(json.dumps(result, indent=2))
        assert result["retained_epoch"], result
    else:
        n.run_for(7000000, host)
        before = n.clocks()
        assert all(v["clock"][0] and v["clock"][2] for v in before.values()), before
        old = n.now
        base = before[100]["clock"][1]
        n.cut = True
        n.command(n.a, "REBOOT")
        n.offset[n.a] = n.now - n.a.state["now"]
        n.a.usb.clear()
        host = client()
        n.run_for(6000000, host)
        isolated = n.clocks()
        n.cut = False
        n.run_for(6000000, host)
        after = n.clocks()
        expected = base + n.now - old
        result = {
            "before": before,
            "isolated": isolated,
            "after": after,
            "expected_retained_common": expected,
            "dropped_model_frames": n.dropped,
            "retained_epoch": all(
                v["clock"][0] and abs(v["clock"][1] - expected) < 10000 for v in after.values()
            ),
            "boundary": "actual firmware/USB/CAN handlers; SIM completed-TX capture then modeled loss/delivery; no physical ACK evidence",
        }
        print(json.dumps(result, indent=2))
        assert result[
            "retained_epoch"
        ], "isolated gateway reboot replaced surviving network time; see snapshots above"
finally:
    n.close()

"""Simultaneous firmware boots with CRC-colliding automatic node addresses.

One arbitration per1ms modeled slot. Equal identifiers with identical bytes
coalesce and are not looped back to transmitters; different bytes are dropped.
SIM capture already completed TX: this does not model error retransmission,
ACK, bus-off or prove physical arbitration/timing. No identity handler is poked.
"""

import argparse
import heapq
import sys
import zlib


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "peer-dir", "proto-dir", "cli-dir"):
        parser.add_argument("--" + key, required=True)
    args = parser.parse_args()
    sys.path[:0] = [args.peer_dir, args.proto_dir, args.cli_dir]
    from test_network_peer import Board
    import flow_cli as cli
    import flow_pb2 as proto

    groups = {}
    for uid in range(1, 10000):
        node = 1 + zlib.crc32(uid.to_bytes(8, "little")) % 120
        groups.setdefault(node, []).append(uid)
        if len(groups[node]) == 3:
            uids = groups[node]
            break
    else:
        raise AssertionError("missing CRC collision fixture")

    class Network:
        def __init__(self, members, drop_probe=False):
            self.boards = []
            self.pending = {}
            self.now = 0
            self.sequence = 0
            self.coalesced = 0
            self.collisions = 0
            self.probes = []
            self.heartbeats = []
            self.drop_probe = drop_probe
            self.dropped = 0
            try:
                for uid in members:
                    b = Board(args.binary, "B", uid, firmware=True)
                    self.boards.append(b)
                    self.pending[b] = []
                assert len({b.state["now"] for b in self.boards}) == 1
                assert len({b.state["node"] for b in self.boards}) == 1
                self.now = self.boards[0].state["now"]
                for b in self.boards:
                    self.collect(b)
            except BaseException:
                self.close()
                raise

        def collect(self, b):
            assert b.health == (0, 0), (b.uid, b.health, b.logs[-8:])
            for identifier, payload in b.can:
                self.sequence += 1
                heapq.heappush(self.pending[b], (identifier, self.sequence, payload))
                if not identifier & (1 << 25) and (identifier >> 8) & 8191 == 7509:
                    self.heartbeats.append((b.uid, self.now))
                if (
                    identifier & (1 << 25)
                    and identifier & (1 << 24)
                    and (identifier >> 14) & 511 == 430
                ):
                    self.probes.append((b.uid, self.now, identifier & 127, (identifier >> 7) & 127))
            b.can.clear()
            assert sum(map(len, self.pending.values())) < 2048

        def command(self, b, command):
            b.command(command)
            self.collect(b)

        def tick(self):
            self.now += 1000
            for b in self.boards:
                self.command(b, "STEP 1000")
            active = [(queue[0][0], b) for b, queue in self.pending.items() if queue]
            if not active:
                return
            identifier = min(item[0] for item in active)
            senders = [b for candidate, b in active if candidate == identifier]
            payloads = [heapq.heappop(self.pending[b])[2] for b in senders]
            if len(set(payloads)) > 1:
                self.collisions += 1
                return
            if len(senders) > 1:
                self.coalesced += 1
            if (
                self.drop_probe
                and not self.dropped
                and identifier & (1 << 25)
                and identifier & (1 << 24)
                and (identifier >> 14) & 511 == 430
            ):
                self.dropped += 1
                return
            for b in self.boards:
                if b not in senders:
                    self.command(b, f"CAN {identifier} {payloads[0].hex()}")

        def run_for(self, us):
            end = self.now + us
            while self.now < end:
                self.tick()

        def clock(self):
            return self.now / 1e6

        def client(self, b):
            network = self

            class Serial:
                def write(self, packet):
                    network.command(b, "USB " + packet.hex())
                    return len(packet)

                def read(self, count):
                    if not b.usb:
                        network.tick()
                    packet = bytes(b.usb[:count])
                    del b.usb[:count]
                    return packet

            self.command(b, "USB_LINK 1")
            client = cli.Client(Serial(), proto, clock=self.clock, notify=lambda _: None)
            assert client.hello(gateway_only=True).unique_id == b.uid
            return client

        def close(self):
            for b in self.boards:
                b.close()

    # Different64-bit UIDs with exactly the same CRC32, not just CRC modulo120.
    # A CRC-only backoff would give these peers identical phases forever.
    same_crc = [6283493446783518867, 12223199665563385000]
    assert zlib.crc32(same_crc[0].to_bytes(8, "little")) == zlib.crc32(
        same_crc[1].to_bytes(8, "little")
    )
    same_slot = [125, 283]  # Actual first heartbeats land in the same modeled1ms slot.
    assert len({zlib.crc32(uid.to_bytes(8, "little")) % 120 for uid in same_slot}) == 1
    for members, drop in (
        (uids[:2], False),
        (uids, False),
        (uids[:2], True),
        (same_crc, False),
        (same_slot, False),
    ):
        count = len(members)
        network = Network(members, drop)
        try:
            network.run_for(3000000)
            assigned = {b.uid: b.state["node"] for b in network.boards}
            assert len(set(assigned.values())) == count, (assigned, network.probes)
            assert all(1 <= n <= 125 for n in assigned.values())
            assert network.probes, "fixture never exercised identity probe"
            if members == same_slot:
                first = {}
                for uid, at in network.heartbeats:
                    first.setdefault(uid, at)
                assert len(set(first.values())) == 1, (
                    "fixture lost simultaneous initial heartbeat",
                    first,
                )
                assert network.coalesced > 0, "equal initial heartbeat was not coalesced"
            if drop:
                assert network.dropped == 1
            network.run_for(7000000)
            for b in network.boards:
                client = network.client(b)
                roster = client.boards()["boards"]
                assert {row["unique_id"] for row in roster} == set(members), (b.uid, roster)
                assert {row["unique_id"]: row["node"] for row in roster} == assigned
                assert client.read_setting(0x40) == bytes([assigned[b.uid]])
            # Saved identities survive actual whole-firmware reboot/NVS reload.
            for b in network.boards:
                network.command(b, "REBOOT")
                assert b.state["node"] == assigned[b.uid], (assigned, b.uid, b.state)
            print(
                "simultaneous collision",
                count,
                "drop-first-probe",
                drop,
                "nodes",
                assigned,
                "coalesced",
                network.coalesced,
                "collisions",
                network.collisions,
                "probes",
                network.probes,
                flush=True,
            )
        finally:
            network.close()


if __name__ == "__main__":
    main()

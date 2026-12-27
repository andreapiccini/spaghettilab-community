"""Real loopback TCP -> shared pump -> full firmware -> authenticated Client."""

import sys
import subprocess
import unittest
import time
import tempfile
import json
from pathlib import Path

PEER = sys.argv.pop(1)
sys.path.insert(0, sys.argv.pop(1))
PACKAGE = sys.argv.pop(1)
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_cli as cli
import flow_pb2 as pb


class TcpFlowTests(unittest.TestCase):
    def start(self, *args):
        self.proc = subprocess.Popen(
            [PEER, *args],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        self.addCleanup(self.finish)
        while True:
            line = self.proc.stdout.readline()
            if not line:
                self.fail("firmware TCP fixture exited: " + self.proc.stderr.read())
            if line.startswith("READY "):
                break
        _, port, uid, code = line.strip().split()
        self.port = int(port)
        self.uid = int(uid, 16)
        self.code = bytes.fromhex(code)

    def finish(self):
        if self.proc.poll() is None:
            try:
                self.proc.stdin.write("QUIT\n")
                self.proc.stdin.flush()
            except (BrokenPipeError, ValueError):
                pass
        try:
            self.proc.communicate(timeout=3)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.communicate()
            raise
        self.assertEqual(self.proc.returncode, 0)

    def connect(self, **fields):
        return cli.Client.connect_tcp(
            "127.0.0.1", self.port, pb, self.uid, self.code, notify=lambda m: None, **fields
        )

    def test_actual_rows_capture_512_and_duplicate_reply_counter(self):
        self.start()
        with self.connect() as client:
            self.assertEqual(client.hello().unique_id, self.uid)
            self.assertEqual(len(client.read_rows()), 16)
            client.set_rows([(2, "input")])
            original = client._last_request
            counter = client.auth.rx
            client._write_message(original)
            end = time.monotonic() + 3
            while time.monotonic() < end:
                message = client.receive()
                if message and message.request_id == original.request_id:
                    break
            else:
                self.fail("no cached signed Result")
            self.assertTrue(message.result.ok)
            self.assertGreater(client.auth.rx, counter)
            record = client.capture(4, False, 1000, 256, timeout=10)
            self.assertEqual(record["samples"], 256)
            self.assertEqual(client.read_rows()[2]["mode"], 3)

    def test_multichunk_real_loader_and_reconnect_with_fresh_keys(self):
        self.start()
        with self.connect() as client:
            client.hello()
            client.load(PACKAGE)
            old_session = client.auth.session
        with self.connect() as client:
            client.hello()
            self.assertNotEqual(client.auth.session, old_session)
            self.assertEqual(len(client.read_rows()), 16)

    def test_existing_usb_owner_is_retried_only_before_authentication(self):
        self.start("usb-owned")
        with self.connect(timeout=8) as client:
            self.assertEqual(client.hello().unique_id, self.uid)

    def test_wrong_code_and_uid_never_open_application_session(self):
        self.start()
        for uid, code in ((self.uid, b"\0" * 16), (self.uid + 1, self.code)):
            with self.subTest(uid=uid), self.assertRaises(ValueError):
                cli.Client.connect_tcp("127.0.0.1", self.port, pb, uid, code, timeout=3)
        with self.connect() as client:
            self.assertEqual(client.hello().unique_id, self.uid)

    def test_real_factory_barrier_sends_signed_ack_before_restart(self):
        self.start()
        with self.connect() as client:
            client.hello()
            client.set_rows([(2, "output")])
            reply = client.request("factory_reset", confirm=True, timeout=10)
            self.assertTrue(reply.ok)
        self.proc.wait(timeout=3)
        output, _ = self.proc.communicate(timeout=1)
        self.assertIn("DONE 1", output)

    def test_factory_revoke_failure_reports_error_and_reconnect_stays_usable(self):
        self.start("erase-fail")
        with self.connect() as client:
            client.hello()
            client.set_rows([(2, "output")])
            with self.assertRaises(RuntimeError):
                client.request("factory_reset", confirm=True, timeout=10)
        with self.connect() as client:
            client.hello()
            self.assertEqual(client.read_rows()[2]["mode"], 0)
        self.assertIsNone(self.proc.poll())

    def test_cli_rows_uses_stdin_code_over_actual_tcp(self):
        self.start()
        script = Path(__file__).resolve().parents[2] / "tools" / "flow_cli.py"
        result = subprocess.run(
            [
                sys.executable,
                str(script),
                "--tcp",
                "127.0.0.1",
                "--tcp-port",
                str(self.port),
                "--gateway-uid",
                hex(self.uid),
                "--pairing-stdin",
                "--proto-dir",
                str(Path(pb.__file__).parent),
                "rows",
            ],
            input=self.code.hex() + "\n",
            text=True,
            capture_output=True,
            timeout=10,
            check=True,
        )
        records = [json.loads(line) for line in result.stdout.splitlines()]
        listing = next(item for item in records if "rows" in item)
        self.assertEqual(len(listing["rows"]), 16)
        self.assertEqual(listing["board"], f"0x{self.uid:016x}")
        self.assertNotIn(self.code.hex(), result.stdout + result.stderr)

    def test_local_ota_signed_ack_precedes_simulated_trial_restart(self):
        # SIM boot metadata validates protocol/flash/slot lifecycle, not ESP execution.
        self.start()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "model-image.bin"
            path.write_bytes(bytes((i * 37 + 19) & 255 for i in range(2071)))
            with self.connect() as client:
                client.hello()
                client.set_rows([(2, "output")])
                outcome = client.firmware(path, "backbone", "tcp-test")
                self.assertTrue(outcome["gateway_trial_selected"])
                self.assertEqual(outcome["remote_confirmed"], 0)
        self.proc.wait(timeout=3)
        output, _ = self.proc.communicate(timeout=1)
        self.assertIn("DONE 1 BOOT 1 1", output)

    def test_application_disconnect_clears_keys_and_requires_explicit_new_client(self):
        self.start()
        client = self.connect()
        client.hello()
        self.proc.stdin.write("CUT\n")
        self.proc.stdin.flush()
        deadline = time.monotonic() + 3
        with self.assertRaises(ConnectionError):
            while time.monotonic() < deadline:
                client.receive()
            self.fail("TCP EOF was not reported")
        self.assertTrue(client.closed)
        self.assertIsNone(client.auth.keys)
        with self.connect() as second:
            self.assertEqual(second.hello().unique_id, self.uid)


if __name__ == "__main__":
    unittest.main()

import sys
import unittest
from dataclasses import replace
from pathlib import Path

sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2
from radio_pairing import ClientHandshake, Challenge, pairing_psk, handshake_proof, session_nonce


class PairingTests(unittest.TestCase):
    def setUp(self):
        self.key = pairing_psk(bytes(range(16)), 0x12345678)
        self.now = 0
        self.host = self.new_host(bytes(range(64, 96)))
        self.challenge = Challenge(
            0x12345678, 17, 0, self.host.client_nonce, bytes(range(32, 64)), b""
        )
        self.challenge = replace(self.challenge, proof=handshake_proof(self.key, self.challenge, 0))

    def new_host(self, nonce):
        return ClientHandshake(
            flow_pb2.Frame,
            self.key,
            0x12345678,
            0,
            random_bytes=lambda n: nonce,
            clock=lambda: self.now,
        )

    def test_independent_vectors_and_acceptance(self):
        self.assertEqual(
            self.key.hex(), "6d56f96b9fe567def99659c33934efcd7d6ed3ceebce1f277bf2145bf3ae5f73"
        )
        self.assertEqual(
            self.challenge.proof.hex(),
            "02201c92ee0ee0750b7a5dee0abc188ea64040b3ebcfa5affd19facfa6195b5f",
        )
        self.assertEqual(
            session_nonce(self.challenge).hex(),
            "647f474270be741d70e34b76c699723ed19b5ec402d3db57c10827dea3096c1a",
        )
        self.assertEqual(
            self.host.answer(self.challenge), handshake_proof(self.key, self.challenge, 1)
        )
        auth = self.host.accept(handshake_proof(self.key, self.challenge, 2))
        self.assertEqual(auth.session, 17)
        with self.assertRaises(ValueError):
            self.host.accept(handshake_proof(self.key, self.challenge, 2))

    def test_old_challenge_cannot_authenticate_fresh_host(self):
        fresh = self.new_host(bytes(range(96, 128)))
        with self.assertRaises(ValueError):
            fresh.answer(self.challenge)
        # Even an attacker replacing the echo with the new host nonce lacks the MAC.
        fresh = self.new_host(bytes(range(96, 128)))
        with self.assertRaises(ValueError):
            fresh.answer(replace(self.challenge, client_nonce=fresh.client_nonce))

    def test_wrong_identity_transport_proof_and_reflection(self):
        for changed in (
            replace(self.challenge, uid=99),
            replace(self.challenge, transport=1),
            replace(self.challenge, proof=bytes(32)),
            replace(self.challenge, session=0),
        ):
            host = self.new_host(self.challenge.client_nonce)
            with self.assertRaises(ValueError):
                host.answer(changed)
        proof = self.host.answer(self.challenge)
        with self.assertRaises(ValueError):
            self.host.accept(proof)

    def test_deadline_and_single_challenge(self):
        extra = self.new_host(self.challenge.client_nonce)
        self.now = 5
        with self.assertRaises(ValueError):
            extra.begin_frame(1)
        with self.assertRaises(ValueError):
            self.host.answer(self.challenge)
        self.now = 0
        host = self.new_host(self.challenge.client_nonce)
        host.answer(self.challenge)
        with self.assertRaises(ValueError):
            host.answer(self.challenge)
        host = self.new_host(self.challenge.client_nonce)
        host.answer(self.challenge)
        self.now = 5
        with self.assertRaises(ValueError):
            host.accept(handshake_proof(self.key, self.challenge, 2))


if __name__ == "__main__":
    unittest.main()

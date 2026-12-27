"""Independent golden derivation for the optional SMP credential, not Flow PSK."""

import sys, unittest, hmac, struct
from pathlib import Path

sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from radio_pairing import pairing_psk, ble_passkey


class ProfileTests(unittest.TestCase):
    def test_domain_uid_and_zero_padding_match_independent_formula(self):
        code = bytes(range(16))
        uid = 0x12345678
        psk = pairing_psk(code, uid)
        expected = (
            int.from_bytes(
                hmac.digest(psk, b"SBB-RADIO-BLE-PASSKEY-v1" + struct.pack("<Q", uid), "sha256")[
                    :4
                ],
                "little",
            )
            % 1000000
        )
        self.assertEqual(ble_passkey(code, uid), f"{expected:06d}")
        self.assertEqual(len(ble_passkey(code, uid)), 6)
        self.assertNotEqual(ble_passkey(code, uid), ble_passkey(code, uid + 1))


if __name__ == "__main__":
    unittest.main()

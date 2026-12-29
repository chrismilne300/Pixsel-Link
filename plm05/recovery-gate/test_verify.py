import hashlib
import os
from pathlib import Path
import struct
import tempfile
import unittest

import verify


def fixture():
    data = bytearray(b"\xff" * verify.FLASH_BYTES)
    records = bytearray()
    for name, typ, subtype, offset, size, flags in verify.EXPECTED:
        records += struct.pack("<HBBII16sI", 0x50aa, typ, subtype, offset, size,
                               name.encode(), flags)
    records += b"\xeb\xeb" + b"\xff"*14 + hashlib.md5(records).digest()
    data[verify.TABLE_OFFSET:verify.TABLE_OFFSET+len(records)] = records
    data[0x1000] = data[0x10000] = 0xe9
    return data


class GateTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.a = Path(self.temp.name) / "a.bin"
        self.b = Path(self.temp.name) / "b.bin"
        self.data = fixture()
        self.a.write_bytes(self.data)
        self.b.write_bytes(self.data)
        self.evidence = dict.fromkeys(verify.GATES, True)
        self.evidence.update(flash_bytes_reported=verify.FLASH_BYTES,
                             secure_boot="disabled_verified",
                             flash_encryption="disabled_verified")

    def check_blocked(self, a=None, b=None):
        result = verify.review(self.evidence, a or self.a, b or self.b)
        self.assertEqual(result["status"], "BLOCKED")
        self.assertIs(result["flash_authorized"], False)
        return result

    def test_complete_synthetic_is_never_flash_authorized(self):
        result = verify.review(self.evidence, self.a, self.b)
        self.assertEqual(result["status"], "MANUAL_REVIEW_REQUIRED")
        self.assertIs(result["flash_authorized"], False)

    def test_missing_board(self):
        del self.evidence["exact_board_identity"]
        self.check_blocked()

    def test_boolean_string_not_approval(self):
        self.evidence["read_only_consent"] = "true"
        self.check_blocked()

    def test_unknown_secure_boot(self):
        self.evidence["secure_boot"] = "unknown"
        self.check_blocked()

    def test_encrypted_flash(self):
        self.evidence["flash_encryption"] = "enabled"
        self.check_blocked()

    def test_mismatch(self):
        self.data[-1] = 0
        self.b.write_bytes(self.data)
        self.check_blocked()

    def test_truncated(self):
        self.b.write_bytes(self.data[1:])
        self.check_blocked()

    def test_hardlink_not_independent(self):
        self.b.unlink()
        os.link(self.a, self.b)
        self.check_blocked()

    def test_bad_partition_checksum(self):
        self.data[verify.TABLE_OFFSET + 10] ^= 1
        self.a.write_bytes(self.data)
        self.b.write_bytes(self.data)
        self.check_blocked()

    def test_missing_header(self):
        self.data[0x1000] = 0
        self.a.write_bytes(self.data)
        self.b.write_bytes(self.data)
        self.check_blocked()

    def test_no_reads(self):
        self.assertEqual(verify.review(self.evidence)["status"], "BLOCKED")

    def test_unknown_keys(self):
        self.evidence["device_mac"] = "test"
        result = self.check_blocked()
        self.assertNotIn("device_mac", str(result))

    def test_duplicate_key(self):
        with self.assertRaises(ValueError):
            verify.unique_pairs([("read_only_consent", False), ("read_only_consent", True)])


if __name__ == "__main__":
    unittest.main()

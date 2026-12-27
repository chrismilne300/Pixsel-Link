import unittest, sys
from types import SimpleNamespace
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import windows_probe as p

def adv(marker, hid=False):
    return SimpleNamespace(service_data={p.PRIVATE.upper():marker}, service_uuids=[p.HID.upper()] if hid else [])

class Probe(unittest.TestCase):
    def test_scan(self):
        self.assertTrue(p.matching(adv(b"\x18\x0c"),"scan"))
        self.assertFalse(p.matching(adv(b"\x18\x0c",True),"scan"))
    def test_private(self):
        self.assertTrue(p.matching(adv(b"\x18\x0d"),"private"))
        self.assertFalse(p.matching(adv(b"\x18\x0e"),"private"))
        self.assertFalse(p.matching(adv(b"\x18\x0d",True),"private"))
    def test_joint(self):
        self.assertTrue(p.matching(adv(b"\x18\x0e",True),"joint"))
        self.assertFalse(p.matching(adv(b"\x18\x0e"),"joint"))
    def test_wrong_prefix_and_length(self):
        self.assertFalse(p.matching(adv(b"\x18\x0b"),"scan"))
        self.assertFalse(p.matching(adv(b"\x18\x0c\x00"),"scan"))
        self.assertFalse(p.matching(SimpleNamespace(service_data={},service_uuids=[p.HID]),"joint"))
    def test_frame(self):
        req=p.frame(bytes(range(8)))
        self.assertEqual(req.hex(),"504c4e010001020304050607")
        self.assertTrue(p.valid_echo(req,bytes.fromhex("504c4e810001020304050607")))
        self.assertFalse(p.valid_echo(req,req))
        self.assertFalse(p.valid_echo(req,bytes.fromhex("504c4e810001020304050608")))
    def test_invalid_len(self):
        for n in (0,7,9):
            with self.assertRaises(ValueError):
                p.frame(b"X"*n)
        self.assertFalse(p.valid_echo(b"",b""))
    
if __name__ == "__main__":unittest.main()

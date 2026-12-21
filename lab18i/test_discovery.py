from pathlib import Path
import ctypes as C
import itertools
import subprocess
import tempfile
import unittest
import uuid

root=Path(__file__).resolve().parent
u=uuid.UUID('b6e11818-7b42-4f46-a1bc-18a800000001').bytes[::-1]
def ad(t,p): return bytes([len(p)+1,t])+p
flags=ad(1,b'\x06')
hid=ad(3,b'\x12\x18')
marker=ad(0x21,u+b'\x18\x09')
packet=flags+hid+marker

class Discovery(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp=tempfile.TemporaryDirectory()
        so=Path(cls.temp.name)/'discovery.so'
        subprocess.run(['cc','-Wall','-Wextra','-Werror','-std=c11','-shared','-fPIC',str(root/'discovery.c'),'-o',str(so)],check=True)
        cls.fn=C.CDLL(str(so)).pixsel_candidate
        cls.fn.argtypes=[C.c_void_p,C.c_size_t,C.c_uint,C.c_bool,C.c_bool,C.c_bool]
        cls.fn.restype=C.c_bool
    @classmethod
    def tearDownClass(cls): cls.temp.cleanup()
    def call(self,p,event=0,armed=True,inquiry=True,slot=True):
        return self.fn(p,len(p),event,armed,inquiry,slot)
    def test_packet_capacity(self):
        self.assertEqual(len(packet),27)
        self.assertTrue(self.call(packet))
    def test_gate_exhaustive(self):
        for event,a,i,s in itertools.product(range(256),[False,True],[False,True],[False,True]):
            self.assertEqual(self.call(packet,event,a,i,s),event==0 and a and i and s)
    def test_order(self):
        for fields in itertools.permutations((flags,hid,marker)):
            self.assertTrue(self.call(b''.join(fields)))
    def test_truncation(self):
        for i in range(len(packet)): self.assertFalse(self.call(packet[:i]))
    def test_marker_mutations(self):
        for i in range(len(u)+2):
            for bit in range(8):
                x=bytearray(u+b'\x18\x09'); x[i]^=1<<bit
                self.assertFalse(self.call(flags+hid+ad(0x21,x)))
    def test_ordinary_and_malformed(self):
        negatives=[b'',flags,hid,marker,flags+marker,flags+hid,flags+hid+ad(0x21,u+b'\x18\x08'),flags+hid+ad(0x19,b'\xc4\x03'),flags+hid+ad(0xff,b'\x00\x00'),flags+ad(3,b'\x12')+marker,packet+b'\x00',packet+b'\x05\x09',packet+marker,packet+ad(0x19,b'\xc4\x03'),packet+ad(0xff,b'\x00\x00'),flags+ad(0x16,u+b'\x18\x09')+hid,flags+hid+ad(0x21,u),flags+hid+ad(0x21,u+b'\x18\x09\x00'),packet+b'\x01\x09'*3]
        for x in negatives: self.assertFalse(self.call(x), x.hex())
    def test_incomplete_uuid_list(self):
        self.assertTrue(self.call(flags+ad(2,b'\x12\x18')+marker))
    def test_null(self): self.assertFalse(self.fn(None,27,0,True,True,True))
if __name__=='__main__': unittest.main(verbosity=2)

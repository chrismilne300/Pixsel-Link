from pathlib import Path
import ctypes as C, tempfile, subprocess, unittest, uuid, itertools, os
BASE=Path(os.environ.get("BLUERETRO_TREE", str(Path(__file__).resolve().parents[1]/"br-lab18j-base")))/"main/bluetooth"
U=uuid.UUID('b6e11818-7b42-4f46-a1bc-18a800000001').bytes[::-1]
def ad(t,v): return bytes([len(v)+1,t])+v
flags=ad(1,b'\x06'); hid=ad(3,b'\x12\x18')
neutral=flags+ad(0x21,U+b'\x18\x08')
hint=flags+hid+ad(0x21,U+b'\x18\x09')
def report(event,p): return bytes([event,0])+bytes(6)+bytes([len(p)])+p+b'\xc0'
def frame(*rs):
    payload=bytes([2,len(rs)])+b''.join(rs)
    return b'\x04\x3e'+bytes([len(payload)])+payload
class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        so=Path(cls.tmp.name)/'obs.so'
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC',str(BASE/'pixsel_observer.c'),'-o',str(so)],check=True)
        cls.f=C.CDLL(str(so)).pixsel_observe_h4
        cls.f.argtypes=[C.c_void_p,C.c_size_t];cls.f.restype=C.c_uint8
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def call(self,p): return self.f(bytes(p),len(p))
    def test_event_matrix(self):
        for event, p in itertools.product(range(256),[neutral,hint,flags,hid]):
            expected=1 if p==neutral and event in (2,3) else 2 if p==hint and event==0 else 0
            self.assertEqual(self.call(frame(report(event,p))),expected)
    def test_multi(self):
        for rs in itertools.permutations([report(2,neutral),report(0,hint),report(0,flags)]):
            self.assertEqual(self.call(frame(*rs)),3)
    def test_all_truncation(self):
        for packet in [frame(report(2,neutral)),frame(report(0,hint)),frame(report(2,neutral),report(0,hint))]:
            for i in range(len(packet)): self.assertEqual(self.call(packet[:i]),0)
    def test_mutations(self):
        for stage,event,prefix in [(8,3,flags),(9,0,flags+hid)]:
            for i,bit in itertools.product(range(18),range(8)):
                m=bytearray(U+bytes([0x18,stage]));m[i]^=1<<bit
                self.assertEqual(self.call(frame(report(event,prefix+ad(0x21,m)))),0)
    def test_malformed_envelope(self):
        packet=frame(report(0,hint))
        for i in [0,1,2,3,4,13]:
            x=bytearray(packet);x[i]^=0x80
            self.assertEqual(self.call(x),0)
        self.assertEqual(self.call(packet+b'\0'),0)
        self.assertEqual(self.call(frame(report(0,hint),report(0,flags))[:-1]),0)
        self.assertEqual(self.f(None,0),0)
    def test_no_impersonation(self):
        for extra in [ad(0x19,b'\xc4\x03'),ad(0xff,b'\0\0')]:
            self.assertEqual(self.call(frame(report(2,neutral+extra))),0)
    def test_distinct_markers(self):
        self.assertEqual(self.call(frame(report(0,neutral))),0)
        self.assertEqual(self.call(frame(report(2,hint))),0)
        self.assertEqual(self.call(frame(report(0,flags+ad(0x21,U+b'\x18\x09')))),0)
if __name__=='__main__': unittest.main(verbosity=2)

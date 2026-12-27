from pathlib import Path
import ctypes as C, itertools, tempfile, subprocess, unittest
from test_observer_v2 import BASE, frame, report, packet, classes, flags
P=Path(__file__).resolve().parent
ADDR=b'\1\2\3\4\5\6'
class Window(C.Structure):
    _fields_=[('armed_at_ms',C.c_uint64),('peer_addr_le',C.c_ubyte*6),('peer_type',C.c_ubyte),('armed',C.c_bool)]
class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        so=Path(cls.tmp.name)/'gate.so'
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-I'+str(BASE),str(BASE/'pixsel_observer.c'),str(P/'discovery_window.c'),'-o',str(so)],check=True)
        cls.lib=C.CDLL(str(so))
        cls.lib.pixsel_window_arm.argtypes=[C.POINTER(Window),C.c_bool,C.c_uint64,C.c_uint8,C.c_void_p]
        cls.lib.pixsel_window_arm.restype=C.c_bool
        cls.lib.pixsel_window_disarm.argtypes=[C.POINTER(Window)]
        cls.lib.pixsel_window_disarm.restype=None
        cls.lib.pixsel_window_hint.argtypes=[C.POINTER(Window),C.c_uint64,*[C.c_bool]*4,C.c_void_p,C.c_size_t]
        cls.lib.pixsel_window_hint.restype=C.c_bool
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def arm(self,w,owner=True,t=123,type=0,addr=ADDR):
        return type_ok(self.lib.pixsel_window_arm(C.byref(w),owner,t,type,addr))
    def send(self,w,p=None,t=124,flags=(True,False,False,True)):
        if p is None:p=frame(report(0,packet(9,True)))
        return type_ok(self.lib.pixsel_window_hint(C.byref(w),t,*flags,p,len(p)))
    def test_owner_and_native_gate_matrix(self):
        for owner,inq,native,bond,slot in itertools.product([False,True],repeat=5):
            w=Window()
            self.assertEqual(self.arm(w,owner),owner)
            self.assertEqual(self.send(w,flags=(inq,native,bond,slot)),owner and inq and not native and not bond and slot)
    def test_all_marker_classes_never_accept_diagnostics(self):
        for marker,(h,events) in classes.items():
            w=Window(); self.assertTrue(self.arm(w))
            self.assertEqual(self.send(w,frame(report(events[0],packet(marker,h)))),marker==9)
    def test_gate_expiration_and_one_shot(self):
        for now,expected in [(122,False),(123,True),(15122,True),(15123,False),(15124,False)]:
            w=Window();self.arm(w)
            self.assertEqual(self.send(w,t=now),expected)
            self.assertFalse(w.armed)
            self.assertFalse(self.send(w,t=now))
    def test_peer_binding(self):
        for at,peer in itertools.product(range(4),[ADDR,b'abcdef']):
            w=Window();self.arm(w,type=1)
            self.assertEqual(self.send(w,frame(report(0,packet(9,True),at,peer))),at==1 and peer==ADDR)
    def test_invalid_arm_and_renewal(self):
        for addr,typ in itertools.product([ADDR,b'\0'*6,b'\xff'*6,None],range(4)):
            w=Window();self.arm(w)
            self.assertEqual(self.arm(w,type=typ,addr=addr),addr==ADDR and typ in (0,1))
            self.assertEqual(self.send(w),addr==ADDR and typ==0)
    def test_unarmed_disarmed_null_and_wrap(self):
        w=Window()
        self.assertFalse(self.send(w))
        self.arm(w);self.lib.pixsel_window_disarm(C.byref(w));self.assertFalse(self.send(w))
        self.assertFalse(self.lib.pixsel_window_arm(None,True,1,0,ADDR))
        self.assertFalse(self.lib.pixsel_window_hint(None,1,True,False,False,True,None,0))
        self.arm(w,t=(1<<64)-2);self.assertFalse(self.send(w,t=0))
    def test_mixed_and_malformed_never_consume(self):
        good=frame(report(0,packet(9,True)))
        for candidate in [good[:-1],good+b'\0',frame(report(0,flags),report(0,packet(9,True))),frame(report(0,packet(9,True)),report(0,packet(9,True),addr=b'abcdef'))]:
            w=Window();self.arm(w);self.assertFalse(self.send(w,candidate));self.assertTrue(w.armed);self.assertTrue(self.send(w,good))
def type_ok(value):return bool(value)
if __name__=='__main__': unittest.main(verbosity=2)

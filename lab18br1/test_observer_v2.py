"""Host-only verification of the exact Lab18BR1 patched C module."""
from pathlib import Path
import ctypes as C, tempfile, subprocess, unittest, uuid, itertools, os
BASE=Path(os.environ.get("BLUERETRO_TREE",str(Path(__file__).resolve().parents[1]/"upstream")))/"main/bluetooth"
U=uuid.UUID('b6e11818-7b42-4f46-a1bc-18a800000001').bytes[::-1]
def ad(t,v): return bytes([len(v)+1,t])+v
flags=ad(1,b'\x06'); hid=ad(3,b'\x12\x18')
# marker: (requires HIDS, permitted legacy event types)
classes={8:(False,(2,3)),9:(True,(0,)),10:(True,(0,)),11:(True,(0,)),12:(False,(2,3)),13:(False,(0,)),14:(True,(0,))}
def packet(stage,with_hid,uuid_bytes=U):
    return flags+(hid if with_hid else b'')+ad(0x21,uuid_bytes+bytes([0x18,stage]))
def report(event,p,addr_type=0,addr=b'\1\2\3\4\5\6'):
    return bytes([event,addr_type])+addr+bytes([len(p)])+p+b'\xc0'
def frame(*rs):
    payload=bytes([2,len(rs)])+b''.join(rs)
    return b'\x04\x3e'+bytes([len(payload)])+payload
def expected(stage,has_hid,event):
    spec=classes.get(stage)
    return (1<<(stage-8)) if spec and (has_hid,event in spec[1])==(spec[0],True) else 0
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
    def invoke(self,p): return self.f(bytes(p),len(p))
    def test_all_marker_event_hid_combinations(self):
        # 131072 deterministic cases: complete stage, event and HIDS-presence space.
        for marker,event,has_hid in itertools.product(range(256),range(256),[False,True]):
            self.assertEqual(self.invoke(frame(report(event,packet(marker,has_hid)))),expected(marker,has_hid,event))
    def test_all_truncation(self):
        for marker,(h,events) in classes.items():
            f=frame(report(events[0],packet(marker,h)))
            for i in range(len(f)): self.assertEqual(self.invoke(f[:i]),0)
    def test_ad_field_permutations(self):
        for marker,(h,events) in classes.items():
            parts=[flags,ad(0x21,U+bytes([0x18,marker]))]+([hid] if h else [])
            for part in itertools.permutations(parts):
                self.assertEqual(self.invoke(frame(report(events[0],b''.join(part)))),1<<(marker-8))
    def test_whole_uuid_and_marker_mutations(self):
        for marker,(h,events) in classes.items():
            original=U+bytes([0x18,marker])
            for i,bit in itertools.product(range(18),range(8)):
                mutated=bytearray(original);mutated[i]^=1<<bit
                p=flags+(hid if h else b'')+ad(0x21,mutated)
                exp=expected(mutated[17],h,events[0]) if i==17 else 0
                self.assertEqual(self.invoke(frame(report(events[0],p))),exp)
    def test_no_impersonation_or_duplicate_marker(self):
        for marker,(h,events) in classes.items():
            base=packet(marker,h)
            for e in [ad(0x19,b'\xc4\x03'),ad(0xff,b'\0\0'),ad(0x21,U+bytes([0x18,marker]))]:
                self.assertEqual(self.invoke(frame(report(events[0],base+e))),0)
                # Native appearance/manufacturer data must not count even inside the 31-byte budget.
                base2=base[len(flags):]
                if len(base2+e)<=31:
                    self.assertEqual(self.invoke(frame(report(events[0],base2+e))),0)
    def test_mixed_multi_report(self):
        # At most six longest records fit a single legacy HCI event.
        for a,b in itertools.product(classes,repeat=2):
            ha,ea=classes[a];hb,eb=classes[b]
            rs=[report(ea[0],packet(a,ha)), report(eb[0],packet(b,hb),addr=b'abcdef'),report(0,flags)]
            for permutation in itertools.permutations(rs):
                f=frame(*permutation)
                self.assertEqual(self.invoke(f),(1<<(a-8))|(1<<(b-8)))
                self.assertEqual(self.invoke(f[:-1]),0)
    def test_malformed_ad_fields(self):
        malformed=[b'\x00',b'\x05\x01\x00',ad(0x21,b'\0'*15),ad(3,b'\x12')]
        for marker,(h,events) in classes.items():
            for bad in malformed:
                self.assertEqual(self.invoke(frame(report(events[0],packet(marker,h)+bad))),0)
    def test_malformed_envelope(self):
        f=frame(report(0,packet(11,True)))
        for i in [0,1,2,3,4,13]:
            x=bytearray(f);x[i]^=0x80
            self.assertEqual(self.invoke(x),0)
        self.assertEqual(self.invoke(f+b'\0'),0)
        self.assertEqual(self.f(None,0),0)
    def test_native_projection(self):
        # Both uniquely marked new host guards disappear when option is not defined.
        lines=(BASE/'host.c').read_text().splitlines(keepends=True)
        out=[];skipping=False;num=0
        for line in lines:
            if line.strip()=='#ifdef CONFIG_BLUERETRO_PIXSEL_OBSERVER':
                self.assertFalse(skipping);skipping=True;num+=1
            elif skipping and line.strip()=='#endif':
                skipping=False
            elif not skipping:
                out.append(line)
        self.assertEqual(num,2);self.assertFalse(skipping)
        s=''.join(out).encode()
        # Exact upstream comparison is performed by the workflow's fresh checkout before patching.
        original=Path(os.environ.get("BLUERETRO_ORIGINAL_HOST",str(Path(__file__).resolve().parents[1]/"host-original.c")))
        self.assertEqual(s,original.read_bytes())
        for token in [b"pixsel_observe_h4",b"PIXSEL_PC_SCAN"]:
            self.assertNotIn(token,s)
if __name__=='__main__': unittest.main(verbosity=2)

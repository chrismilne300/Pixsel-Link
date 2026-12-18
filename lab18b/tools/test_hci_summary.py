import io,struct,unittest
from hci_summary import summarize,EPOCH
TARGET='AA:BB:CC:DD:EE:FF'
ADDR=bytes.fromhex('ffeeddccbbaa')
OTHER=bytes.fromhex('010203040506')
def command(op,q): return b'\x01'+struct.pack('<HB',op,len(q))+q
def event(e,q): return bytes([4,e,len(q)])+q
def capture(*packets):
    out=b'btsnoop\0'+struct.pack('>II',1,1002)
    for i,p in enumerate(packets):out+=struct.pack('>IIIIQ',len(p),len(p),0,0,EPOCH+i*1000000)+p
    return io.BytesIO(out)
class Tests(unittest.TestCase):
    def test_page_timeout_and_privacy(self):
        f=capture(command(0x405,OTHER+b'\0'*7),event(15,b'\x00\x01\x05\x04'),command(0x405,ADDR+b'\0'*7),event(15,b'\x00\x01\x05\x04'),event(3,b'\x04\x00\x00'+ADDR+b'\x01\x00'))
        rows,n,t=summarize(f,TARGET)
        self.assertEqual((len(rows),n,t),(3,5,0))
        self.assertIn('page timeout',rows[-1]);self.assertNotIn(TARGET,str(rows))
    def test_authentication_and_disconnect(self):
        f=capture(event(3,b'\x00\x01\x00'+ADDR+b'\x01\x00'),event(6,b'\x05\x01\x00'),event(5,b'\x00\x01\x00\x13'),event(6,b'\x00\x01\x00'))
        rows,n,t=summarize(f,TARGET)
        self.assertEqual(len(rows),3);self.assertIn('authentication failure',rows[1]);self.assertIn('remote user terminated',rows[2])
    def test_le(self):
        f=capture(event(0x3e,b'\x01\x00\x03\x00\x00\x00'+ADDR+b'\0'*7),event(5,b'\x00\x03\x00\x08'))
        rows,_,_=summarize(f,TARGET)
        self.assertIn('LE Connection Complete',rows[0]);self.assertIn('connection timeout',rows[1])
    def test_truncated_and_header(self):
        f=capture(event(3,b'\x04\0\0'+ADDR+b'\x01\x00'))
        rows,n,t=summarize(io.BytesIO(f.getvalue()[:-1]),TARGET)
        self.assertEqual((rows,n,t),([],0,1))
        with self.assertRaises(ValueError): summarize(io.BytesIO(b'bad'),TARGET)
if __name__=='__main__':unittest.main()

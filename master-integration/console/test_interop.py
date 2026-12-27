"""New scheduled client -> exact Lab23 C transport -> exact Lab23 persistent Java endpoint.
No Bluetooth, no emulator, no GPIO. CI uses actual javac + Java process restart."""
import ctypes as C
import pathlib, subprocess,tempfile,zlib,struct,sys
lib=C.CDLL(sys.argv[1]); cp=sys.argv[2]
P=C.c_void_p; B=C.POINTER(C.c_ubyte); gated=len(sys.argv)>3 and sys.argv[3]=="gated"
for name,args,res in [('host_new',[],P),('host_free',[P],None),('host_begin',[P,C.c_uint16,C.c_uint32,B,C.c_uint16],C.c_int),('host_state',[P],C.c_int),('host_tick',[P],C.c_int),('host_report',[P,B],C.c_int),('host_ack',[P,B,C.c_uint],C.c_int)]:
    f=getattr(lib,name);f.argtypes=args;f.restype=res
def buf(data):return (C.c_ubyte*len(data)).from_buffer_copy(data)
with tempfile.TemporaryDirectory() as tmp:
    folder=pathlib.Path(tmp); h=lib.host_new(); assert h
    def launch():
        argv=['java','-cp',cp]+(['com.pixsel.phototransfer.GatedPipe',tmp] if gated else ['com.pixsel.phototransfer.GameEndpointTest','pipe',tmp])
        return subprocess.Popen(argv,stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def stop(p):
        p.stdin.close();assert p.wait(timeout=5)==0
    def line(p,text):
        p.stdin.write(text+'\n');p.stdin.flush();return p.stdout.readline().strip()
    def send(p,raw):return bytes.fromhex(line(p,raw.hex()))
    p=launch()
    try:
        msg=('Milo says hello! 🌟 '*22).encode();assert len(msg)<=500
        assert lib.host_begin(h,7,12345,buf(msg),len(msg)); count=(len(msg)+9)//10
        seen=0;dropped=False
        for tick in range(3000):
            if lib.host_state(h)!=1:break
            r=(C.c_ubyte*36)();n=lib.host_report(h,r)
            if n:
                assert n==36; raw=bytes(r);seq=int.from_bytes(raw[8:10],'big'); assert seq==seen+1
                slot=raw[4:]; assert slot[7]==0 and int.from_bytes(slot[16:20],'big')==zlib.crc32(msg)
                assert int.from_bytes(slot[30:],'big')==__import__('binascii').crc_hqx(slot[:30],65535)
                if gated and seq==1:
                    assert line(p,raw.hex())=='NO_ACK';assert not list(folder.glob('long/*.msg'));assert line(p,'LOCAL_TEST_APPROVE')=='APPROVED'
                a=send(p,raw);assert a==struct.pack('>IHB',1,seq,2)
                if seq==5 and not dropped:
                    stop(p);p=launch()
                    if gated:
                        assert line(p,raw.hex())=='NO_ACK';assert line(p,'LOCAL_TEST_APPROVE')=='APPROVED'
                    assert send(p,raw)==a;dropped=True
                    # reject a stale session before accepting the correct reply
                    assert not lib.host_ack(h,buf(struct.pack('>IHB',2,seq,2)),7)
                assert lib.host_ack(h,buf(a),7);seen+=1
                if seen<=count: assert all(f.read_bytes()[2]==0 for f in folder.glob('long/*.msg'))
            assert lib.host_tick(h)
        assert lib.host_state(h)==2 and dropped and seen==count+1
        records=list(folder.glob('long/*.msg'));assert len(records)==1
        data=records[0].read_bytes();assert data[:3]==bytes([1,count,1])
        off=7;parts=[]
        for _ in range(count):
            n=data[off];off+=1;parts.append(data[off:off+n]);off+=n
        assert b''.join(parts)==msg and zlib.crc32(data[:-4])==int.from_bytes(data[-4:],'big')
        print(f'PASS scheduled client -> C -> Java, {len(msg)} exact UTF-8 bytes, {count} fragments + commit; dropped ACK/JVM restart; one record; gate={gated}')
    finally:
        stop(p);lib.host_free(h)

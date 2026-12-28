package com.pixsel.phototransfer;
import java.io.*;
import java.nio.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import static com.pixsel.phototransfer.ApprovedReportBridge.Security.*;

public final class BleChunkBridgeTest {
    private static final String PEER=GameEndpointTest.PEER, OTHER=GameEndpointTest.OTHER;
    private static final Suite s=new Suite();
    private static final byte[] CALL=GameEndpointTest.hex("00000001504c011000010800000100020003000400000000000000000000000000004a61");
    private static final byte[] ACK=GameEndpointTest.hex("00000001000102");
    private static final class Suite {
        int n;
        void ok(boolean b){if(!b)throw new AssertionError("assertion "+(n+1));n++;}
        void none(byte[] x){ok(x==null);}
        void eq(byte[] a,byte[] b){ok(Arrays.equals(a,b));}
        void pass(String text){System.out.println("PASS "+text);}
    }
    private static File root()throws IOException {
        return new File(Files.createTempDirectory("pl23-chunk").toFile(),"inbox");
    }
    private static final class Rig {
        final File dir;
        final BleChunkBridge b;
        final long session;
        BleChunkBridge.Link l;
        long now;
        Rig(File dir,long session){this.dir=dir;this.session=session;b=new BleChunkBridge(dir,256,session);}
        void open(){l=b.open(PEER,session);s.ok(l!=null);now=0;}
        void approve(){s.ok(b.approve(l,PEER,session,ENCRYPTED_BONDED,true));}
        byte[] rx(byte[] chunk)throws IOException{return b.receive(l,PEER,session,ENCRYPTED_BONDED,true,now++,chunk);}
        byte[] full(byte[][] f)throws IOException{s.none(rx(f[0]));s.none(rx(f[1]));return rx(f[2]);}
        byte[] full(byte[] report)throws IOException{return full(BleChunkBridge.split(report));}
        void untouched(){s.ok(!dir.exists());}
        int inbox()throws IOException{return new GameEndpoint(dir,256,session).inbox().size();}
    }
    private static byte[][] cloned(byte[][] f){byte[][] c=new byte[f.length][];for(int i=0;i<f.length;i++)c[i]=f[i].clone();return c;}
    public static void main(String[] args)throws Exception {
        byte[][] f=BleChunkBridge.split(CALL);
        s.ok(f.length==3&&f[0].length==20&&f[1].length==20&&f[2].length==20);
        s.eq(f[0],GameEndpointTest.hex("701000000001000100000001504c011000010800"));
        s.eq(f[1],GameEndpointTest.hex("7011000000010001000100020003000400000000"));
        s.eq(f[2],GameEndpointTest.hex("7012000000010001000000000000000000004a61"));
        for(byte[][] bad:new byte[][][]{new byte[][]{new byte[35]},new byte[][]{new byte[37]},new byte[][]{null},new byte[][]{new byte[36]}}){
            boolean threw=false;try{BleChunkBridge.split(bad[0]);}catch(IllegalArgumentException e){threw=true;}s.ok(threw);
        }
        s.ok(BleChunkBridge.matchesAck(ACK,1,1));
        s.ok(!BleChunkBridge.matchesAck(ACK,2,1)&&!BleChunkBridge.matchesAck(ACK,1,2));
        for(int n=0;n<32;n++)if(n!=7)s.ok(!BleChunkBridge.matchesAck(new byte[n],1,1));
        byte[] badAck=ACK.clone();badAck[6]=1;s.ok(!BleChunkBridge.matchesAck(badAck,1,1));
        s.pass("three exact 20-byte golden vectors, raw ACK correlation and malformed report guards");

        Rig r=new Rig(root(),1);r.open();r.untouched();
        s.none(r.full(f));r.untouched();
        s.ok(!r.b.approve(r.l,PEER,1,UNKNOWN,true));s.none(r.full(f));r.untouched();
        r.open();s.ok(!r.b.approve(r.l,PEER,1,ENCRYPTED_UNBONDED,true));r.untouched();
        r.open();r.approve();
        s.none(r.rx(f[0]));r.untouched();s.none(r.rx(f[1]));r.untouched();s.eq(r.rx(f[2]),ACK);
        s.eq(Files.readAllBytes(new File(r.dir,"0123456789AB-0001.bin").toPath()),CALL);s.ok(r.inbox()==1);
        s.pass("no writes before local approval, no early ACK, unchanged durable report and exact ACK");

        // Drop/reorder and duplicate/conflicting fragments; no partial write or ACK.
        r=new Rig(root(),1);r.open();r.approve();
        s.none(r.rx(f[1]));s.none(r.rx(f[2]));
        s.none(r.rx(f[0]));s.none(r.rx(f[2]));s.none(r.rx(f[1]));s.none(r.rx(f[2]));
        s.none(r.rx(f[0]));s.none(r.rx(f[1]));
        byte[] conflict=f[1].clone();conflict[8]^=1;
        s.none(r.rx(conflict));s.none(r.rx(f[2]));r.untouched();
        s.none(r.rx(f[0]));s.none(r.rx(f[1]));s.none(r.rx(f[1]));
        // identical first chunk restarts rather than inheriting old index 1
        s.none(r.rx(f[0]));s.none(r.rx(f[2]));r.untouched();
        byte[][] copied=cloned(f);s.none(r.rx(copied[0]));copied[0][8]^=1;s.none(r.rx(copied[1]));copied[1][8]^=1;s.eq(r.rx(copied[2]),ACK);
        s.none(r.rx(f[2]));s.eq(r.full(f),ACK);s.ok(r.inbox()==1);
        s.eq(r.full(GameEndpointTest.frame(16,1,new byte[8])),GameEndpointTest.hex("00000001000103"));
        s.eq(Files.readAllBytes(new File(r.dir,"0123456789AB-0001.bin").toPath()),CALL);
        s.pass("missing/out-of-order/conflict reset; exact duplicates and lost ACK whole-retry preserve legacy dedup");

        // Full payload must validate. Every single-bit corruption of any of 60 bytes is rejected.
        r=new Rig(root(),1);r.open();r.approve();
        for(int bit=0;bit<480;bit++){
            byte[][] damaged=cloned(f);damaged[bit/160][(bit%160)/8]^=1<<(bit%8);
            s.none(r.full(damaged));r.untouched();
        }
        for(int n=0;n<64;n++)if(n!=20){
            s.none(r.rx(f[0]));s.none(r.rx(new byte[n]));s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched();
        }
        s.none(r.rx(f[0]));s.none(r.rx(null));s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched();
        Random rand=new Random(19777);
        for(int i=0;i<2000;i++){byte[] random=new byte[rand.nextInt(33)];rand.nextBytes(random);s.none(r.rx(random));}
        r.untouched();s.eq(r.full(f),ACK);
        s.pass("480 single-bit carrier corruptions, malformed lengths and 2000 seeded garbage chunks fail closed");

        r=new Rig(root(),1);r.open();r.approve();s.none(r.rx(f[0]));r.now=1999;
        s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched(); // boundary exactly 2000
        s.none(r.rx(f[0]));long start=r.now-1;r.now=start+1000;s.none(r.rx(f[1]));r.now=start+1999;s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched(); // duplicate cannot reset age
        s.none(r.rx(f[0]));r.now+=2000;r.b.tick(r.l,PEER,1,ENCRYPTED_BONDED,true,r.now);s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched();
        s.none(r.rx(f[0]));r.now-=2;s.none(r.rx(f[1]));s.none(r.full(f));r.untouched(); // backwards local clock revokes
        r.open();r.approve();s.none(r.rx(f[0]));start=r.now-1;r.now=start+1998;s.none(r.rx(f[1]));s.eq(r.rx(f[2]),ACK);
        s.pass("fixed 2000ms partial deadline, timeout tick, no duplicate extension, backward clock revokes");

        r=new Rig(root(),1);r.open();r.approve();s.none(r.rx(f[0]));
        BleChunkBridge.Link old=r.l;r.open();r.approve();
        s.none(r.rx(f[1]));s.none(r.rx(f[2]));r.untouched();s.none(r.rx(f[0]));
        s.none(r.b.receive(old,PEER,1,UNKNOWN,false,0,f[2])); // stale callback must not affect new approved partial
        s.none(r.rx(f[1]));s.eq(r.rx(f[2]),ACK);s.ok(r.inbox()==1);
        for(int i=0;i<100;i++){
            r=new Rig(r.dir,1);r.open();s.none(r.full(f));r.approve();s.eq(r.full(f),ACK);s.ok(r.inbox()==1);
        }
        s.pass("disconnect/reopen wipes partial, stale callback harmless, 100 new approved instances preserve one event");

        r=new Rig(root(),1);r.open();r.approve();s.none(r.rx(f[0]));
        s.none(r.b.receive(r.l,OTHER,1,ENCRYPTED_BONDED,true,r.now++,f[1]));
        s.none(r.full(f));r.untouched();s.ok(!r.b.approve(r.l,PEER,1,ENCRYPTED_BONDED,true));
        r.open();r.approve();s.none(r.rx(f[0]));s.none(r.b.receive(r.l,PEER,2,ENCRYPTED_BONDED,true,r.now++,f[1]));s.none(r.full(f));r.untouched();
        for(ApprovedReportBridge.Security state:new ApprovedReportBridge.Security[]{UNKNOWN,CLEAR,ENCRYPTED_UNBONDED,null}){
            r.open();r.approve();s.none(r.rx(f[0]));s.none(r.b.receive(r.l,PEER,1,state,true,r.now++,f[1]));s.none(r.full(f));r.untouched();
        }
        r.open();r.approve();s.none(r.rx(f[0]));r.b.tick(r.l,PEER,1,ENCRYPTED_BONDED,false,r.now++);s.none(r.full(f));r.untouched();
        r.open();r.approve();s.none(r.rx(f[0]));r.b.revoke(r.l);s.none(r.full(f));r.untouched();
        s.pass("wrong peer/session, loss of security/foreground, explicit revoke erase partial and approval");

        // Actual long-message commit via original durable receiver, session rollover.
        r=new Rig(root(),1);r.open();r.approve();
        byte[] msg=("Pixsel Link – "+String.join("",Collections.nCopies(42,"hello 🌟 "))).getBytes(StandardCharsets.UTF_8);
        int n=(msg.length+9)/10;s.ok(msg.length<=500);
        for(int i=0;i<n;i++){s.ok(r.full(LongMessagesTest.packet(1,i+1,7,444,msg,i))[6]==2);s.ok(r.inbox()==0);}
        s.ok(r.full(LongMessagesTest.packet(1,n+1,7,444,msg,255))[6]==2);s.ok(r.inbox()==1);
        Rig r2=new Rig(r.dir,0xffffffffL);r2.open();r2.approve();s.none(r2.full(f));
        for(int i=0;i<n;i++)s.ok(r2.full(LongMessagesTest.packet(r2.session,65000+i,7,444,msg,i))[6]==2);
        byte[] committed=r2.full(LongMessagesTest.packet(r2.session,65535,7,444,msg,255));
        s.ok(BleChunkBridge.matchesAck(committed,r2.session,65535)&&committed[6]==2&&r2.inbox()==1);
        s.ok(new GameEndpoint(r.dir,256,r2.session).inbox().get(0).endsWith(new String(msg,StandardCharsets.UTF_8)));
        s.pass("long message exact UTF-8 commit, no partial inbox; uint32 session and uint16 sequence extremes, cross-session dedup");

        // I/O failure on full frame yields exception and lease revocation, never a fabricated ACK.
        r=new Rig(root(),1);r.open();r.approve();s.eq(r.full(f),ACK);
        Files.write(new File(r.dir,"0123456789AB-0001.bin").toPath(),new byte[]{0});
        boolean failed=false;try{r.full(f);}catch(IOException e){failed=true;}s.ok(failed);
        s.none(r.full(f));s.ok(!r.b.approve(r.l,PEER,1,ENCRYPTED_BONDED,true));
        s.pass("storage corruption propagates and revokes, no ACK for retry without new approval");
        System.out.println("PASS "+s.n+" BLE chunk bridge assertions; host simulation only");
    }
}

package com.pixsel.phototransfer;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.util.Arrays;
import java.nio.charset.StandardCharsets;
import static com.pixsel.phototransfer.ApprovedReportBridge.Security.*;

public final class ApprovedReportBridgeTest {
    private static final String PEER=GameEndpointTest.PEER, OTHER=GameEndpointTest.OTHER;
    private static final byte[] CALL=GameEndpointTest.hex("00000001504c011000010800000100020003000400000000000000000000000000004a61");
    private static final byte[] TEXT=GameEndpointTest.hex("00000001504c011100020f0048656c6c6f20517569636b53686f7400000000000000ed4e");
    private static int count;
    private static void ok(boolean b){count++;if(!b)throw new AssertionError("case "+count);}
    private static File root()throws IOException{return new File(Files.createTempDirectory("pl23-gate").toFile(),"inbox");}
    private static void noWrites(File dir){ok(!dir.exists());}
    private static byte[] rx(ApprovedReportBridge b, ApprovedReportBridge.Link l, byte[] raw)throws IOException{
        return b.receive(l,PEER,1,ENCRYPTED_BONDED,true,0x70,raw);
    }
    private static ApprovedReportBridge.Link openApproved(ApprovedReportBridge b,String peer,long session){
        ApprovedReportBridge.Link l=b.open(peer,session);ok(l!=null);
        ok(b.approve(l,peer,session,ENCRYPTED_BONDED,true));return l;
    }
    public static void main(String[] args)throws Exception{
        File dir=root();ApprovedReportBridge b=new ApprovedReportBridge(dir,8,1);
        ok(b.open("../evil",1)==null);ok(b.open(PEER,2)==null);
        ok(b.receive(null,PEER,1,ENCRYPTED_BONDED,true,0x70,CALL)==null);noWrites(dir);
        ApprovedReportBridge.Link l=b.open(PEER,1);ok(l!=null);
        ok(rx(b,l,CALL)==null);
        ok(!b.approve(l,OTHER,1,ENCRYPTED_BONDED,true));
        ok(!b.approve(l,PEER,2,ENCRYPTED_BONDED,true));
        ok(!b.approve(l,PEER,1,UNKNOWN,true));ok(!b.approve(l,PEER,1,null,true));
        ok(!b.approve(l,PEER,1,CLEAR,true));ok(!b.approve(l,PEER,1,ENCRYPTED_UNBONDED,true));
        ok(!b.approve(l,PEER,1,ENCRYPTED_BONDED,false));ok(rx(b,l,CALL)==null);noWrites(dir);
        ok(b.approve(l,PEER.toLowerCase(),1,ENCRYPTED_BONDED,true));
        ok(b.receive(l,OTHER,1,ENCRYPTED_BONDED,true,0x70,CALL)==null);
        // Wrong peer on a live lease revoked approval, not just one packet.
        ok(rx(b,l,CALL)==null);ok(!b.approve(l,PEER,1,ENCRYPTED_BONDED,true));noWrites(dir);
        l=openApproved(b,PEER,1);ok(b.receive(l,PEER,2,ENCRYPTED_BONDED,true,0x70,CALL)==null);
        ok(rx(b,l,CALL)==null);noWrites(dir);
        l=openApproved(b,PEER,1);ok(b.receive(l,PEER,1,ENCRYPTED_UNBONDED,true,0x70,CALL)==null);
        ok(rx(b,l,CALL)==null);noWrites(dir);
        l=openApproved(b,PEER,1);ok(b.receive(l,PEER,1,ENCRYPTED_BONDED,false,0x70,CALL)==null);
        ok(rx(b,l,CALL)==null);noWrites(dir);
        l=openApproved(b,PEER,1);
        ok(b.receive(l,PEER,1,ENCRYPTED_BONDED,true,0x71,CALL)==null);
        ok(rx(b,l,new byte[35])==null);ok(rx(b,l,new byte[37])==null);ok(rx(b,l,null)==null);
        byte[] bad=CALL.clone();bad[0]=1;ok(rx(b,l,bad)==null);
        bad=CALL.clone();bad[15]^=1;ok(rx(b,l,bad)==null);noWrites(dir);
        ok(Arrays.equals(rx(b,l,CALL),GameEndpointTest.hex("00000001000102")));
        ok(Arrays.equals(rx(b,l,TEXT),GameEndpointTest.hex("00000001000202")));
        ok(new GameEndpoint(dir,8,1).inbox().size()==2);
        File persisted=new File(dir,"0123456789AB-0001.bin");
        ok(Arrays.equals(Files.readAllBytes(persisted.toPath()),CALL));
        byte[] old=Files.readAllBytes(persisted.toPath());
        byte[] conflict=GameEndpointTest.frame(16,1,new byte[8]);
        ok(Arrays.equals(rx(b,l,conflict),GameEndpointTest.hex("00000001000103")));
        ok(Arrays.equals(Files.readAllBytes(persisted.toPath()),old));
        // A new transport connection/bridge instance always requires local approval.
        ApprovedReportBridge.Link stale=l;l=b.open(PEER,1);
        ok(rx(b,stale,CALL)==null);ok(rx(b,l,CALL)==null);
        ok(!b.approve(stale,PEER,1,ENCRYPTED_BONDED,true));
        b.revoke(stale);ok(b.approve(l,PEER,1,AUTHENTICATED_ENCRYPTED_BONDED,true));
        ok(rx(b,l,CALL)[6]==2);b.revoke(l);ok(rx(b,l,CALL)==null);
        for(int i=0;i<100;i++){
            b=new ApprovedReportBridge(dir,8,1);l=b.open(PEER,1);
            ok(rx(b,l,CALL)==null);ok(b.approve(l,PEER,1,ENCRYPTED_BONDED,true));
            ok(Arrays.equals(rx(b,l,CALL),GameEndpointTest.hex("00000001000102")));
        }
        ok(new GameEndpoint(dir,8,1).inbox().size()==2);
        ok(Arrays.equals(Files.readAllBytes(persisted.toPath()),old));
        // A different peer never inherits approval; only deliberate opening+approval.
        l=b.open(OTHER,1);ok(b.receive(l,OTHER,1,ENCRYPTED_BONDED,true,0x70,CALL)==null);
        ok(!b.approve(l,PEER,1,ENCRYPTED_BONDED,true));
        ok(b.approve(l,OTHER,1,ENCRYPTED_BONDED,true));
        ok(b.receive(l,OTHER,1,ENCRYPTED_BONDED,true,0x70,CALL)[6]==2);
        ok(new GameEndpoint(dir,8,1).inbox().size()==3);
        ok(Arrays.equals(Files.readAllBytes(new File(dir,"0123456789AC-0001.bin").toPath()),CALL));
        // Durable long-message event dedup across the existing Lab23 session transition.
        File longDir=root();byte[] msg="Pixsel Link • exact message".getBytes(StandardCharsets.UTF_8);
        int n=(msg.length+9)/10;
        b=new ApprovedReportBridge(longDir,8,1);l=openApproved(b,PEER,1);
        for(int i=0;i<n;i++)ok(rx(b,l,LongMessagesTest.packet(1,i+1,7,123,msg,i))[6]==2);
        ok(new GameEndpoint(longDir,8,1).inbox().isEmpty());
        ok(rx(b,l,LongMessagesTest.packet(1,n+1,7,123,msg,255))[6]==2);
        File longRecord=new File(longDir,"long/0123456789AB-0007-0000007B.msg");
        old=Files.readAllBytes(longRecord.toPath());
        b=new ApprovedReportBridge(longDir,8,2);ok(b.open(PEER,1)==null);l=openApproved(b,PEER,2);
        ok(b.receive(l,PEER,2,ENCRYPTED_BONDED,true,0x70,LongMessagesTest.packet(1,1,7,123,msg,0))==null);
        for(int i=0;i<n;i++)ok(b.receive(l,PEER,2,ENCRYPTED_BONDED,true,0x70,LongMessagesTest.packet(2,i+1,7,123,msg,i))[6]==2);
        byte[] ack=b.receive(l,PEER,2,ENCRYPTED_BONDED,true,0x70,LongMessagesTest.packet(2,n+1,7,123,msg,255));
        ok(Arrays.equals(ack,new byte[]{0,0,0,2,0,(byte)(n+1),2}));
        ok(Arrays.equals(Files.readAllBytes(longRecord.toPath()),old));
        ok(new GameEndpoint(longDir,8,2).inbox().size()==1);
        // Failure to read existing data propagates, no false acknowledgement.
        b=new ApprovedReportBridge(dir,8,1);l=openApproved(b,PEER,1);
        Files.write(persisted.toPath(),new byte[]{1});
        boolean failed=false;try{rx(b,l,CALL);}catch(IOException ex){failed=true;}ok(failed);
        System.out.println("PASS "+count+" approval bridge assertions; exact historical ACK and delivery journals retained");
    }
}

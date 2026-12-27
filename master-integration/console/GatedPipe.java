package com.pixsel.phototransfer;
import java.io.*;
/** Host simulation only: explicit local test approval and modeled encrypted/bonded state.
 * Never deploy this harness to a device, and never accept security state from peer input. */
public final class GatedPipe {
    public static void main(String[] args)throws Exception {
        if(args.length!=1)throw new IllegalArgumentException();
        final String peer=GameEndpointTest.PEER;
        ApprovedReportBridge b=new ApprovedReportBridge(new File(args[0]),256,1);
        ApprovedReportBridge.Link link=b.open(peer,1);
        BufferedReader in=new BufferedReader(new InputStreamReader(System.in));
        for(String l;(l=in.readLine())!=null;){
            if(l.equals("LOCAL_TEST_APPROVE")){
                System.out.println(b.approve(link,peer,1,ApprovedReportBridge.Security.ENCRYPTED_BONDED,true)?"APPROVED":"REJECTED");
            }else{
                byte[] ack=b.receive(link,peer,1,ApprovedReportBridge.Security.ENCRYPTED_BONDED,true,0x70,GameEndpointTest.hex(l));
                System.out.println(ack==null?"NO_ACK":GameEndpointTest.hex(ack));
            }
            System.out.flush();
        }
    }
}

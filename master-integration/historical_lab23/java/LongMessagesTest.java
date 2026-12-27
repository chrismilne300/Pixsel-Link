package com.pixsel.phototransfer;
import java.io.*;
import java.nio.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.zip.CRC32;
public final class LongMessagesTest {
 static final String PEER=GameEndpointTest.PEER;
 static void ok(boolean x){if(!x)throw new AssertionError();}
 static void pass(String s){System.out.println("PASS "+s);}
 static byte[] packet(long session,int seq,int game,long event,byte[] text,int index){int count=(text.length+9)/10;CRC32 c=new CRC32();c.update(text);byte[] part=index==255?new byte[0]:Arrays.copyOfRange(text,index*10,Math.min(text.length,index*10+10));ByteBuffer p=ByteBuffer.allocate(12+part.length);p.putShort((short)game).putInt((int)event).put((byte)index).put((byte)count).putInt((int)c.getValue()).put(part);byte[] r=GameEndpointTest.frame(index==255?25:24,seq,p.array());ByteBuffer.wrap(r).putInt((int)session);return r;}
 static int receive(GameEndpoint e,byte[] b)throws Exception{return e.receive(PEER,b)[6];}
 public static void main(String[] a)throws Exception{
  File f=Files.createTempDirectory("pl22").toFile();GameEndpoint e=new GameEndpoint(f,4);byte[] msg=("Milo – "+String.join("",Collections.nCopies(40,"hello 🌟 "))).getBytes(StandardCharsets.UTF_8);int n=(msg.length+9)/10;ok(msg.length<=500&&msg.length>22);
  for(int i=n-1;i>=1;i--)ok(receive(e,packet(1,n-i,7,123,msg,i))==2);ok(e.inbox().isEmpty());ok(receive(e,packet(1,n+1,7,123,msg,255))==3);pass("out-of-order fragments hidden; missing fragment blocks commit");
  e=new GameEndpoint(f,4);ok(receive(e,packet(1,n+2,7,123,msg,0))==2);ok(e.inbox().isEmpty());ok(receive(e,packet(1,n+3,7,123,msg,255))==2);ok(e.inbox().size()==1&&e.inbox().get(0).endsWith(new String(msg,StandardCharsets.UTF_8)));pass("restart resumes and commits exact UTF-8 text across fragment boundaries");
  e=new GameEndpoint(f,4,2);ok(e.receive(PEER,packet(1,1,7,123,msg,0))==null);for(int i=0;i<n;i++)ok(receive(e,packet(2,i+1,7,123,msg,i))==2);ok(receive(e,packet(2,n+1,7,123,msg,255))==2);ok(e.inbox().size()==1);pass("explicit new session, stale session rejected and stable event deduplication");
  byte[] other=msg.clone();other[0]^=1;ok(receive(e,packet(2,100,7,123,other,0))==3);ok(e.inbox().size()==1);pass("conflicting event identity rejected");
  byte[] small="hello world!".getBytes(StandardCharsets.UTF_8);byte[] corrupt=packet(2,101,7,124,small,0);corrupt[24]^=1;int crc=GameEndpoint.crc(corrupt,4,30);corrupt[34]=(byte)(crc>>8);corrupt[35]=(byte)crc;ok(receive(e,corrupt)==2);ok(receive(e,packet(2,102,7,124,small,1))==2);ok(receive(e,packet(2,103,7,124,small,255))==3);ok(e.inbox().size()==1);pass("whole-message CRC rejects corruption even when frame CRC is correct");
  byte[] invalid={(byte)255};ok(receive(e,packet(2,104,7,125,invalid,0))==2);ok(receive(e,packet(2,105,7,125,invalid,255))==3);pass("invalid complete UTF-8 rejected");
  byte[] max=new byte[500];Arrays.fill(max,(byte)'x');for(int i=0;i<50;i++)ok(receive(e,packet(2,200+i,7,126,max,i))==2);ok(receive(e,packet(2,250,7,126,max,255))==2);ok(e.inbox().size()==2);ok(receive(e,packet(2,251,7,127,small,0))==3);ok(receive(e,packet(2,252,7,126,max,255))==2);pass("500-byte maximum and bounded event storage");
  File path=new File(f,"long/0123456789AB-0007-0000007B.msg");byte[] raw=Files.readAllBytes(path.toPath());raw[5]^=1;Files.write(path.toPath(),raw);boolean fail=false;try{receive(e,packet(2,300,7,123,msg,255));}catch(IOException ex){fail=true;}ok(fail);pass("corrupt persistent record fails closed");
 }
}

package com.pixsel.phototransfer;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
public final class GameEndpointTest {
    static final String PEER="01:23:45:67:89:AB",OTHER="01:23:45:67:89:AC";
    static byte[] hex(String s){byte[] b=new byte[s.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(2*i,2*i+2),16);return b;}
    static String hex(byte[] b){if(b==null)return "-";StringBuilder s=new StringBuilder();for(byte v:b)s.append(String.format("%02x",v&255));return s.toString();}
    static void ok(boolean b){if(!b)throw new AssertionError();}
    static byte[] frame(int kind,int seq,byte[] payload){byte[] b=new byte[36];b[3]=1;b[4]=80;b[5]=76;b[6]=1;b[7]=(byte)kind;b[8]=(byte)(seq>>>8);b[9]=(byte)seq;b[10]=(byte)payload.length;System.arraycopy(payload,0,b,12,payload.length);int crc=GameEndpoint.crc(b,4,30);b[34]=(byte)(crc>>>8);b[35]=(byte)crc;return b;}
    static void check(String label){System.out.println("PASS "+label);}
    public static void main(String[] args)throws Exception {
      if(args.length==2&&args[0].equals("pipe")){GameEndpoint e=new GameEndpoint(new File(args[1]),256);BufferedReader r=new BufferedReader(new InputStreamReader(System.in));for(String l;(l=r.readLine())!=null;){System.out.println(hex(e.receive(PEER,hex(l))));System.out.flush();}return;}
      File path=Files.createTempDirectory("pl21-test").toFile();GameEndpoint e=new GameEndpoint(path,8);
      byte[] call=hex("00000001504c011000010800000100020003000400000000000000000000000000004a61");
      byte[] text=hex("00000001504c011100020f0048656c6c6f20517569636b53686f7400000000000000ed4e");
      ok(hex(e.receive(PEER,call)).equals("00000001000102"));ok(hex(e.receive(PEER,text)).equals("00000001000202"));ok(e.inbox().size()==2&&e.inbox().toString().contains("Hello QuickShot"));check("Lab20 recorded call/text reports and exact ACKs");
      for(int i=0;i<100;i++){e=new GameEndpoint(path,8);ok(hex(e.receive(PEER,call)).equals("00000001000102"));}ok(e.inbox().size()==2);check("100 retries across new endpoint instances, one call record");
      ok(e.receive(PEER,frame(16,1,new byte[8]))[6]==3);ok(e.inbox().size()==2);ok(e.receive(PEER,call)[6]==2);check("conflicting sequence rejected, original preserved");
      ok(e.receive(OTHER,call)[6]==2&&e.inbox().size()==3);check("dedup scoped to approved peer identity");
      for(int bit=0;bit<256;bit++){byte[] b=call.clone();b[4+bit/8]^=1<<(bit%8);ok(e.receive(PEER,b)==null);}check("all 256 single-bit frame errors rejected");
      byte[] wrong=call.clone();wrong[3]=2;ok(e.receive(PEER,wrong)==null&&e.receive(PEER,new byte[35])==null&&e.receive(PEER,null)==null);check("wrong session, truncated and null reports rejected");
      ok(e.receive(PEER,frame(17,3,"Milo – hello".getBytes(StandardCharsets.UTF_8)))[6]==2);ok(e.inbox().toString().contains("Milo – hello"));check("strict Unicode message decode");
      ok(e.receive(PEER,frame(17,4,new byte[]{(byte)255}))[6]==3);ok(e.receive(PEER,frame(16,5,new byte[7]))[6]==3);ok(e.receive(PEER,frame(99,6,new byte[]{1}))[6]==3);ok(e.inbox().size()==4);check("invalid UTF-8, call length and unknown command rejected");
      ok(e.receive(PEER,frame(17,7,new byte[0]))[6]==3);ok(e.receive(PEER,frame(17,8,new byte[]{65}))[6]==3);ok(e.receive(PEER,call)[6]==2);ok(e.inbox().size()==4);check("bounded journal refuses new events without evicting dedup history");
      boolean bad=false;try{e.receive("../evil",call);}catch(IllegalArgumentException x){bad=true;}ok(bad);check("peer key cannot escape journal directory");
      Files.write(new File(path,"0123456789AB-0001.bin").toPath(),new byte[]{1});bad=false;try{e.receive(PEER,call);}catch(IOException x){bad=true;}ok(bad);check("corrupt journal fails closed without false ACK");
      File unavailable=File.createTempFile("pl21-file",".tmp");bad=false;try{new GameEndpoint(unavailable,8).receive(PEER,call);}catch(IOException x){bad=true;}ok(bad);check("storage failure produces no delivered ACK");
    }
}

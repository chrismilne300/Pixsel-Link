package com.pixsel.phototransfer;
import java.io.*;
import java.nio.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;

/** Lab20-compatible endpoint. No Android dependencies, cellular calls, or SMS. */
public final class GameEndpoint {
    public static final int OUT=0x70, IN=0x71, LAB_SESSION=1;
    public static final byte[] DESCRIPTOR={6,0,(byte)255,9,1,(byte)161,1,(byte)133,0x70,9,2,0x15,0,0x26,(byte)255,0,0x75,8,(byte)0x95,36,(byte)0x91,2,(byte)0x85,0x71,9,3,0x75,8,(byte)0x95,7,(byte)0x81,2,(byte)0xc0};
    private final File dir; private final int capacity; private final LongMessages longMessages; private final long session;
    public GameEndpoint(File dir,int capacity){this(dir,capacity,LAB_SESSION);}
    public GameEndpoint(File dir,int capacity,long session){if(capacity<1||session<1||session>0xffffffffL)throw new IllegalArgumentException();this.dir=dir;this.capacity=capacity;this.session=session;this.longMessages=new LongMessages(new File(dir,"long"),capacity);}
    static int u(byte v){return v&255;}
    static int word(byte[] b,int p){return u(b[p])*256+u(b[p+1]);}
    static long number(byte[] b,int p){return ((long)word(b,p)<<16)|word(b,p+2);}
    static int crc(byte[] b,int start,int length){int c=65535;for(int i=start;i<start+length;i++){c^=u(b[i])<<8;for(int j=0;j<8;j++)c=((c<<1)^((c&32768)!=0?0x1021:0))&65535;}return c;}
    static boolean valid(byte[] raw){return valid(raw,LAB_SESSION);}
    static boolean valid(byte[] raw,long session){if(raw==null||raw.length!=36||number(raw,0)!=session||raw[4]!=0x50||raw[5]!=0x4c||raw[6]!=1||u(raw[10])>22||raw[11]!=0)return false;
        for(int i=12+u(raw[10]);i<34;i++)if(raw[i]!=0)return false;return crc(raw,4,30)==word(raw,34);}
    static String text(byte[] raw)throws CharacterCodingException{return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(raw,12,u(raw[10]))).toString();}
    static int outcome(byte[] raw){int n=u(raw[10]);if(u(raw[7])==16&&n==8)return 2;if(u(raw[7])==17&&n>0)try{text(raw);return 2;}catch(CharacterCodingException ignored){}return 3;}
    private static String peerKey(String peer){if(peer==null||!peer.matches("(?i)[0-9a-f]{2}(:[0-9a-f]{2}){5}"))throw new IllegalArgumentException("Bluetooth address required");return peer.replace(":", "").toUpperCase(Locale.ROOT);}
    private File[] entries()throws IOException{if(!dir.exists()&&!dir.mkdirs())throw new IOException("inbox directory");File[] list=dir.listFiles((d,n)->n.matches("[0-9A-F]{12}-[0-9A-F]{4}\\.bin"));if(list==null)throw new IOException("inbox unavailable");return list;}
    private static byte[] load(File f)throws IOException{byte[] b=Files.readAllBytes(f.toPath());if(!valid(b))throw new IOException("invalid journal record");return b;}
    private static byte[] ack(byte[] raw,int status){return new byte[]{raw[0],raw[1],raw[2],raw[3],raw[8],raw[9],(byte)status};}
    /** Only call after checking peer approval and foreground HID state. Null = no ACK. */
    public synchronized byte[] receive(String peer,byte[] raw)throws IOException{
        String key=peerKey(peer);if(!valid(raw,session))return null;raw=raw.clone();
        if(u(raw[7])==LongMessages.PART||u(raw[7])==LongMessages.COMMIT)return ack(raw,longMessages.accept(key,raw));
        if(session!=LAB_SESSION)return null; // legacy journal remains scoped to original session
        File[] list=entries();
        File target=new File(dir,key+String.format(Locale.ROOT,"-%04X.bin",word(raw,8)));
        if(target.exists()){byte[] old=load(target);return ack(raw,Arrays.equals(old,raw)?outcome(old):3);}
        if(list.length>=capacity)return ack(raw,3); // fail closed; never evict dedup records
        File tmp=File.createTempFile("pending-",".tmp",dir);
        try{try(FileOutputStream out=new FileOutputStream(tmp)){out.write(raw);out.getFD().sync();}Files.move(tmp.toPath(),target.toPath(),StandardCopyOption.ATOMIC_MOVE);}
        finally{if(tmp.exists())tmp.delete();}
        return ack(raw,outcome(raw));
    }
    public synchronized List<String> inbox()throws IOException{File[] files=entries();Arrays.sort(files,Comparator.comparingLong(File::lastModified).thenComparing(File::getName));List<String> items=new ArrayList<>();for(File f:files){byte[] b=load(f);if(outcome(b)!=2)continue;String label="["+f.getName().substring(0,12)+" #"+word(b,8)+"] ";if(u(b[7])==16)items.add(label+"Game call • game "+word(b,12)+", caller "+word(b,14)+", recording "+word(b,16)+", event "+word(b,18));else items.add(label+"Game text • "+text(b));}items.addAll(longMessages.inbox());return items;}
}

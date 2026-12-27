package com.pixsel.phototransfer;
import java.io.*;
import java.nio.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.CRC32;

/** Experimental bounded, durable fragment store; commit is distinct from fragment acceptance. */
public final class LongMessages {
    public static final int PART=0x18, COMMIT=0x19, MAX=500, CHUNK=10;
    private final File dir; private final int capacity;
    public LongMessages(File dir,int capacity){if(capacity<1)throw new IllegalArgumentException();this.dir=dir;this.capacity=capacity;}
    private static int u(byte x){return x&255;}
    private static int word(byte[] b,int p){return u(b[p])*256+u(b[p+1]);}
    private static long num(byte[] b,int p){return ((long)word(b,p)<<16)|word(b,p+2);}
    private static long crc(byte[] b){CRC32 c=new CRC32();c.update(b);return c.getValue();}
    private File[] files()throws IOException{if(!dir.exists()&&!dir.mkdirs())throw new IOException("long inbox directory");File[] f=dir.listFiles((d,n)->n.matches("[0-9A-F]{12}-[0-9A-F]{4}-[0-9A-F]{8}\\.msg"));if(f==null)throw new IOException("long inbox unavailable");return f;}
    private static final class Record {
        final int count; final long crc; final byte[][] parts; boolean committed;
        Record(int count,long crc){this.count=count;this.crc=crc;parts=new byte[count][];}
        byte[] joined(){ByteArrayOutputStream b=new ByteArrayOutputStream();for(byte[] p:parts){if(p==null)return null;b.write(p,0,p.length);}return b.toByteArray();}
        String text()throws CharacterCodingException{byte[] b=joined();if(b==null||crc(b)!=crc)return null;return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(b)).toString();}
    }
    private static Record load(File f)throws IOException{
        byte[] bytes=Files.readAllBytes(f.toPath());if(bytes.length<11||bytes.length>570||crc(Arrays.copyOf(bytes,bytes.length-4))!=num(bytes,bytes.length-4))throw new IOException("record checksum");
        try(DataInputStream in=new DataInputStream(new ByteArrayInputStream(bytes,0,bytes.length-4))){int version=in.readUnsignedByte(),count=in.readUnsignedByte(),flag=in.readUnsignedByte();long crc=Integer.toUnsignedLong(in.readInt());if(version!=1||count<1||count>50||flag>1)throw new IOException("record header");Record r=new Record(count,crc);r.committed=flag==1;for(int i=0;i<count;i++){int n=in.readUnsignedByte();if(n>10||(i<count-1&&n!=0&&n!=10))throw new IOException("record length");if(n>0){r.parts[i]=new byte[n];in.readFully(r.parts[i]);}}if(in.available()!=0||(r.committed&&r.text()==null))throw new IOException("record invalid");return r;}
    }
    private void save(File f,Record r)throws IOException{ByteArrayOutputStream b=new ByteArrayOutputStream();try(DataOutputStream o=new DataOutputStream(b)){o.writeByte(1);o.writeByte(r.count);o.writeByte(r.committed?1:0);o.writeInt((int)r.crc);for(byte[] p:r.parts){o.writeByte(p==null?0:p.length);if(p!=null)o.write(p);}o.flush();o.writeInt((int)crc(b.toByteArray()));}File tmp=File.createTempFile("pending-",".tmp",dir);try{try(FileOutputStream out=new FileOutputStream(tmp)){out.write(b.toByteArray());out.getFD().sync();}Files.move(tmp.toPath(),f.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);}finally{if(tmp.exists())tmp.delete();}}
    /** Input already frame-validated by GameEndpoint. 2 = fragment stored OR commit complete; 3 = rejected. */
    synchronized int accept(String peer,byte[] raw)throws IOException{
        int kind=u(raw[7]),n=u(raw[10]);if(n<12)return 3;
        int game=word(raw,12),index=u(raw[18]),count=u(raw[19]);long event=num(raw,14),checksum=num(raw,20);
        if(game==0||event==0||count<1||count>50)return 3;
        if(kind==PART){if(index>=count||n<13||n>22||(index<count-1&&n!=22))return 3;}else if(kind==COMMIT){if(index!=255||n!=12)return 3;}else return 3;
        File[] all=files();File f=new File(dir,peer+String.format(Locale.ROOT,"-%04X-%08X.msg",game,event));Record r;
        if(f.exists()){r=load(f);if(r.count!=count||r.crc!=checksum)return 3;}else{if(kind==COMMIT||all.length>=capacity)return 3;r=new Record(count,checksum);}
        if(kind==PART){byte[] part=Arrays.copyOfRange(raw,24,12+n);if(r.parts[index]!=null)return Arrays.equals(r.parts[index],part)?2:3;if(r.committed)return 3;r.parts[index]=part;save(f,r);return 2;}
        if(r.committed)return 2;try{if(r.text()==null)return 3;}catch(CharacterCodingException e){return 3;}r.committed=true;save(f,r);return 2;
    }
    synchronized List<String> inbox()throws IOException{File[] all=files();Arrays.sort(all,Comparator.comparingLong(File::lastModified).thenComparing(File::getName));List<String> result=new ArrayList<>();for(File f:all){Record r=load(f);if(r.committed)result.add("["+f.getName().replace(".msg","")+"] Game text • "+r.text());}return result;}
}

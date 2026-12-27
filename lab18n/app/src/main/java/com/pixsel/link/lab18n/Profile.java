package com.pixsel.link.lab18n;
import java.util.Arrays;
/** Platform-independent report and ATT value rules. Not a certified HOGP implementation. */
public final class Profile {
    private static final byte[] MAP = {
        0x05,0x01,0x09,0x05,(byte)0xa1,0x01,(byte)0x85,0x01,
        0x05,0x09,0x19,0x01,0x29,0x08,0x15,0x00,0x25,0x01,
        0x75,0x01,(byte)0x95,0x08,(byte)0x81,0x02,
        0x05,0x01,0x09,0x30,0x09,0x31,0x15,(byte)0x81,0x25,0x7f,
        0x75,0x08,(byte)0x95,0x02,(byte)0x81,0x02,(byte)0xc0
    };
    public static byte[] map(){return MAP.clone();}
    public static byte[] info(){return new byte[]{0x11,0x01,0x00,0x02};}
    public static byte[] reference(){return new byte[]{1,1};}
    public static byte[] neutral(){return new byte[]{0,0,0};}
    public static final int SCAN=0x0c, PRIVATE=0x0d, JOINT=0x0e;
    public static byte[] marker(int mode){
        if(mode!=SCAN&&mode!=PRIVATE&&mode!=JOINT)throw new IllegalArgumentException("bad diagnostic mode");
        return new byte[]{0x18,(byte)mode};
    }
    public static final int FRAME_SIZE=12;
    // Session-local diagnostic echo. Not a production protocol, security or device identifier.
    public static byte[] echo(byte[] req){
        if(req==null||req.length!=FRAME_SIZE||req[0]!=0x50||req[1]!=0x4c||req[2]!=0x4e||req[3]!=0x01)return null;
        byte[] out=req.clone();out[3]=(byte)0x81;return out;
    }
    public static final class Session {
        private byte[] previous, response;
        public boolean accept(byte[] req){
            byte[] e=echo(req);
            if(e==null||Arrays.equals(req,previous))return false;
            previous=req.clone();response=e;return true;
        }
        public byte[] response(){return response==null?null:response.clone();}
        public void reset(){previous=null;response=null;}
    }
    public static byte[] slice(byte[] v,int offset,int mtu){
        if(v==null||offset<0||offset>v.length||mtu<23||mtu>517) return null;
        return Arrays.copyOfRange(v,offset,Math.min(v.length,offset+mtu-1));
    }
    public static int ccc(byte[] v){return v!=null&&v.length==2&&v[1]==0&&(v[0]==0||v[0]==1)?v[0]:-1;}
    public static int control(byte[] v){return v!=null&&v.length==1&&(v[0]==0||v[0]==1)?v[0]:-1;}
    private Profile(){}
}

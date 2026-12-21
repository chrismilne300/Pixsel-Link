package com.pixsel.link.lab18m;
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
    public static byte[] privateValue(){return new byte[]{0x18,0x0b};}
    public static byte[] slice(byte[] v,int offset,int mtu){
        if(v==null||offset<0||offset>v.length||mtu<23||mtu>517) return null;
        return Arrays.copyOfRange(v,offset,Math.min(v.length,offset+mtu-1));
    }
    public static int ccc(byte[] v){return v!=null&&v.length==2&&v[1]==0&&(v[0]==0||v[0]==1)?v[0]:-1;}
    public static int control(byte[] v){return v!=null&&v.length==1&&(v[0]==0||v[0]==1)?v[0]:-1;}
    private Profile(){}
}

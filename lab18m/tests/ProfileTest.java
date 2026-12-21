package com.pixsel.link.lab18m;
import java.util.Arrays;
public class ProfileTest {
    private static int n;
    private static void check(boolean b){n++;if(!b)throw new AssertionError("case "+n);}
    public static void main(String[] a){
        byte[] m=Profile.map();int bytes=0,id=0,size=0,count=0;
        for(int i=0;i<m.length;){int tag=m[i++]&255;int len=tag&3;if(len==3)len=4;int v=0;for(int j=0;j<len;j++)v|=(m[i++]&255)<<(8*j);
            if(tag==0x85)id=v;if(tag==0x75)size=v;if(tag==0x95)count=v;if(tag==0x81)bytes+=size*count;
        }
        check(id==1);check(bytes==24);check(Profile.neutral().length==3);check(Arrays.equals(Profile.reference(),new byte[]{1,1}));
        check(Profile.slice(m,0,23).length==22);check(Profile.slice(m,22,23).length==m.length-22);
        check(Profile.slice(m,m.length,23).length==0);check(Profile.slice(m,m.length+1,23)==null);
        check(Profile.slice(m,-1,23)==null);check(Profile.slice(m,0,22)==null);
        check(Profile.ccc(new byte[]{1,0})==1);check(Profile.ccc(new byte[]{0,0})==0);check(Profile.ccc(new byte[]{2,0})==-1);check(Profile.ccc(new byte[]{1,1})==-1);check(Profile.ccc(null)==-1);
        check(Profile.control(new byte[]{0})==0);check(Profile.control(new byte[]{1})==1);check(Profile.control(new byte[]{2})==-1);
        check(Profile.privateValue()[1]==0x0b);m[0]=0;check(Profile.map()[0]==5);
        System.out.println("PASS "+n+" host assertions; report ID 1, 24-bit payload, "+Profile.map().length+"-byte report map");
    }
}

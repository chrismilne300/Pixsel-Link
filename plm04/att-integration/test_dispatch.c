#include "att_dispatch.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void put16(uint8_t *p,uint16_t x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);}
static void put32(uint8_t *p,uint32_t x){put16(p,(uint16_t)x);put16(p+2,(uint16_t)(x>>16));}
static pl04_rsp write_att(pl04_ctx *s,uint16_t conn,uint16_t attr,const uint8_t *v,size_t n){
    uint8_t p[64];assert(n<=sizeof(p)-2);put16(p,attr);memcpy(p+2,v,n);
    return pl04_dispatch(s,conn,0x12,p,n+2);
}
static void expect(pl04_rsp r,uint8_t op,uint8_t n){
    assert(r.handled && r.opcode==op && r.len==n);
}
static void error(pl04_rsp r,uint8_t code){expect(r,1,4);assert(r.data[3]==code);}
static void discovery(pl04_ctx *s){
    uint8_t req[]={0x01,0x00,0xff,0xff,0x00,0x28};
    assert(!pl04_dispatch(s,1,0x10,req,6).handled);
    req[0]=0x59; pl04_rsp r=pl04_dispatch(s,1,0x10,req,6);
    expect(r,0x11,21);assert(r.data[0]==20 && r.data[1]==0x60 && r.data[3]==0x64 && r.data[5]==0 && r.data[6]==0x9b);
    req[0]=0x60;req[2]=0x64;req[3]=0;req[4]=3;
    r=pl04_dispatch(s,1,0x08,req,6);expect(r,9,22);assert(r.data[1]==0x61 && r.data[3]==0x0a && r.data[4]==0x62 && r.data[6]==1);
    req[0]=0x62;r=pl04_dispatch(s,1,0x08,req,6);expect(r,9,22);assert(r.data[1]==0x63 && r.data[3]==0x08 && r.data[4]==0x64 && r.data[6]==2);
    req[0]=0x64;error(pl04_dispatch(s,1,0x08,req,6),0x0a);
    r=pl04_dispatch(s,1,4,req,4);expect(r,5,19);assert(r.data[0]==2 && r.data[3]==2);
    req[0]=0x61;r=pl04_dispatch(s,1,4,req,4);expect(r,5,5);assert(r.data[0]==1 && r.data[3]==3);
    for(unsigned h=0x40;h<=0x58;h++){
        req[0]=(uint8_t)h;
        assert(!pl04_dispatch(s,1,0x12,req,6).handled);
        assert(!pl04_dispatch(s,1,0x0a,req,2).handled);
        assert(!pl04_dispatch(s,1,0x16,req,6).handled);
    }
    req[0]=0x64;error(pl04_dispatch(s,1,0x16,req,4),6);
    r=pl04_dispatch(s,1,0x52,req,4);expect(r,0,0);
    assert(!pl04_dispatch(s,1,0x18,req,1).handled); /* stock execute unmodified */
    req[0]=0x62;r=pl04_dispatch(s,1,0x0a,req,2);expect(r,0x0b,18);
    assert(r.data[0]==1);
    for(int i=1;i<18;i++)assert(!r.data[i]);
}
int main(void){
    pl04_ctx s;pl04_init(&s);discovery(&s);
    uint8_t data[4096],b[15],w[20],c[9],status[18];
    for(size_t i=0;i<sizeof(data);i++)data[i]=(uint8_t)(i*17^i>>4);
    error(write_att(&s,2,PL04_CONTROL,b,15),8);
    assert(!pl04_arm(&s,1,1,false,true));assert(!pl04_arm(&s,1,1,true,false));
    size_t chunks=0;
    for(uint32_t n=1;n<=4096;n++){
        uint32_t lease=n,event=42;
        assert(pl04_arm(&s,1,lease,true,true));
        assert(!pl04_arm(&s,2,lease+1,true,true));
        pl04_status(&s,2,status);assert(status[0]==1);for(int i=1;i<18;i++)assert(!status[i]);
        pl04_status(&s,1,status);assert(status[1]==1);
        b[0]=1;put32(b+1,lease);put32(b+5,event);put16(b+9,(uint16_t)n);put32(b+11,pl_ram_crc32(data,n));
        error(write_att(&s,2,PL04_CONTROL,b,15),8);
        error(write_att(&s,1,PL04_CONTROL,b,14),0x0d);
        expect(write_att(&s,1,PL04_CONTROL,b,15),0x13,0);
        expect(write_att(&s,1,PL04_CONTROL,b,15),0x13,0);
        put32(w,lease);put32(w+4,event);
        for(uint32_t off=0;off<n;off+=10){
            size_t k=n-off;if(k>10)k=10;
            put16(w+8,(uint16_t)off);memcpy(w+10,data+off,k);
            expect(write_att(&s,1,PL04_DATA,w,10+k),0x13,0);
            expect(write_att(&s,1,PL04_DATA,w,10+k),0x13,0);
            w[10]^=1;error(write_att(&s,1,PL04_DATA,w,10+k),0x81);w[10]^=1;
            chunks++;
        }
        c[0]=2;put32(c+1,lease);put32(c+5,event);
        expect(write_att(&s,1,PL04_CONTROL,c,9),0x13,0);
        expect(write_att(&s,1,PL04_CONTROL,c,9),0x13,0);
        assert(!memcmp(s.box.bytes,data,n));pl04_status(&s,1,status);assert(status[1]==3);
        pl04_disconnect(&s,2);assert(s.armed);
        pl04_disconnect(&s,1);assert(!s.armed && s.box.lease==0);
        assert(!pl04_arm(&s,1,lease,true,true));
        error(write_att(&s,1,PL04_CONTROL,c,9),8);
    }
    assert(pl04_arm(&s,1,4097,true,true));c[0]=3;put32(c+1,4097);put32(c+5,0);
    expect(write_att(&s,1,PL04_CONTROL,c,9),0x13,0);assert(!s.armed);
    printf("PASS 4096 full wire transfers; %zu data chunks; stock dispatch and ownership guards; sizeof(ctx)=%zu\n",chunks,sizeof(s));
    return 0;
}

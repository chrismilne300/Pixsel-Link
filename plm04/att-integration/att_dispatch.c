#include "att_dispatch.h"
#include <string.h>
#define STOCK_LAST 0x0058u
static const uint8_t service_uuid[16]={0x00,0x9b,0x79,0x76,0xa1,0x2f,0x4b,0x31,0xb0,0xfa,0x80,0x51,0x56,0x0f,0x83,0x56};
static uint16_t get16(const uint8_t *p){return (uint16_t)(p[0] | ((uint16_t)p[1]<<8));}
static void put16(uint8_t *p,uint16_t n){p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static bool ours(uint16_t h){return h>=PL04_SERVICE && h<=PL04_DATA;}
static pl04_rsp rsp(uint8_t code,uint8_t n){pl04_rsp r={0};r.handled=true;r.opcode=code;r.len=n;return r;}
static pl04_rsp err(uint8_t op,uint16_t h,uint8_t e){
    pl04_rsp r=rsp(0x01,4);r.data[0]=op;put16(r.data+1,h);r.data[3]=e;return r;
}
static void uuid(uint8_t *dest,uint8_t ix){memcpy(dest,service_uuid,16);dest[0]=ix;}
static void decl(uint8_t *p,uint16_t h){
    p[0]=h==PL04_CONTROL_DECL?0x0a:0x08;
    put16(p+1,(uint16_t)(h+1));uuid(p+3,h==PL04_CONTROL_DECL?1:2);
}
pl04_rsp pl04_dispatch(pl04_ctx *ctx,uint16_t connection,uint8_t op,const uint8_t *p,size_t n){
    pl04_rsp pass={0};
    if(!p || n<2)return pass;
    uint16_t h=get16(p);
    if(op==0x10 || op==0x06 || op==0x08 || op==0x04){
        if(n<4)return pass;
        uint16_t end=get16(p+2);
        /* Preserve stock discovery. Only handle ranges wholly above the stock table.
         * Find By Type Value is the exception when the exact private UUID is requested. */
        bool target_find=op==0x06 && n==22 && get16(p+4)==0x2800 &&
            memcmp(p+6,service_uuid,16)==0 && h<=PL04_SERVICE && end>=PL04_DATA;
        if(!target_find && h<=STOCK_LAST)return pass;
        if(h>PL04_DATA || end<PL04_SERVICE)return pass;
        if(end<h)return err(op,h,0x01);
        if(op==0x10){
            if(n!=6 || get16(p+4)!=0x2800)return err(op,h,0x0a);
            if(h>PL04_SERVICE || end<PL04_DATA)return err(op,h,0x0a);
            pl04_rsp r=rsp(0x11,21);r.data[0]=20;put16(r.data+1,PL04_SERVICE);
            put16(r.data+3,PL04_DATA);uuid(r.data+5,0);return r;
        }
        if(op==0x06){
            if(!target_find)return err(op,h,0x0a);
            pl04_rsp r=rsp(0x07,4);put16(r.data,PL04_SERVICE);put16(r.data+2,PL04_DATA);return r;
        }
        if(op==0x08){
            if(n!=6 || get16(p+4)!=0x2803)return err(op,h,0x0a);
            uint16_t d=h<=PL04_CONTROL_DECL?PL04_CONTROL_DECL:PL04_DATA_DECL;
            if(d<h || d>end || d>PL04_DATA_DECL)return err(op,h,0x0a);
            pl04_rsp r=rsp(0x09,22);r.data[0]=21;put16(r.data+1,d);decl(r.data+3,d);return r;
        }
        if(n!=4)return err(op,h,0x04);
        uint16_t d=h<PL04_SERVICE?PL04_SERVICE:h;
        if(d>end || d>PL04_DATA)return err(op,h,0x0a);
        bool short_uuid=d==PL04_SERVICE || d==PL04_CONTROL_DECL || d==PL04_DATA_DECL;
        pl04_rsp r=rsp(0x05,short_uuid?5:19);r.data[0]=short_uuid?1:2;
        put16(r.data+1,d);
        if(short_uuid)put16(r.data+3,d==PL04_SERVICE?0x2800:0x2803);
        else uuid(r.data+3,d==PL04_CONTROL?1:2);
        return r;
    }
    if(!ours(h))return pass;
    switch(op){
        case 0x0a: /* read */
            if(n!=2)return err(op,h,0x04);
            if(h==PL04_CONTROL){pl04_rsp r=rsp(0x0b,PL04_STATUS_SIZE);pl04_status(ctx,connection,r.data);return r;}
            if(h==PL04_SERVICE){pl04_rsp r=rsp(0x0b,16);uuid(r.data,0);return r;}
            if(h==PL04_CONTROL_DECL || h==PL04_DATA_DECL){pl04_rsp r=rsp(0x0b,19);decl(r.data,h);return r;}
            return err(op,h,0x02);
        case 0x12: { /* write request */
            if(h!=PL04_CONTROL && h!=PL04_DATA)return err(op,h,0x03);
            uint8_t e=pl04_write(ctx,connection,h,p+2,n-2);
            return e?err(op,h,e):rsp(0x13,0);
        }
        case 0x0c: return err(op,h,0x0b); /* read blob unsupported, no cursor */
        case 0x16: return err(op,h,0x06); /* private prepare not supported */
        case 0x52: case 0xd2: return rsp(0,0); /* ignore command, no response */
        default: return pass; /* unknown methods are stock's responsibility */
    }
}

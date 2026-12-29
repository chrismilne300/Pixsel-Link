#include "readback.h"
#include <string.h>
static uint16_t get16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t get32(const uint8_t*p){return (uint32_t)get16(p)|((uint32_t)get16(p+2)<<16);}
static void put16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t*p,uint32_t v){put16(p,(uint16_t)v);put16(p+2,(uint16_t)(v>>16));}
static pl04_rsp reply(uint8_t op,uint8_t n){pl04_rsp r={0};r.handled=true;r.opcode=op;r.len=n;return r;}
static pl04_rsp error(uint8_t op,uint16_t h,uint8_t e){pl04_rsp r=reply(1,4);r.data[0]=op;put16(r.data+1,h);r.data[3]=e;return r;}
void rb_reset(rb_cursor*r){memset(r,0,sizeof(*r));}
static bool authorized(const pl04_ctx*c,uint16_t conn){return c->armed&&c->handle==conn&&c->box.lease&&c->box.state==PL_RAM_READY;}
pl04_rsp rb_dispatch(rb_cursor*r,pl04_ctx*c,uint16_t conn,uint8_t op,const uint8_t*p,size_t n){
 if(!p||n<2)return pl04_dispatch(c,conn,op,p,n);
 uint16_t h=get16(p);
 /* Private value handling only. No new service registration. */
 if(op!=0x12&&op!=0x0a&&op!=0x52&&op!=0xd2&&op!=0x16&&op!=0x0c)return pl04_dispatch(c,conn,op,p,n);
 if(h!=RB_SELECT&&h!=RB_VALUE)return pl04_dispatch(c,conn,op,p,n);
 if(op==0x12){
  if(h!=RB_SELECT)return error(op,h,3);
  if(!authorized(c,conn))return error(op,h,8);
  rb_reset(r);
  if(n!=12)return error(op,h,0x0d);
  uint32_t lease=get32(p+2),event=get32(p+6);uint16_t off=get16(p+10);
  if(lease!=c->box.lease||event!=c->box.event)return error(op,h,8);
  if(off>=c->box.total)return error(op,h,7);
  r->lease=lease;r->event=event;r->offset=off;r->connection=conn;r->valid=true;return reply(0x13,0);
 }
 if(op==0x0a){
  if(n!=2)return error(op,h,4);
  if(h!=RB_VALUE)return error(op,h,2);
  if(!authorized(c,conn)||!r->valid||r->connection!=conn||r->lease!=c->box.lease||r->event!=c->box.event||r->offset>=c->box.total)return error(op,h,8);
  uint16_t k=(uint16_t)(c->box.total-r->offset);if(k>10)k=10;
  pl04_rsp out=reply(0x0b,(uint8_t)(10+k));put32(out.data,r->lease);put32(out.data+4,r->event);put16(out.data+8,r->offset);
  if(pl_ram_read(&c->box,r->lease,r->event,r->offset,out.data+10,k)!=PL_RAM_OK)return error(op,h,8);
  return out;
 }
 if(op==0x52||op==0xd2)return reply(0,0);
 if(op==0x16)return error(op,h,6);
 return error(op,h,0x0b);
}

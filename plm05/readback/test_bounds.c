#include "readback.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void p16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void p32(uint8_t*p,uint32_t v){p16(p,(uint16_t)v);p16(p+2,(uint16_t)(v>>16));}
static pl04_rsp sel(rb_cursor*r,pl04_ctx*c,uint16_t conn,uint32_t lease,uint32_t event,uint16_t off){uint8_t p[12];p16(p,RB_SELECT);p32(p+2,lease);p32(p+6,event);p16(p+10,off);return rb_dispatch(r,c,conn,0x12,p,12);}
static pl04_rsp get(rb_cursor*r,pl04_ctx*c,uint16_t conn){uint8_t p[2];p16(p,RB_VALUE);return rb_dispatch(r,c,conn,0x0a,p,2);}
static void err(pl04_rsp r){assert(r.handled&&r.opcode==1&&r.len==4);}
static void setup(pl04_ctx*c,uint32_t lease,uint16_t n,const uint8_t*data){
 assert(pl04_arm(c,1,lease,true,true));assert(pl_ram_begin(&c->box,lease,9,n,pl_ram_crc32(data,n))==PL_RAM_OK);
 for(uint16_t i=0;i<n;){uint16_t k=n-i;if(k>10)k=10;assert(pl_ram_write(&c->box,lease,9,i,data+i,k)==PL_RAM_OK);i+=k;}
 assert(pl_ram_commit(&c->box,lease,9)==PL_RAM_OK);
}
int main(void){
 pl04_ctx c;rb_cursor cursor;pl04_init(&c);rb_reset(&cursor);
 uint8_t data[4096];for(size_t i=0;i<sizeof(data);i++)data[i]=(uint8_t)(i^i>>4);
 unsigned count=0;
 for(unsigned len=1;len<=4096;len++){
  setup(&c,len,(uint16_t)len,data);err(get(&cursor,&c,1)); // old selector rejected
  err(sel(&cursor,&c,2,len,9,0));err(sel(&cursor,&c,1,len,9,(uint16_t)len));
  uint16_t off=(uint16_t)(len-1);assert(sel(&cursor,&c,1,len,9,off).opcode==0x13);
  pl04_rsp v=get(&cursor,&c,1);assert(v.opcode==0x0b&&v.len==11&&v.data[10]==data[off]);
  err(get(&cursor,&c,2));pl04_rsp again=get(&cursor,&c,1);assert(again.len==v.len&&!memcmp(again.data,v.data,v.len));
  assert(!memcmp(c.box.bytes,data,len));pl04_disconnect(&c,1);err(get(&cursor,&c,1));count++;
 }
 for(unsigned h=0x40;h<=0x64;h++){
  uint8_t b[2];p16(b,(uint16_t)h);
  pl04_rsp a=pl04_dispatch(&c,1,0x0a,b,2),v=rb_dispatch(&cursor,&c,1,0x0a,b,2);
  assert(a.handled==v.handled&&a.opcode==v.opcode&&a.len==v.len&&!memcmp(a.data,v.data,a.len));
 }
 printf("PASS %u readback length/lease/revocation cases and stock/PLM04 read passthrough\n",count);
}

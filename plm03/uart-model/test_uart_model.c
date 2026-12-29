#include "uart_model.h"
#include "../../master-integration/console/pl_client.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
static WGPolicy policy(void){return (WGPolicy){WG_PORT2,WG_PRIVATE,0,1,1,1,1,1};}
static unsigned scenarios,slots,reports;
static void direct(Transport *t,const uint8_t *tx,uint8_t *rx,uint32_t *tm){
 for(unsigned j=0;j<SLOT;j++){
  uint8_t r=0;
  for(unsigned b=8;b--!=0;){uint8_t p=(tx[j]&(1u<<b))?0x20:0;tr_write(t,p,++*tm);tr_write(t,p|0x40,++*tm);r=(uint8_t)((r<<1)|!!(tr_read(t)&0x10));}
  rx[j]=r;
 }
}
static void exchange(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t *now,const uint8_t *tx,uint8_t *rx,uint32_t char_us){
 for(unsigned j=0;j<SLOT;j++){assert(um_feed(u,t,p,*now+=char_us,tx[j]));}
 ++slots;
 for(unsigned j=0;j<SLOT;j++){assert(um_take(u,t,p,*now+=char_us,&rx[j]));}
}
static void equivalent(void){
 UartModel u;WGTicket ticket;WGPolicy p=policy();Transport old;
 uint64_t now=UINT64_C(0xffff0000);uint32_t tm=0;
 uint8_t tx[SLOT],rx[SLOT],ref[SLOT],input[8]={0};
 um_init(&u);assert(um_open(&u,&p,123,now,&ticket));assert(tr_start(&old,123));
 for(unsigned i=0;i<100;i++){
  if(i%5==0)pl_frame(tx,0x13,0,0,0);
  else if(i%5==1)pl_frame(tx,CALL,(uint16_t)(i/5+1),input,sizeof input);
  else if(i%5==2)pl_frame(tx,POLL,0,0,0);
  else if(i%5==3)pl_frame(tx,0x12,(uint16_t)(i/5+1),0,0);
  else pl_frame(tx,0xab,0,0,0);
  exchange(&u,ticket,&p,&now,tx,rx,2084);
  direct(&old,tx,ref,&tm);
  assert(!memcmp(rx,ref,SLOT));assert(u.gate.transport.count==old.count&&u.gate.transport.accepted==old.accepted);
  scenarios++;
 }
}
static void transfer(unsigned n,unsigned delay,uint32_t char_us){
 PLClient c={0};UartModel u;WGTicket t;WGPolicy p=policy();
 uint64_t now=0;
 uint8_t msg[500],rx[SLOT],tx[SLOT],report[PL19_OUT_LEN],copy[500]={0};
 unsigned pos=0,parts=0,commits=0,cycles=0,wait=0;
 for(unsigned i=0;i<n;i++)msg[i]=(uint8_t)(i*31u+11u);
 um_init(&u);assert(um_open(&u,&p,0x12345678,now,&t));assert(plc_begin(&c,0x12345678,7,12345,msg,(uint16_t)n));
 while(c.state==PLC_SENDING&&cycles++<5000){
  if(um_report(&u,t,&p,now,report)&&wait++>=delay){
   const uint8_t *f=report+4;uint8_t ack[7];
   assert(pl_valid(f)&&f[8]==0&&f[9]==7&&f[14]==(f[3]==0x18?parts:255));
   assert(f[15]==(n+9)/10);
   if(f[3]==0x18){unsigned k=f[6]-12;assert(pos+k<=n);memcpy(copy+pos,f+20,k);pos+=k;parts++;}
   else {assert(f[3]==0x19);commits++;}
   memcpy(ack,report,4);memcpy(ack+4,report+8,2);ack[6]=2;assert(um_ack(&u,t,&p,now,ack,7));reports++;wait=0;
  }
  assert(plc_next(&c,tx));exchange(&u,t,&p,&now,tx,rx,char_us);assert(plc_complete(&c,1,rx));
 }
 assert(c.state==PLC_DONE&&pos==n&&!memcmp(copy,msg,n)&&commits==1&&parts==(n+9)/10);
 assert(now<WG_LEASE_US);scenarios++;printf("PASS binary %u bytes, %u slots, model %u ms\n",n,cycles,((unsigned)now)/1000u);
}
static void faults(void){
 WGPolicy p=policy(),bad=p;bad.native_mask=1;
 uint8_t tx[SLOT],byte,report[PL19_OUT_LEN],msg[]={7};
 pl_frame(tx,TEXT,1,msg,1);
 UartModel u;WGTicket t,old;uint64_t now;
 /* Refuse all stock ownership and corruption before a full slot is dispatched. */
 for(unsigned i=0;i<SLOT*8;i++){
  um_init(&u);assert(!um_open(&u,&bad,1,0,&t));assert(um_open(&u,&p,1,0,&t));
  for(unsigned j=0;j<SLOT;j++){uint8_t v=tx[j];if(j==i/8)v^=(uint8_t)(1u<<(i%8));assert(um_feed(&u,t,&p,j,v)==(j!=SLOT-1));}
  assert(!u.gate.active&&u.gate.transport.accepted==0);scenarios++;
 }
 /* Withdraw authority at every request/reply byte boundary, including first/last. */
 for(unsigned i=0;i<=SLOT*2;i++){
  um_init(&u);now=0;assert(um_open(&u,&p,1,now,&t));
  unsigned n=i<SLOT?i:SLOT;
  for(unsigned j=0;j<n;j++)assert(um_feed(&u,t,&p,++now,tx[j]));
  for(unsigned j=SLOT;j<i;j++)assert(um_take(&u,t,&p,++now,&byte));
  assert(!um_tick(&u,t,&bad,++now)&&!u.gate.active);
  byte=99;assert(!um_take(&u,t,&p,now,&byte)&&byte==0);
  assert(!um_report(&u,t,&p,now,report)&&!u.gate.transport.count);
  old=t;assert(um_open(&u,&p,2,++now,&t));
  assert(!um_feed(&u,old,&p,now,tx[0])&&u.gate.active&&u.received==0);
  assert(!um_fault(&u,old)&&u.gate.active);
  assert(um_fault(&u,t));scenarios++;
 }
 /* No pipelining, idle timeout, absolute phase timeout and lease limit. */
 um_init(&u);now=0;assert(um_open(&u,&p,1,now,&t));
 for(unsigned j=0;j<SLOT;j++)assert(um_feed(&u,t,&p,++now,tx[j]));
 assert(!um_feed(&u,t,&p,++now,tx[0])&&!u.gate.active);scenarios++;
 assert(um_open(&u,&p,2,++now,&t));assert(um_feed(&u,t,&p,now,tx[0]));
 now+=UM_GAP_US;assert(!um_tick(&u,t,&p,now)&&!u.gate.active);scenarios++;
 assert(um_open(&u,&p,3,++now,&t));assert(um_feed(&u,t,&p,now,tx[0]));
 for(unsigned j=1;j<12;j++)assert(um_feed(&u,t,&p,now+=45000,tx[j]));
 now+=45000;assert(!um_tick(&u,t,&p,now)&&!u.gate.active);scenarios++;
 assert(um_open(&u,&p,4,++now,&t));now+=WG_LEASE_US;assert(!um_tick(&u,t,&p,now));scenarios++;
 assert(um_open(&u,&p,5,++now,&t));assert(!um_tick(&u,t,&p,now-1));scenarios++;
 assert(um_open(&u,&p,6,++now,&t));for(unsigned j=0;j<SLOT;j++)assert(um_feed(&u,t,&p,++now,tx[j]));
 now+=UM_GAP_US;assert(!um_take(&u,t,&p,now,&byte)&&!u.gate.active);scenarios++;
}
int main(void){
 equivalent();transfer(1,0,8334);transfer(484,4,2084);transfer(500,0,2084);faults();
 printf("PLM03 UART MODEL PASS %u scenarios, %u request/reply slots, %u endpoint reports\n",scenarios,slots,reports);
 printf("UartModel state %u bytes\n",(unsigned)sizeof(UartModel));return 0;
}

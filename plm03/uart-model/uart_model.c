#include "uart_model.h"
#include <string.h>
static void clear_phase(UartModel *u){
 memset(u->rx,0,sizeof u->rx);memset(u->tx,0,sizeof u->tx);
 u->received=0;u->sent=0;u->reply=0;u->phase_start=0;u->last_byte=0;
}
void um_init(UartModel *u){if(u)memset(u,0,sizeof *u);}
int um_open(UartModel *u,const WGPolicy *p,uint32_t session,uint64_t now,WGTicket *t){
 if(!u||!wg_open(&u->gate,p,session,now,t))return 0;
 clear_phase(u);return 1;
}
int um_fault(UartModel *u,WGTicket t){
 if(!u||!wg_stop(&u->gate,t))return 0;
 clear_phase(u);return 1;
}
int um_tick(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now){
 if(!u)return 0;
 if(!wg_tick(&u->gate,t,p,now)){
  if(!u->gate.active)clear_phase(u);
  return 0;
 }
 if((u->received||u->reply)&&(now-u->last_byte>=UM_GAP_US||now-u->phase_start>=UM_PHASE_US)){
  um_fault(u,t);return 0;
 }
 return 1;
}
int um_feed(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t byte){
 if(!um_tick(u,t,p,now))return 0;
 if(u->reply){um_fault(u,t);return 0;} /* no pipelining */
 if(!u->received)u->phase_start=now;
 u->rx[u->received++]=byte;u->last_byte=now;
 if(u->received!=SLOT)return 1;
 /* No resynchronization or attempting stock discovery from arbitrary bytes. */
 if(!pl_valid(u->rx)){um_fault(u,t);return 0;}
 /* Pure software bit events at a common logical timestamp. This reuses the
  * historical slot implementation's delayed response, not the physical pins. */
 for(unsigned j=0;j<SLOT;j++){
  uint8_t result=0;
  for(unsigned b=8;b--!=0;){
   uint8_t pins=(u->rx[j]&(1u<<b))?0x20:0,bit;
   if(!wg_write(&u->gate,t,p,pins,now)||!wg_write(&u->gate,t,p,pins|0x40,now)||
      !wg_read(&u->gate,t,p,now,&bit)){if(!um_fault(u,t)&&!u->gate.active)clear_phase(u);return 0;}
   result=(uint8_t)((result<<1)|!!(bit&0x10));
  }
  u->tx[j]=result;
 }
 u->reply=1;u->received=0;u->phase_start=now;u->last_byte=now;return 1;
}
int um_take(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t *byte){
 if(!byte)return 0;
 *byte=0;
 if(!um_tick(u,t,p,now)||!u->reply)return 0;
 *byte=u->tx[u->sent++];u->last_byte=now;
 if(u->sent==SLOT)clear_phase(u);
 return 1;
}
int um_report(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t out[PL19_OUT_LEN]){
 if(!out)return 0;
 memset(out,0,PL19_OUT_LEN);
 return um_tick(u,t,p,now)&&wg_report(&u->gate,t,p,now,out);
}
int um_ack(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,const uint8_t *in,unsigned len){
 return um_tick(u,t,p,now)&&wg_ack(&u->gate,t,p,now,in,len);
}

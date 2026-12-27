#include "transport.h"
#include <string.h>
static uint16_t seqof(const uint8_t *p){return (uint16_t)((p[4]<<8)|p[5]);}
static uint32_t get32(const uint8_t *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static void put32(uint8_t *p,uint32_t x){p[0]=x>>24;p[1]=x>>16;p[2]=x>>8;p[3]=x;}
static void idle(Transport *t){pl_frame(t->tx,POLL,0,0,0);}
int tr_start(Transport *t,uint32_t session){if(!session)return 0;memset(t,0,sizeof *t);t->session=session;t->enabled=1;t->clock=1;idle(t);return 1;}
void tr_stop(Transport *t){memset(t,0,sizeof *t);}
static uint8_t status(const Transport *t,uint16_t seq){for(unsigned i=0;i<t->count;i++)if(seqof(t->queue[(t->head+i)%PL19_CAP])==seq)return PL19_PENDING;for(unsigned i=0;i<t->history_count;i++)if(t->history_seq[i]==seq)return t->history_status[i];return PL19_UNKNOWN;}
static void finish(Transport *t){uint8_t *p=t->rx;uint16_t seq=seqof(p);uint8_t d[2]={p[3],0};t->slots++;
 if(!pl_valid(p)){t->rejected++;idle(t);return;}
 if(p[3]==POLL&&p[6]==0){idle(t);return;}
 if(p[3]==PL23_SESSION&&p[6]==0){
  uint8_t info[10]={PL23_SESSION,0};put32(info+2,t->session);
  uint16_t next=t->have_last?(uint16_t)(seqof(t->last)+1):1;
  info[6]=(uint8_t)(next>>8);info[7]=(uint8_t)next;info[8]=1; /* extension revision */
  info[9]=(uint8_t)(t->have_last&&seqof(t->last)==65535); /* exhausted */
  pl_frame(t->tx,ACK,seq,info,sizeof info);return;
 }
 if(p[3]==PL19_QUERY&&p[6]==0){d[1]=status(t,seq);pl_frame(t->tx,ACK,seq,d,2);return;}
 if(!((p[3]==CALL&&p[6]==8)||(p[3]==TEXT&&p[6]>0)||(p[3]==PL22_PART&&p[6]>=13)||(p[3]==PL22_COMMIT&&p[6]==12))){d[1]=2;t->rejected++;}
 else if(t->have_last&&seq==seqof(t->last)){if(!memcmp(p,t->last,SLOT))t->duplicates++;else{d[1]=3;t->rejected++;}}
 else if(t->have_last&&(seqof(t->last)==65535||seq!=(uint16_t)(seqof(t->last)+1))){d[1]=4;t->rejected++;}
 else if(t->count==PL19_CAP){d[1]=PL19_BUSY;t->rejected++;}
 else{memcpy(t->queue[(t->head+t->count)%PL19_CAP],p,SLOT);t->count++;memcpy(t->last,p,SLOT);t->have_last=1;t->accepted++;}
 pl_frame(t->tx,ACK,seq,d,2);
}
void tr_tick(Transport *t,uint32_t now){if(t->enabled&&(t->bits||!t->clock)&&(uint32_t)(now-t->last_edge)>100000){t->bits=0;t->armed=0;t->clock=1;t->bitout=0;memset(t->rx,0,SLOT);idle(t);}}
void tr_write(Transport *t,uint8_t pins,uint32_t now){if(!t->enabled)return;tr_tick(t,now);uint8_t clock=!!(pins&0x40);if(clock!=t->clock)t->last_edge=now;if(!clock){t->armed=1;}if(clock&&!t->clock&&t->armed){unsigned i=t->bits>>3,shift=7-(t->bits&7);t->bitout=(t->tx[i]>>shift)&1;t->rx[i]=(uint8_t)((t->rx[i]<<1)|!!(pins&0x20));if(++t->bits==SLOT*8){finish(t);t->bits=0;}t->armed=0;}t->clock=clock;}
uint8_t tr_read(const Transport *t){return t->enabled?((t->clock?1:0)|(t->bitout?0x10:0)):0;}
int tr_report(const Transport *t,uint8_t *out){if(!t->enabled||!t->count)return 0;put32(out,t->session);memcpy(out+4,t->queue[t->head],SLOT);return PL19_OUT_LEN;}
int tr_ack(Transport *t,const uint8_t *p,unsigned n){if(!t->enabled||!t->count||n!=PL19_IN_LEN||get32(p)!=t->session||(p[6]!=PL19_DELIVERED&&p[6]!=PL19_FAILED))return 0;uint16_t seq=(uint16_t)((p[4]<<8)|p[5]);if(seq!=seqof(t->queue[t->head]))return 0;t->done_valid=1;t->done_seq=seq;t->done_status=p[6];t->history_seq[t->history_next]=seq;t->history_status[t->history_next]=p[6];t->history_next=(t->history_next+1)%PL22_HISTORY;if(t->history_count<PL22_HISTORY)t->history_count++;memset(t->queue[t->head],0,SLOT);t->head=(t->head+1)%PL19_CAP;t->count--;return 1;}

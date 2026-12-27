#include "link.h"
#include <string.h>
uint16_t pl_crc(const uint8_t *p,unsigned n){uint16_t c=0xffff;while(n--){c^=(uint16_t)*p++<<8;for(unsigned i=0;i<8;i++)c=(uint16_t)((c<<1)^((c&0x8000)?0x1021:0));}return c;}
int pl_valid(const uint8_t *p){if(p[0]!='P'||p[1]!='L'||p[2]!=1||p[6]>MAX_PAYLOAD||p[7])return 0;for(unsigned i=8+p[6];i<30;i++)if(p[i])return 0;return pl_crc(p,30)==((p[30]<<8)|p[31]);}
void pl_frame(uint8_t *p,uint8_t type,uint16_t seq,const uint8_t *d,uint8_t len){memset(p,0,SLOT);p[0]='P';p[1]='L';p[2]=1;p[3]=type;p[4]=seq>>8;p[5]=seq;p[6]=len;if(len<=MAX_PAYLOAD&&len)memcpy(p+8,d,len);uint16_t c=pl_crc(p,30);p[30]=c>>8;p[31]=c;}
static void finish(Link *l){uint8_t *p=l->rx;uint16_t seq=(p[4]<<8)|p[5];uint8_t d[2]={p[3],0};l->slots++;
 if(!pl_valid(p)){l->rejected++;pl_frame(l->tx,POLL,0,0,0);return;}
 if(p[3]==POLL&&p[6]==0){pl_frame(l->tx,POLL,0,0,0);return;}
 if(!((p[3]==CALL&&p[6]==8)||(p[3]==TEXT&&p[6]>0))){d[1]=2;l->rejected++;}
 else if(l->have_last&&p[4]==l->last[4]&&p[5]==l->last[5]){if(!memcmp(p,l->last,SLOT))l->duplicates++;else{d[1]=3;l->rejected++;}}
 else if(l->have_last && seq!=(uint16_t)(((l->last[4]<<8)|l->last[5])+1)){d[1]=4;l->rejected++;}
 else{memcpy(l->last,p,SLOT);l->have_last=1;l->accepted++;}
 pl_frame(l->tx,ACK,seq,d,2);
}
void pl_init(Link *l){memset(l,0,sizeof *l);l->clock=1;pl_frame(l->tx,POLL,0,0,0);}
void pl_reset_partial(Link *l){l->bits=0;l->clock=1;l->bitout=0;memset(l->rx,0,SLOT);}
void pl_write(Link *l,uint8_t pins){uint8_t clock=!!(pins&0x40);if(clock&&!l->clock){unsigned i=l->bits>>3,shift=7-(l->bits&7);l->bitout=(l->tx[i]>>shift)&1;l->rx[i]=(uint8_t)((l->rx[i]<<1)|!!(pins&0x20));if(++l->bits==SLOT*8){finish(l);l->bits=0;}}l->clock=clock;}
uint8_t pl_read(const Link *l){return (l->clock?1:0)|(l->bitout?0x10:0);}

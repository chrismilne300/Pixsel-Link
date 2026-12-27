#include "pl_client.h"
#include "../historical_lab23/transport.h"
#include <stdlib.h>
typedef struct {PLClient c;Transport t;uint32_t ticks;} Host;
Host *host_new(void){Host *h=calloc(1,sizeof *h);if(h&&!tr_start(&h->t,1)){free(h);return NULL;}return h;}
void host_free(Host *h){free(h);}
int host_begin(Host *h,uint16_t game,uint32_t event,const uint8_t *text,uint16_t n){return plc_begin(&h->c,1,game,event,text,n);}
int host_state(Host *h){return h->c.state;}
int host_tick(Host *h){uint8_t tx[32],rx[32];if(!plc_next(&h->c,tx))return 0;
    for(unsigned j=0;j<32;j++){uint8_t r=0;for(int b=7;b>=0;b--){uint8_t p=(tx[j]&(1u<<b))?0x20:0;tr_write(&h->t,p,++h->ticks);tr_write(&h->t,p|0x40,++h->ticks);r=(uint8_t)((r<<1)|!!(tr_read(&h->t)&0x10));}rx[j]=r;}
    return plc_complete(&h->c,1,rx);
}
int host_report(Host *h,uint8_t *r){return tr_report(&h->t,r);}
int host_ack(Host *h,const uint8_t *r,unsigned n){return tr_ack(&h->t,r,n);}

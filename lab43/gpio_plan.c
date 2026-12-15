#include "gpio_plan.h"
#define B(n) (UINT32_C(1)<<(n))
int px_gpio_init(struct px_gpio *p,struct px_gpio_ops io,unsigned port){
 if(port>1||!io.out_set||!io.out_clear||!io.oe_set||!io.oe_clear)return 0;
 *p=(struct px_gpio){.io=io};
 /* Upstream sega_io.c U,D,L,R; P2 TL is GPIO33 in bank 1. */
 if(!port){p->bits[0]=B(3);p->bits[1]=B(5);p->bits[2]=B(18);p->bits[3]=B(23);p->tl=B(26);}
 else {p->bits[0]=B(19);p->bits[1]=B(21);p->bits[2]=B(22);p->bits[3]=B(25);p->tl=B(1);p->bank=1;}
 for(unsigned i=0;i<4;i++)p->data|=p->bits[i];
 px_gpio_release(p);return 1;
}
void px_gpio_release(struct px_gpio *p){p->io.oe_clear(p->io.ctx,0,p->data);p->io.oe_clear(p->io.ctx,p->bank,p->tl);p->active=0;p->ready=0;}
int px_gpio_drive(struct px_gpio *p,int grant,unsigned nibble){
 if(grant!=1||nibble>15){px_gpio_release(p);return 0;}
 uint32_t hi=0;for(unsigned i=0;i<4;i++)if(nibble&B(i))hi|=p->bits[i];
 p->io.out_clear(p->io.ctx,0,p->data&~hi);p->io.out_set(p->io.ctx,0,hi);
 if(!p->active)p->io.oe_set(p->io.ctx,0,p->data);
 p->active=1;p->ready=1;return 1;
}
int px_gpio_ack(struct px_gpio *p,int grant,unsigned tr){
 if(grant!=1||!p->active||!p->ready||tr>1){px_gpio_release(p);return 0;}
 if(tr)p->io.out_set(p->io.ctx,p->bank,p->tl);else p->io.out_clear(p->io.ctx,p->bank,p->tl);
 p->io.oe_set(p->io.ctx,p->bank,p->tl);p->ready=0;return 1;
}

#include "gpio_plan.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){printf("PL43 FAIL line %d\n",__LINE__);abort();}}while(0)
#ifdef HOST_TEST
static uint32_t out[2],oe[2];
static void os(void *c,unsigned b,uint32_t m){(void)c;out[b]|=m;}
static void oc(void *c,unsigned b,uint32_t m){(void)c;out[b]&=~m;}
static void es(void *c,unsigned b,uint32_t m){(void)c;oe[b]|=m;}
static void ec(void *c,unsigned b,uint32_t m){(void)c;oe[b]&=~m;}
static uint32_t ro(unsigned b){return out[b];}static uint32_t re(unsigned b){return oe[b];}
#else
#include "soc/soc.h"
#include "soc/gpio_reg.h"
static void os(void *c,unsigned b,uint32_t m){(void)c;REG_WRITE(b?GPIO_OUT1_W1TS_REG:GPIO_OUT_W1TS_REG,m);}
static void oc(void *c,unsigned b,uint32_t m){(void)c;REG_WRITE(b?GPIO_OUT1_W1TC_REG:GPIO_OUT_W1TC_REG,m);}
static void es(void *c,unsigned b,uint32_t m){(void)c;REG_WRITE(b?GPIO_ENABLE1_W1TS_REG:GPIO_ENABLE_W1TS_REG,m);}
static void ec(void *c,unsigned b,uint32_t m){(void)c;REG_WRITE(b?GPIO_ENABLE1_W1TC_REG:GPIO_ENABLE_W1TC_REG,m);}
static uint32_t ro(unsigned b){return REG_READ(b?GPIO_OUT1_REG:GPIO_OUT_REG);}
static uint32_t re(unsigned b){return REG_READ(b?GPIO_ENABLE1_REG:GPIO_ENABLE_REG);}
#endif
static const struct px_gpio_ops ops={0,os,oc,es,ec};
static void test(unsigned port){
 struct px_gpio p;uint32_t o[2]={ro(0),ro(1)},e[2]={re(0),re(1)};
 CHECK(px_gpio_init(&p,ops,port));
 uint32_t mask[2]={p.data,0};mask[p.bank]|=p.tl;
 CHECK(!(re(0)&p.data)&&!(re(p.bank)&p.tl));
 CHECK(!px_gpio_drive(&p,0,12));CHECK(!(re(0)&p.data));
 for(unsigned n=0;n<16;n++){
  uint32_t expected=0;for(unsigned i=0;i<4;i++)if(n&(1u<<i))expected|=p.bits[i];
  CHECK(px_gpio_drive(&p,1,n));CHECK((ro(0)&p.data)==expected);CHECK((re(0)&p.data)==p.data);
  CHECK(px_gpio_ack(&p,1,n&1));CHECK((ro(p.bank)&p.tl)==((n&1)?p.tl:0));CHECK((re(p.bank)&p.tl)==p.tl);
  for(unsigned b=0;b<2;b++){CHECK((ro(b)&~mask[b])==(o[b]&~mask[b]));CHECK((re(b)&~mask[b])==(e[b]&~mask[b]));}
 }
 CHECK(!px_gpio_ack(&p,1,1));CHECK(!(re(0)&p.data)&&!(re(p.bank)&p.tl));
 CHECK(px_gpio_drive(&p,1,5));CHECK(!px_gpio_ack(&p,0,1));CHECK(!(re(0)&p.data)&&!(re(p.bank)&p.tl));
 CHECK(px_gpio_drive(&p,1,7));CHECK(!px_gpio_drive(&p,1,16));CHECK(!(re(0)&p.data)&&!(re(p.bank)&p.tl));
 /* Restore only the selected latch/enable bits from the diagnostic. */
 for(unsigned b=0;b<2;b++){oc(0,b,mask[b]);os(0,b,o[b]&mask[b]);es(0,b,e[b]&mask[b]);}
 printf("PL43 PASS port %u all nibbles, TL bank, masked neighbors, grant and release\n",port+1);
}
void app_main(void){test(0);test(1);puts("PL43 GPIO REGISTER SELFTEST PASS");}
#ifdef HOST_TEST
int main(void){out[0]=0xaaaaaaaa;out[1]=0x55;oe[0]=0x55555555;oe[1]=0xaa;app_main();return 0;}
#endif

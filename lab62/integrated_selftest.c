#include "pixsel_xband_guard.h"
#include "gpio_plan.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){printf("PL62 FAIL line %d: %s\n",__LINE__,#x);fflush(stdout);abort();}}while(0)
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
static struct px_gpio p;
static struct pg g;
static struct px_kb k;
static int grant, reject_ack;
static unsigned selected_port;
static uint32_t baseline_out[2],baseline_oe[2];
static void release(void *ctx){px_gpio_release(ctx);}
static int drive(void *ctx,unsigned n){return px_gpio_drive(ctx,grant,n);}
static int ack(void *ctx,int tr){return px_gpio_ack(ctx,grant&&!reject_ack,tr);}
static void reset(unsigned port){
 selected_port=port;
 for(unsigned b=0;b<2;b++){baseline_out[b]=ro(b);baseline_oe[b]=re(b);}
 k=(struct px_kb){0};grant=1;reject_ack=0;
 CHECK(px_gpio_init(&p,ops,port));
 pg_init(&g,&k,(struct pg_io){&p,release,drive,ack},10);
 uint32_t keys[8]={1u<<4};px_submit(&k,keys);pg_idle(&g,1,1);
}
static void verify(unsigned nib,int tr){
 static const unsigned pins[2][4]={{3,5,18,23},{19,21,22,25}};
 uint32_t expected=0,mask=0;
 for(unsigned i=0;i<4;i++){uint32_t bit=UINT32_C(1)<<pins[selected_port][i];mask|=bit;if(nib&(1u<<i))expected|=bit;}
 CHECK(p.data==mask);CHECK(p.bank==selected_port);CHECK(p.tl==(UINT32_C(1)<<(selected_port?1:26)));
 for(unsigned b=0;b<2;b++){uint32_t allowed=(b==0?mask:0)|(b==p.bank?p.tl:0);CHECK(((ro(b)^baseline_out[b])&~allowed)==0);CHECK(((re(b)^baseline_oe[b])&~allowed)==0);}
 CHECK((ro(0)&p.data)==expected);CHECK((re(0)&p.data)==p.data);
 CHECK((ro(p.bank)&p.tl)==(tr?p.tl:0));CHECK((re(p.bank)&p.tl)==p.tl);
}
static void released(void){CHECK(!(re(0)&p.data)&&!(re(p.bank)&p.tl));for(unsigned b=0;b<2;b++){uint32_t allowed=(b==0?p.data:0)|(b==p.bank?p.tl:0);CHECK(((ro(b)^baseline_out[b])&~allowed)==0);CHECK(((re(b)^baseline_oe[b])&~allowed)==0);}}
static void full(void){
 const unsigned expected[]={6,9,2,0,0,1,12};
 CHECK(pg_select(&g,0,1,PG_ADAPTER,20));verify(12,1);
 for(unsigned i=0;i<7;i++){CHECK(pg_edge(&g,0,i&1,PG_ADAPTER,21+i));verify(expected[i],i&1);}
 CHECK(pg_end(&g,1,1,PG_ADAPTER,28));released();CHECK(k.held[0]==16&&!g.wire.staged);
}
static void test(unsigned port){
 reset(port);CHECK(pg_ident_idle(&g,1,1,PG_ADAPTER));verify(3,1);
 CHECK(pg_select(&g,0,1,PG_ADAPTER,0));verify(12,1);
 CHECK(pg_edge(&g,0,0,PG_ADAPTER,1));verify(6,0);
 CHECK(pg_edge(&g,0,1,PG_ADAPTER,2));verify(9,1);
 CHECK(pg_find_end(&g,1,1,PG_ADAPTER,3));released();CHECK(g.wire.staged&&!k.held[0]);full();
 for(unsigned cut=0;cut<8;cut++)for(unsigned kind=0;kind<2;kind++){
 reset(port);if(cut){CHECK(pg_select(&g,0,1,PG_ADAPTER,0));for(unsigned i=0;i<cut-1;i++)CHECK(pg_edge(&g,0,i&1,PG_ADAPTER,i+1));}
 grant=kind;reject_ack=kind;
 CHECK(!(cut?pg_edge(&g,0,(cut-1)&1,PG_ADAPTER,cut):pg_select(&g,0,1,PG_ADAPTER,0)));
 released();CHECK(g.fault&&g.wire.staged&&!k.held[0]);
 grant=1;reject_ack=0;pg_idle(&g,1,1);full();
 }
 printf("PL62 PASS port %u identification, read, 16 rejected operations and retry\n",port+1);
}
static void coexist(void){
 struct px_gpio other;
 for(unsigned port=0;port<2;port++){
 CHECK(px_gpio_init(&other,ops,port^1));
 CHECK(px_gpio_drive(&other,1,10));CHECK(px_gpio_ack(&other,1,1));
 uint32_t data=other.data,tl=other.tl;unsigned bank=other.bank;
 uint32_t d=ro(0)&data,t=ro(bank)&tl;
 test(port);
 CHECK((ro(0)&data)==d&&(re(0)&data)==data);
 CHECK((ro(bank)&tl)==t&&(re(bank)&tl)==tl);
 px_gpio_release(&other);
 }
 puts("PL62 COEXIST PASS both port directions");
}
static void idle_revoke(void){
 for(unsigned port=0;port<2;port++){
 reset(port);CHECK(pg_ident_idle(&g,1,1,PG_ADAPTER));verify(3,1);
 CHECK(g.advertised);grant=0;CHECK(!pg_tick(&g,PG_UNKNOWN,1));
 released();CHECK(!g.advertised&&g.fault&&g.wire.staged&&!k.held[0]);
 grant=1;pg_idle(&g,1,1);full();
 }
 puts("PL62 IDLE REVOKE PASS both ports");
}
static void release_key(void){
 for(unsigned port=0;port<2;port++){
 reset(port);full();
 uint32_t keys[8]={0};px_submit(&k,keys);pg_idle(&g,1,1);
 CHECK(g.wire.staged);
 CHECK(pg_select(&g,0,1,PG_ADAPTER,30));verify(12,1);
 const unsigned expected[]={6,9,3,0,0,15,0,1,12};
 for(unsigned i=0;i<9;i++){CHECK(pg_edge(&g,0,i&1,PG_ADAPTER,31+i));printf("PL62 BREAK phase=%u expected=%u latch=%08x\n",i,expected[i],(unsigned)ro(0));fflush(stdout);verify(expected[i],i&1);}
 CHECK(pg_end(&g,1,1,PG_ADAPTER,40));released();CHECK(!k.held[0]&&!g.wire.staged);
 }
 puts("PL62 KEY RELEASE PASS both ports");
}
void app_main(void){coexist();idle_revoke();release_key();puts("PL62 INTEGRATED SELFTEST PASS");}
#ifdef HOST_TEST
int main(void){app_main();return 0;}
#endif

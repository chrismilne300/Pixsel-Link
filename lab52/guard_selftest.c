#include "pixsel_xband_guard.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct model { enum pg_owner owner; unsigned reject_drive,reject_ack,driven, n, acks, releases, op, nib, tl; };
static struct model m; static struct pg g;static struct px_kb k;
static void release(void *ctx){struct model *m=ctx;m->driven=0;m->releases++;m->op=0;}
static int drive(void *ctx,unsigned n){struct model *m=ctx;assert(m->owner==PG_ADAPTER&&n<16);if(m->reject_drive)return 0;m->driven=1;m->n++;m->op=1;m->nib=n;return 1;}
static int ack(void *ctx,int tr){struct model *m=ctx;assert(m->driven&&m->op==1&&m->owner==PG_ADAPTER);if(m->reject_ack)return 0;m->acks++;m->op=2;m->tl=tr;return 1;}
static void reset(void){memset(&k,0,sizeof k);memset(&m,0,sizeof m);pg_init(&g,&k,(struct pg_io){&m,release,drive,ack},10);m.owner=PG_ADAPTER;uint32_t keys[8]={1u<<4};px_submit(&k,keys);pg_idle(&g,1,1);}
static void start(uint32_t t){assert(pg_select(&g,0,1,m.owner,t)&&m.nib==12);}
static int edge(int tr,uint32_t t){return pg_edge(&g,0,tr,m.owner,t);}
static void full(uint32_t t){const unsigned expect[]={6,9,2,0,0,1,12};start(t);for(unsigned p=0;p<7;p++){assert(edge(p&1,t+p+1));assert(m.nib==expect[p]);}assert(pg_end(&g,1,1,m.owner,t+8));assert(!m.driven&&!g.wire.staged&&k.held[0]==16);}
static int guard_tests(void){reset();full(0);assert(m.n==8&&m.acks==8);puts("PASS data before ACK; exact 8 read nibbles; release before commit");
for(unsigned cut=0;cut<7;cut++){reset();start(0);for(unsigned p=0;p<cut;p++)assert(edge(p&1,p+1));assert(!pg_end(&g,1,1,m.owner,cut+1));assert(!m.driven&&!k.held[0]&&g.wire.staged);assert(!pg_select(&g,0,1,m.owner,0));pg_idle(&g,1,1);full(20);}puts("PASS all seven incomplete reads fail closed, then retry");
for(unsigned cut=0;cut<=7;cut++){reset();start(0);for(unsigned p=0;p<cut;p++)assert(edge(p&1,p+1));unsigned n=m.n, a=m.acks;m.owner=PG_HOST;assert(!pg_tick(&g,m.owner,cut+1));assert(!m.driven&&m.n==n&&m.acks==a&&!k.held[0]);assert(!edge(cut&1,cut+2));}puts("PASS host ownership revocation at every read phase suppresses further outputs");
for(unsigned own=0;own<2;own++){reset();m.owner=own;assert(!pg_select(&g,0,1,m.owner,0));assert(!m.driven&&!m.acks&&!m.n);}puts("PASS unknown or host-owned bus cannot select");
reset();start(0);assert(!pg_tick(&g,m.owner,10));assert(!m.driven&&g.wire.staged&&!k.held[0]);pg_idle(&g,1,1);full(20);puts("PASS stalled clock timeout and retry");
reset();full(0xfffffffbu);puts("PASS unsigned timer rollover");
reset();start(0);assert(!edge(1,1));assert(!m.driven&&!k.held[0]);pg_idle(&g,0,1);assert(!pg_select(&g,0,1,m.owner,2));pg_idle(&g,1,1);full(3);puts("PASS invalid edge and explicit idle rearm");
reset();start(0);assert(edge(0,1));pg_stop(&g);assert(!m.driven&&!k.held[0]&&g.wire.staged);pg_idle(&g,1,1);full(3);puts("PASS stop leaves uncommitted packet available");
reset();start(0);for(unsigned p=0;p<7;p++)assert(edge(p&1,p+1));assert(!edge(1,8));assert(!m.driven&&g.wire.staged&&!k.held[0]);puts("PASS overclock fails closed, no data committed");
reset();pg_idle(&g,0,1);assert(!pg_select(&g,0,1,m.owner,0));assert(!m.driven&&!m.acks);puts("PASS invalid idle cannot leave driver armed");
reset();memset(&k,0,sizeof k);pw_init(&g.wire,&k);pg_idle(&g,1,1);start(0);assert(edge(0,1)&&m.nib==6);assert(edge(1,2)&&m.nib==9);assert(edge(0,3)&&m.nib==0);assert(pg_end(&g,1,1,m.owner,4)&&!m.driven&&!g.wire.staged);puts("PASS empty packet uses correct length and releases outputs");
reset();assert(pg_ident_idle(&g,1,1,m.owner));assert(m.driven&&m.nib==3&&m.tl==1);assert(pg_ident_idle_tick(&g,1,1,m.owner));start(0);assert(edge(0,1)&&m.nib==6);assert(edge(1,2)&&m.nib==9);assert(pg_find_end(&g,1,1,m.owner,3));assert(!m.driven&&!g.fault&&!k.held[0]&&g.wire.staged);assert(pg_ident_idle(&g,1,1,m.owner));full(20);puts("PASS idle 3 and complete 3-C-6-9 probe preserve pending key");
reset();assert(pg_ident_idle(&g,1,1,m.owner));m.owner=PG_UNKNOWN;assert(!pg_ident_idle_tick(&g,1,1,m.owner));assert(!m.driven&&g.fault&&!k.held[0]);puts("PASS idle ownership revocation releases outputs");
for(unsigned own=0;own<2;own++){reset();m.owner=own;assert(!pg_ident_idle(&g,1,1,m.owner));assert(!m.driven&&!m.n&&!m.acks);}puts("PASS no idle identification without verified ownership");
reset();start(0);assert(edge(0,1));assert(!pg_find_end(&g,1,1,m.owner,2));assert(!m.driven&&g.fault&&g.wire.staged&&!k.held[0]);puts("PASS incomplete identification fails closed");
for(unsigned cut=0;cut<8;cut++)for(unsigned kind=0;kind<2;kind++){
 reset();if(cut){start(0);for(unsigned p=0;p<cut-1;p++)assert(edge(p&1,p+1));}
 m.reject_drive=!kind;m.reject_ack=kind;unsigned a=m.acks;
 assert(!(cut?edge((cut-1)&1,cut):pg_select(&g,0,1,m.owner,0)));
 assert(!m.driven&&g.fault&&!k.held[0]&&g.wire.staged&&m.acks==a);
 m.reject_drive=m.reject_ack=0;pg_idle(&g,1,1);full(20);
}puts("PASS drive and ACK rejection at all eight read phases preserves packet");
for(unsigned kind=0;kind<2;kind++){reset();m.reject_drive=!kind;m.reject_ack=kind;assert(!pg_ident_idle(&g,1,1,m.owner));assert(!m.driven&&g.fault&&g.wire.staged&&!k.held[0]);}puts("PASS idle callback rejection fails closed");
reset();assert(!pg_ident_idle_tick(&g,1,1,m.owner));assert(!m.driven&&g.fault);
pg_idle(&g,1,1);assert(pg_ident_idle(&g,1,1,m.owner));assert(g.advertised);
pg_idle(&g,1,1);assert(!g.advertised&&!m.driven);assert(!pg_ident_idle_tick(&g,1,1,m.owner));
pg_idle(&g,1,1);assert(pg_ident_idle(&g,1,1,m.owner));start(0);assert(!g.advertised);pg_stop(&g);assert(!g.advertised&&!m.driven);
puts("PASS idle advertisement state cannot survive release or selection");
for(unsigned own=0;own<2;own++){reset();assert(pg_ident_idle(&g,1,1,m.owner));assert(pg_tick(&g,m.owner,1));m.owner=own;assert(!pg_tick(&g,m.owner,2));assert(!m.driven&&!g.advertised&&g.fault&&g.wire.staged&&!k.held[0]);}
puts("PASS generic tick revokes idle advertisement on ownership loss");
return 0;}
void app_main(void){if(guard_tests()==0)puts("PL52 OWNERSHIP SELFTEST PASS");}
#ifdef HOST_TEST
int main(void){app_main();return 0;}
#endif

#include "wire_gate.h"
#include <string.h>
static int policy_ok(const WGPolicy *p){
    return p&&(p->port==WG_PORT1||p->port==WG_PORT2)&&p->mode==WG_PRIVATE&&
           p->native_mask==0&&
           p->explicit_owner==1&&p->electrically_qualified==1&&p->native_detached==1&&
           p->exclusive_scheduler==1&&p->peer_approved==1;
}
static int ticket_ok(const WireGate *g,WGTicket t){
    return g&&g->active&&g->generation==t.generation&&g->port==t.port;
}
static void revoke(WireGate *g){
    tr_stop(&g->transport);
    g->active=0;g->partial=0;g->port=0;g->slot_start=0;g->last_edge=0;g->opened=0;
}
void wg_init(WireGate *g){if(g)memset(g,0,sizeof *g);}
int wg_open(WireGate *g,const WGPolicy *p,uint32_t session,uint64_t now,WGTicket *out){
    if(!g||!out||g->active||!policy_ok(p)||!session||session<=g->last_session||
       g->generation==UINT64_MAX||now<g->last_now)return 0;
    if(!tr_start(&g->transport,session))return 0;
    ++g->generation;g->last_session=session;g->opened=now;g->last_now=now;
    g->port=p->port;g->active=1;
    *out=(WGTicket){g->generation,g->port};
    return 1;
}
int wg_tick(WireGate *g,WGTicket t,const WGPolicy *p,uint64_t now){
    if(!ticket_ok(g,t))return 0;
    if(now<g->last_now){revoke(g);return 0;}
    g->last_now=now;
    if(!policy_ok(p)||p->port!=g->port||now-g->opened>=WG_LEASE_US||
       (g->partial&&(now-g->slot_start>=WG_SLOT_US||now-g->last_edge>=WG_EDGE_US))){
        revoke(g);return 0;
    }
    tr_tick(&g->transport,(uint32_t)now);
    return 1;
}
int wg_write(WireGate *g,WGTicket t,const WGPolicy *p,uint8_t pins,uint64_t now){
    if(!wg_tick(g,t,p,now))return 0;
    if(pins&~0x60){revoke(g);return 0;}
    uint8_t clock=!!(pins&0x40);
    if(clock!=g->transport.clock){
        g->last_edge=now;
        if(!clock&&!g->partial){g->partial=1;g->slot_start=now;}
    }
    unsigned before=g->transport.slots;
    tr_write(&g->transport,pins,(uint32_t)now);
    if(g->transport.slots!=before)g->partial=0;
    return 1;
}
int wg_read(WireGate *g,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t *out){
    if(!out)return 0;
    *out=0;
    if(!wg_tick(g,t,p,now))return 0;
    *out=tr_read(&g->transport);
    return 1;
}
int wg_report(WireGate *g,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t out[PL19_OUT_LEN]){
    if(!out)return 0;
    memset(out,0,PL19_OUT_LEN);
    if(!wg_tick(g,t,p,now))return 0;
    return tr_report(&g->transport,out);
}
int wg_ack(WireGate *g,WGTicket t,const WGPolicy *p,uint64_t now,const uint8_t *in,unsigned len){
    if(!wg_tick(g,t,p,now)||!in)return 0;
    return tr_ack(&g->transport,in,len);
}
int wg_stop(WireGate *g,WGTicket t){
    if(!ticket_ok(g,t))return 0;
    revoke(g);return 1;
}

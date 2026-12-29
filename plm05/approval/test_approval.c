#include "approval.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint8_t ctrl[]={0x62,0x00};
static const uint8_t begin[]={0x62,0,1,1,0,0,0,1,0,0,0,1,0,0x4b,0x36,0xb2,0xb7}; /* 1 byte 'X' */
static const uint8_t data[]={0x64,0,1,0,0,0,1,0,0,0,0,0,'X'};
static const uint8_t commit[]={0x62,0,2,1,0,0,0,1,0,0,0};
static const uint8_t abort_req[]={0x62,0,3,1,0,0,0,1,0,0,0};
static pl05_snapshot snapshot(uint64_t gen,uint16_t handle,unsigned mask) {
    pl05_snapshot s={0};
    s.binding.generation=gen;
    s.binding.handle=handle;
    s.binding.peer_id[0]=1;
    s.known=!!(mask&1);
    s.config_link=!!(mask&2);
    s.peer_verified=!!(mask&4);
    s.authenticated=!!(mask&8);
    s.encrypted=!!(mask&16);
    s.isolated=!!(mask&32);
    return s;
}
static pl05_local_event event(pl05_snapshot s,uint64_t sequence,uint64_t now) {
    pl05_local_event e={s.binding,sequence,now};
    return e;
}
static pl04_rsp dispatch(pl05_gate *g,const pl05_snapshot *s,uint64_t now,
                         uint16_t handle,uint8_t opcode,const uint8_t *p,size_t n) {
    return pl05_dispatch(g,s,now,handle,opcode,p,n);
}
static void redacted(pl05_gate *g,const pl05_snapshot *s,uint64_t now,uint16_t handle) {
    pl04_rsp r=dispatch(g,s,now,handle,0x0a,ctrl,sizeof ctrl);
    assert(r.handled && r.opcode==0x0b && r.len==18 && r.data[0]==1);
    for (size_t i=1;i<r.len;i++) assert(!r.data[i]);
    r=dispatch(g,s,now,handle,0x12,begin,sizeof begin);
    assert(r.handled && r.opcode==1 && r.data[3]==8);
}
static void ok(pl04_rsp r) { assert(r.handled && r.opcode==0x13 && !r.len); }
static void erased(pl05_gate *g) {
    assert(!g->wire.armed && !g->candidate_valid && !g->wire.box.lease);
    for (size_t i=0;i<sizeof(g->wire.box.bytes);i++) assert(!g->wire.box.bytes[i]);
}
static void arm(pl05_gate *g,pl05_snapshot *s,uint64_t seq,uint64_t now) {
    assert(pl05_observe(g,s,now));
    pl05_local_event e=event(*s,seq,now);
    assert(pl05_confirm(g,s,&e,now));
    assert(g->wire.armed);
}
static void transfer(pl05_gate *g,pl05_snapshot *s,uint64_t now) {
    ok(dispatch(g,s,now,s->binding.handle,0x12,begin,sizeof begin));
    ok(dispatch(g,s,now,s->binding.handle,0x12,data,sizeof data));
    ok(dispatch(g,s,now,s->binding.handle,0x12,commit,sizeof commit));
    assert(g->wire.box.state==PL_RAM_READY && g->wire.box.bytes[0]=='X');
}
int main(void) {
    pl05_gate g;
    pl05_snapshot s,mut;
    pl05_local_event e;
    /* 64 combinations x 16 handle/peer/generation validity combinations. */
    unsigned cases=0;
    for(unsigned mask=0;mask<64;mask++) for(unsigned bad=0;bad<16;bad++) {
        pl05_init(&g);
        s=snapshot((bad&1)?0:1,(bad&2)?0x0f00:0x123,mask);
        if(bad&4) memset(s.binding.peer_id,0,sizeof s.binding.peer_id);
        const pl05_snapshot *input=(bad&8)?NULL:&s;
        bool good=mask==63 && !bad;
        assert(pl05_observe(&g,input,100)==good);
        redacted(&g,input,101,s.binding.handle);
        e=event(s,1,101);
        assert(pl05_confirm(&g,input,&e,102)==good);
        assert(g.wire.armed==good);
        pl05_cancel(&g); erased(&g); cases++;
    }
    /* Real PLM04 C dispatcher: successful host transfer; packet from another
       handle never sees status and cannot write, even with same trusted view. */
    pl05_init(&g); s=snapshot(1,9,63);
    arm(&g,&s,1,100); transfer(&g,&s,101);
    redacted(&g,&s,102,10); assert(g.wire.armed && g.wire.box.state==PL_RAM_READY);
    assert(pl05_observe(&g,&s,100+PL05_LEASE_MS-1));
    redacted(&g,&s,100+PL05_LEASE_MS,9); erased(&g);
    assert(!pl05_observe(&g,&s,100+PL05_LEASE_MS+1));

    /* Any lost claim, identity/handle change, generation replay, or unknown
       observation revokes READY state; exact old epoch cannot reopen. */
    for(unsigned reason=0;reason<10;reason++) {
        pl05_init(&g); s=snapshot(1,9,63); arm(&g,&s,1,100); transfer(&g,&s,101);
        mut=s;
        switch(reason) {
            case 0: mut.known=false; break;
            case 1: mut.config_link=false; break;
            case 2: mut.peer_verified=false; break;
            case 3: mut.authenticated=false; break;
            case 4: mut.encrypted=false; break;
            case 5: mut.isolated=false; break;
            case 6: mut.binding.peer_id[1]=2; break;
            case 7: mut.binding.handle=10; break;
            case 8: mut.binding.generation=0; break;
            default: break;
        }
        redacted(&g,reason==9?NULL:&mut,102,9); erased(&g);
        redacted(&g,&s,103,9); assert(!g.candidate_valid);
    }
    /* Same numeric HCI handle is not identity. New generation revokes old,
       fresh local event opens a strictly newer lease only. */
    pl05_init(&g); s=snapshot(99,9,63); arm(&g,&s,1,100); transfer(&g,&s,101);
    mut=s; mut.binding.generation=100;
    redacted(&g,&mut,102,9); assert(!g.wire.armed && !g.wire.box.lease);
    e=event(s,2,102); assert(!pl05_confirm(&g,&mut,&e,103));
    e=event(mut,2,103); assert(!pl05_confirm(&g,&mut,&e,103));
    e=event(mut,3,103); assert(pl05_confirm(&g,&mut,&e,103));
    assert(g.wire.box.lease==2);
    pl04_rsp r=dispatch(&g,&mut,104,9,0x12,begin,sizeof begin);
    assert(r.opcode==1 && r.data[3]==8);
    e=event(mut,4,104); assert(!pl05_confirm(&g,&mut,&e,104));
    assert(g.granted_ms==103);
    /* Explicit abort consumes lease/generation. */
    pl05_init(&g); s=snapshot(1,9,63); arm(&g,&s,1,100); transfer(&g,&s,101);
    ok(dispatch(&g,&s,102,9,0x12,abort_req,sizeof abort_req)); erased(&g);
    redacted(&g,&s,103,9);
    /* No candidate on confirmation, stale/future/pre-candidate event,
       age boundary and 15 second candidate expiry. */
    pl05_init(&g); s=snapshot(1,9,63); e=event(s,1,100);
    assert(!pl05_confirm(&g,&s,&e,100));
    assert(!pl05_confirm(&g,&s,&e,101));
    e=event(s,2,99); assert(!pl05_confirm(&g,&s,&e,101));
    e=event(s,3,3000); assert(!pl05_confirm(&g,&s,&e,102));
    e=event(s,4,102); assert(!pl05_confirm(&g,&s,&e,2102));
    e=event(s,5,15100); assert(!pl05_confirm(&g,&s,&e,15100));
    assert(!g.candidate_valid);
    /* Reset clock or counter saturation fails closed, no wrap or extension. */
    pl05_init(&g); arm(&g,&s,1,100); transfer(&g,&s,101);
    redacted(&g,&s,99,9); erased(&g); assert(g.clock_fault);
    s.binding.generation=2; assert(!pl05_observe(&g,&s,102));
    pl05_init(&g); g.wire.highest_lease=UINT32_MAX;
    assert(pl05_observe(&g,&s,100)); e=event(s,1,100);
    assert(!pl05_confirm(&g,&s,&e,100)); erased(&g);
    pl05_init(&g); s.binding.generation=UINT64_MAX;
    arm(&g,&s,UINT64_MAX,UINT64_MAX-1);
    assert(pl05_observe(&g,&s,UINT64_MAX));
    assert(!pl05_observe(&g,&s,0)); erased(&g);
    /* Stock reads/writes/discovery still fall through unchanged. */
    pl05_init(&g); s=snapshot(1,9,63); arm(&g,&s,1,10);
    for (uint16_t h=1;h<=0x58;h++) {
        uint8_t p[]={ (uint8_t)h, 0, (uint8_t)h, 0, 0, 0x28 };
        const uint8_t ops[]={0x0a,0x12,0x16,0x10,0x06,0x08,0x04};
        for (size_t i=0;i<sizeof ops;i++)
            assert(!dispatch(&g,&s,11,9,ops[i],p,sizeof p).handled);
    }
    printf("PLM05 PASS: %u proof/binding combinations, 10 revocations, replay/expiry/abort/clock, stock passthrough; sizeof(gate)=%zu\n",cases,sizeof(g));
    return 0;
}

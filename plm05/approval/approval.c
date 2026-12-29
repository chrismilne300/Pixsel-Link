#include "approval.h"
#include <string.h>

static bool binding_eq(const pl05_binding *a, const pl05_binding *b) {
    return a->generation==b->generation && a->handle==b->handle &&
           memcmp(a->peer_id,b->peer_id,PL05_PEER_ID_SIZE)==0;
}
static bool eligible(const pl05_snapshot *s) {
    if (!s || !s->known || !s->config_link || !s->peer_verified ||
        !s->authenticated || !s->encrypted || !s->isolated ||
        !s->binding.generation || s->binding.handle>0x0eff) return false;
    uint8_t nonzero=0;
    for (size_t i=0;i<PL05_PEER_ID_SIZE;i++) nonzero|=s->binding.peer_id[i];
    return nonzero!=0;
}
void pl05_init(pl05_gate *g) {
    memset(g,0,sizeof(*g));
    pl04_init(&g->wire);
}
void pl05_cancel(pl05_gate *g) {
    pl04_revoke(&g->wire);
    memset(&g->candidate,0,sizeof(g->candidate));
    g->candidate_valid=false;
    g->candidate_ms=0;
    g->granted_ms=0;
}
static bool clock_ok(pl05_gate *g,uint64_t now) {
    if (g->clock_fault || (g->clock_seen && now<g->last_ms)) {
        g->clock_fault=true;
        pl05_cancel(g);
        return false;
    }
    g->clock_seen=true;
    g->last_ms=now;
    return true;
}
bool pl05_observe(pl05_gate *g,const pl05_snapshot *s,uint64_t now) {
    if (!clock_ok(g,now)) return false;
    if (!eligible(s)) {
        /* Burn any announced generation even if its proof is absent. */
        if (s && s->binding.generation>g->highest_generation)
            g->highest_generation=s->binding.generation;
        pl05_cancel(g);
        return false;
    }
    if (g->candidate_valid && binding_eq(&g->candidate,&s->binding)) {
        uint64_t elapsed=now-(g->wire.armed?g->granted_ms:g->candidate_ms);
        if (elapsed>=(g->wire.armed?PL05_LEASE_MS:PL05_PENDING_MS)) {
            pl05_cancel(g);
            return false;
        }
        return true;
    }
    pl05_cancel(g);
    if (s->binding.generation<=g->highest_generation) return false;
    g->highest_generation=s->binding.generation;
    g->candidate=s->binding;
    g->candidate_valid=true;
    g->candidate_ms=now;
    return true;
}
bool pl05_confirm(pl05_gate *g,const pl05_snapshot *s,
                  const pl05_local_event *e,uint64_t now) {
    /* A local event cannot create its own candidate. Consume even invalid events
     * so a failed confirmation cannot later replay against another epoch. */
    bool prior=g->candidate_valid;
    pl05_binding previous=g->candidate;
    bool current=pl05_observe(g,s,now);
    if (!e || !e->sequence || e->sequence<=g->highest_event) return false;
    g->highest_event=e->sequence;
    if (!prior || !current || !binding_eq(&previous,&g->candidate) ||
        g->wire.armed || !binding_eq(&g->candidate,&e->binding) ||
        e->when_ms<g->candidate_ms || e->when_ms>now ||
        now-e->when_ms>=PL05_EVENT_AGE_MS) return false;
    if (g->wire.highest_lease==UINT32_MAX) {
        pl05_cancel(g);
        return false;
    }
    if (!pl04_arm(&g->wire,g->candidate.handle,g->wire.highest_lease+1u,true,true)) {
        pl05_cancel(g);
        return false;
    }
    g->granted_ms=now;
    return true;
}
pl04_rsp pl05_dispatch(pl05_gate *g,const pl05_snapshot *s,
                      uint64_t now,uint16_t connection,uint8_t op,const uint8_t *p,size_t n) {
    (void)pl05_observe(g,s,now);
    bool was_armed=g->wire.armed;
    pl04_rsp r=pl04_dispatch(&g->wire,connection,op,p,n);
    if (was_armed && !g->wire.armed) pl05_cancel(g); /* ABORT revokes epoch */
    return r;
}

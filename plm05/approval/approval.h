#ifndef PIXSEL_PL05_APPROVAL_H
#define PIXSEL_PL05_APPROVAL_H
#include "att_dispatch.h"

/* HOST POLICY MODEL ONLY. Stock BlueRetro has no trusted provider. Never
 * populate these claims from ATT, device name, address, ACL handle alone,
 * a BOOT gesture, or mobile UI consent. */
#define PL05_PEER_ID_SIZE 16u
#define PL05_PENDING_MS UINT64_C(15000)
#define PL05_EVENT_AGE_MS UINT64_C(2000)
#define PL05_LEASE_MS UINT64_C(60000)

typedef struct {
    uint64_t generation; /* monotone unique qualified authorization epoch / boot */
    uint16_t handle;
    uint8_t peer_id[PL05_PEER_ID_SIZE]; /* authenticated provider identity */
} pl05_binding;

typedef struct {
    pl05_binding binding;
    bool known, config_link, peer_verified, authenticated, encrypted, isolated;
} pl05_snapshot; /* verified identity, MITM-resistant link and reserved ownership */

typedef struct {
    pl05_binding binding; /* capture at physical confirmation, not from ATT */
    uint64_t sequence;    /* monotone unique local event number / boot */
    uint64_t when_ms;      /* trusted monotonic clock (same domain as now_ms) */
} pl05_local_event;

typedef struct {
    pl04_ctx wire; /* private to trusted owner; no direct dispatch/arm bypass */
    pl05_binding candidate;
    uint64_t highest_generation, highest_event, last_ms, candidate_ms, granted_ms;
    bool clock_seen, clock_fault, candidate_valid;
} pl05_gate;

/* Serialize all calls with state changes/dispatch in trusted owner. NULL snapshot
 * immediately revokes. Observe even when ATT idle and before private RAM access.
 * New generation needed after any revocation, including expiry or abort.
 * Reset unarmed; provider must not replay old-boot events. */
void pl05_init(pl05_gate *gate);
bool pl05_observe(pl05_gate *gate, const pl05_snapshot *snapshot, uint64_t now_ms);
bool pl05_confirm(pl05_gate *gate, const pl05_snapshot *snapshot,
                  const pl05_local_event *event, uint64_t now_ms);
void pl05_cancel(pl05_gate *gate);
pl04_rsp pl05_dispatch(pl05_gate *gate, const pl05_snapshot *snapshot,
                      uint64_t now_ms, uint16_t connection, uint8_t op,
                      const uint8_t *p, size_t n);
#endif

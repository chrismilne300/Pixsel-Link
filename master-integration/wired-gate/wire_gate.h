#ifndef PIXSEL_LINK_WIRE_GATE_H
#define PIXSEL_LINK_WIRE_GATE_H
#include "../historical_lab23/transport.h"
/* Host model only. No GPIO, radio or hardware configuration.
 * Policy is supplied by a trusted single owner, not peer authentication.
 * Time bounds are model microseconds, not measured hardware requirements. */
#define WG_LEASE_US UINT64_C(60000000)
#define WG_SLOT_US UINT64_C(100000)
#define WG_EDGE_US UINT64_C(100000)
enum WGMode { WG_PRIVATE, WG_PAD3, WG_PAD6, WG_MOUSE, WG_MULTITAP, WG_XBAND };
enum { WG_PORT1 = 1, WG_PORT2 = 2 };
typedef struct {
    uint8_t port, mode, native_mask;
    uint8_t explicit_owner, electrically_qualified, native_detached;
    uint8_t exclusive_scheduler, peer_approved;
} WGPolicy;
typedef struct { uint64_t generation; uint8_t port; } WGTicket;
typedef struct {
    Transport transport;
    uint64_t generation, opened, last_now, slot_start, last_edge;
    uint32_t last_session;
    uint8_t port, active, partial;
} WireGate;
/* Initialize once per lifetime; never copy or edit active state. */
void wg_init(WireGate *g);
int wg_open(WireGate *g,const WGPolicy *p,uint32_t session,uint64_t now,WGTicket *out);
/* False means no operation/output authority, NOT a physical line level. */
int wg_tick(WireGate *g,WGTicket ticket,const WGPolicy *p,uint64_t now);
int wg_write(WireGate *g,WGTicket ticket,const WGPolicy *p,uint8_t pins,uint64_t now);
int wg_read(WireGate *g,WGTicket ticket,const WGPolicy *p,uint64_t now,uint8_t *out);
int wg_report(WireGate *g,WGTicket ticket,const WGPolicy *p,uint64_t now,uint8_t out[PL19_OUT_LEN]);
int wg_ack(WireGate *g,WGTicket ticket,const WGPolicy *p,uint64_t now,const uint8_t *in,unsigned len);
int wg_stop(WireGate *g,WGTicket ticket);
#endif

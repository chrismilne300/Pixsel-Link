#ifndef PIXSEL_XBAND_GUARD_H
#define PIXSEL_XBAND_GUARD_H
#include "pixsel_xband_staged.h"
/* ABSTRACT TEST INTERFACE. A grant is an externally verified bus-ownership
 * condition, NOT inferred from TH/TR or a read of driven data pins.
 * No real hardware implementation or pin mapping is provided. */
enum pg_owner { PG_UNKNOWN, PG_HOST, PG_ADAPTER };
struct pg_io { void *ctx; void (*release)(void *); int (*drive)(void *,unsigned); int (*ack)(void *,int); };
struct pg { struct px_wire wire; struct pg_io io; uint32_t last, budget; uint8_t active, fault, tr, advertised; };
void pg_init(struct pg *,struct px_kb *,struct pg_io,uint32_t budget);
void pg_idle(struct pg *,int th,int tr);
int pg_select(struct pg *,int th,int tr,enum pg_owner,uint32_t now);
int pg_edge(struct pg *,int th,int tr,enum pg_owner,uint32_t now);
int pg_tick(struct pg *,enum pg_owner,uint32_t now);
int pg_end(struct pg *,int th,int tr,enum pg_owner,uint32_t now);
void pg_stop(struct pg *);
/* Model-only extensions: caller must supply independently proven ownership,
 * including during idle. Not a board pin driver. */
int pg_ident_idle(struct pg *,int th,int tr,enum pg_owner);
int pg_ident_idle_tick(struct pg *,int th,int tr,enum pg_owner);
int pg_find_end(struct pg *,int th,int tr,enum pg_owner,uint32_t now);
#endif

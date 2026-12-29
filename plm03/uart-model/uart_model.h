#ifndef PLM03_UART_MODEL_H
#define PLM03_UART_MODEL_H
#include "../../master-integration/wired-gate/wire_gate.h"
/* Request/reply byte-stream model ONLY. All times are hypothetical.
 * No UART registers, pin configuration, physical mode entry or automatic detection.
 * A trusted owner supplies and refreshes the existing WireGate policy. */
#define UM_GAP_US UINT64_C(50000)
#define UM_PHASE_US UINT64_C(500000)
typedef struct {
 WireGate gate;
 uint64_t phase_start,last_byte;
 uint8_t rx[SLOT],tx[SLOT],received,sent,reply;
} UartModel;
void um_init(UartModel *u);
int um_open(UartModel *u,const WGPolicy *p,uint32_t session,uint64_t now,WGTicket *t);
int um_tick(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now);
int um_feed(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t byte);
int um_take(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t *byte);
int um_fault(UartModel *u,WGTicket t);
int um_report(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,uint8_t out[PL19_OUT_LEN]);
int um_ack(UartModel *u,WGTicket t,const WGPolicy *p,uint64_t now,const uint8_t *in,unsigned len);
#endif

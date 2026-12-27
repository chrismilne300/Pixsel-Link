#ifndef PIXSEL_LINK_CLIENT_H
#define PIXSEL_LINK_CLIENT_H
#include <stdint.h>
/* Experimental Lab23-compatible client. Single owner, caller schedules each
 * 32-byte exchange asynchronously; this module never touches GPIO or MMIO. */
enum { PLC_IDLE, PLC_SENDING, PLC_DONE, PLC_FAILED };
enum { PLC_OK, PLC_ARGUMENT, PLC_IO, PLC_BAD_RESPONSE, PLC_SESSION, PLC_BUSY, PLC_TIMEOUT, PLC_TERMINAL };
typedef struct {
    uint8_t message[500], frame[32], state, error, phase, waiting, index, fragments, tries;
    uint16_t length, game, seq;
    uint32_t session, event, crc;
} PLClient;
/* Payload copied; caller owns stable unique game/event IDs and confirmed session. */
int plc_begin(PLClient *c,uint32_t expected_session,uint16_t game,uint32_t event,const uint8_t *message,uint16_t n);
/* Return 1 with next exchange; 0 if idle, waiting, done, failed. */
int plc_next(PLClient *c,uint8_t out[32]);
/* Complete exactly one outstanding exchange; ok=0 signals error/timeout.
 * Returned data is the full-duplex slot from the adapter. */
int plc_complete(PLClient *c,int ok,const uint8_t in[32]);
/* Ambiguous failures never cause unbounded automatic resends; caller may
 * restart using same event ID after explicit session reconciliation. */
void plc_cancel(PLClient *c);
#endif

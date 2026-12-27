#ifndef PL18_H
#define PL18_H
#include <stdint.h>
#define SLOT 32
#define MAX_PAYLOAD 22
#define CALL 0x10
#define TEXT 0x11
#define ACK 0x7f
#define POLL 0x00
/* Prototype slot: PL, version, type, seq big endian, len, flags=0,
   payload zero padded to 22, CRC16-CCITT-FALSE big endian. */
uint16_t pl_crc(const uint8_t *p, unsigned n);
int pl_valid(const uint8_t *p);
void pl_frame(uint8_t *p,uint8_t type,uint16_t seq,const uint8_t *data,uint8_t len);
typedef struct {uint8_t rx[SLOT],tx[SLOT],last[SLOT],have_last,clock,bitout; unsigned bits,accepted,duplicates,rejected,slots;} Link;
void pl_init(Link *l);
/* Explicit lab mode only; TH=clock, TR=MD data, D0=clock acknowledgement, TL=adapter data. */
void pl_write(Link *l,uint8_t pins);
uint8_t pl_read(const Link *l);
void pl_reset_partial(Link *l);
#endif

#ifndef PLM05_CONSOLE_RECEIVER_H
#define PLM05_CONSOLE_RECEIVER_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#define PL5_MAX_FILE 4096u
#define PL5_BLOCK 282u
#define PL5_MAX_OFFER 500u
#define PL5_PART 10u
typedef struct {
    uint8_t transfer[8]; /* big-endian canonical 16 hex digits */
    uint16_t length;
    uint8_t digest[32];
} pl5_manifest;
typedef struct {
    uint16_t game;
    uint32_t event;
    uint16_t length;
    uint32_t crc;
} pl5_offer;
typedef struct {
    uint8_t file[PL5_MAX_FILE];
    uint8_t message[PL5_MAX_OFFER];
    uint8_t part_mask[7]; /* up to 50 parts */
    pl5_manifest manifest;
    pl5_offer offer;
    uint32_t first_event;
    uint16_t game, block_mask;
    uint8_t state, live;
} pl5_receiver;
enum {PL5_EMPTY=0,PL5_STAGING=1,PL5_READY=2,PL5_FAILED=3};
void pl5_init(pl5_receiver *r);
void pl5_abort(pl5_receiver *r);
bool pl5_begin(pl5_receiver *r,uint16_t game,uint32_t first_event,const pl5_manifest *m);
bool pl5_offer_start(pl5_receiver *r,const pl5_offer *o);
bool pl5_offer_part(pl5_receiver *r,const pl5_offer *o,uint16_t i,const uint8_t *p,size_t n);
bool pl5_offer_commit(pl5_receiver *r,const pl5_offer *o);
bool pl5_finish(pl5_receiver *r);
const uint8_t *pl5_data(const pl5_receiver *r,size_t *n);
uint32_t pl5_crc32(const uint8_t *p,size_t n);
void pl5_sha256(const uint8_t *p,size_t n,uint8_t out[32]);
#endif

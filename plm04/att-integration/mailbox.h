#ifndef PIXSEL_RAM_MAILBOX_H
#define PIXSEL_RAM_MAILBOX_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Dedicated, opt-in RAM staging. No stock memory-card/OTA calls. */
#define PL_RAM_CAPACITY 4096u
#define PL_RAM_MAX_CHUNK 244u
typedef enum {PL_RAM_EMPTY=0, PL_RAM_STAGING, PL_RAM_READY} pl_ram_state;
typedef enum {PL_RAM_OK=0, PL_RAM_DENIED, PL_RAM_BAD_STATE, PL_RAM_RANGE, PL_RAM_CONFLICT, PL_RAM_CRC} pl_ram_rc;
typedef struct {
    uint8_t bytes[PL_RAM_CAPACITY];
    uint32_t lease, event, crc;
    uint16_t total, written, max_chunk;
    pl_ram_state state;
} pl_ram_mailbox;
void pl_ram_init(pl_ram_mailbox *m);
void pl_ram_revoke(pl_ram_mailbox *m);
pl_ram_rc pl_ram_grant(pl_ram_mailbox *m, uint32_t lease, bool user_approved,
                       bool both_native_owners_absent, uint16_t att_mtu);
pl_ram_rc pl_ram_begin(pl_ram_mailbox *m, uint32_t lease, uint32_t event,
                       uint32_t total, uint32_t crc);
pl_ram_rc pl_ram_write(pl_ram_mailbox *m, uint32_t lease, uint32_t event,
                       uint32_t offset, const uint8_t *data, size_t count);
pl_ram_rc pl_ram_commit(pl_ram_mailbox *m, uint32_t lease, uint32_t event);
pl_ram_rc pl_ram_read(const pl_ram_mailbox *m, uint32_t lease, uint32_t event,
                      uint32_t offset, uint8_t *data, size_t count);
pl_ram_rc pl_ram_receipt(pl_ram_mailbox *m, uint32_t lease, uint32_t event);
uint32_t pl_ram_crc32(const uint8_t *data, size_t count);
#endif

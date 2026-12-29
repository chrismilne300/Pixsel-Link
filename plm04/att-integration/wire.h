#ifndef PIXSEL_PL04_WIRE_H
#define PIXSEL_PL04_WIRE_H
#include "mailbox.h"
#define PL04_SERVICE 0x0060
#define PL04_CONTROL_DECL 0x0061
#define PL04_CONTROL 0x0062
#define PL04_DATA_DECL 0x0063
#define PL04_DATA 0x0064
#define PL04_STATUS_SIZE 18
#define PL04_MAX_VALUE 20
#define PL04_HEADER_SIZE 10
typedef struct {
    pl_ram_mailbox box;
    uint32_t highest_lease;
    uint16_t handle;
    bool armed;
} pl04_ctx;
void pl04_init(pl04_ctx *ctx);
bool pl04_arm(pl04_ctx *ctx, uint16_t connection, uint32_t lease, bool local_approved, bool isolated);
void pl04_revoke(pl04_ctx *ctx);
void pl04_disconnect(pl04_ctx *ctx, uint16_t connection);
void pl04_status(const pl04_ctx *ctx, uint16_t connection, uint8_t out[PL04_STATUS_SIZE]);
/* ATT error or zero. Only valid write requests, never commands. */
uint8_t pl04_write(pl04_ctx *ctx, uint16_t connection, uint16_t attr, const uint8_t *data, size_t len);
#endif

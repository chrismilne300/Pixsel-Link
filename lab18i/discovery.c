/* Lab18I: host-only reference decision. Not integrated into BlueRetro. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* UUID b6e11818-7b42-4f46-a1bc-18a800000001 in BLE little-endian wire order. */
static const uint8_t marker[] = {0x01,0x00,0x00,0x00,0xa8,0x18,0xbc,0xa1,0x46,0x4f,0x42,0x7b,0x18,0x18,0xe1,0xb6,0x18,0x09};

bool pixsel_candidate(const uint8_t *p, size_t n, unsigned event,
                      bool explicitly_armed, bool inquiry_active, bool slot_free) {
    /* Never use automatic inquiry alone as authorization. Connectable legacy ADV_IND only. */
    if (!explicitly_armed || !inquiry_active || !slot_free || event != 0 || !p || n > 31) return false;
    bool hid = false, match = false;
    while (n) {
        size_t len = *p++; --n;
        if (!len || len > n) return false;
        uint8_t type = *p;
        const uint8_t *v = p + 1;
        size_t payload = len - 1;
        if (type == 0x02 || type == 0x03) {
            if (!payload || payload % 2) return false;
            for (size_t i = 0; i < payload; i += 2)
                if (v[i] == 0x12 && v[i+1] == 0x18) hid = true;
        } else if (type == 0x21) {
            /* 128-bit service data: exact private UUID plus stage/version bytes. */
            if (payload < 16) return false;
            if (memcmp(v, marker, 16) == 0) {
                if (match || payload != sizeof marker || memcmp(v, marker, sizeof marker)) return false;
                match = true;
            }
        } else if (type == 0x19 || type == 0xff) {
            /* Leave Appearance/manufacturer paths entirely to existing controller logic. */
            return false;
        }
        p += len; n -= len;
    }
    return hid && match;
}

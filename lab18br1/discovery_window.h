/* Pixsel Studios — host-only discovery-policy model; no firmware integration.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef PIXSEL_DISCOVERY_WINDOW_H
#define PIXSEL_DISCOVERY_WINDOW_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PIXSEL_DISCOVERY_WINDOW_MS UINT64_C(15000)
struct pixsel_discovery_window {
    uint64_t armed_at_ms;
    uint8_t peer_addr_le[6];
    uint8_t peer_type;
    bool armed;
};
void pixsel_window_disarm(struct pixsel_discovery_window *window);
bool pixsel_window_arm(struct pixsel_discovery_window *window, bool owner_action,
                       uint64_t now_ms, uint8_t peer_type, const uint8_t peer_addr_le[6]);
/* Returns a one-shot, address-matched discovery HINT only. This never authorizes
 * connection, pairing, mutation of native state, input, or application data.
 * A caller must supply independently obtained native ownership/capacity facts.
 * The candidate marker and peer address are public, NOT authentication.
 */
bool pixsel_window_hint(struct pixsel_discovery_window *window, uint64_t now_ms,
                        bool inquiry_active, bool native_would_accept, bool known_bond,
                        bool candidate_slot_available,
                        const uint8_t *frame, size_t n);
#endif

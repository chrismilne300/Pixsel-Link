/* Pixsel Studios — host-only discovery-policy model; SPDX-License-Identifier: Apache-2.0 */
#include "discovery_window.h"
#include "pixsel_observer.h"
#include <string.h>
void pixsel_window_disarm(struct pixsel_discovery_window *w) {
    if (w) memset(w, 0, sizeof(*w));
}
bool pixsel_window_arm(struct pixsel_discovery_window *w, bool owner_action,
                       uint64_t now_ms, uint8_t peer_type, const uint8_t addr[6]) {
    /* Copy first, since a caller could explicitly rearm using its own prior addr. */
    uint8_t tmp[6] = {0};
    bool nonzero = false, not_ff = false;
    if (addr) {
        memcpy(tmp, addr, sizeof(tmp));
        for (size_t i=0;i<sizeof(tmp);i++) {
            nonzero |= tmp[i] != 0;
            not_ff |= tmp[i] != 0xff;
        }
    }
    pixsel_window_disarm(w);
    if (!w || !owner_action || !addr || peer_type > 1 || !nonzero || !not_ff) return false;
    w->armed_at_ms = now_ms;
    memcpy(w->peer_addr_le, tmp, sizeof(tmp));
    w->peer_type = peer_type;
    w->armed = true;
    return true;
}
bool pixsel_window_hint(struct pixsel_discovery_window *w, uint64_t now_ms,
                        bool inquiry_active, bool native_would_accept, bool known_bond,
                        bool candidate_slot_available, const uint8_t *f, size_t n) {
    if (!w || !w->armed) return false;
    if (now_ms < w->armed_at_ms || now_ms-w->armed_at_ms >= PIXSEL_DISCOVERY_WINDOW_MS) {
        pixsel_window_disarm(w);
        return false;
    }
    /* Never use the extension instead of a native-owned or known bonded device.
     * Coexistence with native radio activity is not yet qualified.
     */
    if (!inquiry_active || native_would_accept || known_bond || !candidate_slot_available) return false;
    /* Conservative single-report requirement; reject ambiguous batched frames.
     * Observer validates complete frame bounds before reading exact address.
     */
    if (!f || n < 15 || pixsel_observe_h4(f,n) != PIXSEL_HID_HINT ||
        f[4] != 1 || f[5] != 0 || f[6] != w->peer_type ||
        memcmp(f+7,w->peer_addr_le,sizeof(w->peer_addr_le))) return false;
    pixsel_window_disarm(w);
    return true;
}

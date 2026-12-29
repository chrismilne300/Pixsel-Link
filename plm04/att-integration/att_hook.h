#ifndef PIXSEL_PL04_ATT_HOOK_H
#define PIXSEL_PL04_ATT_HOOK_H
#include <stdbool.h>
#include <stdint.h>
struct bt_dev;
struct bt_hci_pkt;
bool pl04_target_att(struct bt_dev *device,struct bt_hci_pkt *pkt,uint32_t len);
void pl04_target_revoke(void);
#endif

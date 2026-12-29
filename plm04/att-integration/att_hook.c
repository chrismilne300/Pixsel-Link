/* BlueRetro ddfc31b opt-in adapter. Uses stock ATT response/ACL queue functions. */
#include <string.h>
#include "bluetooth/host.h"
#include "bluetooth/hci.h"
#include "bluetooth/att.h"
#include "att_hook.h"
#include "att_dispatch.h"

/* No production arm provider exists. Zero-init unarmed; no write path to grant.
 * This candidate exposes only unauthorized RAM service metadata on target. */
static pl04_ctx ctx;
void pl04_target_revoke(void){pl04_revoke(&ctx);}
bool pl04_target_att(struct bt_dev *device,struct bt_hci_pkt *pkt,uint32_t len){
    const uint32_t hdr = BT_HCI_H4_HDR_SIZE + BT_HCI_ACL_HDR_SIZE +
        sizeof(struct bt_l2cap_hdr) + sizeof(struct bt_att_hdr);
    if(len<hdr || !device || !atomic_test_bit(&device->flags,BT_DEV_DEVICE_FOUND) ||
       bt_acl_handle(pkt->acl_hdr.handle)!=device->acl_handle ||
       pkt->l2cap_hdr.len != len-(hdr-sizeof(struct bt_att_hdr)))return false;
    pl04_rsp r=pl04_dispatch(&ctx,device->acl_handle,pkt->att_hdr.code,pkt->att_data,len-hdr);
    if(!r.handled)return false;
    if(r.opcode==0)return true;
    if(r.opcode==1){
        uint16_t h=(uint16_t)(r.data[1] | ((uint16_t)r.data[2]<<8));
        bt_att_cmd_error_rsp(device->acl_handle,r.data[0],h,r.data[3]);
    }else if(r.opcode==0x13){
        bt_att_cmd_wr_rsp(device->acl_handle);
    }else{
        memcpy(bt_hci_pkt_tmp.att_data,r.data,r.len);
        bt_att_cmd(device->acl_handle,r.opcode,r.len);
    }
    return true;
}

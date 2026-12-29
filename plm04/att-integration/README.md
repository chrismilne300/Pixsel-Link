# PLM04 — optional BlueRetro ATT integration; no flashing

Pinned darthcloud/BlueRetro ddfc31be1fa14a53bfea5b0afd38305c12d5724d (source version suffix, not binary proof). host.c blob 89b69922b0f0b884515c6c9c1a625b5c83b72d19, hci.c blob 4e2f39be7dc66f765315b9375831afd893189dc8, main/CMakeLists.txt blob 9133784b5fc2dab43735e351d3a2c330c79ca102. Guarded insertions only; no stock lines replaced. Stock att_cfg.c 700ed484d6f0b809c664b8b3e8bd8a88a84283c9 and att.c 1aad82b42bc0e5e0887ae3d9e3b60b7a55f041b6 unchanged. Reuses original bt_att_cmd, bt_att_cmd_error_rsp and bt_att_cmd_wr_rsp for actual ATT response/ACL transmission. Unhandled requests fall through exactly to stock dispatcher.

mailbox.c/h byte-exact copies from PLM03 c93f47424b1556d8c332feaebb1c57159fa77552, blobs aa2d3975ad046a861e7d0106a3fbf62efe191b9f and 4ee41c9aaee5b8e9c890763ab7440305414eeedb. New parser wire.c and ATT dispatch att_dispatch.c independently host-testable.

Fresh CMake PIXSEL_LINK_EXPERIMENT=OFF: new sources not compiled, hooks undefined. ON is a discovery-only target with static zero-initialized state and **no local authorization provider**. No target API to arm, no remote arm op. Every private target write returns authorization error. Only host tests invoke explicit trusted local pl04_arm. Future integration requires local approval provider with qualified ownership separation, actual connection binding and revocation on any ownership change. Target currently revokes on HCI connect/disconnect events. No persistent lease freshness across reset; target unarmed after reset, no arm provider. Host wire context enforces strictly increasing lease per initialized context, local approval, separation and connection match. Status redacted outside matching connection. Native controller testing remains outstanding.

## Proposed wire v1
Private UUID service 56830f56-5180-fab0-314b-2fa176799b00, ctrl b01 read/write, data b02 write only; handles 0060 service, 0061 declaration, 0062 control, 0063 declaration, 0064 data. Stock last 0058. No advertisement change. Discover after stock table or exact Find By Type Value. Stock handle/range paths fall through. Conservative 23-byte ATT replies, max20 byte values at all negotiated MTUs.

LE integers:
- Status 18 bytes [version 1:u8,state:u8,lease:u32,event:u32,total:u16,written:u16,crc32:u32]. State 0 unarmed (following bytes zero), 1 armed empty, 2 staging, 3 ready.
- BEGIN ctrl [1:u8,lease:u32,event:u32,total:u16,CRC32:u32] 15B.
- DATA [lease:u32,event:u32,offset:u16,1–10 payload bytes] max20B.
- COMMIT ctrl [2:u8,lease:u32,event:u32] 9B. READY means RAM CRC only, not console receipt.
- ABORT ctrl [3:u8,lease:u32,event:u32] 9B; event 0 only if empty. Revokes lease and clears state.
- ATT write-with-response only; success or error 0x08 authorization, 0x0d length, 0x07 range, 0x80 state, 0x81 conflict, 0x82 CRC. Duplicate identical writes accepted. No remote receipt or data read; no new flash/data/OTA/config/HID/GPIO operations.
- Private prepare writes unsupported, write commands ignored. No execute issued by conforming private client. Stock handle-less execute code may rewrite config if sent by arbitrary clients; it remains unmodified, and this project does not harden it.

Host ASan/UBSan checks lengths 1–4096, 840910 data chunks (each repeated and conflict-probed), wrong handles, old lease, revocation, status redaction, stock handle passthrough. Host sizeof(ctx)=4128. No physical BLE/console transfer or timing proof. Exact compile workflow uses stock HW1 Genesis and both patched variants, no firmware artifacts. Do not flash.

## Dependency recovery
Initial target run 52600636270 failed checkout because original darthcloud/liblfds7.1.1 repository returned 404. Previous successful Lab18K log verifies gitlink da3494fef10df4681e267d8b2b8cce2c90d5a9fa. Connector confirms the exact commit object is available at swift-nav/liblfds7.1.1; retry checks both upstream gitlink and actual checkout SHA. No source version substitution.

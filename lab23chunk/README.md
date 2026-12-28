# Lab23 chunk carrier (host-only private transport research)

2026-12-28. Parent: dev/lab23-approved-bridge, commit c313b8f6292d1e4c66eb1b5669a1db74e14ef4f4. Historical Java endpoint, long-message storage, approval gate and all old tests remain byte-for-byte unchanged. No Lab18N APK change, new APK, physical radio, BlueRetro firmware, GPIO, handset, or new GATT service. This is **not** a HOGP implementation.

## Why a carrier boundary is needed

BLE ATT's fixed channel defaults to MTU 23. A Write Request, Write Command, Notification, or Indication consumes three octets for opcode and handle, leaving 20 value bytes. The Lab23 Output report 0x70 is 36 bytes excluding the report ID; its Input ACK 0x71 is 7 bytes. The larger report cannot be sent as one ordinary ATT value at the minimum MTU. Long prepared/execute writes and MTU negotiation are alternatives but bring different ownership, transaction and platform constraints. Android 14's first GATT MTU request requests 517; that is not a guarantee of the peer-negotiated MTU or successful pairing. This experiment deliberately assumes only 20 bytes and never performs MTU/long-write negotiation.

References (official):
- Bluetooth Core 6.2 Part G, §5.2 fixed channel default MTU: https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-62/out/en/host/generic-attribute-profile--gatt-.html
- Bluetooth Core Part F, §3.4.5.1, §3.4.5.3, §3.4.7.1–2: https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core_v7.0/out/en/host/attributeprotocol-att--specification.html
- Android BluetoothGatt.requestMtu documentation: https://developer.android.com/reference/android/bluetooth/BluetoothGatt#requestMtu(int)

## Provisional private carrier, version 1 (not release wire contract)

Three fixed 20-byte values for one report, with each header repeated:

| Offset | Bytes | Value |
|---|---|---|
| 0 | 1 | legacy output report marker 0x70 (not actual HID framing) |
| 1 | 1 | version in high nibble (1), fragment index in low nibble (0,1,2) |
| 2 | 4 | original report session, BE unsigned |
| 6 | 2 | original report sequence, BE unsigned |
| 8 | 12 | consecutive slices of the exact legacy report, offsets 0–11 / 12–23 / 24–35 |

Only one pending report per local approved lease, no parallel partials. A new index 0 starts/restarts a report and replaces any unfinished state; its repeated session/sequence must match its first 12 payload bytes. The receiver checks the PL/version prefix then requires indices 1 and 2 in order, same repeated metadata. Identical repeat of immediately previous index 1 is ignored; conflicting repeat, nonzero index out of order, wrong length/version/marker/session/sequence discard the partial. No per-chunk ACK. On complete assembly the unchanged historical validation and endpoint decide outcome, and state is cleared even if there is no ACK. One 36-byte in-memory buffer, 20-byte defensive copy per valid chunk; no unbounded reassembly list.

A fixed 2000 ms deadline from index 0, local monotonic clock only, is a **provisional host-test value**, not a measured safe physical timeout. A tick can clear idle expired state; receive independently checks expiry. Duplicate index 1 does not extend it. A fresh index 0 restarts the whole report (including deadline) because the sender is retrying from the beginning. Time going backwards revokes the lease. The transport owner must call revoke on disconnect, foreground loss, security/identity ambiguity, or user revocation. Stale callbacks for old opaque leases cannot change current state. Each live chunk and tick must receive trusted locally observed peer, configured session, encrypted + bonded state, and foreground state; never use wire metadata for these local facts. Security downgrade/wrong peer/session on current lease fail closed and revoke. Actual Android link-security observation is unverified and not assumed from bonding. The host harness supplies model evidence, not a real radio state.

Only a successfully assembled/validated report may return the historical exact 7-byte ACK (without new header) on a future distinct private return channel. No raw report ID is inserted into those seven bytes. The sender must use full report stop-and-wait: serialize each operation on a single ordered channel, await its transport response/confirmation as applicable, await application ACK, and retry the entire original report from index 0 after loss or timeout. A final fragment repeated by itself receives no ACK. The historical endpoint owns durable dedup (legacy peer+sequence or long-message event identity); this carrier has no durable duplicate cache. An ACK value 2 can mean that a *long-message fragment* was durably stored, not that a whole message committed; original commit semantics remain. ACK matching checks seven-byte shape, expected session and sequence, and accepted/rejected status, not freshness or authenticity. Sender must never reuse a sequence for unrelated data within the same session, or accept stale acknowledgements from an obsolete link. At 65,536 sequences the owner must resolve rollover with explicit session policy. No cross-peer trust, cryptographic authentication, protection against an approved malicious peer, or guarantee against CRC collision is introduced by this envelope; ordered single-sender transport ownership is assumed.

### Golden wire values

Original Lab20 report (hex): 00000001504c011000010800000100020003000400000000000000000000000000004a61.
Carrier chunks, exactly 20 bytes each:
- 701000000001000100000001504c011000010800
- 7011000000010001000100020003000400000000
- 7012000000010001000000000000000000004a61

Return ACK (7 bytes): 00000001000102.

One complete exchange has 60 outbound and 7 return attribute value bytes (67), compared to 36+7 (43) legacy bytes: 24 bytes of envelope overhead. It therefore needs three outgoing ordinary ATT values and one return value, not one 36-byte ATT value. Link overhead, actual throughput, retransmission, Android scheduling and BlueRetro behavior are not measured. A future GATT adapter must verify actual security and peer identity, choose appropriate private characteristics and operation ordering, enforce read/write permissions and approved lease lifecycle, preserve normal controller operation, and ensure ACK emission only on same active secure link. Do not route these values into an existing controller or HIDS characteristic.

## Reproduction

`bash lab23chunk/run-tests.sh` (JDK 17 or compatible). Checks historical source/test hashes, runs original two historical regression groups and approval-gate suite before new tests. Includes golden vectors, rejection of all 480 single-bit flips in three-chunk carrier, malformed lengths and junk, loss/conflicts/expiry, corrupted persistent storage, 100 fresh reapprovals with durable dedup, long-message commit and session rollover. Actual qualification is the CI run, not local static inspection.

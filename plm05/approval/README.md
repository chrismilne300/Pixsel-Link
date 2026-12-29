# PLM05 — host-only local approval gate

## Decision: keep the target locked

Upstream commit [ddfc31be1fa14a53bfea5b0afd38305c12d5724d](https://github.com/darthcloud/BlueRetro/tree/ddfc31be1fa14a53bfea5b0afd38305c12d5724d) matches the displayed firmware suffix, not a hardware/binary identity proof. No target sources are patched by this work. The PLM04 target is still discovery-only, never armed. This is a **host simulation of policy**, not implemented secure pairing or local approval on BlueRetro. No target firmware, GPIO behavior, stock Bluetooth, settings, memory card, OTA, or console path is changed.

### Exact source audit

The four upstream files below were retrieved at that exact commit and git-blob hashes independently verified.

| Pinned source | Blob | Finding |
|---|---|---|
| [manager.c:359–470](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/main/system/manager.c#L359-L470) | e6b30a34526e8dc827bab783c486d6270690e317 | BOOT GPIO0 is active low (32, 523–525); existing state machine owns all hold bands, double press, reset, inquiry, disconnect, power and factory reset. External adapter shifts the state. Do not overload a button gesture or manager command with approval. |
| [hci.c:1055–1084](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/main/bluetooth/hci.c#L1055-L1084) | 4e2f39be7dc66f765315b9375831afd893189dc8 | Native BLE branch uses stored LTK or SMP; separate config branch stores only DEVICE_FOUND and ACL handle. Disconnect special-case 1459–1488; auth/encrypt events 1491–1513 and 1562–1583 search only normal device table. No trusted config identity or equivalent link-security evidence. |
| [host.c:339–360](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/main/bluetooth/host.c#L339-L360) | 89b69922b0f0b884515c6c9c1a625b5c83b72d19 | Unmatched ACL ATT packets go to separate config object and return before normal SMP path. Handle/address lookup 461–479 searches normal table only; config accessor 509–512 gives separate object. |
| [smp.c:235–282](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/main/bluetooth/smp.c#L235-L282) | 8fc435d25303e0dda7a75863d9aa29f91b4b6435 | Native SMP uses no-input/no-output, no OOB, bonding; random branch uses zero TK and does not validate remote confirm. Cannot adopt this as proof of authenticated/MITM-resistant config identity. |

Manager factory-reset function (527–539) can erase OTA metadata, reset filesystem, disconnect and restart. No experimental long-hold instruction. No modification or interception of existing gestures. Native disconnect alone does not prevent native reconnection or establish wired ownership. Device name, address, handle, successful configuration connection, CRC, mobile app checkboxes and OTA capability are not peer authentication or physical local consent.

### Host policy

Use the unchanged PLM04 parser/dispatch/mailbox at commit aff553c810a8341b9947dd0965e103e8244752d2. All proof flags, binding and local-event values are synthetic in this model. Production provider must supply them from independent authenticated state, never from a packet. This gate has no pairing/crypto implementation and is deliberately not linked into firmware.

- The provider reports a unique, strictly increasing authorization generation within this boot, bound to an opaque independently verified peer ID and active configuration ACL handle. A generation is issued only when proof is complete; invalid or revoked epochs cannot be reused. A new generation cannot be used without fresh approval, even when a numeric ACL handle is recycled.
- All six claims are mandatory: known live snapshot, config link, verified allowlisted peer, MITM-resistant authentication, current encryption, and both native owners absent/reserved. Unknown or false claim immediately cancels and clears private RAM.
- Observe first; candidate expires after 15 seconds. A trusted local event, physically independent of remote ATT, must identify the exact candidate, be strictly newer than every consumed event sequence and be less than 2 seconds old, with time no earlier than candidate observation. Event cannot create its own candidate, grant while active or extend a lease. Invalid events are consumed.
- A grant permits one PLM04 lease for 60 seconds from confirmation; generation and lease counters never wrap. Abort, cancellation, link change, snapshot loss, expiry or monotonic clock regression revoke. Clock regression latches closed until fresh initialization. Remote reads remain redacted and writes rejected without authorization; stock ATT remains delegated.
- Every caller (including future READY readback) must use the same serialized trusted owner, observe fresh live state before private accesses, and poll even without ATT traffic for expiry/ownership loss. The observe result means candidate validity, **not** permission; private accesses must also require armed wire state and exact handle. Never invoke the underlying pl04_arm directly outside the gate. Reset starts unarmed; provider must prevent stale cross-boot events, enforce unique qualified epochs and guarantee current identity/ownership, including races. Fields and structs are host C interfaces, not opaque process-level security boundaries.

Host model tests (GCC ASan/UBSan): 1024 flag/identity/handle/generation/snapshot combinations, ten ownership/identity revocations with READY buffer erased, real PLM04 C transfer, ACL handle reuse, stale lease/event, candidate and lease boundary, abort, clock rollback/overflow, lease overflow, 616 stock passthrough probes. No actual radio or hardware. Default lease/confirmation durations are chosen conservative prototype values, not measured target transfer timing.

### Integration gates (not implemented)

A real production provider needs qualified hardware information and an independent, authenticatable, explicit local confirmation path that does not change any stock BOOT actions. It also needs validated cryptographic peer/link identity, authenticated config service access with freshness and link-generation tracking, and atomic wired/native ownership observation/reservation with asynchronous revocation and monotonic timing. Only after independent tests may the host gate inform an opt-in target implementation. Existing stock config protocol must remain intact. No fake provider, no flash, no OTA writes, and no claim of complete controller compatibility.

Run locally against the verified PLM04 folder: bash plm05/approval/run.sh path/to/plm04/att-integration

# PLM01 — project ownership checkpoint (27 Dec 2026)
 
Status: development gates established and fresh host tests passed; product not complete. Hardware test evidence cannot be substituted by CI, emulation or static analysis.

| Component | Recovered / new baseline | Remaining |
|---|---|---|
| Android BLE diagnostics | Lab18L physical Pixel joint registration/local advertising; Lab18N separates scan/private/neutral HID, 39 Java assertions + 6 Python tests, signed APK CI | Windows independent reception, approved peer/bond, distinct nonce echo, then separately qualify HOGP |
| Console outbound long messages | Lab23 original frame protocol / C adapter / Java receiver; PLM01 12 host groups and 484-byte exact interoperation after lost ACK and Java restart, original Java 20 test groups | 68000 build and timing, nonblocking physical slot driver, reverse direction, integration with authorised game |
| Photos | Lab17 2-pass stream; PL14IR 48 archived emulator framebuffers independently rechecked; new lossless GBC planar to MD packed bridge, 104 test images and 2 real recovered fixtures | Physical GBC IR/handset carrier, transport and receipt, user-facing album/game integration |
| XBAND keyboard | Lab31 34 host groups rerun; physical routing intentionally disabled | safe direction/timing, real wired driver, recovery-capable adapter, keyboard test |
| BlueRetro | exact upstream ddfc31b reference, stock-vs-opt-in passive observer, no report route | exact board and recovery plan; user adapter has no external USB; no experimental flash; preserve original mappings/bonds |
| QuickShot | MM38B26 native factory lifetime audit (54 static + 4 synthetic scanner tests); UP54 disconnected W0 package recovered | W0 actual Windows; W1 power, W2 read-only metadata only after separate authorization; exact provider and teardown lifetime; per-device verified backup before write |
| Product ideas | text, game-triggered prerecorded calls, photo transfer, optional XBAND and future cross-console | no end-to-end game or handset feature qualified |

## Physical test priority
1. Pixel Lab18N scan-only against Windows (Nomad/BlueRetro and unrelated accessories off). Capture both logs; no pairing yet. This replaces Lab18M physical test instructions.
2. Subsequent explicit isolated private echo after a matching advertisement — not before. 
3. Independently UP54 W0 with BOTH K750i handsets unplugged throughout, no flashing or driver changes. Unsigned dev build: if OS/AV blocks it, stop without bypassing.
4. Current BlueRetro is a protected control, not test target. Separate recovery-capable hardware or board-specific verified backup/rollback required before flashing any firmware. No purchase or board disassembly authorised. Old v25.04 archive not an exact backup.

## Source custody
Master: dev/master-plm01. Android: dev/lab18n-pc-diagnostics commit 160356304831a9fb02246b905ebb27b399f21332. BlueRetro: dev/lab18br1-passive-diagnostics. K750i: dev/pixsel-link-quickshot-b26 commit 859a3bc87dd772c7b54a64e2c18af28f303ff83c in separate K750i repository. Historical Lab17/23/31 and PL14IR original archives retained in Library; SHA256 records under evidence.
 
## Project controls
No branch merged into main, no handset programming, no adapter OTA, no modification of existing bonds or mappings. No full product/release designation until the entire device path is validated. Targeted host development may continue independently of physical tests, but release remains blocked until physical evidence.

Android follow-on: dev/lab23-approved-bridge commit c313b8f6292d1e4c66eb1b5669a1db74e14ef4f4, CI 52036351516. 384 new approval-gate assertions and 20 historical regression groups. Exact 36-byte report/7-byte ACK, local peer/session/foreground and trusted observed security gate. The master branch imports the exact bridge for host interoperability; modeled security and local test approval are not real Bluetooth pairing or authentication.

Master CI third pass: run 52036492146 job 160895048942, source 30254b8ade6c037816c51fc1c056ddfb061b1275. Both ungated legacy and gated host C-to-Java paths passed 484 bytes, 49 fragments + commit, with explicit simulated local approval and reapproval after restart. 384 approval assertions, 104 photo patterns, all previous regressions passed. Model-only security state. BlueRetro source CI run 52036098077 includes two target variants, with host checks completed and target compile not assumed until actual result.

BlueRetro final compile gate: both jobs in CI 52036098077 succeeded. Passive observer 604512 padded bytes vs disabled 603552 (+960); unchanged IRAM 125271/131072 and DRAM 55516/124580. Partition table hash matches Lab18K; target image hashes differ, not exact rollback. No flashable binary delivered or hardware tests. Both original and new host checks passed (9 observer + 7 window groups), runtime window absent in map; the disabled exact-source equivalence and opt-in passive-only design preserve stock routing at the source level, not proven on hardware. Existing controller and mouse behavior require physical regression. Native report route and Mega Drive reverse channel remain unimplemented.

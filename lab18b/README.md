# Pixsel Link Lab18B
Separate diagnostic variant derived from Lab18A. See evidence/Lab18A_Hardware_Findings.md for verified hardware findings and staged test procedure.

Includes target-only BLE scan, bounded Android discovery (not strict Classic-only), local-only candidate and virtual-cable details, ACL transport where supported, monotonic connection callback timing, one foreground registration restore when needed, no auto-connect, explicit stop. No firmware or bond changes. Uses same SDP descriptor and no photo payload. The selected adapter's actual Classic BD_ADDR matches the prior BLE address in both source traces. Android's cached type alone is not a radio capability test.

Build: official Android SDK 35, build-tools 35.0.0, Java 17; bash build-apk.sh. CI uses Ubuntu 24.04. Package com.pixsel.link.lab18b; separate debug signature. Run host-side parser tests: cd tools && python3 -m unittest -v. Raw phone snoop is not accessible to an ordinary app. Parser accepts H4 BTSnoop v1 only and never exports packet data or unrelated device addresses; coverage and attribution limitations apply. No live hardware runtime verification yet.

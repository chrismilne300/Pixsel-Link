# Lab18A – Classic HID diagnostic (18 December 2026)

Standalone foreground Android app for a controlled comparison with Lab17. The exact SDP strings, gamepad subclass, 24-byte descriptor, API range and neutral report are retained. No image selection, photo transmission, Bluetooth class changes, identity spoofing, firmware changes, bond deletion or network access. Separate package `com.pixsel.link.lab18a` and independent debug signature; Lab17 remains installed.

Lab17 recovered APK SHA-256: 2e5cea1e5708f602147779017532be7d50f5c24079fd72ea1884ec9dfb61b477 (matches original evidence). Previous certificate digest f3f9f2940130c5d1ad3b1a45a1a065bbabf1c99dd172d58705e927933f932c37.

## Test
1. Close Lab17, Bluke and JoyCon Droid; turn off Elves 2. Keep the original BlueRetro firmware and receiver.
2. Open Lab18A, grant Nearby devices, enter the actual BlueRetro Bluetooth address (or select existing bond). Register HID; wait for callback registered=true.
3. Press Make phone discoverable, accept Android prompt, leave app foreground; power on BlueRetro in normal pairing mode and wait up to 120 seconds. Mark snapshot. Do not use config webpage during trial.
4. If connected, press Send one neutral report only; report return is submission, not proof of receipt. Use receiver, not a normal game.
5. Copy diagnostic log, paste into chat privately. Addresses and unrelated device events omitted. Re-run separate app-initiated trial only if requested, with selected target, and no concurrent discovery.
6. Stop HID session; existing bonds unchanged. Android can unregister when app leaves foreground. Effective local CoD, SDP packets, authentication and controller-side receipt require HCI/BlueRetro traces; application callbacks are not sufficient.

Build using Android SDK platform 35 and build-tools 35.0.0: `bash build-apk.sh`. Do not publish raw Bluetooth traces or pairing keys.

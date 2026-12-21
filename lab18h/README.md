# Lab18H — neutral advertising probe
21 Dec 2026. Parent: Lab18G. Source-only until official SDK CI completes; no physical Lab18H test yet.

## Lab18G hardware acceptance
Chris's Pixel 7 API 37 screenshot 2026-12-21 (Screenshot_20261221-143255.png) shows:
- Nearby permission granted; LE feature true; zero active/pending GATT client/server connections before and after opening each server.
- Private CONTROL addService true; onServiceAdded status 0, UUID match true; local lookup true; CONTROL REGISTRATION PASS.
- Standard HIDS (1812) addService true; onServiceAdded status 0, UUID match true; local lookup true; HIDS REGISTRATION PASS.
- Both tests logged clearServices requested and GATT server closed.
- No pairing, advertising, remote discovery, full HOGP implementation or report exchange proved. Cleanup log is local evidence only. Lab18G unchanged.

## Why Lab18H is separate
Lab18D–F established the unchanged BlueRetro ddfc31b first-discovery gate: new unrecognized LE controllers require the applicable top-level Appearance, or a separate genuine identified route. Public Android advertising APIs do not expose an arbitrary Appearance setter. A HIDS UUID advertisement itself does not satisfy that gate. Positive local GATT registration does not change it.
This probe therefore does NOT claim to be an HID controller and is not a BlueRetro test. It separates ordinary advertising acceptance and possible independent over-the-air reception from that gate. Full HOGP implementation is postponed until a compatible discovery route is agreed; a source-only, opt-in BlueRetro generic-HID discovery policy is a possible separate owner decision. No firmware alterations implied.

## Test procedure (optional, only after verified APK)
1. Keep BlueRetro/Nomad off, other accessories disconnected, and Bluetooth enabled. Use the separate package com.pixsel.link.lab18h.
2. Grant Nearby devices permissions, tick isolation, start the 15-second test. Leave app open. A local success callback establishes advertising start acceptance; error code or absent callback is not success.
3. If a second independent BLE scanner is available, scan for service-data UUID b6e11818-7b42-4f46-a1bc-18a800000001 and bytes 18 08 during the window. On a separate device observe disappearance after stop (respect scanner caching); this proves reception of this private marker only. No need to buy or modify hardware. Without a scanner, remote receipt remains untested. Do not attempt to connect or pair.
4. Copy the resulting diagnostic log. If error, stop and report; do not reset existing bonds or alter firmware. App does not log peer addresses.
Scope: private service data only, no advertised HID identity/name/manufacturer, nonconnectable and API 34+ nondiscoverable setting, low transmit power, system 15-second timeout plus local cleanup on timeout, stop, pause and destruction. A scanner may still observe the marker; the platform controls actual over-air behavior. No GATT service opened.

## References
- https://developer.android.com/reference/android/bluetooth/le/BluetoothLeAdvertiser
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseSettings.Builder
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseData.Builder
- Lab18D–G branch records.

# Pixsel Link Lab18G — isolated GATT registration
Parent: a19095d055184c5536db9338d2792af2009525f6 (Lab18F), 19 Dec 2026.

## Purpose and scope
The unresolved direct wireless discovery gate is unchanged. This diagnostic isolates the independent question of local GATT database registration on Chris's Pixel 7. It is not a controller implementation or direct connection test. Added credentials: none; only Nearby devices BLUETOOTH_CONNECT permission. No scan, advertising, Bluetooth name changes, bond requests, hidden APIs, radio identity impersonation, network access, firmware or hardware changes. No firmware build, cables or laptop bridge.

## Source investigation
- Android public AdvertiseData.Builder documents UUID/service/manufacturer/transport data/name/TX power, but no standard GAP Appearance setter. Public BluetoothDevice.getLeAppearance (documented API version 37.2) is a remote-device cache read, not a local setter; not assumed available on the Pixel OS. No supported Pixel 7-specific public HOGP-peripheral/Appearance setter identified in reviewed SDK documentation. Absence of a documented route is not proof no private system implementation exists.
- BlueRetro ddfc31b hci.c lines 1098–1155 (exact blob verified in Lab18F) accepts a previously stored LE LTK or directed advertisements outside the initial HID field gate. Neither path establishes the initial HID bond for an unrecognized phone. Android createBond is a general pairing workflow, not a method to populate BlueRetro's controller-specific LE key table; config GATT links use a different role (Lab18D). No genuine existing phone HID bond evidence, no claim ordinary LE pairing is impossible. Directed advertising is not demonstrated via an ordinary public Android advertising API; do not use keys/address manipulation. No new on-radio experiment.
- Android BluetoothManager.openGattServer, BluetoothGattServer.addService, onServiceAdded callback and encrypted attribute permissions are public. The callback and local server lookup are the bounded measurements; neither proves remote visibility, HOGP compliance, encryption or operation. Existing GATT clients may receive a service-change notification when services are added or removed. The phone's actual Bluetooth stack build is not known; public API compatibility does not prove the HIDS service is accepted. The prior AOSP-derived Java server evidence is retained in Lab18F, not reasserted as exact Pixel source.

## Test design
One independent package com.pixsel.link.lab18g, Android 12/API 31 minimum, SDK 35 target. The control service uses a private 128-bit UUID and similar attribute structure to the standard 1812 HID service. Four attributes (HID Information, Report Map, Control Point, input Report), two descriptors (CCC, report reference); private equivalents except CCC for the control. Attribute values are intentionally not served; no functioning HOGP server, notifications or report transmission. Both experiments request encrypted permissions; this checks registration, not encryption negotiation. Each opens an independent GATT server, evaluates addService return + onServiceAdded status + matching UUID + server.getService(), clears and closes immediately. No second registration before a successful private control result. Ten-second callback timeout, foreground-only, generation guards for late callbacks, stop on unexpected client activity. Existing/pending GATT client/server connections checked twice, although platform visibility and races mean this cannot guarantee physical isolation. User must turn off BlueRetro/Nomad and disconnect/power off nearby Bluetooth accessories. No app-initiated peer connect or ad; system Bluetooth remains active and can independently communicate. Do not infer no radio traffic at all. App deliberately does not log names or addresses of peers. ClearServices requested and close called; not a remote confirmation of cleanup.

## On Pixel
1. Leave BlueRetro/Nomad off, disconnect other Bluetooth accessories, keep phone Bluetooth enabled.
2. Install the separate signed diagnostic APK. Open and grant Nearby devices permission.
3. Tick isolation confirmation. Tap private control. Wait for result.
4. If control PASS tap HID registration. Wait for result. Do not leave app while running.
5. Copy diagnostic log and share only with project chat. No bug report or re-pairing needed. If control fails/timeout, do not try to force HID registration. If HIDS fails after control passes, record exact code; different UUID/attributes may be implicated, not proof of Android ban. If both pass, local registration established, discovery still blocked. Stop/close immediately.
6. If app reports cleanup errors or connection appeared, stop and report log; do not reset bonds or firmware.

## Build and verification
Build with official Android SDK platform 35 / build-tools 35.0.0 and Java 17 using build-apk.sh; separate branch workflow. CI verifies APK signature and badging. Debug key not a distribution identity. No connected-device test in CI. Source audit in tools/verify_scope.py confirms permission and forbidden operation checks; it is a regression guard, not a runtime security proof.

## Sources
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseData.Builder
- https://developer.android.com/reference/android/bluetooth/BluetoothDevice#getLeAppearance()
- https://developer.android.com/reference/android/bluetooth/BluetoothManager
- https://developer.android.com/reference/android/bluetooth/BluetoothGattServer
- https://developer.android.com/reference/android/bluetooth/BluetoothGattCharacteristic
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- Lab18D–F on this repository.

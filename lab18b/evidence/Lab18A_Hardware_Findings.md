# Lab18A hardware evidence — 18 December 2026

Parent: e780419b757c5b182cb370320bb1df4415699df3. Preserve original APK and ROM, adapter firmware, existing bonds. Pixel 7 / BlueRetro MD-GEN F33E. All timestamps UTC, screenshots are partial log windows, not a full HCI trace.

Original screenshots remain in Chris's private Library; below are exact names and original SHA-256 plus private Library references (do not publish raw screenshot identifiers outside this project).
| Original | SHA-256 | Private source |
|---|---|---|
| 1000011873.png | 6a1df34587bd3b85ee936dcf04d8f4a02c7cfe85796bb46ea49ee6f2db36a278 | [original](https://chatgpt.com/library?file_id=libfile_3f20361458808191aae56e31ac041056&account_id=personal) |
| 1000011874.png | 6cc9aa924c4b1512d51d43916fcb05f1413792f2d90f0d6d3c961b67981477e5 | [original](https://chatgpt.com/library?file_id=libfile_34c435bfe6e88191b7170fc0c9d12866&account_id=personal) |
| 1000011875.png | c646de16609f59720f6f6674e09b2dbe724aeab3d9d258cbb55c42b318261b0f | [original](https://chatgpt.com/library?file_id=libfile_4a3ba112e25081918c3b983868c2d9db&account_id=personal) |

- 1873: registration true 15:28:36; background at 15:28:53.643 and registration false at 15:28:53.663; foreground at 15:29:27.482 but no re-register. Selected host bond=10, type=2, HID disconnected.
- 1874: 15:32:24.062 discoverability dialog accepted 120 seconds; scan mode 23, registered true, bond=10, type=2. Manual snapshot 15:33:53.562 (~89.5s later) still scan mode 23 and registered true, bond=10. No successful connection observed, not proof of no radio activity between snapshots.
- 1875: 15:35:39.879 connect return true; CONNECTING 15:35:39.894; DISCONNECTED 15:35:41.833 (1.939s between callbacks); duplicate DISCONNECTED .848. At 15:35:59 and 15:36:45 still registered true, no bond, type=2. No HCI failure reason or authentication event is available in screenshots.
- Other host (redacted) at registration is a virtual-cable association, not proof of active laptop connection. Identify locally in Lab18B without deleting any bond.

## Address audit (prior BlueRetro traces, not simultaneous with this test)

Both uploaded 131072-byte traces contain HCI Read BD_ADDR command (0x1009) at offset 719 and successful Command Complete event at offset 733: event 0x0e length 0x0a, command credits 5, opcode 0x1009, status 0; little-endian address matches the exact address entered in the screenshots (ending F3:3E). Both contain Write Scan Enable at 2423 (0x0c1a, 0x02 page scan only), LE Set Advertising Parameters at 2522 (0x2006, own address type public 0), and LE Set Advertising Data at 2568 (0x2008, Flags 0x06 general discoverable + BR/EDR not supported in advertising, BlueRetro MD-GEN name). Matching command complete status zero for scan enable and adv params; source agrees. Advertising flag is NOT proof that controller lacks Classic hardware; successful Elves trace carries Classic HID. Thus no evidence of a second Classic address; no reason to guess one. The Pixel may classify this advertising identity LE-only; this classification is not the adapter's actual hardware capability. Page-only Classic scanning means a negative Android discovery result alone does not disprove connectability.
Source: https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c (581-587, 760-763, 801-823, 1631 onward); installed dirty build may differ, observed command bytes corroborate specific claims.

Android docs: https://developer.android.com/reference/android/bluetooth/BluetoothDevice#getType()
https://developer.android.com/reference/android/bluetooth/BluetoothHidDevice.Callback#onAppStatusChanged(android.bluetooth.BluetoothDevice,boolean)
https://developer.android.com/reference/android/bluetooth/BluetoothAdapter#startDiscovery()
https://source.android.com/docs/core/connect/bluetooth/verifying_debugging

## Lab18B boundaries
No root, firmware, adapter configuration writes, hardware changes, bond removal, class override, profile spoofing, raw HCI access or repeated automatic connection. Original descriptor, SDP and neutral report are unchanged. Diagnostic app uses an independent package/signature. Application callbacks do not expose controller rejection codes. H4 BTSnoop summary utility reports target-specific status events only; tests synthetic, not Pixel captures. No evidence to conclude that a virtual cable association or the advertising flag is the actual rejection cause.

## Test sequence
1. Close Lab18A and all other phone HID apps; turn off Elves 2. Leave BlueRetro original settings. Enter verified address; register. Inspect virtual cable host; share only whether it is the laptop/BlueRetro/unknown, not another address.
2. Press BLE scan only, wait 15s. Press Android discovery, wait for completion (up to 20s; can include BLE). View candidates, no auto-selection. Copy log. No connection while scanning.
3. Leave and return once: expect foreground restore after unregister. Stop button must disable re-registration; no auto-connect.
4. If deeper test requested, separately enable Android Developer options Bluetooth HCI snoop (restart Bluetooth as documented, full capture may contain sensitive data); start a single bounded attempt, then disable snoop. Capture fresh BlueRetro trace after attempt if desired. Extract relevant btsnoop_hci.log locally from bugreport (do not share the full bugreport or raw snoop). Run `python3 tools/hci_summary.py path/to/btsnoop_hci.log YOUR_ADAPTER_MAC` and share only text summary. If filtered capture unavailable or incomplete, report absence of proof. No unpair/reset.

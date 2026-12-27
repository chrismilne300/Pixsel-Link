# Lab18BR1 — actual second-stage HW1 Genesis build results

Workflow [52036098077](https://github.com/chrismilne300/Pixsel-Link/actions/runs/52036098077), source commit 4837ddcd97348127e8784aaa3144372375278920. Both target variants passed including exact preimages, Lab18J's original 7 host groups followed by Lab18BR1's 9 observer + 7 window groups, patch check, original-disabled host projection, upstream IDF target compilation, partition capacity and map symbol guards. The host-only window is excluded from firmware in both variants. Upstream ref ddfc31be1fa14a53bfea5b0afd38305c12d5724d; ESP-IDF v5.5-dev-698-g030c9957db; both jobs logged container digest sha256:5ed5f74fc353e68cc99cab20b9100547aaf1f9cf387185d25c483338a049f1c8.

| Variant | CI job | Padded app bytes | Unpadded bytes | IRAM used | DRAM used | Flash code | Flash data | App partition free |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Patched default-disabled | 160893793119 |603552|603427|125271|55516|362102|92368|445024|
| Passive observer on | 160893792908 |604512|604391|125271|55516|362762|92672|444064|

Observer overhead over default-disabled +960 padded, +964 unpadded, +660 flash code, +304 flash data, no static IRAM/DRAM map increase. +352 padded bytes over prior Lab18K observer build. IRAM free 5801, DRAM free 69064; static values not runtime measurements. Default-disabled padded/ unpadded size and static memory match historical Lab18K. Host-only patch was three files, 21 insertions and 3 deletions relative to Lab18J; no stock HCI/SMP/ATT/mapping/storage edits.

| Variant | App SHA256 | Bootloader SHA256 |
|---|---|---|
|disabled|22fa4b70f752408b2905ddb4d57439b85f068e4b8dc4ae6d7103648558bb5b9f|995ecdb51ac35961f8eeadf381e0b967a63c4d22f0fcf319433a776fe54954bd|
|observer|6de26b2adc366dc50abaa0f0f61a75c90faf41b355e4a430bab36c9282a07477|753458600ba2f2b6e36198caa9d9a9973dea8203b7c511d186fe882c904d6647|

Both partition hashes match Lab18K reference: 49265ec0998331dbe5f180e443fd71b24725b34d25c683648bc3787e7fa079b0. App and bootloader hashes differ; no binary equivalence or verified installed-device rollback inferred. CI evidence-only artifacts: disabled 17946910607 (SHA256 1922ffec998cc7cb58d3432d95d151d3beab373b147e4f626dd19404620dcd62); observer 17946855476 (SHA256 59623bd81cb6e9850677c05154efa35e25d137b7a9c5fc55c5c771a057090eb6). No flashable images uploaded. Existing physical BlueRetro firmware, pairings, mappings and controller functionality remain untouched. No RF, latency, pairing or actual wired regression result claimed. Chris confirmed his BlueRetro has no external USB socket; see recovery evidence. Do not install this build on that adapter.

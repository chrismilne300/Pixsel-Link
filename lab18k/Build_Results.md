# Lab18K HW1 Genesis build results — workflow 50837263523
All three jobs completed success under ESP-IDF v5.5-dev-698-g030c9957db, upstream ddfc31be1fa14a53bfea5b0afd38305c12d5724d. Source and observer map-symbol guards succeeded. Build logs and evidence-only artifacts retained by GitHub.
| Variant | Job | App bytes | IRAM used | DRAM used | App SHA256 | Bootloader SHA256 |
|---|---:|---:|---:|---:|---|---|
| upstream | 156899768574 |603552|125271|55516|8b7668100420383da2f0a22e0ead40ce2dbd9e3858e691395d41ae9f00c272e1|b95388b19348fe6b737e0de02a4028d32aa79ddab00216516621a164d021401c|
| patched-disabled |156899768503|603552|125271|55516|28008c0c2db4e730ab1782dce9b1c913fd85eaa7912bd6d01bbacb1513a7c763|bf0fc2c7b19493dee5c918188cba386b08f9c6af2be0a8bca47bb49c4f06fb5e|
| patched-observer |156899768036|604160|125271|55516|46bcda934be98ace84a904805b41743ea06f5212c366407d577b18f82a95d9fb|1b35c6b1493cbd4bd5c8e9c8e3ce908f4777d4fb074e62a122acc61606f9c56a|
All partition table SHA256 49265ec0998331dbe5f180e443fd71b24725b34d25c683648bc3787e7fa079b0. Observer costs +608 padded image bytes, +612 unpadded size (603427->604039); IRAM remaining 5801 bytes, DRAM remaining 69064 bytes (static map, not runtime heap). App partition 1048576 bytes, observer 444416 bytes remain. App and bootloader hashes differ (cause not verified; likely build metadata) so disabled equivalence not established from size alone. No hardware tests or actual firmware backup. Artifacts deliberately only build evidence, no flashable image delivered. Keep all existing functionality protected, no flash/reset.

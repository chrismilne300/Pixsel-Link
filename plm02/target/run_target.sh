#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out="${1:-/tmp/plm02-m68k}"
mkdir -p "$out"; out="$(realpath "$out")"
CC=m68k-linux-gnu-gcc; cross=m68k-linux-gnu-
"$CC" --version | head -1
qemu-m68k --version | head -1
qemu-m68k -cpu help > "$out/cpu-models.txt" 2>&1 || true # QEMU lists models and exits 1
cat "$out/cpu-models.txt"
grep -qx m68000 "$out/cpu-models.txt"
flags=(-m68000 -Os -ffreestanding -fno-builtin -fno-pic -fno-pie -fno-stack-protector -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -fstack-usage -Wall -Wextra -Werror -Iplm02/target/include)
for file in master-integration/console/pl_client.c master-integration/historical_lab23/link.c master-integration/historical_lab23/transport.c master-integration/photo/pl_photo.c plm02/target/support.c plm02/target/probe.c; do
  "$CC" "${flags[@]}" -c "$file" -o "$out/$(basename "$file" .c).o"
done
"$CC" "${flags[@]}" -Dmain=plm_test_main -c master-integration/console/test_client.c -o "$out/test_client.o"
"$CC" -m68000 -c plm02/target/start.S -o "$out/start.o"
"$CC" -m68000 -nostdlib -static -no-pie -Wl,-e,_start,-Map,"$out/target.map" -o "$out/target.elf" "$out"/{start,support,probe,pl_client,link,transport,pl_photo,test_client}.o -lgcc
"${cross}readelf" -h "$out/target.elf" | tee "$out/elf-header.txt"
"${cross}size" "$out"/{pl_client,link,transport,pl_photo,probe,support,test_client}.o "$out/target.elf" | tee "$out/sizes.txt"
"${cross}nm" -u "$out/target.elf" | tee "$out/undefined.txt"
test ! -s "$out/undefined.txt"
"${cross}objdump" -dr "$out/target.elf" > "$out/disassembly.txt"
cat "$out"/*.su | tee "$out/stack-usage.txt"
# No fallback to a newer CPU. No claim of 68000 cycle timing.
timeout 60s qemu-m68k -cpu m68000 "$out/target.elf" | tee "$out/target-run.log"
grep -q "ALL 12 GROUPS PASS" "$out/target-run.log"
grep -q "PLM02 TARGET PROBE COMPLETE" "$out/target-run.log"

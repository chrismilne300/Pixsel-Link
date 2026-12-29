#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=${1:-/tmp/plm03-uart}
mkdir -p "$out"; out=$(realpath "$out")
sources=(plm03/uart-model/uart_model.c plm03/uart-model/test_uart_model.c master-integration/wired-gate/wire_gate.c master-integration/historical_lab23/link.c master-integration/historical_lab23/transport.c master-integration/console/pl_client.c)
cc -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined "${sources[@]}" -o "$out/uart_host"
"$out/uart_host" | tee "$out/host.log"
if [[ "${2:-}" == --target ]]; then
 m68k-linux-gnu-gcc --version | head -1
 qemu-m68k --version | head -1
 qemu-m68k -cpu help > "$out/cpu-models.txt" 2>&1 || true
 grep -qx m68000 "$out/cpu-models.txt"
 m68k-linux-gnu-gcc -m68000 -Os -ffreestanding -fno-builtin -fno-pic -fno-pie -fno-stack-protector -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -Wall -Wextra -Werror -Iplm02/target/include -nostdlib -static -no-pie -Wl,-e,_start,-Map,"$out/target.map" "${sources[@]}" plm02/target/start.S plm02/target/support.c -o "$out/uart_target.elf"
 m68k-linux-gnu-readelf -h "$out/uart_target.elf" | tee "$out/elf-header.txt"
 m68k-linux-gnu-nm -u "$out/uart_target.elf" | tee "$out/undefined.txt"
 test ! -s "$out/undefined.txt"
 m68k-linux-gnu-objdump -dr "$out/uart_target.elf" > "$out/disassembly.txt"
 timeout 60s qemu-m68k -cpu m68000 "$out/uart_target.elf" | tee "$out/target-run.log"
 grep -q "PLM03 UART MODEL PASS 430 scenarios, 718 request/reply slots, 103 endpoint reports" "$out/target-run.log"
fi

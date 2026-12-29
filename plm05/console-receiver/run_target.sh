#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC="$ROOT/plm05/console-receiver"
TGT="$ROOT/plm02/target"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
python3 "$SRC/generate.py" > "$OUT/fixtures.h"
CC=m68k-linux-gnu-gcc
FLAGS=(-m68000 -Os -g -std=c11 -Wall -Wextra -Werror -fno-builtin -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fstack-usage -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -I"$TGT/include" -I"$OUT")
for source in "$SRC/receiver.c" "$SRC/sha256.c" "$SRC/test.c" "$TGT/support.c"; do
    "$CC" "${FLAGS[@]}" -c "$source" -o "$OUT/$(basename "$source" .c).o"
done
"$CC" -m68000 -c "$TGT/start.S" -o "$OUT/start.o"
"$CC" -m68000 -nostdlib -static -no-pie -Wl,-e,_start -o "$OUT/receiver.elf" "$OUT/"*.o
qemu-m68k -cpu m68000 "$OUT/receiver.elf" | tee "$OUT/result"
grep -q '^PASS 39 receiver scenarios, 19 exact fixtures, 63 PLF1 blocks, 14089 binary bytes;' "$OUT/result"
m68k-linux-gnu-size "$OUT/receiver.o" "$OUT/sha256.o" "$OUT/receiver.elf"
cat "$OUT/receiver.su" "$OUT/sha256.su"

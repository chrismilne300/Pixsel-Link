#!/usr/bin/env python3
"""Inspect actual Xtensa ELF placement; no device code is executed."""
import re, subprocess, sys
elf=sys.argv[1]
tool="xtensa-esp32-elf-objdump"
symbols=subprocess.check_output([tool,"-t",elf],text=True)
sections=subprocess.check_output([tool,"-h",elf],text=True)
disasm=subprocess.check_output([tool,"-d",elf],text=True)
expected=["px_prepare","px_finish","pw_init","pw_stage","pw_select","pw_edge","pw_end","pw_abort"]
failed=[]
for name in expected:
    rows=[x for x in symbols.splitlines() if x.split() and x.split()[-1]==name]
    print(name,rows or "MISSING")
    if len(rows)!=1 or ".iram" not in rows[0]:
        failed.append(name)
# Identify named targets in these functions for manual review. This is not
# a complete call graph (indirect calls and literal pools need further review).
active=False
for line in disasm.splitlines():
    m=re.match(r"^[0-9a-f]+ <([^>]+)>:",line)
    if m:
        active=m.group(1) in expected
        if active: print(line)
    elif active and re.search(r"\b(call\w*|l32r|j)\b",line):
        print(line)
print(sections)
if failed:
    raise SystemExit("Missing or non-IRAM required functions: "+", ".join(failed))
print("PASS required exported consumer functions retained in IRAM; no timing or transitive safety claim.")

#!/usr/bin/env python3
"""Print decompiled function whose name/VA matches the given RVA(s)."""
import re, sys
path = r'C:\serverside_re\lobby\analysis\decomp\unknown.c'
lines = open(path, encoding='utf-8', errors='replace').read().splitlines()
starts = {}
for i, l in enumerate(lines):
    m = re.match(r'^undefined8 (FUN_[0-9a-f]+)\(', l)
    if m:
        starts[m.group(1)] = i
for rva in sys.argv[1:]:
    r = int(rva, 16)
    name = 'FUN_%x' % (0x7ff6d9290000 + r)
    if name not in starts:
        print('not found', name); continue
    s = starts[name]
    e = next((i for i in sorted(starts.values()) if i > s), len(lines))
    print('===== %s (lines %d..%d) =====' % (name, s + 1, e))
    for j in range(s, min(e, s + 100)):
        print('%6d: %s' % (j + 1, lines[j]))

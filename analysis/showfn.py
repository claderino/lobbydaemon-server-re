#!/usr/bin/env python3
"""Print the decompiled function containing a given line number."""
import re, sys
path = r'C:\serverside_re\lobby\analysis\decomp\unknown.c'
targets = [int(x) for x in sys.argv[1:]]
lines = open(path, encoding='utf-8', errors='replace').read().splitlines()
starts = []
for i, l in enumerate(lines):
    m = re.match(r'^\s*(?:undefined8|void|int|uint|undefined|long|bool|char|short|float|double)\s+(FUN_[0-9a-f]+)\s*\(', l)
    if m:
        starts.append((i, m.group(1)))
for t in targets:
    prev = [s for s in starts if s[0] < t - 1]
    if not prev:
        print('no function before', t); continue
    s = prev[-1][0]
    e = next((x for x, _ in starts if x > s), len(lines))
    print('===== line %d: %s (%d..%d) =====' % (t, prev[-1][1], s + 1, e))
    for j in range(s, min(e, s + 120)):
        print('%6d: %s' % (j + 1, lines[j]))

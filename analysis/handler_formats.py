#!/usr/bin/env python3
"""Map each decompiled handler function to the wire format strings it references."""
import re
DEC = r'C:\serverside_re\lobby\analysis\decomp\unknown.c'
IMG = r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe'
BASE = 0x7ff6d9290000
data = open(IMG, 'rb').read()

def cstr16(va):
    rva = va - BASE
    if not (0 <= rva < len(data)): return None
    raw = data[rva:rva+400]
    # decode UTF-16LE until double NUL (aligned)
    out = []
    for i in range(0, len(raw)-1, 2):
        a, b = raw[i], raw[i+1]
        if a == 0 and b == 0: break
        out.append(chr(a | (b << 8)))
    s = ''.join(out)
    if s and all(32 <= ord(c) < 127 for c in s):
        return s
    # try ASCII (packet format strings are narrow char*)
    rawb = data[rva:rva+200]
    a = rawb.split(b'\0')[0]
    try:
        sa = a.decode('ascii')
    except Exception:
        return None
    return sa if sa and all(32 <= ord(c) < 127 for c in sa) else None

lines = open(DEC, encoding='utf-8', errors='replace').read().splitlines()
cur = None
res = {}
for i, l in enumerate(lines):
    m = re.match(r'^undefined8 (FUN_[0-9a-f]+)\(', l)
    if m: cur = m.group(1)
    for mm in re.finditer(r'&(DAT_[0-9a-f]+)', l):
        va = int(mm.group(1).split('_')[1], 16)
        s = cstr16(va)
        if s and cur and re.fullmatch(r'[hcQCEuUidfoqsSKb;]+', s):
            res.setdefault(cur, []).append((i+1, va-BASE, s))
    # direct string literals used in compose calls
    m2 = re.search(r'FUN_7ff6d9291050\([^,]+,L"([hcQCEuUidfoqsSKb;]+)"', l)
    if m2 and cur:
        res.setdefault(cur, []).append((i+1, 0, m2.group(1)))

for fn, vals in res.items():
    uniq = sorted(set((rva, s) for _, rva, s in vals))
    if any(s in ('hello','x') for _, s in uniq): continue
    print('%-28s %s' % (fn, ' '.join('%s@%#x' % (s, rva) if rva else s for rva, s in uniq[:8])))

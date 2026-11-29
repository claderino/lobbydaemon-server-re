#!/usr/bin/env python3
import struct, re
IMG = r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe'
DEC = r'C:\serverside_re\lobby\analysis\decomp\unknown.c'
BASE = 0x7ff6d9290000
data = open(IMG, 'rb').read()

# map function VA -> name from decomp signature comments and definitions
names = {}
for l in open(DEC, encoding='utf-8', errors='replace'):
    m = re.search(r'\bFUN_([0-9a-f]{12,13})\b', l)
    if m:
        va = int(m.group(1), 16)
        names.setdefault(va, 'FUN_%x' % (va - BASE))
    m = re.search(r'sub_([0-9A-Fa-f]+)\s+FUN_([0-9a-f]+)', l)
    if m:
        va = int(m.group(2), 16)
        names[va] = 'FUN_%x' % (va - BASE)

TABLES = {
 'manage':        (0x1b9fe0, 12),
 'lobby-gate':    (0x1ba0f0, 12),
 'gamed':         (0x1ba880, 12),
 'info-gate':     (0x1ba7e0, 12),
 'account-inventory': (0x1bae40, 16),
 'post-office':   (0x1bb088, 12),
}
out = []
for port, (base, n) in TABLES.items():
    out.append('=== %s table @ rva %#x ===' % (port, base))
    for i in range(n):
        o = base + i * 0x30   # each command slot is 0x30 bytes
        ptr = struct.unpack_from('<Q', data, o)[0]
        flag = struct.unpack_from('<Q', data, o + 8)[0]
        if ptr == 0:
            continue
        rva = ptr - BASE
        name = names.get(ptr, 'FUN_%x' % rva)
        cmd = 1 + 3 * i
        out.append('  cmd=%-3d rva=%#-8x flag=%d  %s' % (cmd, rva, flag, name))
txt = '\n'.join(out) + '\n'
open(r'C:\serverside_re\lobby\analysis\command_tables.txt', 'w', encoding='utf-8').write(txt)
print(txt)

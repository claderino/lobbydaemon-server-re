#!/usr/bin/env python3
"""Find function-pointer tables (command dispatch tables) in the recovered PE image.
Pointers into .text that appear in consecutive 8-byte runs are treated as candidates.
"""
import struct, sys, os

IMG = sys.argv[1] if len(sys.argv) > 1 else r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe'
OUT = sys.argv[2] if len(sys.argv) > 2 else r'C:\serverside_re\lobby\analysis\cmd_tables.txt'

img = open(IMG, 'rb').read()
base = 0x7ff6d9290000  # from dump_process.py output
pe = struct.unpack_from('<I', img, 0x3c)[0]
nsec = struct.unpack_from('<H', img, pe + 6)[0]
opt = pe + 24
secs = []
for i in range(nsec):
    s = opt + struct.unpack_from('<H', img, pe + 20)[0] + i * 40
    name = bytes(img[s:s+8]).rstrip(b'\0').decode('latin1')
    vsize, vaddr, rawsize, rawptr = struct.unpack_from('<IIII', img, s + 8)
    secs.append((name, vaddr, vsize, rawptr, rawsize))
    print('section', name, hex(vaddr), hex(vsize), 'raw', hex(rawptr), hex(rawsize))

text = [s for s in secs if s[0] == '.text'][0]
tlo, thi = base + text[1], base + text[1] + text[2]

res = []
for name, vaddr, vsize, rawptr, rawsize in secs:
    if name not in ('.data', '.rdata', '.tls'):
        continue
    data = img[rawptr:rawptr + rawsize]
    i = 0
    while i + 8 <= len(data):
        p = struct.unpack_from('<Q', data, i)[0]
        if tlo <= p < thi and (p - base) % 16 == 0:
            j = i
            run = []
            while j + 8 <= len(data):
                q = struct.unpack_from('<Q', data, j)[0]
                if not (tlo <= q < thi):
                    break
                run.append(q)
                j += 8
            if len(run) >= 2:
                res.append((name, vaddr + i, run))
            i = j
        else:
            i += 8

with open(OUT, 'w', encoding='utf-8') as f:
    for name, rva, run in res:
        f.write('%s+%#x  rva=%#x count=%d\n' % (name, rva, rva, len(run)))
        for k, p in enumerate(run):
            f.write('  [%2d] rva=%#x va=%#x\n' % (k, p - base, p))
print('candidate tables:', len(res))
print('wrote', OUT)

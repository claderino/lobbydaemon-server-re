#!/usr/bin/env python3
"""Find every 0x30-strided function-pointer table in .data/.rdata of the recovered image."""
import struct, re
IMG = r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe'
DEC = r'C:\serverside_re\lobby\analysis\decomp\unknown.c'
BASE = 0x7ff6d9290000
data = open(IMG, 'rb').read()

pe = struct.unpack_from('<I', data, 0x3c)[0]
nsec = struct.unpack_from('<H', data, pe + 6)[0]
opt = pe + 24 + struct.unpack_from('<H', data, pe + 20)[0]
secs = []
for i in range(nsec):
    s = opt + i * 40
    name = bytes(data[s:s+8]).rstrip(b'\0').decode('latin1')
    vsize, vaddr, rawsize, rawptr = struct.unpack_from('<IIII', data, s + 8)
    secs.append((name, vaddr, vsize, rawptr, rawsize))
text = [x for x in secs if x[0] == '.text'][0]
tlo, thi = BASE + text[1], BASE + text[1] + text[2]

names = {}
for l in open(DEC, encoding='utf-8', errors='replace'):
    m = re.match(r'^undefined8 FUN_([0-9a-f]+)\(', l)
    if m: names[int(m.group(1), 16)] = 'FUN_' + m.group(1)

found = []
for name, va, vsize, rawptr, rawsize in secs:
    if name not in ('.data', '.rdata'): continue
    for off in range(rawptr, rawptr + rawsize - 0x30, 8):
        p = struct.unpack_from('<Q', data, off)[0]
        if not (tlo <= p < thi): continue
        # walk forward while slots are pointers or zero
        n = 0
        o = off
        while o + 0x30 <= rawptr + rawsize:
            q = struct.unpack_from('<Q', data, o)[0]
            if q != 0 and not (tlo <= q < thi): break
            if q != 0: n += 1
            o += 0x30
        if n >= 3:
            rva = va + (off - rawptr)
            found.append((rva, n))
            # avoid overlapping detections: skip ahead
            off += n * 0x30 - 8
with open(r'C:\serverside_re\lobby\analysis\stride30_tables.txt', 'w', encoding='utf-8') as f:
    for rva, n in found:
        f.write('rva=%#x slots=%d\n' % (rva, n))
print('tables:', len(found))
for rva, n in found[:20]:
    print('rva=%#x slots=%d' % (rva, n))

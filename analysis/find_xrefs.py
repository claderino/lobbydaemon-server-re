#!/usr/bin/env python3
"""Find every 8-byte pointer to given function RVAs in the recovered image."""
import struct, sys
IMG = r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe'
BASE = 0x7ff6d9290000
data = open(IMG, 'rb').read()
rvas = [int(x, 16) for x in sys.argv[1:]]
for rva in rvas:
    pat = struct.pack('<Q', BASE + rva)
    offs = []
    i = 0
    while True:
        i = data.find(pat, i)
        if i < 0: break
        offs.append(i)
        i += 1
    print('rva=%#x ptr refs=%d' % (rva, len(offs)))
    for o in offs[:12]:
        # show surrounding 12 qwords as RVAs
        start = max(0, o - 48)
        vals = []
        for k in range(start, min(len(data)-8, o + 96), 8):
            v = struct.unpack_from('<Q', data, k)[0]
            vals.append('%#x' % (v - BASE) if BASE <= v < BASE + 0x6ab000 else '-')
        print('  fileoff=%#x rva=%#x  %s' % (o, o, ' '.join(vals)))

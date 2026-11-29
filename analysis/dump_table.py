#!/usr/bin/env python3
import struct, sys
data = open(r'C:\serverside_re\lobby\analysis\mem\LobbyDaemon.exe.mem.exe', 'rb').read()
BASE = 0x7ff6d9290000
start = int(sys.argv[1], 16); count = int(sys.argv[2])
for i in range(count):
    o = start + i * 8
    v = struct.unpack_from('<Q', data, o)[0]
    tag = 'rva=%#x' % (v - BASE) if BASE <= v < BASE + 0x6ab000 else ''
    print('%04d  off=%#x  %#018x  %s' % (i, o, v, tag))

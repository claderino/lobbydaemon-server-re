#!/usr/bin/env python3
"""Decode the captured lobby-gate hello ack against the recovered compose format."""
import struct
fmt = 'hiChhsQQiihhiQQQQQQQ;QQqCqqiQiic;'
h = '530002004b0000000100791e791e0f004b006f006c006400720061006b00270073002000570072006100740068000101ac1156c27f0000017427864e0000000000010100000000000000000000000000000000'
d = bytes.fromhex(h)
print('total', len(d), 'body', len(d)-2)
# skip length word
o = 2
widths = {'h':2,'C':2,'i':4,'Q':1,'c':1,'q':8}
for ch in fmt:
    if ch == ';':
        print('  ;')
        continue
    if ch == 's':
        n = struct.unpack_from('<H', d, o)[0]; o += 2
        text = d[o:o+2*n].decode('utf-16-le', 'replace'); o += 2*n
        print('  s count=%d text=%r' % (n, text))
        continue
    w = widths.get(ch)
    if w is None:
        print('  unknown', ch); continue
    v = int.from_bytes(d[o:o+w], 'little', signed=False)
    extra = ''
    if w == 4:
        extra = ' ipv4=%d.%d.%d.%d' % (v & 255, (v>>8)&255, (v>>16)&255, (v>>24)&255)
    print('  %s off=%d w=%d v=%d (0x%x)%s' % (ch, o, w, v, v, extra))
    o += w
print('consumed', o, 'of', len(d))

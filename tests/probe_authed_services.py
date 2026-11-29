#!/usr/bin/env python3
"""Send a valid hello first, then a service command on the same session."""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'

def frame(body): return struct.pack('<H', len(body)+2) + body

def probe(port, hello, cmd, body_fmt, tag):
    try:
        s = socket.create_connection((host, port), timeout=2); s.settimeout(1.5)
        s.sendall(frame(hello)); r1 = s.recv(65536)
        s.sendall(frame(body_fmt(cmd))); r2 = s.recv(65536)
        s.close()
        print('%-28s hello=%s svc=%s' % (tag, r1.hex()[:60], r2.hex()[:120]))
    except Exception as e:
        print('%-28s ERR %s' % (tag, e))

lg_hello = struct.pack('<HHHH', 1, 1, 50, 0)       # gate-wid 1, version 50, port 0
gd_hello = struct.pack('<HHHHH', 1, 7801, 7801, 62, 0)
ig_hello = struct.pack('<HHH', 1, 2, 10050)
mg_hello = struct.pack('<HHH', 1, 0, 7)

for c in (19, 28, 31):
    probe(22801, lg_hello, c, lambda c: struct.pack('<HQ', c, 1), 'lobbygate authed cmd=%d' % c)
for c in (16, 22, 25, 28):
    probe(22800, gd_hello, c, lambda c: struct.pack('<HQ', c, 1), 'gamed authed cmd=%d' % c)
for c in (22, 25, 31, 34):
    probe(22802, ig_hello, c, lambda c: struct.pack('<HQ', c, 1), 'infogate authed cmd=%d' % c)

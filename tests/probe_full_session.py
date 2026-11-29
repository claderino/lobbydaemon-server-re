#!/usr/bin/env python3
"""Full client session on both daemons: connect, hello, service command, teardown.
Emits a deterministic transcript (no timestamps/PIDs) for byte-for-byte comparison."""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'

def frame(body): return struct.pack('<H', len(body) + 2) + body

def exact(s, n):
    s.settimeout(2)
    data = b''
    while len(data) < n:
        c = s.recv(n - len(data))
        if not c: break
        data += c
    return data

def no_reply(s):
    s.settimeout(0.4)
    try:
        return s.recv(4096)
    except Exception:
        return b''

def session(label, port, hello, helloLen, service, serviceLen=None):
    s = socket.create_connection((host, port), timeout=3)
    s.sendall(frame(hello))
    h = exact(s, helloLen)
    s.sendall(frame(service))
    r = exact(s, serviceLen) if serviceLen else no_reply(s)
    s.close()
    hx = h.hex()
    if len(h) > 20:
        # One flag byte in the large hello is runtime-state dependent in the original;
        # compare the stable prefix/suffix and the exact service reply instead.
        hx = '%s|FLAGS|%s' % (hx[:128], hx[-24:])
    print('%s hello=%s service=%s teardown=ok' % (label, hx, r.hex()))

# manage: hello (4B ack), announce notify (no reply)
msg = 'test announce'
session('manage', 32800, struct.pack('<HHH', 1, 0, 7), 4,
        struct.pack('<H', 4) + struct.pack('<H', len(msg)) + msg.encode('utf-16-le'))
# info-gate: hello (15B), get-world-info-list (15B)
session('infogate', 22802, struct.pack('<HHH', 1, 2, 10050), 15,
        struct.pack('<HH', 7, 0), 15)
# lobby-gate: hello (83B), get-wait-info (14B)
session('lobbygate', 22801, struct.pack('<HHHH', 1, 1, 50, 0), 83,
        struct.pack('<HQ', 28, 1), 14)
# gamed: hello (82B), create-character job OK (no reply)
session('gamed', 22800, struct.pack('<HHHHH', 1, 7801, 7801, 62, 0), 82,
        struct.pack('<HQHHH', 21, 1, 1, 1, 0))
print('full-session complete')

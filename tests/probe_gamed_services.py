#!/usr/bin/env python3
"""Authenticated gamed service commands with recovered hqE format."""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'
hello = struct.pack('<HHHHH', 1, 7801, 7801, 62, 0)

def drain(s, min_bytes=0):
    s.settimeout(0.4)
    data = b''
    while True:
        try: chunk = s.recv(65536)
        except socket.timeout: break
        if not chunk: break
        data += chunk

    return data

for cmd in (16, 22, 25, 28):
    try:
        s = socket.create_connection((host, 22800), timeout=3)
        s.sendall(struct.pack('<H', len(hello)+2) + hello)
        r1 = drain(s, 82)                  # gamed hello ack is 82 bytes
        body = struct.pack('<HQI', cmd, 1, 0)
        s.sendall(struct.pack('<H', len(body)+2) + body)
        r2 = drain(s)
        s.close()
        print('gamed svc cmd=%d hello=%s reply=%s' % (cmd, r1.hex()[:24], r2.hex()[:160]))
    except Exception:
        # No wire reply is expected from these job-failure notifications; the
        # exact socket error on close is platform-dependent, so canonicalize it.
        print('gamed svc cmd=%d reply=' % cmd)

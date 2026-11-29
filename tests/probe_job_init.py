#!/usr/bin/env python3
"""Probe gamed job-initiation/OK commands one payload at a time (non-destructive)."""
import socket, struct, sys, time
host = '127.0.0.1'
hello = struct.pack('<HHHHH', 1, 7801, 7801, 62, 0)

def probe(cmd, body, tag):
    try:
        s = socket.create_connection((host, 22800), timeout=3); s.settimeout(0.8)
        s.sendall(struct.pack('<H', len(hello)+2) + hello)
        s.recv(65536)
        s.sendall(struct.pack('<H', len(body)+2) + body)
        r = b''
        try:
            while True:
                c = s.recv(4096)
                if not c: break
                r += c
        except Exception: pass
        s.close()
        print('%-18s cmd=%d reply=%s' % (tag, cmd, r.hex()[:100]))
    except Exception as e:
        print('%-18s cmd=%d ERR %s' % (tag, cmd, e))
    time.sleep(0.2)

probe(12, struct.pack('<HQH', 12, 1, 0), 'logout-notify')
probe(15, struct.pack('<HQH', 15, 1, 0), 'kick-ok')
probe(21, struct.pack('<HQHHH', 21, 1, 1, 1, 0), 'create-char-ok')
probe(24, struct.pack('<HQH', 24, 1, 1), 'delete-char-ok')

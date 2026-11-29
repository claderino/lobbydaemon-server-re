#!/usr/bin/env python3
"""Sweep gamed commands, one authenticated session per command, report replies/aborts."""
import socket, struct, time
hello = struct.pack('<HHHHH', 1, 7801, 7801, 62, 0)
for cmd in range(2, 70):
    try:
        s = socket.create_connection(('127.0.0.1', 22800), timeout=2); s.settimeout(0.4)
        s.sendall(struct.pack('<H', len(hello)+2) + hello)
        s.recv(65536)
        body = struct.pack('<H', cmd) + bytes(64)
        s.sendall(struct.pack('<H', len(body)+2) + body)
        r = b''
        try:
            while True:
                c = s.recv(4096)
                if not c: break
                r += c
        except Exception: pass
        s.close()
        if r: print('cmd=%d reply=%s' % (cmd, r.hex()[:120]))
    except Exception:
        pass
    time.sleep(0.15)

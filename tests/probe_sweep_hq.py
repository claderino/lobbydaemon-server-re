#!/usr/bin/env python3
import socket, struct, sys
host = '127.0.0.1'
for port, name in [(22801,'lobby-gate'),(22800,'gamed'),(22802,'info-gate'),(32800,'manage')]:
    hits = []
    for cmd in range(1, 61):
        try:
            s = socket.create_connection((host, port), timeout=1)
            s.settimeout(0.4)
            body = struct.pack('<HQ', cmd, 1)
            s.sendall(struct.pack('<H', len(body)+2) + body)
            try: r = s.recv(4096)
            except socket.timeout: r = b''
            s.close()
            if r: hits.append((cmd, r.hex()[:80]))
        except Exception: pass
    print(name, hits)

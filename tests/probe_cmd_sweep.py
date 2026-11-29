#!/usr/bin/env python3
"""Sweep cmd numbers on each listen port; log which ones the daemon recognizes."""
import socket, struct, sys, time
host = '127.0.0.1'
ports = [(32800, 'manage'), (22801, 'lobby-gate'), (22800, 'gamed'), (22802, 'info-gate')]
for port, name in ports:
    got = []
    for cmd in range(1, 61):
        try:
            s = socket.create_connection((host, port), timeout=1)
            s.settimeout(0.4)
            body = struct.pack('<HHHHH', cmd, 0, 0, 0, 0) + bytes(8)
            s.sendall(struct.pack('<H', len(body) + 2) + body)
            try: r = s.recv(4096)
            except socket.timeout: r = b''
            s.close()
            if r: got.append((cmd, r.hex()))
        except Exception:
            pass
    print(name, 'replied cmds:', got[:30])

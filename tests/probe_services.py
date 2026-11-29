#!/usr/bin/env python3
"""Probe the remaining service commands (wait queue, gamed services, info-gate)."""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'

def send(port, body, tag):
    try:
        s = socket.create_connection((host, port), timeout=2)
        s.settimeout(1.5)
        s.sendall(struct.pack('<H', len(body) + 2) + body)
        try: r = s.recv(4096)
        except socket.timeout: r = b''
        s.close()
        print('%-30s port=%d reply=%s' % (tag, port, r.hex()[:160]))
    except Exception as e:
        print('%-30s ERR %s' % (tag, e))

def hq(cmd, tid=1): return struct.pack('<HQ', cmd, tid)
def hqE(cmd, tid=1, v=0): return struct.pack('<HQI', cmd, tid, v)
def hqq(cmd, a=1, b=2): return struct.pack('<HQQ', cmd, a, b)

# lobby-gate wait queue state machines
for c in (19, 28, 31):
    send(22801, hq(c), 'lobbygate/wait(19/28/31)=%d' % c)
# gamed service commands
for c in (16, 22, 25, 28):
    send(22800, hq(c), 'gamed/service=%d' % c)
# info-gate remaining commands
for c in (22, 25, 31, 34):
    send(22802, hq(c), 'infogate/service=%d' % c)

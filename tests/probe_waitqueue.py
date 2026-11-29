#!/usr/bin/env python3
"""Drive the lobby-gate wait-queue state machine: hello then get-wait-info / giveup-wait."""
import socket, struct, sys, time
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'
hello = struct.pack('<HHHH', 1, 1, 50, 0)

def recv_exact(s, n):
    deadline = time.time() + 6
    data = b''
    while len(data) < n and time.time() < deadline:
        s.settimeout(0.5)
        try: chunk = s.recv(n - len(data))
        except socket.timeout: continue
        if not chunk: break
        data += chunk
    return data

for cmd in (28, 31):
    try:
        s = socket.create_connection((host, 22801), timeout=3)
        s.sendall(struct.pack('<H', len(hello)+2) + hello)
        recv_exact(s, 83)                       # lobby-gate hello ack is 83 bytes
        body = struct.pack('<HQ', cmd, 1)
        s.sendall(struct.pack('<H', len(body)+2) + body)
        r = recv_exact(s, 14)                   # failure reply: cmd+2, cli-key, reason
        s.close()
        print('lobbygate/waitqueue cmd=%d reply=%s' % (cmd, r.hex()))
    except Exception as e:
        print('lobbygate/waitqueue cmd=%d ERR %s' % (cmd, e))

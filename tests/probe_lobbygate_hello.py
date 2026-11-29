#!/usr/bin/env python3
"""Send a valid lobby-gate hello and print the full 83-byte reply for byte comparison."""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'
hello = struct.pack('<HHHH', 1, 1, 50, 0)   # gate-wid 1, version 50, internal-port 0
try:
    s = socket.create_connection((host, 22801), timeout=3)
    s.settimeout(2)
    s.sendall(struct.pack('<H', len(hello)+2) + hello)
    data = b''
    while len(data) < 83:
        chunk = s.recv(83 - len(data))
        if not chunk: break
        data += chunk
    s.close()
    print('lobbygate/hello reply_len=%d reply=%s' % (len(data), data.hex()))
except Exception as e:
    print('lobbygate/hello ERR %s' % e)

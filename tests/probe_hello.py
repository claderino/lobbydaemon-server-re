#!/usr/bin/env python3
"""Send a hello frame to each LobbyDaemon listen port and print the raw reply."""
import socket, struct, sys

host = '127.0.0.1'
ports = [(22801, 50, 'lobby-gate'), (22802, 2, 'info-gate'),
         (22800, 62, 'gamed/world'), (32800, 7, 'manage')]

for port, ver, name in ports:
    s = socket.create_connection((host, port), timeout=3)
    s.settimeout(2)
    body = struct.pack('<HHHH', 1, ver, 10050, 0)
    frame = struct.pack('<H', len(body) + 2) + body
    s.sendall(frame)
    try:
        reply = s.recv(4096)
    except socket.timeout:
        reply = b'<timeout>'
    print('%-12s port=%d ver=%d reply=%s' % (name, port, ver, reply.hex()))
    s.close()

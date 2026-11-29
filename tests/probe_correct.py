#!/usr/bin/env python3
import socket, struct, time

def trial(port, payload):
    s = socket.create_connection(('127.0.0.1', port), timeout=2)
    s.settimeout(2)
    s.sendall(struct.pack('<H', len(payload) + 2) + payload)
    try: r = s.recv(4096)
    except socket.timeout: r = b'<timeout>'
    s.close(); return r.hex()

cases = [
    ('lobby-gate', 22801, struct.pack('<HHHH', 1, 10050, 50, 0)),
    ('manage',     32800, struct.pack('<HHH', 1, 0, 7)),
    ('gamed',      22800, struct.pack('<HHHHH', 1, 7801, 10050, 62, 0)),
    ('gamed2',     22800, struct.pack('<HHHHH', 1, 7801, 7801, 62, 0)),
    ('infogate',   22802, struct.pack('<HHH', 1, 2, 10050)),
]
for name, port, data in cases:
    print('%-12s %s -> %s' % (name, port, trial(port, data)))
    time.sleep(1)

#!/usr/bin/env python3
"""Try several hello layouts per port and print raw replies (original vs ours)."""
import socket, struct, sys

host = '127.0.0.1'
targets = [(22801, 50, 'lobby-gate'), (22802, 2, 'info-gate'),
           (22800, 62, 'gamed'), (32800, 7, 'manage')]

def trial(port, payload):
    try:
        s = socket.create_connection((host, port), timeout=2)
        s.settimeout(1)
        s.sendall(struct.pack('<H', len(payload) + 2) + payload)
        try:
            r = s.recv(4096)
        except socket.timeout:
            r = b'<timeout>'
        s.close()
        return r.hex()
    except Exception as e:
        return 'ERR:' + str(e)

layouts = {
    'cmd':        lambda v: struct.pack('<H', 1),
    'cmd+v':      lambda v: struct.pack('<HH', 1, v),
    'cmd+v+wid':  lambda v: struct.pack('<HHH', 1, v, 10050),
    'cmd+v+w+p':  lambda v: struct.pack('<HHHH', 1, v, 10050, 0),
    'cmd+v32':    lambda v: struct.pack('<HI', 1, v),
    'cmd+v+w32':  lambda v: struct.pack('<HHI', 1, v, 10050),
    'cmd+0+v':    lambda v: struct.pack('<HHH', 1, 0, v),
    'cmd+v+w+p2': lambda v: struct.pack('<HHHI', 1, v, 10050, 0),
}

for port, ver, name in targets:
    print('===', name, port)
    for label, fn in layouts.items():
        print('  %-12s %s' % (label, trial(port, fn(ver))))

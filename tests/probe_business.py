#!/usr/bin/env python3
"""Drive recovered lobby business commands against a daemon and print raw replies.
Usage: probe_business.py [host]"""
import socket, struct, sys
host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'

def send(port, body, tag):
    try:
        s = socket.create_connection((host, port), timeout=2)
        s.settimeout(2)
        s.sendall(struct.pack('<H', len(body) + 2) + body)
        try: r = s.recv(8192)
        except socket.timeout: r = b'<timeout>'
        s.close()
        print('%-26s port=%d reply=%s' % (tag, port, r.hex()[:240]))
    except Exception as e:
        print('%-26s ERR %s' % (tag, e))

def u16(*v): return struct.pack('<' + 'H'*len(v), *v)
def u32(*v): return struct.pack('<' + 'I'*len(v), *v)
def u64(*v): return struct.pack('<' + 'Q'*len(v), *v)
def s16(s): return struct.pack('<H', len(s)) + s.encode('utf-16-le')

# manage: cmd 4 announce notify, format "hs"
send(32800, u16(4) + s16('test announce'), 'manage/announce(4)')
# info-gate: cmd 7 get-world-info-list, format "hh"
send(22802, u16(7, 0), 'infogate/getworld(7)')
send(22802, u16(7, 1), 'infogate/getworld(7,1)')
# info-gate: cmd 4 auth-token-req, format "hqqo"
send(22802, u16(4) + u64(1, 2) + bytes(16), 'infogate/authtoken(4)')
# gamed: cmd 4 "hhh", cmd 16 "hqE"
send(22800, u16(4, 7801, 7801), 'gamed/cmd4')
send(22800, u16(16) + u64(1) + u32(0), 'gamed/cmd16')
# lobby-gate: cmd 19 "hqoo", cmd 28 "hq"
send(22801, u16(19) + u64(1) + bytes(32), 'lobbygate/cmd19')

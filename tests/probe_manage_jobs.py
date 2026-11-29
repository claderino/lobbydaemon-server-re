#!/usr/bin/env python3
"""Probe manage-port job commands one at a time (no destructive sweeps)."""
import socket, struct, sys, time

def probe(body, tag):
    try:
        s = socket.create_connection(('127.0.0.1', 32800), timeout=3); s.settimeout(0.8)
        s.sendall(struct.pack('<H', len(body)+2) + body)
        r = b''
        try:
            while True:
                c = s.recv(4096)
                if not c: break
                r += c
        except Exception: pass
        s.close()
        print('%-24s reply=%s' % (tag, r.hex()[:120]))
    except Exception as e:
        print('%-24s ERR %s' % (tag, e))
    time.sleep(0.2)

guid = bytes(range(16))
probe(struct.pack('<HQ', 5, 1) + guid + struct.pack('<H', 0), 'manage/kick-req(5)')
probe(struct.pack('<HQ', 8, 1) + guid, 'manage/cleanup-account(8)')
probe(struct.pack('<HQQH', 11, 1, 100, 7801), 'manage/cleanup-pcid(11)')
probe(struct.pack('<HQQ', 14, 1, 55), 'manage/retry-mileage(14)')

#!/usr/bin/env python3
"""Fake peer that answers every cmd=1 hello with a cmd=2 success ack (=04 00 02 00)."""
import socket, threading, sys, time

port = int(sys.argv[1]); logfile = sys.argv[2]
logf = open(logfile, 'a', encoding='ascii')
lock = threading.Lock()

def log(tag, data):
    with lock:
        logf.write('%s %s %d %s\n' % (time.strftime('%H:%M:%S'), tag, len(data), data.hex()))
        logf.flush()

def pump(c, who):
    try:
        while True:
            d = c.recv(65536)
            if not d: break
            log(who, d)
            # answer hello (cmd 1) with success ack
            if len(d) >= 4 and d[2:4] == b'\x01\x00':
                c.sendall(bytes.fromhex('04000200'))
    except Exception as e:
        log(who + '-ERR', str(e).encode())
    try: c.close()
    except Exception: pass

def main():
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('127.0.0.1', port)); s.listen(5)
    print('ack-fake peer listening', port, flush=True)
    while True:
        c, addr = s.accept()
        log('ACCEPT', addr[1].to_bytes(2, 'little'))
        threading.Thread(target=pump, args=(c, 'C2S'), daemon=True).start()

if __name__ == '__main__': main()

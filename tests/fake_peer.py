#!/usr/bin/env python3
"""Generic logging fake peer: listens on a port, logs all bytes both ways.
Usage: fake_peer.py <port> <logfile>"""
import socket, threading, sys, time

port = int(sys.argv[1]); out = sys.argv[2]
logf = open(out, 'a', encoding='ascii')
lock = threading.Lock()

def log(tag, data):
    with lock:
        logf.write('%s %s %d %s\n' % (time.strftime('%H:%M:%S'), tag, len(data), data.hex()))
        logf.flush()

def pump(a, b, tag):
    try:
        while True:
            d = a.recv(65536)
            if not d: break
            log(tag, d)
            b.sendall(d)
    except Exception as e:
        log(tag + '-ERR', str(e).encode())
    try: b.shutdown(socket.SHUT_WR)
    except Exception: pass

def main():
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('127.0.0.1', port)); s.listen(5)
    print('fake peer listening', port, flush=True)
    while True:
        c, addr = s.accept()
        log('ACCEPT', addr[1].to_bytes(2, 'little'))
        threading.Thread(target=pump, args=(c, c, 'ECHO'), daemon=True).start()

if __name__ == '__main__': main()

#!/usr/bin/env python3
"""Capture a process's main window with PrintWindow(PW_RENDERFULLCONTENT) and print geometry."""
import ctypes, ctypes.wintypes as wt, sys
from PIL import Image

pid = int(sys.argv[1]); out = sys.argv[2]
u = ctypes.windll.user32
WNDENUMPROC = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
u.EnumWindows.argtypes = [WNDENUMPROC, wt.LPARAM]
found = []
@WNDENUMPROC
def cb(h, l):
    p = wt.DWORD()
    u.GetWindowThreadProcessId(h, ctypes.byref(p))
    if p.value == pid and u.IsWindowVisible(h):
        found.append(h)
    return True
u.EnumWindows(cb, 0)
if not found:
    print('NO_WINDOW pid', pid); sys.exit(1)
h = found[0]
u.ShowWindow(h, 9)   # SW_RESTORE so a minimized window can be captured
import time; time.sleep(0.3)
r = wt.RECT(); u.GetWindowRect(h, ctypes.byref(r))
w, ht = r.right - r.left, r.bottom - r.top
title = ctypes.create_unicode_buffer(512); u.GetWindowTextW(h, title, 512)
print('HWND=%d TITLE=%r RECT=(%d,%d,%d,%d) SIZE=%dx%d' % (h, title.value, r.left, r.top, r.right, r.bottom, w, ht))

class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [('biSize', wt.DWORD), ('biWidth', ctypes.c_long), ('biHeight', ctypes.c_long),
                ('biPlanes', ctypes.c_ushort), ('biBitCount', ctypes.c_ushort),
                ('biCompression', wt.DWORD), ('biSizeImage', wt.DWORD),
                ('biXPelsPerMeter', ctypes.c_long), ('biYPelsPerMeter', ctypes.c_long),
                ('biClrUsed', wt.DWORD), ('biClrImportant', wt.DWORD)]
hdr = BITMAPINFOHEADER(); hdr.biSize = ctypes.sizeof(hdr); hdr.biWidth = w
hdr.biHeight = -ht; hdr.biPlanes = 1; hdr.biBitCount = 32; hdr.biCompression = 0
gdi = ctypes.windll.gdi32
dc = u.GetDC(0); mem = gdi.CreateCompatibleDC(dc)
bmp = gdi.CreateCompatibleBitmap(dc, w, ht); gdi.SelectObject(mem, bmp)
ok = u.PrintWindow(h, mem, 2)
buf = ctypes.create_string_buffer(w * ht * 4)
gdi.GetDIBits(mem, bmp, 0, ht, buf, ctypes.byref(hdr), 0)
img = Image.frombuffer('RGB', (w, ht), buf, 'raw', 'BGRX', 0, 1)
img.save(out)
print('CAPTURED', out, ok)
gdi.DeleteObject(bmp); gdi.DeleteDC(mem); u.ReleaseDC(0, dc)

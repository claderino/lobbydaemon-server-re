#!/usr/bin/env python3
"""Normalize and diff the original vs reconstruction startup logs.
Usage: compare_startup.py <orig.log> <ours.log> [maxlines]"""
import re, sys, difflib

def norm(path, maxlines):
    out = []
    for line in open(path, encoding='utf-8', errors='replace'):
        line = line.rstrip('\n')
        if not line: continue
        s = line.split(',', 1)
        if len(s) == 2:
            line = s[1]  # drop timestamp
        line = line.replace('orig_run', 'RUN').replace('ours_run', 'RUN')
        line = re.sub(r'0x[0-9A-Fa-f]{8,}', '0xPTR', line)
        line = re.sub(r'\b\d{4,}\b', 'N', line)  # pid/session ids
        out.append(line)
        if len(out) >= maxlines: break
    return out

a = norm(sys.argv[1], int(sys.argv[3]) if len(sys.argv) > 3 else 200)
b = norm(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 200)
diff = list(difflib.unified_diff(a, b, 'original', 'ours', lineterm='', n=1))
print('\n'.join(diff[:120]) if diff else 'NO DIFFERENCES in first %d lines' % len(a))
print('\nsummary: orig=%d ours=%d diff_hunks=%d' % (len(a), len(b), len([d for d in diff if d.startswith('@@')])))

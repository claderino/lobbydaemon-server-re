#!/usr/bin/env python3
"""Compare the two 2-minute window-mode daemon logs after normalizing volatile values."""
import re, sys, difflib
a_path, b_path = sys.argv[1:3]

def norm(path):
    out = []
    for line in open(path, encoding='utf-8', errors='replace'):
        line = line.strip()
        if not line: continue
        line = re.sub(r'^\d{4}/\d\d/\d\d-\d\d:\d\d:\d\d\.\d+,', '', line)
        line = line.replace('window_orig', 'RUN').replace('window_ours', 'RUN')
        line = line.replace('24800', 'PORT').replace('24801', 'PORT').replace('24802', 'PORT').replace('34800', 'PORT')
        line = line.replace('23800', 'PORT').replace('23801', 'PORT').replace('23802', 'PORT').replace('33800', 'PORT')
        line = re.sub(r'0x[0-9A-Fa-f]{6,}', '0xPTR', line)
        line = re.sub(r'\b\d{5,}\b', 'N', line)
        out.append(line)
    return out

a, b = norm(a_path), norm(b_path)
d = list(difflib.unified_diff(a, b, 'original', 'ours', n=0, lineterm=''))
hunks = [x for x in d if x.startswith('@@')]
print('orig_lines=%d ours_lines=%d diff_hunks=%d' % (len(a), len(b), len(hunks)))
print('\n'.join(d[:40]))

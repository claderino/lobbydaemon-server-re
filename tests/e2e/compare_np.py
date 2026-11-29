#!/usr/bin/env python3
"""Compare the STS frames sent to the NP gateway by two daemon runs.
Usage: compare_np.py <orig_np_capture.log> <ours_np_capture.log>"""
import re, sys

def frames(path):
    out = []
    try:
        for line in open(path, encoding='ascii', errors='replace'):
            p = line.split()
            if len(p) > 3 and p[1] == 'C2G':
                text = bytes.fromhex(p[3]).decode('utf-8', 'replace')
                # The proxy may log several frames in one TCP read; split on POST boundaries.
                parts = re.split(r'(?=POST /)', text)
                for part in parts:
                    if not part.strip():
                        continue
                    part = re.sub(r'l:\d+', 'l:N', part)
                    part = re.sub(r'<Epoch>\d+</Epoch>', '<Epoch>N</Epoch>', part)
                    part = re.sub(r'<Process>\d+</Process>', '<Process>N</Process>', part)
                    out.append(part.replace('\r\n', '\n'))
    except FileNotFoundError:
        pass
    return out

a = frames(sys.argv[1]); b = frames(sys.argv[2])
for x in a: print('ORIG:', ' '.join(x.split()))
for x in b: print('OURS:', ' '.join(x.split()))
print('MATCH' if a == b else 'DIFFER')

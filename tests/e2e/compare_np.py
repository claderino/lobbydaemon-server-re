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
                text = re.sub(r'l:\d+', 'l:N', text)
                text = re.sub(r'<Epoch>\d+</Epoch>', '<Epoch>N</Epoch>', text)
                text = re.sub(r'<Process>\d+</Process>', '<Process>N</Process>', text)
                out.append(text.replace('\r\n', '\n'))
    except FileNotFoundError:
        pass
    return out

a = frames(sys.argv[1]); b = frames(sys.argv[2])
for x in a: print('ORIG:', ' '.join(x.split()))
for x in b: print('OURS:', ' '.join(x.split()))
print('MATCH' if a == b else 'DIFFER')

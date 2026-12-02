#!/usr/bin/env python3
# r4c_extract_and_run.py — extract the python body of one recovery step from
# the surviving r100_recover.sh (fixed-string marker; body = between the
# first `python3 - << TAG` after the marker and its terminating TAG line)
# and execute it. Replaces the broken sed-wrapper extraction that produced
# shell-heredoc files python choked on.
import subprocess, sys

R = '/home/z/my-project/scripts/r100_recover.sh'
marker = sys.argv[1]  # e.g. '[3/8]'
src = open(R).read()
i = src.find('echo "== ' + marker)
assert i >= 0, f'marker {marker} not found'
j = src.find('python3 - <<', i)
assert j >= 0, f'no heredoc after {marker}'
nl = src.find('\n', j) + 1
tag = src[j:nl].split('<<')[1].strip().strip("'\"")  # PYEOF or PYEOF2
k = src.find('\n' + tag, nl)
assert k > nl, f'terminator {tag} not found'
body = src[nl:k]
out = '/tmp/r4c_step_body.py'
open(out, 'w').write(body)
print(f'step {marker}: {len(body.splitlines())} lines -> {out}')
r = subprocess.run(['python3', out])
sys.exit(r.returncode)

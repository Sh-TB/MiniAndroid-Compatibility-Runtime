#!/usr/bin/env python3
"""Brace-debt auditor for dalvik_engine.cpp w19 law stack (Windows TU).

Walks bridge_to_api_w19's body, reports every col-0 law line that does not
start at depth 1 (function body) — each such law either adds or leaks braces.
Used by the TWOAPP-8 closeout to hunt splice corruption sites.
"""
import sys

PATH = '/home/z/my-project/miniandroid/src/dex/dalvik_engine.cpp'


def strip_literals(s):
    out, i, n = [], 0, len(s)
    while i < n:
        c = s[i]
        if c == '/' and i + 1 < n and s[i + 1] == '/':
            break
        if c == '"':
            i += 1
            while i < n and s[i] != '"':
                if s[i] == '\\':
                    i += 1
                i += 1
            i += 1
            continue
        if c == "'":
            i += 1
            while i < n and s[i] != "'":
                if s[i] == '\\':
                    i += 1
                i += 1
            i += 1
            continue
        out.append(c)
        i += 1
    return ''.join(out)


def main(start, end):
    src = open(PATH).read().splitlines()
    depth = 0
    prev = (None, None)
    print('laws NOT starting at depth 1:')
    for n in range(start, end + 1):
        s = strip_literals(src[n - 1])
        d0 = depth
        depth += s.count('{') - s.count('}')
        if src[n - 1].startswith('if ('):
            if d0 != 1 and prev[0] is not None:
                print('  law @%d starts depth %d (prev law @%d ended %d)'
                      % (n, d0, prev[0], prev[1]))
            elif d0 != 1:
                print('  law @%d starts depth %d (FIRST)' % (n, d0))
            prev = (n, depth)
    print('final depth at %d: %d' % (end, depth))


if __name__ == '__main__':
    main(int(sys.argv[1]), int(sys.argv[2]))

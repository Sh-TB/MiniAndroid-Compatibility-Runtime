#!/usr/bin/env python3
"""MASTER MISSION 5 GATE 0B — strategic forensic extracts of mandatory issues.

For each mandatory tracker: body head/tail + last comments (latest status law)
+ scan lines matching status/commit/frontier patterns. Prints compact report.
"""
import re

BASE = "/home/z/my-project/docs/issue_forensics/issues"
MANDATORY = [756, 705, 707, 627, 582, 583, 719, 718, 729, 728, 717, 695,
             599, 755, 757, 597, 760, 761, 475]
SCAN = re.compile(
    r"(status|STATUS|commit [0-9a-f]{7,}|pushed|mainline|frontier|NEXT|Next"
    r"|remaining|BLOCKED|merged|merged|MERGED|landing|LANDING|rc=)", re.I)


def head_tail(path, head_n=40, tail_n=26):
    try:
        lines = open(path, errors="ignore").read().splitlines()
    except FileNotFoundError:
        return "(missing)"
    out = lines[:head_n]
    if len(lines) > head_n + tail_n:
        out.append(f"...({len(lines)-head_n-tail_n} lines elided)...")
        out.extend(lines[-tail_n:])
    elif len(lines) > head_n:
        out.extend(lines[head_n:])
    return "\n".join(out)[:5200]


def scan_hits(path, max_n=14):
    try:
        lines = open(path, errors="ignore").read().splitlines()
    except FileNotFoundError:
        return []
    hits = [l.strip()[:150] for l in lines if SCAN.search(l)]
    seen, out = set(), []
    for h in hits:
        k = h.lower()[:60]
        if k not in seen:
            seen.add(k)
            out.append(h)
    return out[:max_n]


for n in MANDATORY:
    body = f"{BASE}/{n}_body.md"
    cmt = f"{BASE}/{n}_comments.md"
    print(f"\n{'='*74}\n### #{n} BODY (head+tail)\n{'='*74}")
    print(head_tail(body))
    print(f"\n--- #{n} STATUS-SCAN HITS:")
    for h in scan_hits(body, 10):
        print("  |", h)
    print(f"--- #{n} COMMENTS tail (latest status):")
    print(head_tail(cmt, head_n=0, tail_n=30))

#!/usr/bin/env python3
"""Condense fetched issue histories for analysis: keep EVERY comment header
(full history accounted), full text for small comments, structured condensation
for big ones (prose head + code fences + evidence-keyword lines + tail).
Writes condensed/ files + an accounting report (full vs condensed counts)."""
import os, re

SRC = "/home/z/my-project/t282_work/issue_batch1"
DST = os.path.join(SRC, "condensed")
os.makedirs(DST, exist_ok=True)
KEY = re.compile(r"(finding|law|LAW|fix|FIXED|root cause|SHA|commit|rc=|exit=|PASS|FAIL|verified|VERIFIED|implemented|crash|bug|regress|evidence|blocked|superseded|revert)", re.I)
HEAD_RE = re.compile(r"^--- COMMENT (\d+)/(\d+) id=(\d+) by=(\S+) at=(\S+) ---$", re.M)


def condense(body, budget=2600):
    if len(body) <= budget:
        return body, "full"
    fences = re.findall(r"```.*?```", body, re.S)
    kept = ["[CONDENSED " + str(len(body)) + "ch]"]
    kept.append(body[:1200].rstrip())
    kept.append("[...]")
    for f in fences[:6]:
        kept.append(f[:700] + ("\n```...```(trunc)" if len(f) > 700 else ""))
    kl = [l for l in body.splitlines() if KEY.search(l)][:14]
    if kl:
        kept.append("[key lines] " + " | ".join(x.strip()[:110] for x in kl))
    kept.append("[tail] " + body[-300:].lstrip())
    return "\n".join(kept), "condensed"


tot_full = tot_cond = 0
for fn in sorted(os.listdir(SRC)):
    if not fn.startswith("issue_") or not fn.endswith(".md"):
        continue
    src = open(os.path.join(SRC, fn)).read()
    out, stats = [], {"full": 0, "cond": 0}
    blocks = re.split(r"^(?=--- COMMENT )", src, flags=re.M)
    for b in blocks:
        m = HEAD_RE.match(b)
        if not m:
            out.append(b)  # issue header + body (always full)
            continue
        header, _, rest = b.partition("---\n")
        text, mode = condense(rest)
        stats["full" if mode == "full" else "cond"] += 1
        out.append(header + "---\n" + text + "\n\n")
    open(os.path.join(DST, fn), "w").write("".join(out))
    tot_full += stats["full"]; tot_cond += stats["cond"]
    print(f"{fn}: full={stats['full']} condensed={stats['cond']} "
          f"{os.path.getsize(os.path.join(SRC, fn))//1024}KB → "
          f"{os.path.getsize(os.path.join(DST, fn))//1024}KB")
print(f"TOTAL comments full={tot_full} condensed={tot_cond} "
      f"(all {tot_full + tot_cond} headers preserved)")

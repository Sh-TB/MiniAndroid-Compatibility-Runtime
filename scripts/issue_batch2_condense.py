#!/usr/bin/env python3
"""Condense batch-2 raw issue JSON into readable markdown: full body (capped)
+ every comment header and evidence-bearing lines preserved."""
import json
import os
import re

RAW = "/home/z/my-project/t282_work/issue_batch2/raw"
OUT = "/home/z/my-project/t282_work/issue_batch2/condensed"
os.makedirs(OUT, exist_ok=True)

EVID = re.compile(
    r"[0-9a-f]{8,40}\b|F-NEW-\d+|RC-\d+|S2\d\d|MG-\d+|K\d\d|T\d+[-\s]|rc=\d|"
    r"\bPASS\b|\bFAIL\b|\bPASS\b|/[\w./-]+\.(?:cpp|h|py|java|kt|xml|mk)\b|"
    r"test[-_ ]?\w*|law|battery|sha|SHA|commit|branch|merge|push|landed|"
    r"NOT MERGED|PRESENT|ABSENT|grep-verified", re.IGNORECASE)


def fmt_comment(i, c):
    body = (c.get("body") or "").rstrip()
    head = f"\n---\n**C{i}** {c['user']['login']} @ {c['created_at']} id={c['id']}\n"
    if len(body) <= 2200:
        return head + body
    lines = body.splitlines()
    ev = [ln for ln in lines if EVID.search(ln)]
    kept = "\n".join(lines[:18]) + "\n...[cut]...\n" + "\n".join(ev[:40])
    if len(lines) > 60:
        kept += "\n...[tail]...\n" + "\n".join(lines[-8:])
    return head + kept


def main():
    for fn in sorted(os.listdir(RAW)):
        if not fn.endswith(".json") or fn.startswith("_") or "_comments" in fn:
            continue
        n = fn[:-5]
        issue = json.load(open(f"{RAW}/{fn}"))
        comments = json.load(open(f"{RAW}/{n}_comments.json"))
        body = issue.get("body") or ""
        if len(body) > 9000:
            body = body[:7000] + "\n...[body cut, total %d ch]...\n" % len(body) + body[-1500:]
        parts = [
            f"# ISSUE #{n} — {issue['title']}",
            f"state={issue['state']} author={issue['user']['login']} "
            f"created={issue['created_at']} updated={issue['updated_at']} "
            f"comments={len(comments)}",
            "\n## BODY\n" + body,
            f"\n## COMMENTS ({len(comments)})",
        ]
        for i, c in enumerate(comments, 1):
            parts.append(fmt_comment(i, c))
        out = f"{OUT}/{n}.md"
        with open(out, "w") as f:
            f.write("\n".join(parts))
        print(f"{n}.md {os.path.getsize(out)//1024}KB "
              f"({len(comments)} comments)")


if __name__ == "__main__":
    main()

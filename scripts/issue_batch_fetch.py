#!/usr/bin/env python3
"""Fetch FULL issue bodies + ALL paginated comments for a batch of issues.
Writes one file per issue into t282_work/issue_batch1/ and a size index.
Chunk-safe: every comment page fetched; nothing truncated silently.
"""
import json, os, sys, urllib.request

sys.path.insert(0, "/home/z/my-project/scripts")
from mc_phase_a import get_token  # noqa: E402

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
OUT = "/home/z/my-project/t282_work/issue_batch1"
BATCH = [520, 519, 364, 521, 588, 8, 618, 619, 492, 557, 536, 354, 620, 636, 441]


def api(url):
    req = urllib.request.Request(url, headers={
        "Authorization": f"Bearer {get_token()}",
        "User-Agent": "mc-issue-batch", "Accept": "application/vnd.github+json"})
    return urllib.request.urlopen(req)


def fetch_all_pages(url):
    rows, page = [], 1
    while True:
        r = api(f"{url}?per_page=100&page={page}")
        batch = json.load(r)
        rows += batch
        if len(batch) < 100:
            return rows
        page += 1


os.makedirs(OUT, exist_ok=True)
index = []
for n in BATCH:
    it = json.load(api(f"https://api.github.com/repos/{REPO}/issues/{n}"))
    body = it.get("body") or ""
    comments = fetch_all_pages(f"https://api.github.com/repos/{REPO}/issues/{n}/comments")
    with open(f"{OUT}/issue_{n}.md", "w") as fh:
        fh.write(f"# ISSUE {n}: {it['title']}\nstate={it['state']} "
                 f"labels={[l['name'] for l in it['labels']]} created={it['created_at']}\n\n")
        fh.write("## BODY\n" + body + "\n\n")
        for i, c in enumerate(comments):
            fh.write(f"--- COMMENT {i+1}/{len(comments)} id={c['id']} "
                     f"by={c['user']['login']} at={c['created_at']} ---\n")
            fh.write((c.get("body") or "") + "\n\n")
    size = os.path.getsize(f"{OUT}/issue_{n}.md")
    index.append((n, len(comments), size))
    print(f"#{n}: {len(comments)} comments, {size//1024}KB", flush=True)
json.dump(index, open(f"{OUT}/index.json", "w"))
print("TOTAL comments:", sum(c for _n, c, _s in index),
      "| total KB:", sum(s for _n, _c, s in index) // 1024)

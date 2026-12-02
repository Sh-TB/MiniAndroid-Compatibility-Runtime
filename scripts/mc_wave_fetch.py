#!/usr/bin/env python3
"""Fetch issues + all comments (authenticated) for landing waves, extract
fenced diff blocks into per-issue part files for reassembly."""
import json
import os
import re
import sys
import time
import subprocess
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
RAW = "/home/z/my-project/t282_work/landing_waves/raw"
PARTS = "/home/z/my-project/t282_work/landing_waves/parts"
os.makedirs(RAW, exist_ok=True)
os.makedirs(PARTS, exist_ok=True)

FENCE = re.compile(r"```[a-zA-Z]*\n(.*?)```", re.DOTALL)


def token():
    out = subprocess.run(
        ["git", "credential", "fill"], cwd="/home/z/my-project",
        input="protocol=https\nhost=github.com\n\n",
        capture_output=True, text=True).stdout
    return next(ln.split("=", 1)[1] for ln in out.splitlines()
                if ln.startswith("password="))


def get(url, tok):
    req = urllib.request.Request(url, headers={
        "Authorization": f"Bearer {tok}",
        "Accept": "application/vnd.github+json",
        "User-Agent": "miniandroid-main-coder"})
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read().decode())


def main():
    tok = token()
    issues = [int(a) for a in sys.argv[1:]] or []
    for n in issues:
        issue = get(f"https://api.github.com/repos/{REPO}/issues/{n}", tok)
        with open(f"{RAW}/{n}_issue.json", "w") as f:
            json.dump(issue, f, ensure_ascii=False)
        comments, page = [], 1
        while True:
            chunk = get(
                f"https://api.github.com/repos/{REPO}/issues/{n}/comments"
                f"?per_page=100&page={page}", tok)
            comments.extend(chunk)
            if len(chunk) < 100:
                break
            page += 1
            time.sleep(0.4)
        with open(f"{RAW}/{n}_comments.json", "w") as f:
            json.dump(comments, f, ensure_ascii=False)
        # extract fenced blocks as candidate patch parts
        pdir = f"{PARTS}/{n}"
        os.makedirs(pdir, exist_ok=True)
        idx = 0
        for c in comments:
            body = c.get("body") or ""
            for m in FENCE.finditer(body):
                block = m.group(1)
                if len(block) < 40:
                    continue
                idx += 1
                fn = f"{pdir}/c{c['id']}_block{idx:02d}.diff"
                with open(fn, "w") as f:
                    f.write(block if block.endswith("\n") else block + "\n")
        sizes = sum(os.path.getsize(os.path.join(pdir, f)) for f in os.listdir(pdir)) if os.path.isdir(pdir) else 0
        print(f"#{n}: {issue['state']} comments={len(comments)} "
              f"fenced_blocks={idx} parts_bytes={sizes}")


if __name__ == "__main__":
    main()

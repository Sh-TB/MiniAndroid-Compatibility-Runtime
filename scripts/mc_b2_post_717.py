#!/usr/bin/env python3
"""Post the prepared batch-2 convergence comment to issue #717.
Token is read at runtime from the repo credential helper — never hardcoded."""
import json
import subprocess
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
SRC = "/home/z/my-project/download/issue717_convergence_comment.md"


def token():
    out = subprocess.run(
        ["git", "credential", "fill"], cwd="/home/z/my-project",
        input="protocol=https\nhost=github.com\n\n",
        capture_output=True, text=True).stdout
    return next(ln.split("=", 1)[1] for ln in out.splitlines()
                if ln.startswith("password="))


def main():
    raw = open(SRC).read()
    marker = "\n---\n"
    body = raw.split(marker, 1)[1].strip() if marker in raw else raw.strip()
    tok = token()
    req = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/issues/717/comments",
        data=json.dumps({"body": body}).encode(),
        headers={
            "Authorization": f"Bearer {tok}",
            "Accept": "application/vnd.github+json",
            "User-Agent": "miniandroid-main-coder",
        }, method="POST")
    with urllib.request.urlopen(req, timeout=30) as r:
        res = json.loads(r.read().decode())
    print("POSTED comment id =", res["id"])
    print("url =", res["html_url"])
    print("body head =", body[:120].replace("\n", " "))


if __name__ == "__main__":
    main()

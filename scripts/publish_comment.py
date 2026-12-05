#!/usr/bin/env python3
"""publish_comment.py — post a prepared markdown payload to a GitHub issue and
VERIFY the publication by re-fetching the comment (mission Phase 6 rule:
a successful local API call is not proof of publication).

Usage: publish_comment.py <issue-number> <payload-file>
The token is read from the 0600 credential file, never printed.
"""
import json
import sys
import urllib.request

TOKEN_FILE = "/home/z/.config/gh/miniandroid.token"
REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"


def api(method: str, path: str, payload: dict | None = None) -> tuple[int, dict]:
    tok = None
    with open(TOKEN_FILE) as fh:
        for line in fh:
            if line.startswith("password="):
                tok = line.strip().split("=", 1)[1]
    req = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/{path}",
        method=method,
        headers={
            "Authorization": f"token {tok}",
            "User-Agent": "miniandroid-main-coder",
            "Accept": "application/vnd.github+json",
        },
        data=json.dumps(payload).encode() if payload is not None else None,
    )
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.status, json.loads(r.read().decode())
    except urllib.error.HTTPError as e:
        body = e.read().decode()[:200]
        return e.code, {"message": body}


def main() -> int:
    issue_no = int(sys.argv[1])
    payload_file = sys.argv[2]
    body = open(payload_file).read().strip()
    if not body:
        print(f"EMPTY payload {payload_file}")
        return 2
    status, resp = api("POST", f"issues/{issue_no}/comments", {"body": body})
    if status not in (200, 201):
        print(f"POST /issues/{issue_no}/comments -> {status}: {resp.get('message')}")
        return 1
    cid = resp.get("id")
    url = resp.get("html_url")
    # verify by re-fetch
    vstatus, got = api("GET", f"issues/comments/{cid}")
    ok = vstatus == 200 and got.get("body") == body
    print(f"issue #{issue_no}: comment id={cid} status={vstatus} "
          f"content-match={ok} url={url}")
    return 0 if ok else 3


if __name__ == "__main__":
    sys.exit(main())

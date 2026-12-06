#!/usr/bin/env python3
"""GitHub API helper. GETs = anonymous (public repo). POSTs need a valid PAT —
currently 401-BLOCKED (the stale config credential, the session token file lost
in the sandbox recycle); comment payloads are archived durably under
scripts/publication_queue_*/ for posting once auth is restored."""
import json, subprocess, sys, urllib.request

def _token():
    out = subprocess.run(
        ["git", "credential", "fill"],
        input="protocol=https\nhost=github.com\n\n",
        capture_output=True, text=True, timeout=15)
    for line in out.stdout.splitlines():
        if line.startswith("password="):
            return line.split("=", 1)[1].strip()
    raise SystemExit("no credential")

def api(path):
    req = urllib.request.Request(
        "https://api.github.com" + path, headers={"User-Agent": "mc"})
    with urllib.request.urlopen(req, timeout=25) as r:
        return json.loads(r.read().decode())

def comment(issue_num, body):
    """Archives the payload durably and attempts the authenticated post."""
    d = "/home/z/my-project/scripts/publication_queue_pending"
    import os
    os.makedirs(d, exist_ok=True)
    fn = f"{d}/issue_{issue_num}_{int(__import__('time').time())}.md"
    open(fn, "w").write(body)
    try:
        tok = _token()
        req = urllib.request.Request(
            f"https://api.github.com/repos/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/{issue_num}/comments",
            data=json.dumps({"body": body}).encode(),
            headers={"Authorization": "token " + tok, "User-Agent": "mc",
                     "Content-Type": "application/json"}, method="POST")
        with urllib.request.urlopen(req, timeout=25) as r:
            return json.loads(r.read().decode()).get("id")
    except Exception as e:
        return f"BLOCKED({type(e).__name__}) archived:{fn}"

if __name__ == "__main__":
    issues = api("/repos/Sh-TB/MiniAndroid-Compatibility-Runtime/issues?state=open&per_page=40&sort=updated&direction=desc")
    real = [i for i in issues if "pull_request" not in i]
    print("open fetched:", len(real))
    for i in real[:16]:
        print(f"#{i['number']} [{i['updated_at'][:10]}] {i['title'][:92]}")

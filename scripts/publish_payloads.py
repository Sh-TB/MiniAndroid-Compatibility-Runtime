#!/usr/bin/env python3
# publish_payloads.py — publish staged comment payloads / create the NEW_ISSUE
# and CONFIRM each by re-fetching (publication = confirmed only when GitHub
# returns and echoes the content). Token read from the 0600 file, never printed.
import json, sys, urllib.request, urllib.error

TOK = [l.split('=', 1)[1].strip() for l in open('/home/z/.config/gh/miniandroid.token')
       if l.startswith('password=')][0]
REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"

def api(method, path, payload=None):
    req = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/{path}", method=method,
        headers={"Authorization": f"token {TOK}", "User-Agent": "miniandroid-main-coder",
                 "Accept": "application/vnd.github+json"},
        data=json.dumps(payload).encode() if payload is not None else None)
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.status, json.loads(r.read().decode())
    except urllib.error.HTTPError as e:
        return e.code, {"message": e.read().decode()[:160]}

def confirm(path, needle):
    s, d = api("GET", path)
    if s == 200:
        blob = json.dumps(d)
        # json.dumps escapes \n — compare newline-stripped
        flat = needle.replace("\n", " ")[:60]
        flat_blob = blob.replace("\\n", " ")
        return flat[:40] in flat_blob or needle[:40] in blob
    return False

def post_comment(issue, body):
    s, d = api("POST", f"issues/{issue}/comments", {"body": body})
    if s == 201:
        cid = d.get("id")
        ok = confirm(f"issues/{issue}/comments/{cid}", body)
        return f"COMMENT {issue} id={cid} CONFIRMED={ok}"
    return f"COMMENT {issue} FAILED {s}: {d.get('message','')[:80]}"

if __name__ == "__main__":
    jobs = json.load(open(sys.argv[1]))
    for j in jobs:
        if j["op"] == "comment":
            body = open(j["file"]).read()
            print(post_comment(j["issue"], body), flush=True)
        elif j["op"] == "new_issue":
            s, d = api("POST", "issues", {"title": j["title"], "body": open(j["file"]).read()})
            if s == 201:
                ok = confirm(f"issues/{d['number']}", open(j['file']).read()[:400])
                print(f"NEW_ISSUE #{d['number']} CONFIRMED={ok}", flush=True)
            else:
                print(f"NEW_ISSUE FAILED {s}: {d.get('message','')[:80]}", flush=True)

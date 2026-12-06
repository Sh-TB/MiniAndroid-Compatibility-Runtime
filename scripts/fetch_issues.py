#!/usr/bin/env python3
"""MASTER MISSION 5 GATE 0A — complete open-issue inventory + forensics archive.

Fetches ALL open issues (paginated), saves every body and comment history to
docs/issue_forensics/issues/, writes a summary ledger table. Token read from
.secrets/gh_token (never printed).
"""
import json
import os
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
TOK = open("/home/z/my-project/.secrets/gh_token").read().strip()
OUT = "/home/z/my-project/docs/issue_forensics/issues"
os.makedirs(OUT, exist_ok=True)


def gh(path):
    req = urllib.request.Request("https://api.github.com" + path)
    req.add_header("Authorization", "Bearer " + TOK)
    req.add_header("Accept", "application/vnd.github+json")
    req.add_header("User-Agent", "miniandroid-coder")
    for attempt in range(3):
        try:
            return json.loads(urllib.request.urlopen(req, timeout=40).read())
        except Exception:
            if attempt == 2:
                raise


def main():
    issues = []
    page = 1
    while True:
        batch = gh(f"/repos/{REPO}/issues?state=open&per_page=100&page={page}")
        if not batch:
            break
        issues.extend(batch)
        page += 1
    real = [i for i in issues if "pull_request" not in i]
    print(f"open issues fetched: {len(real)} (pages={page-1})")
    rows = []
    for it in sorted(real, key=lambda x: x["number"]):
        n = it["number"]
        labels = ",".join(l["name"] for l in it["labels"])
        rows.append({
            "n": n, "title": it["title"], "state": it["state"],
            "labels": labels, "comments": it["comments"],
            "updated": it["updated_at"], "len_body": len(it["body"] or ""),
        })
        with open(f"{OUT}/{n}_body.md", "w") as f:
            f.write(f"# Issue #{n}: {it['title']}\n\n")
            f.write(f"state={it['state']} updated={it['updated_at']} "
                    f"comments={it['comments']} labels={labels}\n\n")
            f.write(it["body"] or "(empty body)")
        if it["comments"] > 0:
            cpath = f"{OUT}/{n}_comments.md"
            if os.path.exists(cpath) and os.path.getsize(cpath) > 40:
                print(f"#{n} {it['title'][:66]} c={it['comments']} (resume-skip)")
                continue
            cs = gh(f"/repos/{REPO}/issues/{n}/comments?per_page=100")
            with open(f"{OUT}/{n}_comments.md", "w") as f:
                f.write(f"# Comments on #{n} ({it['comments']} total)\n\n")
                for c in cs:
                    f.write(f"## {c['user']['login']} @ {c['created_at']}\n\n")
                    f.write(c["body"] or "")
                    f.write("\n\n---\n\n")
        print(f"#{n} {it['title'][:66]} c={it['comments']}")
    with open("/home/z/my-project/docs/issue_forensics/open_inventory.json", "w") as f:
        json.dump(rows, f, indent=1)
    print(f"summary -> docs/issue_forensics/open_inventory.json")


if __name__ == "__main__":
    main()

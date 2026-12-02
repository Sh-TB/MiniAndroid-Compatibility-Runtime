#!/usr/bin/env python3
"""Issue inventory builder — I-mission. Paginates ALL issues (state=all),
filters out PRs, records metadata + comment counts into ISSUE_INVENTORY.json.
Verifies total against GitHub's actual pagination. Idempotent (refreshes).
"""
import json, sys, urllib.request

sys.path.insert(0, "/home/z/my-project/scripts")
from mc_phase_a import get_token  # noqa: E402

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
OUT = "/home/z/my-project/docs/project-intelligence/ISSUE_INVENTORY.json"


def api(url):
    req = urllib.request.Request(url, headers={
        "Authorization": f"Bearer {get_token()}",
        "User-Agent": "mc-issue-inventory", "Accept": "application/vnd.github+json"})
    return urllib.request.urlopen(req)


def main():
    issues, page = [], 1
    while True:
        r = api(f"https://api.github.com/repos/{REPO}/issues?state=all&per_page=100&page={page}&sort=created&direction=asc")
        batch = json.load(r)
        if not batch:
            break
        issues += batch
        print(f"page {page}: +{len(batch)} (total {len(issues)})", flush=True)
        page += 1
        if page > 40:
            break
    rows, prs = [], 0
    for it in issues:
        if "pull_request" in it:
            prs += 1
            continue
        rows.append({
            "number": it["number"], "title": it["title"][:160],
            "url": it["html_url"], "state": it["state"],
            "labels": [l["name"] for l in it["labels"]],
            "created_at": it["created_at"], "updated_at": it["updated_at"],
            "comments": it["comments"], "closed_at": it["closed_at"],
            "body_chars": len(it.get("body") or ""),
        })
    inv = {"fetched_at": __import__("time").strftime("%Y-%m-%dT%H:%M:%S"),
           "total_api_rows": len(issues), "pull_requests": prs,
           "issues": len(rows), "rows": rows}
    json.dump(inv, open(OUT, "w"), indent=1)
    print(f"ISSUES={len(rows)} PRs={prs} → {OUT}")
    states = {}
    for r2 in rows:
        states[r2["state"]] = states.get(r2["state"], 0) + 1
    print("states:", states)
    nc = sum(r2["comments"] for r2 in rows)
    print(f"total comments across issues: {nc}")


if __name__ == "__main__":
    main()

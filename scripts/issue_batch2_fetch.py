#!/usr/bin/env python3
"""Batch-2 issue fetch: full body + ALL comments (paged) for selected issues.
Saves raw JSON to t282_work/issue_batch2/raw/. Polite pacing + 403 backoff.
"""
import json
import os
import sys
import time
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
OUT = "/home/z/my-project/t282_work/issue_batch2/raw"
os.makedirs(OUT, exist_ok=True)

# 9 unprocessed from next_batch + #599 (29c) + #718 (recent cluster)
ISSUES = [573, 574, 575, 577, 579, 581, 566, 570, 565, 599, 718]


def get(url, tries=3):
    for t in range(tries):
        try:
            req = urllib.request.Request(url, headers={
                "Accept": "application/vnd.github+json",
                "User-Agent": "miniandroid-issue-reader",
            })
            with urllib.request.urlopen(req, timeout=30) as r:
                return r.status, json.loads(r.read().decode("utf-8"))
        except urllib.error.HTTPError as e:
            if e.code == 403:
                wait = 20 * (t + 1)
                print(f"  403 on {url} — backoff {wait}s", flush=True)
                time.sleep(wait)
                continue
            return e.code, None
        except Exception as e:
            print(f"  err {e} on {url}", flush=True)
            time.sleep(5)
    return None, None


def main():
    summary = []
    for n in ISSUES:
        st, issue = get(f"https://api.github.com/repos/{REPO}/issues/{n}")
        if st != 200 or issue is None:
            print(f"#{n}: FETCH FAILED st={st}", flush=True)
            summary.append({"n": n, "ok": False})
            continue
        with open(f"{OUT}/{n}.json", "w") as f:
            json.dump(issue, f, ensure_ascii=False)
        comments, page = [], 1
        while True:
            st, chunk = get(
                f"https://api.github.com/repos/{REPO}/issues/{n}/comments"
                f"?per_page=100&page={page}")
            if st != 200 or chunk is None:
                print(f"#{n}: comments page {page} FAILED st={st}", flush=True)
                break
            comments.extend(chunk)
            if len(chunk) < 100:
                break
            page += 1
            time.sleep(1.5)
        with open(f"{OUT}/{n}_comments.json", "w") as f:
            json.dump(comments, f, ensure_ascii=False)
        claimed = issue.get("comments", 0)
        ok = "OK" if len(comments) == claimed else "MISMATCH"
        print(f"#{n}: {issue['state']} c={len(comments)}/{claimed} {ok} "
              f"body={len(issue.get('body') or '')}ch — {issue['title'][:70]}",
              flush=True)
        summary.append({"n": n, "ok": True, "state": issue["state"],
                        "comments_fetched": len(comments),
                        "comments_claimed": claimed})
        time.sleep(2)
    with open(f"{OUT}/_summary.json", "w") as f:
        json.dump(summary, f, ensure_ascii=False, indent=1)
    print("DONE", flush=True)


if __name__ == "__main__":
    sys.exit(main())

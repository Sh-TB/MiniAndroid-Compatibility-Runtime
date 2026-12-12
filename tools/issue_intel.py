#!/usr/bin/env python3
"""issue_intel.py — the #707 issue-intelligence audit instrument.

MISSION 14 re-derivation (2026-12-13) of the wave-5 tracker tool that was
published as machine-reproducible in #707 comment 7610991346 but never
landed on main (the tracker session's sandbox recycled before the push).
The published interface is preserved verbatim:

    python3 tools/issue_intel.py --out a.json && \\
    python3 tools/dep_graph.py --in a.json

The instrument fetches the COMPLETE issue inventory (paginated, all
states, comments included) and computes the five published metrics:

  1. inventory counts (total / open / closed — the paginated truth)
  2. duplicate candidate groups (exact-title match + jaccard >= 0.85 on
     the title token set, the published cluster threshold)
  3. unvalidated fix claims — issues carrying a fix marker in a comment
     with NO later validation marker (TESTED / rc=0 / PASS / re-verified
     / reproduced / green / VERIFIED / 3-RUN)
  4. stale open issues — no comment activity for more than --stale-days
  5. acceptance checklist gaps — unchecked "- [ ]" boxes on open issues

Output JSON schema (issue_intel.v1):
  { fetched_at, total, open, closed, pull_requests_excluded,
    duplicates: [[..], ..], unvalidated_fix_claims: [...],
    stale_open: [...], acceptance_gaps: [{issue, unchecked}] }

The GitHub token is read from GH_TOKEN / GITHUB_TOKEN or
the workspace-local .github_token two levels above this tool (never an argument, never printed).
"""
import argparse
import json
import os
import re
import sys
import time
import urllib.request
import urllib.error

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
API = f"https://api.github.com/repos/{REPO}"

FIX_MARKERS = re.compile(
    r"\b(fixed|landed on main|implemented the law|integrated on main|"
    r"commit [0-9a-f]{8,40}\b.*\b(integrat|land|push)|re-implemented|"
    r"the fix)\b", re.I)
VALIDATION_MARKERS = re.compile(
    r"\b(TESTED|rc=0|PASS(ED)?|re-verified|reverified|reproduced|green|"
    r"VERIFIED|3[- ]RUN|byte-identical|ALL[- ]PASS)\b", re.I)


def token():
    tok = (os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
           or "").strip()
    if not tok:
        p = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "..", ".github_token")
        if os.path.exists(p):
            tok = open(p).read().strip()
    if not tok:
        print("issue_intel: no GitHub token (GH_TOKEN / "
              "workspace .github_token)", file=sys.stderr)
        sys.exit(2)
    return tok


def api(url, tok, retries=4):
    req = urllib.request.Request(url, headers={
        "User-Agent": "issue-intel-707",
        "Authorization": "Bearer " + tok,
        "Accept": "application/vnd.github+json"})
    for attempt in range(retries):
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                return json.load(r), r.headers
        except urllib.error.HTTPError as e:
            if e.code in (403, 429) and attempt + 1 < retries:
                reset = e.headers.get("X-RateLimit-Reset")
                wait = 20
                if reset:
                    wait = max(5, min(600, int(reset) - time.time() + 2))
                print(f"  rate-limited; sleeping {int(wait)}s",
                      file=sys.stderr)
                time.sleep(wait)
                continue
            raise
        except Exception:
            if attempt + 1 < retries:
                time.sleep(5 * (attempt + 1))
                continue
            raise
    raise RuntimeError("unreachable")


def fetch_all(tok):
    """Paginate the issue list (issues + PRs share the endpoint)."""
    issues = []
    page = 1
    while True:
        batch, headers = api(
            f"{API}/issues?state=all&per_page=100&page={page}", tok)
        if not batch:
            break
        issues.extend(batch)
        link = headers.get("Link", "")
        if 'rel="next"' not in link:
            break
        page += 1
    # comments per issue (paginated inside)
    for it in issues:
        if "pull_request" in it:
            it["_comments"] = []
            continue
        comments = []
        page = 1
        while True:
            batch, headers = api(
                f"{API}/issues/{it['number']}/comments"
                f"?per_page=100&page={page}", tok)
            if not batch:
                break
            comments.extend(batch)
            link = headers.get("Link", "")
            if 'rel="next"' not in link:
                break
            page += 1
        it["_comments"] = comments
    return issues


def jaccard(a, b):
    A, B = set(a.lower().split()), set(b.lower().split())
    if not A or not B:
        return 0.0
    return len(A & B) / len(A | B)


def duplicate_groups(issues):
    items = [it for it in issues if "pull_request" not in it]
    by_title = {}
    for it in items:
        by_title.setdefault(it["title"].strip().lower(), []).append(
            it["number"])
    groups = [sorted(v) for v in by_title.values() if len(v) > 1]
    # jaccard >= 0.85 clusters over titles not already exact-matched
    matched = {n for g in groups for n in g}
    titles = {it["number"]: it["title"] for it in items
              if it["number"] not in matched}
    seen = set()
    for a in items:
        if a["number"] in seen or a["number"] in matched:
            continue
        cluster = [a["number"]]
        for b in items:
            if b["number"] in seen or b["number"] in matched:
                continue
            if b["number"] == a["number"]:
                continue
            if jaccard(a["title"], b["title"]) >= 0.85:
                cluster.append(b["number"])
        if len(cluster) > 1:
            groups.append(sorted(set(cluster)))
            seen.update(cluster)
    return sorted(groups)


def unvalidated_fix_claims(issues):
    """A fix marker in a comment with NO LATER validation marker.

    The evidence.py E1 law (the wave-5 definition): a validation is a
    marker in a comment FRESHER than the last fix-claim comment (or the
    same comment) — a stale PASS older than the patch does not validate
    it."""
    out = []
    for it in issues:
        if "pull_request" in it:
            continue
        last_claim_at = None
        claims = 0
        validated = False
        for c in it["_comments"]:
            body = c.get("body") or ""
            at = c.get("created_at") or ""
            if FIX_MARKERS.search(body):
                claims += 1
                last_claim_at = at if at >= (last_claim_at or "") else last_claim_at
            if VALIDATION_MARKERS.search(body) and (
                    last_claim_at is None or at >= last_claim_at):
                # a validation at or after the newest fix claim validates
                if last_claim_at is not None:
                    validated = True
        if claims > 0 and not validated:
            out.append({"issue": it["number"], "fix_claims": claims})
    return out


def stale_open(issues, stale_days, now):
    out = []
    for it in issues:
        if "pull_request" in it or it["state"] != "open":
            continue
        last = it["updated_at"]
        for c in it["_comments"]:
            if c["created_at"] > last:
                last = c["created_at"]
        age = (now - time.mktime(time.strptime(
            last, "%Y-%m-%dT%H:%M:%SZ"))) / 86400.0
        if age > stale_days:
            out.append({"issue": it["number"], "last_activity": last,
                        "silent_days": int(age)})
    return out


def acceptance_gaps(issues):
    out = []
    for it in issues:
        if "pull_request" in it or it["state"] != "open":
            continue
        text = (it.get("body") or "")
        unchecked = len(re.findall(r"^-?\s*\[ \]", text, re.M)) + len(
            re.findall(r"\s-\s\[ \]", text))
        if unchecked:
            out.append({"issue": it["number"], "unchecked": unchecked})
    return sorted(out, key=lambda r: -r["unchecked"])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="issue_intel_out.json")
    ap.add_argument("--stale-days", type=int, default=14)
    ap.add_argument("--offline", help="analyze a saved inventory JSON "
                    "(rows with comments) instead of fetching")
    args = ap.parse_args()

    if args.offline:
        raw = json.load(open(args.offline))
        if isinstance(raw, dict):
            raw = raw.get("rows", [])
        issues = raw
        for it in issues:
            it.setdefault("_comments", [])
    else:
        print("issue_intel: fetching the full inventory (paginated)...",
              file=sys.stderr)
        issues = fetch_all(token())

    rows = [it for it in issues if "pull_request" not in it]
    prs = [it for it in issues if "pull_request" in it]
    now = time.time()

    report = {
        "schema": "issue_intel.v1",
        "fetched_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(now)),
        "repo": REPO,
        "total": len(rows),
        "open": sum(1 for it in rows if it["state"] == "open"),
        "closed": sum(1 for it in rows if it["state"] == "closed"),
        "pull_requests_excluded": len(prs),
        "stale_days_threshold": args.stale_days,
        "duplicates": duplicate_groups(issues),
        "unvalidated_fix_claims": unvalidated_fix_claims(issues),
        "stale_open": stale_open(issues, args.stale_days, now),
        "acceptance_gaps": acceptance_gaps(issues),
    }
    with open(args.out, "w") as f:
        json.dump(report, f, indent=1)
    print(f"issue_intel: {report['total']} issues "
          f"({report['open']} open / {report['closed']} closed; "
          f"{len(prs)} PRs excluded)")
    print(f"  duplicate groups:        {len(report['duplicates'])}")
    print(f"  unvalidated fix claims:  {len(report['unvalidated_fix_claims'])}")
    print(f"  stale open (> {args.stale_days}d):   {len(report['stale_open'])}")
    print(f"  acceptance-gap issues:    {len(report['acceptance_gaps'])}")
    print(f"  → {args.out}")


if __name__ == "__main__":
    main()

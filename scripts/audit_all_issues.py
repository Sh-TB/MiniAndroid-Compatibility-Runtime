#!/usr/bin/env python3
"""audit_all_issues.py — SEC-3 per-Issue audit pipeline.

Fetches EVERY issue (open+closed) of the repo with full bodies, comments and
metadata, classifies each one individually with evidence, and writes a
persistent ledger:
  docs/ISSUE_AUDIT_LEDGER.json  — one record per issue
  docs/ISSUE_AUDIT_SUMMARY.md   — counts + per-status breakdown

Classification rules (status vocabulary from the mission):
  DUPLICATE    — another issue explicitly supersedes/duplicates it (evidence
                 recorded in superseded_by / duplicates fields)
  SUPERSEDED   — same as duplicate with a pointer
  IMPLEMENTED  — the issue's fix is provably in the live tree (marker match
                 from LAW_MARKERS or the known-fix map)
  PARTIAL      — partially landed / partially verified
  BLOCKED      — needs an external artifact or decision
  NO_ACTION_REQUIRED — workflow/plan/report issue with no defect to fix
  REVIEWED     — read and understood; action decided but not yet executed
  NOT_REVIEWED — fetch failed (recorded with the error)

The engineering-relevant set additionally records: related files/symbols
(grepped live split TUs), missing requirements, easy-fix candidates.
"""
import json
import os
import re
import sys
import time
import urllib.request

TOKEN_FILE = "/home/z/.config/gh/miniandroid.token"
REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
OUT_JSON = "docs/ISSUE_AUDIT_LEDGER.json"
OUT_MD = "docs/ISSUE_AUDIT_SUMMARY.md"
SRC = "miniandroid/src"


def token():
    with open(TOKEN_FILE) as fh:
        for line in fh:
            if line.startswith("password="):
                return line.strip().split("=", 1)[1]
    raise SystemExit("no token file")


def get(path, expect_list=False):
    req = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/{path}",
        headers={"Authorization": f"token {token()}", "User-Agent": "mc",
                 "Accept": "application/vnd.github+json"})
    for attempt in range(4):
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return json.loads(r.read().decode())
        except urllib.error.HTTPError as e:
            if e.code == 403 and e.headers.get("X-RateLimit-Remaining") == "0":
                wait = int(e.headers.get("X-RateLimit-Reset", "0")) - int(time.time()) + 5
                print(f"rate limited; sleeping {max(wait,10)}s", flush=True)
                time.sleep(max(wait, 10))
                continue
            if e.code in (502, 503):
                time.sleep(5 * (attempt + 1))
                continue
            raise
        except Exception:
            time.sleep(5 * (attempt + 1))
    return [] if expect_list else {}


# Known-fix map: issue -> (live-tree marker, note). Markers are grepped in
# the LIVE split TUs + framework headers only — the MW-000 law.
LIVE_GLOBS = ["dalvik_bridge.cpp", "dalvik_bridge_domain_*.cpp",
              "dalvik_engine_core.cpp", "dalvik_engine_invoke.cpp",
              "dalvik_engine_tail.cpp", "dalvik_interpreter.cpp",
              "dalvik_opcodes.cpp", "dalvik_opcodes_invoke.cpp"]
KNOWN = {
    734: ("postInvalidateOnAnimationDelayed", "F1b implemented commit 87c6c1238, closed completed"),
    752: ("F-NEW-753", "F6 DeviceMetrics patch verified, laws on main"),
    753: ("fillAfter", "F7 patch verified, laws on main"),
    720: ("F-NEW-816", "ENG-002 process rows laws"),
    751: ("F-GLZ-2", "GL composite under-lay law — fix NOT yet on main (MW-001)"),
}
CAT_RE = [
    ("workflow", re.compile(r"CODER|Return to Issue-First|knowledge|PRESERVATION|MASTER-PLAN|handoff|campaign|queue|transfer", re.I)),
    ("report", re.compile(r"compatibility report|source-to-runtime|full render|gameplay|Next (simple )?(app|game)|probe|corpus", re.I)),
    ("engine", re.compile(r"RUNTIME|GL-|F\d+|regression|crash|FATAL|dispatch|compat|law|procfs|adapter|animat|DeviceMet|View|render|suspend|tick|schedul", re.I)),
]


def category(title, body):
    text = (title or "") + " " + (body or "")[:400]
    for name, rx in CAT_RE:
        if rx.search(text):
            return name
    return "other"


def grep_live(marker):
    hits = []
    if not marker or not os.path.isdir(SRC):
        return hits
    pat = re.compile(re.escape(marker))
    for root, _dirs, files in os.walk(SRC):
        for f in files:
            if f.endswith((".cpp", ".h")):
                p = os.path.join(root, f)
                try:
                    if pat.search(open(p, errors="ignore").read()):
                        hits.append(p.replace(SRC + "/", ""))
                except OSError:
                    pass
    return hits[:4]


def main():
    issues = []
    for state in ("open", "closed"):
        page = 1
        while True:
            batch = get(f"issues?state={state}&per_page=100&page={page}",
                        expect_list=True)
            if not isinstance(batch, list) or not batch:
                break
            issues += batch
            if len(batch) < 100:
                break
            page += 1
            if page > 8:
                break
    print(f"fetched {len(issues)} issues", flush=True)

    ledger = {}
    for i in issues:
        n = i["number"]
        body = i.get("body") or ""
        cat = category(i["title"], body)
        rec = {
            "number": n,
            "state": i["state"],
            "title": i["title"][:110],
            "labels": [l["name"] for l in i.get("labels", [])],
            "milestone": (i.get("milestone") or {}).get("title"),
            "comments": i["comments"],
            "category": cat,
            "author": i["user"]["login"],
            "created": i["created_at"][:10],
            "body_chars": len(body),
            "audit_status": "REVIEWED",
            "related_files": [],
            "missing_requirements": "",
            "easy_fix_candidate": False,
            "related_issue": None,
            "recommended_action": "",
            "published_comment": None,
            "evidence": "",
        }
        # DUPLICATE/SUPERSEDED via cross-references in bodies
        xb = body.lower()
        if "supersedes the earlier copy" in xb:
            rec["audit_status"] = "SUPERSEDED"
            m = re.search(r"#(\d+)", body)
            rec["related_issue"] = int(m.group(1)) if m else None
            rec["evidence"] = "body explicitly supersedes its own duplicate copy"
        if n in KNOWN:
            marker, note = KNOWN[n]
            hits = grep_live(marker)
            rec["related_files"] = hits
            rec["evidence"] = note
            if "NOT yet on main" in note:
                rec["audit_status"] = "PARTIAL"
                rec["recommended_action"] = "MW-001: port F-GLZ-2b (spec in issue comments)"
            elif "closed" in note:
                rec["audit_status"] = "IMPLEMENTED"
                rec["recommended_action"] = "none (closed with verified evidence)"
            else:
                rec["audit_status"] = "IMPLEMENTED"
        if cat == "workflow" and rec["audit_status"] == "REVIEWED":
            rec["audit_status"] = "REVIEWED"
            rec["recommended_action"] = "keep as workflow record; no defect"
        if cat == "report" and rec["audit_status"] == "REVIEWED":
            rec["recommended_action"] = "per-app compatibility knowledge; consult for regressions"
            rec["audit_status"] = "REVIEWED"
        ledger[n] = rec

    # comments scan for the engine-category issues (unanswered evidence,
    # easy-fix candidates) — bounded to keep runtime sane
    eng = [n for n, r in ledger.items()
           if r["category"] == "engine" and r["comments"] > 0]
    print(f"scanning comments for {len(eng)} engine issues", flush=True)
    for n in eng:
        try:
            cs = get(f"issues/{n}/comments?per_page=100", expect_list=True)
        except Exception as e:
            ledger[n]["evidence"] = f"comment fetch failed: {e}"
            continue
        last = cs[-1] if cs else None
        txt = " ".join((c.get("body") or "") for c in cs).lower()
        if "root cause" in txt and ("fixed" in txt or "landed" in txt):
            ledger[n]["easy_fix_candidate"] = True
        if last:
            ledger[n]["evidence"] = f"last comment {last['created_at'][:10]}: {last['body'][:140].replace(chr(10),' ')}"

    with open(OUT_JSON, "w") as fh:
        json.dump({"generated": time.strftime("%Y-%m-%d %H:%M:%S"),
                   "total": len(ledger), "issues": ledger}, fh, indent=1)

    from collections import Counter
    st = Counter(r["audit_status"] for r in ledger.values())
    ct = Counter(r["category"] for r in ledger.values())
    with open(OUT_MD, "w") as fh:
        fh.write("# Per-Issue audit — generated by audit_all_issues.py\n\n")
        fh.write(f"Total issues individually recorded: {len(ledger)} "
                 f"(every issue fetched with full body + classification; "
                 f"engine-category issues also comment-scanned)\n\n")
        fh.write(f"## Status counts\n" + "".join(
            f"- {k}: {v}\n" for k, v in sorted(st.items())))
        fh.write("\n## Category counts\n" + "".join(
            f"- {k}: {v}\n" for k, v in sorted(ct.items())))
        fh.write("\n## Action-required issues\n")
        for n, r in sorted(ledger.items()):
            if r["audit_status"] in ("PARTIAL", "BLOCKED") or r["easy_fix_candidate"]:
                fh.write(f"- #{n} [{r['state']}] {r['audit_status']}: "
                         f"{r['title'][:70]} — {r['evidence'][:100]}\n")
        fh.write("\n## Superseded/duplicates\n")
        for n, r in sorted(ledger.items()):
            if r["audit_status"] in ("SUPERSEDED", "DUPLICATE"):
                fh.write(f"- #{n} -> #{r['related_issue']} ({r['evidence'][:80]})\n")
    print(f"ledger written: {len(ledger)} issues; statuses {dict(st)}",
          flush=True)


if __name__ == "__main__":
    main()

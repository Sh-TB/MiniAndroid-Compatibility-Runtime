#!/usr/bin/env python3
"""tools/tracker_validator.py — the execution-tracker record validator
(S19 tracker-law upgrade, MINIANDROD MAIN CODER MANDATE 2026-12-10 §E).

Validates canonical/tracker_records.json — the ONE machine-readable failure
record registry (Issue #770 stays the human master tracker; the original app
Issues stay the per-app work records; this registry is the shared queryable
layer, never a competing source of truth).

Checks (exit 1 on any FAIL):
  T1  schema parses; records non-empty; ids unique; ids match issue ids
  T2  identity fields REQUIRED on every record: issue_url + issue_id,
      package, apk_sha256, runtime_commit, command, environment,
      first_failing_stage + last_successful_stage (an empty one must be
      explicitly "" — never silently missing)
  T3  enum validity: first_failing_stage in stage_vocabulary;
      classification in classification_vocabulary; evidence_quality in
      evidence_quality_vocabulary; root_cause_status in root_cause_vocabulary;
      status in status_vocabulary
  T4  issue discipline: issue_url starts with the repo URL + /issues/<id>
      matching issue_id; no duplicate issue_id rows unless linked_records
      cross-reference each other (duplicate detection + linking)
  T5  evidence paths exist on disk (no phantom evidence)
  T6  acceptance discipline: root_cause_status in (fixed, identified) with
      status TESTED requires a non-empty acceptance_command
  T7  before_after present with both fields (the fix evidence chain)
  T8  tracker_contribution present (the 10% law: a record without its
      contributor trail is not a shared-tracker record)
"""
import json
import os
import sys
from pathlib import Path

ROOT = os.environ.get("MINIANDROID_REPO_ROOT") or str(Path(__file__).resolve().parents[1])
REG = os.path.join(ROOT, "canonical", "tracker_records.json")
REPO_URL = "https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/"

FAILS = []
WARNS = []


def fail(rule, msg):
    FAILS.append(f"[{rule}] {msg}")


def warn(rule, msg):
    WARNS.append(f"[{rule}] {msg}")


def main():
    if not os.path.exists(REG):
        fail("T1", "canonical/tracker_records.json missing")
        report()
        return
    d = json.load(open(REG, encoding="utf-8"))
    records = d.get("records", [])
    if not records:
        fail("T1", "records empty")
        report()
        return

    stages = set(d["stage_vocabulary"])
    classes = set(d["classification_vocabulary"])
    quals = set(d["evidence_quality_vocabulary"])
    roots = set(d["root_cause_vocabulary"])
    stats = set(d["status_vocabulary"])

    ids = [r.get("id", "") for r in records]
    if len(ids) != len(set(ids)):
        fail("T1", f"duplicate record ids: {sorted(i for i in ids if ids.count(i) > 1)}")

    by_issue = {}
    for r in records:
        rid = r.get("id", "?")
        # T1: id must embed its issue id
        iid = r.get("issue_id")
        if iid is None or not rid.startswith(f"TR-{iid}-"):
            fail("T1", f"{rid}: id must be TR-<issue_id>-<n> (got issue_id={iid})")

        # T2: identity fields
        for field in ("issue_url", "issue_id", "first_failing_stage",
                      "last_successful_stage", "classification",
                      "evidence_quality", "status", "command",
                      "environment", "runtime_commit", "owner",
                      "next_action"):
            if field not in r:
                fail("T2", f"{rid}: required identity field '{field}' missing")
        app = r.get("app") or {}
        for field in ("package", "apk_sha256"):
            if not app.get(field):
                fail("T2", f"{rid}: app.{field} missing/empty")

        # T3: enums
        if r.get("first_failing_stage") not in stages:
            fail("T3", f"{rid}: first_failing_stage '{r.get('first_failing_stage')}' not in vocabulary")
        if r.get("classification") not in classes:
            fail("T3", f"{rid}: classification '{r.get('classification')}' not in vocabulary")
        if r.get("evidence_quality") not in quals:
            fail("T3", f"{rid}: evidence_quality '{r.get('evidence_quality')}' not in vocabulary")
        if r.get("root_cause_status") not in roots:
            fail("T3", f"{rid}: root_cause_status '{r.get('root_cause_status')}' not in vocabulary")
        if r.get("status") not in stats:
            fail("T3", f"{rid}: status '{r.get('status')}' not in vocabulary")

        # T4: issue discipline + duplicate detection/linking
        url = r.get("issue_url", "")
        if not url.startswith(REPO_URL):
            fail("T4", f"{rid}: issue_url must start with {REPO_URL}")
        elif str(iid) and not url.startswith(REPO_URL + str(iid)):
            fail("T4", f"{rid}: issue_url does not match issue_id {iid}")
        key = (iid, r.get("failure_boundary", {}).get("exception_class", ""),
               str(r.get("failure_boundary", {}).get("dex_pc", "")))
        by_issue.setdefault(iid, []).append((rid, key, r.get("linked_records", [])))

    # T4b: duplicate detection + mandatory cross-linking (same issue, multiple
    # records: allowed ONLY as an explicit linked family — never silent forks)
    for iid, rows in by_issue.items():
        if len(rows) > 1:
            for rid, _, ls in rows:
                others = {o for o, _, _ in rows if o != rid}
                if not others.issubset(set(ls)):
                    fail("T4", f"{rid}: multiple records for issue #{iid} — "
                               f"linked_records must cross-reference the sibling(s) {sorted(others)}")

    # T5: evidence exists (top-level: one pass over every record)
    for r in records:
        rid = r.get("id", "?")
        for ev in r.get("evidence", []):
            if not os.path.exists(os.path.join(ROOT, ev)):
                fail("T5", f"{rid}: evidence path does not exist: {ev}")

    for r in records:
        rid = r.get("id", "?")
        # T6: acceptance discipline
        if r.get("root_cause_status") in ("fixed", "identified") and r.get("status") == "TESTED":
            if not r.get("acceptance_command"):
                fail("T6", f"{rid}: root-cause {r.get('root_cause_status')} + TESTED requires an acceptance_command")
        # T7: before/after chain
        ba = r.get("before_after")
        if not isinstance(ba, dict) or not ba.get("before") or not ba.get("after"):
            fail("T7", f"{rid}: before_after.{'' if not ba else 'before/after'} missing (the fix evidence chain)")
        # T8: the 10% contribution law
        tc = r.get("tracker_contribution")
        if not isinstance(tc, dict) or not tc.get("by") or not tc.get("what") or not tc.get("evidence"):
            fail("T8", f"{rid}: tracker_contribution{{by,what,evidence}} required (the 10% shared-tracker law)")

    report()


def report():
    for w in WARNS:
        print("WARN", w)
    for f in FAILS:
        print("FAIL", f)
    print(f"tracker_validator: {len(FAILS)} FAIL, {len(WARNS)} WARN, "
          f"{'valid' if not FAILS else 'INVALID'}")
    sys.exit(1 if FAILS else 0)


if __name__ == "__main__":
    main()

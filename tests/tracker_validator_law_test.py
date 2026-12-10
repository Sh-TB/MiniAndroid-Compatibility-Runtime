#!/usr/bin/env python3
"""Tracker-validator law test (S19 §E — the tracker as a real engineering system).

Builds synthetic tracker registries in a temp repo and asserts:
  POSITIVE — a well-formed record family passes all checks T1–T8.
  NEGATIVE — each law violation is REJECTED:
             T1 duplicate id / malformed id, T2 missing identity field,
             T3 bad enum, T4 wrong-issue url, T4b unlinked duplicate records,
             T5 phantom evidence, T6 TESTED without acceptance command,
             T7 missing before/after, T8 missing tracker-contribution.
Exit 0 = law holds.
"""
import copy
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

VALIDATOR = Path(__file__).resolve().parents[1] / "tools" / "tracker_validator.py"

BASE = {
    "schema": "miniandroid.tracker_records.v1",
    "stage_vocabulary": ["APK_OPEN", "DEX_PARSE", "METHOD_EXECUTION"],
    "classification_vocabulary": ["runtime-defect", "app-owned-exception", "environment-limitation"],
    "evidence_quality_vocabulary": ["EXACT", "RECONSTRUCTED"],
    "root_cause_vocabulary": ["none", "identified", "fixed"],
    "status_vocabulary": ["IMPLEMENTED", "TESTED", "OBSERVED", "PARTIAL", "BLOCKED", "PENDING"],
    "records": [],
}

REPO_URL = "https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/"


def good_record(rid="TR-599-1", iid=599):
    return {
        "id": rid,
        "issue_url": f"{REPO_URL}{iid}",
        "issue_id": iid,
        "app": {"package": "jp.takke.cpustats", "version": "1", "apk_sha256": "a" * 64},
        "runtime_commit": "deadbeef",
        "command": "./run --package x",
        "environment": "Linux x86_64",
        "first_failing_stage": "METHOD_EXECUTION",
        "last_successful_stage": "APP_ENTRY",
        "failure_boundary": {"exception_class": "Lx;", "method": "m", "descriptor": "()V", "dex_pc": 3, "dex": "classes.dex"},
        "classification": "runtime-defect",
        "evidence_quality": "EXACT",
        "evidence": ["evidence/report.json"],
        "root_cause_status": "identified",
        "regression_law": "F-x",
        "acceptance_command": "make focused",
        "owner": "t",
        "next_action": "n",
        "before_after": {"before": "5 events", "after": "0 events"},
        "status": "TESTED",
        "linked_records": [],
        "tracker_contribution": {"by": "coder", "what": "record", "evidence": "this file"},
    }


def run_case(name, mutate, expect):
    root = Path(tempfile.mkdtemp(prefix="tracker_law_"))
    reg = copy.deepcopy(BASE)
    rec = good_record()
    mutate(reg, rec, root)
    reg["records"].append(rec)
    (root / "canonical").mkdir(parents=True)
    (root / "canonical" / "tracker_records.json").write_text(json.dumps(reg, indent=1))
    (root / "evidence").mkdir()
    (root / "evidence" / "report.json").write_text("{}")
    env = dict(os.environ, MINIANDROID_REPO_ROOT=str(root))
    r = subprocess.run([sys.executable, str(VALIDATOR)], capture_output=True, text=True, env=env, timeout=60)
    ok = expect in r.stdout
    passed = (r.returncode == 0) if expect == "VALID" else (r.returncode != 0 and ok)
    print(f"  {'PASS' if passed else 'FAIL'}  {name}: rc={r.returncode} expect={expect}")
    return passed


def main():
    print("TRACKER LAW TEST:")
    results = []

    results.append(run_case("positive well-formed record", lambda reg, rec, root: None, "VALID"))

    def dup_id(reg, rec, root):
        reg["records"].append(copy.deepcopy(rec))  # same id twice
    results.append(run_case("T1 duplicate id", dup_id, "T1"))

    def bad_id(reg, rec, root):
        rec["id"] = "TR-777-9"  # does not embed issue 599
    results.append(run_case("T1 malformed id", bad_id, "T1"))

    def missing_field(reg, rec, root):
        del rec["command"]
    results.append(run_case("T2 missing command", missing_field, "T2"))

    def bad_enum(reg, rec, root):
        rec["status"] = "DONE-ISH"
    results.append(run_case("T3 bad status enum", bad_enum, "T3"))

    def bad_stage(reg, rec, root):
        rec["first_failing_stage"] = "BOOT_MAGIC"
    results.append(run_case("T3 bad stage enum", bad_stage, "T3"))

    def wrong_url(reg, rec, root):
        rec["issue_url"] = f"{REPO_URL}600"  # mismatched issue
    results.append(run_case("T4 url/id mismatch", wrong_url, "T4"))

    def unlinked_dup(reg, rec, root):
        sibling = copy.deepcopy(rec)
        sibling["id"] = "TR-599-2"
        reg["records"].append(sibling)
    results.append(run_case("T4b unlinked duplicate records", unlinked_dup, "T4"))

    def phantom(reg, rec, root):
        rec["evidence"] = ["evidence/ghost.json"]
    results.append(run_case("T5 phantom evidence", phantom, "T5"))

    def no_acceptance(reg, rec, root):
        rec["acceptance_command"] = ""
    results.append(run_case("T6 TESTED without acceptance", no_acceptance, "T6"))

    def no_before_after(reg, rec, root):
        rec["before_after"] = {"before": "", "after": "x"}
    results.append(run_case("T7 missing before/after", no_before_after, "T7"))

    def no_contribution(reg, rec, root):
        rec.pop("tracker_contribution")
    results.append(run_case("T8 missing tracker-contribution", no_contribution, "T8"))

    if all(results):
        print(f"TRACKER LAW TEST: PASS — {len(results)}/{len(results)} cases")
        sys.exit(0)
    print("TRACKER LAW TEST: FAIL")
    sys.exit(1)


if __name__ == "__main__":
    main()

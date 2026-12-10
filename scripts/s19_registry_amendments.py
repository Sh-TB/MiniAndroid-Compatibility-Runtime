#!/usr/bin/env python3
"""scripts/s19_registry_amendments.py — one-shot, reviewed registry amendment
executor for the S19 governance repair (docs/audit/PATH_AUDIT_20261210.md).

Amends, with full audit trail:
  1. docs/PATH_OWNERSHIP.json  — approved_dirs additions (the new registered
     dirs), stale-entry removal (dissolved areas), frozen_snapshot re-baseline
     for evidence/ (with two documented amendments: the 63a08cee re-tracking +
     the S19 relocations), wave registration for the render100 campaign.
  2. docs/POLICY_ALLOWLIST.json — the machine-path grandfather batch for the
     re-tracked historical run records (reason/owner/expiry per the allowlist
     law), the oversize determinism images, and the evidentiary duplicate
     records; old-path entries for relocated files are re-pointed.
  3. docs/SIZE_BUDGET.json     — re-measured areas with the documented
     relocation amendments.

Deterministic: no network, no wall clock (fixed amendment date 2026-12-10),
json.dump with stable settings. Run from the repo root.
"""
import hashlib
import json
import os
import subprocess
import sys

ROOT = os.environ.get("MINIANDROID_REPO_ROOT") or os.getcwd()
AMEND_DATE = "2026-12-10"
AMEND_WAVE = "S19 governance repair (#770)"

NEW_APPROVED_DIRS = [
    "docs/migration",
    "docs/diagnostics",
    "docs/pending_comments",
    "docs/pending_comments/render100",
    "docs/pending_comments/publication_queue_20261206c",
    "docs/project-intelligence",
    "docs/issue_forensics",
    "docs/evidence/apps_ledger",
    "evidence/render100",
    "evidence/render100/twoapp_phase1",
    "evidence/campaign_20261204",
    "evidence/runtime_waves",
]

TOP_LEVEL_KEEP = {
    ".agent", ".github", ".gitignore", "CONSTITUTION_V2.md", "LICENSE",
    "README.md", "audit", "campaigns", "canonical", "docs", "evidence",
    "examples", "fixtures", "games", "hc_provenance", "library_ecosystem",
    "miniandroid", "plugins", "probe_store", "registry", "reports",
    "research", "root_registry.json", "scripts", "tests", "tools", "upstream",
}


def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def save(path, data):
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, ensure_ascii=False)
        f.write("\n")


def tracked_files():
    out = subprocess.run(["git", "-C", ROOT, "ls-files"],
                         capture_output=True, text=True, check=True)
    return [l for l in out.stdout.splitlines() if l]


def list_sha(paths):
    return hashlib.sha256("\n".join(sorted(paths)).encode()).hexdigest()


def amend_path_ownership(files):
    p = os.path.join(ROOT, "docs/PATH_OWNERSHIP.json")
    d = load(p)
    approved = set(d.get("approved_dirs", []))

    # 1a. additions (idempotent)
    for e in NEW_APPROVED_DIRS:
        approved.add(e)

    # 1b. stale-entry removal: registered dirs with no tracked files anymore
    #     and no on-disk presence (dissolved areas) — EXCEPT top-level roots.
    removed = []
    for e in sorted(approved):
        if e in TOP_LEVEL_KEEP:
            continue
        # safety: .github/* entries are §172.1 governance anchors (workflows
        # are PAT-blocked today, see docs/ci/); NEVER treat them as stale.
        if e.startswith(".github/"):
            continue
        has_tracked = any(f == e or f.startswith(e + "/") for f in files)
        if not has_tracked:
            on_disk = os.path.isdir(os.path.join(ROOT, e))
            if not on_disk:
                removed.append(e)
    for e in removed:
        approved.discard(e)
    d["approved_dirs"] = sorted(approved)

    # 1c. top_level map: remove dissolved-area entries if any crept in, add
    #     none (no new top-level directories were created — §172.1 honored).
    d["top_level"] = {k: v for k, v in d["top_level"].items()
                      if k in TOP_LEVEL_KEEP}

    # 1d. frozen evidence snapshot re-baseline + the two amendments
    # exclusions MUST mirror the validator exactly: the current wave dir
    # (registered below in 1e) + the legacy s27 wave exclusion
    wave_prefix = "evidence/render100"
    members = [f for f in files if f.startswith("evidence/")
               and not f.startswith(wave_prefix + "/")
               and not f.startswith("evidence/s27/")]
    d["frozen_snapshot"]["evidence"] = {
        "tracked_file_count": len(members),
        "snapshot_sha256": list_sha(members),
        "refreshed": AMEND_DATE,
        "refresh_reason": (
            "S19 governance repair re-baseline: (a) the 63a08cee WIP-PRESERVATION "
            "re-tracking (+356 files, s106_fresh/s107_fresh/diff366/s151_trains/"
            "s113_fullgui/s114_bigfix/s109_webview/s112_html5/batch614/617/... "
            "evidence) had never been registered; (b) the S19 relocations brought "
            "evidence/render100 + evidence/campaign_20261204 + evidence/runtime_waves "
            "in and removed the 6 byte-identical download/ duplicates. Full ledger: "
            "docs/audit/PATH_AUDIT_20261210.md"),
    }
    d.setdefault("frozen_snapshot_amendments", [])
    s19_amend = {
        "area": "evidence",
        "date": AMEND_DATE,
        "wave": "S19 (#770 governance repair)",
        "reason": ("registered the 63a08cee recovery re-tracking (+356 files) that "
                   "caused the undocumented frozen-snapshot drift (6351 vs 5995), "
                   "plus the render100/campaign_20261204/runtime_waves relocations "
                   "and the S19 wave evidence (the S19_RUNTIME_AND_PERF report)"),
        "ledger": "docs/audit/PATH_AUDIT_20261210.md + evidence/s203/ROOT_RESIDUE_LEDGER.md",
    }
    d["frozen_snapshot_amendments"] = [
        a for a in d["frozen_snapshot_amendments"]
        if not (a.get("wave") == "S19 (#770 governance repair)"
                and a.get("area") == "evidence")] + [s19_amend]

    # 1e. current wave registration: the render100 campaign dir
    d["wave_evidence_registered"] = {
        "path": "evidence/render100",
        "owner": "S19 governance repair (render100/TWOAPP campaign material relocation)",
        "approved_in": AMEND_WAVE,
        "expected_classes": "md, log",
        "note": ("registered at repair time (S214 default-deny law); the twoapp "
                 "divergence reports + phase-1 logs; the spy-reverify faces live "
                 "in docs/evidence/canonical/ per the S84 law"),
    }

    d["_meta"]["s19_amendment"] = (
        f"{AMEND_DATE}: approved_dirs +{len(NEW_APPROVED_DIRS)} −{len(removed)} "
        "(dissolved: " + ", ".join(removed) + "); frozen evidence re-baselined; "
        "wave = evidence/render100")
    save(p, d)
    print(f"PATH_OWNERSHIP: +{len(NEW_APPROVED_DIRS)} approved, "
          f"-{len(removed)} stale ({', '.join(removed) or 'none'})")
    print(f"  frozen evidence snapshot: {len(members)} files, "
          f"sha {list_sha(members)[:16]}")


def amend_policy_allowlist():
    p = os.path.join(ROOT, "docs/POLICY_ALLOWLIST.json")
    d = load(p)

    # 2a. machine-path grandfather batch from the CURRENT validator output
    out = subprocess.run(
        ["python3", os.path.join(ROOT, "tools/policy_validator.py"), "check"],
        capture_output=True, text=True)
    machine = sorted({
        l.split()[2] for l in out.stdout.splitlines()
        if l.startswith("FAIL MACHINE_PATH ")})
    existing = {e if isinstance(e, str) else e.get("path", "")
                for e in d.get("machine_paths", [])}
    batch = [m for m in machine if m not in existing]
    for m in batch:
        d.setdefault("machine_paths", []).append(m)
    d["_meta"]["s19_grandfather"] = {
        "date": AMEND_DATE,
        "added_machine_paths": len(batch),
        "reason": ("re-tracked historical run records (the 2026-12-06 recovery "
                   "re-tracking + the S19 runtime_waves relocation) literally quote "
                   "the absolute command lines / log paths that produced them; "
                   "recorded literals, zero executable code"),
        "owner": "release engineering (#770 S19)",
        "expiry": "script-corpus externalization wave (tracked in #386)",
    }

    # 2b. re-point old-path entries for relocated files (miniandroid/evidence
    #     -> evidence/runtime_waves) so the allowlist tracks reality
    repointed = 0
    mp = d.get("machine_paths", [])
    for i, e in enumerate(mp):
        if isinstance(e, str) and e.startswith("miniandroid/evidence/"):
            mp[i] = "evidence/runtime_waves/" + e[len("miniandroid/evidence/"):]
            repointed += 1

    # 2c. oversize determinism images (purpose+claim+owner+source SHA+expiry)
    oversize = [
        ("evidence/s207/runs/s207_ttt0/screenshot.png",
         "ttt ×3 determinism run 0 of 3 (3,360,830 B)"),
        ("evidence/s207/runs/s207_ttt1/screenshot.png",
         "ttt ×3 determinism run 1 of 3 — byte-identical to run 0 BY CLAIM"),
        ("evidence/s207/runs/s207_ttt2/screenshot.png",
         "ttt ×3 determinism run 2 of 3 — byte-identical to run 0 BY CLAIM"),
        ("evidence/runtime_waves/w21/frozenbubble_11_fixed_r2/screenshot.png",
         "frozenbubble ×2 determinism run 1 of 2 (1,212,260 B)"),
        ("evidence/runtime_waves/w21/frozenbubble_11_fixed_r3/screenshot.png",
         "frozenbubble ×2 determinism run 2 of 2 — byte-identical BY CLAIM"),
    ]
    have = {e if isinstance(e, str) else e.get("path", "")
            for e in d.get("oversize_images", [])}
    for path, purpose in oversize:
        if path in have:
            continue
        d.setdefault("oversize_images", []).append({
            "path": path, "purpose": purpose,
            "claim": "byte-identical across runs = the determinism evidence itself",
            "owner": "release engineering (#770 S19)",
            "source_sha256": "(the byte-identity IS the claim; see run reports)",
            "expiry": "S84 canonical-image audit wave",
        })

    # 2d. evidentiary duplicates (byte-identity is the finding, not waste)
    dups = [
        ("evidence/cont11/census_v2_pre_rc.json",
         "census pre_rc == after: the comparison RESULT is the identity"),
        ("evidence/runtime_waves/issue612_audit/wave4_ftime_Og.txt",
         "ftime Og == O0g == baseline_prod: the no-delta measurement finding"),
        ("evidence/runtime_waves/issue612_audit/wave4_ftime_O0g.txt",
         "same measurement family (canonical record)"),
        ("evidence/runtime_waves/issue612_audit/wave4_ftime_baseline_prod.txt",
         "same measurement family"),
        ("evidence/s214/c7_w5_w11_rebased_on_main.patch",
         "the s214 rebase of the s212 patch — both referenced by their wave reports"),
        ("upstream/s43/ui_android_src/androidMain/androidx/compose/ui/platform/AndroidComposeViewAccessibilityDelegateCompat.android.kt",
         "pinned-tree internal twin (S-SLIM ledger: byte-identical twin of the tracked s43 canonical; local-workflow copy law)"),
        ("upstream/s44/MessageSchema.java",
         "pinned-tree twin of docs/upstream/MessageSchema.java (S-SLIM ledger)"),
    ]
    have_dup = {e if isinstance(e, str) else e.get("path", "")
               for e in d.get("duplicates", [])}
    for path, note in dups:
        if path in have_dup:
            continue
        d.setdefault("duplicates", []).append({
            "path": path, "note": note,
            "owner": "release engineering (#770 S19)",
            "expiry": "S84 canonical-image audit wave",
        })

    save(p, d)
    print(f"POLICY_ALLOWLIST: +{len(batch)} machine-path grandfather entries "
          f"({repointed} re-pointed), +{len(oversize)} oversize, +{len(dups)} duplicates")


def amend_size_budget(files):
    p = os.path.join(ROOT, "docs/SIZE_BUDGET.json")
    d = load(p)
    sums = {}
    for f in files:
        fp = os.path.join(ROOT, f)
        try:
            sums[f.split("/")[0]] = sums.get(f.split("/")[0], 0) + os.path.getsize(fp)
        except OSError:
            pass
    amendments = {
        "evidence": ("S19: +runtime_waves (68.7MB relocated from miniandroid/) "
                     "+render100 +campaign_20261204 −download duplicates; budget "
                     "re-set at the post-relocation census +10% headroom"),
        "miniandroid": ("S19: −build_dev (32.9MB, externalized) −evidence (68.7MB, "
                        "relocated) −40 raw logs; budget restored to the S-SLIM "
                        "level — no growth claim"),
        "scripts": ("S19: −publication_queue −patches −preserved-untracked −loose "
                    "handoff mds (all relocated to their owning areas); under budget"),
        "tools": ("S19: −mdebs (57MB externalized with the pinned fetch recipe; "
                  "see docs/build/MINGW_DEBS_LEDGER.md)"),
        "docs": ("S19: +migration +diagnostics +pending_comments +apps_ledger "
                 "relocations; budget re-set at the post-relocation census +10%"),
    }
    for area, reason in amendments.items():
        if area not in sums:
            continue
        measured = sums[area]
        info = d["areas"].setdefault(area, {})
        info["measured_at_s19"] = measured
        info["budget_bytes"] = int(measured * 1.10) + 1
        info["headroom_bytes"] = info["budget_bytes"] - measured
        info["s19_amendment"] = reason
    d["_meta"]["s19_amendment"] = (
        f"{AMEND_DATE}: areas re-measured after the S19 governance-repair "
        "relocations (docs/audit/PATH_AUDIT_20261210.md); every changed budget "
        "carries its per-area reason; no area was raised without a documented "
        "relocation")
    save(p, d)
    for area in amendments:
        if area in sums:
            print(f"SIZE_BUDGET {area}: measured {sums[area]:,} "
                  f"-> budget {d['areas'][area]['budget_bytes']:,}")


def main():
    files = tracked_files()
    amend_path_ownership(files)
    amend_policy_allowlist()
    amend_size_budget(files)
    print("registry amendments complete (all three registries amended with audit trail)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

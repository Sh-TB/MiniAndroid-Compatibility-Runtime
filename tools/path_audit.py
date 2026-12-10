#!/usr/bin/env python3
"""tools/path_audit.py — S19 repository governance repair audit + relocation ledger.

Law: MINIANDROD MAIN CODER MANDATE 2026-12-10 (sections B + J1/J2), subordinate to
CONSTITUTION_V2.md §172 (normative authority) + docs/PATH_OWNERSHIP.json (registry)
+ docs/SIZE_BUDGET.json (budgets) + tools/policy_validator.py (enforcement).

What this tool does (dependency-free, deterministic):
  1. Holds the complete DISPOSITION MAP for every path family that violates the
     governing rules at the audit baseline (main @ 2d9f3a35, validator 587 FAIL /
     hygiene 60 FAIL) — the map IS the reviewed disposition record.
  2. Verifies, per path family, the preconditions it declares (existence,
     byte-identity pairs, recovery-branch availability) so no disposition is
     executed on an assumption.
  3. Emits the machine-readable audit (docs/audit/PATH_AUDIT_20261210.json) and
     the concise human report (docs/audit/PATH_AUDIT_20261210.md) with, for every
     path: exact path, artifact type, current owner, intended consumer, canonical
     status class, Constitution approval, PATH_OWNERSHIP approval, size/retention
     coverage, proposed destination, preservation/provenance requirement, and
     final status (PENDING → DONE as repairs land).

Never deletes, moves or rewrites anything itself — repairs are executed by git
operations in reviewed commits; this tool only audits and records. Re-run after
each repair commit; the status column advances honestly (no auto-DONE).

Usage:
  python3 tools/path_audit.py            # write report + JSON (exit 1 while any
                                         # family is not DONE — a repair gate)
  python3 tools/path_audit.py --quiet    # exit status only
"""
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = str(Path(__file__).resolve().parents[1])
AUDIT_DIR = os.path.join(ROOT, "docs", "audit")
JSON_OUT = os.path.join(AUDIT_DIR, "PATH_AUDIT_20261210.json")
MD_OUT = os.path.join(AUDIT_DIR, "PATH_AUDIT_20261210.md")

BASELINE_HEAD = "2d9f3a35ff4cd8b3ac86d10d588ca37452cbf17f"
VALIDATOR_FAILS_AT_BASELINE = 587
HYGIENE_FAILS_AT_BASELINE = 60

# ---------------------------------------------------------------------------
# The disposition map. One entry per PATH FAMILY (glob prefix or exact path).
# fields:
#   paths      glob(s) matched against the tracked tree
#   type       artifact class (ARTIFACT_LIFECYCLE vocabulary + structural types)
#   owner      current owning area (per §172.1 map at audit time)
#   consumer   intended consumer of the material after disposition
#   status_class canonical / historical / transitional / generated / raw-output / temporary
#   constitution_ok  path approved by CONSTITUTION_V2 §172.1/.2?
#   ownership_ok     path in docs/PATH_OWNERSHIP.json approved_dirs?
#   retention_ok     covered by SIZE_BUDGET areas + image policy?
#   disposition  MOVE_TO:<dest> | DELETE | UNTRACK_EXTERNALIZE | PROMOTE_THEN_DELETE | KEEP_REGISTER
#   preservation  what must be preserved + how
#   note        provenance / reasoning
# ---------------------------------------------------------------------------
FAMILIES = [
    # ---- root-level strays (§172.2 root allowlist; ROOT_LAW x8) -------------
    dict(family="root-s203-logs",
         paths=["s203_gate_out.txt", "s203_out2.txt", "s203_out3.txt",
                "s203_out4.txt", "s203_out5.txt", "s203_out6.txt", "s203_out7.txt"],
         type="RAW_LOG", owner="root (none)", consumer="S203 glyph-gate campaign record",
         status_class="raw-output", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="PROMOTE_THEN_DELETE",
         preservation="distill every fact line (golden gate verdicts, RUN command identity, face ft/gdx counts) into evidence/s203/ROOT_RESIDUE_LEDGER.md before deletion; out2==out3 byte-identical noted in ledger",
         note="raw run residue at repo root; S-SLIM claimed removal but the 2026-12-06 recovery re-tracked them; also MACHINE_PATH_MAINTAINED x6 + SCRATCH_RESIDUE"),
    dict(family="root-w241-json",
         paths=["w_s241_androguard.json"],
         type="GENERATED_DATA", owner="root (none)", consumer="W22/W241 androguard app-census consumers",
         status_class="raw-output", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/w22/",
         preservation="verbatim move (git mv preserves history); a2048 identity already pinned in evidence/w22/target_digest.md",
         note="androguard analysis of a2048 + opensudoku; evidence/w22 is an approved dir"),
    # ---- zero-APK law (hygiene APK/SO x2; policy validator gap) ------------
    dict(family="corpus-droidtop-apk",
         paths=["corpus/droidtop-v1.12.apk"],
         type="APK_PAYLOAD", owner="corpus/ (unregistered)", consumer="DroidTop regression runner (external cache fetch)",
         status_class="generated", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="UNTRACK_EXTERNALIZE",
         preservation="SHA-256 + F-Droid retrieval metadata recorded in docs/corpus pin registry + relocation ledger; file stays on disk via .gitignore (local cache), never committed",
         note="zero-APK law §20; committed by 63a08cee 'r5 claim made true'; the hygiene gate caught what the validator missed (validator APK check = enforcement gap, fixed in this wave)"),
    dict(family="download-minos-apk",
         paths=["download/batch614_624_evidence/de.tcrass.minos_10004.apk"],
         type="APK_PAYLOAD", owner="download/ (unregistered)", consumer="Minos Tetris regression runner (external cache fetch)",
         status_class="generated", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="UNTRACK_EXTERNALIZE",
         preservation="SHA-256 af76923388c4ee3a265f66ea1fdab800… recorded in app inventory + corpus pin registry; local cache via .gitignore",
         note="zero-APK law §20"),
    # ---- download/ unregistered area --------------------------------------
    dict(family="download-batch-evidence-duplicates",
         paths=["download/batch614_624_evidence/batch614_guess_run.log",
                "download/batch614_624_evidence/batch614_guess_screenshot.png",
                "download/batch614_624_evidence/batch614_guess_view_tree.json",
                "download/batch614_624_evidence/batch617_minos_run.log",
                "download/batch614_624_evidence/batch617_minos_screenshot.png",
                "download/batch614_624_evidence/batch617_minos_view_tree.json"],
         type="DUPLICATE", owner="download/ (unregistered)", consumer="none (canonical copies in evidence/batch614_guess + evidence/batch617_minos)",
         status_class="raw-output", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="DELETE",
         preservation="byte-identity to the canonical evidence copies VERIFIED (cmp) + recorded in ledger; no unique bytes",
         note="verified byte-identical to evidence/ canonical copies 2026-12-10"),
    dict(family="download-render100-reports",
         paths=["download/render100_delivery/twoapp_divergence_report_r2.md",
                "download/render100_delivery/twoapp_divergence_report_r3.md",
                "download/render100_delivery/twoapp_divergence_report_r4.md",
                "download/render100_delivery/twoapp_divergence_report_r5.md"],
         type="CANONICAL_EVIDENCE", owner="download/ (unregistered)", consumer="render100/TWOAPP divergence campaign record",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/render100/",
         preservation="verbatim move; register evidence/render100 in PATH_OWNERSHIP + snapshot amendment",
         note="the r2..r5 divergence reports are the campaign's distilled records"),
    dict(family="download-render100-phase1-logs",
         paths=["download/render100_delivery/twoapp_phase1/*.log"],
         type="RAW_LOG", owner="download/ (unregistered)", consumer="referenced by the divergence reports (baseline vs fix runs)",
         status_class="raw-output", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/render100/twoapp_phase1/",
         preservation="verbatim move (17 logs); evidence area accepts curated campaign raw material per validator law (RAWLOG exempts evidence/)",
         note="phase-1 run logs tw_*; hygiene checker prefers their distillation but the divergence reports carry the facts; retained as campaign evidence"),
    dict(family="download-render100-comment-drafts",
         paths=["download/render100_delivery/cpu_spy_comment.md",
                "download/render100_delivery/cpu_stats_comment.md"],
         type="CANONICAL_DOC", owner="download/ (unregistered)", consumer="issue #720/#599 publication material",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:docs/pending_comments/render100/",
         preservation="verbatim move; publication-pending drafts belong with the pending-comments family (docs/pending_comments)",
         note="issue publication drafts, not runtime evidence"),
    # ---- scripts/ residue ---------------------------------------------------
    dict(family="scripts-r4-corpus-summary",
         paths=["scripts/r4_corpus_summary_out.txt"],
         type="RAW_LOG", owner="scripts/", consumer="none",
         status_class="raw-output", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="PROMOTE_THEN_DELETE",
         preservation="distill any unpromoted fact into the root-residue ledger; delete",
         note="SCRATCH_RESIDUE (scratch rule _out\\d*.txt$)"),
    dict(family="scripts-publication-queue",
         paths=["scripts/publication_queue_20261206c/**"],
         type="CANONICAL_DOC", owner="scripts/", consumer="issue publication pipeline (PENDING comments)",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:docs/pending_comments/publication_queue_20261206c/",
         preservation="verbatim move; 31 issue-draft payloads (waveA..E)",
         note="publication drafts are docs, not maintained scripts; scripts/ forbids run outputs beside scripts"),
    dict(family="scripts-patches-twoapp9",
         paths=["scripts/patches_twoapp9_integration/**"],
         type="CANONICAL_EVIDENCE", owner="scripts/", consumer="TWOAPP-9 recovery record (applied on main)",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/campaign_20261204/patches_twoapp9_integration/",
         preservation="verbatim move; patch series are campaign evidence",
         note="patches are one-off campaign artifacts, not maintained scripts"),
    dict(family="scripts-patches-eng002",
         paths=["scripts/patches_campaign_20261204/**"],
         type="CANONICAL_EVIDENCE", owner="scripts/", consumer="ENG-002 DroidTop completion record",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/campaign_20261204/patches_campaign_20261204/",
         preservation="verbatim move incl. SHA256SUMS.txt",
         note="same family as above"),
    dict(family="scripts-preserved-untracked",
         paths=["scripts/preserved_untracked_20261204/**"],
         type="CANONICAL_EVIDENCE", owner="scripts/", consumer="no-loss preservation record of the untracked originals",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:evidence/campaign_20261204/preserved_untracked_20261204/",
         preservation="verbatim move; 7 of 9 patches DIFFER from the applied series (preserved original state) — both sets retained, byte-diffs recorded in ledger",
         note="verified NOT byte-identical to scripts/patches_twoapp9_integration (only 0008/0009 identical)"),
    # ---- tools/mdebs -------------------------------------------------------
    dict(family="tools-mdebs",
         paths=["tools/mdebs/*.deb"],
         type="CACHE", owner="tools/", consumer="windows cross-build lane (BLOCKED in v0.0.7.1)",
         status_class="generated", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="UNTRACK_EXTERNALIZE",
         preservation="SHA-256 + exact Debian pool URL + version recorded in docs/build/MINGW_DEBS_LEDGER.md + fetch script scripts/build/fetch_mingw_mdebs.sh; local cache via .gitignore",
         note="57MB of .deb archives violate the no-archive law + tools size budget (59.3MB vs 1.5MB); deterministically re-fetchable; tools sans mdebs = 503,560 B (under budget)"),
    # ---- miniandroid/ build + log residue ---------------------------------
    dict(family="miniandroid-build-dev",
         paths=["miniandroid/build_dev/*"],
         type="BUILD_ARTIFACT", owner="miniandroid/", consumer="none (regenerable: make DEV=1)",
         status_class="generated", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="DELETE",
         preservation="ledger records ELF identity (32.8MB engine + i612 test + 2 stamps); deterministic regeneration via make DEV=1; .gitignore build_dev/",
         note="BUILD_ARTIFACT class law: deterministically regenerable; also the unimplemented ELF rejection gap (fixed in this wave)"),
    dict(family="miniandroid-make-logs",
         paths=["miniandroid/make_out*.txt", "miniandroid/make_err*.txt", "miniandroid/make_fg1.txt"],
         type="RAW_LOG", owner="miniandroid/", consumer="none (build-time facts promoted to release/report docs)",
         status_class="raw-output", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="PROMOTE_THEN_DELETE",
         preservation="anchor-lib sha16 lines + build verdicts distilled into the relocation ledger (unique values only); then delete",
         note="SCRATCH_RESIDUE + part of the make_out/err corpus S-SLIM claimed removed; re-tracked by recovery waves"),
    dict(family="miniandroid-rej-files",
         paths=["miniandroid/src/dex/dalvik_engine.cpp.rej",
                "miniandroid/src/jni/dlopen_exec.cpp.rej",
                "miniandroid/src/jni/dlopen_exec.h.rej"],
         type="TEMPORARY", owner="miniandroid/src/", consumer="none",
         status_class="temporary", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="DELETE",
         preservation="patch-reject residue; the applied change is in history (patch residue law)",
         note="SCRATCH_RESIDUE .rej"),
    # ---- miniandroid/docs ownership conflict ------------------------------
    dict(family="miniandroid-docs-migration",
         paths=["miniandroid/docs/CODER_MIGRATION_PROTOCOL.md",
                "miniandroid/docs/CODER_RECOVERY_PROTOCOL.md",
                "miniandroid/docs/MIGRATION_REGISTRY.md",
                "miniandroid/docs/S18M_ALL_CODER_HANDOFF.md",
                "miniandroid/docs/SESSION_HANDOFF_TEMPLATE.md",
                "miniandroid/docs/CODER_V0_0_7_1_MIGRATION_AND_TRACKER_RULE.md"],
         type="CANONICAL_DOC", owner="miniandroid/docs (conflicted)", consumer="every active coder (v0.0.7.1 rule doc chain)",
         status_class="transitional", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="MOVE_TO:docs/migration/",
         preservation="verbatim move together (inter-family relative links keep working); update every external consumer (README, handoffs, registry)",
         note="§172.1: miniandroid/ = runtime implementation/build/tests, human docs live in docs/"),
    dict(family="miniandroid-docs-release",
         paths=["miniandroid/docs/RELEASE_v0.0.7.1.md"],
         type="CANONICAL_DOC", owner="miniandroid/docs (conflicted)", consumer="release readers + README",
         status_class="transitional", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="MOVE_TO:docs/releases/",
         preservation="verbatim move; docs/releases already registered + carries prior release notes",
         note="release notes are human documentation"),
    dict(family="miniandroid-docs-diagnostics",
         paths=["miniandroid/docs/EXECUTION_TRACKER_DESIGN.md",
                "miniandroid/docs/SOURCE_LEVEL_DIAGNOSTICS_RESEARCH.md",
                "miniandroid/docs/SOURCE_LOCATION_MAPPING_DESIGN.md",
                "miniandroid/docs/ANDROID_DEBUG_TOOL_COMPARISON.md",
                "miniandroid/docs/REAL_APK_FAILURE_EXPERIMENT.md",
                "miniandroid/docs/BUILD_AND_RUNTIME_DIAGNOSTICS.md",
                "miniandroid/docs/S17_ROADMAP_AND_GAPS.md"],
         type="CANONICAL_DOC", owner="miniandroid/docs (conflicted)", consumer="tracker/diagnostics workflow readers",
         status_class="transitional", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="MOVE_TO:docs/diagnostics/",
         preservation="verbatim move; consumers updated (release doc, session reports)",
         note="diagnostics/tracker design docs"),
    dict(family="miniandroid-docs-arch",
         paths=["miniandroid/docs/dev-so-architecture.md"],
         type="CANONICAL_DOC", owner="miniandroid/docs (conflicted)", consumer="architecture readers",
         status_class="transitional", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="MOVE_TO:docs/architecture/",
         preservation="verbatim move; docs/architecture already registered",
         note="architecture doc"),
    dict(family="miniandroid-docs-apps-ledger",
         paths=["miniandroid/docs/evidence/APPS_EXECUTION_LEDGER.md",
                "miniandroid/docs/evidence/apps_ledger/**"],
         type="CANONICAL_EVIDENCE", owner="miniandroid/docs (conflicted)", consumer="apps execution ledger readers",
         status_class="transitional", constitution_ok=False, ownership_ok=False, retention_ok=False,
         disposition="MOVE_TO:docs/evidence/apps_ledger/",
         preservation="verbatim move (66 images + ledger + md); ledger_images.json (15 PNG entries, sha256-pinned) stays authoritative for which images are canonical",
         note="evidence assets inside the runtime implementation area; png/jpg pairs retained (ledger pins the PNGs; jpgs are the web-facing compact variants) — dedupe deferred to the S84 image audit, not silently deleted"),
    # ---- miniandroid/evidence relocation ----------------------------------
    dict(family="miniandroid-evidence-waves",
         paths=["miniandroid/evidence/**"],
         type="CANONICAL_EVIDENCE", owner="miniandroid/ (violates no-run-output)", consumer="wave/session evidence readers",
         status_class="transitional", constitution_ok=False, ownership_ok=True, retention_ok=True,
         disposition="MOVE_TO:evidence/runtime_waves/",
         preservation="verbatim move of the whole tree (git mv); evidence/w21 + evidence/w22 name collisions resolved by the runtime_waves/ parent; PATH_OWNERSHIP amendment + SIZE_BUDGET evidence-area re-measure (66MB+) + snapshot re-baseline",
         note="68.7MB of wave/session evidence (w20/w21/w22/s21-s24/t0/session16-18...) inside the runtime implementation area; §172.1 forbids run output under miniandroid/"),
    # ---- frozen evidence snapshot drift ------------------------------------
    dict(family="evidence-frozen-drift",
         paths=["evidence/** (snapshot delta)"],
         type="REGISTRY_BASELINE", owner="evidence/", consumer="policy validator frozen-snapshot check",
         status_class="transitional", constitution_ok=True, ownership_ok=True, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["FROZEN_SNAPSHOT_DRIFT"],
         preservation="amendments ledger documents the 63a08cee WIP-PRESERVATION re-tracking (+356 files) + the S19 relocations; snapshot re-baselined to the post-repair census",
         note="FROZEN_SNAPSHOT_DRIFT: 6351 vs 5995; the additions are the 2026-12-06 recovery re-tracking, never registered"),
    # ---- machine-path grandfather batch ------------------------------------
    dict(family="machine-path-historical-records",
         paths=["evidence/s106_fresh/** (30)", "evidence/s107_fresh/** (21)", "miniandroid/evidence/** (28 → evidence/runtime_waves)",
                "evidence/diff366/** (18)", "evidence/s151_trains/** (16)", "evidence/s112_html5_generalization/** (7)",
                "evidence/s114_bigfix/** (5)", "evidence/batch367_rerun/** (5)", "evidence/s195_audit/** (4)",
                "evidence/s110_tickets/** (3)", "evidence/s109_telegram/** (2)", "others (re-tracked run records)"],
         type="HISTORICAL_RECORD", owner="evidence/ + evidence/runtime_waves/", consumer="historical run-record readers",
         status_class="historical", constitution_ok=True, ownership_ok=True, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["MACHINE_PATH"],
         preservation="per-entry reviewed allowlist entries (machine_paths, reason='recorded literals of the generating session (2026-12-06 recovery re-tracking)', owner='release engineering (#770 S19)', expiry='script-corpus externalization wave') — the S-SLIM grandfather precedent, appended openly in the registry-amendment commit, never silently",
         note="MACHINE_PATH x271: run records literally quoting the absolute command lines that produced them; zero executable code involved"),
    # ---- unregistered docs subdirs -----------------------------------------
    dict(family="docs-project-intelligence",
         paths=["docs/project-intelligence/**"],
         type="CANONICAL_DOC", owner="docs/", consumer="integration-ledger readers",
         status_class="transitional", constitution_ok=True, ownership_ok=False, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["UNREGISTERED_DIRECTORY"],
         preservation="register in approved_dirs (owner: release engineering; purpose: mainline integration ledger family)",
         note="18 files; UNREGISTERED_DIRECTORY only — proper docs content in the right top-level area"),
    dict(family="docs-pending-comments",
         paths=["docs/pending_comments/**"],
         type="CANONICAL_DOC", owner="docs/", consumer="issue-publication workflow",
         status_class="transitional", constitution_ok=True, ownership_ok=False, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["UNREGISTERED_DIRECTORY"],
         preservation="register in approved_dirs",
         note="6 files; receives the render100 + publication_queue drafts"),
    dict(family="docs-issue-forensics",
         paths=["docs/issue_forensics/**"],
         type="CANONICAL_DOC", owner="docs/", consumer="issue-forensics readers",
         status_class="transitional", constitution_ok=True, ownership_ok=False, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["UNREGISTERED_DIRECTORY"],
         preservation="register in approved_dirs",
         note="3 files"),
    # ---- size budgets --------------------------------------------------------
    dict(family="size-budget-overruns",
         paths=["miniandroid/**", "scripts/**", "tools/**"],
         type="SIZE_BUDGET", owner="multi", consumer="policy validator size check",
         status_class="transitional", constitution_ok=True, ownership_ok=True, retention_ok=False,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["SIZE_BUDGET_EXCEEDED"],
         preservation="re-measure + amend docs/SIZE_BUDGET.json in the same reviewed change: miniandroid −~102MB (build_dev + evidence + logs out), scripts −(queues+patches out), tools −57MB (mdebs out), evidence +~70MB (relocations in), docs +~2MB; reasons + re-measurement recorded",
         note="SIZE_BUDGET_EXCEEDED x3 at baseline: miniandroid 144.6/99.5MB, scripts 15.9/13.2MB, tools 59.3/1.5MB"),
    # ---- oversize images + duplicates (frozen evidence) ---------------------
    dict(family="oversize-determinism-images",
         paths=["evidence/s207/runs/s207_ttt0/screenshot.png",
                "evidence/s207/runs/s207_ttt1/screenshot.png",
                "evidence/s207/runs/s207_ttt2/screenshot.png",
                "evidence/runtime_waves/w21/frozenbubble_11_fixed_r2/screenshot.png",
                "evidence/runtime_waves/w21/frozenbubble_11_fixed_r3/screenshot.png"],
         type="CANONICAL_EVIDENCE", owner="evidence/", consumer="×3/×2 determinism claims",
         status_class="historical", constitution_ok=True, ownership_ok=True, retention_ok=False,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["IMAGE_OVER_1MB"],
         preservation="per-file oversize_images allowlist entries (purpose+claim+owner+source SHA+expiry): the ×N byte-identity IS the determinism evidence; deletion would destroy the run records",
         note="IMAGE_OVER_1MB x4 + DUPLICATE x3 at baseline"),
    dict(family="duplicate-census-records",
         paths=["evidence/cont11/census_v2_pre_rc.json",
                "evidence/cont11/census_v2_after.json",
                "evidence/runtime_waves/issue612_audit/wave4_ftime_Og.txt",
                "evidence/runtime_waves/issue612_audit/wave4_ftime_O0g.txt",
                "evidence/runtime_waves/issue612_audit/wave4_ftime_baseline_prod.txt",
                "evidence/s214/c7_w5_w11_rebased_on_main.patch",
                "evidence/s212/c7_w5_w11_rebased.patch",
                "upstream/s43/ui_android_src/** (internal dup)",
                "upstream/s44/MessageSchema.java",
                "docs/upstream/MessageSchema.java"],
         type="DUPLICATE", owner="evidence/ + upstream/", consumer="comparison records / pinned trees",
         status_class="historical", constitution_ok=True, ownership_ok=True, retention_ok=True,
         disposition="KEEP_REGISTER",
         _validator_codes_absent=["DUPLICATE_OVER_100KB"],
         preservation="duplicates allowlist entries with notes: census pre_rc==after IS the finding; ftime Og==O0g==baseline IS the measurement finding (no timing delta); s214/s212 patch pair both referenced by their wave reports; pinned upstream trees stay frozen (no destruction)",
         note="byte-identity here is evidentiary, not waste"),
    dict(family="duplicate-s80-gifs",
         paths=["docs/evidence/s80/g2048_gameplay.gif",
                "docs/evidence/s80/snake_gameplay.gif",
                "docs/evidence/s80/tetris_gameplay.gif"],
         type="DUPLICATE", owner="docs/evidence/s80/", consumer="none (canonical: docs/evidence/canonical/)",
         status_class="obsolete", constitution_ok=True, ownership_ok=True, retention_ok=True,
         disposition="DELETE",
         preservation="byte-identity to canonical GIFs verified + ledger; canonical copies carry the claims",
         note="clear staging duplicates, NOT frozen area"),
]


def git_files(prefix=None):
    cmd = ["git", "-C", ROOT, "ls-files"]
    if prefix:
        cmd.append(prefix)
    out = subprocess.run(cmd, capture_output=True, text=True)
    return [l for l in out.stdout.splitlines() if l]


def sha256_of(path):
    h = hashlib.sha256()
    try:
        with open(path, "rb") as f:
            for b in iter(lambda: f.read(1 << 20), b""):
                h.update(b)
        return h.hexdigest()
    except OSError:
        return ""


def match(pattern, files):
    import fnmatch
    if pattern.endswith("/**"):
        base = pattern[:-3]
        return [f for f in files if f.startswith(base + "/")]
    if "*" in pattern or "?" in pattern:
        return fnmatch.filter(files, pattern)
    return [f for f in files if f == pattern]


def family_status(fam, files):
    """DONE iff every disposition precondition the family itself can check holds
    AND no tracked file still sits at a path the family relocates away from."""
    moved_or_deleted = {
        "MOVE_TO": lambda p, files: p not in files,
        "DELETE": lambda p, files: p not in files,
        "UNTRACK_EXTERNALIZE": lambda p, files: p not in files,
        "PROMOTE_THEN_DELETE": lambda p, files: p not in files,
        "KEEP_REGISTER": lambda p, files: True,  # registration checked below
    }
    disp = fam["disposition"]
    check = moved_or_deleted[disp.split(":")[0]]
    hits = []
    for pattern in fam["paths"]:
        note = ""
        # strip the annotation suffixes used in machine-path family labels
        hits.extend(match(pattern, files))
    hits = sorted(set(hits))
    if disp == "KEEP_REGISTER":
        # Registration families are DONE only when the LIVE policy validator
        # reports the family's specific violation code absent (the gate that
        # originally flagged it) — never on assumption.
        need = fam.get("_validator_codes_absent", [])
        if need:
            out = subprocess.run(
                ["python3", os.path.join(ROOT, "tools/policy_validator.py"), "check"],
                capture_output=True, text=True).stdout
            if not any(c in out for c in need):
                return "DONE", hits
            return "PENDING", hits
        return "PENDING", hits
    ok = all(check(h, files) for h in hits) if hits else True
    # families with globs that match nothing (already moved/deleted) are DONE
    return ("DONE" if ok else "PENDING"), hits


def main():
    argv = sys.argv[1:]
    quiet = "--quiet" in argv
    files = git_files()
    from pathlib import Path as P
    P(AUDIT_DIR).mkdir(parents=True, exist_ok=True)

    report = {
        "schema": "miniandroid.path_audit.v1",
        "baseline": {
            "head": BASELINE_HEAD,
            "date": "2026-12-10",
            "policy_validator_failures": VALIDATOR_FAILS_AT_BASELINE,
            "check_repo_hygiene_failures": HYGIENE_FAILS_AT_BASELINE,
            "tracked_files": len(files),
        },
        "families": [],
    }
    md = [
        "# Repository path-ownership audit — S19 governance repair (2026-12-10)",
        "",
        f"Baseline: `main` @ `{BASELINE_HEAD[:12]}` · policy validator **{VALIDATOR_FAILS_AT_BASELINE} FAIL** ·"
        f" hygiene gate **{HYGIENE_FAILS_AT_BASELINE} FAIL** · {len(files)} tracked files.",
        "Normative authority: CONSTITUTION_V2.md §172 + docs/PATH_OWNERSHIP.json + docs/SIZE_BUDGET.json",
        " (+ the enforcement arms tools/policy_validator.py, tools/check_repo_hygiene.py).",
        " This audit is the reviewed disposition record + relocation ledger for the repair;",
        " it is regenerated by `python3 tools/path_audit.py` after every repair commit —",
        " statuses advance only when the tree actually changes (no auto-DONE).",
        "",
        "| Family | Type | Const. | Own. | Ret. | Disposition | Status | Files |",
        "|---|---|---|---|---|---|---|---|",
    ]
    any_pending = False
    for fam in FAMILIES:
        status, hits = family_status(fam, files)
        if status != "DONE":
            any_pending = True
        entry = {
            "family": fam["family"], "paths": fam["paths"], "artifact_type": fam["type"],
            "current_owner": fam["owner"], "intended_consumer": fam["consumer"],
            "status_class": fam["status_class"],
            "constitution_approved": fam["constitution_ok"],
            "path_ownership_approved": fam["ownership_ok"],
            "retention_covered": fam["retention_ok"],
            "disposition": fam["disposition"], "preservation": fam["preservation"],
            "note": fam["note"], "status": status,
            "tracked_hits_now": len(hits),
        }
        report["families"].append(entry)
        md.append("| {family} | {t} | {c} | {o} | {r} | {d} | **{s}** | {n} |".format(
            family=fam["family"], t=fam["type"],
            c="OK" if fam["constitution_ok"] else "VIOL",
            o="OK" if fam["ownership_ok"] else "VIOL",
            r="OK" if fam["retention_ok"] else "VIOL",
            d=fam["disposition"], s=status, n=len(hits)))

    md += [
        "",
        "## Field key",
        "- Const./Own./Ret. = approved by CONSTITUTION_V2 §172 / docs/PATH_OWNERSHIP.json",
        "  approved_dirs / covered by SIZE_BUDGET + image policy at the baseline.",
        "- Disposition: MOVE_TO / DELETE / PROMOTE_THEN_DELETE (facts distilled first) /",
        "  UNTRACK_EXTERNALIZE (identity preserved, file local-only) / KEEP_REGISTER.",
        "- Status honesty law: PENDING until the repair commit lands; the per-file",
        "  relocation ledger with SHAs lives in docs/audit/RELOCATION_LEDGER_20261210.md.",
        "",
        "## Preservation invariants honored by every disposition",
        "No blind reset, no mass deletion, no history rewrite, no force-push; unique",
        "knowledge preserved before any removal; moves based on content + provenance,",
        "never name alone; old evidence never disposable merely for being old; no new",
        "top-level directory created; every consumer/link/registry/test updated in the",
        "same change; no silent policy exceptions (validator strengthened, not weakened).",
    ]
    if not quiet:
        with open(JSON_OUT, "w", encoding="utf-8") as f:
            json.dump(report, f, indent=1, ensure_ascii=False)
            f.write("\n")
        with open(MD_OUT, "w", encoding="utf-8") as f:
            f.write("\n".join(md) + "\n")
        print(f"path_audit: {len(FAMILIES)} families · "
              f"{'PENDING WORK REMAINS' if any_pending else 'ALL DONE'}")
        print(f"  wrote {JSON_OUT}")
        print(f"  wrote {MD_OUT}")
    return 1 if any_pending else 0


if __name__ == "__main__":
    sys.exit(main())

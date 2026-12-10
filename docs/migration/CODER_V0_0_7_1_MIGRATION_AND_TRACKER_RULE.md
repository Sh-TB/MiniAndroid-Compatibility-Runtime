# v0.0.7.1 CODER MIGRATION, DEBUGGING & TRACKER RULE

**Status: PUBLIC, MANDATORY PROJECT RULE**  
**Effective baseline:** `main` at release tag `v0.0.7.1` (BANTAM), or the newer canonical `main` tip when explicitly advanced.  
**Applies to:** every main coder, helper coder, returning coder, new coder, and every active workstream.

> **Stop starting new implementation work on an old baseline. First preserve it, migrate it, reconcile it, and prove the result.** The v0.0.7.1 release is not just a newer binary: it provides a substantially improved diagnostic and evidence workflow. Moving to it should make failures easier to localize and reduce repeated blind investigation.

## 1. Mandatory first action: identify and migrate your baseline

Before changing code, read these documents in order:

1. This rule.
2. [CODER_MIGRATION_PROTOCOL.md](CODER_MIGRATION_PROTOCOL.md) — the authoritative no-loss migration procedure.
3. [MIGRATION_REGISTRY.md](MIGRATION_REGISTRY.md) — check your coder/workstream row.
4. [S18M_ALL_CODER_HANDOFF.md](S18M_ALL_CODER_HANDOFF.md) — current architecture, invariants, tests, and backlog.
5. [RELEASE_v0.0.7.1.md](RELEASE_v0.0.7.1.md) — release capabilities, evidence, and limitations.
6. [EXECUTION_TRACKER_DESIGN.md](EXECUTION_TRACKER_DESIGN.md) and [ANDROID_DEBUG_TOOL_COMPARISON.md](ANDROID_DEBUG_TOOL_COMPARISON.md) — diagnostic workflow.

Then, on your original Issue, report:
- your identity, branch, old base commit, current HEAD, and worktree status;
- every unique commit, patch, uncommitted change, unfinished task, and existing evidence;
- what is already included in v0.0.7.1, safe to port, requires adaptation, conflicts, is superseded, or remains unverified;
- the exact new base commit and the build/tests you ran after migration.

**Never discard the old branch or its unique work. Never blind-reset. Never open a duplicate Issue to avoid updating the original.** Preserve patches, bundles, logs, screenshots, APK identities, and unfinished work before switching. Follow the classification and acceptance rules in the migration protocol. A fetch, pull, or branch rename alone does not count as migration.

## 2. What improves when you move to v0.0.7.1

### A. Better failure localization and debugging

The release adds a structured execution-failure trace and a source-level diagnostic workflow. Instead of reporting only that an app crashed or stopped, the workflow can correlate:
- exception class and message;
- defining class, method, descriptor, DEX program counter (PC), and handler outcome;
- a bounded call-stack snapshot and DEX identity;
- the failing instruction window and source-line context where debug information exists;
- the last successful operation and first confirmed failure;
- resource request/resolve/read/decode/consumer stages through Resource Trace v2.

The external-tool pipeline discovers and validates existing tools (JADX, baksmali, Androguard, and where needed Apktool/R8 Retrace); it does not embed a second decompiler or disassembler into the runtime. Its reports label evidence as EXACT, RECONSTRUCTED, APPROXIMATE, or UNAVAILABLE instead of pretending every mapping is exact.

**Why this matters:** a coder can start from a concrete failure boundary and a reproducible instruction/source window, rather than spending hours guessing which framework method, resource, callback, or earlier operation caused the visible symptom. Normal-mode failure tracing was measured at +0.18% in the recorded campaign (within measurement noise); deep per-instruction tracing remains opt-in.

### B. Better visibility into APK loading failures

The diagnostic direction now distinguishes the loading pipeline from application execution. The Release 2 tracker/report workflow brings loading-stage evidence into the same readable failure report, including APK-open and DEX-parse stage information alongside class/method execution failures, resource RCA, external analysis, and source context.

This helps answer a crucial question early: **did the APK fail to open/parse/load, or did it load and then fail while executing application code?** It also makes the first failing stage and available evidence more explicit. It does not mean every loader edge case is fixed or every failure is automatically resolved; the report is a better locator and evidence organizer, not a compatibility guarantee.

### C. A stronger tracker that can turn investigations into fixes

The tracker is intended to become the shared, continuously improving map of real compatibility gaps—not a pile of vague crash reports. Every coder can help improve it by:
- adding a precise first-failure record to the existing Issue;
- attaching the unified failure report, relevant JSONL traces, view-tree/API/resource traces, and a minimal reproduction;
- recording APK package/version and SHA-256, runtime commit/binary identity, exact command, environment, and exit status;
- separating runtime defects from app-owned exceptions, missing optional tools, unsupported ABI, and environment limitations;
- linking the relevant framework/AOSP contract and a focused regression law;
- recording before/after signatures and re-running the affected pinned-app regression checks;
- updating the original Issue and tracker row as evidence changes.

Use the existing master tracker **[#770](https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/770)** and the original issue for the affected app or subsystem. Read before writing. Update existing records; do not create duplicates. A good tracker entry identifies the first failing stage, first confirmed failure, last successful step, evidence quality, owner, next action, and acceptance test.

**Expected benefit:** shorter investigations, fewer repeated experiments, more accurate root causes, and fixes that improve the shared runtime rather than accumulating app-specific workarounds. No fixed time saving is promised; measure it by comparing time-to-first-root-cause and time-to-verified-fix on real issues.

## 3. Required operating loop for every coder

1. **Orient:** read the six documents above and inspect your row in the migration registry.
2. **Preserve:** checkpoint uncommitted changes, unique commits, patches, evidence, and unfinished work.
3. **Reconcile:** compare old work against the canonical baseline at file/content level; classify every item.
4. **Build and validate:** compile the relevant target, run focused laws, and run the affected real-APK regression matrix where relevant.
5. **Diagnose:** use the structured failure report and traces; do not guess from a screenshot or final exception alone.
6. **Fix the shared cause:** prefer generic framework/runtime laws over package-name checks or app-specific hacks.
7. **Prove:** add a focused regression test, capture before/after evidence, and state exactly what was and was not tested.
8. **Record:** update the original Issue, #770 where appropriate, and your migration-registry row.
9. **Continue:** inspect the remaining backlog and adjacent failure signatures; do not declare a domain complete after fixing only one symptom.

## 3b. The 10% shared-tracker contribution law (mandatory)

Every active coder reserves **approximately 10% of their engineering capacity**
for improving the shared tracker and the diagnostic/evidence workflow. This is
not optional and never a reason to drop the assigned implementation task — the
other ~90% continues the assigned runtime/compatibility/test/research work.

Valid 10% contributions (recorded, never assumed):

- add a missing diagnostic field or improve a failure-stage classifier;
- add a tracker validation rule or improve a report generator;
- link a proven root cause to the existing Issue + `canonical/tracker_records.json`;
- add a reproducible regression command or improve evidence-quality labels;
- reduce duplicate investigations or improve a tracker query/dashboard;
- document a verified diagnostic workflow.

**Recording law:** a contribution is real only when it lands somewhere
checkable — a `tracker_contribution{by, what, evidence}` entry on the tracker
record (`tools/tracker_validator.py` enforces the field), a registry row, or a
committed tool/test. Merely reading the tracker does not count. Each record in
`canonical/tracker_records.json` carries its contribution trail; validate
with `python3 tools/tracker_validator.py` (law test:
`tests/tracker_validator_law_test.py`, 12 cases).

## 4. Evidence and status vocabulary — mandatory

Use these labels precisely:
- `IMPLEMENTED`: code or diagnostic capability exists.
- `TESTED`: the named command/test was actually run and passed; include its result.
- `OBSERVED`: directly seen in a run or artifact, without claiming full acceptance.
- `PARTIAL`: some behavior works; name the remaining gap.
- `BLOCKED`: a concrete blocker prevents the next step; identify it and the required action.
- `PENDING`: not yet performed or not yet proven.

Never convert IMPLEMENTED into TESTED by wording. Never call an app fully compatible because it launches or renders one frame. Preserve honest distinctions between runtime failure, app-owned throw, unsupported ABI, unavailable tool, and environment limitation.

## 5. Release boundaries and platform guardrails

- Supported release target: **Linux x86 / x86_64, CPU-first, software rendering; no GPU requirement.**
- **ARM is not supported or validated by v0.0.7.1.** Do not add ARM to the supported matrix or use ARM execution as compatibility proof.
- Windows x86_64 remains blocked in this release.
- The full `make test-all` gate was not run for v0.0.7.1 because of the documented disk constraint; run the focused gates and relevant app regressions, and state this limitation.
- The four pinned app faces are not all full successes: Mancala is playable; CPU Stats is tested with the documented modeled-data environment (usage% remains pending); AnotherMonitor remains partial and improving; DroidTop remains partial/stable. Do not overstate them.

## 6. Migration acknowledgement template

Post this on your **existing coder/workstream Issue**:

```text
BASELINE ACKNOWLEDGEMENT — v0.0.7.1 BANTAM

Coder/workstream:
Original Issue:
Old branch / base / HEAD:
Worktree status:
Preservation checkpoint (bundle / patches / evidence):
Canonical new base commit:
Unique work classified (ALREADY INCLUDED / SAFE TO PORT / REQUIRES ADAPTATION / CONFLICTS / SUPERSEDED / NEEDS INVESTIGATION):
Changes ported or intentionally left behind:
Build command + result:
Focused tests + results:
Affected real-APK regressions + results:
Tracker/report evidence attached:
Remaining work and next action:
Migration status: PENDING / PARTIAL / MIGRATED
```

A coder may report **MIGRATED** only when the migration protocol's full acceptance checklist is satisfied and the original Issue plus registry row are updated.

---

**The project-wide rule is simple: preserve first, migrate to the canonical release baseline, diagnose from evidence, fix shared causes, test, and update the original tracker.** This is how we stop paying for the same investigation many times.

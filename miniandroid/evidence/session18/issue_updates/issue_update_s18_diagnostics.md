# READY-TO-POST UPDATE — the master diagnostics tracker (S18 Release 2)

**Status: BLOCKED (posting)** — no GitHub write credential in this
sandbox (unchanged since S16-F/S17; see
`evidence/session18/S18_RELEASE_REPORT.md` §9). Post this body as a
comment on the EXISTING master/diagnostics tracker — do NOT open a
duplicate Issue (the campaign's no-duplicate law). Then read the comment
back and record the URL in the release report.

---

**Status: S18 RELEASE 2 DELIVERED — the unified failure report + the
remaining tracker integration (evidence in
`miniandroid/evidence/session18/`)**

**IMPLEMENTED + TESTED (branch `s18`, off s17 @ `c71a3e39`; all
artifacts local — recovery bundle in
`evidence/session18/recovery/`):**

- **R2-1 Loading-stage failures joined the one JSONL**: an APK-open /
  DEX-parse / boot-stage failure now emits a `LOAD_STAGE_FAIL` row in
  the SAME schema (stage in `origin_tag`, verbatim set_error detail, no
  fabricated Java identity, the DEX artifact in `dex_path` only when
  DEX-shaped). Verified live with a mis-pathed APK run.
- **R2-2 THE UNIFIED FAILURE REPORT**
  (`tools/extdiag/unified_failure_report.py`): one document correlating
  loading failures, DEX execution events (class/method/PC/call chain/
  defining DEX), the source-level correlation (smali window + .line
  claim + jadx context), the resource-request RCA
  (scripts/resource_rca.py reused verbatim — not reimplemented), the
  resid→resource-name join, crash forensics with DEX and NATIVE families
  explicitly kept separate, and the external-tool inventory with
  actionable missing-tool guidance. Missing trace/APK/tool degrades ONE
  section honestly; the report never crashes.
- **R2-3 StackFrame.source_file populated** from the DEX-declared
  ClassInfo (raw — the R8 "SourceFile" placeholder flows as-declared and
  the workflow owns the downgrade). 98/98 frames non-empty across the
  4-APK matrix (S17 evidence: the field was empty on every frame).
- **R2-4 Multidex DEX identity on every event** (`per_dex_names_` +
  `defining_dex_name_for`): live-verified on a 2-DEX fixture (a real
  app's DEX relocated to classes2.dex — every event answers
  classes2.dex; the 4 single-DEX pinned apps answer classes.dex with no
  shift). Honest `dex_slot_N` label for unnamed runtime-injected slots.
- **R2-5 Source-location matrix across ALL FOUR pinned APKs**:
  AnotherMonitor line 253 **[EXACT]** + ActivityMain.java **[EXACT]**;
  DroidTop **UNAVAILABLE/UNAVAILABLE** (R8 placeholder law — nothing
  fabricated); Mancala line 52 **[APPROXIMATE]** (PC between line
  entries) + r8-map-id file [EXACT]; CPU Stats line 33 **[EXACT]** +
  file UNAVAILABLE. All four accuracy levels exercised.
- **R2-6 resid→name join through androguard's ARSC parser**
  (probe-validated, installed): on the S16 gate2 adaptive-icon evidence,
  `0x7f060000 → @io.github.xtratter.droidtop:mipmap/ic_launcher
  [EXACT]`. apktool still MISSING — every report carries its install
  guidance; never a blocker.
- **F-1 fixed (the S17-recorded hygiene item)**: the `--trace-live`
  placeholder ("1") output binding — `rebind_placeholder` on
  GfxProvenance + FileIoTrace + ResourceTrace (the whole defect family;
  operator-supplied real paths always win). No stray file named `1`;
  all artifacts land in the run directory.

**FOCUSED TESTS (only what changed — no repeated regression campaign):**
`tests/s18_tracker_release2_laws_test.cpp` **18/18** (NEW: stage-event
schema + ring laws, defining-DEX laws, rebind laws) +
`s16f_resource_trace_reliability_test.cpp` re-run **15/15** (the edited
header's reliability laws unchanged) + the live mis-pathed/2-DEX/4-APK
runs above. The 4-APK matrix reproduced the S17 event signatures
exactly (8/5/6/15 events, same failing classes/methods/PCs) — the direct
no-regression check for the changed instrument path.

**BUILD:** full clean rebuild rc=0 (398 s, the historical band); no-op
build 1072 ms (historical ~1.04 s preserved); the incremental law
verified (the S18 header changes recompiled exactly the 20 dependent
TUs). No build-system file modified.

**KNOWN FOLLOW-UPS (non-blocking, recorded):** S18-FU1 the dormant
DALVIK_SPLIT=0 monolith mirror no longer compiles (1010 pre-existing
errors, identical count before/after S18 — drift predates this release;
the default split build is unaffected); S18-FU2 a real ≥2-DEX corpus APK
for the natural multidex face (mechanism proven on the synthetic
fixture).

**EVIDENCE_STATUS:** all artifacts in branch `s18` +
`evidence/session18/recovery/s18-recovery.bundle` (publication BLOCKED on
credentials, NOT engineering — same as S16-F/S17).

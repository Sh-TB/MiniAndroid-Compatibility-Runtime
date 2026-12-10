# S18 RELEASE REPORT — Final Release Preparation

Date: 2026-12-10 · Session: S18 (Tracker Release 2 + release candidate).
Starting point: verified S17 Release 1 (branch `s17` @ `c71a3e39`, clean
tree, all S17 evidence intact and reused — no re-validation campaign).

## 1. Exact release branch and HEAD

- Branch: `s18` (off `s17` @ `c71a3e39`; `main` @ `698546ee` remains the
  remote base).
- Release head: **`3be27485`** — the S18 Release 2 commit (what the
  recovery bundle carries).
- Current branch head: **`5a1c6133`** — the recovery-package commit (an
  evidence-only delta: COMMIT_MAP + bundle + patches, no source changes).
- Remote publication: **BLOCKED (credential absence)** — same blocker
  class as S16-F/S17 (no GitHub token in this sandbox; anonymous reads
  verified working this session, writes impossible). Recovery bundle is
  self-contained and the restore procedure was VERIFIED this session
  from a fresh anonymous clone (§8).

## 2. Remaining Tracker work completed (Release 2)

All items from `docs/S17_ROADMAP_AND_GAPS.md` Release 2 scope, honest
labels per campaign law:

| item | status |
|---|---|
| R2-1 loading-stage failure rows (APK-open / DEX-parse / boot stages) in the SAME JSONL schema (`kind=LOAD_STAGE_FAIL`, stage in `origin_tag`, honest empty Java identity, DEX artifact in `dex_path` only when DEX-shaped) | IMPLEMENTED + TESTED |
| R2-2 unified failure report `tools/extdiag/unified_failure_report.py` — §1 loading, §2 DEX events, §3 source-level correlation, §4 resource RCA (scripts/resource_rca.py imported and reused VERBATIM), §5 resid→name, §6 crash forensics with DEX vs NATIVE families kept separate, §7 tool inventory + missing-tool guidance; every input module's accuracy vocabulary preserved verbatim | IMPLEMENTED + TESTED |
| R2-3 `StackFrame.source_file` populated at frame construction from the parser's `ClassInfo.source_file` (RAW — the R8 placeholder flows as-declared; the external workflow owns the downgrade) | IMPLEMENTED + TESTED (98/98 frames non-empty across the 4-APK matrix; S17 evidence had the field empty on every frame) |
| R2-4 per-method DEX identity: `per_dex_names_` slot-aligned with `per_dex_raw_data_`, `defining_dex_name_for()` on every failure event | IMPLEMENTED + TESTED (live 2-DEX fixture: app DEX relocated to classes2.dex → every event answers `classes2.dex`; 4-APK matrix: `classes.dex`, no shift; honest `dex_slot_N` label for unnamed C7-injected slots) |
| R2-5 source-location matrix across ALL FOUR pinned APKs | IMPLEMENTED + TESTED — AnotherMonitor: line 253 [EXACT], ActivityMain.java [EXACT]; DroidTop: UNAVAILABLE/UNAVAILABLE (R8 placeholder law, no fabrication); Mancala: line 52 [APPROXIMATE] (PC between line entries), file = r8-map-id… [EXACT]; CPU Stats: line 33 [EXACT], file UNAVAILABLE. All four accuracy levels exercised across the matrix |
| R2-6 resid → resource-name correlation via androguard's ARSCParser (installed + probe-validated; apktool still MISSING — reported with actionable install guidance, never a crash, never a blocker): `0x7f060000 → @io.github.xtratter.droidtop:mipmap/ic_launcher [EXACT]` on the S16 gate2 adaptive-icon evidence | IMPLEMENTED + TESTED |
| R2-7 Kotlin @Metadata surface | NOT TAKEN (optional item; no consumer in this release) |
| F-1 the S17-recorded hygiene defect: `--trace-live` placeholder paths | IMPLEMENTED + TESTED — `rebind_placeholder()` on GfxProvenance + FileIoTrace + ResourceTrace (the whole defect family); mis-pathed run leaves NO stray file named `1`; all artifacts land in the run directory; an operator-supplied real path always wins |

Architectural correction honored (unchanged): the runtime RECORDS, the
orchestrator INTERPRETS; no decompiler/disassembler/analyzer engine was
embedded; no parallel diagnostic subsystem was built (resource_rca.py,
dex_failure_context.py, ext_tools.py are all REUSED, not reimplemented);
native diagnostics stay separate from DEX diagnostics.

## 3. Previous Build improvements — PRESERVED

- No build-system files were modified this session (only sources under
  `src/`, `tools/extdiag/`, `tests/`, `docs/`, `evidence/`).
- Build Intelligence, G3 stamps, `scripts/build_explain.py`,
  `scripts/build_dashboard.py`, the source manifest, the tiered TU
  rules: untouched, verified present.
- Incremental law preserved: the S18 header changes recompiled exactly
  the 20 dependent TUs; `LIBS`-only semantics unchanged.
- `make check-source-parity`: unchanged behavior (all sources still
  classified).

## 4. Focused test results (ONLY what changed)

| test | result |
|---|---|
| `tests/s18_tracker_release2_laws_test.cpp` (NEW — S1/S2 stage-event schema + ring, D1 defining-DEX laws, F1 rebind laws) | **18/18 PASS** |
| `tests/s16f_resource_trace_reliability_test.cpp` re-run (header edited: rebind_placeholder added) | **15/15 PASS** (unchanged reliability laws) |
| Mis-pathed-APK live run (loading-stage row + no stray "1") | PASS — `LOAD_STAGE_FAIL` row in the run dir, schema-identical |
| 2-DEX fixture live run (multidex identity mechanism; real app DEX relocated to a secondary slot) | PASS — 8/8 events name `classes2.dex` |
| 4-APK unified-report matrix (R2-5 source locations + R2-2 end-to-end) | PASS — 4/4 apps correlated; EXACT/APPROXIMATE/UNAVAILABLE all exercised honestly |
| Unified report degradation paths: no APK, no exec trace, no resource trace, missing tools (apktool/retrace) | PASS — every section degrades to an honest note or actionable guidance; the report never crashes |
| s16f gate2 evidence re-correlation with the correct DroidTop APK | PASS — resid resolves to the real `mipmap/ic_launcher` |

Unchanged previously-validated features: existing evidence reused per
the campaign law (S17 Release 1 measurements, the 76-test battery
expectation of 72/76 with the four known #769 signatures, the Build
Evolution campaign numbers). No regression battery re-run — nothing
outside the changed components was touched, and the 4-APK matrix runs
reproduced the S17 event signatures exactly (8/5/6/15 events, same
failing classes/methods/PCs), which is the direct regression check for
the changed instrument path.

## 5. Final production build result

- Full clean rebuild (`make clean && make -j2 all`): **rc=0, wall 398s,
  zero errors** — within the historical full-build band (~397.9s, the
  S17 record) with all S18 changes in tree.
- No-op build check immediately after: **rc=0, 1072 ms** — the ~1.04s
  historical no-op behavior preserved.

## 6. Runtime smoke test (one representative run)

`./build/miniandroid run -o <out> org.anothermonitor_10.apk` on the
freshly built production binary: **PARTIAL SUCCESS (rc=1 — the known
#769-family face of this app on this runtime), 2 frames rendered,
screenshot.png 1080x1920 with 2,068,101/2,073,600 non-white pixels
(99.8% painted, 4 unique colors)**, the app's own permission-toast
layout visible — the full load→DEX→render→capture pipeline works
end-to-end on the release binary.

## 7. Known minor follow-ups (non-blocking, recorded)

- **S18-FU1 dormant-mirror drift** (pre-existing, verified on both the
  s17 head and the s18 tree: 1010 identical compile errors): the
  DALVIK_SPLIT=0 monolith fallback `dalvik_engine.cpp` no longer
  compiles; the default split build is unaffected. S18's mirror edits
  introduce zero new errors (identical error count before/after). Fix
  = regenerate or retire the monolith — next update.
- **S18-FU2 real-multidex live evidence**: no ≥2-DEX APK exists in the
  current corpus; the 2-DEX fixture is synthetic (a real app's DEX
  relocated to a secondary slot). The identity mechanism is proven;
  the natural face awaits a multidex corpus APK.
- apktool + retrace remain MISSING (guidance emitted in every report);
  their capabilities degrade honestly and are not needed for this
  release's delivered correlations.

## 8. Recovery bundle and SHA-256

- `evidence/session18/recovery/s18-recovery.bundle` — full `s18`
  branch, prerequisite `origin/main` @ `698546ee` (anonymous reads
  verified reachable).
- `evidence/session18/recovery/patches/s18/0001-*.patch` —
  `git format-patch origin/main..s18`, the belt-and-braces copy.
- `evidence/session18/recovery/COMMIT_MAP.txt` — the exact HEAD, the
  commit list, the verified restore procedure, and the bundle SHA-256.

## 9. Publication status

**BLOCKED on GitHub credentials (owner action), NOT on engineering.**
The release candidate is complete locally. The owner's unblocking
steps (same as S17): provision a PAT (repo + issues:write), push
`git push origin s18:s18`, then post the prepared Issue updates
(§: `evidence/session18/issue_updates/`) as comments on the EXISTING
master/diagnostics tracker — no duplicate Issues.

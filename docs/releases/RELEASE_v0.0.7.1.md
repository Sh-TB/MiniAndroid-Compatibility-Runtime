# RELEASE v0.0.7.1 — BANTAM 🐥

**Date:** 2026-12-10 · **Tag:** `v0.0.7.1` · **Codename:** BANTAM 🐥
**Parent release:** v0.0.6.2 (2026-11-13) · **Baseline merged:** `origin/main`
advanced (fast-forward only) from `698546ee` to the Session 18 campaign tip
(`a38cc40e`, 30 commits, zero divergence, zero force, zero history rewrite).

**Supported platform: Linux x86 / x86_64, CPU-first execution, software
rendering. No GPU requirement.**

> **ARM SUPPORT: NOT SUPPORTED / NOT VALIDATED IN v0.0.7.1.**
> ARM is out of scope for this release. See §H for the exact inventory of
> ARM-adjacent content in the tree and why none of it constitutes support.

This document is the permanent, evidence-backed account of everything that
changed since v0.0.6.2. Every claim carries its evidence location. The status
vocabulary is the project standard: IMPLEMENTED / TESTED / OBSERVED / PARTIAL /
BLOCKED / PENDING — implementation and validation are SEPARATE claims.

---

## Release highlights — what developers gain in BANTAM

v0.0.7.1 is a substantial step forward not only in runtime behavior, but also in the ability to **understand why an APK fails and turn that failure into a reusable fix**.

### A more actionable debugger

The structured execution-failure trace records the exception family, message, class, method, descriptor, DEX PC, handler outcome, DEX path, and a bounded call-stack snapshot. The external diagnostic workflow then correlates the failure with PC-anchored smali, available DEX debug-line/source information, and readable decompiled context. Resource Trace v2 follows resource identity through request, resolution, file read, decode, and consumer stages. Reports distinguish EXACT, RECONSTRUCTED, APPROXIMATE, and UNAVAILABLE evidence.

This means a coder can often move from “the app crashed” to a concrete method/instruction and first confirmed failure, with the preceding successful operation and resource path visible. It reduces blind searching; it does not guarantee that every failure has source symbols or that every root cause is automatically fixed. Normal-mode failure tracing was measured at +0.18% in the recorded campaign (within noise); deep per-instruction tracing remains opt-in.

### Clearer APK loading vs. execution failures

The Release 2 tracker workflow brings APK-open and DEX-parse stage information into the unified failure-reporting path alongside class/method exceptions, resource RCA, external analysis, and source context. This helps separate an APK/DEX loading failure from an app that loaded successfully and later failed during execution. The report makes the earliest known failing stage and evidence availability easier to see; it is a diagnostic improvement, not a claim that all loader defects are solved.

### A tracker that can improve with every coder

The tracker is a shared engineering instrument. Every coder can help by updating the existing app/subsystem Issue with the unified report, JSONL traces, APK package/version/SHA-256, exact runtime commit and command, first failing stage, last successful step, and before/after evidence. Link a focused regression law and distinguish runtime defects from app-owned exceptions, unsupported ABI, missing tools, and environment limitations. Use the master tracker [#770](https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/770); read and update existing Issues instead of creating duplicates.

The goal is to replace repeated, multi-hour guesswork with faster, evidence-led root-cause isolation. Time savings must be measured on real work; no fixed reduction is claimed.

### Important release boundaries

- Supported: Linux x86/x86_64, CPU-first software rendering; no GPU required.
- ARM: not supported or validated in this release. Windows x86_64 remains blocked.
- `make test-all` was not run at this release because of the documented disk constraint; the focused gates and pinned app matrix are reported below.
- Mancala is tested playable; CPU Stats is tested with the documented modeled-data environment while usage% remains pending; AnotherMonitor and DroidTop remain partial. Launching or rendering a frame is not full compatibility.
- Every coder must migrate by the public [v0.0.7.1 migration and tracker rule](CODER_V0_0_7_1_MIGRATION_AND_TRACKER_RULE.md) before further work.

---

## A. Runtime architecture (since v0.0.6.2)

### A.1 Translation-unit organization (the reconstruction + decomposition line)

The dominant theme is **compile-fan-out reduction with byte-stable behavior**,
carried across three verified stages plus two issue-owned decompositions:

- **gfx_trace.h de-fan (S12 reconstruction, `97383a2c`)** — the trace header
  stopped being included by 16 translation units; the rebuild fan-out fell to
  5 TUs. Verified by byte-identical binary reproduction against the S12
  record (`d5ea88fc…`).
- **shadow_registry.h split + json.hpp order-only fix (S13 reconstruction,
  `80956d40`)** — 94/97 objects byte-identical to the S13 record; graph
  census EXACT (49/38/21); `shadow_registry.o` byte-exact.
- **G3 build-config fingerprint stamps + android_shadows.h decomposition
  (S14 reconstruction, `71ade772`)** — the DroidTop and Mancala render
  outputs byte-identical to the S15 AFTER evidence; no-op build 1.09 s.
- **#767 res_config resource-cluster fan-out (`00b44c8e`, IMPLEMENTED +
  TESTED)** — the largest remaining measured fan-out decomposed by the
  validated method: a new self-contained `res_value.h` value model, carrier
  surgery across seven framework headers, IWYU repoints per census.
  Measured result: `res_config.h` 35→22 TUs (−37%), `arsc_parser.h`
  33→19 (−42%), `res_id.h` 34→23 (−32%). Battery 72/76 (exactly the four
  known #769 signatures); DroidTop smoke byte-identical.
- **#768 shadow_view types-split (`c4778a3a`, INVESTIGATED — REFUTED, kept
  as the negative-result record)** — the split is blocked by genuine
  by-value dependencies (`layer_children_` embeds `ViewNode::CodeLayer`;
  inline `ViewNode::BgLayer` use). Implemented, measured, reverted; fresh
  census shows 20/25 consumers genuinely use ViewNode. Recommendation
  recorded: close as evidence-backed wontfix.

### A.2 Dalvik engine and bridge

- **The split-TU domain architecture is now the documented live path**: the
  bridge laws live in the live domain TUs
  (`src/dex/dalvik_bridge_domain_*.cpp`); the legacy monolith
  (`dalvik_engine.cpp`) is dormant and no longer compiles (S18-FU1,
  recorded). The **split-TU trap** (a law landed only in the dormant
  monolith never fires — KeyCharacterMap was strike 3, caught live in the
  app campaign wave 1) is now an architectural invariant in the all-coder
  handoff.
- **New generic bridge law families** (all keyed on framework class
  descriptors, zero app knowledge): KeyCharacterMap (`F-C4-712`, live-TU
  law), the TextView text-storage family (append/setText/getText with
  real `toString` on CharSequence objects), the Notification$Style fluent
  family (`F-3`: every public setter returns THIS), the PopupMenu family
  (`F-2`: ctor/getMenuInflater/getMenu/setOnMenuItemClickListener/show/
  dismiss, MeshShadow-backed menu), the PopupWindow family (`F-W3-POPUPWIN`),
  `ActivityManager.getProcessMemoryInfo` + `Debug$MemoryInfo` getters
  (`F-W3-PROCMEM`), the String.split whitespace-regex subset (`F-W3-SPLIT`),
  and the AOSP service bind-delivery timing split (`F-W3-SVCTIMING`).
- **Execution-side service timing**: `c7_run_bind` (one onBind per bring-up,
  same retained binder to every connection), `c7_deliver_conn` (null binder
  → no delivery), `flush_deferred_service_connections` (bounded 16-round
  FIFO flush at every looper-drain point) — matching the AOSP
  LoadedApk.ServiceDispatcher RunConnection post law.
- **Runner stage additions**: the repeatable `--ime-submit` stage (type +
  IME_ACTION_DONE → real DEX `onEditorAction` → drain → re-render → diff +
  `ime_submit.json` evidence), `--dump-view-tree` (the authoritative UI
  state artifact), `--dump-api-trace`, `--max-seconds`.

### A.3 Framework shadow implementations

- **The virtual device model** — one authority for modeled hardware state:
  `meminfo_law.h` (sysfs channel) and the NEW `src/storage/proc_model_law.h`
  (the /proc FILE channel, `F-W3-PROC`): `/proc/{stat,meminfo,loadavg,uptime}`
  resolve (env-gated `MINIANDROID_SYSFS_MODEL`, the virtual8 profile) to
  fresh deterministic per-tick snapshots. Both channels answer the same
  virtual8 device identity; everything else /proc stays DENIED (the honest
  face). CPU Stats binds real modeled per-core frequencies (300 MHz –
  2.0 GHz) through this model.
- **Data-root fresh-per-run** reset law, framework-res degrading table, and
  the ARSC-authoritative resource value path (strings/colors/dimens) —
  carried from the earlier line, now exercised live by all four pinned apps.

### A.4 Renderer and execution diagnostics

- **Deterministic software renderer, CPU-first, no GPU** — the release
  platform stance; frames are byte-reproducible per run (the repo's
  frame-manifest SHA law).
- **Execution failure trace** (`src/diagnostics/execution_failure_trace.h`):
  env-gated (`MINIANDROID_EXEC_TRACE`) JSONL at 4 exception sites in the
  live TUs — SYNTH_DEFERRED / SYNTH_DIRECT / ATHROW / PROPAGATE events with
  class, method, descriptor, DEX PC, exception + message, handler outcome,
  defining `dex_path`, 12-frame call stack. Bounded ring (2000 events,
  true-total counter), mutex-serialized, crash-tolerant idempotent flush,
  NORMAL-mode overhead measured +0.18% (noise). This is the event-count
  oracle behind every app-campaign number in §F.
- **Resource Trace v2** (`src/diagnostics/resource_trace.h`): request
  correlation across the identity chain + both BitmapFactory decode sites
  (S16-F); the `rebind_placeholder` fix (F-1) restored provenance
  (GfxProvenance / FileIoTrace / ResourceTrace) for placeholder-bound
  bitmaps.

### A.5 Build system

- **G3 build-config fingerprints** — compiler/flags/includes/libs
  configuration hashes stamped as build prerequisites (a config change
  forces the rebuild; a no-op explains its no-op). Verified end-to-end
  including the LIBS-only A/B/C cycle (0 compiles + 1 relink).
- **Build Intelligence** (`scripts/build_explain.py`, `scripts/
  build_dashboard.py`): per-target BUILD DECISION reports from make's own
  `--debug=b` ground truth; touch-probe header fan-out prediction
  (validated: prediction == measured probe); the workflow performance
  ledger. The build system explains itself.
- **One generated version/commit header** (`scripts/generate_version_header.py`
  → `build/generated/miniandroid_version.h`): VERSION file + exact Git
  commit consumed by `src/main.cpp` `--version` — every artifact traces to
  a commit + version. This release is the first cut with the 0.0.7.1 stamp.

---

## B. Session 16 improvements (2026-12-09/10)

### B.1 Build intelligence and build performance
- G3 fingerprint stamps (§A.5) — IMPLEMENTED + TESTED (six-test suite
  re-verified end-to-end on the S16-F tree).
- `build_explain.py` explain/header/config modes; `build_dashboard.py`
  19-row performance ledger — IMPLEMENTED + TESTED.
- Measured workflow performance law on this tree: full production build
  ~398 s at `-j2`; incremental single-TU rebuilds tens of seconds;
  no-op ~1 s.

### B.2 Resource coverage and validation
- **Gate 4** — the 12-family × 11-stage resource coverage matrix from
  source inspection: every pipeline stage exists as code, no request
  correlation (the finding that motivated Gate 5). IMPLEMENTED.
- **Gate 5** — `resource_trace.h` v2 wired at the identity chain + decode
  sites; CPU Stats shows TWO full SUCCESS chains
  (request→resolve→entry→read→decode→consumer); DroidTop/Mancala show the
  FAILURE chain with the exact first-failure boundary (DECODE_FAIL at the
  adaptive-icon resolver). Behavior-neutral: screenshots byte-identical.
  IMPLEMENTED + TESTED.
- **S16-F GATES 2-5**: the adaptive-icon fix (precise consumer semantics),
  frame correlation, font lifecycle wiring, the root-cause report generator
  — IMPLEMENTED + TESTED.

### B.3 Recovery and preservation infrastructure
- **Gate 0 (the S12–S14 reconstruction)** — after a sandbox recycle wiped
  the unpushed S12–S14 commits, the validated tree was rebuilt from
  surviving scripts + records onto a fresh clone in three verified steps;
  binaries and real-APK screenshots byte-identical to the recorded
  evidence. RECONSTRUCTED + TESTED.
- **The recovery package pattern** (bundle + `git format-patch` series +
  COMMIT_MAP with the verified restore procedure) — introduced at S16-F
  GATE 0, carried through S17 and S18, and PROVEN live three times (the
  S18 campaign recovered a full worktree by exact-hash reproduction from
  the published bundle).
- **S16-F GATES 7+9**: real-APK regression matrix (all four apps
  byte-identical) + the recovery protocol docs.

### B.4 Architecture/build investigations
- #767 implemented + measured (§A.1); #768 implemented, measured,
  REFUTED, reverted with the negative-result record preserved (§A.1).
- **Reliability fence**: `tests/s16f_resource_trace_reliability_test` —
  the standing 15/15 focused gate.
- Evidence-index + finalization report (`evidence/session16/`),
  `SESSION_HANDOFF_TEMPLATE.md`.

---

## C. Session 17 improvements (2026-12-10, Release 1)

### C.1 Release 1 achievements — external-tool diagnostics
The architectural correction: MiniAndroid discovers, validates, orchestrates
and consumes EXISTING external Android tools (JADX, smali/baksmali,
Androguard, Apktool, R8 Retrace) instead of reimplementing them. Zero
external-engine code embedded. IMPLEMENTED + TESTED.

- `tools/extdiag/ext_tools.py` — registry + run-to-validate probe (never
  presence-trust) + actionable missing-tool report + orchestration wrapper
  (controlled argv, timeouts, rc/stdout/stderr/wall-time, artifact
  inventory).
- `tools/extdiag/dex_failure_context.py` — the real workflow: runtime event
  → defining DEX (androguard) → PC-anchored smali window (baksmali
  `--code-offsets`) → line-correlated decompiled method (JADX
  `--add-debug-lines`) → unified report with EXACT / RECONSTRUCTED /
  APPROXIMATE / UNAVAILABLE honesty labels.
- `tools/extdiag/INSTALL_TOOLS.md` — pinned SHA-256 official installs
  (jadx 1.5.6; smali-baksmali 3.0.10 jar set; androguard 4.1.4) and the
  removal path.
- Proof on real pinned APKs, 9/9 required points: AnotherMonitor
  `NotificationCompat$BigTextStyle.apply` pc=23 → EXACT PC + line 2125 +
  file NotificationCompat.java EXACT (3/3 runs byte-identical); DroidTop
  (R8-stripped) `j/d.b` pc=11 → EXACT PC, line/file honestly UNAVAILABLE
  with the R8 SourceFile placeholder downgraded; the missing-tool demo
  LIVE (apktool + retrace MISSING with why / lost capability / official
  URL / recipe / auto-install flag).

### C.2 Regression battery and execution diagnostics
- 76-test battery at S17 close: **72/76 — exactly the four known #769
  signatures, zero new failures** (log in-repo). OBSERVED.
- The `--trace-live` wiring of the failure trace; NORMAL-mode overhead
  measured +0.18%.

### C.3 Failure-context collection
- `docs/SOURCE_LEVEL_DIAGNOSTICS_RESEARCH.md`,
  `ANDROID_DEBUG_TOOL_COMPARISON.md`, `EXECUTION_TRACKER_DESIGN.md`,
  `SOURCE_LOCATION_MAPPING_DESIGN.md`, `REAL_APK_FAILURE_EXPERIMENT.md`,
  `S17_ROADMAP_AND_GAPS.md` (roadmap + 6 runtime gaps + the F-1
  gfx-provenance stray-file defect found that session).

### C.4 Recovery bundle and reproducibility
- `evidence/session17/recovery/s17-recovery.bundle` + patches 0001..0016 +
  COMMIT_MAP with the verified restore procedure (clone → fetch bundle →
  byte-exact tree). The bundle-restore procedure was executed from
  scratch and tree-verified the same day.

---

## D. Session 18 improvements (2026-12-10)

### D.1 Migration protocol and registry
- `docs/CODER_MIGRATION_PROTOCOL.md` — the permanent old-to-new baseline
  transition law (inventory → preserve → reconcile → record; §4 defines
  "migrated").
- `docs/MIGRATION_REGISTRY.md` — every remote workstream audited and
  classified: wave10 content-absorbed (0/153 file residual),
  audit/s236 residual queued safe-to-port, audit/m16-litehtml the
  documented optional lane, cont24 superseded, gh-pages/showcase exempt;
  the 9 GitHub coder rows opened as PENDING acknowledgement (the human
  step that remains).
- `docs/S18M_ALL_CODER_HANDOFF.md` — the universal orientation document
  (baseline, protocol, invariants, campaign state, procedures, backlog,
  operating contract).
- Issue updates published and read-back verified on the EXISTING trackers
  (no duplicates): #770 (master), #769, #766, #758, #599, #748.

### D.2 Tracker Release 2 (commit `3be27485`)
- **R2-1** loading-stage rows (LOAD_STAGE_FAIL schema-identical, live-run
  PASS); **R2-2** `tools/extdiag/unified_failure_report.py` (582 lines —
  the end-to-end unified report; every degradation path honest);
  **R2-3** `StackFrame.source_file` (98/98 frames); **R2-4** multidex DEX
  identity (`per_dex_names_` + `defining_dex_name_for`; 2-DEX synthetic
  fixture live-run 8/8 events naming `classes2.dex`); **R2-5** the 4-APK
  source-location matrix (all four accuracy levels exercised);
  **R2-6** the androguard ARSC resid join (DroidTop resid resolves to the
  real `mipmap/ic_launcher`); **F-1** the `rebind_placeholder` fix
  (GfxProvenance + FileIoTrace + ResourceTrace).
- NEW focused gate `tests/s18_tracker_release2_laws_test.cpp` — **18/18**.
  Reliability gate re-run **15/15**.

### D.3 Shared runtime fixes — waves 1, 2, 3 (the app campaign)
- **Wave 1 (`d7147df7`)**: the KeyCharacterMap live-TU law (split-TU trap
  strike 3); the TextView text-storage family; `--ime-submit`; results:
  **Mancala GENUINELY PLAYABLE** (full game per Mancala rules + game-over
  + winner + restart cycle; rc 1→0, 5→3 events), **CPU Stats real modeled
  data** with `MINIANDROID_SYSFS_MODEL=1` (every core 300 MHz–2.0 GHz; the
  app's own options menu inflates). AnotherMonitor/DroidTop zero drift.
- **Wave 2 (`321e3200`)**: the Notification$BigTextStyle/Style fluent
  family (F-3) and the PopupMenu family (F-2, moved to the top level of
  ui_graphics after the try_shadow_dispatch-gate placement was caught
  live). AnotherMonitor 8→6; DroidTop 15→13 with the popup menu inflating
  and SHOWING. CPU Stats/Mancala zero drift.
- **Wave 3 (`e8cd615b`)**: the five laws — §E below. AnotherMonitor 8→4;
  DroidTop 13→13 (rc 1→0); CPU Stats 3→3; Mancala 3→3. Focused gates
  18/18 + 15/15 after every build.
- **Regression discipline**: the pinned 4-APK matrix re-run after every
  wave — zero signature drift on untouched paths.

### D.4 Phase 5 application stress tests (commit `a38cc40e`)
Four additional candidates pinned with first-run signatures on the wave-3
binary — §F.2 below.

### D.5 Knowledge-transfer documentation
- The S18M all-coder handoff package (§D.1) + the migration notices on the
  9 coder records + the final campaign report on #770
  (issuecomment-7581181684) + the recovery bundle
  (`evidence/session18/recovery/s18-recovery.bundle`, SHA-256
  `af78118f26b8228a29322a7668aea77ff80054e0d9a632b94aa4a7befaa95864`,
  covers `698546ee..3be27485`) + patches 0001..0021.

---

## E. Wave 3 — the five laws (exact technical record)

Binary lineage: `build/miniandroid` @ `e8cd615b` (SHA-256
`ce742ab6677adf4d8469d6a617a75972f21df27f656eebfec88ad066d86cd948`).
All five are generic bridge laws — zero app knowledge.

### E.1 F-W3-PROC — the /proc FILE channel
- **Original defect**: AnotherMonitor's `ServiceReader.read` died at
  `/proc/meminfo` with EACCES (the documented /proc-deny policy) — the
  wave-1/2 domino that kept the service thread from parsing anything.
- **Root cause**: the sysfs snapshot law (`meminfo_law.h`, f752) had no
  /proc FILE counterpart; every /proc open was denied outright.
- **Implementation**: NEW `src/storage/proc_model_law.h` +
  `src/storage/data_root.{h,cpp}`: `/proc/{stat,meminfo,loadavg,uptime}`
  resolve (env-gated `MINIANDROID_SYSFS_MODEL`, virtual8 profile) to a
  fresh deterministic per-tick snapshot at `<root>/proc/<leaf>.<tick>`
  (PathCategory::PROC_VIRTUAL). Same meminfo formulas as `meminfo_law.h`;
  the /proc/stat base shape (b = 4703·mul + t·Δ) and intr/ctxt tail
  verbatim from f752 — both channels answer the SAME device identity.
  Everything else /proc stays DENIED.
- **Affected components**: the file-open layer of the storage domain.
- **Verification**: live — AnotherMonitor parses ALL 7 meminfo lines + EOF
  (the EACCES domino GONE); the channel is TESTED live via AnotherMonitor's
  reader; CPU Stats zero drift on the same binary.
- **Remaining limitations**: per-pid `/proc/<pid>/*` (e.g. `/proc/1/stat`)
  stays DENIED — the wave-4 queue head; the app-caught EACCES at read
  pc=663 is that known face.

### E.2 F-W3-SVCTIMING — the bind-delivery split
- **Original defect**: `setIconRecording` pc=34 SeekBar.setEnabled on null
  (fired from `ActivityMain$3.onServiceConnected`) — the service-callback
  timing NPE family at its wave-2 site.
- **Root cause**: the bridge called `onServiceConnected` inline at
  `bindService`, mid-`Activity.onCreate` BEFORE `findViewById` assigned
  the view fields. AOSP `LoadedApk.ServiceDispatcher` NEVER calls it
  inline — it posts a `RunConnection` to the main looper, so the callback
  lands AFTER the current main-thread frame.
- **Implementation**: `src/dex/dalvik_bridge_domain_android_core.cpp`,
  `dalvik_engine_impl.h`, `dalvik_opcodes_invoke.cpp`,
  `src/runtime/execution_engine.cpp`: `c7_run_bind` (ONE `onBind` per
  bring-up — `bind_ran`; every connection gets the SAME retained binder),
  `c7_deliver_conn` (null binder → no delivery), and
  `flush_deferred_service_connections` (bounded 16-round FIFO flush at
  every looper-drain point: post-onCreate, ime-submit, frame-sequence,
  tap drain, and the NEW phase-B pre-click drain).
- **Affected components**: the android_core bridge domain, the invoke
  opcodes, the execution engine drain points.
- **Verification**: live — the SeekBar-null NPE family GONE at its
  wave-2 site; `$10.onClick` ServiceReader-null NPE GONE (connection
  delivered at the phase-B drain, `[F-W3-SVC] flushed 1`); gates 18/18 +
  15/15 on the same binary.
- **Remaining limitations**: the deferred-connection model is bounded (16
  rounds); exotic bind patterns beyond the AOSP ServiceDispatcher law are
  not modeled.

### E.3 F-W3-SPLIT — String.split whitespace-regex subset
- **Original defect**: `ServiceReader.read` pc=340 AIOOBE `parts[1]` —
  AnotherMonitor's meminfo parser splits on `"\s+"`-class whitespace runs.
- **Root cause**: OpenJDK `String.split(String)` is
  `Pattern.compile(regex).split(this, 0)` — a REGEX API. The literal law
  covered literal/empty/`\Q-\E` delimiters only; whitespace-run forms
  (`"\s+"`, `" +"`, `"[ \t]+"`) never matched the literal find and answered
  ONE whole-string element.
- **Implementation**: `src/dex/dalvik_bridge_domain_io_lang.cpp` (all
  THREE live split arms + the shared helper): a bounded subset — a PURE
  whitespace-class delimiter splits on its chars (a `+` quantifier =
  maximal runs); everything else keeps the literal law.
- **Affected components**: the io_lang bridge domain (String surface).
- **Verification**: live — AnotherMonitor's 7 meminfo lines parse
  (paired with F-W3-PROC); DEX string tables confirmed carrying `"\s+"`
  and `" +"`; gates 18/18 + 15/15.
- **Remaining limitations**: the full-regex engine is NOT implemented
  (`\d`, character classes, alternation remain the literal law) — the
  recorded wave-4 item.

### E.4 F-W3-PROCMEM — getProcessMemoryInfo
- **Original defect**: `read()` pc=508 NPE "read from null array" —
  AnotherMonitor's `amMI[i].getTotalPrivateDirty` on a null
  `Debug.MemoryInfo[]`.
- **Root cause**: AOSP `ActivityManager.getProcessMemoryInfo(int[])`
  returns `Debug.MemoryInfo[]`; the fail-soft null default left the array
  NULL.
- **Implementation**: `src/dex/dalvik_bridge_domain_app_runtime.cpp`:
  values from the ONE meminfo authority (`meminfo_law.h`) with the same
  user-dominant split as the /proc/stat law (dalvik 3/4, native 1/8,
  other = rest); deterministic per tick, clearly virtualized; plus the
  `Debug$MemoryInfo` getter family (getTotalPrivateDirty & siblings).
- **Affected components**: the app_runtime bridge domain.
- **Verification**: live — the null-array NPE at pc=508 GONE on the same
  binary lineage; gates 18/18 + 15/15.
- **Remaining limitations**: the values are virtualized (deterministic
  model, not real process RSS); per-pid distinctions not modeled.

### E.5 F-W3-POPUPWIN — the PopupWindow family
- **Original defect**: `onCreate` pc=719 NPE —
  `getContentView().setOnKeyListener(...)` on the null content view.
- **Root cause**: NO PopupWindow arm existed; `new PopupWindow(contentView,
  w, h)` never stored the content view, so `getContentView()` answered the
  void-tail NULL. This was the ROOT of the remaining domino chain
  (setIconRecording's null SeekBar + setTextLabelCPU's null TextView were
  fields the DERAILED onCreate never assigned).
- **Implementation**: `src/dex/dalvik_bridge_domain_ui_graphics.cpp`: ctor
  (type-driven contentView + w/h), setContentView/getContentView, the
  setter family (animationStyle/backgroundDrawable/focusable/
  outsideTouchable/touchable/dismissListener/width/height),
  show/showAtLocation/showAsDropDown/dismiss/isShowing, update.
- **Affected components**: the ui_graphics bridge domain.
- **Verification**: live — onCreate now completes the FULL method through
  the ViewPropertyAnimator chain (pc→1778+); the storage-permission TOAST
  renders; the remaining 4 events are the recorded wave-4 view-field
  layer. Gates 18/18 + 15/15.
- **Remaining limitations**: the popup window does not yet composite as a
  real window layer in the framebuffer (state-level family); the pc=1778
  `LinearLayout.getLayoutParams` null-field layer is the queued follow-up.

---

## F. Real application validation

### F.1 The pinned four-APK matrix (event counts = the exception trace)

| Application | Before wave 3 | After wave 3 | Classification |
|---|---:|---:|---|
| AnotherMonitor (#758) | 8 events | **4 events** (rc=1) | **PARTIAL — improving (2 waves straight)**: full onCreate executes (pc→2088); meminfo fully parsed; storage-permission toast renders; seekbar laid out; connection delivered at the drain. Remaining: per-pid /proc (pc=663), the pc=1778 view-field layer, and its two downstream events. |
| DroidTop (#748) | 13 events | **13 events** (rc 1→**0**) | **PARTIAL — stable**: signature IDENTICAL across the wave (zero drift); the popup menu inflates and shows (wave 2); the remaining `d.b` ATHROW ×3 chain + enum first-run fallback are APP-OWNED throws (the app catches them with its own fallback — recorded, not runtime defects). |
| CPU Stats (#599 lane) | 3 events | **3 events** (rc=0) | **TESTED with env — usage% PENDING**: with `MINIANDROID_SYSFS_MODEL=1` every core binds real modeled frequencies (300 MHz – 2.0 GHz) and the app's own options menu inflates; the 3 remaining events are benign defers. usage% stays 0 — the app's timed sampler does not reach its first /proc/stat read inside the launch window (the recorded next frontier). |
| Mancala (#766) | 3 events | **3 events** (rc=0) | **TESTED — genuinely playable**: full game with correct Mancala rules (verified sowing/capture/turn), game over + "Player 1 wins with 16 seeds!" + restart cycle; the `--ime-submit` console pipeline re-exercised ×3. |

Honest reading of the table: Mancala is a SUCCESS (full game TESTED). CPU
Stats is a SUCCESS-with-qualifier (real data TESTED with the env contract;
usage% PENDING). AnotherMonitor is PARTIAL and improving (8→4, deeper run
every wave). DroidTop is PARTIAL and STABLE — an UNCHANGED signature is
honest progress-stability, not full compatibility; its remaining events are
app-owned throws plus a recorded enum fallback. No app in this table is
claimed as "fully compatible".

### F.2 Phase 5 stress tests (first-run signatures, wave-3 binary)

| Candidate | Issue | rc | events | first run? | dominant family |
|---|---|---|---:|---|---|
| Loop Habit Tracker 1.8.9 | #674 | 1 | 24 | yes | `Timestamp.<init>` IAE chain → `RefreshTask` → Room/Repository NPEs |
| Markor v2026.10.0 | #655 | 1 | 14 | yes | Material `NavigationBarView.setItemBackground` NPE family → MainActivity NPEs + pager AIOOBE |
| Shattered Pixel Dungeon v4.0.3 | #671 | 1 | 6 | yes | libGDX `AndroidLauncher.onCreate` lifecycle chain |
| Minos (Tetris) | #617 | 1 | 2 | no (regression) | ZERO DRIFT vs the batch617 baseline + the refined S27-W5 copy-fallthrough root |

All four are **initial-execution / diagnostic testing only** — each produces
a bounded, diagnosable signature with a clear first domino; none is claimed
compatible. APK SHA-256 identities are pinned in
`evidence/session18/appcampaign/stress5/S18M_PHASE5_STRESS_REPORT.md`
(the zero-APK law: no APKs in the repo).

### F.3 What is NOT claimed
- `make test-all` was NOT run at this release (it is not disk-feasible in
  the standard sandbox — rootfs ~10 GB vs ~40×113 MB test binaries; the
  2026-12-10 disk-full corrupted-worktree incident is the recorded
  evidence). Test binaries run selectively; the focused gates are the
  standing law.
- Real multidex corpus validation (S18-FU2) remains PENDING — the DEX
  identity mechanism is proven on the synthetic 2-DEX fixture only.
- AnotherMonitor's rc=1 face and DroidTop's 13-event face are NOT
  regressions introduced by this release; they are the recorded,
  unchanged-since-wave-3 known faces (see §G).

---

## G. Remaining limitations (the release does not hide unfinished work)

### G.1 The Wave 4 queue (recorded, next missions)
1. The per-pid `/proc/<pid>/*` family (AnotherMonitor read pc=663 → the
   serialized single-process model for `/proc/1/stat`).
2. AnotherMonitor onCreate pc=1778 `LinearLayout.getLayoutParams` on a
   null field — one more view-field layer past pc=719.
3. CPU Stats usage% — the app's timed sampler needs the timer/service
   lifecycle driven past the first frame.
4. The DroidTop `d.b` pc=11 ATHROW ×3 chain + the `b.a.valueOf("")` enum
   first-run fallback (app-owned throws — recorded, wave-2 §).
5. The `String.split` full-regex engine (the bounded subset covers the
   whitespace family; `\d`/alternation classes remain literal-law).
6. The S27-W5 copy law for not-model-backed ArrayList sources (the Minos
   refined root: the copy-constructor fallthrough leaves the copy EMPTY →
   `Random.nextInt(0)` IAE).

### G.2 Standing P0 lanes (the full registry is on Issue #770)
- LAYOUT-GEOMETRY-001 family (#759 / #699 / #696–704: layout_gravity,
  setRotation→framebuffer, textStyle/setTypeface, setAlpha draw,
  measure-const, ellipsize, TableLayout column law #713/#725).
- S188 phases (#541 / #547 / #548 / #553).
- The app campaigns (#762 Opera Mini, #761 X-plore, #765 VLC, #763
  Telegram, #758, #748) + the 43-issue next simple app/game queue
  (#661–674…).
- #769: the four known regression signatures (the 72/76 battery face).

### G.3 Known limitations and follow-ups
- **S18-FU1**: the dormant `dalvik_engine.cpp` monolith no longer compiles
  (documented drift; laws live in the split TUs; a rewrite or removal
  decision is queued).
- **S18-FU2**: real multidex corpus APK validation PENDING.
- **apktool + retrace**: not installed in this environment — every unified
  report emits actionable install guidance (never a blocker).
- **The 9 coder baseline acknowledgements**: noticed on the records; the
  human step that remains.
- **Windows x86_64**: BLOCKED unchanged since v0.0.6.2 (S214: 11 POSIX
  C-dependency families without Windows builds + 15 POSIX-only API
  sources; diagnosis `docs/ci/WINDOWS_TOOLCHAIN.md`). v0.0.7.1 remains a
  **Linux-only preview** release class.
- **`make test-all` disk constraint** (§F.3).

---

## H. Platform scope — ARM exclusion (exact inventory)

**ARM SUPPORT: NOT SUPPORTED / NOT VALIDATED IN v0.0.7.1.**

The supported target matrix for this release is exactly one row: **Linux
x86 / x86_64, CPU-first execution, software rendering, no GPU requirement.**

Inventory of ARM-adjacent content in the tree (inspected, documented, none
of it constituting support):
- `src/diagnostics/install_inspection.cpp` — ELF machine-type constants
  (`EM_ARM`=0x28, `EM_AARCH64`=0xB7) used to DETECT and honestly REPORT
  ARM-native APKs during install inspection ("arm-native: expect first
  divergence at dlopen/System.loadLibrary"). This is DIAGNOSTIC metadata
  about guest APKs, not host ARM execution.
- `src/diagnostics/crash_forensics.cpp` — a dormant host-architecture
  `#elif defined(__aarch64__)` conditional in the stack-unwinding
  fallback. Dead code when building on x86_64; not a supported build
  target.
- `miniandroid/APK_REGISTRY.json` — corpus entries that record the
  upstream architecture of test APKs (e.g. a Telegram arm64-v8a universal
  entry). Corpus metadata only; zero ARM APKs are used as compatibility
  proof anywhere in this release.
- No ARM targets exist in the Makefile or CMakeLists.txt; no ARM CI lane;
  no ARM cross-compile flags.

Rules carried to every secondary coder: do not add ARM to the supported
release matrix, do not change the primary build configuration to ARM, do
not introduce ARM-specific implementation work, do not use ARM APKs or
ARM execution results as proof of supported compatibility, and do not
migrate to an ARM-based baseline.

---

## I. Artifacts, build and verification evidence (measured at the release build)

- **Artifact**: `MiniAndroid-v0.0.7.1-linux-x64.tar.gz` —
  SHA-256 `e90a3a9066a12e410aa2cee27003fb0db034a36716d3fb0c18ef42192578901a`,
  5,173,819 bytes. Contents: stripped runtime binary + `run-miniandroid.sh`
  + `LICENSE` + `README.txt` + `miniandroid-demo.apk`. Release-content
  validator: PASS (0 development artifacts).
- **Built from**: the release documentation commit
  `46d7151562337eabf024899339876f2505370f02` (fresh clone, `rm -rf build`,
  `make -j2 all`); the binary's `--version` reports exactly
  `v0.0.7.1 / Commit: 46d7151562337eabf024899339876f2505370f02` — every
  artifact traces to its commit.
- **Compiler / flags / duration**: g++ (Debian 14.2.0-19) 14.2.0;
  `-std=c++17 -Wall -Wextra -g -O2 -DMINIANDROID_HAVE_WEBP`;
  build rc=0, duration **402 s** at `-j2` (fresh measurement — not copied
  from prior sessions; the campaign class was ~398 s).
- **Binary identity**: ELF 64-bit LSB pie executable, **x86-64**
  (readelf Machine: AMD X86-64), CPU-first software rendering, no GPU.
  Unstripped build SHA-256
  `a602c3cb17aa7f444c370f7446dd1c25b1f84e8fe6e046e9fced79d13ec7eb1a`;
  the packaged stripped binary is identity-proven against the tested
  build by GNU Build ID `cc29820193c596989d17071c2a1f35548694c2b4`
  (identical in build tree and package).
- **Focused gates at the release build (both compiled and run fresh)**:
  `s18_tracker_release2_laws_test` — **18/18**; 
  `s16f_resource_trace_reliability_test` — **15/15**.
- **Pinned four-APK regression matrix at the release build** (vs the
  wave-3 evidence traces, `--dump-view-tree --max-seconds 60`,
  `MINIANDROID_EXEC_TRACE=1`; CPU Stats + AnotherMonitor with
  `MINIANDROID_SYSFS_MODEL=1` per the env contract):
  - Mancala — rc=0, 3 events, signature **IDENTICAL** (zero drift).
  - CPU Stats — rc=0, 3 events, benign family **IDENTICAL**; viewtree
    data rows identical (`Core1..4: 0% 300 MHz [0%] (300 MHz – 2.0 GHz)`).
  - AnotherMonitor — rc=1, 4 events, signature **IDENTICAL** (incl. the
    `/proc/1/stat` pc=663 face and the pc=1778 view-field layer).
  - DroidTop — 13/13 events **IDENTICAL** (same classes/methods/PCs +
    `[S18M-POPUP] show popup=o691`); rc=1 under the documented runner
    flags — the wave-3 report's `rc=0` column was not reproduced (its
    flag set was not recorded in the evidence); rc=1 matches wave-2's
    record and the F-016 exception-honesty law. The event-signature
    oracle (the campaign's zero-drift law) is IDENTICAL on all 13.
  - All four screenshots render (100% / 100% / 100% / 82.6% non-white
    pixels, measured).
- **Demo APK launch smoke test** (from the clean-extracted package):
  the demo APK (source unchanged since v0.0.6.2) launches, executes real
  DEX bytecode (8 clicks → 9 frames; timer mode advances its own ticker
  count=0→3), and frames are **byte-identical across re-runs** (9/9). The
  strict `rc==0` + `demo_manifest.json` byte-match gate is
  **environment-sensitive**: in this sandbox it does not pass for the
  SHIPPED v0.0.6.2 artifact either (A/B tested — identical
  `PARTIAL SUCCESS` face + F-NEW-233 `VIEWTREE_NO_APP_PIXELS` verdict on
  both release binaries). Recorded honestly; not a v0.0.7.1 regression.
- **`make test-all`: NOT RUN** at this release (the recorded disk
  constraint — §F.3); the focused gates are the standing law.
- **Checksums**: the tarball SHA-256 above + the GitHub release page
  assets each carry their SHA-256; `SHA256SUMS.txt` accompanies the
  package staging.

## J. Knowledge-transfer documents in this release

- `miniandroid/docs/CODER_MIGRATION_PROTOCOL.md` — the permanent law.
- `miniandroid/docs/MIGRATION_REGISTRY.md` — the live registry.
- `miniandroid/docs/S18M_ALL_CODER_HANDOFF.md` — the universal orientation
  (updated with the v0.0.7.1 release identity).
- `miniandroid/docs/RELEASE_v0.0.7.1.md` — this document.
- `miniandroid/docs/CODER_RECOVERY_PROTOCOL.md` — the recovery law.
- Release page: `https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/releases`

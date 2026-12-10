# S20 ENGINEERING BACKLOG — the prioritized, actionable queue

Schema: `miniandroid.s20_backlog.v1` · Created 2026-12-11 by the main coder (S20 mandate §1: "a continuously updated backlog with at least 50 actionable opportunities"). Every item carries: priority (P0-P3), source evidence (issue/run/law), acceptance, and owner-status. Statuses use the mandated vocabulary: IMPLEMENTED / TESTED / OBSERVED / PARTIAL / BLOCKED / PENDING.

Update law: reassess after every meaningful fix (mandate §9); new Issues are screened into this queue within their review pass; nothing is silently dropped — a no-longer-wanted item is closed with its reason recorded.

---

## P0 — the shared-runtime defect queue

1. **#762 the "fifth path" — ArrayList.add accepted-and-dropped.** 392 of 394 `Ljava/util/ArrayList;->add` dispatches in the Opera Mini run reached NO element store (s24 slot arm fired only 2×; CollectionShadow 0; io_lang array model 0; F-101 0). A fifth path answers success and drops the element. BLOCKED: needs the Opera Mini APK (sha `46935454da42…`, /workspace path on the author's host; not on F-Droid). Static map so far: the s24 gate requires `args[0]` OBJECT_REF+heap object; candidates = every arm in `dalvik_bridge_domain_jdk.cpp` lines 1019/2789/4169/4605, `io_lang` 1991/2293/3128/3150, `android_core` 3315, `ui_graphics` 1271/13967/14098 — plus generic fallbacks. Acceptance: instrument the dispatch chain, run the pinned APK (or a synthetic repro of the S294o smali: a loop building `ArrayList` via `add(new X(name))` then `a(v0)` copy ctor), identify the fifth path, fix with the AOSP store law, prove with the §E record.
2. **Minos A/B for the S20 view-size fix.** The Display.getWidth/getHeight + Resources.getDimension laws landed (commit `25bcad01`, law test 10/10, 4-APK zero drift) — the natural caller (Minos `de.tcrass.minos_10004`, sha `af769233…`) must be re-fetched per `docs/corpus/EXTERNAL_APK_PINS.md` and the TR-617 acceptance re-run: expect rc=1→0 with the maze geometry live. BLOCKED in this environment: `f-droid.net` DNS-blocked (github-only egress). Owner action: fetch on an unrestricted host, verify SHA, run `./build/miniandroid run --package de.tcrass.minos …`.
3. **#769 the four unresolved regression failures** (r25_dispatch_matrix 2/14, s234_w26_engine 4/15, s235_lane 5/17, s236_port 16/17). Status UNCHANGED-CONFIRMED at every session since S15 — pick one lane, root-cause with the S20 frontier (the new stage_lifecycle.json now pinpoints the failing stage per fixture), fix with a generic law.
4. **#759 F-LGEO-17 integration** — the 17-commit converge-main patch (layout geometry pixel-correct + F-LGEO-16 the theme-blind flat Button background at `execution_engine.cpp:4847` hardcoded `0x6FA8DC`, dead fallback `view_renderer.cpp:939`). BLOCKED: the patch artifact (issue #759 artifact 51, `F-LGEO-17commits.patch`, sha `250054…`) needs `gh issue artifact download` (gh CLI absent here; the REST actions-artifact endpoint 404s for issue artifacts). Owner action: re-push branch `converge-main` (token needs Contents: write) or post the patch where the API can read it; then: `git am`, rebuild, run the LAYOUT-GEOMETRY acceptance, integrate with the 4-APK matrix proof.
5. **#573 render-ladder problem #2** (the 20-problem ladder): the framework-text-on-canvas family — continue the ladder with the S20 census-grounded render states (the instrument now records exactly which of measure/layout/draw ran per frame).
6. **AnotherMonitor pc=1778 view-field layer** (wave-4 queue item): the `ActivityMain.onCreate` NPE at pc=1778 — the view-field read family; reproduce with the S20 frontier + `unified_failure_report.py --run-dir /tmp/s20v2_am --apk …` (the environment now produces a full per-run stage table).
7. **DroidTop `d.b` app-owned throw chain** (wave-4 queue): 13-event signature includes 3 ATHROW from the app's own enum fallback — classify per the §E vocabulary (app-owned-exception vs runtime-defect) and record in the tracker.
8. **CPU Stats timed sampler** (wave-4 queue): usage% stays 0 — the sampler's Timer/Service lifecycle never reaches its first `/proc/stat` read inside the launch window; the modeled channel is live-proven. Extend the F-W3-PROC law family to timer-driven readers.
9. **The full String.split regex engine** (wave-4 queue): the F-W3-SPLIT subset (`\s+`/` +`) covers the observed corpus; apps with real patterns (`[;,]`, `\\d+`) still answer whole-string splits.
10. **Per-pid `/proc/<pid>/*` family** (wave-4 queue): AnotherMonitor's process list reads `/proc/1/stat` (the pc=663 face is now honest-but-undeveloped) — the modeled per-pid channel.

## P0 — tracker/diagnostics (mandate §2 continuation)

11. **§2.2 focused runtime call tracing** — the configurable tracing layer (by APK / by class+method / by API family / error-only) with bounded buffers, building on the existing EXP-031.5 opcode/method/register traces + the S294 env-gated tracer precedents. Acceptance: `MINIANDROID_TRACE_FOCUS='Lcom/x/Main;.onCreate'` produces a bounded, reproducible trace export; law test for the ring bounds; live run on a pinned APK.
12. **§2.4 source navigation integration** — wire `unified_failure_report.py` output into the report.md Failure Frontier section (the next_diagnostic_action already names the command; add the one-command `miniandroid/tools/extdiag` entrypoint that runs the full APK→DEX→class→method→instruction→event chain).
13. **Tracker registry ingestion automation** — `tools/tracker_validator.py` gains a generator that reads a run directory (stage_lifecycle.json + execution_failure_trace.jsonl + report.md) and emits a §E-compliant record skeleton (never auto-inserted; reviewed by the contributor). Kills the hand-built-record error class (the 2 seed defects the validator caught in S19).
14. **stage_lifecycle.json in the unified report §1** — fold the new artifact into `unified_failure_report.py` as a §0 "Execution Stages + Frontier" section (correlation, not re-derivation).
15. **#742 CODER-05's CRC-corrupted-arsc face** — the audit found a corrupted resources.arsc NOT diagnosed (run reached PARTIAL with a screenshot). The S20 stage model now records RESOURCE_TABLE_DECODE FAILED with the load_error — extend `resource_rca.py` to render it and verify with a deliberately corrupted fixture.
16. **Frame-source_file coverage beyond the 98/98** — carry the R2-3 source_file population into the new report's frontier exception row (currently the frontier references the failure trace; join the smali window command for the exact failing method).
17. **Dormant DALVIK_SPLIT=0 monolith drift check** (S18-FU1) — `make DALVIK_SPLIT=0` build parity: the split TUs and the monolith now both carry the S20 arms (parity check passed); the full split=0 build + battery still needs a periodic run (disk/memory-gated here).

## P1 — build reliability & performance (mandate §4)

18. **-j2 OOM on heavy TU pairs (measured S20)**: `make -j2` OOM-killed apk_parser.o while dalvik_engine_core.o (peak ~2.9GB) compiled — the 3.9GB container cannot host two heavy TUs + the shell. Mitigation: build -j1 after heavy-source changes (documented in the S20 build report). Candidate fix: a Makefile job-server aware memory guard or a per-TU order hint (link dalvik_engine_core first, alone). Acceptance: -j2 completes on a 4GB host, or the guard degrades to -j1 with a printed reason.
19. **Build baseline refresh** (S20 measured): clean production build rc=0, 401s wall (2-core/3.9GB, -j2 pre-changes), build dir 408MB. The S19 incremental was 22.8s. Re-measure incremental on the post-S20 tree + the -j1 delta (record both in `docs/build/`).
20. **#612 build-performance backlog** — the remaining decomposition candidates (res_config.h fan-out #767 is the registered next target; the engine family -g0 rules already applied).
21. **`make test-all` disk/memory policy** — the battery historically exhausts this container class (documented since S18). Fix path: a battery driver that runs test groups sequentially with `rm -rf` between groups + a free-space guard (never claim the suite unsupported — measure, gate, report).
22. **Version-header staleness law** (the s254 lesson): committing during a battery run invalidates `miniandroid_version.h`; add a version-identity assertion to the report generator (fail the report if `MINIANDROID_COMMIT` != the git HEAD at run time — env-gated, dev-only).
23. **FASTPROFILE adoption decision** — the Makefile documents -g1 as byte-identical .text (sha-proven) with -69s full build; decide whether the campaign gate uses it (measurement exists; the decision + doc update is the work).

## P1 — external tooling layer (mandate §3)

24. **Tool inventory record** (S20 live-verified): androguard 4.1.4 INSTALLED + validated (the view-size survey + the resid→name join path both exercised); addr2line/objdump present (binutils); jadx MISSING, apktool MISSING, baksmali MISSING, gh CLI MISSING (the #759 artifact dependency), perfetto/frida/ghidra NOT EVALUATED (offline constraints) — record in `docs/diagnostics/ANDROID_DEBUG_TOOL_COMPARISON.md` (the table exists; refresh with these states + the validation receipts).
25. **jadx adoption for the §3 smali/decompile window** — the unified report degrades to UNAVAILABLE without it; pip/jar install path documented in INSTALL_TOOLS.md; validate one real APK run end-to-end.
26. **Perfetto track-event feasibility probe** (mandate §3): emit a 100-line perfetto protobuf trace from the existing trace.jsonl backbone (thread + stage slices) and open it in ui.perfetto.dev locally — a bounded experiment, not a dependency.
27. **ndk-stack/addr2line workflow** — wire the native-crash path (crash.log + CrashForensics) to an addr2line recipe for the shipped binary (build-id verified) — the report's §6 already keeps natives separate; the recipe is the missing piece.

## P1 — integration candidates from Issue review (mandate §5)

28. **CODER-06 S35 chain** (report honesty) — IMPLEMENTED IN MAIN at `de66721e` per the published acceptance criteria (their commits `3e069176`/`024f5d03` never existed as remote refs; the spec was the Issue comment). FOLLOW-UP: post the integration notice on #770/#599 and ask the coder to reconcile their local branch against main (the mandate's notify-the-original-coder law).
29. **CODER-05 T1/T2 audit findings** — same: implemented at `de66721e`; post the notice on #742.
30. **#759's RECOVERY.md recipe** — once artifact access exists (item 4), the `git am` + tree-hash verification procedure is already documented by the coder; preserve it verbatim in the integration record.
31. **The `exec-achievements-2026-12-03` remote branch** — unfetched campaign material (achievements ledger); review for integration-worthy runtime work not in main.
32. **`wave10/dalvik-accel` remote branch** — the acceleration experiment line; review vs current main for measurable wins (bench-first law).
33. **`cont24/skeleton-light-experiment` remote branch** — same review pass.
34. **`showcase-v1` remote branch** — the demo/showcase line; check for reusable harness work.
35. **`audit/m16-litehtml` + `audit/s236` remote branches** — the audit pairs for the two #769 lanes; their findings may already be root-caused — read before re-deriving.

## P2 — runtime core (mandate §6 families)

36. **View measurement/layout family** — the S221 measure-bridge cadence laws continue (the Minos chain's second half: even with Display.getWidth fixed, View.getWidth answers the LAID-OUT geometry; audit the measure pass feeding it for the maze-cell containers).
37. **Window initialization ordering** — the ACTIVITY_ATTACH event name exists with zero emitters (the S20 WINDOW_ATTACHMENT state is census-grounded instead); a real attach-site marker belongs in the window bind path.
38. **Reflection family** — Class.forName/getMethod/getConstructor coverage audit (the matrix apps' appcompat chains carry the NameNotFound/NoSuchMethod faces: `Le/b0;.w pc=281`, `Le/A; pc=276`).
39. **Collections** — beyond #762: Map.entrySet/forEach families, Collectors.* (Kotlin/Java streams), the iterator remove() contract.
40. **Graphics/rendering** — the F-LGEO-16 Button theme-nine-patch (tied to item 4's patch), GIF frame cadence (the CONT-130 keep-alive), text shaping edge cases (emoji/CJK font availability in test containers — the #770 92/92 battery lesson).
41. **Input** — the touch dispatcher pipeline laws (G06); multi-touch state; key-event chains for game loops (the KeyCharacterMap NPE family from Mancala's before-face).
42. **JNI/native** — the dlopen/dlerror boundary (#371 closed); the native_thunk table coverage audit for the next native app (libGDX line: SPD #671's 6-event face).
43. **Persistence** — SQLite shadow contract (s248 laws exist); the Room/ContentProvider chains (Loop Habit's 24-event face is the pinned target).
44. **Event dispatch** — the looper/Handler clock-gate semantics (F-NEW-197): the frame-sequence tap scheduling; audit for timer-app fidelity against real Android.
45. **Threading** — the pthread_shadow POSIX-error laws (S225-M); Thread.start dispatch coverage for the ServiceReader$1 pattern (AM's drained REAL DEX run()).

## P2 — architecture & knowledge (mandate §7)

46. **The real directory-map audit** (S20 §7) — produce the responsibility matrix + duplication report building on `docs/audit/PATH_AUDIT_20261210` (the 32 families, all DONE): the remaining question is not ownership but DUPLICATION (two knowledge index styles, evidence split across runtime_waves/render100/batch*, the reports/ vs evidence/ split). Deliverable: docs/audit/ARCHITECTURE_AUDIT_S20.md with the proposed canonical tree + a no-loss migration plan.
47. **`reports/` vs `evidence/` responsibility split** — reports/ carries canonical HTML/JSON state; evidence/ carries run outputs. Verify no report duplicates an evidence artifact byte-wise (the s19 dedupe precedent); ledger any true duplicates.
48. **`probe_store/` + `hc_provenance/` + `registry/` triage** — three small root dirs outside the five-file whitelist path families; confirm each is registered in PATH_OWNERSHIP (the S19 audit closed 32 families — these three predate it; re-run `tools/path_audit.py` after the S20 commits to confirm exit 0 holds).
49. **KNOWLEDGE_INDEX regeneration cadence** — the s52 generator ran at S19-C; re-run after S20 commits (new docs land) and diff (the consistency assert catches drift).
50. **Migration-registry §0 ledger** — record the S20 tracker contributions (this session: 2 waves) in `docs/migration/MIGRATION_REGISTRY.md` §0 per the 10% law.

## P3 — quality & hygiene

51. **The 5 image-optimization WARNs** — the policy validator's advisory set (cont70_mosaic 894KB + the two frozenbubble 576KB pairs); lossless-optimize or derivative (the S84 image audit owns the decision).
52. **`make test-all` full battery** — run the 92-test suite on an unconstrained host to re-baseline (last known 92/92 at the OpenHands runner; this container cannot — the disk/memory gates are recorded, never silently skipped).
53. **The s35 battery registration** — CODER-06's `s35_tracker_report_honesty_test` was specified for TEST_LAW; the S20 equivalent (`s20_report_honesty_law_test`) is registered instead — reconcile names or register both if the coder's file ever lands.
54. **Emoji/CJK font availability doc** — the #770 lesson (`fonts-noto-color-emoji fonts-noto-cjk` before the battery) belongs in the test README so the next runner does not rediscover it.
55. **Report rendering on gh-pages** — the showcase branch renders run reports; verify the new report.md sections (tables + frontier) render correctly there once one is published.

---

**Count: 55 items** (P0×10, P1-track×7, P1-build×6, P1-tools×4, P1-integration×8, P2-runtime×10, P2-arch×5, P3×5 — statuses per item above). Review cadence: after every wave, per mandate §9.

# S18m — UNIVERSAL ALL-CODER HANDOFF PACKAGE (Session 18 final campaign)

Date: 2026-12-10 · Audience: every active coder, every new coder, the owner.
This is the ONE document to read before doing any work on this repository.

> **RELEASE v0.0.7.1 — BANTAM 🐥** is published. Every coder migrates to
> the v0.0.7.1 baseline on `main` per §13 BEFORE any further development.
> Supported platform: Linux x86/x86_64, CPU-first, software rendering,
> no GPU. **ARM: NOT SUPPORTED / NOT VALIDATED in v0.0.7.1.**

---

## 1. Canonical repository and branch

- Repository: `Sh-TB/MiniAndroid-Compatibility-Runtime`
- Canonical branch: **`main`** — advanced (fast-forward only, zero history
  rewrite) to the Session 18 campaign tip `a38cc40e` and now carrying the
  **v0.0.7.1 BANTAM** release documentation. The `v0.0.7.1` tag is the
  release identity; `origin/s18` remains an alias of the same lineage
  (both branches are identical at publication).
- **v0.0.7.1 is the RELEASE BASELINE for every coder** — release page:
  `https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/releases`
  (download `MiniAndroid-v0.0.7.1-linux-x64.tar.gz`; SHA-256 on the
  release page and in `docs/releases/RELEASE_MANIFEST.json`). The exact
  canonical release commit and artifact identity are recorded there and
  in `miniandroid/docs/RELEASE_v0.0.7.1.md`.
- `main` @ `698546ee` (the pre-campaign base) is HISTORY, superseded by the
  release baseline; never branch from it again.

## 2. Migration protocol

`docs/CODER_MIGRATION_PROTOCOL.md` (the permanent law) and
`docs/MIGRATION_REGISTRY.md` (the live registry — check your row).
Every coder not on `s18` must reconcile per protocol §3 (classify →
port/adapt → build → test → record) and acknowledge in their Issue.

## 3. Current Issue assignments (the coder records)

The Return-to-Issue-First-Workflow Issues: #750 (CODER-001), #749
(CODER-KT001), #747 (CODER-02), #740 (coder-03), #739 (coder-04), #742
(CODER-05), #745/#744/#760 (CODER-06), #743 (coder-20261202-160224) —
each PENDING the baseline acknowledgement. The master tracker is
**#770**; the master plan #756; the knowledge-transfer standard #728.

## 4. Architectural knowledge (the invariants)

- The runtime RECORDS, orchestrators INTERPRET: never embed a
  decompiler/disassembler/analyzer — external tools (JADX, smali,
  Androguard) are discovered, validated, orchestrated.
- Bridge laws are generic (keyed on framework class descriptors, zero
  app knowledge) and cite their AOSP source + live evidence.
- The split-TU trap: laws land in the LIVE TUs
  (`dalvik_bridge_domain_*.cpp`), never the dormant monolith
  (`dalvik_engine.cpp` — S18-FU1: it no longer compiles; the KeyCharacterMap
  strike-3 was exactly this trap).
- Evidence discipline: every claim carries EXACT/RECONSTRUCTED/
  APPROXIMATE/UNAVAILABLE honesty labels; never fabricate; reuse
  Resource Trace v2 + RCA workflows; update EXISTING issues (no
  duplicates).
- The pinned 4-APK matrix (AnotherMonitor / DroidTop / Mancala / CPU
  Stats — identities in `evidence/session18/MATRIX_IDENTITY.json`, the
  APK cache was re-acquired + SHA-verified 2026-12-10) is the standing
  regression oracle for runtime changes.

## 5. Known defects & the current app-campaign state

- `evidence/session18/appcampaign/S18M_APP_CAMPAIGN_WAVE1.md` +
  `S18M_APP_CAMPAIGN_WAVE2.md` + `S18M_APP_CAMPAIGN_WAVE3.md` — the
  three waves: Mancala **playable end-to-end** (full game + win +
  restart), CPU Stats real modeled data with `MINIANDROID_SYSFS_MODEL=1`,
  AnotherMonitor 8→6→**4 events** (full onCreate executes; meminfo
  parsed via the F-W3-PROC /proc FILE channel; PopupWindow +
  getProcessMemoryInfo + split-regex + service-timing laws), DroidTop
  15→13 with the popup menu FIXED (stable; the app-owned d.b chain is
  recorded). Wave-4 queue: the per-pid `/proc/<pid>/*` family,
  AnotherMonitor pc=1778 view-field layer, CPU Stats' timed sampler,
  the DroidTop d.b chain.
- `evidence/session18/appcampaign/stress5/S18M_PHASE5_STRESS_REPORT.md`
  — four more candidates pinned with first-run signatures: Loop
  Habit Tracker #674 (24 ev, timestamps/Room chain), Markor #655
  (14 ev, Material bottom-nav chain), Shattered Pixel Dungeon #671
  (6 ev, libGDX launcher), Minos #617 (2 ev, ZERO drift vs baseline +
  the refined S27-W5 copy-fallthrough root).
- S18-FU1 dormant-monolith drift; S18-FU2 real multidex corpus APK;
  apktool + retrace missing (guidance emitted) — all non-blocking,
  recorded.

## 6. Test and build procedures

- Build: `cd miniandroid && make -j2 all` (full ~400s on 2 cores;
  incremental single-TU ~26-44s; the no-op law ~1s).
- Focused gates: `tests/s18_tracker_release2_laws_test` (18/18),
  `tests/s16f_resource_trace_reliability_test` (15/15).
- App runs: `./build/miniandroid run -o <out> [--tap x,y]…
  [--ime-submit <text>]… [--dump-view-tree] [--dump-api-trace]
  [--trace] --max-seconds N <apk>` — NEW `--ime-submit` (repeatable)
  drives console-app input; `--dump-view-tree` is the authoritative UI
  state artifact.
- `make test-all` is NOT disk-feasible in the standard sandbox
  (rootfs ~10GB vs ~40×113MB test binaries — the 2026-12-10 disk-full
  corrupted worktree files; they were restored from HEAD; run test
  binaries selectively instead).

## 7. Evidence requirements

Every result: exact APK identity (SHA-256), binary lineage, the
reproduction command, the artifacts (traces/screenshots/view-trees),
before/after, and the status vocabulary: IMPLEMENTED / TESTED /
OBSERVED / PARTIAL / BLOCKED / PENDING — implementation and validation
are SEPARATE claims. Store under `evidence/<lane>/` (force-add; the
evidence tree is gitignored by default).

## 8. Outstanding tasks (the prioritized backlog)

P0 lanes (see #770 for the full registry): LAYOUT-GEOMETRY-001 family
(#759/#699/#696-704: layout_gravity, setRotation→framebuffer,
textStyle/setTypeface, setAlpha draw, measure-const, ellipsize,
TableLayout column law #713/#725), S188 phases (#541/#547/#548/#553),
the app campaigns (#762 Opera Mini, #761 X-plore, #765 VLC, #763
Telegram, #766 Mancala — now playable, #758, #748), #769 the four
known regression signatures, and the 43-issue "next simple app/game"
queue (#661-674…). Priorities: shared-runtime causes first (the
LAYOUT-GEOMETRY family is one mission charter), then per-app gaps.

## 9. Rules for updating existing Issues

The no-duplicate law: comment on the EXISTING issue; never open a
duplicate. Read the issue first; cite the comment you answer.

## 10. Rules for preserving unfinished work

At every handoff: preserve uncommitted work (WIP commit on your branch
or a patch), record state in your Issue, link the evidence. Sandbox
recycles are REAL (this session lost and recovered the whole worktree
via the recovery bundle + fresh clone — the recovery protocol works;
keep the bundles current when making release-scale changes).

## 11. Rules for reporting blocked work

Name the blocker precisely (credential/tool/disk/knowledge), the
evidence you have, the exact owner action needed — as this campaign
did for the publication blocker (now resolved).

## 12. The operating contract

Start from the canonical baseline · use an existing Issue as the work
record · inspect before creating · preserve at every handoff · report
concrete commits + test evidence · never report theoretical success as
tested · keep the original Issue updated · identify blockers
explicitly.

## 13. v0.0.7.1 migration (the current active step)

- **Baseline:** `main` @ the `v0.0.7.1` tag. Exact identities: the binary
  was built from release-documentation commit
  `46d7151562337eabf024899339876f2505370f02` (the `--version` commit);
  the tag sits on the manifest/evidence delta commit on top of it (the
  documented self-reference law). Artifact:
  `MiniAndroid-v0.0.7.1-linux-x64.tar.gz`, SHA-256
  `e90a3a9066a12e410aa2cee27003fb0db034a36716d3fb0c18ef42192578901a`
  (5,173,819 bytes; build-id `cc298201…`; x86-64; build = clean
  `make -j2`, g++ 14.2.0, 402 s).
- **Release URL:**
  `https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/releases`
  (tag `v0.0.7.1`, codename BANTAM).
- **Build instructions:** `miniandroid/docs/BUILD_AND_RUNTIME_DIAGNOSTICS.md`
  + the release tarball's `README.txt` (the supported production build is
  `make -j2 all` from `miniandroid/`; the packaged binary is the stripped
  release artifact, Linux x86_64 only).
- **Test evidence locations:** focused gates
  `tests/s18_tracker_release2_laws_test` (18/18) +
  `tests/s16f_resource_trace_reliability_test` (15/15) — both re-run at
  the release build; the pinned 4-APK matrix re-run with ZERO signature
  drift on all four apps (evidence comparison in
  `miniandroid/docs/RELEASE_v0.0.7.1.md` §I); machine-readable build
  evidence `docs/releases/RELEASE_MANIFEST.json`.
- **Known limitations:** §5 above + the wave-4 queue + #769 four known
  regression signatures + S18-FU1/FU2 (the release never hides them —
  see `miniandroid/docs/RELEASE_v0.0.7.1.md` §G). ARM is NOT SUPPORTED /
  NOT VALIDATED in v0.0.7.1 (§H of the release doc).
- **Migration steps for every secondary coder:** (1) preserve your
  current unfinished work FIRST (WIP commit or patch on your branch,
  per §10); (2) comment your state in your Issue; (3) branch off the
  v0.0.7.1 baseline on `main`; (4) follow
  `docs/CODER_MIGRATION_PROTOCOL.md` §3–§4 and acknowledge in your
  Issue row of `docs/MIGRATION_REGISTRY.md`; (5) NEVER develop against
  stale branches (the superseded lanes are classified in the registry).
  Do not wait for Wave 4 — migrate now; the wave-4 queue is the work
  list AFTER migration.

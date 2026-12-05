# ENGINEERING UNRESOLVED GAPS — precise failing boundaries

> Each gap: what fails, WHERE (first failing boundary), what was tried, what NOT to do, next action.

## G1. DroidTop rows = 0 (the epic; T9-M07 / ENG-001) — IN PROGRESS

**Stage-by-stage receipt chain (2026-12-04 session, engine 808/809/810/811):**

| # | Stage | Status |
|---|---|---|
| 1 | su-session 77-script chain serves /proc/stat+meminfo+ps | GREEN (readlines 31-32, markers 1..3) |
| 2 | App's root/prefs gate reads SharedPreferences | GREEN (F-NEW-801c serves defaults; handled_heap=0 → defaults) |
| 3 | setAdapter fires | GREEN (C102 ×1) |
| 4 | Lb/b;<clinit> newKeySet mint | GREEN (F-NEW-809 receipt; was `<unset>` → field null) |
| 5 | MainActivity.onCreate survives | **GREEN as of 811** (APP BOUNDARY unwind 0; was 2) |
| 6 | Loader thread (Lb/V0;.run) cycles without dying | GREEN (2618 cycles; was killed by getApplicationIcon null NPE → F-NEW-810 serves 3 icons) |
| 7 | Sort chain (k1 → Comparator.reversed → j1) | GREEN (F-NEW-811 ×40 reversed receipts; was null NPE) |
| 8 | notify chain fires | **GREEN as of F-NEW-812** — the notify invoke reached the active dispatcher (ENG-001-PROBE ×12) but died silently before the bridge (ODR duplicate try_recursive_invoke in engine.cpp AND engine_core.cpp — same trap as 808); the 812 arm now materializes |
| 9 | C102 count>0 → getView → rows | **GREEN — rows=8 materialized** (S191 rematerialize count=8 rows=8 inflated_total=8, RecycleBin reuse 0→8); NEW FACE `744e6b62`×2 → `5598108f`×12; frame-inspected: 8 real /proc rows (init PID 1, kworker, zygote64, system_server, surfaceflinger...) with letter chips — DroidTop renders REAL process rows |
| 10 | Row data refinement | **GREEN (F-NEW-813+817+818b, 2026-12-05)** — names REAL (813), mem = rss×pagesize with live MB values (817: Os.sysconf law — the missing OsConstants/_SC_PAGESIZE synthesis made pagesize=0; 818: kernel-plausible process table), cpu% chips compute real Δproc/Δelapsed (816→818b: clock-derived tick + quarter-core shares; 0.0-112% band). REMAINING (cosmetic): exact % calibration vs the app's internal sampling period (1.5× scale factor documented — grep cadence vs app-measured period) |

**Root causes fixed this session (all shared runtime laws, zero app hacks):**
- F-NEW-808: platform-CHM mint redirect (newKeySet + 0-arg keySet) existed ONLY in the dormant
  `try_recursive_invoke` copy (engine_invoke.cpp); the ACTIVE dispatcher (engine.cpp) never had it
  — the 807 commit silently never executed (split-TU duplicate-implementation trap, ARCHITECTURE_MAP §2).
- F-NEW-809(+b): bridge had NO newKeySet handler at all (807/808 only ROUTED the call; nothing
  ANSWERED it) → sput stored `<unset>` → Lb/b;.b null forever → F447 NPE at Lb/b;.a unit 41.
- F-NEW-810: PackageManager.getApplicationIcon had no law → null → Kotlin Intrinsics killed the
  loader thread before the icon-cache put and row fill.
- F-NEW-811: Comparator.reversed()/compare() had no law on ANY dispatch layer → the UI-update chain
  (Lb/U0;.run → MainActivity.b → n) died at the sort chain.

**Next:** trace what populates the monitor set (v10) and why the gate stays closed; the
Lb/a;.valueOf("") IAE (deferred, caught) and Lb/z0;->q IGET-MISS are suspects inside the fill path.

- Known: setAdapter FIRES (C102 ×1), notify chain armed (752f), materializer works (notepad=5 rows
  via real getView). count=0 is HONEST: DroidTop (a root task manager) populates rows only after its
  77-script su session succeeds AND its own permission gate passes.
- Boundary: the su-grant acceptance step inside app bytecode between the su session and the adapter
  data fill. Receipt chain to produce: su script chain completion → app's grant decision point →
  first /proc/stat parse into app model → model size>0 → notify → C102 count>0 → getView → rows.
- Do NOT hardcode a screenshot or fake rows (mandate C1).
- Next: trace DroidTop's own root-check bytecode (the "no root" badge path) and serve the exact
  token/response its checker expects from the shell channel; then C102 count>0; new face hash.

## G2. F7 animation visible (PARTIAL)

- Math verified (anim_exec_law.h 13/13, reproduces #756 receipts ±0.15°). Missing seams:
  (a) ViewNode attach wiring in android_shadows (startAnimation/clearAnimation laws),
  (b) per-frame renderer hook applying anim_exec_rotation inside draw_quad,
  (c) probe APK (fillfix.apk design from #756) to observe end-state hold.
- Constraint from #756 thread: the real #756/#754 patch stack exists only as SHA-listed
  attachments that are auth-gated (warn_inaccessible_attachments) — integrate from issue TEXT, not
  artifacts, until download unblocks.

## G3. #751 GL compositing (OBSERVED, unverified fix)

- Owner-side analysis: half-tree + 0 pump, walk-state entanglement (deeper than first assumed).
- Patch #36 (15-WAVE5-GLZ2b-composite-underlay) unreachable. NO GL change lands here without a
  minimal repro first: bouncy vc43, 8 frames, no black/white alternation (T9-M15). 
- Do NOT blind-fix GL.

## G4. F10 reconciliation (two implementations exist)

- Ours (LANDED): half-a = 194 authoritative R$color IDs; half-b (ARGB routing) PENDING.
- #755 coder's claim: 16-entry legacy palette + 0x01-package routing in layout inflater,
  "FIXED + MATRIX-PROVEN", local-only, patch on #756 artifacts (unreachable).
- Plan: when artifacts accessible → diff both, keep the shared-law union (194 IDs is a superset of
  16; package-routing is an orthogonal dispatcher concern), single table, one law. Until then half-b
  proceeds from android-all.jar resources.arsc (fixture restore in CATALOG).

## G5. Publication channel (BLOCKED, three-way)

- Our stored PAT: 401 TOKEN_EXPIRED. Owner token: Contents:write 403 (their own session-5 note).
- #754 artifacts (15-patch stack + F7/F6 + GL): `warn_inaccessible_attachments` — cannot download
  without auth. ⇒ integration of #754's stack is BLOCKED at artifact access, not at will.
- Next: owner provisions PAT (Contents:write + Issues:write, fine-grained) OR pushes themselves;
  protocol §3/§4 then applies verbatim.

## G6. Unreachable sources (cannot verify or implement from text alone)

- #597 OpenCalc (commits 2bb50d0/d542f42): objects missing locally+remotely, no artifact reachable
  → floatValue law BLOCKED (no source).
- #745 Coder-06 F-NEW-762: patch bundle unreachable → BLOCKED.
- S12 originals for 814/815/816: unreachable; 814/815 self-implemented from root-cause description
  and verified; 816 verified ALREADY-ON-MAIN (F-NEW-802) — S12 claim superseded.

## G7. Windows PE build (PARTIAL)

- Proven: split-TU compile of io_lang (-c → pe-x86-64 .o). Missing: dependency libs (zlib/png/
  freetype/harfbuzz/fribidi/webp/jpeg × mingw), full split-TU link to miniandroid.exe, --help run.
- Toolchain: tools/mdebs/*.deb committed; extraction tree tools/mingw-root/ on disk (gitignored).

## G8. spy interactive GAP

- Known gap in r9 spy interactive flow; tolerated as non-regression. Not yet root-caused — audit
  queued (BACKLOG ENG-092).

## G9. CPU Stats first row (empty box + 0 MHz)

- Root: missing /proc/cpuinfo + cpufreq arms (before-screenshot archived in ac5beb2cf evidence).
- Next: implement /proc/cpuinfo + cpufreq law arms feeding both CPU Stats and DroidTop from ONE
  source (ARCHITECTURE_MAP §5 single-authority rule).

## G10. Manifest/gate honesty rules (process gap, permanent)

- "committed" ≠ "exported"; count mismatches must be reconciled in LEDGER (was: 11 committed vs 12
  exported). Every wall claim re-verified in the CURRENT sandbox before reuse.

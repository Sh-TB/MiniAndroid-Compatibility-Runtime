# REAL_APK_FAILURE_EXPERIMENT — S17 Release 1 (the Phase F proof)

Subject: real, pinned APKs. No synthetic probe apps, no instrumented
hostile inputs, no fabricated events — the failures are the runtime's
own natural behavior on these apps, and every claim below was OBSERVED
and is reproducible from the recorded artifacts.

## Setup (all OBSERVED)

- Tree: branch s16 @ b8039c21 + S17 changes (ExecutionFailureTrace +
  extdiag tools); binary rebuilt, `make -j2` rc=0.
- App A (debug-info present): `org.anothermonitor_10.apk`
  SHA-256 `95fa902b33221488b3a76950bbe402cd4fe503727dcd54a5d3fa38b988c3bfb3`.
- App B (R8-minified, debug info stripped): `droidtop-v1.12.apk`
  SHA-256 `b9877c08009bd90abc80876fdf278209c281c5618773edd4230d02d9c235a3a1`.
- Command: `./build/miniandroid run --trace-live -o <out> <apk>`
- Artifacts: `evidence/session17/exec_trace_*.jsonl`,
  `evidence/session17/failure_context_*/` (full JSON + readable reports,
  baksmali smali trees, jadx sources — every intermediate preserved).

## The 9 required proofs

| # | required proof | result | label |
|---|---|---|---|
| 1 | APK and DEX identity recorded | APK SHA-256 in every report; `dex_path` on every event; defining DEX located by androguard scan (classes.dex, EXACT) | OBSERVED |
| 2 | Runtime identifies the failing class and method | App A: `Landroidx/core/app/NotificationCompat$BigTextStyle;->apply` (NPE at the `bigText` call). App B: `Lj/d;->b` (athrow null-check helper) | OBSERVED |
| 3 | Correct DEX PC reported | App A: pc=23 (0x17) = `invoke-virtual …bigText` — EXACT instruction-boundary match in baksmali's `--code-offsets` stream, and the NPE message names the same invoked method. App B: pc=11 (0xb) = `throw p0` — EXACT match | OBSERVED |
| 4 | Source line recovered when debug info exists | `.line 2125` covering pc 0x17 → line 2125 [EXACT]; jadx's `/* 2125 */` statement contains the failing `.bigText(this.mBigText)` call — the PC, the .line, and the decompiled statement triangulate on the same original line | OBSERVED |
| 5 | Correct fallback when debug info missing | App B: no `.line` in `j/d.b` → line UNAVAILABLE (nothing fabricated); `.source "SourceFile"` (R8 placeholder) downgraded to UNAVAILABLE by the placeholder law; retrace absent + no mapping.txt → deobfuscated identity UNAVAILABLE | OBSERVED |
| 6 | Complete call chain preserved | App A event 2 call_stack (5 frames, top-first): `BigTextStyle.apply ← NotificationCompatBuilder.build ← NotificationCompat$Builder.build ← ServiceReader.onCreate ← ActivityMain.onCreate` with per-frame descriptors and caller PCs | OBSERVED |
| 7 | First confirmed failure vs last successful operation | App A: last success = `iget-object … mBigText` @0x15 (the field read feeding the call); first failure = the invoke @0x17. The failure EVENT (seq 2) precedes the disposition events (PROPAGATE seq 3) — throw site vs app-boundary distinguished | OBSERVED |
| 8 | Diagnostic report reproducible | 3× fresh runs → `execution_failure_trace.jsonl` byte-identical (SHA-256 `df2a6c9a89bc38dc1ffcc2b7ebf679d11c39c180237895bb8e6b442d028d2f32` ×3); the workflow re-runs are deterministic (pinned tool versions) | OBSERVED |
| 9 | NORMAL mode no meaningful regression | 0.563 s vs 0.564 s mean (3× each) = +0.18%, within ±0.2% run noise; the instrument only fires on exceptions (8 events in App A) | OBSERVED |

## The failure story a developer actually sees (App A, readable form)

```
FAILING CLASS  : Landroidx/core/app/NotificationCompat$BigTextStyle;
FAILING METHOD : apply
DEX PC         : 23 (0x17)
    @0x0015 line 2124 iget-object v0, …->mBigText:Ljava/lang/CharSequence;  <-- last success
    @0x0017 line 2125 invoke-virtual {p1, v0}, …Notification$BigTextStyle;->bigText(…)  <-- FAILURE PC
SOURCE LINE : 2125 [EXACT]
SOURCE FILE : NotificationCompat.java [EXACT]
/* 2125 */ Notification.BigTextStyle … .setBigContentTitle(this.mBigContentTitle).bigText(this.mBigText);
```

Root-cause reading (correlation, not runtime fact): the app built a
notification with a BigTextStyle; the runtime's
`Notification$BigTextStyle.bigText` shadow answered null, and the NEXT
invoke on that null receiver threw the NPE at the exact call site —
a framework-shadow coverage gap surfaced as an app-code PC.

## Non-goal honored

No claim of "source-level accuracy from a JADX screenshot": the line
claim comes from baksmali's DEX-debug-info decode anchored at the
runtime's PC; jadx is only the RECONSTRUCTED context layer. The PC
claim itself is validated against the disassembly (exact boundary
match), which is the strongest correlation the DEX format permits.

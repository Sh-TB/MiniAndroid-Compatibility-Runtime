# [MAIN-CODER][#720] ENG-002 COMPLETE — DroidTop process rows now show names + live mem + computed cpu% — COMMENT PAYLOAD (PUBLICATION_PENDING)

> Target: issue #720 (the ENG-002/G9 tracker). Status: PUBLICATION_PENDING (token expired 401; publish verbatim when an Issues:write token exists, then record id/url in ENGINEERING_PUBLICATION_STATUS). Date: 2026-12-05. Local main at commit f99b15c78.

## What landed (F-NEW-816/817/818 + 818b, one session, evidence-first)

**Symptom → root cause → law (all three row-data defects of the DroidTop corpus):**

1. **mem "0K"** — the app computes `rss_pages × Os.sysconf(_SC_PAGESIZE)`. The engine had NO `android.system.Os`/`OsConstants` support at all: the sget of `_SC_PAGESIZE` fell to the INT-sget typed-default arm, answered **0 and cached it**, and `Os.sysconf` hit the S186I stub → 0 → `rss×0`. Model evidence: `z0.k` (=row mem long) = 0 while `z0.j` (vsize, stat field 23) parsed fine — the rss source was NOT the stat line.
   - F-NEW-817: OsConstants synthesis in the LIVE `framework_static_int` copy (dalvik_opcodes_invoke.cpp — the dalvik_engine.cpp twin is file-static/dead, ODR) + a consult arm in the INT-sget miss tail BEFORE the typed-default answers (the R500 pattern) + the `Os.sysconf` law in `bridge_domain_io_lang` (the proven-live dispatch domain). PAGESIZE=39→4096, CLK_TCK=40→100, NPROCESSORS 96/97→4, unknown name → -1 (bionic EINVAL semantics, nothing fabricated).

2. **cpu% "?" then "inf?"** — the su-channel procfs serving used the tick **frozen in the stream asset name** (the session starts once, every sample re-read the same sealed tick) → Δproc=Δtotal=0 → NaN "?" (first symptom). A per-read counter (rev1) then produced Δproc>0 with Δtotal=0 → "inf?" chips. F-NEW-816→818: the tick is now derived from the ONE device clock (`device_now_ms/10`, clk_tck=100), and F-NEW-818b caps per-process consumption at a quarter-core share (kernel law: ≤1 tick per tick per core) — chips render computed percentages in a 0–112% band.

3. **Row magnitudes** — F-NEW-818: one shared synthetic process table (kernel-plausible vsz/rss: init 5M, kworker 1M, zygote64 40M, system_server 120M, surfaceflinger 20M, launcher3 50M, systemui 60M, droidtop 45M) drives the 802 stat / 803 grep-prefixed / 815 statm arms consistently.

**Frame-verified end state:** all 8 rows show real names (F-NEW-813, PID↔name mapping independently confirmed against the ps/stat table: 312=com.android.systemui, 277=com.android.launcher3, 429=io.github.xtratter.droidtop), live mem MB column, computed cpu% chips. Deterministic pin: `744e6b62`×2 → `5f5792c8`×2 → `4c31ce80`×2 → `09c74dd4`×8.

**Walls (zero regression):** notepad `894a69b0`×6 GREEN, lrceditor GREEN, r6 (CPU Stats) byte-identical to the committed control (main face `581933d4` exact). One r6 hazard was environmental, not code: `cpustats_26.apk` was lost in the 2026-12-05 sandbox recycle — re-downloaded from the documented source (F-Droid `jp.takke.cpustats_26`), after which the wall reproduced the control byte-wise.

## Honest remainders

- cpu% exact calibration: a documented constant scale factor (~1.5×) between the grep-sampling cadence (virtual clock) and the app's internally measured sampling period; values are real computations over the served kernel-format data, not constants.
- G9 (CPU Stats first-row 0 MHz / cpufreq arms) stays OPEN — ENG-002 covered the DroidTop row-data half only.
- ENG-117 (Tetris tick-drift): reproduced exactly (cycle 4 / frame 203 / locks=7); tick source identified (postDelayed(420ms) re-arm chain); tap/tick interleaving analysis queued — tracked in the backlog, no fix claimed.
- Publication state unchanged: three blockades (TOKEN_EXPIRED 401 per A1 single-try, owner-side Contents:write 403, auth-gated artifacts); payloads accumulate in docs/pending_comments/ (now 7 files).

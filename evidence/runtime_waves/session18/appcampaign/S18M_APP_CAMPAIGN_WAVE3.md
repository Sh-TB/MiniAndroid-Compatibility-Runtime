# S18m — Real-Application Campaign, Wave 3 (2026-12-10, same campaign day)

Waves 1-2: `S18M_APP_CAMPAIGN_WAVE1.md` (Mancala playable, CPU Stats real
freq data), `S18M_APP_CAMPAIGN_WAVE2.md` (Notification BigTextStyle +
PopupMenu). Wave 3 was the queued frontier: the /proc model family, the
service-callback timing — plus FOUR in-flight shared discoveries caught
live and fixed on the same binary lineage. Binary: `build/miniandroid`
SHA-256 `ce742ab6677adf4d8469d6a617a75972f21df27f656eebfec88ad066d86cd948`
(wave-3 lineage; focused gates green after EVERY build).

## Fixes (all generic bridge laws — zero app knowledge)

| Fix | File | Law |
|---|---|---|
| F-W3-PROC — the /proc FILE channel | `src/storage/proc_model_law.h` (new) + `src/storage/data_root.{h,cpp}` | The file-open counterpart of the f752 su-script snapshot law: `/proc/{stat,meminfo,loadavg,uptime}` resolve (env-gated `MINIANDROID_SYSFS_MODEL`, the same virtual8 profile switch) to a FRESH deterministic per-tick snapshot at `<root>/proc/<leaf>.<tick>` (PathCategory::PROC_VIRTUAL). Same meminfo formulas as `meminfo_law.h`; the /proc/stat base shape (b = 4703·mul + t·Δ) and intr/ctxt tail verbatim from f752 — both channels answer the SAME device identity. Everything else /proc stays DENIED (the honest face). |
| F-W3-SVCTIMING — the bind-delivery split | `src/dex/dalvik_bridge_domain_android_core.cpp`, `dalvik_engine_impl.h`, `dalvik_opcodes_invoke.cpp`, `src/runtime/execution_engine.cpp` | AOSP LoadedApk.ServiceDispatcher NEVER calls onServiceConnected inline at bindService — it POSTS a RunConnection to the main looper, so the callback lands AFTER the current main-thread frame. The old inline delivery fired it mid-Activity.onCreate BEFORE findViewById assigned the view fields. Split: `c7_run_bind` (ONE onBind per bring-up — `bind_ran`; every connection gets the SAME retained binder), `c7_deliver_conn` (null binder → no delivery, AOSP law), `flush_deferred_service_connections` (bounded 16-round FIFO flush at every looper-drain point: post-onCreate, ime-submit, frame-sequence, tap drain, and the NEW phase-B pre-click drain). |
| F-W3-SPLIT — String.split regex subset | `src/dex/dalvik_bridge_domain_io_lang.cpp` (all THREE live split arms + the shared helper) | OpenJDK String.split(String) is `Pattern.compile(regex).split(this, 0)` — a REGEX API. The law covered literal/empty/`\Q-\E` delimiters only; the corpus's whitespace-run forms (`"\s+"`, `" +"`, `"[ \t]+"`) never matched the literal find and answered ONE whole-string element → callers' `parts[1]` AIOOBE (live face: AnotherMonitor ServiceReader.read pc=340 parsing the /proc model's meminfo; DEX string table carries `"\s+"` and `" +"`). Bounded subset: a PURE whitespace-class delimiter splits on its chars (a `+` quantifier = maximal runs); everything else keeps the literal law. |
| F-W3-PROCMEM — getProcessMemoryInfo | `src/dex/dalvik_bridge_domain_app_runtime.cpp` | AOSP `ActivityManager.getProcessMemoryInfo(int[])` → `Debug.MemoryInfo[]`. The fail-soft null default left AnotherMonitor's `amMI` NULL (onCreate pc=98) → read() pc=508 `amMI[i].getTotalPrivateDirty` "read from null array". Values from the ONE meminfo authority (meminfo_law.h) with the SAME user-dominant split as the /proc/stat law (dalvik 3/4, native 1/8, other = rest); deterministic per tick, clearly virtualized. Plus the `Debug$MemoryInfo` getter family (getTotalPrivateDirty & siblings) answering the stored fields. |
| F-W3-POPUPWIN — the PopupWindow family | `src/dex/dalvik_bridge_domain_ui_graphics.cpp` | NO PopupWindow arm existed: `new PopupWindow(contentView, w, h)` never stored the content view, so `getContentView()` answered the void-tail NULL and AnotherMonitor onCreate pc=719 (`getContentView().setOnKeyListener(...)`) NPE'd — the ROOT of the remaining domino chain (setIconRecording's null SeekBar + setTextLabelCPU's null TextView were fields the DERAILED onCreate never assigned). Family: ctor (type-driven contentView + w/h), setContentView/getContentView, the setter family (animationStyle/backgroundDrawable/focusable/outsideTouchable/touchable/dismissListener/width/height), show/showAtLocation/showAsDropDown/dismiss/isShowing, update. |

## The four-APK matrix (same methodology; event counts = the exception trace)

| Candidate | before wave 3 | after wave 3 | the delta |
|---|---|---|---|
| AnotherMonitor (#758) | rc=1, 8 events (wave 2) | rc=1, **4 events** | meminfo EACCES GONE (7 lines + EOF read, parsed with the split law); setIconRecording NPE gone at its wave-2 site; $10.onClick ServiceReader-null NPE GONE (connection delivered at the phase-B drain, `[F-W3-SVC] flushed 1`); onCreate now runs to pc=1778+ — the FULL method incl. ViewPropertyAnimator chains — and the storage-permission TOAST renders. Remaining 4: (1) `/proc/1/stat` per-pid EACCES at read pc=663 (app-caught — the per-pid /proc family is the recorded wave-4 follow-up), (2) onCreate pc=1778 `LinearLayout.getLayoutParams` on null (the next view-field layer), (3)+(4) `ActivityMain$29.onClick List.clear` on null + PROPAGATE (downstream of 2). |
| DroidTop (#748) | rc=1, 13 events | rc=0, **13 events** | signature IDENTICAL (zero drift; the app-owned d.b throw chain + enum first-run fallback are the queued wave-4 items). |
| CPU Stats (#599) | rc=0, 3 events | rc=0, **3 events** | signature IDENTICAL (zero drift). Real modeled frequencies still bind (`Core1: 300 MHz [0%] (300 MHz - 2.0 GHz)` — `cpustats_wave3_viewtree.json`), the options menu still inflates. usage% still 0% — the app's timed sampler does not reach its first /proc/stat read inside the launch window even under `--frames` (the sampler's timer/service lifecycle is the recorded next frontier; the F-W3-PROC channel itself is TESTED live via AnotherMonitor's reader). |
| Mancala (#766) | rc=0, 3 events | rc=0, **3 events** | signature IDENTICAL (zero drift); the `--ime-submit` console pipeline re-exercised ×3 (setup prompt + pit-layout screens + move input), full-game wave-1 evidence stands. |

Focused gates after every build of this wave: `s18_tracker_release2_laws_test`
**18/18**, `s16f_resource_trace_reliability_test` **15/15**.

## The wave-4 queue (honest)

1. The per-pid `/proc/<pid>/*` family (AnotherMonitor read pc=663 → the
   serialized single-process model for `/proc/1/stat`).
2. AnotherMonitor onCreate pc=1778 `LinearLayout.getLayoutParams` on a
   null field — one more view-field layer past pc=719; disassembler
   tooling: `dex_disasm.py` (session scripts) — in-repo parity queued.
3. CPU Stats usage% — the app's timed sampler needs the timer/service
   lifecycle driven past the first frame (same family as the reader-thread
   drain laws).
4. The DroidTop `d.b` pc=11 ATHROW ×3 chain + the `b.a.valueOf("")` enum
   first-run fallback (app-owned throws — recorded, wave-2 §).
5. The `String.split` full-regex engine (the bounded subset covers the
   whitespace family; `\d`/alternation classes remain literal-law).

## Status

| Candidate | Launch | Functional test | Defects found | Fix commit | Retest | Status |
|---|---|---|---|---|---|---|
| Mancala #766 | rc=0 | full game (wave 1) + ime-submit re-run | none new | — | zero drift ×2 waves | **TESTED — playable** |
| CPU Stats #599 lane | rc=0 | real modeled freqs + options menu (wave 1) | sampler-timing gap (usage%) | F-W3-PROC (channel) | zero drift; usage% PENDING the sampler driver | **TESTED with env — usage% PENDING** |
| AnotherMonitor #758 | rc=1 | richer deep run: full onCreate (pc→2088), meminfo fully parsed, storage-permission toast renders, seekbar laid out, connection delivered at the drain | 5 shared roots fixed this wave; 2 view-field layers + per-pid /proc remain | this commit | 8→4 events | **PARTIAL — improving (2 waves straight)** |
| DroidTop #748 | rc=0 | popup menu (wave 2); matrix stable | app-owned throws (recorded) | — | 13→13 events (zero drift) | **PARTIAL — stable, wave-4 queued** |

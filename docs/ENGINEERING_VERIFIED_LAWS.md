# ENGINEERING VERIFIED LAWS — catalog with evidence

Format: ID | file(s) | what it does | verification | landed. "Verified" always means evidence
listed here; a law without a receipt/counter/test row is NOT verified.

## TWOAPP wave laws (DroidTop family)

| Law | File | Effect | Verification |
|---|---|---|---|
| F-NEW-750 HandlerThread | ui_graphics | init/start/getLooper/quit/getThreadId; serialized-counter counterpart=main Looper | law-received ×3; ticks 14×/12 frames; EXP090 queue drains ×495 |
| F-NEW-751 CopyOnWriteArrayList | jdk domain | joined to S24 list model + addIfAbsent scan-append | S186I stub receipt eliminated |
| F-NEW-752 ProcessBuilder/Process | io_lang | ctor argv capture (array/string/list), config methods return `this` (AOSP chain — measured: `void` broke chained `.start()`), start mints Process + seals procfs snapshot | chained start() unblocked; receipts |
| F-NEW-752b virtual_proc_snapshot | io_lang | /proc/stat, meminfo, loadavg, uptime, ps as pure functions of sealed tick | readLine returns real snapshots per tick |
| F-NEW-752c Process stdin channel | io_lang | real getOutputStream stream + __pb_owner__ stamp + Writer-wrapper ownership propagation + write(String) capture | receipts owned=yes stdin_len=55 |
| F-NEW-752d lazy live-command resolution | invoke-layer readLine | TRUE dispatch layer (invoke-direct early-intercept + invoke-virtual both precede the bridge) | only invoke-layer copy of 3 runs |
| F-NEW-752e shell-script interpreter | io_lang | multi-line script eval, exec-prefix strip, id -u=10090→0 (TWOAPP-7 correction: uid=0(root)), printf bare-token markers, /proc/ps/top delegation, echo/which | DroidTop 77-script su-session chain advances |
| F-NEW-752f generic adapter notification | ui_graphics | semantic gate (memoized is_subclass_of on DEX superclass chain) for notifyDataSetChanged/Invalidated on ANY BaseAdapter subclass; body=materialize_adapter_rows_for | notepad setAdapter count=5 materialized=5 via app's real getView |
| F-NEW-752g plain-Activity findViewById | invoke-layer + dual bridge copies | arm no longer appcompat-gated; ActivityShadow.find_by_android_id | DroidTop face progress f6464a6e→b7d73a91 |
| F-NEW-752h Context.getString forward | bridge | F-136 owned Resources receivers only; verbatim forward | 241 calls; fresh-receiver → ARSC (F-655) |
| F-NEW-752i CASE_INSENSITIVE_ORDER sget | k1 <clinit> | heap Comparator marker + static_key identity cache | killed Kotlin Intrinsics NPE at caller_pc=192 |

## Recovery-session laws (S12/754/755/756 lineage, am'd 2026-12-04)

| Law | File | Effect | Verification |
|---|---|---|---|
| F-NEW-815 indexed add gate | list_indexed_add_law.h + jdk.cpp:910 | List.add(int,E) rejects STRING_REF at index position (was storing int 0) | 14/14 law tests + wall |
| F-NEW-814 getMemoryInfo | meminfo_law.h (single authority) + ActivityManager.getMemoryInfo producer | formulas verbatim from f752 law | 13/13 tests + wall |
| F-NEW-816 per-PID /proc/stat | F-NEW-802 dual-channel law | ALREADY on main (TWOAPP-8 WAVE-2b) — S12 duplicate claim SUPERSEDED | issue-verified |
| F10 half-a | framework R$color parse | 194 authoritative android.R$color IDs into active table | rc=0 + DT run |
| F754-P1 prefs durability | shared_prefs.cpp saveToFile | O_TRUNC→write→MA_FSYNC(fd)→close→rename→fsync(parent dir) (AOSP AtomicFile law); Windows=_commit | rc=0 + np anchor byte-stable; durability semantics itself not crash-testable (honest: no TESTED claim) |
| F754-P3 SQLite nesting | sqlite_shadow.cpp | tx_depth law: nested begin JOINS outer (depth++), only OUTERMOST end commits/rolls back, unbalanced end = loud no-op; inTransaction = depth>0 | rc=0 + DT wall byte-stable |
| F7 core math | anim_exec_law.h + t9_anim_exec_test | ViewAnimState, phase machine BEFORE_OFFSET/RUNNING/ENDED_FILL/ENDED_NOFILL (AOSP getTransformation + fill convention), linear interp; fillAfter=true HOLDS final transform (#753 defect) | 13/13 unit; reproduces #756 published interpolation receipts 6.3/33.3/60.3/87.3° (0→90 @1000ms) ±0.15° |

## CPU Spy / Stats → AnotherMonitor laws (on remote ac5beb2cf, CS-SPY series)

| Law | Effect | Verification |
|---|---|---|
| F-NEW-753(+b) getProcessMemoryInfo + Debug$MemoryInfo object law + fill law | AnotherMonitor memory panel lit | face 9f59c6c6→`8c209f4b`×3 deterministic; "5,998,400kB" rendered via app's own bytecode |
| 754-law DecimalFormat | java.text.DecimalFormat pattern interpretation | receipts in CS-SPY-8 |
| F-NEW-755..760 | List.add(int,E) element-type law, ViewStub, /proc/<pid>/stat advancing counters, ViewPropertyAnimator, app-class collision gate (ServiceReader vs java.io.Reader), advancing model freshness | AnotherMonitor 152 NPE → 0 uncaught; face `ab7f77ea`×3; walls: s742=15/15, s751=13/13, f714=9/9, s647=15/17, test-all=67/68 |

## DeviceMetrics (T9-M03, #752)

override_device_screen() + MINIANDROID_SCREEN env (px+dp reversible) wired into main.cpp cmd_run;
both hardcoded arms read device_config. 13/13 tests; 720x1280 frame receipt; default walls byte-identical.

## Verification conventions

- "wall byte-stable" = the pinned face hashes in REGRESSION_CATALOG unchanged, compared byte-wise.
- Every law must emit a receipt counter; a law with 0 receipts at its claimed layer is dead code
  (wrong layer — see ARCHITECTURE_MAP §2).
- Windows specifics always recorded separately (PE ≠ Linux evidence).

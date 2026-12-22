# M48 — THE #758 F-884R PROCESS-TABLE RECOVERY WAVE: the per-pid /proc channel, battery member #107, zero corpus side-effects

## Campaign Report — Session 2026-12-22 (the M47 exit's entry points)

**Mission (the owner's standing directive):** go back to every issue that was
read but not completed and complete its information — the M47 exit named the
#758 F-884 recovery decision (re-port from S43 documentation vs re-derive)
+ the resume-yield gap as this lane's next entry.

**Phase 0 — the M47 claims independently verified first:**
- origin/main == `3524f600` (API read-back, live) == the local HEAD; tree
  clean. The M45/M46/M47 lineage is safely on the real GitHub remote.
- All 14 campaign publications read back: the 8 M46/M47 comment IDs verified
  attached-issue + body-length; the M45 six (#387/#599/#616/#638/#754/#769)
  verified (the #599 M46 comment via direct ID — the issue-listing "miss"
  was pagination only). #769 closed (the four regressions fixed, evidence on
  the record); the other five stay open for the owner's close decision.
- The build tree survived on the rootfs (the binary answers v0.0.7.1; the
  M47 DecimalFormat law verified present — the version stamp is the
  clone-time value, an incremental-build artifact, cosmetic).
- The durable archive `/tmp/my-project` intact: the 36-item corpus cache,
  the 106-test battery list, the token (never printed/committed).

**The recovery decision (the M47 entry question) — RE-DERIVE.** The S43
coder-06 integration tree `ea638896` does not exist in this repo's history
(or the m46 archive's), and the S43 documentation is the Compose upstream
sources (`upstream/s43/` = datastore/runtime/ui jars), not the F-884
implementation. Re-porting is impossible; the law is re-derived from (a) the
APK's own bytecode (the jaredrummler AndroidProcesses library disassembled —
the exact scan shape: `File("/proc").listFiles()` → arraylength pc=16, no
null check), (b) the library's upstream source (jaredrummler/AndroidProcesses
master, fetched and pinned: the AndroidAppProcess gate chain —
PROCESS_NAME_PATTERN + `new File("/data/data", pkg).exists()` + the
SYS_SUPPORTS_SCHEDGROUPS fork at `/dev/cpuctl/tasks`), and (c) the ONE
synthetic process table already on main (F-NEW-818, the f818_procs rows the
DroidTop su-shell channel serves).

## 1 — The law (F-NEW-884R, the direct per-pid /proc channel)

Before: `File("/proc").listFiles()` answered **null** → the scan's foreach
NPE'd (ARR-LEN-NULL pc=16, the uncaught journey exception), and every
per-pid open hit the PATH-LAW EACCES face (`/proc/1/stat (open failed:
EACCES)`, ServiceReader.read pc=663).

The law (split-TU-only family — the frozen monolith does not carry the M43+
procfs arms, the F-752b/c/d/e + F-802/815/818 precedent):

1. **The virtual /proc root** (io-lang File arm): `File("/proc").list()/
   listFiles()` answers the ONE table (8 pid directories), every entry
   carrying the FULL path `/proc/<pid>` (a bare name would resolve as a
   relative path into the app sandbox).
2. **The stat faces** (io-lang File-meta arm): `/proc` and `/proc/<table-pid>`
   are directories; `/proc/<table-pid>/{stat,statm,status,cmdline}` are
   world-readable files; NON-table pids keep the absent face
   (`isDirectory(/proc/9999)` → false).
3. **The /data/data stat-through-parent law**: `File("/data/data", pkg).exists()`
   → TRUE for the table's app packages (launcher3, systemui, droidtop) —
   on a real device `/data/data` is drwxrwx--x, so foreign-package dirs ARE
   stat-able through the executable parent; `canRead` stays FALSE (the
   F-NEW-375 foreign-read fence stands). `system_server` (no dot — not an
   app package) keeps exists=false.
4. **The per-pid direct opens** (jdk stream arm): a table pid's served leaf
   registers the SAME `__proc__` asset channel the five global files use
   (a fresh per-open tick); every other /proc/<pid> path keeps the honest
   AOSP FileNotFoundException.
5. **The single-pid body arms** (io-lang, dual-bridge): the loader arm +
   `virtual_proc_snapshot`/`_command` answer ONE pid's row — before the
   F-NEW-802 glob arm (which would answer the whole table for any
   "/proc/…stat" mention). The stat row format is VERBATIM the 802 row
   (utime/stime = the F-818 per-tick formulas), so the direct channel and
   the su-shell channel agree byte-for-byte. The kernel-thread cmdline
   serves an EMPTY body (the honest /proc/<pid>/cmdline of a kernel thread
   — getProcessName falls back to the Stat comm).
6. **`DalvikExecutionEngine::virtual_proc_table_pid`** — the membership
   oracle (declared in the engine impl header, defined beside the table),
   shared by the jdk open arm and the File arms.

**A latent bridge-path clobber fixed with it:** the BufferedReader.readLine
loader's APK-table fallback OVERWROTE the just-cached `__proc__` snapshot
with the (always-empty) APK lookup result — the bridge-reach (invoke-direct)
channel had never actually served a __proc__ body (real apps reach readLine
via invoke-virtual, the invoke-layer path). The APK fallback is now guarded
off for `__proc__` assets and an unresolved-asset empty-answer fallback
guarantees the cache iterator is never end() (the empty-body kernel-thread
face reads clean EOF).

## 2 — The live proof (AnotherMonitor vc10, both run forms)

The journey form (`--max-seconds 25`) and the frames form (`--frames 40`):

| Face | M47 baseline | M48 (this law) |
|---|---|---|
| The scan NPE (ARR-LEN-NULL pc=16) | present, uncaught | **GONE** — the scan enumerates all 8 table pids |
| `/proc/1/stat` (own-pid read, pc=663) | FileNotFoundException EACCES | **served** — `1 (init) S 101 101 … 120 40 …` (130 bytes, per-open tick) |
| Non-app processes (1, 88, 89, 101, 253) | — | filtered by the library's own `NotAndroidAppProcessException` (caught by the scan's handler — the exact real-device semantics) |
| App processes (277, 312, 429) | — | **accepted**: `/proc/277/status` read line-by-line (`Uid: 10277 10277 10277 10277`), `Integer.parseInt("0") → 0` (policy = SCHED_NORMAL → foreground), uid 10277 — the three `AndroidProcesses.log` success calls fire (loggingEnabled=0 gates them, correct) |
| Run verdict | SUCCESS, REAL_APP_CONTENT | **SUCCESS, REAL_APP_CONTENT** (both forms; 2 remaining exceptions are the pre-existing f141 List.clear onClick NPE + the onDestroy SVC-UNBIND — both present in the M47 baseline) |

## 3 — The verification (every gate on the final tree)

| Gate | M47 | M48 (this session) | Verdict |
|---|---|---|---|
| Battery | 106/106 | **107/107** (member #107 = `m48_proc_table_law_test`, 12/12 rows) + check-source-parity PASS | GREW, ALL GREEN |
| 13 anchors | 13/13 MATCH-PIN | **13/13 MATCH-PIN** — every face byte-identical, INCLUDING anothermon10 (`9c6bdb7234879be7`): the process scan does not touch the rendered first screen (the dooz/tictactoe rc=1 budget-timeout shapes unchanged) | REPRODUCED, ZERO SIDE-EFFECTS |
| Dice Roller #616 | MATCH-PIN | **MATCH-PIN `abdac12cf298a0d8`** | REPRODUCED |
| hashlaw2 | 7/7 | **7 PASS** | REPRODUCED |
| FT-21 | survived | **ctor fields survived: list=true who=xmlprobe-ctor** | REPRODUCED |
| Build | RC=0 | **RC=0** (incremental, 0 errors) | SAME CLASS |

**Battery member #107** — `tests/m48_proc_table_law_test.cpp`, 12 rows:
P1 listFiles File[8] (the pc=16 NPE scenario removed), P2 full-path entries
+ isDirectory, P3 the table gate (277 true / 9999 false / /proc true), P4
the direct stat open + readLine, P5 the library parse (fields[0]/[1]/[40]),
P6 the app cmdline, P7 the kernel-thread empty cmdline (EOF at once), P8 the
status Uid line, P9 the /data/data stat-through-parent + canRead-false
fence, P10/P10b the two channels agree byte-for-byte (snapshot(tick) == the
direct readLine at the same ordinal), P11 the membership oracle.

## 4 — The honest boundary

- The **process CHOOSER UI** (the preference the scan populates) is not
  visually exercised by the headless journey run — the scan executes to
  completion and returns the three app processes, but the f141 List.clear
  NPE in `ActivityMain$29.onClick` (pre-existing, present in the M47
  baseline) bounds the process-tab interaction frontier: the click
  handler's own list state is the next lane entry if the owner wants the
  picker flow driven end-to-end.
- `Process.myPid()` still answers 1 (the AM-6 defect, unchanged): the app
  therefore reads pid 1's stat as its "own" — served (init's row),
  deterministic; a realistic myPid is a separate decision.
- The readThread resume-yield gap (the M47 frontier) is UNCHANGED — this
  wave's scope was the F-884 channel only.
- `/proc/<pid>/cgroup` is intentionally NOT served: the library's
  `SYS_SUPPORTS_SCHEDGROUPS` gate reads `new File("/dev/cpuctl/tasks").exists()`
  → false (the DENIED /dev face — an emulator-like device profile), so the
  library takes the Stat/Status branch and never opens cgroup.
- #695: NO new targets executed this session (the wave's budget went to the
  F-884R recovery); the corpus remains 30/50 executed, 20 remaining
  (#643/#644 blocked-at-APK).

## 5 — Publication

- The wave commit (the law + the test + the Makefile registration + this
  evidence bundle) pushed to `main` — clean fast-forward, no force-push.
- Issue comments (read-back byte-verified): **#758** (the F-884R recovery +
  the live proof + the honest frontier), **#387** (the campaign master
  update). No issue closed: the acceptance evidence is on the record for
  the owner's close decision (the M45 rule).

## 6 — Artifacts

- `miniandroid/evidence/m48/logs/battery_final.log` — **107/107**
- `miniandroid/evidence/m48/logs/gates_final.log` + `gates/` — 14/14
  MATCH-PIN + hashlaw2 + FT-21
- `miniandroid/evidence/m48/logs/law/m48_proc_table_law_test.log` — 12/12
- `miniandroid/evidence/m48/logs/am06/{journey,frames40}/` — both-forms
  receipts (the scan live, the per-pid serves, the filtered non-app pids)
- `tests/m48_proc_table_law_test.cpp` — the permanent regression law
  (battery member #107)
- Sandbox-level: `run/m48/**`, `scripts/m48_*.sh` (the verification tooling)

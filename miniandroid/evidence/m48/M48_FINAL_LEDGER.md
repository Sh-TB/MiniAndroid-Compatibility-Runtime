# M48 — FINAL EVIDENCE LEDGER

**Mission:** the #758 F-884 process-table recovery (the M47 exit's entry
question: re-port vs re-derive)
**Session:** 2026-12-22 (M48) · **Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Outcome:** the decision is RE-DERIVE (the S43 tree is absent from every
reachable history — re-porting impossible); the F-NEW-884R per-pid /proc
channel implemented on the ONE synthetic table, the scan NPE + the per-pid
EACCES eliminated in both run forms, a latent bridge-path clobber fixed,
battery member #107 (12/12), every gate green with ZERO corpus side-effects
(all 13 anchors + Dice Roller byte-identical).

## The evidence ledger

| Item | Required evidence | Result | Class |
|---|---|---|---|
| M47 publication survival | origin/main + 14 comment URLs | origin/main == `3524f600` (live API) == local HEAD, tree clean; the 8 M46/M47 comment IDs verified attached+body; the M45 six verified (#599 via direct comment ID — the listing miss was pagination); #769 closed, the rest open | OBSERVED |
| The recovery decision | S43 availability check | `ea638896` absent from this repo AND the m46 archive; `upstream/s43` = Compose sources, not the F-884 implementation → **RE-DERIVE** from the APK bytecode + the library upstream source + the F-818 table | OBSERVED |
| Ground truth | the library's exact call shapes | the jaredrummler AndroidProcesses bytecode disassembled (listFiles → arraylength pc=16; ProcFile.readFile → FileReader(String) → BufferedReader.readLine) + the upstream source pinned (the AndroidAppProcess gate chain, the SYS_SUPPORTS_SCHEDGROUPS fork) | OBSERVED |
| The virtual /proc root | listFiles non-null, the table listing | **File[8]**, full-path entries, isDirectory true (P1/P2) | IMPLEMENTED + TESTED |
| The stat faces + the gate | table-pid dirs, non-table absent | 277 true / 9999 false / /proc true (P3); `/data/data/<app-pkg>` exists true + canRead false (the F-NEW-375 fence stands); system_server false (P9) | IMPLEMENTED + TESTED |
| The per-pid direct opens | stat/statm/status/cmdline served; others FNF | the `__proc__` registration arm (jdk) + the single-pid body arms (loader + snapshot/_command, BEFORE the 802 glob); kernel-thread cmdline = the honest EMPTY body (P4-P8, P10/P10b: the two channels agree byte-for-byte) | IMPLEMENTED + TESTED |
| The bridge-path clobber | the loader cache integrity | the APK-table fallback no longer overwrites `__proc__` entries; the unresolved-asset empty-answer fallback keeps the iterator valid — the latent bug the m48 law test exposed (real apps use the invoke path, which is why it never fired) | IMPLEMENTED + TESTED |
| AM journey (25 s) | the scan executes, no NPE | **GONE**: ARR-LEN-NULL + `/proc/1/stat` EACCES both eliminated; the 5 non-app pids filtered by the library's own NotAndroidAppProcessException; the 3 app processes accepted (Uid 10277, policy 0 → foreground); SUCCESS, REAL_APP_CONTENT | TESTED |
| AM frames40 | the same in the frames form | **0 ARR-LEN-NULL, 0 EACCES**; `/proc/1/stat` served (130 bytes); REAL_APP_CONTENT, rc=0 | TESTED |
| Battery | 107/107 (grew from 106) | **107/107 PASS, 0 FAIL** + check-source-parity PASS | TESTED |
| 13 anchors | MATCH-PIN | **13/13 MATCH-PIN** — every face byte-identical INCLUDING anothermon10 `9c6bdb7234879be7` (the scan does not touch the rendered first screen; the dooz/tictactoe rc=1 budget-timeout shapes unchanged) | TESTED |
| Dice Roller #616 | MATCH-PIN | **`abdac12cf298a0d8` MATCH-PIN** | TESTED |
| hashlaw2 | 7/7 | **7 PASS lines** | TESTED |
| FT-21 | ctor fields survived | **survived: list=true who=xmlprobe-ctor** | TESTED |
| Build | RC=0 | **RC=0** incremental (0 errors; the version stamp is the clone-time value — an incremental-build cosmetic, the M47 law verified present in the binary) | TESTED |
| #695 | new targets | **none this session** (the wave's budget went to the F-884R recovery); 30/50 stands, 20 remaining (#643/#644 blocked-at-APK) | PENDING |
| Remote publication | push + read-back | `3524f600..2de60c10 main -> main` — a clean fast-forward (origin unmoved since the M47 exit); origin/main == `2de60c10` (API + ls-remote verified) | TESTED |

## The issue publications (this session)

| Issue | Topic | URL |
|---|---|---|
| #758 | the F-884R recovery + the live proof + the honest frontier | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/758#issuecomment-7956086690 |
| #387 | the M48 campaign master update | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/387#issuecomment-7956087634 |

Both comments posted 2026-12-22 and read back BYTE-VERIFIED through the API
(attached-issue + full-body equality).

No issue was closed this session (the M45 rule — the acceptance evidence is
on the record for the owner's close decision).

## The honest boundary

- The process-chooser UI interaction is bounded by the pre-existing f141
  `ActivityMain$29.onClick` List.clear NPE (present in the M47 baseline) —
  the scan itself now completes and returns the 3 app processes.
- `Process.myPid()` still answers 1 (AM-6, unchanged): the app reads pid 1's
  stat as its own — served deterministically.
- The readThread resume-yield gap (the M47 frontier) is unchanged.
- `/proc/<pid>/cgroup` intentionally not served (SYS_SUPPORTS_SCHEDGROUPS is
  false on the /dev DENIED face — the Stat/Status branch is the one taken).

## Recovery map for the next session

- Repo: `/home/z/m47repo` @ the pushed M48 HEAD (== origin/main); the build
  tree is live on the rootfs. The durable archive is `/tmp/my-project`.
- Corpus: `/tmp/my-project/apk_cache` (unchanged, 36 items).
- Token: `/home/z/my-project/.github_token` (never printed/committed).
- Next entry points: #695 the remaining 20 targets, #573 the dooz ladder
  (the Navigator-attach ordering gate), #704/#759 LAYOUT-GEOMETRY-001, the
  #758 process-picker interaction lane (the f141 onClick frontier) + the
  resume-yield gap.

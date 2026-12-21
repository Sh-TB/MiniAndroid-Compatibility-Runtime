# M45 — PUBLICATION RECOVERY: the third resurrection, published

## Campaign Report — Session 2026-12-21 (fresh clone @ `21c63732`)

**Mission (the owner's directive):** finish every outstanding M43/M44
publication obligation and ensure the recovered engineering work is safely
present on the actual GitHub remote — do not repeat completed engineering
work unnecessarily, but never assume previous claims without checking.

**The situation this session inherited:** the M44 session (2026-12-21)
resurrected the entire M43 wave from prose as local commits
`f69cf26d` (the law wave) + `270edb5a` (the evidence bundle) on top of
origin/main `21c63732`, verified every recorded outcome — and then the
sandbox recycled AGAIN before the push: the clone, both commits and the
token were lost. The remote stayed at `21c63732`. **Neither M43 nor M44
was ever published.** This session (M45) executed the third resurrection
WITH a working token: the wave re-implemented, every gate re-verified, the
commits pushed, and all six outstanding issue publications delivered with
read-back URLs.

## 1 — Phase 0: the independent recovery

- `git ls-remote`: origin/main == `21c63732` (the M42 exit, 2026-12-20) —
  `f69cf26d`/`270edb5a` NOT on the remote (verified through the API:
  both SHAs answer 404/422). The M44 commits were local-only and lost.
- Fresh shallow clone (depth 20) @ `21c63732`, clean tree.
- The archived pre-recycle workspace (`/tmp/my-project`, snapshot
  2026-12-21 07:03) preserved: the APK corpus (26 APKs incl. the two
  critical pins below), the toolchain, the M43/M44 run evidence trees,
  and every campaign script. **The Dice Roller APK
  (`tech.gaskell.diceroller_1.apk`, SHA-256
  `1b0619d9cba1e816f7ef2434126a2757742770d92fab306596039b41fa4151d1`) and
  the snake APK (`64c1b812…c25 6841` byte-exact) both survived** — the
  M44 session believed the Dice Roller APK purged (F-Droid 404) and could
  not re-test it live; M45 can and did.
- Toolchain restored (aapt2/ecj/r8 + the android-34 stubs jar whose
  root `resources.arsc` is exactly **16,424,688 B — the S168 pin**;
  the archive's older `-i7` jar variant yields 16,390,624 B and was
  rejected), fonts restored, framework-res table extracted.

## 2 — The third resurrection (the same three law families, from the same root-cause documentation)

Re-implemented from `M43_CAMPAIGN_REPORT.md`/`M44_COMPLETION_REPORT.md`
(two source files, zero headers, one new test — the same build-graph delta
both prior sessions recorded):

1. **F-NEW-921 defect 1** (`dalvik_opcodes_invoke.cpp`): the run()
   method-list scan reaches `virtual_methods` (found-flag loop +
   the new `[F921-DIAG] cls=… run_found=1 list=1` receipt — the M42
   scan read `list=-1`).
2. **F-NEW-921 defect 2**: the opcode-size table replaced with the
   dex_format.html ground truth (the const block at 0x12, invoke-kind
   0x6e-0x72/0x74-0x78 = 3, goto/16 = 2, goto/32 = 3) — cross-verified
   against the engine's own interpreter width table (dalvik_interpreter
   AUDIT-M5: the live authority).
3. **F-NEW-921 defect 3**: the loop-head target set counts BACKWARD
   edges only; `fill-array-data` (0x26) joins the switch bail-out.
4. **F-NEW-868 completion**: the loop-shape discriminator input set
   covers all four invoke kinds — invoke-direct (1 site), invoke-static
   (1 site) and the 7 invoke-interface dispatch arms (runtime-first
   exact proto, declared-interface body, F-NEW-814 host retry, F281
   exact name+descriptor chain, F281 interface-hierarchy default, the
   legacy descriptor walk, the F-023 implements-set closure).
5. **F-NEW-752c** (`dalvik_bridge_domain_jdk.cpp`): the direct
   FileInputStream/FileReader open of the five world-readable procfs
   files {/proc/stat, /proc/meminfo, /proc/loadavg, /proc/uptime,
   /proc/cpuinfo} registers the stream under the SAME
   `"__proc__:<path>#<tick>"` snapshot contract the F-NEW-752b su channel
   serves (per-open monotonic tick, deterministic; per-process
   /proc/<pid>/* keeps the honest DENIED face).
6. **The 104th battery law**: `tests/m43_f921_prefix_once_law_test.cpp`
   — a synthetic Thread subclass with the exact law shape (WORK-first
   invoke-static prefix + single backward target + Thread.sleep(J) at
   the tail), drained twice through the REAL `run_thread_start_body`
   path. Eight assertions (A1 prefix-once, A2 one-tick-before-park, A3
   WORK-first classification via the invoke-static arm, A4 loop head at
   the back-edge target, A5 parked-not-dead, A6 prefix-not-re-run on
   resume, A7 one-tick-per-resume, A8 head stable). **8/8 PASS**,
   registered in TEST_LAW.

## 3 — The verification: every recorded outcome reproduced (third time)

| Gate / receipt | M43/M44 (recorded) | M45 (this session) | Verdict |
|---|---|---|---|
| Battery | 104/104 | **104/104** (+ check-source-parity PASS) | REPRODUCED |
| 13 anchors | 13/13 MATCH-PIN | **13/13 MATCH-PIN** | REPRODUCED |
| Dice Roller #616 | NOT_RETESTED (M44; APK believed purged) | **`abdac12cf298a0d8` MATCH-PIN, REAL_APP_CONTENT, rc=0 — LIVE** | **UPGRADED** |
| hashlaw2 | 7/7 | **7 PASS** | REPRODUCED |
| FT-21 | PASS | **ctor fields survived** | REPRODUCED |
| snake face | `400b30b41fd5de58` | **`400b30b41fd5de58`** | BYTE-IDENTICAL |
| snake frame movement | 15/15 | **15/15** (`[124, 149, 174, … 499]`, the M44 sequence exactly) | REPRODUCED |
| snake F868-SHAPE | WORK-first, o23, app_invoke_seen=1 | **verbatim (o23)** | REPRODUCED |
| snake F-NEW-921 | head pc=5, o23 | **verbatim (o23, pc=5)** | REPRODUCED |
| F921-DIAG | run_found=1 list=1 | **verbatim** | REPRODUCED |
| anothermon 752c | `__proc__:/proc/meminfo#0`, 196 B, MemTotal 3987120 kB | **verbatim (o51/o52)** | REPRODUCED |
| cpustats GatherThread | SLEEP-first o778 + F868-SKIP | **verbatim (o778)** | REPRODUCED |
| cpustats /sys | honest EACCES FileNotFoundExceptions | **verbatim** | REPRODUCED |
| clean build | 425.8 s (M44) | **~460 s** (same 2-vCPU class, shallow-clone + cold cache) | SAME CLASS |

## 4 — The publication (the mission's primary objective)

- **The push**: `21c63732` → the M45 wave commit + the M45 evidence
  bundle, pushed to origin/main (the M43 lineage's FIRST publication —
  third resurrection, first push).
- **The six issue publications** (#387, #599, #616, #638, #754, #769):
  payloads re-staged from `scripts/m44_post_issues.py`, corrected for the
  M45 reality (the three-loss commit lineage recorded honestly; the
  #616 LIVE re-test result added; the new commit hashes), posted and
  **read back byte-verified** — URLs in `run/m45/posted_comment_urls.json`.
- The M44 payloads' references to `f69cf26d`+`270edb5a` were updated to
  the M45 hashes: quoting lost hashes as "the commits" would have
  published a false remote state.

## 5 — Phase 4/5: the broader audit + the main-developer picture

- All 499 open issues censused (state/comment-count/last-activity). The
  six M45 lanes are the publication debt; the broader
  investigated-but-incomplete set is recorded in the final ledger with
  per-lane next actions (#573 dooz ladder #2..20, #612/#770 build
  architecture, #695 13/50 executed, #758 AnotherMonitor APP-100%,
  #762 Opera Mini externally blocked, #642 Tetris verification pass,
  the micro-gap PARTIALs #284/#324/#330, LAYOUT-GEOMETRY-001 #704/#759).
- Commit authorship census: every commit on main is the campaign lineage
  (M17→M42); **no independent developer is currently committing** — no
  rebase/reconciliation was needed (origin/main unmoved since M42; the
  M45 push is a clean fast-forward). The historical stranded
  contributions (coder-A #721 Tetris, coder-03 #738, the #767/#768
  queue) were already recovered by the M26-M31 waves.

## 6 — Artifacts

- `evidence/m43/M43_CAMPAIGN_REPORT.md` + `evidence/m44/M44_COMPLETION_REPORT.md`
  — the recovered lineage reports
- `evidence/m45/logs/verify_all.log` — the full verification sequence
- `evidence/m45/logs/battery_final.log` — **104/104**
- `evidence/m45/logs/gates_final.log` — **13/13 MATCH-PIN + Dice Roller
  LIVE MATCH-PIN + hashlaw2 7/7 + FT-21**
- `evidence/m45/logs/snake_final_receipts.txt` — the F-NEW-921/F868/DIAG
  receipts + the 15/15 progression
- `evidence/m45/logs/law_test.log` — the 8/8 law test
- `evidence/m45/logs/build_clean.log` — the clean build (RC=0)
- `tests/m43_f921_prefix_once_law_test.cpp` — the permanent regression
  law (battery member #104)
- Sandbox-level: `run/m45/**` (the full evidence discipline),
  `scripts/m45_*.sh` (the verification tooling)

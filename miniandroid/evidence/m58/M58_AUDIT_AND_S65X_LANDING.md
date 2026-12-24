# M58 — the repository-wide issue audit + the S652/S653/S654 landing

**Session**: 2026-12-24/25 (continues M57c) · **Base**: `origin/main` @
`ef56df23` (ancestry-verified: `fe3a6312`, `e1186118`, `a91a3668` all
ancestors) · **Wave commit**: `e1805a23` (pushed to origin/main) ·
**Binary SHA-16**: `75f9af4b954341c3` (fresh clean build, RC=0, gmdice
base face `31e7256af3753385` byte-identical to the #553 pin before the
wave — source/binary parity re-proven).

## 1. What this session was

The owner's directive (2026-12-25): continue the M57 to-do list, do the
forgotten items, review the issues whose finished work never reached
main, verify ALL capabilities, comment the approve/reject verdicts on
the issues, and run the biggest issue review yet.

## 2. The audit (the biggest issue review)

- **784 issues crawled** (bodies + every comment; `run/m58/comments/`).
- **Law map extracted from `main`**: 782 unique law IDs in the
  production source (`run/m58/lawmap.json`).
- **Every claimed-IMPLEMENTED law cross-checked** against `main` by ID,
  then the 228 absent-by-ID claims re-checked by **content signature**
  (defining-context tokens grepped against the source tree;
  `run/m58/absent_content_check.json`):
  - 99 CONTENT-PRESENT-OR-SUPERSEDED
  - 12 PARTIAL-CONTENT
  - 58 ABSENT (true delivery gaps)
  - 58 NO-SIGNATURE (declaration-only references)
  - 1 NOT-A-LAW (the s97 label false-positive)
- **Branch workstreams audited** (13 remote branches): wave10/s236
  content already on main (0/153 file residual per the registry —
  re-confirmed by law grep); s18/s20/exec-achievements/spy-reverify
  ancestors of main; m16-litehtml = OPEN-OPTIONAL lane (unchanged);
  cont24 = superseded experiment (unchanged); showcase-v1/gh-pages
  exempt lanes.
- **The three verifiable-missing, fully-delivered laws** were merged
  (§3 below): S652, S653, S654 — the LAYOUT-GEOMETRY campaign's
  adapter-plane + click-id + file-URI deliveries from #759 (the
  OpenHands agent's line, publication-blocked, delivered as an
  applyable patch + specs).
- **Verdict comments posted**: 11 hand-crafted Tier-1 (the key delivery
  issues: #759 #786 #573 #553 #631 #714 #727 #743 #637 #720 #599) +
  the Tier-2 wave over every remaining issue with substantive audit
  content (delivery-gap records + verified-in-main approvals).
  URLs: `run/m58/tier1_posted.json`, `run/m58/tier2_posted.json`.

## 3. The landing (S652 / S653 / S654, commit `e1805a23`)

Per the #759 no-expansion delivery gate (check patch vs current main →
confirm exact source missing → smallest required correction → prove in
the build graph + real APK route):

| law | gate step 2 (missing) | step 3 (applied) | step 4 (proven) |
|---|---|---|---|
| **S652** R-NEW-LGEO-ADAPTER-ONE-STORE/ADDALL/SHRINK + TextWatcher | `addTextChangedListener` silent no-op (literal TODO at dispatch); ArrayAdapterShadow private-map claiming every content face | the applyable patch (#759 comment `8024358894`) applied CLEAN: 6 files +629/−33 | `s652_arrayadapter_addall_store_law_test` **65/65**; LIVE uNote: `--type Alp` → 6× watcher callbacks `dispatched=YES`; seeded DB `clear();addAll(list)` → **5 rows** (`added=5 size=5 notify=1 rows=5`) |
| **S653** R-NEW-LGEO-ADAPTER-ITEMID | `dispatch_item_click` id := `make_long(int64_t(position))` | `adapter_item_id` (3 arms: DEX override / cursor `_id` via REAL DatabaseShadow / position; receipt `item_id`+`id_source`) | `s653_adapter_item_id_law_test` **13/13** (REAL sqlite, `_id=2,4,7` post-deletion: position 1 → id **4**); LIVE `--tap` receipt: `ITEM_CLICK position=3 item_id=3 id_source=position DISPATCHED` |
| **S654** R-NEW-LGEO-FILEURI | `File.toURI` zero arms (null stub); URI split knew only `scheme://` | `toURI` arm (io_lang) + RFC 3986 §3.1 authority-less scheme split (jdk) | `s654_file_touri_law_test` **23/23**; LIVE memory: **2690 API calls** (the delivered +2), `toURI` **IMPLEMENTED → Ljava/net/URI;**, `loadUrl` **IMPLEMENTED**, `[F085-WV] url="file:/data/data/com.sanskritbasics.memory/cache/index.html"` — byte-identical to the delivered evidence |

## 4. The regression chain (on `e1805a23`)

- **Gates**: 16/16 faces byte-identical to the M57c actuals —
  dooz24 `a0fae907` MATCH-PIN (200 s budget), ballbreak_tap
  `a18ae36c` MATCH-PIN, tictactoe5 `d55056a8` MATCH-PIN, cpustats26/31
  MATCH-PIN, hashlaw2 7 PASS, FT-21 ctor-survival — **zero new drift**
  (the 5 script-pin DRIFTs are the documented re-baseline candidates;
  faces match the M57c record exactly; `gates/GATES_SUMMARY.log`).
- **Battery**: **116/117** — the 1 fail is the pre-existing
  `m49_wave4_fragment_pipeline_law_test` T4 flake (same member, same
  signature as the M57c 113/114 baseline; reproduced in isolation).
- **New members**: `s652` 65/65, `s653` 13/13, `s654` 23/23
  (`battery/BATTERY_RC.txt`).

## 4b. The #553 five-target matrix re-verified on `e1805a23`

| target | M57c pin | M58 face | verdict |
|---|---|---|---|
| gmdice base | `31e7256af3753385` | `31e7256af3753385` | byte-identical (also proven pre-wave) |
| gmdice tap (363,1848@8) | `7c542a0ee2876cfd` | `1b9acea63a3b0936` | **EVOLVED — S652 improvement**: the M57c run's `RollResultAdapter.getView` died at pc=13 (`iget-null-recv RollResult;.color` — the two-store adapter: `getItem` read a DIFFERENT store than `add` wrote → null item → NPE); the M58 run completes the row (`getView pos=0 text="1d6: 6"` → `rematerialize count=1 rows=1`, zero NPE; colors 668→803, same nonbg 7.24) |
| fish.rings S91 (184,184@30/40/50) | `3aa0cfd231bdca3e` ×3 | `3aa0cfd231bdca3e` ×2 | byte-identical — the 3-tap gameplay protocol reproduces |
| bouncy_43 menu | `b9574662bc26850d` | `b9574662bc26850d` | byte-identical |
| emmanuelmess (libGDX) | rc=134 deterministic | rc=134 | unchanged (the recorded pop_frame heap-corruption frontier) |
| mindustry | PARTIAL 17 frames | (unchanged frontier — the gaussian-blur array-uniform family, per M57c) | unchanged |

## 5. The honest ledger of what remains unmerged (the audit's core finding)

The 58 ABSENT-by-content laws concentrate in: #597 (Coder-4 W38–W45,
12 laws), #441 (Coder-6 Mindustry C6-*, 8), #599 (F-NEW-880/883 —
recorded BLOCKED by the main coder's own reply), #720 (superseded by
the green anchors), #639/#643 (F-NEW-765/842), #59 (F-NEW-770), #51
(F-NEW-729b), #698 (S698), #348 (S268), #761 (F-NEW-843/844), #774
(F-NEW-936 — REJECTED by design), #600/#618–#620 (F-NEW-661 family),
plus the NO-SIGNATURE declaration-only references. Each is recorded in
its issue's audit comment with the disposition (delivery gap /
superseded / rejected-by-design / blocked). The #637 S637/S638 IME
work is the clearest remaining spec-complete candidate.

## 6. Reproducibility

- Build: `cd miniandroid && make -j2 all` (RC=0).
- Battery: `bash /home/z/my-project/scripts/m58_battery.sh` (117
  members, list `run/m58/battery_tests.txt`).
- Gates: `bash /home/z/my-project/scripts/m58_gates.sh` (compare
  against `run/m58/m57c_gates_faces.txt` for the M57c actuals).
- The live proofs: uNote typing/seed/tap + memory (§3 commands inline
  in this file's section 3; raw logs `run/m58/` + `/tmp` preserved in
  the session record).
- The audit tools: `scripts/m58_issue_census.py`, `m58_comment_crawl.py`,
  `m58_lawmap.py`, `m58_audit.py`, `m58_unmerged_scan.py`,
  `m58_patch_scan.py`, `m58_post_tier1.py`, `m58_post_tier2.py`.

# ENGINEERING CURRENT STATE — 2026-12-04

Statuses: OBSERVED / REPRODUCED / IMPLEMENTED / UNIT_TESTED / INTEGRATION_TESTED /
APK_RUNTIME_OBSERVED / REGRESSION_VERIFIED / LANDED_ON_LOCAL_MAIN / PUBLISHED_ON_REMOTE_MAIN /
COMMENT_PUBLISHED / PARTIAL / BLOCKED / PENDING.

## Works (APK_RUNTIME_OBSERVED, wall-pinned in previous session; re-verified this sandbox where marked ✓)

| Capability | Evidence | Status |
|---|---|---|
| DroidTop launch+render: MaterialToolbar, title, no-root badge | face `b7d73a91`×14 frames | LANDED_ON_LOCAL_MAIN (wall re-run PENDING in this sandbox — build running) |
| DroidTop shell channel: ProcessBuilder/Process stdin/stdout, 77-script su-session, /proc/stat ticks | TWOAPP-4/5/6 laws 752b..752i | LANDED_ON_LOCAL_MAIN |
| DroidTop setAdapter fires | C102 receipt ×1, count=0 (honest — rows gated on su grant) | APK_RUNTIME_OBSERVED |
| notepad setAdapter materialization: 5 rows via app's real getView | TWOAPP-5 receipt setAdapter=5 materialized=5 | APK_RUNTIME_OBSERVED |
| CPU Stats surface wall | r6 62/62, f000=`581933d4` = README pin | LANDED_ON_LOCAL_MAIN (re-run PENDING) |
| CPU Spy interactive | `a26dfe32`×15; menu/icons/rotate rendered | LANDED_ON_LOCAL_MAIN |
| AnotherMonitor | rc=0, 0 uncaught, face `ab7f77ea`×3 (CS-SPY-9, on ac5beb2cf) | PUBLISHED_ON_REMOTE_MAIN (commit content) |
| notepad/lrc anchors | np `894a69b0`×6, lrc f0=`09a653c6`, f1-5=`ea62ee67` | LANDED_ON_LOCAL_MAIN |
| ProcessLens launch | face `5e7a323f` (compose-era, 1972 compose receipts, canvas body absent) | APK_RUNTIME_OBSERVED |
| Engine build | `make -j2` rc=0, binary 112,281,728 B (recovered chain) / 115,883,616 B (control ac5beb2cf) | REBUILT twice in this sandbox |
| notepad/lrc walls | np `894a69b0`×6, lrc `09a653c6`+`ea62ee67` | REGRESSION_VERIFIED this sandbox 2026-12-04 |
| r6 (CPU Stats scenes) | PARTIAL — **pre-existing at ac5beb2cf** (committed results file matches byte-wise; control build identical). Toolbar strip empty → nav taps miss; main face `581933d4` healthy incl. Core rows | REPRODUCED → ENG-115/116 |

## Fixed this session (2026-12-04)

| Item | Status |
|---|---|
| Sandbox odb rollback recovered AGAIN (all 8 post-TWOAPP-6 recovery SHAs were MISSING) | REPRODUCED+FIXED via patch bundle `git am` (cdd72b19e..07215bbdb) |
| Local main re-integrated onto TRUE remote main ac5beb2cf (stale protocol-v2 fetch cache was the blocker) | LANDED_ON_LOCAL_MAIN |
| Publication failure root cause pinned | TOKEN_EXPIRED (401 on /user+repos+issues) + owner-side CONTENTS_WRITE_DENIED + ARTIFACT_DOWNLOAD_AUTH_REQUIRED (`warn_inaccessible_attachments` on #754) — three distinct blockades |
| Today's uncommitted partial work (34 modified files, 1708 untracked) preserved as WIP commit | LANDED_ON_LOCAL_MAIN (65f1a3300) |

## Broken / failing (precise)

| Problem | Failing boundary | Status |
|---|---|---|
| DroidTop rows = 0 despite setAdapter firing | su-grant gate: rows only materialize after su granted; EXP071 grant chain not auto-passing → C102 count=0 | REPRODUCED — next epic target (T9-M07) |
| CPU Stats first row: empty box + 0 MHz | missing /proc/cpuinfo + cpufreq arms | REPRODUCED (before-screenshot archived) |
| F7 visible animation | execution layer exists as pure math (anim_exec_law.h 13/13); ViewNode attach + draw_quad hook not wired | PARTIAL |
| F10 half-b | ARGB value routing for android.R.color ints beyond half-a's 194-ID table | PARTIAL |
| #751 GL compositing | walk-state entanglement; minimal repro (bouncy vc43, 8-frame) not yet run | OBSERVED |
| Windows PE | split-TU compile proven for io_lang only; deps build + full link pending | PARTIAL |
| spy interactive GAP | known non-regression gap | OBSERVED |

## Where things are

- Remote main: `ac5beb2cf` — verified twice via ls-remote (2026-12-04).
- Local main: `65f1a3300` — 10 commits ahead of remote (push BLOCKED: TOKEN_EXPIRED).
- Patch bundle for owner/next coder: refresh after next landing wave → `scripts/patches_twoapp9_integration/` (0001..0009 preserved at `scripts/preserved_untracked_20261204/patches/`).
- Fixtures: `corpus/droidtop-v1.12.apk` (canonical), `/tmp/apks/` EMPTY this sandbox — restore before walls (see REGRESSION_CATALOG).
- Engine binary: `miniandroid/build/miniandroid` — building during this session's doc-writing; wall re-run follows.

## Explicitly NOT true (kill rumors)

- "F10 FIXED + MATRIX-PROVEN" (#755 comment): the fix exists ONLY in that coder's local tree + issue artifacts; my main has F10 **half-a** (194-ID table) with half-b PENDING. The two implementations are unreconciled (16-entry palette + 0x01-package routing vs 194 authoritative IDs) — see UNRESOLVED_GAPS #G4.
- "22 issue artifacts on #754": real, but **not downloadable without auth** (HTML shows warn_inaccessible_attachments) — their content cannot be verified or integrated from this sandbox.
- "main from ac5beb2c unchanged": TRUE for remote; local main has moved 10 commits ahead.

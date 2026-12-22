# M47 — FINAL EVIDENCE LEDGER

**Mission:** complete the read-but-unfinished issues (the M46 entry points:
#758 AM-06 display cadence, #695 the remaining targets)
**Session:** 2026-12-22 (M47) · **Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Outcome:** the AM-06 null-label family FIXED with the java.text.DecimalFormat
law (battery member #106, 10/10; the dashboard renders real gathered values);
the #695 corpus grows 26→30 executed (four SHA-pinned targets incl. the
unblocked #674 exact-tag build); the wave PUBLISHED (`08cc6bea`, pushed +
API-verified) with three byte-verified issue publications.

## The evidence ledger

| Item | Required evidence | Result | Class |
|---|---|---|---|
| M46 publication survival | origin/main + 11 comment URLs | origin/main == `933b895b` (ls-remote + API); all 11 M45/M46 comments HTTP 200, correct issue attachment, full bodies | OBSERVED |
| Environment recovery | clone + toolchain + build | depth-1 clone @ `933b895b`; S168 framework-res 16,424,688 B verified; clean build RC=0 (~570 s, 2 vCPU, 94 TUs) | TESTED |
| AM-06 crash reproduction | both run forms | **NOT REPRODUCING on main** — the first gather is live (the inline Thread.start drain); the S44 record describes the integration tree of that era | OBSERVED |
| DecimalFormat law | battery member #106 | `m47_decimalformat_law_test` — **10/10 PASS** (grouping, HALF_EVEN, negative, `0.#`, `00` zero-pad, defaults, setters, applyPattern, the box law) | TESTED |
| Battery | 106/106 (grew from 105) | **106/106 PASS, 0 FAIL** + check-source-parity PASS | TESTED |
| 13 anchors | MATCH-PIN | **13/13 MATCH-PIN** — every face byte-identical EXCEPT the intended anothermon10 evolution `403c3e974ede1bdd → 9c6bdb7234879be7` (deterministic: byte-identical on the clean rebuild; the dooz/tictactoe rc=1 budget-timeout shapes unchanged from M45/M46) | TESTED |
| Dice Roller #616 | MATCH-PIN | **`abdac12cf298a0d8` MATCH-PIN** | TESTED |
| hashlaw2 | 7/7 | **7 PASS lines** | TESTED |
| FT-21 | ctor fields survived | **survived** | TESTED |
| AM-06 live face | real values rendered | **`Read interval: 1 s` · `Update interval: 1 s` · `3,987,120kB` · `2,355,652/1,937,432/1,631,468/902,164/98,304 kB` · `59.1/48.6/40.9/22.6/2.5%`** — all from the F-NEW-752c /proc channel | TESTED |
| #656 Retro Music 7.0.3 | pinned run + verdict | SHA `ef8c6012…` pinned pre-run; DEFAULT_BACKGROUND_ONLY, 2 caught errors; frontier: the conscrypt/bouncycastle TLS probing | TESTED (PARTIAL) |
| #658 LibreTorrent 4.1.1 | pinned run + verdict | SHA `5276cc6a…`; DEFAULT_BACKGROUND_ONLY, 0 errors; frontier: the Kotlin reflection bootstrap | TESTED (PARTIAL) |
| #659 NetGuard 2.337 | pinned run + verdict | SHA `158b4308…`; **REAL_APP_CONTENT**, 2 caught errors; frontier: the appcompat W theme chain | TESTED (PARTIAL SUCCESS) |
| #674 Loop Habit 1.8.9 | pinned run + verdict | SHA `32abcbda…` (the exact `v1.8.9` release asset); DEFAULT_BACKGROUND_ONLY, 0 errors; frontier: BaseAndroidTest probing | TESTED (PARTIAL) |
| #643 / #644 | APK acquisition | **BLOCKED-AT-APK** (no F-Droid entry, zero GitHub release APKs; SOURCE_BUILD fallback); the corrupt placeholder files quarantined | BLOCKED |
| Remote publication | push + read-back | `933b895b..08cc6bea main -> main`; origin/main == `08cc6bea` (API verified); clean fast-forward | TESTED |

## The issue publications (this session)

| Issue | Topic | URL |
|---|---|---|
| #758 | the AM-06 null-label fix + the honest frontier (the F-884 absence, the resume-yield gap) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/758#issuecomment-7953002111 |
| #695 | four executed (30/50) + the blockades + the frontier table | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/695#issuecomment-7953002849 |
| #387 | the M47 campaign master update | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/387#issuecomment-7953003594 |

No issue was closed this session (the M45 rule — the acceptance evidence is
on the record for the owner's close decision).

## The honest boundary

- The DecimalFormat law is the corpus-relevant SUBSET (digits/`0`/`#`/`,`/`.`,
  the setters, HALF_EVEN); the full OpenJDK surface (currency, percent
  patterns with `%` suffix scaling, scientific notation, prefixes/suffixes
  with quoting) is the named deeper frontier — no corpus app drives those
  shapes yet.
- The anothermon10 anchor pin change is INTENDED and documented; every other
  anchor is byte-identical (the law has zero corpus side-effects).
- `Total CPU usage -%` persists (the app's two-sample `totalBefore` law +
  the readThread resume-yield gap — the body completes after the frame-4
  resume instead of re-parking).
- F-NEW-884 (the per-pid /proc process table) is NOT on main — the S43
  coder-06 integration tree never merged into this lineage; the recovery
  decision (re-port from the S43 documentation vs re-derive) is the next
  session's entry question.

## Recovery map for the next session

- Repo: `/home/z/m47repo` (rootfs, fast) @ `08cc6bea` (== origin/main);
  tree clean. The durable archive is `/tmp/my-project` (PolarFS).
- Corpus: `/tmp/my-project/apk_cache` (31 APKs — the four new targets
  SHA-pinned; the two corrupt placeholders quarantined `.apk.bad`).
- Token: `/home/z/my-project/.github_token` (never printed/committed).
- Next entry points: #573 the dooz ladder (the Navigator-attach ordering
  gate), #695 the remaining 20 targets, #758 the F-884 process-table
  recovery decision + the resume-yield gap, #704/#759 LAYOUT-GEOMETRY-001.

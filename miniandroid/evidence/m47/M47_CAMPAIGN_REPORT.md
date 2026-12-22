# M47 — THE AM-06 DISPLAY-CADENCE WAVE: java.text.DecimalFormat, the #695 corpus 26→30, battery member #106

## Campaign Report — Session 2026-12-22 (fresh clone @ `933b895b`)

**Mission (the owner's standing directive):** go back to every issue that
was read but not completed and complete its information — the M46 exit's
entry points (#758 the AM-06 display cadence, #695 the remaining targets)
with the M45/M46 publication discipline (independent verification first,
evidence-labeled publication after).

**Phase 0 — the M46 claims independently verified first:**
- origin/main == `933b895b` (git ls-remote + API read-back).
- All 11 M45/M46 issue publications read back HTTP 200, correct issue
  attachment, full bodies: #387/#599/#616/#638/#754/#769 (M45) +
  #774/#599/#695/#642/#387 (M46).
- The durable archive `/tmp/my-project` (PolarFS) intact: the 29-APK corpus
  (snake + diceroller + vc23 SHA-pinned byte-exact), the toolchain
  (android-34.jar resources.arsc == 16,424,688 B, the S168 pin), the
  campaign scripts, the token.
- Fresh clone @ `933b895b` (depth 1, 1.1 GB), toolchain copied + bootstrap
  verified, clean build RC=0 (~570 s wall, 2 vCPU, 94 TUs — the battery and
  gates suites ran in parallel during the first minutes).

## 1 — AM-06 (#758): reproduction first, then the REAL defect

The S52-era record said: "ServiceReader's first tick hits setTextLabelCPU
with an EMPTY cpu list → IndexOutOfBoundsException Index:0 Size:0". On
current main this crash does **NOT reproduce in either run form** — the
first gather is live (the `readThread.start()` inside the inline
ServiceReader.onCreate drains its first slice through the R-NEW-345 inline
law; the memory lists are populated before the first drawRunnable tick;
the crash's actual source was the `valuesInteger[0].get(0)` memoryAM arm).

The REAL remaining defect was the formatter. `Ljava/text/DecimalFormat;`
was UNCLAIMED — `<init>` ran as a bare allocation and `format(D)/(J)`
answered null. The live receipts (frames form, before → after):

| Label | before | after |
|---|---|---|
| Read interval | `null s` | **`1 s`** |
| Update interval | `null s` | **`1 s`** |
| MemTotal | — | **`3,987,120kB`** |
| memUsed/available/free/cached/threshold | `nullkB` | **`2,355,652 / 1,937,432 / 1,631,468 / 902,164 / 98,304 kB`** |
| percent column | `null%` | **`59.1 / 48.6 / 40.9 / 22.6 / 2.5 %`** |

All values from the F-NEW-752c `/proc` channel, formatted with the app's
own patterns (`##,###,##0`, `0.#`) — the AM-06 "one snapshot BEFORE the
first UI tick" outcome, realized.

**The law (wave `08cc6bea`):** the OpenJDK pattern subset — `#`/`0`/`,`/`.`
parsing (minInt = integer `0`s ≥ 1, minFrac = fraction `0`s, maxFrac =
`0`+`#`, grouping size = digits after the last comma), HALF_EVEN rounding
on the exact binary value (glibc `%.*Lf` == `BigDecimal.setScale(HALF_EVEN)`),
trailing-zero strip to minFrac, zero-pad to minInt, grouping separators,
the negative prefix, the `format(Object)` box arm (the F-NEW-141 `value`
field), `applyPattern`, the fraction/integer-digit setters, `setGroupingUsed`,
and the OpenJDK default ctor (`#,##0.###`, grouping ON). Implemented in BOTH
twin TUs (the WAVE-4 sync rule).

**Battery member #106** — `tests/m47_decimalformat_law_test.cpp`, **10/10**
(D1 grouping, D2 HALF_EVEN 3.25→"3.2", D3 negative, D4/D5 `0.#`, D6 `00`
zero-pad, D7 defaults 1234.5678→"1,234.568", D8 setter re-arm, D9
applyPattern, D10 the box law).

## 2 — #695: the corpus grows 26 → 30 executed (WS-43, SHA-pinned)

| # | target | pin (sha256 head) | verdict |
|---|---|---|---|
| #656 | Retro Music 7.0.3 (vc10703, F-Droid main) | `ef8c6012…` | TESTED (PARTIAL) — DEFAULT_BACKGROUND_ONLY; frontier: the conscrypt/bouncycastle TLS provider probing (caught CNFs) |
| #658 | LibreTorrent 4.1.1 (vc9000354, F-Droid main) | `5276cc6a…` | TESTED (PARTIAL) — the Kotlin ReflectionFactoryImpl bootstrap family |
| #659 | NetGuard 2.337 (vc2026080101, F-Droid main) | `158b4308…` | TESTED (PARTIAL SUCCESS) — **REAL_APP_CONTENT**; frontier: the appcompat W theme chain |
| #674 | Loop Habit Tracker 1.8.9 (the exact XML-era tag — the `v1.8.9` GitHub release asset) | `32abcbda…` | TESTED (PARTIAL) — BaseAndroidTest probing (caught); the habit list does not render yet |

#674 is UNBLOCKED from the archive-host problem (the exact tag's release
asset exists on GitHub). #643/#644 remain blocked-at-APK (no F-Droid entry,
zero GitHub release APKs; the two corrupt 12,889 B placeholder files a
prior fetch left in the shared corpus were quarantined `.apk.bad`).
Remaining: 20 targets (of which #643/#644 blocked-at-APK).

## 3 — The verification (every gate on the final tree)

| Gate | M46 | M47 (this session) | Verdict |
|---|---|---|---|
| Battery | 105/105 | **106/106** (the new law test is member #106) | GREW, ALL GREEN |
| 13 anchors | 13/13 MATCH-PIN | **13/13 MATCH-PIN** — every face byte-identical EXCEPT the intended anothermon10 evolution `403c3e974ede1bdd → 9c6bdb7234879be7` (deterministic on the clean rebuild; the dooz/tictactoe rc=1 budget-timeout shapes unchanged) | REPRODUCED + ONE INTENDED EVOLUTION |
| Dice Roller #616 | MATCH-PIN | **MATCH-PIN `abdac12cf298a0d8`** | REPRODUCED |
| hashlaw2 | 7/7 | **7 PASS** | REPRODUCED |
| FT-21 | survived | **ctor fields survived** | REPRODUCED |
| Build | RC=0 | **RC=0** clean (~570 s, 2 vCPU) | SAME CLASS |
| parity | 92/92 | **check-source-parity PASS** | REPRODUCED |

## 4 — The honest discoveries (recorded for the lane)

1. **The AM-06 crash does not reproduce on main** — the S44-era record
   describes the integration tree of that era; the current lineage's inline
   Thread.start drain already satisfies the first-gather ordering.
2. **F-NEW-884 (S43, the per-pid `/proc` process-table channel) is NOT on
   main** — `git grep F-NEW-884 @ HEAD`: zero hits. The coder-06
   integration tree `ea638896` never merged into this lineage; the mc53
   merge (`8cf552ee`) carried S45/S46/S47 (F-887/888/895) only. On main,
   `/proc/1/stat` answers the honest EACCES denied face and the
   AndroidProcesses scan NPEs (journey form).
3. **The readThread resume-yield gap** — after the frame-4 F-150 resume the
   body completes instead of re-parking (only 1 resume across 40 frames);
   the CPU-% cadence is bounded by this + the app's own two-sample
   `totalBefore` law (the first-tick "-%" is faithful on a real device too).

## 5 — Publication

- The wave commit `08cc6bea` (the DecimalFormat law + the battery test +
  the Makefile registration + the evidence bundle) pushed:
  `933b895b..08cc6bea main -> main` — a clean fast-forward (origin unmoved
  since the M46 exit). API read-back verified.
- Issue comments, all read-back BYTE-VERIFIED:
  **#758** (the AM-06 fix + the honest frontier) — comment 7953002111;
  **#695** (four targets, 30/50) — comment 7953002849;
  **#387** (the campaign master) — comment 7953003594.
- No issue closed: the acceptance evidence is on the record for the owner's
  close decision (the M45 rule).

## 6 — Artifacts

- `miniandroid/evidence/m47/logs/battery_final.log` — **106/106**
- `miniandroid/evidence/m47/logs/gates_final.log` — 13/13 anchors + Dice
  Roller + hashlaw2 + FT-21
- `miniandroid/evidence/m47/logs/law_test.log` — the 10/10 law test
- `miniandroid/evidence/m47/logs/am06/` — the both-forms receipts + the
  40-frame cadence run
- `miniandroid/evidence/m47/logs/targets/` — the four #695 runs
- `tests/m47_decimalformat_law_test.cpp` — the permanent regression law
  (battery member #106)
- Sandbox-level: `run/m47/**`, `scripts/m47_*.sh` (the verification tooling)

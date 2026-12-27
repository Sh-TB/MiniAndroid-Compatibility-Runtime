# M69 — S42 semantic validation, C10 recovery, and the F-NEW-188 real-chain law

**Campaign**: M69, 2026-12-27. **Role**: Main Coder. **Host**: 2 vCPU,
4041 MiB RAM, Debian 13 (g++ 14.2.0). **Entry**: `main` `a1913dcc`
(PR #799, the M68 S42 landing). **Exit**: `main` `6a2554aa` (PRs #800
+ #801). GitHub reports `main` **protected: false** (branches API);
rulesets: none — the authorized PR integration path was used anyway per
the standing process (no direct pushes to main; branches
`m69/s42-class-specific` @ `828c3221` and `m69/c10-constructor-gates` @
`25e4b4c0`).

## 1. Why these two targets (the selection record)

The M69 directive: (1) validate F-NEW-880 against the actual AOSP
measurement semantics before extending S43; (2) recover the C10
constructor fix — the December-26 #373 report — which never reached
GitHub (branch `c10-4j`, commits `ee7fe126`/`669fb440` unreachable —
verified absent from the branch list; nothing was "restored", the fix
was reimplemented against current main).

## 2. S42 — F-NEW-880 narrowed to the AOSP class-specific contract (PR #800)

**The finding**: the M68 first cut applied the CONTENT law universally
at the default-measure arm. Against the AOSP API-35 contracts this
over-generalized — the BASE `View.getDefaultSize` law (AT_MOST/EXACTLY
-> specSize) belongs to bare framework Views and custom Views without
an onMeasure override (the org.billthefarmer.scope family; the M68-era
test fixture never covered a true plain View — its "contentless view"
was an `Ll/y;` that extends LinearLayout).

**The narrowed law** (all three LIVE sites — ui_graphics direct + S109
recursive, android_shadows ViewShadow measure arm; the two monolith
copies are the DORMANT source mirror per #770 and were mirrored at
source level, including the F-NEW-874 arms the M68 mirror omitted):
content families only (text carriers; ImageView/TextView/ProgressBar
chains incl. the appcompat widget edges added to the framework ancestry
table; containers with non-GONE children) answer AT_MOST with
min(specSize, CONTENT); bare/custom plain Views keep the base law;
UNSPECIFIED answers the F-NEW-448 suggested minimum; LinearLayout
children aggregation is orientation-aware (AOSP measureVertical/
measureHorizontal); the S109 recursion skips only GONE children.

**The CPU Stats improvement preserved** (the acceptance gate): the nav
button `Ll/x;` is an ImageView-family node (chain -> AppCompatImageButton
-> ImageView) and AOSP ImageView.onMeasure is content-based — the family
gate holds the small pre-bitmap answer. cpustats26 pins the M68 improved
face `2e86bc35e41443e9` (MATCH-PIN on both the S42 tree exe
`9528c7f6b37683d5` and the merged-main exe `2ed1ad4a069cde2b`), title
ink at the identical x extent 44..217.

**Tests**: `s42_default_measure_content_law_test` rewritten — ALL PASS
25/25 (c5b bare View base contract; c5c custom View without override;
c5d/c12 suggested-min floor; c5e ImageView no-drawable; c10 ImageView
with drawable F-NEW-874; c1/c2 TextView text; c7 vs c7b/c7c FrameLayout
max vs LinearLayout sum; c7d GONE/INVISIBLE; c8 Space; c9 hint; c11 a
REAL-bytecode DEX onMeasure precedence row; c13 the S109 real child
measurement + MeasureSpec propagation row; s1-s4 the shadow site driven
independently through the registry). `s38` 14/14, `lifecycle` 25/0,
`linear_layout` 24/0 — all green again on the merged main.

**Zero drift**: the 16-anchor gate on BOTH trees — 9/14 MATCH-PIN, every
DRIFT byte-identical to its documented M49 host-class value (anothermon10
`4b07e628`, slot5 `28223537`, tripeaks4 `27143fe3`, dooz23 `a0fae907`,
diceroller1 `6566d448`), hashlaw2 7/7, FT-21 OK, a2048 byte-identical
`45ce105106149f55`.

**Documentation corrected**: `default_measure_content.h`'s fifth site is
the ViewShadow measure arm in `android_shadows.cpp` — NOT an inflater F8
change (the inflater arm keeps its own getDefaultSize contract and is
not a consumer).

## 3. C10 — the constructor gates + the F-NEW-188 real-chain law (PR #801)

**3a. The four EXP-058 gates removed** (`dalvik_engine_invoke.cpp`):
EmojiInputFilter / HelperInternal19 / SkippingHelper19 / HelperInternal.
A/B on the pinned `com.darshancomputing.BatteryIndicator_26016.apk`
(sha256 `8f99e444828ef5e0dc74879a9522b81b42b36797`): baseline exe
`f398b8769dd0cf10` (pure main) → NPE first exception, ctorGates 2,
WindowDecorActionBar 0, single-color blank; gate removal → ctorGates 0,
WindowDecorActionBar 10, the `CURRENT INFO` title renders — the #373
2026-12-26 report reproduced. F-C4-543 / F-023 / MAX_RECURSION_DEPTH
(2048) untouched.

**3b. C10b — the first-new-exception root-caused and FIXED**: the
post-gate first exception was ISE "FragmentManager has not been attached
to a host." at `BackStackRecord.commitInternal` → `enqueueAction`.
FIELD-TRACE object-identity proof: the app's REAL androidx chain
executed and ATTACHED (mHost written on the real FragmentManagerImpl
obj#163 by attachController, fired through the context-available
listener from ComponentActivity.onCreate), but the S89 F-NEW-188
intercept handed `getSupportFragmentManager` a fabricated singleton FM
(obj#487, mHost==null) — the transaction threw. The C10b law: when the
receiver's real chain is live and attached, the invoke layer falls
through to the REAL DEX body and the bridge answers the real FM from
the chain (`real_fragment_chain_fm`); the singleton stays only for
receivers without the chain (the S89 corpus shape). Result: crash.log
4 → 0 errors, no uncaught exceptions, the fragment transaction commits
lawfully on the REAL FragmentManager, 3034 non-background pixels
(baseline 0), 3 cold runs deterministic (face `d5e8f08a3dc44c4e`).

**The 8-APK regression matrix** (chubbyclick, bitac, acrylic, aer,
androdns, clauncher, peerpop, dngprocessor): ALL byte-identical
baseline vs final — faces, rc, exception counts.

**The law test**: `c10_constructor_execution_law_test` ALL PASS 7/7 —
real crafted bytecode at the actual invoke-direct seam.

**Named next frontier** (not fixed): `PagerTitleStrip.onMeasure` ISE
"Must measure with an exact width" (51 in-flight, pre-existing) — the
ViewPager measure-spec propagation family.

## 4. The addendum checks (the operator's list)

- **The legacy fully-rendering main screens are NOT broken**: the final
  16-anchor gate on the merged main is identical to the M67/M68 record
  (13 REAL_APP_CONTENT anchors + ballbreak_tap; a2048 identical;
  tictactoe5 keeps its documented DEFAULT_BACKGROUND_ONLY). Extra
  legacy checks: unote_30 rc=0 REAL_APP_CONTENT `bc3dfe6d`;
  solitaire_cg_4010 rc=0 REAL_APP_CONTENT `c28aa8a7` (the #123 M66 pin
  prefix — the known board-gap defect unchanged, not regressed);
  snake_1 rc=0 REAL_APP_CONTENT `18dd87d2`.
- **Telegram load: NO measurable change** — A/B pure main (`f398b876`)
  vs merged main (`2ed1ad4a`), live telegram.org APK (sha16
  `aea96bd8cbd91490` — the #449 drift; the #763 pin `3c4639d6` no
  longer serves): byte-identical results — rc=1, 17 frames, 15
  exceptions, face `29250ec2edc03178`, 132 non-bg pixels / 2 unique
  colors (the white-frame state). The M69 fixes do not touch
  Telegram's frontier (the #763 myLooper-null lane remains).
- **The visual mosaic**: `download/M69_rendering_mosaic.png` (the
  before/after pairs for cpustats26 + BatteryIndicator, plus all 16
  gate faces).

## 5. Honest non-claims

- No formal GitHub APPROVE review exists — GitHub rejects self-approval
  (HTTP 422, on record); the reviews are Main-Coder PR review comments
  per the established M67/M68 process.
- S43 (F-NEW-881..885b) is untouched. The shadow-layer family gate
  cannot resolve app-class chains (framework-table only) — documented
  residual. The content-desired-at-UNSPECIFIED question is recorded as
  an S43 candidate (the F-NEW-937 history).
- BatteryIndicator's ViewPager content does not render yet (the
  PagerTitleStrip measure family) — the app advanced past the
  constructor/ActionBar family AND past the fragment-attach family; no
  full-success claim.
- The support-so battery slice backlog and the full static battery
  remain the standing M67 §6 items (not repeated here).

## 6. The executable record

| build | exe sha16 | size | notes |
|---|---|---|---|
| main `a1913dcc` baseline | `f8c1603f0c50a5f1` | 48,238,432 B | pure-main reference (later superseded in-tree) |
| pure-main A/B baseline | `f398b8769dd0cf10` | 48,238,432 B | the C10-tree revert build (identical content) |
| main + S42 narrowing | `9528c7f6b37683d5` | 48,243,304 B | comment-only edits rebuilt byte-identical |
| main + C10 (gates+FM) | `1ecb558afe6afe2d` | 48,244,448 B | the C10-tree final |
| merged main `6a2554aa` | `2ed1ad4a069cde2b` | 48,244,248 B | the final state (PR #800 + #801) |

Build discipline: incremental throughout (102-TU pure-main build ≈ 7 min;
each wave rebuilt only its 17-31 affected TUs; the C10 worktree was
seeded from the S42 tree's objects with exactly the 22 divergent TUs
deleted — ≈ 4 min instead of a clean build). `mpg123.h` was restored
from the genuine Debian 13 package via `CPATH` (no stubbing).

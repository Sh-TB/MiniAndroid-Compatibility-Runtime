# SESSION 16 — EVIDENCE RECONCILIATION (Gate 1 of the finalization campaign)

Date: 2026-12-10. Scope: the two Session-16 reports
(`download/SESSION16_GATE0_RECOVERY.md`, `download/SESSION16_CAMPAIGN_REPORT.md`,
both PRESERVED UNMODIFIED) audited against the raw evidence: the surviving
S12–S15 session reports, the raw battery logs
(`/tmp/s16_767_battery.log`, `/tmp/s16_767_battery2.log`), the git object
database, and the branch `s16` commit graph. Historical results are NOT
rewritten; each discrepancy is resolved by naming its frame.

## D1 — "Six" versus "seven" lost S12–S14 commits

- **Original claims**: GATE0 report §1 says "the six unpushed S12–S14
  commits was recycled" and, in the same section, "All seven chain commits
  (`f7e2efde`, `559ba287`, `8e9c9c67`, `21af94b8`, `bdb86b97`, `f22d2d8d`,
  `35deb279`) verified MISSING".
- **Raw evidence**:
  - `download/SESSION14_RECOVERY.md` §2 (written at S14 takeover, HEAD still
    `f22d2d8d`): "`main...origin/main [ahead 6]`; ahead 6, behind 0" with
    ancestry `698546ee → f7e2efde → 559ba287 → 8e9c9c67 → 21af94b8 →
    bdb86b97 → f22d2d8d` — SIX commits, all S12+S13 (S12: `f7e2efde`,
    `559ba287`, `8e9c9c67`; S13: `21af94b8`, `bdb86b97`, `f22d2d8d`).
  - `download/SESSION15_REAL_WORLD_VALIDATION.md`: AFTER revision =
    `35deb279` — "S14 — BUILD…" — the SEVENTH commit, created during S14
    itself (G3 fingerprint stamps + G4 android_shadows decomposition).
- **Corrected interpretation**: both numbers are right in their own frame.
  SIX commits existed when Session 14 took over (S12+S13). S14 then added
  `35deb279`, its own single closing commit. When the sandbox was recycled
  before S16, SEVEN unpushed commits were lost in total. The GATE0
  report's "six" is the stale S14-start count; its own verified list of
  seven is the complete loss inventory.
- **Establishing evidence**: `SESSION14_RECOVERY.md` (six @ S14 start),
  `SESSION15_REAL_WORLD_VALIDATION.md` (AFTER = `35deb279`, the seventh),
  `SESSION16_GATE0_RECOVERY.md` §1 (the seven-SHA miss list).
- **Residual note**: the amend twin `c88be304` (pre-amend of `f7e2efde`,
  same tree `019377ad`) was never part of the chain —
  `SESSION14_RECOVERY.md` §3 documents it; it adds no eighth commit.

## D2 — The S16 branch commit count and the final HEAD

- **Original claim**: CAMPAIGN report §8: "Branch `s16` @ `21639be8`:
  698546ee + 6 commits (3 reconstruction + #767 + #768-investigation +
  Gates 3/4/5)".
- **Raw evidence**: `git rev-list --count origin/main..21639be8` = **7**
  (`97383a2c`, `80956d40`, `71ade772`, `00b44c8e`, `c4778a3a`, `2c858545`,
  `21639be8`); the parenthetical names six GROUPS but "Gates 3/4/5" is two
  commits (`2c858545` Gate 3 + `21639be8` Gates 4+5). The report's "6" is a
  group-count, not a commit-count.
- **The follow-up commit**: after the report was written, the session landed
  `c875592f` (G3 follow-up: link stamp back to a NORMAL prerequisite — the
  Makefile fix re-verifying the LIBS-only A/B/C cycle end-to-end). The
  campaign report is therefore stale by one commit; the true session-16-end
  HEAD was `c875592f`, i.e. **8 commits ahead of `origin/main`**, verified
  on 2026-12-10 (`git rev-list --count origin/main..c875592f` = 8, working
  tree clean).
- **Corrected interpretation**: final Session-16 state = branch `s16` @
  `c875592f` = `698546ee` + 8 commits (3 reconstruction, #767, #768
  investigation, Gate 3, Gates 4+5, G3 follow-up). The "reported
  eight-commit S16 branch" in the finalization brief is this exact state.

## D3 — The 65/76 initial battery result and "the seven failures"

- **Original claims**: CAMPAIGN report §2: "battery 72/76 (exactly the 4
  known #769 failures)" and "Also fixed 7 latent test-TU closure gaps from
  the S13 reconstruction (surfaced by the battery; 65→72 PASS)".
- **Raw evidence** (`/tmp/s16_767_battery.log`, the pre-fix run):
  `BATTERY RESULT: total=76 pass=65 fail=11`, failures =
  - 7 × BUILD-FAIL (test-TU closure): `t280_rectf_choreo_law_test`,
    `s260_oi04_animation_family_contract_test`, `s261_array_adapter_store_test`,
    `s262_menu_subsystem_test`, `s248_sqlite_cursor_contract_test`,
    `s249_adapter_position_contract_test`, `s250_dialog_lifecycle_contract_test`
  - 4 × runtime FAIL (the known #769 engine gaps): `r25_dispatch_matrix_test`,
    `s234_w26_engine_laws_test`, `s235_lane_laws_test`, `s236_port_laws_test`
  (`/tmp/s16_767_battery2.log`, post-fix): `total=76 pass=72 fail=4` —
  exactly the four #769 signatures, unchanged.
- **Corrected interpretation**: 65/76 = 11 failures, of which SEVEN were
  build failures — the "seven failures" of the brief are the 7 latent
  test-TU closure gaps (not the total failure count). The historical S12
  record (`download/CURRENT_STATE.md`) already pinned 72/76 as the
  pre-existing baseline with the same four #769 signatures, so the 65-run
  was a reconstruction artifact, not a regression introduced by #767.

## D4 — Reconstruction fixes versus new #767 changes (inside commit `00b44c8e`)

- **Original claim**: `git show 00b44c8e` commit message, "TEST-CLOSURE
  FIXUPS (latent reconstruction debts, surfaced by the battery): 7 test TUs
  gained direct shadow includes (t280/s248/s250 + shadow_allocator.h;
  s260/s261/s262/s249 + shadow_registry.h) — the original S13 session
  evidently made equivalent edits (lost with the chain; the surviving
  scripts covered only the core closure). Battery was 65/76 before them,
  72/76 after — matches the historical 72/76 exactly."
- **Raw evidence**: the commit diffstat contains exactly those 7 test
  files, each +1 include line (`miniandroid/tests/s248…t280`), alongside
  the 19 #767-proper files (res_value.h split, carrier surgery, repoints).
- **Corrected interpretation**: the 7 one-line test-include fixes are
  RECONSTRUCTION COMPLETION (restoring the lost S13 test-closure edits to
  reach the historical 72/76), not part of the #767 decomposition proper.
  They share commit `00b44c8e` for build-coherence, and the commit message
  labels them explicitly. The #767 fan-out numbers (35→22, 33→19, 34→23)
  are measured on the core TUs and are unaffected by test-TU includes.

## D5 — `21639be8`, the final report, and the final source tree

- **Original claim**: CAMPAIGN report §8 "Branch `s16` @ `21639be8`".
- **Raw evidence**: the final session-16 source tree was `c875592f`
  (committed 21:29:45, after the report text was written; the report's own
  Gate-3 section already describes the stamp fix "beyond the
  reconstruction" that `c875592f` formalized). Working tree at 2026-12-10
  session start: clean at `c875592f`.
- **Corrected interpretation**: `21639be8` was the last content commit when
  the report body was drafted; `c875592f` (a 1-file Makefile fix) is the
  true final Session-16 tree. All Session-16 evidence
  (`miniandroid/evidence/s16/*`) is consistent with the `c875592f` tree.
  This finalization campaign starts from `c875592f`.

## D6 — The adaptive-icon DECODE_FAIL wording (carried into Gate 2)

The S16 campaign report §5 correctly reports the DroidTop/Mancala boundary
as last-success=READ, first-failure=DECODE with the reason
"adaptive-icon: layers reference app resources but no resolver was
provided" (`evidence/s16/resource_trace_droidtop.jsonl` id=1, seq=6).
The brief's "65/76 … explanation of seven failures" and the trace evidence
agree; no discrepancy. The CONSUMER-event wording
("Bitmap heap object allocated — ready for ImageView/Drawable") is,
however, an over-claim — it names object creation, not consumer
assignment; that is Gate 3 of THIS campaign (see
`SESSION16_FINALIZATION_REPORT.md`).

## Reconciliation verdict

All six audited discrepancies are resolved with raw evidence; none of them
indicates lost work or a false historical claim. The two original reports
stand unmodified; this document is the reconciling layer.

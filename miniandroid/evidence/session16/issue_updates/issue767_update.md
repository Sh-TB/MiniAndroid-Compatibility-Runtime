# READY-TO-POST UPDATE — Issue #767 (res_config resource-cluster decomposition)

**Status: BLOCKED (posting)** — no GitHub write credential in this sandbox
(the S15 token at `/tmp/gh_token` was destroyed with the recycled
sandbox). This body is prepared and verified against the repository
evidence; post it when a token exists (see PUBLICATION_STATUS.md).

---

**Status: IMPLEMENTED + TESTED + RE-VERIFIED (S16 + S16-F finalization)**

- **Commit**: `00b44c8e` (implementation, branch `s16`) — re-verified on
  the S16-F tree this session.
- **Branch**: `s16` (8+ commits ahead of `origin/main` @ `698546ee`;
  NOT pushed — blocked on credentials; the self-contained recovery
  bundle + patch series: `miniandroid/evidence/session16/recovery/`).
- **Evidence**: `miniandroid/evidence/s16/issue767_census_and_design.md`
  (census + design), `miniandroid/evidence/session16/
  BUILD_INTELLIGENCE_VERIFICATION.md` (the re-verification), raw battery
  logs `evidence/session16/battery_s16_{pre767fix_65of76,post767fix_72of76}.log`.

**The result (re-checked EXACT on the S16-F tree):**

| Header | Before | After (census) | Real probe |
|---|---:|---:|---:|
| res_config.h | 35 TUs | 22 | **22 object compiles** (touch + make, this session) |
| arsc_parser.h | 33 TUs | 19 | census-verified |
| res_id.h | 34 TUs | 23 | census-verified |

**Verification battery**: 72/76 — exactly the four known #769 failures
(unchanged signatures, nothing new; the 65→72 delta was 7 latent S13
test-TU closure debts fixed inside `00b44c8e` as TEST-CLOSURE FIXUPS —
reconstruction completion, not decomposition surgery). Real-APK smoke:
DroidTop screenshot byte-identical to the S15 reference (`07a40d9c…`).

**Reproduction**: `cd miniandroid && python3 scripts/build_explain.py
header src/resources/res_config.h` (prediction 22) then `touch
src/resources/res_config.h && make -j2 all` (count the object compile
lines = 22).

**Remaining work**: none on this issue's scope; the follow-on
decomposition candidates are ranked in the S16 campaign report's
backlog (Perfetto/Tracy evaluation §8, build-surface promotion —
separate items).

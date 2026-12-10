# External corpus APK pins — S19 zero-APK law enforcement (2026-12-10)

Law: CONSTITUTION_V2 §20 zero-APK law + REPOSITORY_HYGIENE "Forbidden in Git"
rule 1 + ARTIFACT_LIFECYCLE §4 (APK identity = upstream source + exact
version + SHA-256 + retrieval metadata; deduplicated by SHA-256; referenced
from an external cache, never committed).

This registry is the pin record for every APK that was ever tracked in Git by
mistake (S19 governance repair, docs/audit/PATH_AUDIT_20261210.md families
`corpus-droidtop-apk` + `download-minos-apk`) and is now an untracked local
cache entry under an ignored path. Runners MUST re-fetch from the pinned
source when the cache is cold and MUST verify the SHA-256 before use.

| APK (file) | Package / version | SHA-256 | Retrieval source | Removed from tracking | Evidence consumers |
|---|---|---|---|---|---|
| `corpus/droidtop-v1.12.apk` (local cache path, ignored) | `com.gmail.heagoo.droidtop` v1.12 | `b9877c08009bd90abc80876fdf278209c281c5618773edd4230d02d9c235a3a1` | F-Droid stable (same blob as the TWOAPP r5 campaign pin; originally re-recovered from F-Droid 2026-12-02, see README "CPU-monitoring corpus" section) | 2026-12-10, S19 repair commit (63a08cee had tracked it) | DroidTop regression matrix (Issues #748, #757); TWOAPP-9 evidence |
| `download/batch614_624_evidence/de.tcrass.minos_10004.apk` (local cache path, ignored) | `de.tcrass.minos` v10004 | `af76923388c4ee3a265f66ea1fdab80092ed72400123d7e23f38a886281228a0` | F-Droid (Minos Tetris; identity also pinned in docs/app_inventory.md + docs/evidence/canonical/registry.json) | 2026-12-10, S19 repair commit | Minos Tetris regressions (Issue #617; batch617 baseline, S18m stress-5 zero-drift proof) |

Enforcement: `tools/policy_validator.py` now rejects any tracked `*.apk` /
`*.aab` outright (the APK/SO check the docstring always promised — S19 gap
fix); `tools/check_repo_hygiene.py` already enforced it (it is what caught
the two tracked APKs at the 2026-12-10 baseline).

Full SHA-256 values and per-file dispositions: `docs/audit/PATH_AUDIT_20261210.json`
+ the relocation ledger sections of this repair wave.

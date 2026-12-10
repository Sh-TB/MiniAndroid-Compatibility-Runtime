# Repository structure (#587 WP3/R35 — generated from CONSTITUTION_V2 §172)

Owner of record: **CONSTITUTION_V2.md §172** (normative authority). This
document is the explanatory map. Last regenerated: 2026-12-10 at the S19 governance-repair wave (#770).

| Top-level path | Owner | Allowed | Forbidden | Notes |
|---|---|---|---|---|
| `miniandroid/` | runtime | implementation, framework data, build files, runtime tests, `core_sources.manifest` (Makefile+CMake consumer), `APK_REGISTRY.json` (registry consumers), `CHANGELOG.md` | run output, raw logs | `database/` = historical experiment censuses + framework data (EXP-022..032 docs reference basenames; `scripts/s125_build_canonical.py` reads `EVIDENCE_INDEX.json`) |
| `tests/` | quality | maintained tests incl. `graphics/backends/osmesa/` (opt-in real-GL oracle) and `policy_validator_law_test.py` | wave dumps | |
| `fixtures/` | quality | intentional test inputs referenced by tests | generated fixture build output | |
| `examples/` | docs/dev | runnable example source | | |
| `games/` | runtime | first-party game source | | |
| `third_party/` | deps | vendored dependencies actually consumed (portablegl, quickjs, nlohmann, minimp3, stb_vorbis under `miniandroid/third_party/`) | unused bundles | OSMesa vendored bundle REMOVED (#587 R26) → `tests/graphics/backends/osmesa/` + pinned bootstrap |
| `upstream/` | deps | pinned third-party source trees for source-first builds (e.g. `upstream/s43` Compose) | reference-only snapshots | versioned reference snapshots live in `docs/upstream/` |
| `docs/upstream/` | docs | versioned reference snapshots with per-version MANIFEST (URL/revision/license) | runtime sources | `androidx/compose/1.6.7/` moved here from retired `reference/` |
| `canonical/` | governance | machine-readable registries; generated projections declare their generator | hand-edited projections | `root_registry.json` at repo root is the documented compatibility projection (265 historical readers) |
| `registry/` | governance | legacy distinct-contract registries only | duplicates of canonical registries | |
| `docs/` | docs | human documentation; `docs/evidence/canonical/` curated proof; `docs/history/` frozen campaign records | raw run folders | |
| `evidence/` | evidence | historical campaign evidence (transitional); batch-level summaries per #587 WP10 | new unreviewed wave dumps | |
| `scripts/` | tooling | maintained build/test/release/audit scripts | run outputs beside scripts | historical one-off corpus grandfathered per `docs/POLICY_ALLOWLIST.json` |
| `tools/` | tooling | maintained developer tools (incl. `policy_validator.py`) | scratch binaries/caches | |
| `library_ecosystem/` | deps-doc | metadata-only build-on-demand dependency registry (S185/S186): registry/capability matrix/dependency graph/locks | bulky artifacts | retained as its own documented registry contract (#587 R07) |
| `.github/` | governance | workflows (`policy.yml`), issue templates | | |
| `.agent/` | governance | current agent contract + Constitution pointers | old campaign state | |
| `audit/` | historical | frozen s128 audit dumps | new writes | |
| `probe_store/` | historical | frozen gate-A probe store (documented by `docs/INSTALL_TREE_PROOF.jsonl`) | new writes | |
| `hc_provenance/` | historical | frozen hello_color run provenance | new writes | |
| `reports/`, `research/`, `campaigns/` | historical | frozen wave reports/notes | new writes | |
| `plugins/` | historical | frozen plugin metadata manifests | new writes | |
| `forensic_data/` | RETIRED | — | everything | raw API dumps removed (#587 R27); use `scripts/forensic_ledger.py fetch` → ignored `.cache/forensics/` |

## Root allowlist (exactly)

`README.md` · `LICENSE` · `CONSTITUTION_V2.md` · `.gitignore` ·
`root_registry.json` (compatibility projection of
`canonical/root_cause_registry.json`, byte-identical, retirement trigger =
externalization of the 265 historical reader scripts).

## S19 additions (2026-12-10, governance repair — see docs/audit/PATH_AUDIT_20261210.md)

- `miniandroid/docs/` DISSOLVED (the §172.1 conflict): human docs now live in
  `docs/migration/` (coder migration protocol + registry + handoffs), `docs/releases/`,
  `docs/diagnostics/` (tracker + diagnostics design), `docs/architecture/`,
  and `docs/evidence/apps_ledger/` — every consumer link updated.
- `miniandroid/evidence/` (1,966 files) relocated to `evidence/runtime_waves/`
  (the engine-lane wave/session evidence); `evidence/render100/` +
  `evidence/campaign_20261204/` registered as campaign evidence.
- `corpus/` + `download/` DISSOLVED (unregistered areas): both tracked APKs
  externalized (zero-APK law; pins in `docs/corpus/EXTERNAL_APK_PINS.md`),
  render100 material to `evidence/render100/`, batch-evidence duplicates deleted
  (byte-identity proven), comment drafts to `docs/pending_comments/`.
- `tools/mdebs/` externalized (57 MB; pinned fetch recipe
  `scripts/build/fetch_mingw_mdebs.sh` + `docs/build/MINGW_DEBS_LEDGER.md`);
  `miniandroid/build_dev/` untracked (BUILD_ARTIFACT class).
- Root strays removed (s203_out* logs + w_s241 json; facts promoted to
  `evidence/s203/ROOT_RESIDUE_LEDGER.md` first).
- New approved dirs (registry-amended): `docs/migration`, `docs/diagnostics`,
  `docs/pending_comments{,/render100,/publication_queue_20261206c}`,
  `docs/project-intelligence`, `docs/issue_forensics`, `docs/evidence/apps_ledger`,
  `evidence/render100{,/twoapp_phase1}`, `evidence/campaign_20261204`,
  `evidence/runtime_waves`.
- Enforcement hardened: the policy validator now rejects tracked APK/AAB
  (absolute, §20) + unapproved ELF binaries; law tests 11 negatives.

## Migration status (prior waves)

- S-SLIM (2026-11-23): 481-line campaign-list .gitignore → grouped stable
  rules; evidence/doc dirs untracked-by-default with explicit `git add -f`
  promotion; 461 index removals (raw exhaust, run-store residue, byte-identical
  duplicates — SHA ledger evidence/audit/S_SLIM_UNTRACK_SHAS.txt); budgets
  re-adopted post-cleanup; validator 4,279→0 violations; pre-commit guard +
  CI policy.yml restored; cleanup driver tools/slim_consolidation.py; reports:
  evidence/audit/REPOSITORY_SIZE_AUDIT.md + POLICY_CONFLICT_MATRIX.csv +
  EVIDENCE_RETENTION_DECISIONS.md.
- removed: root session residue, `make_out/err` corpus, `s203_out*`,
  `gfx_trace.jsonl`, root `MessageSchema.java` (canonical `docs/upstream/`),
  root campaign docs → `docs/history/`
- deduplicated: 1,199 byte-identical evidence paths (14.62 MiB checkout),
  W18 Halma 11-run batch compacted to one canonical PNG + batch summary
- retired areas: `reference/` (moved to `docs/upstream/`),
  `third_party/osmesa/` (→ `tests/graphics/backends/osmesa/` + bootstrap),
  `forensic_data/` (→ ignored `.cache/forensics/` via `--fetch`)
- enforcement: `tools/policy_validator.py` + `tests/policy_validator_law_test.py`
  + `.github/workflows/policy.yml`

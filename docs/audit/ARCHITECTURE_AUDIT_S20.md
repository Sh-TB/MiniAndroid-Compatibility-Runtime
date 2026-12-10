# S20 ARCHITECTURE AUDIT — the real directory map, duplication report, and canonical proposal

Schema: `miniandroid.architecture_audit.s20.v1` · 2026-12-11 · Mandate §7 ("a real architectural audit... not the previous policy audit"). This builds on `docs/audit/PATH_AUDIT_20261210.{json,md}` (the 32 path families, all dispositioned DONE, policy-validator-verified) — the S20 layer answers what the policy audit could not: **structural duplication, fragmentation by session instead of by subsystem, and the canonical-tree proposal.**

Method: live `git ls-files` + `du` measurements on main @ `25bcad01` (22 top-level dirs, 17,879 tracked files); no assumption carried over from the S19 audit without re-measurement.

---

## 1. Directory map (measured)

| Dir | Tracked files | Size | Actual purpose (observed) | Active? |
|---|---|---|---|---|
| `miniandroid/` | 1,024 | 751 MB (711 MB = untracked `build/`) | The runtime itself: src (18 MB), tests (6.2 MB), tools, third_party, database, scripts | ACTIVE — the product |
| `evidence/` | 8,364 | 240 MB | Run outputs, waves, campaigns, frozen session evidence (`runtime_waves/` 1,967 files alone) | ACTIVE — append-mostly, per the frozen-evidence law |
| `docs/` | 2,586 | 57 MB | Human knowledge: 214 files LOOSE at root + 20+ subdirs; `docs/runtime/` is a nested parallel tree (122 files) + `docs/evidence/` (app ledgers, s82/s83 waves) | ACTIVE |
| `scripts/` | 2,694 | 19 MB | **2,546 files LOOSE at the root** (one file per session, sNNN_* naming, S23→S252 era) + 8 family subdirs (forensic/verify/test/autoplay/audit/release/maintenance/build) | ACTIVE — but the root is CLOSED in practice (new scripts go to subdirs or miniandroid/scripts) |
| `upstream/` | 2,351 | 33 MB | Vendored upstream sources for law derivation (androidx, AOSP slices) | ACTIVE (reference) |
| `fixtures/` | 494 | 9.2 MB | Test fixtures (DEX/APK corpus) | ACTIVE |
| `canonical/` | 12 | 2.1 MB | The registries (tracker_records, root causes, evidence, apps) | ACTIVE — small, hot |
| `tests/` | 10 | 152 KB | Repo-level gate tests (policy/tracker/evidence laws) | ACTIVE |
| `tools/` | 58 | 672 KB | Governance + analysis tools (validators, auditors) | ACTIVE |
| `registry/`, `probe_store/`, `hc_provenance/`, `campaigns/`, `research/`, `examples/`, `library_ecosystem/`, `games/`, `plugins/`, `audit/`, `reports/` | 208 total | < 2 MB | Small state/report domains (each PATH_OWNERSHIP-registered at S19) | Mixed (audit/ holds the S19 audit; reports/ holds canonical state views) |

## 2. Responsibility & duplication report (the real findings)

**D1 — `scripts/` root: 2,546 loose session files.** The single largest structural debt. The one-file-per-session convention (S-era) accumulated 95% of the tree's files at its root with no family grouping. NOT a policy violation (registered, owned, intentional era record) but a comprehension debt: a coder cannot find "the tracker tooling" among 2,546 names. The 8 subdirs (forensic/verify/test/...) ARE the canonical future.

**D2 — knowledge fragmentation: 5 locations, 368 files, ONE index.** `docs/knowledge/` (45), `docs/runtime/knowledge/` (29 + laws), `docs/history/` (139), `docs/research/` (75), plus the root indexes. The S19-C consolidation resolved NAVIGATION (KNOWLEDGE_INDEX.md is canonical; secondaries scoped; CODER_KNOWLEDGE_INDEX historical) — LOCATION stays fragmented BY LAW (frozen records never move without a reference sweep). Residual duplication: **none found at byte level** for indexes (checked at S19-B); the risk is conceptual overlap (history/ vs knowledge/ scope), already bounded by the scoped-index headers.

**D3 — `docs/` root: 214 loose files + the `docs/runtime/` nested parallel.** The runtime-family knowledge lives both at `docs/runtime/` (122) and under `docs/diagnostics|foundation|migration|architecture` — four generations of layout conventions coexist. Each is registered; the comprehension cost is remembering which era a topic lives in.

**D4 — evidence fragmentation by SESSION, not subsystem.** `evidence/runtime_waves/<session>/`, `evidence/render100/`, `evidence/campaign_20261204/`, `evidence/sNNN_*` (~50 session dirs): run outputs fragment by authoring session while the QUERY pattern is by-app or by-defect. The tracker registry (canonical/tracker_records.json) is the indexing layer that makes this navigable — the fragmentation is now a storage detail, not a knowledge risk.

**D5 — no byte-level duplicate dirs found** in this audit pass beyond the S19-B3 dedupes (the 6 deleted byte-identical batch copies; the 3 GIF pair retained deliberately per S84). The 5 policy-validator image WARNs (oversize, advisory) are the remaining hygiene set — backlog item 51.

## 3. Canonical structure (the proposal — additive, no moves without the migration law)

```
/ (the five-file root whitelist + PATH_OWNERSHIP-registered dirs — unchanged)
├── miniandroid/          the runtime + ITS tools/tests/scripts
├── canonical/             the machine-readable registries (ONE tracker layer)
├── docs/
│   ├── <domain>/          knowledge BY DOMAIN (diagnostics, migration, build,
│   │                      architecture, foundation, laws…) — the current target
│   │                      layout; NEW knowledge lands here, never at docs/ root
│   └── evidence/          curated/derived evidence views (apps_ledger, canonical)
├── evidence/              run outputs, BY SESSION (frozen; the registry indexes)
├── scripts/
│   └── <family>/          NEW scripts only in family subdirs (forensic/verify/
│   │                      test/audit/release/maintenance/build exist; the
│   │                      2,546 root files are the frozen S-era record)
├── tools/                 governance + analysis (validators, auditors)
├── tests/                 repo-level gates
├── fixtures/ upstream/    vendored reference + test corpus
└── (the 11 small state dirs — unchanged, registered)
```

Laws for NEW files (enforced by review, not by a new tool): (1) no new loose files at `scripts/` root or `docs/` root; (2) new session evidence lands in exactly ONE place: `evidence/runtime_waves/<session>/` (or the campaign dir for multi-session campaigns); (3) knowledge lands in its domain dir; the index regenerator (s52) folds it into KNOWLEDGE_INDEX; (4) any new top-level dir requires the full PATH_OWNERSHIP + Constitution amendment set (the S19 law).

## 4. Migration plan (no-loss, staged)

- **M1 (done at S19):** ownership registration + dissolution of the conflicting trees (miniandroid/docs → docs/, download/ dissolved, tools/mdebs externalized).
- **M2 (proposed, zero file moves):** declare `scripts/` root and `docs/` root CLOSED for new files in REPOSITORY_STRUCTURE.md + the coder migration rule; the comprehension fix is the declaration + the index, not a 2,546-file rename (which would break the frozen-evidence reference law for zero gain).
- **M3 (optional, future):** if a later mandate wants `scripts/` root grouped, do it as a mechanical `git mv scripts/sNNN_*.py scripts/sessions/` + the consumer-reference sweep + PATH_OWNERSHIP amendment — one atomic wave, per the S19-B2 precedent. NOT urgent: the files are inert era records.

## 5. Verdict

The repo's structural debt is bounded and REGISTERED; the residual risks are comprehension (D1/D3 — fixed by declaration M2, not by motion) and session-fragmented evidence (D4 — already solved at the query layer by the tracker registry). No destructive cleanup is warranted; the two additive declarations (M2) are the recommended action, recorded as backlog item 46.

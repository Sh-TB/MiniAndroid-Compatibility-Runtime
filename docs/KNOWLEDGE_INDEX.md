# KNOWLEDGE_INDEX — Canonical Inventory of Knowledge & Research Files

> **SINGLE SOURCE OF TRUTH for knowledge navigation** (S52). Complements
> [`docs/INDEX.md`](INDEX.md) (concept navigation hub) and
> [`docs/EXECUTION_ACHIEVEMENTS.md`](EXECUTION_ACHIEVEMENTS.md) (execution
> evidence). Generated from the tracked file tree; regenerate with
> `python3 scripts/s52_gen_knowledge_index.py`. Knowledge files are NEVER
> deleted without classification first; duplicates are merged only after
> duplication is proven (S52 policy §7).

Snapshot: 2784 tracked `.md` files — 2341 KEEP (knowledge/process), 226 HISTORY (era records), 209 EVIDENCE (compact, cited), plus 4821 tracked `.json` (indexes/fixtures/oracles — classified below).

## 1. Status legend

| Status | Meaning |
|---|---|
| KEEP | current canonical knowledge — read these first |
| KEEP (knowledge core) | distilled upstream/engine knowledge under `docs/runtime/knowledge/` |
| HISTORY | era record (experiment/campaign report) — valid for its era, not current truth |
| EVIDENCE | compact, cited evidence tree under `docs/evidence/` |
| GENERATED | machine-generated index (regenerable) |
| LOCAL-AGENT | working notes for the agent loop (`.agent/`), not project docs |
| SUPERSEDED | pointer added; content absorbed by a canonical file |

## 2. Knowledge files — per-file inventory (knowledge-class trees)

| Path | Topic (first heading) | Subsystem | Status |
|---|---|---|---|
| `docs/research/compose-study.md` | Compose Study — the Compose boundary as seen by a userspace runtime | Compose | KEEP |
| `docs/architecture/dalvik_architecture_notes.md` | Dalvik Virtual Machine Architecture - Technical Research Notes | DEX/Dalvik | KEEP |
| `docs/architecture/dev-so-architecture.md` | Dalvik split + dev-so development path — architecture, operation and rollback | DEX/Dalvik | KEEP |
| `docs/architecture/miniandroid_vs_dalvik.md` | MiniAndroid vs Dalvik (AOSP) Architecture Comparison | DEX/Dalvik | KEEP |
| `docs/research/FIND_REUSE_DEX_ART_AUDIT.md` | P2/P3 — DexFile + dexHunter RESEARCH AUDIT (FIND-REUSE-DEX / FIND-REUSE-ART) | DEX/Dalvik | KEEP |
| `docs/research/aosp-runtime-study.md` | AOSP Runtime Study — framework/base, ART, dalvik, frameworks/native | DEX/Dalvik | KEEP |
| `docs/research/dex-runtime-study.md` | DEX Runtime Study — Dalvik semantics across ART, DaliVM, dexterpreter, DroidSaw, WineDroid | DEX/Dalvik | KEEP |
| `docs/runtime/knowledge/SOURCE_REFERENCE_INDEX_UPDATE.md` | SOURCE_REFERENCE_INDEX — Unified campaign update (append-only) | DEX/Dalvik | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign005/EXP-111_baksmali_auth_chain.md` | EXP-111 — Independent baksmali/dexlib2 verification of the SMS auth chain (Campaign 004) | DEX/Dalvik | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign005/EXP-115_opcode_crosscheck.md` | EXP-115 — Opcode census cross-check: androguard vs dexlib2/baksmali (T15) | DEX/Dalvik | KEEP (knowledge core) |
| `docs/runtime/upstream_reference_aput_aosp.md` | Upstream reference — AOSP ART aput semantics (UNIFIED_014 / DEX-APUT-BOUNDS) | DEX/Dalvik | KEEP |
| `docs/runtime/knowledge/campaign008/DOOZ_PATH_008.md` | DOOZ PATH — UNIFIED_008 (charter §6/§7, Target B) | Dooz | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/DOOZ_CONFIG_MATCHING_EVIDENCE_009.md` | DOOZ_CONFIG_MATCHING_EVIDENCE_009 — §6 + §10 evidence walkthrough | Dooz | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/COMPOSE_DOOD_ANALYSIS_010.md` | COMPOSE_DOOD_ANALYSIS_010 — Dooz progression record (R14/R30) | Dooz | KEEP (knowledge core) |
| `docs/upstream/dooz23_meta_inf_provenance.md` | dooz23_extracted/META-INF — provenance record (compact knowledge) | Dooz | KEEP |
| `docs/migration/MIGRATION_REGISTRY.md` | MIGRATION REGISTRY — the live coder/workstream migration ledger | OpenJDK/desugar | KEEP |
| `docs/runtime/knowledge/CROSS_WORKSTREAM_TRANSFERS.md` | CROSS-WORKSTREAM TRANSFERS — cross-stream transfer records (§10) | OpenJDK/desugar | KEEP (knowledge core) |
| `docs/upstream/INDEX.md` | UPSTREAM LAW INDEX — MiniAndroid | OpenJDK/desugar | KEEP |
| `docs/runtime/knowledge/PAPARAZZI_STATUS.md` | PAPARAZZI / ROBORAZZI VISUAL ORACLE — STATUS (§23) | Paparazzi | KEEP (knowledge core) |
| `docs/compatibility/RESOURCE_MATRIX.md` | RESOURCE MATRIX — parsed → resolved → consumed → rendered → pixel-verified | Resources/ARSC/AXML | KEEP |
| `docs/research/FIND_REUSE_RES.md` | FIND-REUSE-RES — AOSP resource-subsystem laws transferred to MiniAndroid | Resources/ARSC/AXML | KEEP |
| `docs/research/arsc-resource-study.md` | ARSC / Resource System Study | Resources/ARSC/AXML | KEEP |
| `docs/runtime/knowledge/WS-C3_KNOWLEDGE.md` | WS-C3 KNOWLEDGE — Android Framework / Resources / Streams / Components / Corpus | Resources/ARSC/AXML | KEEP (knowledge core) |
| `docs/upstream/aosp/CONTEXT_STRING_LAW.md` | UPSTREAM LAW — Context/Resources.getString (F-136 oracle) | Resources/ARSC/AXML | KEEP |
| `docs/runtime/knowledge/ROBOLECTRIC_ORACLE_RESULTS.md` | ROBOLECTRIC ORACLE EXPERIMENT — EXP-095 (§22) | Robolectric | KEEP (knowledge core) |
| `docs/runtime/knowledge/FRIEND_TELEGRAM_KNOWLEDGE.md` | Friend Telegram Knowledge Archive | Telegram | KEEP (knowledge core) |
| `docs/runtime/knowledge/TELEGRAM_SCREEN_INVENTORY.md` | TELEGRAM SCREEN INVENTORY — Source-Backed Element Map | Telegram | KEEP (knowledge core) |
| `docs/runtime/knowledge/TELEGRAM_SOURCE_MAPPING.md` | Telegram APK ↔ Source Mapping | Telegram | KEEP (knowledge core) |
| `docs/research/WINEDROID_DEEP_STUDY.md` | WineDroid Deep Study — REUSE-FIRST synthesis (WINEDROID_DEEP_STUDY.md) | WineDroid | KEEP |
| `docs/research/winedroid-study.md` | WineDroid Study — Source-Level, File-by-File | WineDroid | KEEP |
| `docs/research/apk-toolchain-study.md` | APK Toolchain Study — Apktool, JADX, Bundletool (and the fixtures tooling lesson) | bundletool | KEEP |
| `docs/maintenance/s45_session_record.md` | S45 SESSION RECORD — GAME PLAYABILITY FINAL ATTACK (R-NEW-359/360 landed, R-NEW-361 registered) | game compatibility | KEEP (process) |
| `docs/maintenance/s46_session_record.md` | S46 SESSION RECORD — R-NEW-361 ROOT-CAUSED+FIXED · AGENT GAMEPLAY PROVEN · PERSISTENCE GATED | game compatibility | KEEP (process) |
| `docs/maintenance/s35_session_record.md` | S35 SESSION RECORD — R-NEW-334 narrowed to the lifecycle-gated visibility law | lifecycle | KEEP (process) |
| `docs/research/font-runtime-study.md` | Font Runtime Study — Typeface resolution, shaping, measurement, rendering | rendering | KEEP |
| `docs/research/graphics-rendering-study.md` | Graphics / Rendering Study — Canvas, Paint, Path, and the software pipeline | rendering | KEEP |
| `docs/runtime/knowledge/FREETYPE_VS_BITMAPFONT.md` | FreeType vs BitmapFont Comparison (§10) | rendering | KEEP (knowledge core) |
| `docs/upstream/aosp/FRAMEWORK_ATTR_PROVENANCE.md` | Framework theme-attr defaults — provenance (S68 W2) | rendering | KEEP |
| `docs/compatibility/APP_COMPATIBILITY_REGISTRY.md` | MiniAndroid App Compatibility Registry | runtime bugs (root registry) | KEEP |
| `docs/maintenance/s33_session_record.md` | S33 SESSION RECORD — R-NEW-332 closed (F-098 + F-099), R-NEW-333 registered | runtime bugs (root registry) | KEEP (process) |
| `docs/maintenance/s34_session_record.md` | S34 SESSION RECORD — R-NEW-333 root chain fully mapped | runtime bugs (root registry) | KEEP (process) |
| `docs/maintenance/s47_session_record.md` | S47 SESSION RECORD — R-NEW-363 ROOT-CAUSED+FIXED (F-056) · HOST-ATTACH CHAIN RESTORED (F-057/F-058) · ARTIFACT | runtime bugs (root registry) | KEEP (process) |
| `docs/migration/CODER_V0_0_7_1_MIGRATION_AND_TRACKER_RULE.md` | v0.0.7.1 CODER MIGRATION, DEBUGGING & TRACKER RULE | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_DISCOVERY_EVIDENCE.md` | ROOT DISCOVERY EVIDENCE — the F-044 worked example | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_DISCOVERY_GUIDE.md` | ROOT DISCOVERY GUIDE — how MiniAndroid locates a root candidate | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_DISCOVERY_INDEX.md` | ROOT DISCOVERY INDEX — MASTER CAMPAIGN 3/M8 (2026-09-10) | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_IMPACT_MATRIX.md` | ROOT IMPACT MATRIX — MASTER CAMPAIGN 3/M8 (2026-09-10) | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_LAW_COMPLETENESS_MATRIX.md` | ROOT LAW COMPLETENESS MATRIX (MASTER CAMPAIGN 4) | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_LAW_GLOBAL_AUDIT.md` | ROOT LAW GLOBAL AUDIT (MASTER-6 → MASTER CAMPAIGN 4 update) | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_LAW_IMPACT_REPORT.md` | ROOT LAW IMPACT REPORT (MASTER-6 → MASTER CAMPAIGN 4) | runtime bugs (root registry) | KEEP |
| `docs/research/ROOT_LAW_IMPLEMENTATION_ROADMAP.md` | ROOT LAW IMPLEMENTATION ROADMAP (MASTER-6 → MASTER CAMPAIGN 4 → MASTER CAMPAIGN 3/M8) | runtime bugs (root registry) | KEEP |
| `docs/runtime/EXP_RULES.md` | MiniAndroid Golden Debug Protocol | runtime bugs (root registry) | KEEP |
| `docs/runtime/knowledge/campaign008/MINIANDROID_EXTERNAL_KNOWLEDGE_MASTER_008.md` | MINIANDROID EXTERNAL KNOWLEDGE MASTER — UNIFIED_008 | runtime bugs (root registry) | KEEP (knowledge core) |
| `docs/agent-index/REPO_MAP.md` | REPO_MAP — deterministic repository summary (generated; HEAD `bcfd4405`) | runtime general / project infra | GENERATED |
| `docs/build/HELPER_SOURCE_LIST.md` | HELPER_SOURCE_LIST — MiniAndroid Open-Source Source & Tool Intelligence | runtime general / project infra | KEEP |
| `docs/build/MINGW_DEBS_LEDGER.md` | MINGW cross-toolchain .deb externalization ledger — S19 governance repair (2026-12-10) | runtime general / project infra | KEEP |
| `docs/compatibility/ANDROID_BOOTSTRAP_MATRIX.md` | Android Bootstrap Matrix | runtime general / project infra | KEEP |
| `docs/compatibility/APK_LOADING_IMPACT_MATRIX.md` | APK LOADING IMPACT MATRIX — M8 (2026-09-10) | runtime general / project infra | KEEP |
| `docs/compatibility/APPLICATION_MATRIX.md` | Application Compatibility Matrix — canonical status at S51 finalization | runtime general / project infra | KEEP |
| `docs/compatibility/CAPABILITY_MATRIX.md` | Capability Matrix — evidence-backed (S74) | runtime general / project infra | KEEP |
| `docs/compatibility/COMPATIBILITY_CLOSURE_MATRIX.md` | COMPATIBILITY CLOSURE MATRIX — M8 (2026-09-10) | runtime general / project infra | KEEP |
| `docs/compatibility/EXECUTION_MATRIX.md` | docs/compatibility/EXECUTION_MATRIX.md — S22 MASTER MISSION (ROOT CLOSURE + REAL APK EXECUTION) | runtime general / project infra | KEEP |
| `docs/compatibility/MASTER_CURRENT_GAP_MATRIX.md` | MASTER_CURRENT_GAP_MATRIX — UNIFIED_011.3 | runtime general / project infra | KEEP |
| `docs/compatibility/MASTER_RECONCILIATION_APK_EVIDENCE.md` | MASTER RECONCILIATION — real-APK evidence (PHASE 6, 2026-09-03) | runtime general / project infra | KEEP |
| `docs/compatibility/README.md` | Compatibility Platform — MiniAndroid's Operational Memory (S74) | runtime general / project infra | KEEP |
| `docs/compatibility/TOOL_UTILIZATION.md` | Tool Utilization Matrix (S74 FOLLOW-UP §14) | runtime general / project infra | KEEP |
| `docs/compatibility/legacy_100_audit.md` | LEGACY-100 — the 100 oldest open compatibility issues: audit ledger | runtime general / project infra | KEEP |
| `docs/decisions/README.md` | Architectural Decision Records | runtime general / project infra | KEEP |
| `docs/demos/EVIDENCE.md` | Real APK Execution Proof — Evidence Report (2026-09-04) | runtime general / project infra | KEEP |
| `docs/development/DO_NOT_REINVENT.md` | DO_NOT_REINVENT — the central law, operationalized | runtime general / project infra | KEEP |
| `docs/development/START_HERE.md` | UNIFIED_011_1_CANONICAL_HANDOFF — START HERE | runtime general / project infra | KEEP |
| `docs/development/STUB_DEBT.md` | MiniAndroid STUB_DEBT Ledger | runtime general / project infra | KEEP |
| `docs/forensics/HISTORICAL_BLOAT_REPORT.md` | S51 — Historical Bloat Report (PHASE 9) | runtime general / project infra | KEEP |
| `docs/forensics/HISTORY_PURGE_PLAN.md` | S51 — History Purge Plan (PHASE 9) | runtime general / project infra | KEEP |
| `docs/maintenance/CLOSURE_QUEUE.md` | docs/maintenance/CLOSURE_QUEUE.md — MASTER MISSION: ROOT CLOSURE + REAL APK EXECUTION (S22) | runtime general / project infra | KEEP (process) |
| `docs/maintenance/F_LEDGER_CLOSURE_S35.md` | F-LEDGER CLOSURE — S35 (session 35): every open F-number resolved | runtime general / project infra | KEEP (process) |
| `docs/maintenance/NOT_DONE.md` | NOT_DONE — what remains broken, missing, or unproven (updated 2026-09-03) | runtime general / project infra | KEEP (process) |
| `docs/maintenance/issue9_reconciliation_S51final.md` | Issue #9 reconciliation payload — S51 finalization (2026-09-17) | runtime general / project infra | KEEP (process) |
| `docs/maintenance/recovery/RECOVERY_README.md` | Recovery forensics snapshot | runtime general / project infra | KEEP (process) |
| `docs/maintenance/repository-structure-migration.md` | Repository Structure Migration (2026-09-12) | runtime general / project infra | KEEP (process) |
| `docs/maintenance/s27_session_record.md` | S27 — MASTER CAMPAIGN 3 continuation — session evidence record | runtime general / project infra | KEEP (process) |
| `docs/maintenance/worklog.md` | MiniAndroid Project Worklog | runtime general / project infra | KEEP (process) |
| `docs/migration/CODER_MIGRATION_PROTOCOL.md` | CODER MIGRATION PROTOCOL — the permanent old-to-new baseline transition law | runtime general / project infra | KEEP |
| `docs/migration/CODER_RECOVERY_PROTOCOL.md` | CODER RECOVERY PROTOCOL — MiniAndroid-Compatibility-Runtime | runtime general / project infra | KEEP |
| `docs/migration/S18M_ALL_CODER_HANDOFF.md` | S18m — UNIVERSAL ALL-CODER HANDOFF PACKAGE (Session 18 final campaign) | runtime general / project infra | KEEP |
| `docs/migration/SESSION_HANDOFF_TEMPLATE.md` | SESSION HANDOFF TEMPLATE — copy, fill, commit | runtime general / project infra | KEEP |
| `docs/research/AGENT_FINDINGS_VALIDATION.md` | AGENT_FINDINGS_VALIDATION — findings are leads, HEAD is the judge | runtime general / project infra | KEEP |
| `docs/research/AGENT_FINDING_AUDIT.md` | AGENT_FINDING_AUDIT (campaign §4 — master status table) | runtime general / project infra | KEEP |
| `docs/research/CAMPAIGN_EXTERNAL_REFERENCE_AND_EXECUTION_FINAL.md` | CAMPAIGN FINAL — EXTERNAL REFERENCE + EXECUTION (§40/§37) | runtime general / project infra | KEEP |
| `docs/research/COMPATIBILITY_REFERENCE_MATRIX.md` | MiniAndroid Compatibility Reference Matrix | runtime general / project infra | KEEP |
| `docs/research/EXTERNAL_KNOWLEDGE_TRANSFER.md` | EXTERNAL KNOWLEDGE TRANSFER — what we learned and what we did with it (§33) | runtime general / project infra | KEEP |
| `docs/research/FINAL_EXTERNAL_RESEARCH_AUDIT.md` | FINAL EXTERNAL RESEARCH AUDIT | runtime general / project infra | KEEP |
| `docs/research/GITHUB_EVIDENCE_INDEX.md` | GITHUB_EVIDENCE_INDEX — §20/§21 authoritative achievement→evidence map | runtime general / project infra | KEEP |
| `docs/research/GITHUB_RESEARCH_INDEX.md` | GITHUB_RESEARCH_INDEX — §26 permanent institutional memory | runtime general / project infra | KEEP |
| `docs/research/MASTER_EXTERNAL_REFERENCE_MATRIX.md` | MASTER EXTERNAL REFERENCE MATRIX (§31) | runtime general / project infra | KEEP |
| `docs/research/REFERENCE_PROJECT_MATRIX.md` | REFERENCE_PROJECT_MATRIX — canonical reference inventory (§18/§3/§4) | runtime general / project infra | KEEP |
| `docs/research/REUSE_REDUCTION_REPORT.md` | REUSE_REDUCTION_REPORT — §11/§22 measurable reuse-first outcomes | runtime general / project infra | KEEP |
| `docs/research/REUSE_TRANSFER_MATRIX.md` | REUSE_TRANSFER_MATRIX — §37 research→code tracker | runtime general / project infra | KEEP |
| `docs/research/TRANSFER_MATRIX.md` | TRANSFER_MATRIX — research-to-code, this campaign's §18 table | runtime general / project infra | KEEP |
| `docs/research/auxiliary-repo-studies.md` | Auxiliary Repository Studies — Task 5 (source-level, exact-URL law) | runtime general / project infra | KEEP |
| `docs/research/external-gap-analysis.md` | External Gap Analysis — what MiniAndroid still lacks, ranked by evidence | runtime general / project infra | KEEP |
| `docs/research/external-mechanism-matrix.md` | External Mechanism Matrix — provenance-tracked | runtime general / project infra | KEEP |
| `docs/research/external-repositories.md` | External Repositories — Canonical Inventory | runtime general / project infra | KEEP |
| `docs/research/knowledge-transfer-log.md` | Knowledge Transfer Log — external mechanism → MiniAndroid | runtime general / project infra | KEEP |
| `docs/research/layout-study.md` | Layout Study — MeasureSpec propagation and container laws | runtime general / project infra | KEEP |
| `docs/research/source-forensics/MASTER_SOURCE_DIFFERENTIAL_LEDGER.md` | MASTER SOURCE DIFFERENTIAL LEDGER | runtime general / project infra | KEEP |
| `docs/research/source-forensics/SOURCE_ARCHIVE_MATRIX.md` | SOURCE ARCHIVE MATRIX — COMPLETE CROSS-ARCHIVE DIFFERENTIAL AUDIT | runtime general / project infra | KEEP |
| `docs/research/source-forensics/SOURCE_FORENSICS_REPORT.md` | SOURCE FORENSICS REPORT — COMPLETE CROSS-ARCHIVE SOURCE DIFFERENTIAL AUDIT | runtime general / project infra | KEEP |
| `docs/research/source-forensics/SOURCE_KNOWLEDGE_CROSSCHECK.md` | SOURCE KNOWLEDGE CROSSCHECK | runtime general / project infra | KEEP |
| `docs/research/source-forensics/SOURCE_ZIP_HYGIENE_REPORT.md` | SOURCE ZIP HYGIENE REPORT — FINAL CANONICAL DISTRIBUTION ARTIFACT | runtime general / project infra | KEEP |
| `docs/research/source-forensics/evidence/A10_unique_blobs/3aff1e07cc56_MASTER_PROJECT_STATE_011.md` | MASTER_PROJECT_STATE_011 — canonical project state | runtime general / project infra | KEEP |
| `docs/research/source-forensics/evidence/A10_unique_blobs/4d521892ee4e_README.md` | MiniAndroid | runtime general / project infra | KEEP |
| `docs/research/source-forensics/evidence/A10_unique_blobs/9a5d236ffa4f_START_HERE.md` | START_HERE — UNIFIED_011_CANONICAL_HANDOFF package | runtime general / project infra | KEEP |
| `docs/research/source-forensics/evidence/A10_unique_blobs/9f251137ea29_RELEASE_NOTES_UNIFIED_011.md` | RELEASE NOTES — UNIFIED_011_CANONICAL (tag `v0.11-unified-011`) | runtime general / project infra | KEEP |
| `docs/research/source-forensics/evidence/A10_unique_blobs/f16d3c2c2e09_MASTER_CHANGELOG_KNOWLEDGE_011.md` | MASTER_CHANGELOG_KNOWLEDGE_011 — full history & provenance-graded knowledge | runtime general / project infra | KEEP |
| `docs/runtime/AI_AGENT_CONTEXT.md` | MiniAndroid Project - AI Agent Context Document | runtime general / project infra | KEEP |
| `docs/runtime/COLLECTION_RUNTIME_STATUS.md` | EXP-054 — Collection Runtime Status | runtime general / project infra | KEEP |
| `docs/runtime/CURRENT_TRUTH_011_1.md` | CURRENT_TRUTH_011_1 | runtime general / project infra | KEEP |
| `docs/runtime/DEVELOPMENT_WORKFLOW.md` | Development Workflow Guide | runtime general / project infra | KEEP |
| `docs/runtime/FRESH_CLONE_VERIFICATION.md` | Fresh Clone Verification Report | runtime general / project infra | KEEP |
| `docs/runtime/FUTURE_ROADMAP.md` | Future Roadmap: EXP-023 Onward | runtime general / project infra | KEEP |
| `docs/runtime/GITHUB_UPLOAD_PLAN.md` | GitHub Upload Plan | runtime general / project infra | KEEP |
| `docs/runtime/PRE_GITHUB_PUSH_AUDIT.md` | Pre-GitHub Push Integrity Audit | runtime general / project infra | KEEP |
| `docs/runtime/PROJECT_STATE_AUDIT.md` | MiniAndroid Project State Audit | runtime general / project infra | KEEP |
| `docs/runtime/TEST_CORPUS_POLICY.md` | MiniAndroid Test Corpus Policy | runtime general / project infra | KEEP |
| `docs/runtime/architecture-current.md` | MiniAndroid Current Architecture (Source-Based) | runtime general / project infra | KEEP |
| `docs/runtime/architecture.md` | MiniAndroid Runtime v0.1 — Architecture Document | runtime general / project infra | KEEP |
| `docs/runtime/dependency-map.md` | MiniAndroid Runtime — Dependency Map | runtime general / project infra | KEEP |
| `docs/runtime/execution-flow.md` | MiniAndroid Runtime — Execution Flow Document | runtime general / project infra | KEEP |
| `docs/runtime/knowledge/ANDROID_SILENT_FALSE_SUCCESS_MAP.md` | Android Silent False-Success Map | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/CODER2_KNOWLEDGE.md` | Coder 2 Knowledge Archive | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/CODER3_KNOWLEDGE.md` | Coder 3 Knowledge Archive | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/CODER_KNOWLEDGE_INDEX.md` | Coder Knowledge Index — HISTORICAL (2026-08-26 era record) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/CODER_MAIN_KNOWLEDGE.md` | Coder-Main (Primary) Knowledge Archive | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/MINIANDROID_EXTERNAL_RUNTIME_INDEX.md` | MINIANDROID EXTERNAL RUNTIME INDEX — (mirror of WS-C5 index for repo placement) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/MINIANDROID_EXTERNAL_RUNTIME_KNOWLEDGE.md` | MINIANDROID EXTERNAL RUNTIME KNOWLEDGE (WS-C5) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/OA_API_MAP.md` | Open-Source App API Map | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/SOURCE_REFERENCE_INDEX.md` | Source Reference Index | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/UNIFIED_CODER_MASTER_TRANSFER.md` | UNIFIED_CODER_MASTER_TRANSFER | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C2_EVIDENCE.md` | WS-C2 EVIDENCE — campaign evidence list (per §14) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C2_KNOWLEDGE.md` | WS-C2 KNOWLEDGE — Graphics / Text / Image / Animation / Audio-Visual | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C2_PRIMARY_TRANSFER.md` | WS-C2 PRIMARY TRANSFER | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C3_CORPUS.md` | WS-C3 CORPUS — Corpus status in the Unified campaign | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C3_PRIMARY_TRANSFER.md` | WS-C3 PRIMARY TRANSFER | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C4_PRIMARY_TRANSFER.md` | WS-C4 PRIMARY TRANSFER | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C4_TOOL_MATRIX.md` | WS-C4 TOOL MATRIX — open-source tooling matrix (WS-C4-RESEARCH merged) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C4_TO_C2_C3.md` | WS-C4 → WS-C2 TRANSFER (tooling findings relevant to graphics/text/animation) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/WS-C5_PRIMARY_TRANSFER.md` | MINIANDROID EXTERNAL RUNTIME INDEX (WS-C5) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign005/TASKS_UNIFIED_005.md` | TASKS_UNIFIED_005.md — MiniAndroid Unified Campaign 005 | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign005/UNIFIED_005_INDEX.md` | UNIFIED_005_INDEX.md | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign006/EXP-117_to_120_runtime_push.md` | EXP-117/118/119/120 — Runtime push evidence (Campaign 004, T31-T43) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign006/TASKS_CAMPAIGN005_MASTER.md` | TASKS_CAMPAIGN005_MASTER.md — CODER 5: Open-Source Reuse + Real APK Validation | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/API_U007.md` | API — UNIFIED_007 | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/ARCHITECTURE_U007.md` | ARCHITECTURE — UNIFIED_007 runtime | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/CODE_REDUCTION_008.md` | CODE REDUCTION — UNIFIED_008 (charter §25) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/DO_NOT_REINVENT_008.md` | DO NOT REINVENT — UNIFIED_008 | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/GLES_INVESTIGATION_008.md` | GLES INVESTIGATION — UNIFIED_008 (charter §14/§15) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/OPEN_SOURCE_AUDIT_008.md` | OPEN SOURCE AUDIT — UNIFIED_008 (methodology + catalog summary, charter §2/§23/§35) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/OPEN_SOURCE_REJECTED_008.md` | OPEN SOURCE REJECTED — UNIFIED_008 (with reasons, charter §36/§29) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/OPEN_SOURCE_USED_008.md` | OPEN SOURCE USED — UNIFIED_008 (adoption evidence, charter §36) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/QUICKSTART_U007.md` | QUICKSTART — 60 seconds to real APK execution | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/README_U007.md` | MiniAndroid — UNIFIED_007 FINAL | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/REGRESSION_008.md` | REGRESSION — UNIFIED_008 (charter §27) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/SELF_VERIFY_008.md` | SELF-VERIFICATION — UNIFIED_008_FINAL.zip (charter §43) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign008/STATUS_U007.md` | STATUS — UNIFIED_007 (auto-generated from evidence) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/CODE_REDUCTION_009.md` | CODE_REDUCTION_009 — §29 source-reduction audit | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/DO_NOT_REINVENT_009.md` | DO_NOT_REINVENT_009 — standing orders derived from evidence | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/GITHUB_MINING_009.md` | GITHUB_MINING_009 — Open-Source Deep Mining Catalog | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/OPEN_SOURCE_AUDIT_009.md` | OPEN_SOURCE_AUDIT_009 — Campaign 009 Open-Source Audit | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/OPEN_SOURCE_REJECTED_009.md` | OPEN_SOURCE_REJECTED_009 — every rejection carries a reason | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/OPEN_SOURCE_USED_009.md` | OPEN_SOURCE_USED_009 — what was actually used, with provenance | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/REAL_APK_MATRIX_009.md` | REAL_APK_MATRIX_009 — per-APK independent criteria (§33) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/REGRESSION_009.md` | REGRESSION_009 — every adoption re-verified (§35) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign009/UNIFIED_009_INDEX.md` | UNIFIED_009_FINAL — Campaign 009 Index & Scoreboard | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/CODE_REDUCTION_010.md` | CODE_REDUCTION_010 — LoC before/after per replacement (R27) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/DIFFERENTIAL_TESTING_010.md` | DIFFERENTIAL_TESTING_010 — oracles and three-way comparisons (R22) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/DO_NOT_REINVENT_010.md` | DO_NOT_REINVENT_010 — the standing law + ledger updates | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/GLES_BACKEND_COMPARISON_010.md` | GLES_BACKEND_COMPARISON_010 — R9 evaluation record | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/OPEN_SOURCE_ADOPTIONS_010.md` | OPEN_SOURCE_ADOPTIONS_010 — what was actually adopted, with evidence (§1) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/OPEN_SOURCE_REJECTIONS_010.md` | OPEN_SOURCE_REJECTIONS_010 — candidates evaluated and not adopted (evidence-based) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/OPEN_SOURCE_REPLACEMENT_AUDIT_010.md` | OPEN_SOURCE_REPLACEMENT_AUDIT_010 — MiniAndroid subsystem census (§2) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/REAL_APK_MATRIX_010.md` | REAL_APK_MATRIX_010 — 31 real APKs, honest per-criteria (R23) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/knowledge/campaign010/REGRESSION_010.md` | REGRESSION_010 — after EVERY major adoption (R28/R29/R31) | runtime general / project infra | KEEP (knowledge core) |
| `docs/runtime/runtime-status.md` | MiniAndroid Runtime v0.1 - Runtime Status | runtime general / project infra | KEEP |
| `docs/security/SECURITY_AUDIT.md` | Security Audit — S49 | runtime general / project infra | KEEP |
| `docs/testing/CURRENT_HEAD_BASELINE.md` | CURRENT_HEAD_BASELINE — REUSE-FIRST CAMPAIGN §1 | runtime general / project infra | KEEP |
| `docs/testing/MASTER3_BASELINE_MATRIX.md` | MASTER CAMPAIGN 3 — §1 BASELINE MATRIX (RE-CAPTURE) | runtime general / project infra | KEEP |
| `docs/testing/TEST_MATRIX.md` | TEST_MATRIX — domain status (CAMPAIGN 011 §18) | runtime general / project infra | KEEP |
| `docs/testing/VERIFIED_TESTS.md` | VERIFIED_TESTS — how to rebuild and rerun every protecting test (2026-09-02) | runtime general / project infra | KEEP |
| `docs/tooling/TOOLING_BASELINE.md` | TOOLING BASELINE — PHASE 0 REPORT (brief §45) | runtime general / project infra | KEEP |
| `docs/tooling/TOOLS_INVENTORY_S52.md` | TOOLS_INVENTORY_S52 — tools/ & scripts/ audit (compact) | runtime general / project infra | KEEP |

_rows: 191_

## 3. Era trees — directory-level summaries (full lists via `git ls-files <dir>`)

| Tree | Files (.md) | Status | What lives here |
|---|---|---|---|
| `docs/history/` | 101 | HISTORY | archived campaign/session history moved out of the active tree |
| `docs/evidence/` | 209 | EVIDENCE | compact per-issue/per-campaign evidence + screenshot galleries + s52_asc cards + residue record |
| `docs/releases/` | 10 | HISTORY | release notes + manifests |
| `docs/runtime (root era reports)` | 100 | HISTORY (era experiment report) | era experiment/campaign reports |
| `docs/runtime/compatibility` | 1 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/evidence` | 1 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/exec-plans` | 2 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/exp036` | 2 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/exp042` | 5 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/exp045` | 2 | HISTORY (era experiment dir) | era experiment/campaign reports |
| `docs/runtime/light_corpus` | 2 | HISTORY (era experiment dir) | era experiment/campaign reports |

Tracked JSON classes: battery/test indexes (`docs/testing/BATTERY_INDEX.json`),
release manifests (`docs/releases/RELEASE_MANIFEST.json`), nav twins
(`docs/INDEX.json`), generated agent index (`docs/agent-index/SYMBOL_INDEX.json`),
per-run result records (`docs/evidence/**.result.json`), golden/expected oracles
(`miniandroid/golden/`), registry (`miniandroid/APK_REGISTRY.json`,
`root_registry.json` at repo root, 349 roots). Raw web-scrape dumps under
`docs/runtime/research/raw/` were removed from the tree in S52 (record:
`docs/evidence/S52_RESIDUE_RECORD.md`); conclusions survive in the research docs.

## 4. Duplicate / merge candidates (merge only after proof; S52 findings)

| Files | Finding | Action |
|---|---|---|
| `docs/evidence/SCREENSHOT_INDEX.md`, `_013.md`, `_S51.md` | era screenshot indexes — all superseded by the canonical achievements file | SUPERSEDED pointer added; content frozen |
| `docs/INDEX.md` + `docs/INDEX.json` | twins by design (human + machine) | KEEP both, linked |
| `docs/evidence/CURRENT_COMPATIBILITY_MATRIX.md` vs `docs/compatibility/MASTER_CURRENT_GAP_MATRIX.md` | two compatibility matrices with overlapping scope | MERGE-CANDIDATE — consolidate into `docs/APPLICATION_MATRIX.md` when the matrix lands |
| `docs/CAMPAIGN_FINAL_REPORT*.md`, `MASTER_CAMPAIGN4_FINAL_REPORT.md`, `docs/evidence/campaign014/MASTER4_FINAL_REPORT.md` | era campaign finals, distinct scopes | KEEP as HISTORY (distinct era boundaries; merging would erase them) |

## 5. Knowledge map — where to read for each pipeline stage

`Android APK` → Manifest → Resources → DEX → Class loading → Interpreter →
Android API → Lifecycle → View → Layout → Input → Rendering → Storage →
Concurrency → Compose

| Stage | Upstream knowledge | MiniAndroid implementation | Tests | App evidence | Blocker | Knowledge files |
|---|---|---|---|---|---|---|
| APK/zip | `docs/runtime/knowledge/` (zip/apk structure) | APK parser + `analyze` | battery G06-G08 | every corpus run | — | `docs/runtime/knowledge/*.md` |
| Manifest | AXML docs (`docs/research/`) | AXML decoder, manifest binding | G-chain fixtures | ASC card: Telegram/chessclock manifests | — | research: axml/manifest files |
| Resources/ARSC | ARSC research | aapt2-linked resources, ARSC/style chain (M3) | M3 battery chain | typography goldens | styles edge cases | `G31_FONT_SOURCE.md`, M3 docs |
| DEX/class loading | `docs/runtime/knowledge/` dex files | dalvik_engine.cpp loader | EXP030/032 chain | all runs | — | dex/dalvik knowledge set |
| Interpreter (opcodes) | bytecode docs | real-dalvik interpreter | semantic battery (long/cmp/conv/switch) + EXP052 reg suite | Dooz18 halt = opcode-level evidence | R-NEW-361 ScatterMap long-law | s38 shift-law fixture docs, `R-NEW-361` card |
| Android API (shadows) | EXP032 AOSP reference map | shadow registry | API law battery | per-app REC-MISS counters | long-tail REC-MISS | `EXP032_AOSP_REFERENCE_MAP.md`, `COLLECTION_RUNTIME_STATUS.md` |
| Lifecycle | EXP03x lifecycle research | ActivityThread law chain | F-0xx laws | all SUCCESS apps | fragment-host family R-NEW-331 | lifecycle knowledge set |
| View/Layout | view shadow knowledge | ViewShadow/inflate | hello_widgets golden | unote R-NEW-368 (touch vs paint geometry) | **R-NEW-368** | S38/S39 records |
| Input | AOSP touch law (View.java 17xxx) | tap/long-press pipeline | tictactoe 9/9 | tictactoe L9; chessclock L7 | IME stack boundary | input law docs |
| Rendering | rendering research | frame pipeline + JPG evidence | pixel goldens | 6 full-render apps | blank Compose class `31ddd4d5` | rendering knowledge set |
| Storage | prefs/db laws | SharedPreferences (R-NEW-367), SQLite file | S52 persistence experiment | chessclock/unote round-trip | state-delta ladder pending | R-NEW-367 record |
| Concurrency | Unsafe/atomicfu contract (S39) | shadow dispatch + CAS | S24-COLL probe | dooz23 DI chain | R-NEW-344 recomposer suspension | S39/S40 records |
| Compose | compose sources (`upstream/s43`) | composition machinery | F-016 honesty | dooz23 pipeline; blank frames | **R-NEW-344** + `31ddd4d5` frame class | `docs/upstream/INDEX.md`, S40-S43 records |
| Telegram init | ASC startup card | — (init frontier) | — | 540 s init, no frame | REC-MISS init chain | `docs/evidence/s52_asc/README.md` |

## 6. Subsystem coverage census (files per subsystem)

| Subsystem | .md files |
|---|---|
| runtime general / project infra | 1804 |
| game compatibility | 427 |
| runtime bugs (root registry) | 117 |
| Dooz | 112 |
| concurrency | 80 |
| rendering | 55 |
| Compose | 38 |
| DEX/Dalvik | 35 |
| Resources/ARSC/AXML | 30 |
| Telegram | 29 |
| OpenJDK/desugar | 17 |
| input | 11 |
| lifecycle | 8 |
| storage | 8 |
| AOSP | 6 |
| WineDroid | 2 |
| ASC | 1 |
| ART | 1 |
| bundletool | 1 |
| Paparazzi | 1 |
| Robolectric | 1 |

_Generated by `scripts/s52_gen_knowledge_index.py` — do not hand-edit rows;
hand knowledge belongs in the files themselves._

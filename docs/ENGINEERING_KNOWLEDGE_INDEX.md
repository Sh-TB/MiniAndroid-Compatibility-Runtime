# ENGINEERING KNOWLEDGE INDEX (engineering-state entry point — SECONDARY)

> **Scope (S19 knowledge-consolidation law):** this is the entry point for the
> ENGINEERING-STATE family only (current state, architecture, verified laws,
> regression anchors, gaps, backlog, publication status). The CANONICAL knowledge
> navigation index is [`docs/KNOWLEDGE_INDEX.md`](KNOWLEDGE_INDEX.md) (S52 law,
> generated from the tracked tree by `scripts/s52_gen_knowledge_index.py`); the
> concept-navigation hub is [`docs/INDEX.md`](INDEX.md). When this file and
> KNOWLEDGE_INDEX disagree, KNOWLEDGE_INDEX wins and this file gets regenerated.
>
> Updated: 2026-12-10. Read the canonical index first, then this file for the
> engineering-state family. Everything here is verified against the repository
> state of 2026-12-10 unless tagged otherwise.

## One-paragraph state

MiniAndroid is a from-scratch Android compatibility runtime (C++ engine, `miniandroid/`) that runs
real APKs by translating Dalvik bytecode with law-based API shadows. Remote main is
`ac5beb2cf` (TWOAPP-8 session-2 evidence). Local main is `65f1a3300` = remote + 9 recovered
verification patches (TWOAPP-9 recovery, F-NEW-815, F-NEW-814, F10 half-a, integration ledger,
F754-P1 fsync, F754-P3 SQLite nesting, handoff, F7 core math) + 1 WIP snapshot. All publication
channels (push/comment/artifact-download) are auth-blocked — see
[GITHUB_PUBLICATION_PROTOCOL.md](GITHUB_PUBLICATION_PROTOCOL.md) §1.

## Files (what each answers)

| File | Question it answers |
|---|---|
| ENGINEERING_CURRENT_STATE.md | What works / broken / local-only / remote / blocked — NOW |
| ENGINEERING_ARCHITECTURE_MAP.md | Which TU actually executes; dispatch layers; object model; split-TU constraints |
| ENGINEERING_VERIFIED_LAWS.md | Every verified law with evidence + hashes + tests |
| ENGINEERING_REGRESSION_CATALOG.md | Wall anchors, fixture hashes, restore commands, wall scripts |
| ENGINEERING_UNRESOLVED_GAPS.md | Known-open problems with precise failing boundaries |
| ENGINEERING_HANDOFF.md | What to do next, in order |
| ENGINEERING_PUBLICATION_STATUS.md | Per-issue publication ledger (COMMENT_PUBLISHED vs PENDING) |
| ENGINEERING_BACKLOG_100.md | 100+ actionable tasks with IDs/priorities/dependencies |
| GITHUB_PUBLICATION_PROTOCOL.md | How to publish anything, incl. the fetch stale-cache law |
| MAINLINE_INTEGRATION_LEDGER.md | Achievement-by-achievement reconciliation (2026-12-03/04) |
| MAINLINE_INTEGRATION_HANDOFF.md | Recovery narrative + commands (twoapp9) |
| TWOAPP_9_ACTIVE_BACKLOG.md | T9-M01..M25 medium task queue with acceptance criteria |
| TWOAPP_9_HANDOFF.md | TWOAPP-9 specifics |

## The three non-negotiable laws of this campaign

1. **Nothing verified stays only in memory** — every discovery lands in these files (mandate Part B).
2. **Nothing lands on main without wall re-verification in the current sandbox** — unit success ≠ runtime success (F10/F11).
3. **Every coder claim tested by us gets an explicit approve/reject answer with reasons in the issue** — comment link recorded (user law, 2026-12-04).

## Git lineage map (2026-12-04)

```
remote main  ac5beb2cf  (TWOAPP-8 session-2 evidence; includes TWOAPP-7/8 waves)
  └─ local main 65f1a3300 = ac5beb2cf + [9 am'd patches cdd72b19e..07215bbdb] + [WIP cherry-pick]
backups: backup/main-ea3deb33 (pre-rebase TWOAPP-6 chain), backup/main-290e347a (d7fe7c6c-based replay)
recovery source: scripts/preserved_untracked_20261204/patches/patches_twoapp9_integration/0001..0009
```

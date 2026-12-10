# CODER MIGRATION PROTOCOL — the permanent old-to-new baseline transition law

Status: ACTIVE PERMANENT RULE (Session 18, 2026-12-10)
Owner: release engineering (the main coder role)
Applies to: every coder, every workstream, every branch that does not already sit on the canonical baseline.

---

## 0. THE CANONICAL BASELINE RULE (permanent)

**The canonical baseline is `origin/main` at the `v0.0.7.1` tag (the
BANTAM release, 2026-12-10).**

- Every NEW development task starts from this baseline (branch off
  `main` at the tag, or from the current `main` tip if it has advanced
  with post-release work).
- Every MIGRATED development task must reconcile against this baseline
  before further work.
- `origin/s18` (campaign tip `a38cc40e` + the v0.0.7.1 release docs) is
  the immediate ancestor lineage of the tag — identical at publication,
  kept as the campaign alias. The earlier adopted baseline
  `s18 @ 059ee86e` is superseded history.
- `main` @ `698546ee` (the pre-campaign base) is the shared ancestry
  base, NOT the development baseline: it lacks the S16–S18
  reconstruction, Build Intelligence, S17 diagnostics, S18 Tracker
  Release 2 and the app-campaign waves 1–3.
- No parallel development branch may silently become an alternative
  baseline. Any exception (a hotfix lane, a release branch) must be
  explicitly documented here and approved by the release owner.
- Every handoff must state its exact base commit. Every patch must state
  its source commit. New coders start from the canonical baseline.

Why this rule exists: this repository has a documented history of session
recycles, evidence-only deltas and branch fragmentation (see
`docs/CODER_RECOVERY_PROTOCOL.md` and the S16-F reconciliation). One
named, published, recoverable baseline is the cure.

## 1. Before migration — the per-coder inventory

For EACH coder or workstream still on an older baseline, collect BEFORE
touching anything:

1. Coder identity (GitHub handle / issue record / branch name).
2. Previous session and branch.
3. Previous base commit (the merge-base with the old mainline).
4. Current HEAD of their branch.
5. Working-tree state and uncommitted changes (if a worktree exists).
6. Existing commits not present in the canonical baseline
   (`git log --oneline s18..<their-branch>`; note: file-level absorption
   must ALSO be checked — see §3 step 3).
7. Open Issues assigned to / authored by that coder.
8. Pending pull requests.
9. Unfinished implementation tasks (from their issue record).
10. Existing test evidence (which batteries ran, results, logs).
11. Build artifacts and test dependencies (note them; they are
    regenerable unless proven otherwise).
12. Preserved patches and handoff files (recovery bundles, session
    reports, preservation Issues).

## 2. Preserve before moving — the no-loss law

Before changing a coder's branch or worktree:

- Preserve uncommitted changes (`git stash`, `git diff > patch`, or a
  WIP commit on their branch).
- Create a recoverable checkpoint: a `git bundle create <workstream>.bundle
  <base>..<branch>` plus `git format-patch <base>..<branch>` stored under
  `evidence/migration/<workstream>/`.
- Preserve unique commits (they stay on the remote branch — remote
  branches are never deleted during migration).
- Preserve patches, test logs, screenshots and other evidence: copy
  into `evidence/migration/<workstream>/` (force-add: the evidence tree
  is gitignored by default) or link to the existing evidence Issue.
- Preserve unfinished work and technical knowledge as comments on the
  ORIGINAL Issue — never open a new Issue to avoid updating the original
  record.

## 3. The migration procedure (repeatable, executable)

1. **Fetch the canonical baseline:**
   `git fetch origin s18:s18-canonical` (or rebase onto `origin/s18`).
2. **Inventory old commits:** list every commit unique to the old branch.
3. **Establish content-level truth:** commit lists are NOT enough — an
   unmerged commit's content may have been re-landed on the mainline by
   a later commit (this happened to wave10 and audit/s236). For each
   file the old branch touches, check presence/content against the
   canonical baseline (`git cat-file -e s18:<path>`, then diff).
4. **Identify shared ancestry** (`git merge-base`).
5. **Classify every change** into exactly one of:
   - `ALREADY INCLUDED` — content present on the canonical baseline
     (verified at file level, not by assumption);
   - `SAFE TO PORT` — applies cleanly (`git apply --check` or
     cherry-pick without conflict), semantics still wanted;
   - `REQUIRES ADAPTATION` — the same idea must be re-implemented
     because the canonical baseline changed the surrounding code;
   - `CONFLICTS` — contradicts canonical-baseline behavior; resolve by
     evidence (run both behaviors, keep the one the real-app evidence
     supports, document the other);
   - `OBSOLETE / SUPERSEDED` — the canonical baseline replaced the
     approach, or the defect no longer exists;
   - `INCOMPLETE / NEEDS INVESTIGATION` — cannot be classified without
     running it; schedule the run.
6. **Apply** the required changes (port / adapt / document conflicts).
   Never blind-reset an old branch onto the baseline; never discard old
   commits (the remote branch is the preservation record).
7. **Build** the affected code (incremental where valid).
8. **Run the relevant regression tests** for every touched subsystem,
   plus the focused tests of the ported change.
9. **Verify no regression** on the previously-validated faces that the
   change could affect (the pinned 4-APK matrix is the standing
   reference: AnotherMonitor / DroidTop / Mancala / CPU Stats).
10. **Record** the resulting commit, the classification table, and the
    evidence in `docs/MIGRATION_REGISTRY.md` (update the coder's row)
    AND on the original Issue.

## 4. Migration completion — what "migrated" means

A coder is MIGRATED only when ALL of the following hold:

- [ ] Outstanding work reconciled (classification table complete, every
      row either applied or explicitly closed with evidence);
- [ ] Their resulting development environment is demonstrably based on
      the canonical baseline (their next commit's parent is on `s18`'s
      line, or their branch's merge-base with `s18` is their declared
      new base);
- [ ] Focused build + tests green for the ported parts;
- [ ] The original Issue updated with the migration record;
- [ ] The registry row updated with: new base commit, port status,
      validation, evidence pointer.

Fetching the new branch alone is NOT migration. A clean `git pull` is
NOT migration. The reconciliation table is the migration.

## 5. Anti-fragmentation rules (permanent)

- New tasks must reference the canonical baseline in their Issue.
- New coders must start from the canonical baseline.
- Old coders must follow this protocol (§3).
- Every handoff must identify its exact base commit.
- Every patch must identify its source commit.
- No parallel development branch may silently become an alternative
  baseline; exceptions require explicit documented approval (§0).
- Helper contributions are submitted as reviewable patches + evidence
  against the canonical baseline; the main coder reviews and integrates.
- The registry (`docs/MIGRATION_REGISTRY.md`) is the single source of
  truth for migration state; keep it current at every handoff.

---

## Appendix A — the Session 18 adoption audit (the state this protocol inherits)

Audited 2026-12-10 against `origin/s18 @ 059ee86e`. See
`docs/MIGRATION_REGISTRY.md` for the live registry table.

Technical workstreams (remote branches):

| branch | relationship to canonical s18 | classification |
|---|---|---|
| `wave9/dev-so-clean` @ 1e5c8fb9 | ancestor of `main` ⊂ s18 | ALREADY INCLUDED |
| `exec-achievements-2026-12-03` @ 87a018f0 | ancestor of `main` | ALREADY INCLUDED |
| `spy-reverify-2026-12-02` @ f0993a62 | ancestor of `main` | ALREADY INCLUDED |
| `wave10/dalvik-accel` @ 671d2577 | 15 commits unmerged at the commit level; **file-level residual = 0** (all 153 touched files exist on main; the P0 domain split lives on main) | ALREADY INCLUDED (content-level); verify per §3 step 3 when touching those files |
| `wave9/dev-so-integration` @ 4f34a77f | 3 commits unmerged; superseded by `dev-so-clean` + `wave10` re-landing | SUPERSEDED |
| `audit/s236` @ 0f4e43b3 | code + laws absorbed (s236_port_laws_test on main); residual = raw `evidence/s236/deep_v2/` evidence + 3 scripts | PARTIALLY INCLUDED — residual SAFE TO PORT on demand |
| `audit/m16-litehtml` @ 951ea2bf | NOT absorbed — the optional litehtml prototype (PARITY-OPTIONAL, OFF by default) | NOT IN BASELINE — the documented optional exploration lane; porting requires explicit approval (§0) |
| `cont24/skeleton-light-experiment` @ d723a93e | October measurement experiment; explicitly "test branch only, not merged"; 534 commits, superseded architecture | SUPERSEDED (historical; preserved, not migrated) |
| `gh-pages` @ ab33d08e | documentation site lane | EXEMPT (not a development baseline; documented) |
| `showcase-v1` @ 0fc5aa9d | gallery lane | EXEMPT (not a development baseline; documented) |

GitHub coder records (the "Return to Issue-First Workflow" Issues):
#750 (CODER-001), #749 (CODER-KT001), #747 (CODER-02), #745/#744
(CODER-06), #743 (coder-20261202-160224), #742 (CODER-05), #740
(coder-03), #739 (coder-04) — every one PENDING acknowledgement of the
canonical baseline and migration per §3 (see the registry).

# READY-TO-POST UPDATE — Issue #770 (the campaign master tracker)

**Status: BLOCKED (posting)** — no write credential; see
PUBLICATION_STATUS.md for the exact unblock steps.

---

**Status: S16 FINALIZATION CAMPAIGN COMPLETE (with the explicit
BLOCKED/PARTIAL/PENDING list below)**

- **Commits** (branch `s16`, NOT pushed — blocked; the self-contained
  recovery package: `miniandroid/evidence/session16/recovery/` with the
  bundle + 8-patch series + COMMIT_MAP; independently verified
  recoverable from a fresh anonymous clone):
  - S12–S14 reconstruction: `97383a2c` → `80956d40` → `71ade772`
  - #767: `00b44c8e` · #768 (refuted): `c4778a3a`
  - Gate 3 (Build Intelligence): `2c858545` + `c875592f`
  - Gates 4+5 (observability + RCA v1): `21639be8`
  - S16-F finalization: `87f13457` (Gate 0), `12a78bf1` (Gate 1
    reconciliation), `d26ed433` (Gates 2–5: the adaptive-icon fix,
    consumer semantics, frame correlation, font lifecycle, the RCA
    generator), `682ce93a` (Gate 7 matrix + recovery protocol docs),
    `a24b3c70` (Gate 6 verification) + the final commit(s).
- **Evidence index**: `miniandroid/evidence/session16/
  SESSION16_EVIDENCE_INDEX.md` (issue → commit → test → raw evidence →
  conclusion → next action).

**Completed this campaign (all labeled IMPLEMENTED+TESTED with recorded
reproduction commands):**
1. S12–S16 commit-history reconciliation (all six discrepancies
   resolved with raw evidence; original reports preserved).
2. The adaptive-icon failure→recovery experiment (the campaign's
   centerpiece): the DroidTop request traced to its first confirmed
   failure (READ last-success, DECODE first-failure, exact reason),
   FIXED (the engine resolver now passed at the icon chain + both
   BitmapFactory sites), and the SAME request recovered to DECODE_OK
   with its layers resolved against the app ARSC; a REAL pre-existing
   cycle bug (unbounded recursion on reference cycles) found + fixed;
   15/15 regression laws.
3. Precise consumer semantics: OBJECT_CREATED vs CONSUMER_ASSIGNED vs
   LAYOUT/DRAW_REACHED vs FRAME_PRESENTED; a Bitmap allocation is never
   reported as "displayed".
4. Frame correlation (DRAW_REACHED → FRAME_PRESENTED at the
   presentation boundary; the no-swap-id architectural limit
   documented).
5. Font lifecycle tracing (valid/missing/malformed, asset+resource) +
   behavior-neutral fallback.
6. The root-cause report generator (`scripts/resource_rca.py`) — tested
   on the real failure (CONFIRMED root cause) and its recovery.
7. Build Intelligence re-verified end-to-end (census==probe, G3 A/B
   cycle, ledger history preserved).
8. Real-APK matrix: all four obtainable apps byte-identical to the S15
   references; battery 72/76 with exactly the known four.
9. The permanent coder recovery protocol + handoff template +
   diagnostics entry-point docs.

**BLOCKED (exact blockers + actions)**:
- Remote publication (push + PR): no credential in this sandbox. Action:
  provision a PAT (repo + issues:write), then `git push origin s16:s16`
  + open the PR (base main ← head s16) + post the four prepared issue
  updates in `miniandroid/evidence/session16/issue_updates/`.
- Issue updates (#767/#768/#769/#770): bodies prepared, verified against
  evidence; posting blocked (same credential).
- ProcessLens validation: no APK obtainable (403/404s on every source).

**PARTIAL**:
- Font consumer stages (Typeface → TextView/text draw): request
  correlation NOT_INSTRUMENTED (the TextShaper path carries no request
  ids).
- Drawable/theme success coverage: view-background + ImageView paths
  wired; state-list/nested-reference + theme-attr chains documented
  NOT_INSTRUMENTED.
- Frame correlation: exact for the first 32 drawn requests per frame;
  no per-surface swap ids exist (the renderer limitation).

**PENDING (the next session's ranked backlog)**: see the evidence index's
"Next action" column — the Typeface/text-draw consumer correlation, the
theme-attr success chain, the #769 engine gaps (runtime lane), the
Perfetto/Tracy evaluation.

# [MAIN-CODER][#754] Integration status of audit-derived fixes — COMMENT PAYLOAD (PUBLICATION_PENDING)

> Target: issue #754. Status: PUBLICATION_PENDING (token expired 401; see GITHUB_PUBLICATION_PROTOCOL §1).
> Publish verbatim when a token with Issues:write exists; then record id/url in ENGINEERING_PUBLICATION_STATUS.

---

[MAIN-CODER][2026-12-04] Integration status of the audit-derived fixes (F754 family)

**What we verified and landed (local main = ac5beb2cf + 9-patch recovery bundle; push blocked by token expiry — 401 on all API endpoints, classified TOKEN_EXPIRED per protocol):**

- F754-P1 (prefs durability): self-implemented from the audit's root-cause text — saveToFile() now follows the AOSP AtomicFile chain: O_TRUNC open → rc-checked write → MA_FSYNC(fd) → close → rename → fsync(parent dir). Commit a363dc1a7. Engine rc=0; notepad anchor `894a69b0` byte-stable. We explicitly do NOT claim crash-tested durability semantics (not reproducible in this sandbox).
- F754-P3 (SQLite nesting): self-implemented tx_depth law — nested begin JOINS the outer transaction (depth++), only the outermost end COMMIT/ROLLBACKs, unbalanced end = loud no-op, inTransaction = depth>0. Commit 7c16c3173. DT wall `b7d73a91`×14 byte-stable.

**Relationship to your patch stack (#22 01-F754-P3P4, #26 05-F754-P1W1):** our implementations were written from your audit's root-cause descriptions because artifacts #22/#26 were not downloadable from this sandbox (the issue HTML carries warn_inaccessible_attachments — artifact access requires auth we lack). The implementations are therefore CONVERGENT but NOT diff-verified against your patches. When artifact access unblocks, we will diff both implementations and keep the shared-law union — no duplicate implementations will remain (project rule F15).

**Honest deltas:** fsync semantics = IMPLEMENTED (source-verified, anchors stable), not UNIT_TESTED beyond rebuild+anchors. SQLite depth law = IMPLEMENTED + wall byte-stable. Neither is PUBLISHED_ON_REMOTE_MAIN (push 401). Full ledger: docs/ENGINEERING_VERIFIED_LAWS.md in the local tree; patch bundle preserved at scripts/preserved_untracked_20261204/patches/.

Nothing is removed from main under the no-removal-without-confirmation rule; additions verified per wall. — main-coder session 2026-12-04

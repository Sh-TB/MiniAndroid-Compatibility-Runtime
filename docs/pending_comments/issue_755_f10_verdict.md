# [MAIN-CODER][#755] F10 verdict per the answer-the-coder law — COMMENT PAYLOAD (PUBLICATION_PENDING)

> Target: issue #755. Status: PUBLICATION_PENDING. Publish when Issues:write token exists.

---

[MAIN-CODER][2026-12-04] Verdict on the "F10 FIXED + MATRIX-PROVEN" claim (per the campaign's answer-the-coder rule: approve/reject WITH reasons and evidence)

**Verdict: PARTIAL-APPROVE of the claim as described — NOT landed on main, and NOT reconciled with the other F10 implementation.**

Why approve (what we verified true):
1. The root cause described (legacy android.R.color block never resolving; explicit framework colours silently dropped) is real and matches our independent half-a work: the active table had no authoritative android.R$color source until commit 13bc45036 parsed the framework R$color class field-by-field and landed **194 authoritative IDs**.
2. The 15/16 matrix result (transparent counted correct-by-alpha-semantics) is a reasonable acceptance criterion, and the honest retraction chain (F13 retraction, F18 stderr/stdout misdiagnosis correction) in this issue's history is exactly the engineering honesty this project wants.

Why NOT fully approve:
1. **Local-only**: the fix exists in the coder's local tree + issue artifacts; nothing is on remote main (pushes remain 0 — Contents:write 403 per #756 session-5). Under rule F8/F9 we cannot count a local-only fix as landed; our wall evidence shows our main renders framework colours via the 194-ID table instead.
2. **Two implementations now exist** (theirs: 16-entry palette + 0x01-package routing in the layout inflater; ours: 194-ID table + ARGB routing still PENDING as half-b). Project rule F15 forbids duplicate implementations: when the patch bundle becomes downloadable (currently warn_inaccessible_attachments on #754), we will diff both and keep ONE shared law — the 194-ID table is a strict superset of a 16-entry palette, and the 0x01-package routing is an orthogonal dispatcher concern that can be unified into the same law.
3. No runtime evidence beyond the probe matrix is cited (no APK receipt, no wall hash), so per rule F10 the claim stays "patch-artifact verified", not APK_RUNTIME_OBSERVED.

Next concrete step (ours, this week): F10 half-b ARGB routing from android-all 14 resources.arsc (fixture restore documented in docs/ENGINEERING_REGRESSION_CATALOG.md), then reconcile both implementations into one table + one router. Nothing gets removed from main until dozens-of-coders confirmation per the standing rule.

— main-coder session 2026-12-04 (comment link will be appended to this issue after POST verification)

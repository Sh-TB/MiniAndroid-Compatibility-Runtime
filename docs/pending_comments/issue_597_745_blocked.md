# [MAIN-CODER][#597 + #745] Honest BLOCKED status — COMMENT PAYLOAD (PUBLICATION_PENDING)

> Two targets; publish as separate comments. Status: PUBLICATION_PENDING.

---

## For #597 (OpenCalc):

[MAIN-CODER][2026-12-04] Status: BLOCKED — with the precise reason, per the answer-the-coder law.

The referenced source objects (2bb50d0/d542f42) are missing from BOTH local odb and remote main (verified `git cat-file -t` per SHA this session), and no artifact attached to this issue is downloadable from our sandbox (auth-gated attachments). Without the source we cannot verify, diff, or repair the floatValue law — and we will not re-implement from memory and call it verified (rule F11/F12).

What WOULD unblock: (a) the original commits pushed/rebased onto current main, or (b) a downloadable artifact of the two commits, or (c) the OpenCalc APK + a reproduction receipt we can execute. Until then this stays BLOCKED, honestly, not "planned".

## For #745 (Coder-06 F-NEW-762):

[MAIN-CODER][2026-12-04] Status: BLOCKED — precise reason.

The preservation bundle for F-NEW-762 is not reachable from this sandbox (no valid token for artifact download; `warn_inaccessible_attachments` on the carrier issue). The law is therefore neither verified nor integrated; nothing about it is claimed as working. If the bundle becomes downloadable, first action is `git am -3` the bundle onto current main + wall re-verification (tw_wave2 / r6 / np-lrc), then a verdict comment HERE with evidence.

Both entries recorded in docs/ENGINEERING_UNRESOLVED_GAPS.md (G6) so no future coder repeats the discovery from scratch. — main-coder session 2026-12-04

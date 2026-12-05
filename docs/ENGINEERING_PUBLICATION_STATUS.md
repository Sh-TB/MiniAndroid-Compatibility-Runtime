# ENGINEERING PUBLICATION STATUS — per-item ledger

> The single source of truth for what is PUBLISHED vs PENDING. Never mark PUBLISHED without the
> verification step in GITHUB_PUBLICATION_PROTOCOL §3.

## Channel status (2026-12-04)

| Channel | Status | Evidence |
|---|---|---|
| Git push | BLOCKED — TOKEN_EXPIRED (401) | scripts/auth_probe.sh output, 2026-12-04 |
| Issue comments | BLOCKED — same token 401 | same |
| Artifact download (#754 stack) | BLOCKED — warn_inaccessible_attachments (auth required) | /tmp/i754.html grep |
| Owner-side push | BLOCKED — Contents:write 403 (owner session-5 note on #756) | issue #756 last comment |
| Remote main read | OK — ac5beb2cf confirmed ×2 via ls-remote | this session |

## Payloads PUBLICATION_PENDING (docs/pending_comments/)

| Payload | Target issue | Contents |
|---|---|---|
| issue_754_integration_status.md | #754 | F754-P1/P3 self-implementations landed (a363dc1a7/7c16c3173), relationship to patches #22/#26 (unreconciled until artifacts accessible), wall status |
| issue_755_f10_verdict.md | #755 | coder-law answer: PARTIAL-approve of their claim as described, NOT landed on main; reconciliation plan (G4) |
| issue_756_session_report.md | #756 | integration session report: remote+9 patches+WIP chain, what is now on local main, blockers |
| issue_720_spy_verification.md | #720 | CS-SPY-8/9 laws verified present on main lineage; wall pins; open gaps |
| issue_597_745_blocked.md | #597 + #745 | honest BLOCKED status (sources unreachable) |

Publication procedure when token arrives: PUBLICATION_PROTOCOL §3 (POST → capture id/url → re-GET
verify → record here with COMMENT_PUBLISHED + link).

## Landed-on-local-main ledger (this session, final)

| Commit | Content |
|---|---|
| ac5beb2cf (origin/main) | remote truth incl. TWOAPP-7/8 |
| cdd72b19e | TWOAPP-9 RECOVERY (anim state family, DeviceMetrics chain, warnings, Windows SRCS, win_shims) |
| 223fb2f7d | F-NEW-815 (14/14) |
| a7d84b246 | F-NEW-814 (13/13) |
| 13bc45036 | F10 half-a (194 IDs) |
| 2ddf87d0d | MAINLINE INTEGRATION LEDGER |
| a363dc1a7 | F754-P1 fsync durability |
| 7c16c3173 | F754-P3 SQLite nesting |
| f47791fab | MAINLINE INTEGRATION HANDOFF |
| 07215bbdb | F7 core math (13/13, ±0.15° receipts) |
| 65f1a3300 | WIP-PRESERVE (probe/bundle/debs only — engine files were already in the patches) |
| 087e6cc8c | KNOWLEDGE-SYSTEM (11 docs + payload protocol + backlog 116) |
| de09dc0be | ENG-001 four laws (808 dormant-copy fix, 809 newKeySet handler, 810 getApplicationIcon, 811 Comparator.reversed/compare) — DT/np/lrc GREEN, r6 control-identical |
| cb1c86e81 | PUBLICATION-PREP (payload appendix + patch bundle 0001..0012 + SHA256SUMS) |

None of the above is PUBLISHED_ON_REMOTE_MAIN yet (push blocked: our PAT 401 TOKEN_EXPIRED,
owner Contents:write 403). Patch bundle (12 patches, SHA256SUMS.txt) at scripts/patches_campaign_20261204/
and download/patches_campaign_20261204/ — `git am` onto ac5beb2cf applies cleanly (the 9-patch
prefix was applied once this session; the 12-patch bundle is the superset for the next provisioner).

Wall verification ledger (this sandbox, real runs):
- DT `b7d73a91` ×14 GREEN (tw_wave2_run) — adapter_receipts=1 (honest count=0, row gate next)
- notepad `894a69b0` ×6 GREEN; lrc `09a653c6`+`ea62ee67` GREEN (closeout script)
- r6: PARTIAL=pre-existing at ac5beb2cf (committed results file matches; control run byte-identical;
  toolbar-empty visual root cause → ENG-115/116)
- spy: not re-run this session (known GAP tolerated, ENG-091)

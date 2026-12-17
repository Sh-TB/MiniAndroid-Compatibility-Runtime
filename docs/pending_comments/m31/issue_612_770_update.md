# [MAIN-CODER][#612 + #770] BUILD-PERF campaign status — M31 session report (PUBLICATION_PENDING)

> Targets: #612 (P0 build performance, parent campaign), #770 (Session-15 master). Status: PUBLICATION_PENDING.

---

[MAIN-CODER][2026-12-17] M31 session build-architecture report (fresh clone @ 3f1acec8 → the M31 commits):

## Fan-out state on main (M31 census, .d dependency maps)
Leaders: shadow_types.h 59 TUs (stable narrow core — healthy, the S12/S13 split product), adapter_scrap_bin.h 40, shadow_view.h 36 (→ addressed below), styled_spans.h 36, nlohmann/json.hpp 26 (third-party stable), shadow_allocator.h 26.

## #767 res_config cluster — VERIFIED IMPLEMENTED (close pending)
Commit `00b44c8e` landed the decomposition the same day the issue was filed. M31 re-measured: res_config.h 35→**6** TUs, res_id.h 34→**7**, arsc_parser.h 33→**4**. The cluster is no longer a fan-out root. Close receipt: docs/pending_comments/m31/issue_767_close.md.

## #768 shadow_view.h types-split — IMPLEMENTED + VERIFIED THIS SESSION (M31 local commit)
- The ViewNode data core (771 lines) → shadow_view_types.h, byte-verbatim; compat re-export via the `using ViewNode = ...` alias (every `ViewShadow::ViewNode` spelling unchanged).
- The layout_inflater.h carrier break + 9-file IWYU repoint set.
- ViewShadow-surface edit wave: 29 TUs / 316.7 s → **22 TUs / 281.3 s (−24%)**; ViewNode-field wave unchanged (29 — no regression); instruction-verified codegen neutrality (zero semantic instruction differences; all diffs are rename-family symbol mangling, rip-displacement layout shifts with identical symbolic targets, and alignment padding forms — the exhaustive three-level verification is in the completion payload).
- Full receipt: docs/pending_comments/m31/issue_768_completion.md.

## Remaining fan-out roots (the honest next-boundary list, ranked by M31 measurement)
1. adapter_scrap_bin.h (40 TUs) — 88 lines; a stable narrow contract; LOW value to split further.
2. styled_spans.h (36) — 686 lines; candidate for the same narrow-types treatment IF its edit frequency justifies it (census: rarely edited — recommend WONTDO unless a law wave hits it).
3. nlohmann/json.hpp (26) — third-party; do not touch.
4. The 22-TU ViewShadow residual wave is the dispatch surface itself — irreducible without out-of-lining the shadow arms (a much larger campaign; not recommended this quarter).

## Runtime laws landed this session (the "bigger work" lane)
- **S291 THE CSSOM STYLE-METHOD LAW** (the M30 #722 KNOWN BOUNDARY closed): setProperty/removeProperty/getPropertyValue on the style prototype (QuickJS exotic-define refusal semantics root-caused), cssText read fixed (the camel→kebab literal mismatch — every cssText read answered undefined since the S114 era), cssText set (replace-all law), the method-name write guards, and the S291 forced-reflow layout-invalidation law (the layout_dirty dead-state revival). Test 8/8 (pre-fix red demo 7/8 on pristine main). Battery 102/102; 7-anchor zero-drift pristine-vs-patched byte-identical.

## Publication record (M33 session, token returned)
- Published to #612: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/612#issuecomment-7814367856 (comment 7814367856, 2026-12-17T17:18:53Z)
- Published to #770: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/770#issuecomment-7814368387 (comment 7814368387, 2026-12-17T17:18:54Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed

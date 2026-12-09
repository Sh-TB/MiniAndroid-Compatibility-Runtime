# S16 Gate 2 / #768 — shadow_view.h types-split: INVESTIGATION REPORT (negative result, evidence-backed)

Date: 2026-12-10 · Graph commit: s16 @ 00b44c8e. Labels per evidence discipline.

## 1. The queued premise — OBSERVED + verified

- `shadow_view.h` = 1,514 lines: TouchDelegateShadow (~12) + ViewShadow
  (~761) + the nested `ViewShadow::ViewNode` data model (**741 lines,
  49% of the file**).
- Touch probe (S15, reproduced on this tree): 25 TUs / ~270 s / ~1.49 GB.
- The S14 handoff item 4 / #768 queued "a narrow shadow_view_types.h
  carrying ViewNode + plain data structs only" with the S13 out-of-line
  technique as the enabler.

## 2. The fresh census — OBSERVED

- 25 shadow_view.h consumers (canonicalized .d census, matches the S14
  record).
- **20 of 25 reference ViewNode** (comment-stripped symbol census) — the
  genuine-user set is nearly the whole consumer set; there is NO gratuitous
  victim population to cut (unlike #767, where 20 of 35 were zero-symbol
  victims).
- ViewNode's body is self-contained (zero ViewShadow/Shadow references —
  verified by text census) → extraction is mechanically possible.
- The only inline couplings in ViewShadow: `all_nodes()` / `node_count()`
  (trivial accessors) — the S14-era "inline bodies reference ViewNode
  internals" concern is confined to the constructor side, which already
  lives out-of-line in android_shadows.cpp.

## 3. The refutation — TESTED (implementation attempted and measured)

The split was IMPLEMENTED (shadow_view_types.h with ViewNode verbatim,
de-nested; `using ViewNode = ::miniandroid::framework::ViewNode;` alias in
ViewShadow preserving the historical `ViewShadow::ViewNode` name; the
dtor declared out-of-line — the S13 technique). The build FAILS with
hard incomplete-type errors at two genuine by-value dependencies:

| shadow_view.h line | Dependency | Why it blocks the split |
|---|---|---|
| 781 | `std::map<uint32_t, std::vector<ViewNode::CodeLayer>> layer_children_;` | a private DATA MEMBER embedding ViewNode's nested type by value — the member declaration itself instantiates the container → requires the COMPLETE ViewNode in this header |
| 647 | inline `lookup_layer_children()` returns `const std::vector<ViewNode::CodeLayer>*` | the signature names the nested type |
| 667 | inline body: `ViewNode::BgLayer L;` | by-value use of a second nested type in an inline method |

The only ways around these:

1. `shadow_view.h` includes `shadow_view_types.h` → all 25 consumers
   compile ViewNode anyway → **zero fan-out gain, zero compile gain** (the
   split becomes a no-op).
2. Move `layer_children_` behind a pointer/PIMPL or out-of-line →
   **class-layout/ABI change** — forbidden by #768's own preservation
   contract ("Preserve class layout, ABI expectations, ownership,
   initialization").
3. Hoist `ViewNode::CodeLayer` + `ViewNode::BgLayer` to namespace scope →
   a mechanical but real **public-API rename** (every `ViewNode::CodeLayer`
   reference across TUs changes — ui_graphics bridge, dalvik_engine,
   shadow_view.h itself), i.e., not a byte-verbatim relocation. Even after
   paying that: the expected fan-out reduction is only **25 → ~20 ViewNode
   consumers** (−20%), because 20 of 25 consumers genuinely use ViewNode.

The implementation was REVERTED (verified: clean rebuild).

## 4. Verdict — the honest engineering answer

**The #768 premise does not hold on the measured graph.** The view
cluster's fan-out is genuine: the S14 decomposition already removed the
gratuitous victims (29 → 25 with cluster repointing); what remains is real
dependency, anchored by by-value container members of ViewNode's nested
types inside ViewShadow itself. A types-split either changes nothing
(include in place) or breaks the preservation contract (layout/renames).

Ranked alternatives for the same engineering goal (cheaper + safer
edit-cycle wins for view-surface work):

1. **ViewNode field additions** (the most common real edit): already cost
   only a rebuild of the 25 — the header is the edit surface; the
   compile-cost per consumer is the true cost (~10 s/TU).
2. If a future census shows new gratuitous victims appearing (new
   carriers including shadow_view.h without use), apply the #767 carrier
   law to them individually.
3. Revisit ONLY if ViewShadow's data members are ever restructured for
   independent reasons (at which point PIMPL-ing `layer_children_` etc.
   becomes a rider on an already-approved ABI change).

## 5. What was learned (feeds the backlog)

- The nested-alias technique (`using ViewNode = ...` inside ViewShadow)
  DOES preserve the `ViewShadow::ViewNode` API through a namespace-scope
  extraction — reusable when the by-value blockers are absent.
- shadow_view.h's genuine edit cost is its 25 consumers × ~10.5 s/TU ≈
  270 s (the S15 measurement stands as the honest cost of view-surface
  work; it is real dependency, not waste).

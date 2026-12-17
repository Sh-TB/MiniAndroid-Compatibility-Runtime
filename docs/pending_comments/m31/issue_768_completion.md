# [MAIN-CODER][#768] shadow_view.h types-split — IMPLEMENTED + VERIFIED this session (M31), completion payload (PUBLICATION_PENDING)

> Target: issue #768 (cc #612, #770). Status: PUBLICATION_PENDING. Publish when Issues:write token exists.

---

[MAIN-CODER][2026-12-17] **#768 IMPLEMENTED on main (local commit, M31 session): the ViewNode narrow-types split, by the S13/S14 validated method.**

## Fresh census + carrier map (before any cut, per the acceptance law)
- Touching shadow_view.h on pristine 3f1acec8: **29 TUs / 316.7 s** (touch-probe, make -j2, object sets from actual compile commands); .d census including test TUs: 36.
- The carrier analysis found the true blocker: **layout_inflater.h** carried shadow_view.h into every resource TU (s132_svg_reader, vector_inflater, resource_runtime) — the direct-includer list alone under-counted the wave.
- Per-file usage scoping (standalone ViewShadow refs vs `ViewShadow::ViewNode` qualification): only 8 files consume ViewNode without ViewShadow.

## The split (byte-verbatim bodies, compat re-export)
- NEW `src/framework/shadow_view_types.h` (811 lines): `struct ViewNode` — the 771-line data core — moved BYTE-VERBATIM (original indentation preserved per the law); self-contained: styled_spans.h + <cstdint>/<climits>/<map>/<string>/<utility>/<vector> (zero Shadow-layer/WebViewEngine dependencies — verified by symbol census of the extracted body).
- shadow_view.h 1714 → 944 lines: `using ViewNode = ::miniandroid::framework::ViewNode;` inside ViewShadow — **every existing `ViewShadow::ViewNode` spelling keeps resolving unchanged** (the compat re-export law).
- **The carrier break**: layout_inflater.h → shadow_view_types.h + `class ViewShadow;` fwd decl (its usage: ViewShadow* pointers + ViewNode& references only).
- TU repoints (IWYU): state_list.{h,cpp}, s132_svg_reader.cpp (+ the transitive <iostream> its std::cerr needed), vector_inflater.cpp, resource_runtime.cpp, touch_dispatcher.h (ViewShadow* member → fwd decl), dalvik_bridge_domain_app_runtime.cpp (pure carrier victim), execution_engine.h (ViewNode::BgStateItem map value → narrow include).
- Census correction (documented honestly): touch_dispatcher.cpp initially repointed, then RESTORED to the full include — it calls ViewShadow methods through views_* (incomplete-type errors at compile, caught at build time); the census's "VSonly=2" under-counted method-call usage. It remains a full consumer.

## Measured (real touch probes, make -j2, before/after on this tree)
| edit surface | before | after | delta |
|---|---|---|---|
| shadow_view.h (ViewShadow dispatch surface — the most frequent edit class) | 29 TUs / 316.7 s | **22 TUs / 281.3 s** | **−24% TUs, −35.4 s** |
| shadow_view_types.h (ViewNode data core) | (was the same header: 29) | 29 TUs / 306.7 s | no regression |

The remaining 22 are all verified full ViewShadow consumers (find_as/dispatch/nested-state usage; per-file list in the session ledger).

## Codegen-neutrality: instruction-verified differences only (the law's second arm)
The type's namespace move re-mangles every function signature naming ViewNode — full byte-identity is unattainable BY CONSTRUCTION for this split (unlike the include-only S12/S14 de-fans), so the instruction-verification arm applies and was executed exhaustively:
- Symbol census: 14315 defined symbols both trees; ALL 89 only-old + 89 only-new text symbols are ViewNode-rename-family (mangled-name components); **zero non-rename symbols lost or added**.
- Disassembly streams: 12052 functions each; 5394-function common prefix + 5716-function common suffix have IDENTICAL opcode streams; the 942-function middle differs only by: 4 position moves, 1 S-index rename (Rb_tree _M_emplace_hint_unique), and 5 same-name functions whose diff lines are EXCLUSIVELY (a) rip-relative displacement immediates pointing at the SAME symbolic targets (layout shift) and (b) end-of-function alignment padding forms (cs nopw/nopl/nop). **Zero semantic instruction differences.**

## Behavioral gates (this tree, this session)
- battery-seq: see the M31 ledger receipt (the same battery that gated S291, re-run on the split tree).
- The 7-anchor zero-drift matrix: receipt in the M31 ledger.
- droidtop smoke: covered by the anchor matrix row (51f4b2e1…).

## Honest boundary
- ViewNode FIELD additions still rebuild the full ~29-TU wave (shadow_view_types.h consumers) — unchanged from before the split; the win is isolated to the ViewShadow-surface wave (new dispatch arms / shadow-method laws — historically the most frequent edit class in this cluster).
- The dalvik monolith mirror (dalvik_engine.cpp, DALVIK_SPLIT=0 fallback) is a full consumer and stays so.

## Publication record (M33 session, token returned)
- Published to #768: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/768#issuecomment-7814366449 (comment 7814366449, 2026-12-17T17:18:51Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed

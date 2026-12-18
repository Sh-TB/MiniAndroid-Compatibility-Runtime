# [MAIN-CODER][#612] The M35 dalvik-split evaluation — the operating record (build-perf trend, the incremental win measured, the #770 mirror classification held)

> Target: issue #612 (the build-perf campaign). Status: the split DELIVERS; recommendation: keep as-is. #612 stays open (the living campaign ledger).

---

[MAIN-CODER][2026-12-18] **M35 executed the split evaluation on main `e0f77c7d` + the M35 changes. Verdict: the WAVE-4/WAVE-5 decomposition delivers its goal and is stable across M31→M35; the #770 freeze-and-document classification (the monolith is SOURCE MIRROR ONLY, never a gate/fallback/recovery path) remains correct and is honored by this session's changes. No further split work is warranted by evidence.**

## 1. The decomposition (current state, this tree)

- **17 split TUs** in `DALVIK_SPLIT_PARTS` (core / invoke / interpreter / opcodes / opcodes_invoke / bridge / engine_tail / bridge_domain × {jdk, android_core, ui_graphics, app_runtime, p1..p4, io_lang}) — `DALVIK_SPLIT=1` is the default and the ONLY buildable path.
- `check-source-parity`: **92/92 core** (the manifest gate — every split TU classified, no unclassified sources).
- The battery, the #757 law test and the 6-app anchor matrix all ran on the split build this session (103/103, 20/20, 3/7 MATCH-PIN + 3/7 machine-class + 1/7 MISSING-APK — identical to M34's verdict).

## 2. Build-perf measurements (this session, -j2, same machine class as M34)

- **Full clean build: rc=0, 416s** (the M35 tree, canonical `make clean && make -j2`). The trend across sessions: **M31 436s → M33 427s → M34 422s → M35 416s** — no regression; the fastest session record to date.
- **The incremental win, MEASURED this session**: a single-TU change (android_shadows.cpp + relink) rebuilt in **19.4s**; the full-probe instrumentation pass (a widely-included header + 7 TUs) in ~5.5 min incremental. Under the monolith, the engine TU ALONE cost **216.2s at -O2** (the Makefile's own measured record, ~2.9 GB peak) — every engine-touching edit paid that single-TU serial cost with no parallelism inside the TU. The split turns engine edits into fine-grained TU rebuilds that -j2 overlaps with the rest of the tree.
- The M34 fix (4 sites across dalvik_engine.cpp + dalvik_engine_invoke.cpp) and the M35 changes (the GEO-WRITE probe in the split domains + the degenerate-collapse law in layout_inflater.cpp — outside the dalvik split) both compiled and gated inside the session budget — the operating evidence that the split structure supports the mission cadence.

## 3. The #770 governance classification — held, with this session's mirror ledger

`DALVIK_SPLIT=0` remains KNOWN-BROKEN (1011 pre-existing monolith errors since ≥S22, first at dalvik_engine.cpp:34953 `DalvikType::FLOAT`; the #770 freeze-and-document decision of 2026-12-12). The monolith is SOURCE MIRROR ONLY. This session's mirror ledger:

- **M34's (F,T,T) law**: mirrored into the monolith at both sites (committed `e0f77c7d`) — the mirror law honored.
- **M35's degenerate-collapse rejection law**: lives in `layout_inflater.cpp` — NOT part of the dalvik split; no monolith twin exists by construction. Nothing to mirror.
- **M35's GEO-WRITE probe (diagnostic, default-off, byte-inert)**: instrumented the ACTIVE split TUs only (ui_graphics ×9, engine_invoke ×2, p4 ×1). The monolith's twin writer sites (dalvik_engine.cpp 66xxx/72xxx/86xxx/18939/19586) were deliberately NOT instrumented: the probe is a diagnostic surface, not a law, and the #770 rule protects the monolith as a LAW mirror — instrumenting dead code would add maintenance surface with zero gate value. Documented here as the standing diagnostic exemption.

## 4. Verdict + recommendation

- The split **delivers its goal**: parallel, fine-grained, measured faster every session (436→416s clean), with a 19s single-TU incremental path.
- The 17-part decomposition is **stable** (no restructuring warranted by any M31→M35 evidence).
- Keep the **#770 classification unchanged**: no gate, CI or release path may consume the monolith build; lanes keep mirroring LAWS only.
- The build-perf campaign's remaining headroom is NOT in the split structure — it is in the -O2 cost of the largest remaining TUs (the framework shadows and the bridge domains) and in the link step; any future work should be evidence-first (a per-TU compile-time table before touching structure).

## Publication record (M35 session, token verified as Sh-TB)
- Published to #612: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/612#issuecomment-7827199619 (comment 7827199619, 2026-12-18T01:41:18Z)
- Readback verified: body sha256 byte-match; issue state open (the living campaign ledger).

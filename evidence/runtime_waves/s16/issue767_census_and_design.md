# S16 Gate 1 / #767 — res_config resource-cluster fan-out: census, carrier map, and the decomposition design

Date: 2026-12-10 · Graph commit: s16 @ 71ade772 (the reconstructed validated
architecture). Instrument: `s14_g2_fanout.py` (canonicalized .d census) +
per-TU symbol-text census (comment-stripped). Labels per evidence discipline.

## 1. The recorded numbers, verified — TESTED

The S14 census recorded res_config.h 35 / res_id.h 34 / arsc_parser.h 33
core TUs. Re-measured on the reconstructed tree: **EXACT MATCH (35/34/33)**
(raw: `evidence/s16/g2_fanout_s16.json`). The three numbers are NOT three
independent problems — the TU sets are nearly identical (the same
resource-consumer closure) because the three headers chain:
`arsc_parser.h → {res_config.h, res_id.h}`, and `dex/dalvik_engine_types.h`
(the engine-wide types header) includes arsc_parser.h.

## 2. The fan-out structure — OBSERVED

```
dalvik_engine_types.h ──include──> arsc_parser.h ──include──> res_config.h
        │                                   └──include──> res_id.h
        │ (reaches EVERY dex/engine TU: 20+ victims)
        ├── theme_engine.h ──────────> arsc_parser.h (L1+L2+L3+L4 user)
        ├── axml_parser.h ───────────> arsc_parser.h (L1 only)
        ├── font_family.h ───────────> arsc_parser.h (ZERO refs — pure carrier)
        ├── attribute_set_store.h ───> arsc_parser.h (L1 only)
        ├── real_layout.h ───────────> arsc_parser.h (L4: ArscParser&)
        ├── resource_runtime.h ──────> arsc_parser.h (L1+L4)
        └── layout_inflater.h ───────> arsc_parser.h (L1+L4+L5)
```

`dalvik_engine_types.h` itself references ZERO arsc-family symbols — its
include is a pure transitive carrier (comment: "GOLDEN-03: canonical
resolver hook"). Zero dex/*.cpp references ResId at all.

## 3. Per-level usage census (comment-stripped symbol text, 104 TUs) — OBSERVED

| Level | Content (arsc_parser.h lines) | Genuine TUs |
|---|---|---|
| **L1 value model** | chunk constants, DataType, DimUnit, ResValue, complex_to_float (44–112, 447) | ~14: manifest_reader, app_runtime/jdk/ui_graphics bridges, dalvik_engine_core, android_shadows, state_list, vector_raster, vector_decode, arsc_parser, font_family, layout_inflater, resource_runtime, vector_inflater, execution_engine, dalvik_engine (dormant) |
| **L2 config** | ResTableConfig + device_config() + override_device_screen() (res_config.h) | ~15: app_runtime/jdk/ui_graphics bridges, engine_core/tail, interpreter, opcodes, opcodes_invoke, bitmap_shadow, main, real_layout, res_config.cpp, resource_runtime, layout_inflater, execution_engine, arsc_parser.cpp |
| **L3 resolution results** | ArscEntry, ResolutionStep/Error, kMaxReferenceDepth, ResolutionResult, ResolvedResource (114–208) | 6: app_runtime + ui_graphics bridges, dalvik_engine (dormant), arsc_parser.cpp, layout_inflater, resource_runtime |
| **L4 parser** | class ArscParser (210–441) | ~10: manifest_reader, ui_graphics bridge, dalvik_engine, interpreter, install_inspection, arsc_parser.cpp, layout_inflater, real_layout, resource_runtime, (execution_engine: comment-only) |
| **L5 id model** | ResId, DensityContext (res_id.h) | ~8: android_core/app_runtime/ui_graphics bridges, android_shadows, arsc_parser.cpp, layout_inflater, res_id.cpp, execution_engine |

**Pure victims (zero arsc-family symbols): 20 of the 35 res_config.h
consumers** — apk/manifest_reader is L1+L4 (NOT a victim); the victims are:
dalvik_bridge, android_core bridge (L5 only), io_lang bridge, engine_invoke,
trace_exporter, install_inspection (L4 only), android_shadows (L1+L5),
dialog_shadow, state_list (L1), task_stack_builder_shadow, axml_parser (none
directly), s132_svg_reader, vector_inflater, application_runtime,
sqlite_shadow, webview_engine, vector_raster (L1), vector_decode (L1),
font_family (L1) — i.e. the engine-wide carrier pulls the whole family into
TUs that use at most the value model.

Cross-references forcing the chain (verified by reading the structs):
`ArscEntry.config` and `ResolutionStep.selected_config` embed ResTableConfig
BY VALUE; `ResolutionResult.decomposed` embeds ResId BY VALUE;
`ResolvedResource.configs` is a vector<ArscEntry>; the parser's TypeChunk
embeds ResTableConfig. L3 therefore genuinely depends on L2+L5; nothing
forces L1 to depend on L2/L5.

## 4. The decomposition design (the validated S13/S14 method)

**Split 1 — extract `res_value.h` (L1) from arsc_parser.h, BYTE-VERBATIM:**
chunk constants + DataType + DimUnit + ResValue + complex_to_float decl.
Self-contained (std includes only — no res_config/res_id dependency).
arsc_parser.h keeps L3+L4, includes res_value.h, res_config.h, res_id.h —
its historical re-export set is preserved (compat law: every existing
direct consumer compiles unchanged).

**Split 2 — carrier surgery (the S13 carrier law):**
- `dalvik_engine_types.h`: DROP the arsc_parser.h include (zero refs).
- `axml_parser.h`, `attribute_set_store.h`: repoint → res_value.h (L1).
- `font_family.h`: DROP (zero refs).
- `real_layout.h`, `resource_runtime.h`, `layout_inflater.h`, `theme_engine.h`:
  keep arsc_parser.h (genuine L4 users — the narrowest header covering their
  use).

**Split 3 — TU-level IWYU repoints:** every TU that reached the family
through the dropped carriers gains the direct include for exactly the
levels it uses (L2-only TUs → res_config.h; L1-only → res_value.h; parser
users → arsc_parser.h). The hidden-transitive set is discovered empirically
by the rebuild (compile errors name every victim precisely).

**Expected result (to be verified by probe):**
- res_config.h edit: 35 → ~19 (the genuine L2 set ∪ the L3/L4 chain users
  whose structs embed ResTableConfig by value — an honest transitive cost)
- arsc_parser.h edit: 33 → ~12 (parser users only)
- res_id.h edit: 34 → ~12
- res_value.h (new): ~30 (but edits are rare AOSP-port events)
- The 20 pure victims compile NO arsc-family content at all.

**Preservation contract:** public symbols unchanged; class layouts/ABI
unchanged (byte-verbatim relocations only); arsc_parser.h re-exports its
full historical surface; registration/parse/lookup behavior unchanged;
`.text` identity law (byte-identical or instruction-verified only).

## 5. Verification plan (the standing laws)

1. Census == measured touch probe, exactly (probe = touch + `make -j2`,
   object sets from actual `-o` command lines).
2. `.text` identity: all 97 objects byte-identical (or instruction-verified
   benign classes only).
3. Battery 72/76 preserved (the four #769 failures unchanged).
4. DroidTop smoke: screenshot + fingerprints byte-identical.
5. `make check-source-parity` PASS.

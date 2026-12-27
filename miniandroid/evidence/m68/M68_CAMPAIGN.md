# M68 — the S42 F-NEW-880 landing: the default-measure CONTENT law (#599)

**Campaign**: M68 (return to the core application-compatibility mission),
2026-12-27. **Role**: Main Coder. **Host**: 2 vCPU, 4041 MiB RAM, Debian 13.
**Entry**: protected `main` = `2aed6ae90` (PR #798, the M67 evidence merge).
**Target selected**: the #599 recorded frontier **S42 F-NEW-880** — the
default-measure CONTENT law (the CPU Stats lane's last spec'd item; the
M66 classification: "reimplementation from spec = the next cpustats wave").

## 0. Why S42 (the selection record)

Per the M68 selection directive (real-app compatibility first, CPU-app
progress conserved): the #599 M66 classification verified S40/S41 in main,
S42/S43 ABSENT with complete specs. The S42 spec (CODER-06 comment
7632063398): the default-measure BOUND-TAKING arm — a node without a DEX
onMeasure override answered AT_MOST with the SPEC SIZE. The CPU Stats nav
button (Ll/x;, wrap_content, the S38 F-NEW-874 intrinsic inert until its
bitmap exists) answered 1080x147 under AT_MOST|1080, the appcompat
Toolbar's DEX onMeasure derived the title spec from that inflated width,
and the title stayed 0-wide (the pre-gather window defect — on this tree
the title NEVER renders in the settled 16-frame face; see §3).

## 1. THE LAW (AOSP View.onMeasure → resolveSize), five dispatch sites

AT_MOST answers `min(specSize, CONTENT)` where content =
`max(text extent [TextShaper at the node's own text size], direct
children's measured max) + padding`. EXACTLY / UNSPECIFIED / ROOT-064
Space / F-NEW-874 intrinsic UNCHANGED (each keeps its earlier,
more-specific law).

New shared helper `src/framework/default_measure_content.h`
(`default_measure_text_extent` + `default_measure_content` — the SAME
fonts::layout_text call the draw path uses; the text-size fallback 28f is
the renderer's own default, keeping measured geometry == painted ink).

| # | Site | File |
|---|---|---|
| 1 | engine direct (monolith sync copy) | dalvik_engine.cpp `default_size` |
| 2 | engine S109 recursive (monolith sync copy) | dalvik_engine.cpp `s109_measure_children` |
| 3 | **ui_graphics direct (LIVE)** | dalvik_bridge_domain_ui_graphics.cpp `default_size` |
| 4 | **ui_graphics S109 recursive (LIVE)** | dalvik_bridge_domain_ui_graphics.cpp child default |
| 5 | **the shadow-layer default (LIVE)** | android_shadows.cpp ViewShadow `measure` arm |

Sites 1-2 are the monolith mirror (not compiled in the default DALVIK_SPLIT=1
build — kept in sync per the split-TU discipline). Sites 3-5 are the live
dispatch. The inflater's F8 arm (layout_inflater.cpp) is deliberately NOT
changed: it serves the window's XML measure pass for contentless custom
views where AOSP View.getDefaultSize answers the spec size (the
org.billthefarmer.scope evidence) — a scope note documents this.

GONE children never contribute; INVISIBLE children do (AOSP). The
children term reads the ViewShadow tree (max over direct children's
measured extents — the FrameLayout-family content model).

## 2. Gates: the law tests (red → green)

- **NEW `s42_default_measure_content_law_test`** (TEST_LAW member, Makefile
  registered): **ALL PASS 10/10** — c0 fixture (setText/setTextSize bind),
  c1/c2 text extent == the shaped `fonts::layout_text` width/height (230x48
  at 40px — never the 1080/1920 bounds), c3 EXACTLY wins, c4 UNSPECIFIED →
  0, c5 the contentless view answers 0 (the superseded bound-taking
  answered 1080x1920 — the reproduced root), c6 padding adds (230+20 /
  48+16), c7 children max (240+10 / 150+10), c8 ROOT-064 Space priority
  kept, c9 hint fallback. Raw: `s42_green.txt`.
- **`s38_image_pipeline_law_test` m4 row updated** (the spec's "s38 m4 row
  update"): the row had codified the superseded bound-taking as the
  "unchanged law"; it now pins the content law (plain Ll/y; under
  AT_MOST|1080 → 0). **ALL PASS 14/14** (m1/m2/m3 the F-NEW-874 intrinsic
  rows unchanged — the priority order intact). Raw: `s38_green.txt`.
- Focused layout-adjacent battery members on the patched tree:
  `lifecycle_law_test` **ALL PASS**, `linear_layout_law_test`
  **24 checks, 0 failures**.

## 3. The real-app evidence (CPU Stats — the target app)

Production exe rebuilt incrementally (rc=0, **5m57s**, 48,238,448 B =
+232 B vs the M67 48,238,216 B; sha16 `ba430d8d5d4026da`; build log
`build_production.log`). Baseline = the M67 production exe
`ec6851e4d1c64eb9` (same runs, same args, same host).

| Run | baseline (ec6851e4) | after (ba430d8d) | verdict |
|---|---|---|---|
| cpustats26 settled face | `410d4bd375a001d4` | `2e86bc35e41443e9` | **INTENDED CHANGE — the title now renders** |
| cpustats26 title band (y10-90, x30-400) text pixels | **0** (empty toolbar) | **1518** at x 44..217 | the app title ink |
| cpustats26 whole-face diff | — | 2111 px = 0.1018%, ALL in y 18..85 / x 44..217 (the title band; zero diff below) | matches the CODER-06 evidence shape (+0.1011%, all in the toolbar band) |
| cpustats31 | `99f13d8c785aee1d` | `99f13d8c785aee1d` | MATCH-PIN unchanged |

Both runs REAL_APP_CONTENT, rc=0. The unique-color count of the settled
face rises 68 → 215 (quantized) — more real app content.

## 4. Zero-drift gate: the 16 anchors + hashlaw2 + FT-21

Full run `gates_run.log` (exe ba430d8d): **9/14 script-pin MATCH-PIN;
every one of the 5 DRIFT faces is byte-identical to its documented prior
value** (anothermon10 `4b07e628`, slot5 `28223537`, tripeaks4 `27143fe3`,
dooz23 `a0fae907`, diceroller1 `6566d448` — the M49 host-class /
branch-of-record faces) — i.e. **ZERO new drift vs the M67 §2 verdict on
the same pins**. hashlaw2 **7/7**, FT-21 **OK**. The ONLY face change in
the whole anchor set is cpustats26's intended title rendering (§3).

CODER-06's regression matrix reproduced: **anothermonitor byte-identical**
(`4b07e628`, anchor row) and **a2048 byte-identical**
(`45ce105106149f55` == the M42/M49 census records).

## 5. Honest scope

- S43 (F-NEW-881..885b) remains the recorded #599 frontier (unchanged).
- The support-so battery slice resume + the full 122/124-member static
  battery remain the standing backlog items from M67 §6 (not repeated
  here; the two focused law members + the two S-law gates + the 16
  anchors are this campaign's verification).
- cpustats26's post-law face `2e86bc35e41443e9` is the new face of record
  (the intended S42 effect); the pin list update belongs to the next
  gates-script refresh.

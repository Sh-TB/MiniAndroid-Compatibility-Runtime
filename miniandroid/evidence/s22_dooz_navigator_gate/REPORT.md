# S22 — the #573 dooz Navigator-attach gate: two convention-law fixes (F-NEW-878/878b), ISE 13→0, gate NOT yet closed (honest record)

Schema: `miniandroid.s22.navigator_gate.v1` · 2026-12-11 · Main Coder · base `a952cd10`

## The mission

#573 P0 (the HIGH-OUTPUT mission): reproduce the dooz Navigator-attach gate on
current main, isolate the smallest generic semantic change, port into the LIVE
split TUs, build `DALVIK_SPLIT=1`, 3 cold runs, verify, update the issue.

## Forensics (this session, measured)

1. **Repo recovered from the sandbox recycle** (fresh clone, 1567 commits,
   main HEAD `a952cd10` — NOT the S20 endpoint `7125f83d`).
2. **The gate reproduced on main**: base_split_run1 (bin_split_a952cd10,
   dooz 23 pin `299eab21…`, 60s, --trace): face `d602648e8e401895`
   (100% #fafafa), 13× "Navigator's state until the Navigator is attached",
   app-boundary death.
3. **The CODER-05 CNFE lead REFUTED as the gate**: the CNFE for
   `androidx.compose.ui.platform.AndroidCompositionLocals_androidKt`
   (S102, `Lgq0;.<clinit>` pc=14, catch-all @0x2c) fires in EVERY run —
   including ALL golden runs (w21_run1 face `a0fae9072313e2d1`, 121 colors).
   DEX forensics (androguard, fixed MUTF-8 reader): the class is STRING-ONLY
   in the dex (0 class_defs under androidx/, 3052 obfuscated classes); the
   name is an R8-renamed reference, the CNFE is legitimate and caught.
4. **The framework-table confound refuted**: fw_ab_run1 (same main binary,
   same store, `MINIANDROID_FRAMEWORK_ARSC` loaded — S124-FWRES confirms
   16,390,624 B): face unchanged d602648e, ISE chain identical.
5. **The real first divergence** (run-log diff, main vs golden):
   `[S27-W5-ITER-MINT] it=o36 src=o35 live_n=0` — the androidx.startup
   `AppInitializer` discovery loop (`Lkc;->c`) minted a cursor over the
   `BaseBundle.keySet()` view with ZERO live elements. Golden iterates 3
   keys (ProcessLifecycleInitializer + EmojiCompatInitializer +
   ProfileInstallerInitializer), main ZERO.
6. **Root cause A (F-NEW-878)**: the EXP-093 `BaseBundle.keySet` law
   (dalvik_bridge_domain_io_lang.cpp) materializes an ArrayList-classed
   WRAPPER (the `array` REF field → backing array, `array[i]` +
   `__array_length__`), but the S24 list-family iterator (the dispatch that
   claims ArrayList-classed receivers BY RUNTIME CLASS since `b2b7ef25`
   2026-11-21) reads the slot convention (`__al_n__`/`__al_i<k>__`). The
   wrapper carries NO slots → `live_n=0` → `hasNext=false` → ZERO
   initializers discovered → the compose process-lifecycle environment
   never initialized. Same defect at the ContentValues keySet law
   (dalvik_bridge_domain_android_core.cpp) and both monolith mirrors.
7. **Root cause B (F-NEW-878b)**: after fix A the chain advanced to the
   NavHost and died the same way at `LinkedHashMap.values()` —
   `[S24-COLL] .values obj=4422 entries=4` → `[S27-W5-ITER-MINT] …
   live_n=0`. The F-064 Map view family (android_shadows.cpp) materializes
   the values() view as ArrayList-classed with elements ONLY in the shadow's
   `view_elements` (invisible to the engine-side S24 iterator).

## The fixes (S27-W5 dual-store law — the repo's own doctrine)

- **F-NEW-878**: both keySet laws (live + 2 monolith mirrors) now store
  BOTH conventions — every key ALSO lands in `__al_i<k>__` + `__al_n__`
  (the EXP-093 wrapper shape stays for the F-NEW-510 shadow hop).
- **F-NEW-878b**: the F-064 view family dual-stores `view_elements` into
  heap slots at materialization (STRING_REF/OBJECT_REF/INT32 typed).

## Measured results

- **s878_keyset_dual_store_law_test 12/12** (NEW; pre-fix 6/12 reproduced
  the exact failure face: `ITER-MINT live_n=0`, NoSuchElementException,
  wrapper intact). b1-b4 = the BaseBundle family, z = empty, v = ContentValues.
- **Focused battery**: s25 4/4, s762 10/10, s646 15/15, s263 17/17,
  s64 10/10 — all green post-fix.
- **dooz ×3 cold (fixed binary, table present)**: `nav_ise=0` on all three
  (was 13); the 3 initializers DISCOVERED + INSTANTIATED (F106-CTOR
  receipts — golden-chain parity); face still `d602648e` (see the honest
  frontier below).
- **4-APK pinned matrix A/B** (unfixed `a952cd10` build vs fixed build,
  identical commands, DroidTop sha-pin `b9877c08…` verified): Mancala
  `570c9781ad590837` ==, CPU Stats `dcd3aba92be9562c` ==, AnotherMonitor
  `9548d3eb28ce163e` ==, DroidTop `07a40d9c032a89c5` == — **ZERO DRIFT**.
- **Builds**: unfixed full build rc=0 (foreground, -j2); post-fix
  incremental rc=0; policy_validator 0 violations / 5 pre-existing warnings.

## The honest frontier (gate NOT closed)

After fix B the Navigator ISE is GONE (13→0) but the composition now dies
LATER at a NEW app-side exception:

```
IllegalStateException "CompositionLocal LocalLayoutDirection not present"
  thrown Lwo;.j pc=97 → Lbp;.b → uncaught at MainActivity.onCreate pc=317
  → APP BOUNDARY (1 uncaught La; abort past all app frames)
```

first_missing_stage=APP_DRAW_OPS (viewtree built, measure/layout ran, draw
walk ran with 0 app draw ops). Golden never reads LayoutDirection at all —
its composition renders the board. This is the compose **CompositionLocal
provider chain** — matching the T279-C2 classification ("compose
effect-order + nav state-machine emulation"), NOT a single missing API.
Next action: instrument who provides LocalLayoutDirection on the W21
lineage (the `Lyl;`/`Lfb1;` provide path) and port the ordering law.

## Files

- src/dex/dalvik_bridge_domain_io_lang.cpp (F-NEW-878, live BaseBundle)
- src/dex/dalvik_bridge_domain_android_core.cpp (F-NEW-878, ContentValues)
- src/dex/dalvik_engine.cpp (F-NEW-878, both monolith mirrors)
- src/framework/android_shadows.cpp (F-NEW-878b, F-064 view family)
- tests/s878_keyset_dual_store_law_test.cpp (NEW 12/12)
- Makefile (test registration)

Run evidence (workspace, untracked): run/s22_dooz/{base_split_run1,
fw_ab_run1, fix_run1-3, fix2_run1-3, probe_run}, run/s22_matrix/{armA_unfixed,
armB_fixed}.

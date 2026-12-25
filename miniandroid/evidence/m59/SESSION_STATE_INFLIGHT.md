# M59 SESSION STATE — 2026-12-25 (the #637 landing + the #597 menu migration, IN FLIGHT)

## Status: IN PROGRESS — this file is the crash-recovery record. Read it FIRST.

## Track 1 — #637 S637/S638 (the IME picker + flatbuffer byte plane) — READY TO LAND

- The laws: 10 files modified in `/home/z/my-project/repo` (working tree,
  uncommitted): Makefile (+s637 test), dalvik_bridge_domain_app_runtime_p3.cpp
  (F-SVC-USER EXP093), dalvik_bridge_domain_io_lang.cpp (F-SKIP-STREAM bridge
  arm), dalvik_bridge_domain_ui_graphics.cpp (F-USERMGR + F-IME-LIST +
  F-BB-SHORT/ARRAY/ARRAY-READ/INDEXED-GET), dalvik_engine_invoke.cpp
  (F-SKIP-STREAM K-34), dalvik_opcodes.cpp (ByteOrder ordinal fix),
  dalvik_opcodes_invoke.cpp (F-SVC-USER R339), dialog_shadow.{h,cpp}
  (F-DIALOG-OUTSIDE-TAP route_outside_tap + flag store),
  execution_engine.cpp (the F117 tap-gate wiring), + NEW
  miniandroid/tests/s637_ime_byteplane_law_test.cpp (56/56).
- Evidence: `miniandroid/evidence/m59/S637_S638_IME_LANDING.md` (committed
  with the wave) + run artifacts `/home/z/my-project/run/m59/`.
- Binary rebuilt + FULLY RE-VERIFIED (sha16 `384f844ae353fde3`): r1=r2=r3
  face `b8970a37b04b65cb` 0 errors; tap `ddf0b6508b476633` with
  S638-OUTSIDE-TAP + PerformClick target=13626; env-gated 400 S638-BB +
  16 S637-SKIP receipts; gates2.log 16/16 byte-identical to M57c actuals.
- Issue comment DRAFTED: `/home/z/my-project/run/m59/issue637_comment.md`
  (placeholders <COMMIT_SHA> + <BATTERY_RESULT> to fill at landing).
- Battery: `run/m59/battery_run3.log` in flight (118 members, resumable
  `scripts/m59_battery.sh`). KNOWN STALE-ARTIFACT FAILS to re-run in
  isolation after completion: `m47_decimalformat_law_test` (rc=126, my
  killed manual build left a partial binary — rm its .rc + stale
  build/tests/m47* artifacts first) and `m49_wave4_fragment_pipeline_law_test`
  (rc=126 same mechanism — the orphan make's exact target; its TRUE
  signature is the documented T4 flake, see M58's 116/117).
- LANDING SEQUENCE once battery done: isolation re-runs → git add the 10
  files + test + evidence/m59 → commit → push → verify remote SHA +
  ancestry → post issue637_comment.md (fill placeholders) → verify
  comment live.

## Track 2 — #597 menu subsystem migration wave 1 — WIP COMMITTED, MERGE PENDING

- WIP safely committed: branch `m59-menu-laws` commit `9ab3f440` in the
  wt597 worktree (`/tmp/my-project/wt597`, registered worktree of
  /home/z/my-project/repo). Content: W38-B registerForContextMenu +
  touchable + onCreateContextMenu DEX dispatch chain, W39-4
  removeItem/removeGroup/clear + setGroupEnabled/Visible, W39-6 header
  family, W39-7 setCallback + fire_menu_callback, W39-8 performShortcut,
  W40-1..4 ActionMode family. Test `s597_menu_subsystem_law_test` 29/29
  PASS on that tree.
- MERGE PLAN (after S637 lands): `git diff 04bc25ea..9ab3f440 -- miniandroid/
  > /tmp/s597.patch` (ALREADY at /tmp/s597.patch) then apply on main.
  Conflicts: ONLY ui_graphics.cpp (wt597 inserts ActionMode block @~9005
  BEFORE the AccountManager comment; S637 inserts F-USERMGR @~9031 after —
  resolution: KEEP BOTH) + Makefile (both add one TEST_LAW line — keep
  both). dialog_shadow.{h,cpp}, engine_invoke.cpp hunks are in DIFFERENT
  regions (auto-merge clean). DO NOT `git apply` while S637 is uncommitted
  (atomic reject — verified harmless).
- VERIFY CHAIN: build → s597 test 29/29 → affected battery members
  (s262_menu_subsystem_test, s41_options_menu_law_test,
  s250_dialog_lifecycle_contract_test) → uNote LIVE witness:
  data root `/tmp/unote_data` (SEEDED: note ID=1 'Seeded W38B note' in
  table_notes), run `--data-root /tmp/unote_data --long-press 540,400` →
  expect `[W38-CONTEXTMENU] registerForContextMenu view=...` at setup +
  `dex_fired=1 items=N` + UP suppressed. uNote APK copied to
  apk_cache (app.varlorg.unote_30.apk, sha16 be91103f0e7db443) →
  gates (16/16 zero drift) → full battery → land + comment on #597.
- #597 REMAINING after wave 1 (recorded in the audit ledger): W38-D
  (panel prep_skip_rows — Coder-4's unmerged fix, NOT in WIP, their
  panel-driver code never landed on main at all), W39-1 (PopupMenu
  geometry), W39-3 (AdapterContextMenuInfo mint), W39-9/10 (live
  callback witnesses), W40-5..8 (onActionItemClicked/floating/type),
  W41-1..12, W45-2 (string resolution live), W46-6 (config-change
  witness, owner's own OPEN record).

## Track 3 — the small-batch queue after #597 (user priority: small first)

- **#698 (READY — patch in hand)**: artifact 6 on the issue =
  `371401b5_S698_F-NEW-725_726_465.patch` (GridLayout RTL double-law +
  LP setGravity; touches Makefile, android_core.cpp, jdk.cpp,
  engine_impl.h, layout_inflater.cpp + new s636_grid_rtl_gravity_test).
  SHA-VERIFIED `3712191dab11bba642efa99bdbff736fb3b580a73e3cc1da695eb15a26d22332`
  (saved: /home/z/my-project/scripts/s698_F-NEW-725_726_465.patch).
  Apply via git am --3way on post-S637 main (base was edd4ad6b); the
  2026-11-27 tree-check found defect A still live on main (the
  GridLayout$LayoutParams receiver falls through the container-gravity
  gate) — both defects re-verified absent post-landing.
- **#639 (needs APK + a REAL fix)**: F-NEW-765 Stack.add/addElement —
  CONFIRMED STILL BROKEN ON MAIN in the TWO-STORE form: the jdk domain
  (dispatches FIRST, dalvik_bridge.cpp:1707) catches Stack.add via the
  s24_list_family arm (jdk.cpp:510 includes Stack, arm @1384) storing
  `__al_iN__`/`__al_n__` slots, while the io_lang F-NEW-589 gate
  (push/pop/peek/size) reads `__f589_stack_slot_N`/`__f589_stack_size__`
  → add'ed elements INVISIBLE to pop/peek (the exact Minesweeper BFS
  bug). The original patch (artifact 13, saved
  /home/z/my-project/scripts/s639_F-NEW-765_stack_add.patch) added the
  arm to io_lang — WRONG NOW (jdk eats add first). THE FIX: the jdk s24
  add arm special-cases the Stack receiver → write the __f589 store
  (push semantics, the LIFO authoritative store) + keep the __al mirror
  in sync (the S652 ONE-store doctrine). The Minesweeper APK is NOT in
  either cache (SOURCEBUILD pin e58bcf89... — needs source-build
  reproduction or skip APK witness; the LAW TEST + the two-store probe
  are the deliverable).
- **#59 (2: F-NEW-759c, F-NEW-770)**, **#51 (3: F-NEW-724/729/729b)**,
  **#600/#618-620 (F-NEW-661 family)** — next small batches.
- **#348 (S267-273, 6)**, **#643 (5)**, **#761 (3)** — medium.
- **#441 (21, the C6 Mindustry GL wave)** — the big one; specs fetched
  (W20-INTERCOMB combine chains, W21-ATTR marshal, W22-BOOLMARSH
  normalized fix, W28 executor submit + STRIDENT/STRWINDOW, W29
  inflate/datain, W30-FASTPATH, C6-UVFIX family). C6 waves ran vc1107;
  current corpus = vc1116 (M57c: PARTIAL 17 frames; next frontier the
  gaussian-blur family). Requires content-mapping vs main first.

## Environment facts

- 2 CPUs, 3GB RAM (cc1plus at -O2 needs ~2.5GB — NEVER parallel builds;
  the W41 OOM precedent). Battery ~4.5 min/member.
- The OLD sandbox /tmp/my-project still readable (47 APKs incl. uNote,
  mindustry_1116). Active: /home/z/my-project.
- GitHub: python3 /home/z/my-project/scripts/m45_gh.py (token helper);
  issue comments via the REST API pattern used in-session.
- The m58 SESSION_STATE pattern: `miniandroid/evidence/m58/SESSION_STATE.md`.

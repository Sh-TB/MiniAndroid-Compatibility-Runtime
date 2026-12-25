# S597 — the menu subsystem migration wave 1 (#597, the M58 audit delivery-gap family)

## Provenance

The M58 audit (`e1805a23`) recorded #597's Coder-4 W38–W45 waves as the
biggest unmerged stack (12+ laws, dead on read-only-PAT trees). This wave
migrates the batch the interrupted M59 session had implemented +
unit-tested (branch `m59-menu-laws`, WIP commit `9ab3f440`): W38-B,
W39-4, W39-6, W39-7, W39-8, W40-1..4. Merge-conflict resolution: the
wt597 ActionMode block (ui_graphics @9005) and the S637 F-USERMGR block
(@9031) both kept; Makefile TEST_LAW both lines kept; all other files
auto-merged (different regions).

## The laws (as landed)

1. **W38-B registerForContextMenu**: `android_shadows.cpp` stores the
   per-node `context_menu_registered` flag; `touch_dispatcher.cpp`
   `view_touchable` honors it (a registered view is long-pressable with
   NO OnLongClickListener — AOSP `performLongClick → showContextMenu`);
   `dalvik_engine_invoke.cpp` `dispatch_long_click` mints the
   MenuBuilder-face ContextMenu, invokes the ACTIVITY's real
   `onCreateContextMenu(menu, v, menuInfo)` DEX, logs
   `[W38-CONTEXTMENU] view=.. dex_fired=1 items=N`, and CONSUMES the
   gesture (`listener_consumed = true` — mHasPerformedLongPress, the UP
   click suppressed).
2. **W39-4 removal family**: `MenuShadow` gains the per-menu `MenuRecord`
   pack (entries + header state + callback); `removeItem`/`removeGroup`/
   `clear` rewrite it; `add_item` stores `group_id`; bonus
   `setGroupEnabled`/`setGroupVisible`.
3. **W39-6 header family**: `setHeaderTitle/Icon/View` (+ the int-resId
   shape) store + fluent; getters round-trip; `clearHeader` nulls.
4. **W39-7 setCallback + fire sites**: `Menu.setCallback` stores;
   `fire_menu_callback(menu_oid, method)` (engine_impl.h) fires the real
   DEX `onMenuOpened`/`onMenuClosed`; wired at the `toggle_overflow_panel`
   open site.
5. **W39-8 performShortcut**: keyCode vs the stored shortcut field,
   honest miss (false).
6. **W40-1..4 ActionMode** (ui_graphics): `startActionMode` mints mode +
   menu, real `onCreateActionMode` dispatch, the AOSP null contract
   (false → null), fluent setTitle/Subtitle/CustomView + getters,
   `finish` → isFinishing + `onDestroyActionMode`, `invalidate` →
   `onPrepareActionMode`.

## Verification (fill at landing)

- Battery member `s597_menu_subsystem_law_test`: **29/29** on the
  pre-merge tree; re-run on the merged tree: `<RESULT>`.
- Affected members: `s262_menu_subsystem_test` `<R>`,
  `s41_options_menu_law_test` `<R>`, `s250_dialog_lifecycle_contract_test`
  `<R>`.
- LIVE uNote witness (data root `/tmp/unote_data`, seeded note ID=1):
  `<WITNESS_RECEIPTS>`.
- Gates: `<GATES>`.
- Full battery: `<BATTERY>`.

## Remaining #597 ledger (next waves, honestly recorded)

W38-D, W39-1, W39-3, W39-9/10, W40-5..8, W41-*, W45-2, W46-6 — see the
issue comment for the disposition of each.

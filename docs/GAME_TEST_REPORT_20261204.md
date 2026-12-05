# GAME-TEST REPORT — the 4 first-campaign games on the CURRENT binary (2026-12-04)

> Binary: recovered chain (ac5beb2cf + 9 patches) + F-NEW-808/809/810/811, `make -j2` rc=0.
> Method: plain 12-frame runs (scripts/four_games_test.py) + the canonical autoplay drivers
> (scripts/autoplay/, real taps through TouchDispatcher, pixel-vision verification).

## Scoreboard

| Game (record) | Plain run | Canonical autoplay verdict | Evidence |
|---|---|---|---|
| 2048 (#52) | rc=0, 12 frames, 0 crashes | **FULL PASS** — 60 real moves, merges (gained 4-24/move), score ~388, board_max=32; determinism prefix 239/251 frames | run/s80_2048_autoplay/ (cycle_00..59) |
| Mini Tetris (#51) | rc=0; UI complete (board, NEXT, buttons — frame-inspected) | **PARTIAL = registered state reproduced** — gravity/taps/rotation/lock all work (cycles 1-3, locks 0→7 = S119 checkpoint exactly); settled-stack pixel divergence at cycle 4 frame 203 = the registry's own "tick-drift fix pending" (GAME-002 L7=false) | run/s80_tet_autoplay/ |
| Snake Deluxe (#50) | rc=0; idle screen complete (snake 3 segments, apple, START/DPad — frame-inspected) | **PASS on canonical criteria** — head movement, 2 food captures, state transitions; snake death at the committed path's end recorded honestly; prefix 13/77 frames | run/s80_sd_autoplay/ |
| MiniCraft (#147) | rc=0 | **FULL PASS** — V1 cursor traversal (269,712)→(577,1000); V2 block placement 4/5 materials grew; V3 DEMO cottage=True (roof ink 113190 px); V4 digs=True; GIF written | run/s98_minicraft_autoplay/ |

## Conclusions (honest)

1. **No regression from the four new laws**: all four games run crash-free (APP BOUNDARY unwind=0
   in every plain run) and the two full-PASS games execute their complete gameplay loops.
2. **Tetris divergence = PRE-EXISTING**: the canonical registry already recorded GAME-002 as
   VERIFIED with L7=false and note "tick-drift fix pending" — this session REPRODUCED that exact
   state (7 locks matches), it did not introduce it. Tracked as ENG-117.
3. The user-visible "static frames" in a plain run are the idle "PRESS START TO PLAY" state —
   gameplay requires taps; the canonical drivers provide them.

## Next engineering items opened

- ENG-117: Tetris tick-drift — the 1-move==2-frames law (autoplay/common.py tick law) vs the
  engine's frame pacing; target: settled-stack prefix stable past lock 7 (L7 checkpoint → true).

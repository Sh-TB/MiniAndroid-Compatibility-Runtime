# FB #859 evidence — DPAD injection, reference differential, plain-run, kill/relaunch

Binary: `125f1afb…516c` + the --key build (this commit). APK `org.jfedor.frozenbubble_11.apk`
SHA-256 `fababf48eafa5e45d084c7e0ba6ec8a11ebb5617a713bc12d9a0ca95933bedef`. API8 profile 320x480@160.

## INTERACTION — BLOCKED, first divergence recorded

`--key 23@30 --key 23@40` (DPAD_CENTER, frames 30/40 of a 60-frame/30s run):
the injection pipeline WORKS (24 canonical KEY dispatches to every view node,
deepest-first; `KEY_INJECTED` events in shot.trace.jsonl; the key reaches
`Lorg/jfedor/frozenbubble/GameView;.onKeyDown`), but the receiver view-tree
node's heap object carries a NULL `mGameThread` field:

    [SYNTH-EXC] f141-null-recv (deferred): Ljava/lang/NullPointerException;
    (Attempt to invoke virtual method 'Lorg/jfedor/frozenbubble/GameView$GameThread;.doKeyDown'
     on a null object reference) method=Lorg/jfedor/frozenbubble/GameView;.onKeyDown pc=2

FIRST DIVERGENCE: `GameView.onKeyDown pc=2` — the dispatched receiver object is
NOT the DEX-live GameView instance that owns the running GameThread (view-object
identity split between the view-tree node and the DEX object). The shot never
fires; rc=1 (4 uncaught NPEs: DOWN+UP x2) vs control rc=0. Both runs REAL_APP_CONTENT.
This is the Surface/object-identity finding family (#835 §7) surfacing on input.

## RENDER differential — real divergence localized to the bubble-board rows

vs the reference `ref_fb_before_shot.png` (same profile):
- HUD top band: mean RGB delta 3/765, 26 vs 27 distinct colors — parity.
- Launcher zone: mean delta 8/765, 37 vs 35 — parity.
- Bubble board: mean delta 27/765 but SATURATED-ROW coverage max 28/160
  (mini) vs 118/160 (reference) — the reference renders full rows of
  saturated bubbles; MiniAndroid's board content is sparse. Visual parity
  is NOT claimed; first visual divergence = bubble-board row content.
Script: fb_differential.py (deterministic; results in differential_results.json).

## Plain run (no --max-seconds/--frames)

rc=1, DEFAULT_BACKGROUND_ONLY (plain_run_summary.json) — the documented
bounded-runtime contract: without a window, no scheduler boundary advances
the virtual clock past the game thread's first parked sleep. Honest
classification: expected under the current contract AND a real completion
gap for infinite game loops in the default invocation.

## Kill/relaunch

run1: SIGKILL at 12s of a 60s window (process death mid-run).
run2: same data-root, rc=0 REAL_APP_CONTENT (relaunch_summary.json).
Persisted app state after kill+relaunch: NONE (only the runtime's own
data/data/system/device_clock) — the in-progress board is lost on process
death and the relaunch starts fresh, CONSISTENT with the reference record.
Caveat (honest scope): with the shot interaction blocked, the killed board
was still the initial board — this proves the relaunch path and the absence
of persistence, not a mid-game board loss.

# ENGINEERING REGRESSION CATALOG — anchors, fixtures, restore commands

> The wall. Any change to engine/renderer/bridge must leave every pinned hash byte-stable, or the
> change is a regression until proven otherwise.

## Wall anchors (pinned 2026-12-03/04)

| App | Anchor | Cadence |
|---|---|---|
| DroidTop (corpus/droidtop-v1.12.apk) | **NEW PIN (post F-NEW-818b): pre-notify `744e6b62` ×2 → rows `5f5792c8` ×2 → named-rows `4c31ce80` ×2 → full-rows `09c74dd4` ×8** (8 real /proc rows: REAL names F-NEW-813 + live mem MB F-NEW-817/818 + computed cpu% chips — deterministic per-frame variety) | every engine batch |
| DroidTop EMPTY-state (SUPERSEDED — law set before 812) | face `b7d73a91` ×14 (adapter count=0 era) | historical only |
| CPU Stats | r6 wall 62/62 rows; main-face f000=`581933d4` (= README pin) | renderer/bridge batches |
| CPU Spy | interactive `a26dfe32` ×15 (interactive GAP = known, not regression) | spy-path batches |
| notepad | `894a69b0` ×6 | prefs/lifecycle batches |
| lrc editor | f0=`09a653c6`; f1..f5=`ea62ee67` (status-bar clock tick) | timer/render batches |
| AnotherMonitor | `ab7f77ea` ×3, 0 uncaught | /proc family batches |
| ProcessLens | `5e7a323f` (1972 compose receipts, canvas body absent) | compose-path batches |

## Fixture restore (after sandbox recycling — /tmp is wiped)

```bash
mkdir -p /tmp/apks && cp corpus/droidtop-v1.12.apk /tmp/apks/droidtop.apk
curl -sL -o download/render100_assets/cpustats_26.apk https://f-droid.org/repo/jp.takke.cpustats_26.apk
curl -sL -o download/render100_assets/cpuspy_20004.apk https://f-droid.org/repo/com.zoffcc.applications.cpuspy_20004.apk
```

Fixture hashes (byte-exact pins): cpustats_26.apk `56e91654…`, cpuspy_20004.apk `1e5f68da…`,
droidtop-v1.12.apk official SHA `40aa5d1e…` (198600B, single-dex; GitHub HTML-release recovered).

F10 half-b source (if /tmp cleared): re-fetch
`https://repo1.maven.org/maven2/org/robolectric/android-all/14-robolectric-10818077/android-all-14-robolectric-10818077.jar`
→ /tmp/rjar/android-all.jar + extract x/resources.arsc.

## Wall scripts (order)

```bash
python3 scripts/tw_wave2_run.py                  # DT: b7d73a91 ×14
python3 scripts/r6_surface_wall.py               # r6: 62/62
python3 scripts/closeout_notepad_lrc_anchors.py  # np/lrc anchors
python3 scripts/r9_spy_interactive.py            # spy (known GAP tolerated)
cd miniandroid && make -j2                       # engine rc=0 gate first
```

Run TWICE for consistency audits (T9-M14) — zero diff required between duplicate runs.

## Known nondeterminism (documented, not regression)

- dmfs frame variance = loader timing (anchor updated `37fd7449`).
- lrc f1-5 vary ONLY in status-bar clock digits.

## Battery split policy

Full test battery = 50 binaries ≈ 5.4GB → MUST run in split batches, delete binaries after each
batch (10G disk cap). Never run make test-all unsplit in this sandbox.

## r6 wall incident (2026-12-04, closed with control-verified verdict)

- Symptom: r6 = R6_SURFACE_WALL_PARTIAL — 48 mismatches / 2 passes; every captured frame in every
  scene = `581933d4` (the main face) vs w33/w34/w38-era scene pins (65ebe061/84bc01df/100b1c3e/
  e65ccba8/62593a0c/5212a530).
- Control experiment: pure `ac5beb2cf` build → r6 output **byte-identical** to the recovered-chain
  run ⇒ the recovered integration introduced NO regression.
- Committed proof: `git show ac5beb2cf:scripts/r6_surface_results.txt` contains the SAME mismatch
  pattern ⇒ the state predates this session; the recovery handoff's "r6 62/62" was a stale-evidence
  carry-over (w33/w38 era), violating F11 — now corrected.
- Visual root cause (frame inspection, config_frame_004): main list renders healthy (Core1-8 rows
  with the app's own bar icons, "300 MHz [0%] (300 MHz - 2.0 GHz)"), but the **toolbar strip is
  empty** → nav taps ("940,74"/"1027,74") hit empty space → all scenes stay on main face. First row
  shows the known 0MHz bug (missing /proc/cpuinfo+cpufreq arm) = ENG-002.
- Wall verdict legend: r6 anchors are VALID for the w33/w38 era only; current-era truth =
  main-face `581933d4` green + scene navigation BLOCKED on toolbar-icon rendering
  (new tasks ENG-115/ENG-116). Do NOT re-pin scene golds until ENG-116 restores distinct scene faces.

## Incident log

| Date | Incident | Resolution |
|---|---|---|
| 2026-12-03 | odb rolled back to TWOAPP-6; TWOAPP-8/9 commit objects missing | worktree rescue + patch bundle 0001..0007 |
| 2026-12-04 | odb rolled back AGAIN (same 8 SHAs missing) | same bundle (0001..0009) `git am` onto ac5beb2cf — this session |
| 2026-12-04 | corpus loss scare (F-Droid/GitHub 403) | droidtop recovered via GitHub HTML releases, byte-identical = version proven |
| 2026-12-04 | stale protocol-v2 fetch cache masked real remote main | protocol v0 full-refspec law (PUBLICATION_PROTOCOL §2) |

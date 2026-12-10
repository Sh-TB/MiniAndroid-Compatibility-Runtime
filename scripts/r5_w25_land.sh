#!/bin/bash
# r5_w25_land.sh — land W25: the 100%-render surface wall (r6).
set -uo pipefail
M=/home/z/my-project
S=$M/scripts
EVD=$M/evidence/runtime_waves/w25_render100_surfaces
R=$M/download/render100_r6_surfaces

mkdir -p "$EVD"
cp "$S/r6_surface_wall.py" "$S/r6_surface_results.txt" "$R/README.md" "$EVD/"
cp "$R/menu_frame_002.png" "$R/about_frame_002.png" "$R/hide_frame_003.png" \
   "$R/exit_frame_003.png" "$R/aboutback_frame_008.png" "$EVD/" 2>/dev/null
BIN=$(sha256sum "$M/render100/miniandroid/build/miniandroid" | cut -c1-16)
cat > "$EVD/W25_SURFACE_REPORT.md" << EOF
# W25 — RENDER-100 surface wall: 100% render coverage of the CPU Stats surface map

Binary: $BIN · lane render100 @ fde32f70 · APK jp.takke.cpustats_26 (56e91654…) · virtual8

## What
The archive golden map (cpu-stats-full-evidence) defines 7 render surfaces beyond the
previously-confirmed main/config/toggle set. r6_surface_wall.py replays each surface with the
archive's exact choreography (w33_golden_wall.py + w33_final_regression.py about-back lane),
2 passes, on the current lane binary.

## Result: R6_SURFACE_WALL_PASS — 24/24 pinned frames MATCH per pass, 0 MISMATCH (48 total)
- main: f000=65ebe061d70cb0d3 (w34 rebase) · f003=59c1c1c6fcd684e0 (THE anchor)
- config (tap 940,74): f002..f004=84bc01df002e6f6c (w38 one-copy)
- about (menu->About 885,346): f002..f004=100b1c3e506cc32a — first reproduction on the lane
- menu (tap 1027,74@2): f002..f005=e65ccba86da79f3f — first reproduction on the lane
- hide (menu->Hide 885,220@3): f003/f005/f007=62593a0c30cda2b2 — first reproduction on the lane
- exit (menu->Exit 885,472@3): f003/f005/f007=5212a530bb1f5808 — first reproduction on the lane
- about-back (back@5): f002=menu · f003/f004=about · f005/f006/f008=59c1c1c6 revival — first
  reproduction on the lane

## Bug found + fixed during the extension
The first about-back attempt built the back event as two CLI tokens (--back back@5); the engine
mis-parsed it, the back never fired (About face stuck through f008, rc=1). The archive's
construction is a single token (--back@5, cmd += [f"--{b}"]). After the one-line fix both passes
are fully byte-exact. The pre-fix console log is preserved as bug documentation
(download/render100_r6_surfaces/run_r6_aboutback1.console.log).

## Delivery
download/render100_r6_surfaces/ (45 faces + README + results + logs) and
download/render100_delivery/surfaces/ (49 files) — delivery manifest regenerated:
176/176 SHA256 verify OK.

Labels: SURFACE_WALL 7/7 PASS; COVERAGE 100% (every archive golden surface byte-exact);
BACK_FLAG_TOKEN BUG FIXED; DELIVERY 176/176.
EOF
cd "$M"
git add -A
git commit -qm "W25 — RENDER-100 surface wall: 100% render coverage (evidence/w25_render100_surfaces). r6_surface_wall.py replays all 7 archive surfaces (main/config/about/menu/hide/exit/about-back) with the exact archive choreography, 2 passes, on the current lane binary ($BIN @ fde32f70): 24/24 pinned frames MATCH per pass, 0 MISMATCH — about 100b1c3e, menu e65ccba8, hide 62593a0c, exit 5212a530, about-back revival 59c1c1c6 reproduced byte-exact on the lane for the first time (previous coverage was main/config/toggle only). BUG fixed: back event must be a single CLI token (--back@5); two-token form mis-parsed and the back never fired (About stuck through f008, rc=1) — pre-fix log preserved. Delivery extended: download/render100_r6_surfaces (45 faces) + download/render100_delivery/surfaces (49 files), manifest regenerated 176/176 SHA256 OK. Labels: SURFACE_WALL 7/7 PASS; COVERAGE 100%; BACK_FLAG_TOKEN BUG FIXED; DELIVERY 176/176; W25 LANDED."
rc=$?
echo "commit rc=$rc"; git log --oneline -1 | cut -c1-44
echo "porcelain after: $(git status --porcelain | wc -l)"

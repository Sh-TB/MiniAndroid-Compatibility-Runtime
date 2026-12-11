# CODER-06 v071 S34–S39 — S21 integration verification (main 7125f83d + bundle 01ed8814)
Date: 2026-12-11T05:23:48Z — Main Coder, S21 batch 1, independent verification

## Source artifact
- Bundle: coder06_int_s34_s39.bundle (from #745 comment, user-attachments 1574324a)
- SHA-256: f831aa152920f2c8f61c4e82c8159106962fb84657dbb100960eadc0ed9850f3 — VERIFIED exact match
- Bundle head: 01ed8814 (integrate/coder06-v071); requires 25bcad01 (ancestor of main) — clean base
- Integration: merge main 7125f83d into bundle head = b44f04eb (clean, no conflicts)

## Build
- Integration tree: make -j2 all rc=0 wall=398s (2 cores / 4GB RAM)
- Pure main 7125f83d (A/B worktree): rc=0 wall=394s — main independently BUILDABLE

## Gates (integration tree)
[PASS] s130_laws_test
BATTERY SUMMARY: total=10 passed=10 failed=0

## CPU Stats deep run (dynamic profile, exact helper command)
env MINIANDROID_SYSFS_MODEL=1 MINIANDROID_CPUFREQ_DYNAMIC=1 ./build/miniandroid run --trace-live --dump-view-tree --dump-api-trace -o <out> --max-seconds 45 jp.takke.cpustats_26.apk (sha256 56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543)
- rc=0, 1141ms execution
- [F875-TITLE] activity PreviewActivity obj#32 title="CPU Stats" — 1 receipt (title law fires)
- Title TextView node 833 (parent 517 = Toolbar) text='CPU Stats' in view_tree.json
- S18M-TEXT setText receipts: 91 (10 update rounds x 9 rows — the numbers MOVE)
- Core1 sequence: 0,64,35,100,52,64,17,88,17,88 | Core4: 0,64,100,0,52,76,100,64,0,0
- SYSFS-MODEL-DYN receipts: 80; setImageDrawable rows: 13 (nav-icon pipeline); resumes: 11
- VLM screenshot verification: 8 core rows with live percentages, frequency card '2.0 GHz [Core 3: 100%]' (300 MHz–2.0 GHz), per-core gauge icons, nav icon (stacked-color gauge) upper-left; title text NOT visible — the F-NEW-876 frontier (STORED not VISIBLE) honestly unchanged

## 4-APK pinned matrix A/B (identical command, main-worktree build vs integration build)
| APK | main 7125f83d | integration | execution-trace divergences |
|---|---|---|---|
| Mancala (com.willie.mancala_12) | rc=0, 4 ev | rc=0, 4 ev | 0 |
| CPU Stats static (SYSFS_MODEL=1) | rc=0, 4 ev | rc=0, 4 ev | 0 |
| AnotherMonitor (org.anothermonitor_10) | rc=1, 7 ev | rc=1, 7 ev | 0 |
| DroidTop (io.github.xtratter.droidtop v1.12) | rc=1, 14 ev | rc=1, 14 ev | 0 |
ZERO DRIFT on all four (the merge is behaviorally inert for the pinned corpus).
Note: S20 wave commits recorded 'DroidTop rc=0/13'; on the exact main 7125f83d binary today it is rc=1/14 ev — the recorded S20 number does not reproduce under the standard matrix command; both sides of THIS A/B agree exactly, so the integration adds no drift. The 13→14/rc0→1 delta vs the S20 record predates this merge and is queued for the S20-deliverables audit.

## Screenshot pixel delta (static face)
- main vs integration: 1,494,793 / 2,073,600 pixels changed (72.1%), region y25–1919 x0–1079
— the main face is visually transformed by the S34–S39 chain (live rows + frequency card + nav icon).

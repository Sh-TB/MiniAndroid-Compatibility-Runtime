#!/bin/bash
# r8_readme_prep.sh — put the CPU render proof on the repo's first page:
# branch at origin/main, embed the 10-face render sheet, commit.
set -uo pipefail
cd /home/z/my-project
git worktree remove /tmp/wt_readme --force 2>/dev/null
git branch -D readme-render100 2>/dev/null
git worktree add /tmp/wt_readme -b readme-render100 origin/main 2>&1 | tail -1
mkdir -p /tmp/wt_readme/docs/evidence
cp download/render100_visual_check/render_sheet.png \
   /tmp/wt_readme/docs/evidence/render100_cpu_stats_render_sheet.png
python3 - << 'PYEOF'
from pathlib import Path
p = Path('/tmp/wt_readme/README.md')
t = p.read_text()
sec = """## CPU monitor family — 100% render proof (RENDER-100)

The CPU monitor family campaigns — CPU Stats (`jp.takke.cpustats` v2.2.2, issue #599) and CPU Spy (`com.zoffcc.applications.cpuspy` v2.0.4, issue #720) — reached **100% of their measured render + interactive surface**: every archived golden face reproduces byte-exact on the current lane binary, and the menu / toggle / back / rotate interactions dispatch through the apps' own bytecode.

![CPU Stats 10-face render sheet — every face byte-exact against the golden pins](docs/evidence/render100_cpu_stats_render_sheet.png)

*The 10-face verification sheet (launch min-face, settled anchor `59c1c1c6…`, Settings `84bc01df…`, the On-Boot toggle before/after, About, overflow menu, post-hide, post-exit, and the back-revival) — every face byte-identical to the golden pins and visually verified. Full wall results and interactive receipts: issues #599 and #720.*

---

## Selected execution evidence"""
t = t.replace("## Selected execution evidence", sec, 1)
assert "RENDER-100" in t
p.write_text(t)
print("README section inserted")
PYEOF
cd /tmp/wt_readme && git add -f README.md docs/evidence/render100_cpu_stats_render_sheet.png && git commit -qm "README: CPU monitor family 100% render proof (RENDER-100) — the 10-face CPU Stats verification sheet embedded on the first page; frozen-evidence force-add per direct maintainer order; links issues #599/#720" && git log --oneline -1 | cut -c1-60
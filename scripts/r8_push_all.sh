#!/bin/bash
# r7_push_comment.sh — land the confirmed RENDER-100 achievement on GitHub:
#   0. token via git credential fill (established repo mechanism, never printed)
#   1. probe issue #599 (GET)
#   2. push old remote tip -> archive/w23-d-lineage-20261119 (zero-loss insurance)
#   3. push main (W24/W25/W25-B chain) with --force-with-lease
#   4. push lane branch render100-lane-r3-final
#   5. POST the completion comment on issue #599
set -uo pipefail
cd /home/z/my-project
REPO=Sh-TB/MiniAndroid-Compatibility-Runtime

TOK=$(git credential fill <<EOF 2>/dev/null | sed -n 's/^password=//p'
protocol=https
host=github.com

EOF
)
if [ -z "$TOK" ]; then echo "AUTH_FAIL"; exit 1; fi
auth() { curl -s -H "Authorization: token $TOK" -H "Accept: application/vnd.github+json" "$@"; }

echo "== 1. issue #599 probe"
ISSUE=$(auth "https://api.github.com/repos/$REPO/issues/599" | python3 -c "import json,sys; d=json.load(sys.stdin); print(d.get('title','?')[:60], '|', d.get('state','?'), '| comments:', d.get('comments','?'))" 2>&1)
echo "  $ISSUE"

echo "== 2. archive old remote tip"
git push -q origin origin/main:refs/heads/archive/w23-d-lineage-20261119 2>&1 | tail -1
echo "  archive push rc=$?"

echo "== 3. push readme-render100:main (fast-forward — the CPU render sheet on the first page)"
timeout 500 git push -q origin readme-render100:main 2>&1 | tail -1
echo "  main push rc=$?"

echo "== 4. push lane branch"
timeout 500 git push -q origin render100-lane-r3-final 2>&1 | tail -1
echo "  lane push rc=$?"

echo "== 5. comment"
python3 - << 'PYEOF'
import json, subprocess
body = open('/home/z/my-project/scripts/r8_spy_comment_body.md').read()
open('/tmp/r7_comment.json', 'w').write(json.dumps({"body": body}))
PYEOF
R=$(auth -X POST -d @/tmp/r7_comment.json "https://api.github.com/repos/$REPO/issues/720/comments" | python3 -c "import json,sys; d=json.load(sys.stdin); print('COMMENT_URL:', d.get('html_url', d))" 2>&1)
echo "  $R"
rm -f /tmp/r7_comment.json
echo "PUSH_COMMENT_DONE"

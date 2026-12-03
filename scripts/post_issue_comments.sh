#!/bin/bash
# post_issue_comments.sh — batch the #599/#720 re-verification + #751/#752/#753 triage comments
set -u
D=/tmp/issue_comments
TOKEN=$(printf "protocol=https\nhost=github.com\n\n" | git credential fill 2>/dev/null | grep '^password=' | cut -d= -f2)
REPO="Sh-TB/MiniAndroid-Compatibility-Runtime"
for n in 599 720 753 752 751; do
  f="$D/c$n.json"
  [ -f "$f" ] || { echo "#$n MISSING BODY"; continue; }
  resp=$(timeout 60 curl -s -X POST -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" --data-binary @"$f" "https://api.github.com/repos/$REPO/issues/$n/comments")
  echo "$n -> $(echo "$resp" | python3 -c "import json,sys; d=json.load(sys.stdin); print(d.get('html_url') or d.get('message','ERR'))" 2>/dev/null | head -c 100)"
done

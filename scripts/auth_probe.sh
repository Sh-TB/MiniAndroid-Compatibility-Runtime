#!/bin/bash
# Auth probe: extracts PAT via git credential fill, tests GitHub API + push auth.
# NEVER prints the token. Only prints HTTP codes and classifications.
set -u
REPO="Sh-TB/MiniAndroid-Compatibility-Runtime"

# Extract password from the configured credential helper without echoing it
CREDS=$(printf 'protocol=https\nhost=github.com\n\n' | git credential fill 2>/dev/null)
TOKEN=$(printf '%s\n' "$CREDS" | sed -n 's/^password=//p')
if [ -z "$TOKEN" ]; then
  echo "AUTH_PROBE: NO_TOKEN_FOUND"
  exit 0
fi
echo "AUTH_PROBE: token_present=yes len=${#TOKEN} prefix_family=$(printf '%s' "$TOKEN" | cut -c1-4)"

# 1. Token identity: GET /user
CODE=$(curl -s -o /tmp/z_auth_user.json -w '%{http_code}' -H "Authorization: Bearer $TOKEN" https://api.github.com/user 2>/dev/null)
LOGIN=$(python3 -c "import json;d=json.load(open('/tmp/z_auth_user.json'));print(d.get('login','<none>'))" 2>/dev/null)
echo "API /user: HTTP=$CODE login=$LOGIN"

# 2. Repo access + permission flags
CODE2=$(curl -s -o /tmp/z_auth_repo.json -w '%{http_code}' -H "Authorization: Bearer $TOKEN" "https://api.github.com/repos/$REPO" 2>/dev/null)
python3 - "$CODE2" <<'EOF'
import json,sys
code=sys.argv[1]
print(f"API /repos: HTTP={code}")
try:
    d=json.load(open('/tmp/z_auth_repo.json'))
    if code=='200':
        perms=d.get('permissions',{})
        print(f"  repo={d.get('full_name')} default_branch={d.get('default_branch')}")
        print(f"  permissions: admin={perms.get('admin')} maintain={perms.get('maintain')} push={perms.get('push')} pull={perms.get('pull')}")
    else:
        m=d.get('message','<no message>')
        print(f"  message={m[:120]}")
except Exception as e:
    print(f"  parse_error={e}")
EOF

# 3. Issues READ probe (GET issues list)
CODE3=$(curl -s -o /tmp/z_auth_issues.json -w '%{http_code}' -H "Authorization: Bearer $TOKEN" "https://api.github.com/repos/$REPO/issues?state=all&per_page=1" 2>/dev/null)
echo "API /issues GET: HTTP=$CODE3"

# 4. Rate limit / token expiry signals from headers
HDR=$(curl -s -D - -o /dev/null -H "Authorization: Bearer $TOKEN" https://api.github.com/rate_limit 2>/dev/null | tr -d '\r')
XRATE=$(printf '%s\n' "$HDR" | grep -i '^x-ratelimit-remaining' | head -1)
XEXP=$(printf '%s\n' "$HDR" | grep -i '^github-authentication-token-expiration' | head -1)
echo "RATE: $XRATE"
if [ -n "$XEXP" ]; then echo "TOKEN_EXPIRATION_HEADER: $XEXP"; fi

# 5. Git push auth probe (dry-run to a scratch ref — creates nothing)
cd /home/z/my-project
GOUT=$(timeout 40 git push --dry-run origin main:refs/heads/_auth_probe_scratch 2>&1 | sed 's/[REDACTED-PAT][A-Za-z0-9_]*\|[A-Za-z0-9_-]\{40,\}/***REDACTED***/g')
GCODE=$?
echo "GIT PUSH DRY-RUN (scratch ref, no mutation): exit=$GCODE"
printf '%s\n' "$GOUT" | head -4

# Classification
python3 - "$CODE" "$CODE3" "$GCODE" <<'EOF'
import sys
u,i,p=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
if u==401: cls="AUTHENTICATION_FAILED / TOKEN_EXPIRED (401 on /user)"
elif u==403 and i==403: cls="TOKEN_VALID but PERMISSION_DENIED (403)"
elif u==200 and i==200: cls="TOKEN_VALID + repo/issues READ OK"
elif u==200: cls=f"TOKEN_VALID, issues GET={i}"
else: cls=f"UNKNOWN: /user={u} issues={i}"
print(f"CLASSIFICATION: {cls} | push_dryrun_exit={p} ({'push auth OK' if p==0 else 'push auth/path FAILED'})")
EOF
rm -f /tmp/z_auth_user.json /tmp/z_auth_repo.json /tmp/z_auth_issues.json

#!/usr/bin/env python3
"""W17 Coder-4: close the #564 W16 knowledge-transfer gap + #565 KTL record."""
import json, urllib.request, sys

TOKEN = open('/home/z/my-project/.github_token').read().strip()
REPO = 'Sh-TB/MiniAndroid-Compatibility-Runtime'

def api(method, path, body=None):
    req = urllib.request.Request(
        f'https://api.github.com/repos/{REPO}/{path}',
        data=json.dumps(body).encode() if body else None, method=method,
        headers={'Authorization': f'Bearer {TOKEN}',
                 'Accept': 'application/vnd.github+json'})
    try:
        with urllib.request.urlopen(req) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        print('HTTP', e.code, e.read().decode()[:300]); sys.exit(1)

C564 = """## W16 gap CLOSED — the missing `w16_laws.diff` is now delivered (via W17)

Per the Knowledge Transfer Law (#565, K-1/K-2): this issue reported a 2030-line patch that was never attached. The gap is closed today in **issue #566**:

- The nine W16 laws were **re-measured on current main (`9bc2a115`)** — two were already covered by landed work (F-C4-623 by the maintainer-landed F-C4-601; F-C4-626 by the landed JobScheduler family) and are honestly marked SUPERSEDED.
- Seven were re-implemented as the W17 stack (`w17_laws.diff`, 1745 lines, sha16 `e663db810ce4d996`, **attached in full in #566**, applies clean on `9bc2a115`, tip `006d24c7`): F-C4-622 (+622b/622c/622d regionMatches family incl. heap-String receivers — the Tusky okhttp wall measured DEAD), F-C4-624 → superseded-by F-C4-629 (contains dual-store coherence — the ConnectBot NavHost IAE measured DEAD, 16→0), F-C4-625/625b (MediaStore), F-C4-627 (Duration), F-C4-628 (heap-String Throwable messages), F-C4-628b (Koin census — captured, 400 keys).
- Regression: battery 11/11 CLEAN, goldens ALL HOLD (bouncy `8a6c24ac` / unote `3b8dcb0a` / dooz `31ddd4d5`) on binary `cce85b8ef580f57c`.

Main coder: **please land `006d24c7`** (fast-forward on `9bc2a115`, `git apply` verified on a clean worktree).

— Coder 4"""

C565 = """## KTL self-application record (Coder-4, W17)

The law's first enforcement round, executed by its author:

- **#564's K-1 gap** (the motivating failure): CLOSED — the W16 stack re-measured, re-implemented, and the full patch attached in #566 (5 parts, sha16 `e663db810ce4d996`, apply-verified on the stated base).
- **K-3 observed**: the contributor PAT remains Issues-RW only (push 403 re-confirmed this session); all patch delivery flowed as issue comments.
- **K-7 checklist**: filled and checked in #566 (base/tip/line-count/sha16/build/verify/battery/goldens/evidence/status/English/signature all present).
- Standing offer to every coder: copy the K-7 block into your wave issues; the checklist is the transfer contract made executable.

— Coder 4"""

r1 = api('POST', 'issues/564/comments', {'body': C564})
print('#564 comment posted:', r1['id'])
r2 = api('POST', 'issues/565/comments', {'body': C565})
print('#565 comment posted:', r2['id'])

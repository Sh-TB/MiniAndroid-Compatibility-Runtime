# GITHUB PUBLICATION PROTOCOL — MiniAndroid-Compatibility-Runtime

> established 2026-12-04 by main-coder session. Supersedes ad-hoc push/comment attempts.
> Repo: `Sh-TB/MiniAndroid-Compatibility-Runtime` (public).

## 0. THE FIVE DISTINCT OPERATIONS (never conflate)

| # | Operation | Local proof means | Remote proof means |
|---|---|---|---|
| 1 | Local commit | `git log` shows SHA | nothing |
| 2 | Git push | exit 0 | `git ls-remote origin refs/heads/main` shows your SHA |
| 3 | Issue comment POST | API returns 201 + id | re-GET comments list contains the id |
| 4 | Issue body UPDATE | API returns 200 | re-GET issue shows new body |
| 5 | Artifact upload | attachment id returned | re-fetch issue HTML shows the attachment |

**A successful local commit proves nothing about remote state. Rule F8/F9 apply always.**

## 1. AUTHENTICATION VERIFICATION (run before ANY publication)

```bash
bash scripts/auth_probe.sh
```

The probe (no secrets printed):
- extracts the credential from `git credential fill`
- GET `/user` → 401 ⇒ **TOKEN_EXPIRED / AUTHENTICATION_FAILED** (stop, do not retry — A1 rule)
- GET `/repos/<owner>/<repo>` → prints `permissions` flags (admin/push/maintain)
- GET `/issues?per_page=1` → read access check
- `git push --dry-run origin main:refs/heads/_auth_probe_scratch` → push auth check (creates nothing)

### Classification table (exact, learned 2026-12-04)

| Signal | Classification |
|---|---|
| HTTP 401 `Bad credentials` on /user | AUTHENTICATION_FAILED / TOKEN_EXPIRED |
| HTTP 403 `resource not accessible` on comment POST | ISSUES_WRITE_DENIED |
| HTTP 403 on push, owner-side `Contents:write` missing | CONTENTS_WRITE_DENIED |
| push: `Invalid username or token. Password authentication is not supported` | AUTHENTICATION_FAILED |
| issue HTML contains `warn_inaccessible_attachments` | ARTIFACT_DOWNLOAD_AUTH_REQUIRED |
| curl works, `gh` absent | CLI unavailable — use API/curl routes |

### Credential state ledger (2026-12-04, verified)

- `.git/config` credential.helper holds a fine-grained PAT → **401 Bad credentials on /user, /repos, /issues; git push rejected** → TOKEN_EXPIRED. Do NOT retry.
- `gh` CLI: not installed; no other credential files (`~/.netrc`, `~/.git-credentials`, `~/.ssh` all absent).
- Owner-side (#756 session-5 note): pushes remain 0 because of **Contents:write 403** on the owner token too.
- ⇒ **all three publication channels (comment, push, artifact download) are auth-blocked** until a fresh PAT with `Contents: write` + `Issues: write` is provisioned.

## 2. FETCH (read) — THE STALE-NEGOTIATION LAW (discovered 2026-12-04)

`git fetch origin main` can return a **stale cached tip** while `git ls-remote` shows the true tip
(observed: fetch returned d7fe7c6c repeatedly; ls-remote showed main=ac5beb2cf; direct SHA fetch
rejected — server disallows SHA-in-want).

**Working law:** fetch the full refspec over protocol v0:

```bash
git -c protocol.version=0 fetch --no-tags origin "+refs/heads/*:refs/remotes/origin/*"
```

Then confirm: `git rev-parse origin/main` equals `git ls-remote origin refs/heads/main`.
**Never trust a single fetch's result; cross-check with ls-remote.** This explains the recurring
"origin 旧 ref" incidents recorded in MAINLINE_INTEGRATION_LEDGER.md.

## 3. PUBLISHING A COMMENT (when a valid token exists)

1. Prepare payload in `docs/pending_comments/<topic>.md` (concise, evidence-based, links to durable artifacts).
2. POST:
   `curl -s -X POST -H "Authorization: Bearer $T" https://api.github.com/repos/<o>/<r>/issues/<n>/comments -d "$(jq -n --arg b "$(cat payload.md)" '{body:$b}')"`
3. Capture returned `id` + `html_url` from the 201 response.
4. VERIFY: `GET .../issues/<n>/comments?per_page=5` → the new id must be present with matching body prefix.
5. Record in `docs/ENGINEERING_PUBLICATION_STATUS.md` (id, url, timestamp). Only then mark COMMENT_PUBLISHED.

**Duplicate prevention:** before POST, GET the last comments and check no comment by us with the
same title marker (e.g. `[MAIN-CODER][TWOAPP-9]`) exists; if one exists, skip.

**If POST fails:** classify per table above, save payload as PUBLICATION_PENDING, never invent a
success. Never create a new issue because commenting failed.

## 4. PUBLISHING COMMITS

- Push only after `auth_probe.sh` push line is OK.
- `git push origin main` then verify: `git ls-remote origin refs/heads/main` == local main SHA.
- Until then, the patch bundle is the publication vehicle: `scripts/patches_*/*.patch` +
  SHA256SUMS, refreshed with `git format-patch <remote-sha>..main -o scripts/patches_<name>/`
  after every landing wave.

## 5. RECOVERY FROM FAILED PUBLICATION (proved 2026-12-03/04, twice)

Sandbox odb can roll back; commit objects vanish; the worktree survives.
1. Never panic-delete. Check `git cat-file -t <sha>` for each lost SHA.
2. Patch bundles under `scripts/patches_*` + preserved untracked trees
   (`scripts/preserved_untracked_*/`) are the recovery source of truth.
3. Rebuild chain: `git -c protocol.version=0 fetch` (see §2) → `git checkout -B main origin/main`
   → `git am -3 scripts/patches_*/…patch` → cherry-pick any newer WIP snapshot → rebuild → wall.
4. Worktree rescue: `git add -A && git commit -m "WIP-PRESERVE …"` BEFORE any rebase (rule F6/F7).

## 6. LOCAL vs PUBLISHED EVIDENCE

Every artifact/report must carry one of: `LANDED_ON_LOCAL_MAIN`, `PUBLISHED_ON_REMOTE_MAIN`,
`COMMENT_PUBLISHED`, `PUBLICATION_PENDING`. A claim without the matching tag is a rumor, not knowledge.

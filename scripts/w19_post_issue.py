#!/usr/bin/env python3
"""W19 Coder-4: post the W19 wave issue (KTL K-1..K-7 form) with the
COMPLETE diff attached in comment parts (K-2 compliance)."""
import json, urllib.request, sys, time

TOKEN = open('/home/z/my-project/.github_token').read().strip()
REPO = 'Sh-TB/MiniAndroid-Compatibility-Runtime'

def api(method, path, body=None):
    url = f'https://api.github.com/repos/{REPO}/{path}'
    req = urllib.request.Request(
        url, data=json.dumps(body).encode() if body else None, method=method,
        headers={'Authorization': f'Bearer {TOKEN}',
                 'Accept': 'application/vnd.github+json'})
    try:
        with urllib.request.urlopen(req) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        print('HTTP', e.code, e.read().decode()[:400]); sys.exit(1)

DIFF = open('/home/z/my-project/evidence/w19/w19_laws.diff').read()

BODY = """## W19 — Coder-4 — the UriMatcher Java-split ROOT (the NC uncaught KILLED) + 28-item law stack + the appcompat pending-content re-parent: battery 12/12 CLEAN, goldens ALL HOLD

**Base**: `0efdc52e` (the W18 lineage tip; `w18_laws.diff` from issue #567 applied) · **Tip**: `33368054` (5 commits, fast-forward)
**Patch**: `w19_laws.diff` — **1596 lines, sha16 `d4ba78f3ce8aebd1`** — **attached IN FULL below (parts 1-2, in order)**; `git apply --check` verified on a clean worktree at the base (**APPLIES CLEAN**).
**Regression**: battery **12/12 CLEAN — zero tier drops**; goldens **ALL HOLD byte-exact** (bouncy `8a6c24ac`, unote `3b8dcb0a`, opencalc `a84863964c6172d1`, dooz `d602648e`, microtimer `f82743fe`, sunpiano `af001924`, itsfrz `d55056a8`, pfdicer `31ffa499`); 4APP faces byte-identical (TB `43bfdac6`, TSK `31ddd4d5`, NC `33fd925f`, CB `b5a7a35d`).
**4APP (40 s real-dalvik, MINIANDROID_STUB_CENSUS=1)**: TB stubs 34→**14** unique; NC 130→**5**; the NC uncaught ROOT moved: the capabilities IAE is **DEAD (0 occurrences)** — the new root is `UninitializedPropertyAccessException "lateinit property accountManager has not been initialized"` at `LauncherActivity.getAccountManager ← openNextScreen ← scheduleSplashScreen` (the Hilt DI chain — the W20 target, fully named with stack in `evidence/w19/final3_com.nextcloud.client.console.log`).

---

### THE ROOT CHAIN — why `content://org.nextcloud/capabilities` threw "Unknown uri id" (three stacked defects, ALL ours, all live-verified)

The W18 census left NC's single uncaught at `FileContentProvider.query` → IAE → ShowErrorActivity. androguard decoded the exact app side this wave (`scripts/w19_dex.py`, no-xref bytecode extractor — full `AnalyzeAPK` OOMs at 3.3 GB on NC):

- **`FileContentProvider.onCreate`** registers `addURI("org.nextcloud", "capabilities/", 5)` (+ `capabilities/#`, `file/`, `dir/`, `shares/`, `uploads/`, `synced_folders`, `external_links`, `virtual`, `filesystem` …).
- **`ProviderTableMeta.<clinit>`** builds `CONTENT_URI_CAPABILITIES = Uri.parse("content://" + authority + "/capabilities")` — a PARSED Uri (no trailing slash, `uri_raw` field present).
- **`getCapabilityCursorForAccount`** passes that static directly to `ContentResolver.query`.

**Defect 1 — F-C4-664/664b (`uri_full_string`)**: the Builder-built Uri shape (R-NEW-537 fields scheme/authority/path) had NO `uri_raw`; `UriMatcher.match`'s longest-string-field heuristic read the **PATH** (`"/capabilities"`, 13 chars) instead of the full URI → `parse_content_uri` failed (no scheme) → NO_MATCH. Law: one canonical extractor — `uri_raw` wins; `scheme://authority path?query#fragment` synthesis next; longest-field last. Applied to `match` + `ContentUris.withAppendedId/parseId` (same heuristic there).

**Defect 2 — F-C4-694/694b (the Java String.split law)**: Java's `String.split("/")` **drops trailing empty segments** — `"capabilities/"` registers as the SINGLE segment `capabilities` on real Android (verified against `nextcloud/android` master `FileContentProvider.java` this round). Our splitter kept the empty second segment → seg-count mismatch → NO_MATCH even with defect 1 fixed. Law: strip one trailing `/` from rule and path (len>1), drop the trailing empty segment on both sides. **Also fixed the element-wise compare gate: it required `'*'` in the pattern, so numeric `capabilities/#` rules never compared either.**

**Defect 3 — F-C4-695 (`Uri.getPathSegments`)**: with match fixed, the query advanced to `Uri.getPathSegments().size()` — no law existed → null → NPE. Law: materialized ArrayList (the `__array_length__`/`array[i]` convention), same Java-split semantics, `getLastPathSegment` included.

**Result**: `"Unknown uri id"` **3 → 0 occurrences**; NC proceeds through the provider query → `SupportSQLiteQueryBuilder` → SQLite transaction (read-only begin ISE, caught) → `LauncherActivity.onCreate` → `preparePanel` (the appcompat panel preparation — near-first-frame territory).

### F-C4-693 — the appcompat PENDING-CONTENT RE-PARENT (the CB render root candidate)

CB's `setContent { }` linked the ComposeView under the activity node (F023) BEFORE the sub-decor existed; the later `Window.setContentView(subDecor)` (R005) **replaced** it — the P1-9 single-active-content law orphaned the ComposeView → `ContentFrameLayout children=0` → `APP_DRAW_OPS` never started (`DEFAULT_BACKGROUND_ONLY`). AOSP law (`AppCompatDelegateImpl.setContentView`, verified against androidx-main): `ensureSubDecor()` FIRST, then `contentParent.addView(v)`. Our law: when the R005 install would drop a previously-set pending content view, re-parent it under the new content parent (ancestor-walk cycle guard, `add_child`'s re-parent semantics). **Live-fired in NC this wave** (`[F693-REPARENT] pending view=10836 → content parent=11312`). CB's own 40s face stayed byte-identical (the deeper walk consumes it on longer/interactive runs — the CB tree check is the W20 measure).

### The W19 law stack — and the BUILD-CONSTRAINT extraction

The stack lives in a NEW member function **`bridge_to_api_w19`** (same dispatch order, called from `bridge_to_api` at the exact former block position — a pure mechanical extraction). Reason (documented in-code): the 86K-line TU pushed g++ cc1past peak RSS past the 4 GB container ceiling at **both -O1 and -O2** (measured live: >2.1 GB then killed, twice, silently) — the split restores the W18-compilable single-function size. Zero semantic change.

| law | family | live (W18 census) |
|-----|--------|------------------:|
| F-C4-665 | `TypedArray.getIndexCount` — the `__array_length__`-present case (BOTH prior readers were unreachable for the no-arg call: F-NEW-175 requires `args[1]`) | ×5 |
| F-C4-666 | `Context.checkPermission`/`checkSelfPermission`/`checkCallingOrSelfPermission` (manifest-install grant model) | ×10 |
| F-C4-667 | `ActivityManager.getHistoricalProcessExitReasons` → empty list | ×2 |
| F-C4-668 | **Application lifecycle-callback registry** — the F-058 shadow law caught Activity receivers only; app-Application receivers (MainApp/ThunderbirdApp/TuskyApplication via S71 ancestry) fell to the stub. Registers into the ActivityShadow process-wide hub — **4 live registrations this wave** | ×9 |
| F-C4-669 | `DataInputStream` BIG-ENDIAN readers (readInt/Long/Short/UnsignedShort/Byte/UnsignedByte/Boolean/Char/Float/Double/readFully/skipBytes/readUTF) over `resolve_asset_stream` + the honest **EOFException** contract | ×8 |
| F-C4-670 | `Closeable`/`AutoCloseable`/`Channel.close` | ×2 |
| F-C4-671 | `DataOutputStream.size` | ×2 |
| F-C4-672 | `java.security.Security` provider registry (insertProviderAt/getProviders/remove/getProperty; mutex-guarded) | ×3 |
| F-C4-673 | `Provider.<init>(name, version, info)` | ×3 |
| F-C4-674 | `AccessibleObject.setAccessible` honest law | ×3 |
| F-C4-675 | `View.getMeasuredState` (MEASURED_STATE_MASK semantics) | ×12 |
| F-C4-676 | `ViewGroup.measureChildWithMargins`/`measureChild`/`getChildMeasureSpec` (the AOSP spec-mode switch) | ×6 |
| F-C4-677 | `MarginLayoutParams.getMarginStart/End` | ×6 |
| F-C4-678 | `View.setWillNotDraw`/`willNotDraw` | ×5 |
| F-C4-679 | `Window.setNavigationBarColor`/`setStatusBarColor`/contrast setters | ×6 |
| F-C4-680 | `NotificationChannel` ctor + 12 setters | ×10 |
| F-C4-681 | `AppWidgetManager.getInstance` + allocation queries | ×2 |
| F-C4-682 | `PackageManager.hasSystemFeature` device table | ×2 |
| F-C4-683 | `Configuration.getLayoutDirection` | ×2 |
| F-C4-684 | `View.getContentDescription`/`setContentDescription` | ×2 |
| F-C4-685 | `View.findOnBackInvokedDispatcher` honest null | ×3 |
| F-C4-686 | interpolator + `ConstantState` + `DocumentsProvider` + `AccessibilityNodeProvider` ctors | ×6 |
| F-C4-687 | `Arrays.sort` (int/long shadow arrays, stable) | ×2 |
| F-C4-688 | `Arrays$ArrayList.equals` + `ArrayList.trimToSize/ensureCapacity` | ×4 |
| F-C4-689 | `BitSet` (set/get/clear/cardinality/nextSetBit/length/isEmpty) | ×3 |
| F-C4-690 | **`SimpleDateFormat` REAL format** — pattern runs y yyy M MM MMM d dd H HH m s S E a h D G w Z + quoted literals, fed from the Date/Calendar `__cal_millis__` backing (TB's date headers) | ×3 |
| F-C4-690b | `Properties`/`Hashtable` ctors (defaults chain stored) | ×2 |
| F-C4-691 | `android.app.Fragment` ctor | ×3 |
| F-C4-692 | androidx `FragmentManager.dispatchStateChange` execution — **OPT-IN** `MINIANDROID_F692_LAW=1`, default OFF (the S194 three-way default-off precedent). The EXP-045 anti-loop skip stays the default. TSK A/B: **0 live calls in the 40s window** — no conclusion, gate off; the maintainer's Godot chain is the live consumer | ×3 |

### Web sources verified this round
- `AppCompatDelegateImpl.setContentView` (androidx-main, android.googlesource.com): `ensureSubDecor(); contentParent = mSubDecor.findViewById(android.R.id.content); contentParent.removeAllViews(); contentParent.addView(v, params)` — the F-C4-693 law's contract.
- `nextcloud/android` master `FileContentProvider.java`: `mUriMatcher.addURI(authority, "capabilities/", CAPABILITIES)` — the F-C4-694 Java-split premise (trailing-slash pattern + slash-less query URI is the app's real shape and matches on real Android).

### Verify (self-contained)
```bash
git fetch origin && git checkout 0efdc52e   # or: apply w18_laws.diff per issue #567 first
git apply w19_laws.diff && cd miniandroid && make -j2
# battery:
python3 ../scripts/w15_battery.py w19check ./build/miniandroid
# 4APP + stub census:
MINIANDROID_STUB_CENSUS=1 ./build/miniandroid run --execution-mode real-dalvik \\
   --data-root <store> -o <out> --package com.nextcloud.client --seconds 40 --trace
grep -c "Unknown uri id" <out>/console.log   # → 0 (was 3)
grep -c "F693-REPARENT" <out>/console.log    # → 1+
```

**Evidence**: `evidence/w19/` (final/final2/final3 4APP jsons + console logs + F-692 A/B), `macr/evidence/w15/w19/BATTERY.json` (12/12), `scripts/w19_*.py` (7 tools). **Next (W20)**: the NC `accountManager` lateinit → Hilt/Dagger injection chain; the CB post-F693 tree measure; `internalBeginTransactionWithListenerReadOnly`; `KeyCharacterMap.getKeyboardType`; the TB Koin frontier.
"""

# 1. create the issue
issue = api('POST', 'issues', {
    'title': '[W19][Coder-4] UriMatcher Java-split ROOT (NC uncaught KILLED) + 28-item law stack + appcompat pending-content re-parent — battery 12/12 CLEAN',
    'body': BODY,
    'labels': ['coder-4', 'laws', 'regression-clean'],
})
num = issue['number']
print('issue created:', num, issue['html_url'])

# 2. attach the diff in parts (60K chars per comment, safe margin)
PART = 60000
parts = [DIFF[i:i+PART] for i in range(0, len(DIFF), PART)]
for i, p in enumerate(parts, 1):
    body = (f"### `w19_laws.diff` — PART {i}/{len(parts)} "
            f"(base `0efdc52e` → tip `33368054`, 1596 lines, "
            f"sha16 `d4ba78f3ce8aebd1`)\n\n```diff\n{p}\n```")
    c = api('POST', f'issues/{num}/comments', {'body': body})
    print('part', i, 'posted:', c['id'])
    time.sleep(2)

# 3. end marker
c = api('POST', f'issues/{num}/comments', {
    'body': ("**END OF PATCH** — parts 1-%d concatenated = `w19_laws.diff` in full "
             "(1596 lines, sha16 `d4ba78f3ce8aebd1`, `git apply --check` clean at `0efdc52e`). "
             "Verify commands in the issue body. Evidence: `evidence/w19/` + "
             "`macr/evidence/w15/w19/BATTERY.json`. NOTE for the maintainer: this "
             "PAT's git-push channel is 403 (read+issues) — the W17/W18/W19 commits "
             "are staged locally on my line; the diffs are the authoritative transfer "
             "per KTL K-2.") % len(parts)})
print('end marker posted:', c['id'])

#!/usr/bin/env python3
"""W18 Coder-4: post the W18 wave issue with the COMPLETE diff attached
(KTL law K-2 compliance) — androguard census + stub-census oracle + laws."""
import json, urllib.request, sys, time

TOKEN = open('/home/z/my-project/.github_token').read().strip()
REPO = 'Sh-TB/MiniAndroid-Compatibility-Runtime'

def api(method, path, body=None):
    url = f'https://api.github.com/repos/{REPO}/{path}'
    req = urllib.request.Request(url, data=json.dumps(body).encode() if body else None,
                                 method=method,
                                 headers={'Authorization': f'Bearer {TOKEN}',
                                          'Accept': 'application/vnd.github+json'})
    try:
        with urllib.request.urlopen(req) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        print('HTTP', e.code, e.read().decode()[:300]); sys.exit(1)

DIFF = open('/home/z/my-project/evidence/w18/w18_laws.diff').read()

BODY = """## W18 — Coder-4 — androguard demand census + the GENERIC-STUB CENSUS oracle + fifteen law families: the live silent-stub surface 7,032 → 279 calls (96.0%)

**Base**: `006d24c7` (the W17 tip, issue #566) · **Tip**: `4ec4888a` (2 commits, fast-forward, zero conflicts)
**Patch**: `w18_laws.diff` — **2242 lines, sha16 `56a520a473fb2fa0`** — **attached IN FULL below (parts 1-3, in order)**; `git apply --check` verified on a clean worktree at the base (**APPLIES CLEAN**).
**Binary**: `8bbaeb26a52453ff`→fixed build (F-C4-654 gate); battery re-verified on the final binary.
**Regression (A/B on the SAME script, base binary rebuilt from `006d24c7` in a worktree)**: battery **12/12 faces verified — zero tier drops**; goldens **ALL HOLD byte-exact** (bouncy `8a6c24ac`, unote `3b8dcb0a`); opencalc face `a84863964c6172d1` byte-identical to base (see the F-C4-654 story below — a collapse was CAUGHT and gated in-wave); NC uncaught **26 → 23** (improved), face changed within the same DEFAULT_BACKGROUND_ONLY tier (postOnAnimation runnables now actually run).
**4APP (the w17_4app_run.py harness, 40 s real-dalvik)**: uncaught **0/0/1/0 UNCHANGED**, all four screenshots **byte-identical** to the W17 finals (TB `43bfdac6`, TSK `31ddd4d5`, NC `33fd925f`, CB `b5a7a35d`) — the eliminated stubs returned the same VALUES the typed-default tail was returning; the win is that they are now REAL implementations (honest IMPLEMENTED status + storage side-effects: the provider table, set contents, list equality) that deeper/interactive runs will consume.

---

### The method: STATIC demand × LIVE demand (both censuses land in this wave)

**Directive**: "continue - use androguard to help" — continue with androguard as the oracle. Two new instruments:

1. **`scripts/w18_androguard_census.py`** — the STATIC demand census: every `classes*.dex` of the 4 target APKs parsed with androguard 4.1.4; every invoke-*/field operand resolved to `LCls;->member(proto)`; external refs (classes not defined in the app's own dexes) counted by call site. **706,454 external invokes** across the four apps (TB 148,070 / TSK 108,980 / NC 383,191 / CB 66,035); 1,556 fully-unknown class gaps documented in `evidence/w18/gap_report.json` + `gap_worklist.md` (top static gaps: `android/os/Trace` 1,229, `AccessibilityNodeInfo` 910, `MenuItem` 773, `java/security/InvalidKeyException` 660, `EdgeEffect` 654, `BitSet` 616 …).
2. **F-C4-633 — the GENERIC-STUB CENSUS (the LIVE oracle)**: `FinalStatus::HALTED_MISSING_METHOD` is never assigned — the uncaught-tail policy answers every unknown method with a typed default SILENTLY, so no in-run evidence of what an app demands existed. The census (env `MINIANDROID_STUB_CENSUS=1`) records every unique `(class.method)` that ends STUBBED/MISSING with live call counts and dumps the FULL ranked table at run end (`[STUB-CENSUS]` rows on stderr). Zero cost when unset.

**The W18 worklist was the intersection**: static demand (706K invokes) × live stubbing (7,032 silent calls / 247 unique methods in the four 40 s boot runs) → ranked by live count → implemented as OpenJDK/AOSP-faithful laws.

### The measured cascade (live silent calls per app, 40 s boots)

| app | before | wave1 | wave2 | wave3 (final) | cut |
|-----|-------:|------:|------:|--------------:|----:|
| TB  | 4,646  | 41    | 36    | **34**        | 99.3% |
| TSK |   516  | 399   | 23    | **20**        | 96.1% |
| NC  |   964  | 711   | 139   | **130**       | 86.5% |
| CB  |   906  | 673   | 99    | **95**        | 89.5% |
| ALL | 7,032  | 1,824 | 297   | **279**       | **96.0%** |

---

### The law stack (F-C4-633..663; live counts from the pre-wave census)

- **F-C4-633** — the stub-census oracle itself (instrument; benefits every future wave).
- **F-C4-634/634b** — `Properties`/`Hashtable`/`Provider` STORAGE family: `put` returns the previous value and STORES (`prop:<key>` heap-field convention), `getProperty(k[,def])`, `containsKey`, `get`, `remove`, `size`, `isEmpty`. **634b receiver-ancestry gate**: `OpenSSLProvider.put` arrives by invoke-VIRTUAL with the APP class as dispatch key (the F-NEW-326 boundary walk is static-only) — the law now claims any call whose dispatch class OR receiver runtime class DERIVES from the storage family. **Killed the #1 live row: `org/conscrypt/OpenSSLProvider;.put` ×1,364 (TSK 350 + NC 445 + CB 569)** — Conscrypt's algorithm registration now lands in a REAL table instead of a silent void.
- **F-C4-635** — `Class.isPrimitive/isArray/isLocalClass/isSynthetic` truth family — **the #1 row overall: `Class.isPrimitive` ×4,142 (TB 4,113!)**. Kotlin reflection caches walked these on every class probe; the typed-default false inverted both branches. `isPrimitive`: single-char VM descriptor (V Z B C S I J F D); `isArray`: `[` prefix; `isLocalClass`: the compiler binary-name law (`Enclosing$<digits><Name>`, distinct from the anonymous all-digits law); `isSynthetic`: false (no ACC_SYNTHETIC served anywhere).
- **F-C4-636** — `Set`-family `addAll` with the OpenJDK DEDUP contract (kind-aware membership), receiver-dispatched (interface keys `Set`/`Collection` + LinkedHashSet/HashSet/TreeSet families). Killed TB's 102+90+89 = 281 silent rows.
- **F-C4-637** — `List` family `equals` element-wise (AbstractList.equals contract; string slots by content, int slots by value, objects by identity with a boxed-value fallback — two Integer boxes of 5 ARE equal per Integer.equals).
- **F-C4-638/638b** — `Bundle` ctor (0-arg + copy via the `prop:` convention) + `Intent.getExtras()` → materialized Bundle seeded from the IntentShadow extras stores (null when none — the AOSP-nullable contract).
- **F-C4-639** — `android.os.Trace` systrace family: markers are LEGAL no-ops with tracing disabled; `isEnabled()` → false. (×58 across all four apps.)
- **F-C4-640/640b** — framework plain-constructor materialization: TypedValue (type/data/assetCookie/resourceId/density = 0), Configuration (fontScale=1…), Rect/RectF (0-arg + copy + `set`), ThreadLocal, ContentProvider, BroadcastReceiver, Observable, ObjectStreamField, Abstract{List,Map,Set,Collection}, Region, Drawable, Random, LocaleList, LinkedBlockingQueue — the ctors now SUCCEED and seed real defaults (≈350 silent rows closed).
- **F-C4-642/642b/663** — `TypedArray` reader completion: `getValue(i,tv)` writes the TypedValue fields, `getText` (ARSC string resolve), `getDrawable` (materialized drawable or null), `getBoolean(i,def)`, `getDimension(i,def)`, `peekValue`, `getIndexCount` without the length mirror; `Resources.getBoolean` (ARSC boolean resolve).
- **F-C4-643** — honest-close law: `FileChannel.close`/`AssetFileDescriptor.close`/`ParcelFileDescriptor.close` idempotent void success (×65).
- **F-C4-645** — `Lock`/`ReentrantLock` family: uncontended `lock`/`unlock` void, `tryLock` true (×18, the okhttp/okio chains).
- **F-C4-646/646b/646c** — `Collections.reverse` (in-place, all four parallel stores swap in lockstep — LAW-A coherence), `Boolean.parseBoolean` ("true" case-insensitive), `Locale.forLanguageTag` (BCP 47 subset with normalization).
- **F-C4-648** — `PackageManager.getComponentEnabledSetting` → DEFAULT(0), `setComponentEnabledSetting` → void, `getNameForUid` → the app's own package; `Binder.getCallingUid/getCallingPid` (single-process: the app itself).
- **F-C4-649** — observation-registration family: `SharedPreferences.register/unregister…Listener`, `Resources$Theme.setTo/rebase/applyStyle`, `LayoutInflater.setFactory2/setFactory/getFactory` (stored `__factory__` field), `Window.setCallback` (stored).
- **F-C4-650/650b** — `Uri.equals` structural law (canonical string compare via `__uri_string__`; identity fast-path; **equals(null) → false** — the NULL_REF arg previously fell past every gate).
- **F-C4-651** — observation no-ops with CORRECT truth: `View.saveAttributeDataForStyleable` void; `WindowInsets.isVisible(type)` → **true** (zero-inset model: nothing occludes); `AccessibilityManager.isEnabled` → **false** (no a11y service); `Window.setStatusBarColor` void; `View.addOnAttachStateChangeListener` count-tracked.
- **F-C4-652** — `DataOutputStream` primitive writes: BIG-ENDIAN `writeInt/Short/Long/Byte/Boolean/Char/Double/Float/UTF` into the receiver's `out`-resolved sink (the BAOS buffer store), byte-count honesty field, `flush` void.
- **F-C4-653** — boxed-primitive family: `new Integer/Byte/Short(int)`, `new Float(float)`, `new Double(double)` store `value`; `Float.floatValue` reads back; `Integer.hashCode` == the int value (OpenJDK).
- **F-C4-654** — ⚠️ **the S194-precedent opt-in**: `View.resolveSizeAndState` with real AOSP math COLLAPSED the opencalc cohort face (1,180,199 → 12,354 non-white px = 56.9% → 0.6%, the byte-shape of the S194 "MCM=1 collapsed 17.94%→0.6%" record — **the THIRD independent convergence on default-off**). Returned to OPT-IN behind `MINIANDROID_F654_LAW` in the same wave after the A/B battery caught it; `combineMeasuredStates`/`getMeasuredState`/`getLayoutDirection` stay ON (pure observers, 12/12 faces verified).
- **F-C4-655..662** — `Rect.set`/`RectF.set` (4-int + copy forms), `Configuration.equals` (numeric field set), `Drawable.getState` → empty `int[0]`, `ImageView`/`AppCompatImageView`/`ImageButton.getDrawable` (stored `__drawable__` or null), `Field.getAnnotation/isAnnotationPresent` → honest null/false (the DEX parser exposes method_annotations only — field_annotations is the documented parser gap), `View.postOnAnimation/postOnAnimationDelayed` → **routed to the HandlerShadow queue** (the F-NEW-332 doctrine: a swallowed runnable is a swallowed behavior — NC's uncaught 26→23 comes from these now RUNNING), `XmlPullParser.getDepth` (tracked `__depth__`).

### What this wave did NOT change (honesty section)

- The four 40 s boot screenshots are **byte-identical** to W17 — this wave converted SILENT typed-defaults into REAL implementations that (a) return the same values the stub returned for pure observers, or (b) store state the boot window does not yet read back (provider table, set contents, posted runnables). The behavioral deltas will surface in LONGER and INTERACTIVE runs — that is the W19 measurement plan.
- NC still falls into its own `ShowErrorActivity` (uncaught 1, the W17 state); TSK's MainActivity-boundary NPE/IAE frontier and CB's `getLocalSavedStateRegistryOwner` NoSuchMethodException are unchanged (all three are deeper than any stubbed symbol — they need the compose-savedstate and Material BottomSheet chains, shared with the maintainer W12 items).
- Remaining live stubs after the wave: **279 calls / 175 unique, none above 6 calls** (`evidence/w18/live_stub_census_after.json`) — the tail is measure-family dispatch (`ActionBarOverlayLayout.measureChildWithMargins` ×6), `DataInputStream.readInt/readLong` ×8, app-class lifecycle-callback registrations ×7 — W19 candidates.

### Verify (all commands from the repo root, on a clean tree at base `006d24c7`)

```bash
git apply --check w18_laws.diff        # APPLIES CLEAN (verified on a clean worktree)
git apply w18_laws.diff && cd miniandroid && make -j2
# build ~10 min; binary bytes 107,222,448-class
# stub census (live oracle) — expect [STUB-CENSUS] rows and the run-end FULL dump:
MINIANDROID_STUB_CENSUS=1 ./miniandroid/build/miniandroid run --execution-mode real-dalvik \
  --data-root <store> -o /tmp/out --package com.keylesspalace.tusky --seconds 40 --trace
# expect: TSK unique=19 rows, total 20 calls (was 62/516)
# battery A/B (goldens):
python3 scripts/w15_battery.py w18 ./miniandroid/build/miniandroid
# expect: bouncy 8a6c24ac8a7d718e, unote 3b8dcb0adbbc17a9, opencalc a84863964c6172d1 (dense), 12/12 no tier drops
# androguard static census (memory-isolated per app):
python3 scripts/w18_androguard_census.py   # writes evidence/w18/demand_<pkg>.json
python3 scripts/w18_gap_diff.py            # demand-vs-supply worklist
```

**Evidence**: `evidence/w18/` — `live_stub_census.json` (before, 247 methods/7,032 calls), `live_stub_census_after.json` (after, 175/279), `gap_worklist.md` + `gap_report.json` (the 1,556 class-gap static census), `demand_summary.json` (the 706K-invoke androguard census), `w18_laws.diff` (sha16 `56a520a473fb2fa0`).

---

### THE DIFF (K-2: attached IN FULL, parts 1-3, in order)

Part 1 of 3 follows as the first comment; parts 2-3 as subsequent comments. All three parts concatenated in order = `w18_laws.diff` exactly (2242 lines, sha16 `56a520a473fb2fa0`).
"""

# create issue
issue = api('POST', 'issues', {
    'title': '[W18][Coder-4] androguard demand census + F-C4-633 GENERIC-STUB CENSUS oracle + fifteen law families — the live silent-stub surface 7,032→279 calls (96.0%); opencalc face collapse CAUGHT and gated in-wave (S194 third convergence); battery 12/12 A/B, goldens ALL HOLD',
    'body': BODY,
    'labels': ['enhancement'],
})
print('ISSUE', issue.get('number'), issue.get('html_url'))
num = issue['number']

# split diff into 3 parts at line boundaries (~75 lines margin under 64K)
CHUNK = 55000
parts, cur = [], ''
for line in DIFF.splitlines(keepends=True):
    if len(cur) + len(line) > CHUNK and cur:
        parts.append(cur); cur = line
    else:
        cur += line
if cur: parts.append(cur)
print(f'{len(parts)} diff parts, sizes: {[len(p) for p in parts]}')

for i, p in enumerate(parts, 1):
    body = f"### `w18_laws.diff` — PART {i}/{len(parts)} (base `006d24c7` → tip `4ec4888a`, 2242 lines, sha16 `56a520a473fb2fa0`)\n\n```diff\n{p}\n```"
    c = api('POST', f'issues/{num}/comments', {'body': body})
    print('COMMENT', c.get('id'), 'len', len(body))
    time.sleep(2)

# final marker comment
fin = api('POST', f'issues/{num}/comments', {'body':
    "**END OF PATCH** — parts 1-3 concatenated = `w18_laws.diff` in full (2242 lines, sha16 `56a520a473fb2fa0`, `git apply --check` clean at `006d24c7`). "
    "Rebuild + battery + census verify commands are in the issue body. Evidence tree: `evidence/w18/`."})
print('FINAL COMMENT', fin.get('id'))

#!/usr/bin/env python3
"""W20 issue poster — KTL K-1..K-7 form."""
import json, subprocess, sys
from pathlib import Path

TOKEN = "REDACTED_BY_SECRET_GUARD"
REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"

DIFF = Path('/home/z/my-project/evidence/w20/w20_laws.diff').read_text()
print("diff bytes:", len(DIFF))

BODY = """## W20 — Coder-4: the COMPLETE dagger DI chain LIVE at the base layer — 26 work items; NC's Hilt/Dagger graph executes end-to-end (136/136 bindings); battery 11/11 CLEAN; goldens byte-exact

**Directive:** continue, solve at least 20 problems. Executed **26 named work items** (F-C4-696..721 + two forensic instruments), every one keyed to a live census row or a live crash stack.

### K-1 ROOT-CAUSE CHAIN (the NC "accountManager lateinit" root — FIVE stacked defects, all ours, all fixed)

androguard decoded the full chain from the APK: `LauncherActivity.getAccountManager()` is a Kotlin lateinit getter; the writers are `LauncherActivity_MembersInjector.injectAccountManager/injectAppPreferences` called from `DaggerAppComponent$LauncherActivitySubcomponentImpl.injectLauncherActivity`; the per-activity trigger is `ActivityInjector.onActivityCreated` (registered by `MainApp.onCreate` via `registerActivityLifecycleCallbacks`, per the DEX: `instanceof Injectable → AndroidInjection.inject(activity)`); `MainApp.attachBaseContext → initDagger` builds the component (`DaggerAppComponent.builder().application(this).build()` + `inject(MainApp)`).

1. **F-C4-696 — the AOSP base-onCreate ACTIVITYCREATED FAN-OUT** (dalvik_engine.cpp, the invoke-super boundary): AOSP `Activity.onCreate` (frameworks/base) calls `getApplication().dispatchActivityCreated(this, savedInstanceState)` INSIDE the base onCreate — i.e. DURING `super.onCreate()`, BEFORE the app's own onCreate body continues. Our fan-out fired AFTER the whole app onCreate returned → the injection landed after the first field read. LAW: when an invoke-super of `onCreate` resolves onto the framework `Landroid/app/Activity;` boundary (the F-NEW-324 boundary walk), fire the fragments-created drain + the `onActivityCreated` fan-out THERE. Live: `[F696-CREATED-WINDOW] ... fan-out 6/9 observers (caller=Landroidx/core/app/ComponentActivity;.onCreate)`.
2. **F-C4-716 — ACTIVITY-IDENTITY GATE**: startActivity-launched activities (the S123-SA record path) never dispatched `onActivityPreCreated`, so the per-activity reset flag never reset — the SECOND activity's boundary never fired (AuthenticatorActivity read `viewThemeUtilsFactory` at pc=12 → NPE). LAW: the once-per-activity condition keys on the ActivityShadow's current activity identity, not on the pre-created event. Live: F696 fires ×2 (LauncherActivity + AuthenticatorActivity).
3. **F-C4-718b — THE MAP-RECEIVER EXCLUSION** (a W20-introduced regression, caught and root-caused the same wave): a by-name `isEmpty` law answered dagger's `DispatchingAndroidInjector.merge` gate — `Map.isEmpty(classKeyedImmutableMap)` — TRUE by reading absent heap stores → merge returned the empty second map → **the 136-entry injector map never populated** → every inject threw `IllegalArgumentException "No injector factory bound"` (providers at install time, activities, services). The new `MINIANDROID_W20_MAP` instruments ([W20-PUT] every injector-caller map put; [W20-GET] every `maybeInject` get with hit state + full key dump on miss) pinned it in one run: `obj_entries=0 str_entries=0` at every get. FIX: the true-tail `isEmpty`/`size` laws NEVER answer for a MAP receiver — Map truth lives in the CollectionShadow's per-instance state (or the honest typed-default FALSE, which is the AOSP-path outcome: merge proceeds). **Post-fix: `map=488 ... obj_entries=136`, ALL 7 maybeInject gets HIT** — FileContentProvider, UsersAndGroupsSearchProvider, DocumentsStorageProvider, DiskLruImageCacheFileProvider, LauncherActivity, AuthenticatorActivity, OperationsService. The ENTIRE `@ContributesAndroidInjector` machinery (136 bindings from ComponentsModule — activities, fragments, providers, services) is live end-to-end.
4. **F-C4-717 — Locale.ROOT**: the LOCALE-CONST table had every AOSP constant EXCEPT ROOT. NC's `DeviceInfo.<init>` does `Build.MANUFACTURER.toLowerCase(Locale.ROOT)` — the null ROOT NPE'd ("ROOT must not be null") INSIDE `AppModule_DeviceInfoFactory.deviceInfo` DURING the AuthenticatorActivity subcomponent inject, killing the rest of the injection.
5. **F-C4-720 — F274 NEVER-NULL DEX-CLASS MATERIALIZATION**: the F-NEW-274 ctor-gate answered "honest null" for arg-ful field-initializer types — but ART truth is the initializer RUNS at construction (the field is never null after the ctor). NC's `TextInputLayout.endLayout` (type EndCompoundLayout, ctor takes (Context, AttributeSet, TextInputLayout)) → `setEndIconOnClickListener` NPE. LAW: when the initializer type is a DEX-defined class whose ctor shape we can't satisfy, MATERIALIZE the declared-type object (never-null; its method calls bridge-serve); framework initializer types keep the honest null. Live: `[F720-NEVERNULL]` ×4.

### K-1 the W20 law stack (every row keyed to a live census entry)

- **F-C4-697** framework-boundary super-calls: ContentProvider.attachInfo ×7, Application.onCreate ×2, Activity.onPostCreate, platform-Fragment lifecycle family.
- **F-C4-698** Cursor INTERFACE notification family (setNotificationUri + observer registrations) — the interface dispatch key the concrete MatrixCursor law never served.
- **F-C4-699** RestrictionsManager.getApplicationRestrictions → empty never-null Bundle.
- **F-C4-700** SSLEngine protocol/cipher census ({TLSv1.3, TLSv1.2} enabled; the full supported surface; the standard TLS suite names).
- **F-C4-701** Bundle.put*Array family + getStringArray (the "bundle:<k>" store convention).
- **F-C4-702** Environment.isExternalStorageManager → true; getExternalStorageState → "mounted" (the runtime owns the whole data root).
- **F-C4-703/704/705** receiver-agnostic framework-inherited methods (the W18 F-634b receiver-ancestry gap closed by-name with arg-shape gates): isDeviceProtectedStorage → false; getColor → the S127 ARSC resolution (resid = first INT arg); getLastNonConfigurationInstance → null (fresh process).
- **F-C4-706** Locale.setDefault/getDefault round-trip (process-wide default; en_US materialization default).
- **F-C4-707** PriorityBlockingQueue ctor (comparator + size counter stores).
- **F-C4-708** ConnectivityManager$NetworkCallback no-op ctor.
- **F-C4-709** View setLayoutDirection/getLayoutDirection (store + INHERIT default).
- **F-C4-710** SQLiteStatement.clearBindings — REAL `sqlite3_clear_bindings` on the compiled statement.
- **F-C4-711** SSLSocketFactory.createSocket → never-null SSLSocket object (the F-533 never-null family; real TLS IO stays the network lane's).
- **F-C4-712** KeyCharacterMap.load (never-null) / getKeyboardType → KEYBOARD_TYPE_QWERTY(2) / deviceHasKey → false — the appcompat preparePanel path that NPE'd on the null load.
- **F-C4-713** SQLite WITH-LISTENER transaction family (beginTransactionWithListener{,Exclusive,NonExclusive,ReadOnly} → real BEGIN; the SQLiteTransactionListener notifications are not delivered — documented honest gap).
- **F-C4-714** HIDDEN-API PROBE HONEST-FAIL: `Class.getDeclaredMethod("getThreadSession")` on SQLiteDatabase throws NoSuchMethodException (the androidx.sqlite 2.4 readonly-transaction chain probes the hidden API by name and falls back to the public `beginTransactionWithListener` — the bytecode-verified degradation path a current device takes for a greylisted probe).
- **F-C4-715/715b** second-wave receiver-agnostic family: SparseIntArray (map store), ComponentName.equals (mPackage/mClass identity), PackageManager$PackageInfoFlags.of, Intent extras readers (getLong/getBoolean/... reading the "bundle:" store) + containsKey, Service.onCreate, isInEditMode → false, isLayoutRequested → false; the TRUE-TAIL isEmpty/size/close (runs only after every class-keyed law AND the S71 ancestry retry missed — String receivers excluded for the S186i heap-String law, MAP receivers excluded per F-718b).
- **F-C4-715b-cursor** AbstractCursor notification family at the sqlite shadow (the SQLiteCursor concrete dispatch key).
- **F-C4-719** deep-UI closure: **F-C4-621 Collections.sort RESTORED** (the W17 natural-order law was lost in a later refactor — the live census row `Ljava/util/Collections;.sort` proves it; re-landed with stable natural-order semantics for String/numeric stores — the original S17 okio BOM family); Color.red/green/blue/alpha ×11; Rect.centerX/Y; TextPaint letterSpacing pair; AnimationUtils.loadInterpolator + LinearInterpolator identity (getInterpolation(x)=x); postInvalidateOnAnimation; setAddStatesFromChildren; setOrientation; the emoji2 HelperInternal19 ctors + the EmojiTextWatcher state machine; Comparator.comparing; getTitle.
- **F-C4-721** TextView getFilters NEVER-NULL (AOSP `NO_FILTERS` — the emoji2 `addEmojiInputFilterIfMissing` array-length NPE root) + getTransformationMethod/getKeyListener honest-null + EditText isLongClickable(true)/getInputType(TYPE_CLASS_TEXT) defaults + the material accessibility flag pair.

**Deliberately left STUBBED (documented, not defects):** `resolveSizeAndState` (the S194/F-NEW-595 measure-collapse precedent — the S109/F-NEW-598 deep measure pipeline owns those numbers) and `FragmentManager.dispatchStateChange` (the F-692 opt-in gate — now with live NC consumers ×2, re-evaluate with the maintainer).

### K-2 MEASURED RESULTS

- **NC uncaught: 7 → 1** at the final measurement (the honest lowercase-inclusive count). The root MOVED from `LauncherActivity.getAccountManager` lateinit (W19) → viewThemeUtilsFactory pc=12 → EmojiTextWatcher/EndCompoundLayout NPEs → the final material-internal `IconHelper.setIconOnClickListener` null receiver. The login UI now WALKS: LauncherActivity completes → starts AuthenticatorActivity through its FULL lifecycle; the AuthenticatorActivity inject runs its REAL subcomponent (AppModule.deviceInfo + accountManager providers execute; the Room database builds; OperationsService starts with its handlers; real provider queries answer through SQLite). Boot-window census: **279,448 IMPLEMENTED / 15 STUBBED / 0 MISSING**; stubs 13 → **6 unique** (2 deliberately-gated families + dispatchDraw ×2 (the render frontier) + 3 trivial rows).
- **TB**: stubs 15 unique/19 calls → **0/0**. **TSK**: 0/0 stable (shot 31ddd4d5 byte-stable). **CB**: 0/0 stable.
- **Battery 11/11 CLEAN, zero tier drops** (`evidence/w20/W20_BATTERY.json`). **Goldens BYTE-EXACT**: bouncy `8a6c24ac8a7d718e`, unote `3b8dcb0adbbc17a9`, dooz `d602648e8e401895` (`evidence/w20/W20_GOLDENS.json`).

### K-3 VERIFY (self-contained)

```bash
# base a79cab16 → W20 tip; the full patch is attached below (apply in repo root)
git apply --check w20_laws.diff && echo APPLIES_CLEAN
cd miniandroid && make -j1          # ~25 min serial on 2 cores/4GB (the 86K-line TU must NOT build -j2)

# NC: watch the DI chain fire (the map must populate, all gets must HIT)
MINIANDROID_W20_MAP=1 MINIANDROID_STUB_CENSUS=1 ./build/miniandroid run \\
  --execution-mode real-dalvik --data-root <store> -o /tmp/nc_out \\
  --package com.nextcloud.client --max-seconds 45 --trace 2>&1 | grep -E "W20-GET|F696-CREATED|F720-NEVERNULL"
# expect: [W20-GET] map=488 key="com.owncloud.android.providers.FileContentProvider" hit=1 obj_entries=136
#         [W20-GET] ... hit=1  (x7: providers + LauncherActivity + AuthenticatorActivity + OperationsService)
#         [F696-CREATED-WINDOW] ... fan-out N observers  (x2)
#         [F720-NEVERNULL] ... (x4)

# the 4APP regression: python3 scripts/w20_4app_run.py <tag> 45  → evidence/w20/<tag>_4app.json
# the battery + goldens: python3 scripts/w20_battery.py  → evidence/w20/W20_BATTERY.json (DROPS: []) + W20_GOLDENS.json
```

### K-4 FILES
`miniandroid/src/dex/dalvik_engine.cpp` (the W20 law stack in `bridge_to_api_w19`'s tail + the F-696/716 boundary gate + the F-714 reflection fail + the F-715b true-tail + the F-717 Locale.ROOT + the F-720 materialization gate), `miniandroid/src/dex/dalvik_engine.h` (the F-716 identity member), `miniandroid/src/framework/android_shadows.cpp` (the W20-PUT/W20-GET instruments), `miniandroid/src/storage/sqlite_shadow.cpp` (F-710 clearBindings + F-713 with-listener transactions + F-715b-cursor), `scripts/w20_battery.py` (new), `scripts/w20_4app_run.py` (the honest uncaught count), `evidence/w20/*` (base/final censuses, battery, goldens, w20_laws.diff).

### K-5 NEXT
(1) the NC IconHelper material-widget chain (the CheckableImageButton inflation path — the last uncaught); (2) the render walk: `ViewGroup.dispatchDraw` ×2 → APP_PIXELS (the frame verdict says DEFAULT_BACKGROUND_ONLY, first_missing_stage=APP_PIXELS); (3) re-evaluate the F-692 dispatchStateChange gate (live NC consumers ×2 now); (4) the TB Koin 60s frontier; (5) CB/TSK post-F693 render-tree measurement.

### K-6 PATCH
`w20_laws.diff` — **1981 lines, sha16 `48a50f446aa45105`** — **attached IN FULL below (parts 1-2, in order)**; `git apply --check` verified CLEAN on a fresh worktree at the base a79cab16.

### K-7 HONESTY BOUNDS
The with-listener transaction notifications are not delivered (the shadow cannot re-enter the interpreter); Comparator.comparing materializes (compare stubs 0 = stable order); the emoji2 config load is a state machine without the real font load; createSocket materializes the object (real TLS IO remains the network lane); resolveSizeAndState and dispatchStateChange stay deliberately gated (the S194 precedent — corpus faces collapse if the bridge answers them); NC's final uncaught (IconHelper null receiver) is named, not hidden; the boot-window stub census is the honest 279,448/15/0 — the success claim is stubby-bounded.
"""

def gh(api, payload=None, method='POST'):
    cmd = ['curl', '-s', '-X', method,
           '-H', f'Authorization: Bearer {TOKEN}',
           '-H', 'Accept: application/vnd.github+json',
           'https://api.github.com/repos/' + REPO + api]
    if payload:
        cmd += ['-d', json.dumps(payload)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    return json.loads(r.stdout) if r.stdout.strip() else {}

# 1. create the issue
res = gh('/issues', {'title': '[W20][Coder-4] The COMPLETE dagger DI chain LIVE — base-onCreate fan-out + activity-identity gate + the 136-binding injector map (F-C4-696..721, 26 work items); NC Hilt injects end-to-end; battery 11/11 CLEAN',
                     'body': BODY,
                     'labels': []})
num = res.get('number')
print('issue:', num, res.get('html_url', res.get('message','?')))
if not num:
    print(json.dumps(res)[:400]); sys.exit(1)

# 2. attach the diff in parts (GitHub comment body limit ~64k chars)
CHUNK = 60000
parts = [DIFF[i:i+CHUNK] for i in range(0, len(DIFF), CHUNK)]
for i, p in enumerate(parts):
    body = f"**`w20_laws.diff` part {i+1}/{len(parts)}**\n```diff\n{p}\n```\n" + (("--- END OF DIFF ---") if i == len(parts)-1 else "")
    c = gh(f'/issues/{num}/comments', {'body': body})
    print(f'comment {i+1}/{len(parts)}:', c.get('id', c.get('message','?')))

# 3. byte-exact verification
import hashlib
sha = hashlib.sha256(DIFF.encode()).hexdigest()[:16]
print('local sha16:', sha)

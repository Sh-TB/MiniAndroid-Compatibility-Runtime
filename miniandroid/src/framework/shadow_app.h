// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S14 (Issue #612 android_shadows.h decomposition) — narrow Shadow-cluster
// header, split VERBATIM from android_shadows.h (3326 lines). The umbrella
// remains as the compatibility include; NEW code includes the narrowest
// header it uses. Class definitions are byte-identical to the pre-split file.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_APP_H
#define MINIANDROID_FRAMEWORK_SHADOW_APP_H

#include "shadow_types.h"
#include "adapter_scrap_bin.h"  // F-S231-A: RecycleBin scrap contract (re-export)

#include <chrono>
#include <deque>
#include <atomic>
#include <functional>
#include <iostream>
#include <cstdlib>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <climits>
#include <cmath>
#include <vector>
namespace miniandroid { namespace framework {


// ─────────────────────────────────────────────────────────────────────────
// RuntimeShadow (F-141 chain, S72-W3) — java.lang.Runtime minimal semantic
// subset per the OpenJDK law (Runtime.java):
//   * private static final Runtime currentRuntime = new Runtime();
//   * public static Runtime getRuntime() { return currentRuntime; }
// The singleton identity is part of the contract: every getRuntime() call
// returns the SAME heap object, and instance methods run on it.
//   * availableProcessors(): OpenJDK/ART return the VM's usable core count.
//     kotlinx.coroutines sizes Dispatchers.Default with it during <clinit>
//     (dooz: Lxr1;.<clinit> invoke-virtual Runtime.availableProcessors on
//     the getRuntime() result). Engine device profile: FIXED core count
//     (deterministic run ×3 law, §121) — default 4, MINIANDROID_CORES env
//     override for controlled probes only.
// Evidence: dooz S72-W3 — getRuntime() fell through to the generic stub and
// returned null; the F-141 null-receiver NPE law fired at Lxr1;.<clinit>
// pc=4 ("Attempt to invoke virtual method '...Runtime;.availableProcessors'
// on a null object reference"), unwinding the os.get → vs/vx/kv/gt1
// <clinit> chain out of MainActivity.onCreate (the real first divergence
// chain, previously masked by the silent null-receiver dispatch).
// ─────────────────────────────────────────────────────────────────────────
class RuntimeShadow : public Shadow {
public:
    std::string name() const override { return "Runtime"; }
    void init(HeapAllocator* heap) override;
    bool handles_class(const std::string& class_name) const override {
        return class_name == "Ljava/lang/Runtime;";
    }
    CallResult dispatch(const CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override {
        return {"getRuntime", "availableProcessors"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"gc", "exit", "halt", "totalMemory", "freeMemory", "maxMemory"};
    }
    uint32_t runtime_id() const { return runtime_id_; }
private:
    // AUDIT-L2 (2026-11-23): this child used to RE-DECLARE heap_, shadowing
    // Shadow::heap_ — every base-class read saw null. The base member is
    // the single store (the init override assigns it directly).
    uint32_t runtime_id_ = 0;
};

// ────────────────────────────────────────────────────────────────────────
// FragmentManagerShadow (F-141c, S72-W3) — android.app.FragmentManager /
// FragmentTransaction minimal semantic subset per AOSP
// (FragmentManager.java / BackStackRecord.java):
//   * findFragmentByTag/Id: answers the fragment committed under that
//     identity — the runtime's fragment registry starts EMPTY, so the
//     honest answer is null (the androidx LifecycleDispatcher contract:
//     null → install the report fragment via beginTransaction).
//   * beginTransaction(): a NEW FragmentTransaction object per call
//     (AOSP: new BackStackRecord(this)).
//   * FragmentTransaction ops (add/replace/remove/hide/show/detach/
//     attach) return the SAME transaction object (fluent this).
//   * commit()/commitAllowingStateLoss() → int id; commitNow* → void.
//   * executePendingTransactions() → true (pending ops ran now).
// Evidence: dooz androidx LifecycleDispatcher report-fragment install
// (im.onCreate → mc1.b → getFragmentManager → findFragmentByTag null →
// beginTransaction().add(new ReportFragment(), tag).commit() →
// executePendingTransactions()); the null getFragmentManager answer
// fired the F-141 NPE law and killed the activity chain.
// ────────────────────────────────────────────────────────────────────────
class FragmentManagerShadow : public Shadow {
public:
    std::string name() const override { return "FragmentManager"; }
    void init(HeapAllocator* heap) override { heap_ = heap; }
    bool handles_class(const std::string& class_name) const override {
        // F-NEW-188d (M42): the CANONICAL androidx descriptors join the
        // platform family — the F-NEW-188 singleton answers
        // getSupportFragmentManager as the ABSTRACT androidx
        // FragmentManager, whose beginTransaction() has no DEX body
        // (abstract), so the call lands in the bridge; the F-NEW-188e
        // bridge-routing block consults this registry, and without these
        // descriptors the registry's handles_class gate skipped this
        // shadow (first live face: diceroller #616 DialogFragment.show).
        return class_name == "Landroid/app/FragmentManager;" ||
               class_name == "Landroid/app/FragmentTransaction;" ||
               class_name == "Landroid/app/Fragment;" ||
               class_name == "Landroidx/fragment/app/FragmentManager;" ||
               class_name == "Landroidx/fragment/app/FragmentTransaction;";
    }
    CallResult dispatch(const CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override {
        return {"findFragmentByTag", "findFragmentById", "beginTransaction",
                "add", "replace", "remove", "hide", "show", "detach",
                "attach", "commit", "commitAllowingStateLoss", "commitNow",
                "commitNowAllowingStateLoss", "executePendingTransactions",
                "getTag", "getId", "getView", "isAdded", "getArguments",
                "isVisible"};
    }

    // ── F-NEW-304 (CONT-42): FragmentTransaction pending-op law ─────────
    // AOSP BackStackRecord records every add/replace/... op; commit()
    // enqueues the record on the FragmentManager; the host's state
    // changes (or executePendingTransactions) run execPendingActions.
    // The old law dropped ops at record time (fluent THIS only) and
    // commit answered 0 — every platform-Fragment app (tananaev
    // calculator's PreferenceFragment host, androidx ReportFragment
    // install) silently contributed NO fragment.
    //
    // Recording: ops live on the TRANSACTION heap object as named fields
    // (__ftx_n__ + per-op __ftx_<i>_{type,container,frag,tag}__), so
    // identity stays with the object the app manipulates. On commit the
    // record is harvested into the shadow's committed queue; the ENGINE
    // consumes it at the host lifecycle boundaries (created/started/
    // resumed) via take_committed()/has_work() — the shadow holds
    // DATA, the engine owns the DEX lifecycle dispatch.
    struct PendingOp {
        int type = 0;             // 0=add 1=replace 2=remove 3=hide
                                  // 4=show 5=detach 6=attach
        uint32_t container = 0;   // android.R.id container (0 = no-id add)
        uint32_t frag = 0;        // heap oid of the Fragment object
        std::string tag;          // optional tag
    };
    struct PendingTx {
        std::vector<PendingOp> ops;
        bool immediate = false;   // commitNow family
        int32_t id = 0;           // the commit() answer
    };
    // Fragment record — one per fragment that entered the queue (AOSP
    // FragmentManager.mActive analog). Drives findFragmentByTag/Id.
    struct FragmentRec {
        uint32_t frag = 0;
        uint32_t container = 0;
        std::string tag;
        uint32_t view = 0;        // onCreateView answer (0 = none yet)
    };
    // Engine consumer API (single host runtime — one FragmentManager
    // singleton; the queue is drained whole at each boundary).
    bool take_committed(std::vector<PendingTx>& out) {
        out.swap(committed_);
        return !out.empty();
    }
    // F-NEW-339 (AOSP FragmentLayoutInflaterFactory law): the XML
    // <fragment> tag path commits a SYNTHETIC add-record through the SAME
    // queue the DEX commit path uses, so the F-NEW-304 drains own the
    // lifecycle dispatch for both origins.
    void enqueue_committed(const PendingTx& tx) { committed_.push_back(tx); }
    void record_fragment(const FragmentRec& r) {
        for (auto& e : fragments_)
            if (e.frag == r.frag) { e = r; return; }
        fragments_.push_back(r);
    }
    std::vector<FragmentRec>& fragments() { return fragments_; }
    const std::vector<FragmentRec>& fragments() const { return fragments_; }
    void set_drain_requested() { drain_requested_ = true; }
    bool take_drain_requested() {
        bool v = drain_requested_;
        drain_requested_ = false;
        return v;
    }

private:
    // AUDIT-L2: heap_ re-declaration removed (shadowed the base member) —
    // Shadow::heap_ is the single store.
    std::vector<PendingTx> committed_;
    std::vector<FragmentRec> fragments_;
    bool drain_requested_ = false;
    int32_t next_tx_id_ = 1;
};

// ─────────────────────────────────────────────────────────────────────────
// WebSettingsShadow — S56 F-085: generic android.webkit.WebSettings model.
//
// The markdown/WebView family (billthefarmer Notes etc.) configures its
// WebView via WebSettings before any content loads. AOSP WebSettings is a
// property bag with symmetric accessors (setJavaScriptEnabled(boolean) /
// getJavaScriptEnabled()). This shadow mirrors that contract GENERICALLY:
// every setter stores its value under the property name derived from the
// method name, every getter returns the stored value (or an honest
// default). No app-specific knowledge.
// ─────────────────────────────────────────────────────────────────────────
class WebSettingsShadow : public Shadow {
public:
    std::string name() const override { return "WebSettings"; }
    bool handles_class(const std::string& class_name) const override {
        return class_name.rfind("Landroid/webkit/WebSettings", 0) == 0;
    }
    CallResult dispatch(const CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override {
        return {"getSettings", "setJavaScriptEnabled", "getJavaScriptEnabled",
                "getUserAgentString", "setLoadWithOverviewMode",
                "setUseWideViewPort", "setBuiltInZoomControls", "setTextZoom"};
    }

private:
    struct Prop {
        bool b = false;
        int64_t i = 0;
        std::string s;
    };
    // property bag per WebSettings object id: "JavaScriptEnabled" → value.
    std::map<uint32_t, std::map<std::string, Prop>> props_;
};

// ─────────────────────────────────────────────────────────────────────────
// CollectionShadow — real List/ArrayList/Map semantics with per-instance state.
//
// Instead of a global `List.isEmpty → true` stub, this shadow tracks real
// collection state per heap object. Each collection instance gets a
// CollectionState (vector of elements) keyed by object_id.
//
// Supported operations:
//   * List.add(item) → append, return true
//   * List.get(index) → return element at index
//   * List.size() → return count
//   * List.isEmpty() → return count == 0
//   * List.clear() → clear elements
//   * List.remove(index) → remove at index
//   * Map.put(key, value) → store key-value pair
//   * Map.get(key) → return value for key
//   * Map.size() → return count
//   * Map.isEmpty() → return count == 0
//   * Map.containsKey(key) → return true if key exists
//   * Iterator.hasNext() → check position < size
//   * Iterator.next() → return element at position++
//
// This is NOT a stub — it's real state-based semantics. The runtime's
// List objects actually hold elements and report correct sizes.
// ─────────────────────────────────────────────────────────────────────────
class CollectionShadow : public Shadow {
public:
    struct CollectionState {
        std::vector<uint32_t> elements;  // object_ids of elements
        // ── R-NEW-464 closeout: STRING-ELEMENT FIDELITY LAW ─────────────
        // ArrayList<String>/List<String> carries real strings — the old
        // add() law pushed arg_as_object(0)=0 for STRING args, so every
        // iterated element read back null (r464 synthetic probe: an
        // EventBus-shape scan accumulated 11 rows and StringBuilder.append
        // printed 11 × "null"). Parallel stores keep `elements` (and every
        // existing consumer) size-coherent: kind 1 = object id, kind 2 =
        // string (OpenJDK ArrayList<Object> heterogeneous container law —
        // iteration order = insertion order for both).
        //
        // ── F-NEW-238: INT-ELEMENT FIDELITY LAW (kind 3) ────────────────
        // The same fidelity contract for INT-valued elements: fairymahjong's
        // board rows carry Integer/Comparable elements whose DalvikValue is
        // INT32 — arg_as_object(0)=0 pushed kind-2 EMPTY strings and the
        // rows read back null at every Integer slot (Lm2;.b pc=221/250:
        // first()/get(i) returned null on non-empty lists → NPE). kind 3 =
        // int, value in elem_ints (mirrors the ViewElem kind-3 precedent);
        // elements[i] stays 0 for non-object slots and every parallel
        // vector is index-aligned by construction.
        std::vector<uint8_t> elem_kinds;      // 1 = object, 2 = string, 3 = int
        std::vector<std::string> elem_strings;
        std::vector<int32_t> elem_ints;       // F-NEW-238: kind-3 values
        std::map<std::string, uint32_t> map_entries;  // key → value object_id
        // EXP-071 Phase 7: Store string values for HashMap.put(key, String).
        // The original map_entries only stores object_ids, but many HashMap
        // usages store String values (e.g., shortname → country name).
        // Without this, HashMap.get returns null for string values.
        std::map<std::string, std::string> map_string_entries;  // key → string value
        // ── F-BG-38-BOXED-KEY-FIDELITY-1 (ANDROID-RUNTIME-06) ──────────
        // map_key_value_law NORMALIZES boxed keys to "int:<v>" so that
        // Map.get(new Character('d')) hits Map.put(Character.valueOf('d'))
        // (value equality, OpenJDK law). That normalization also erased the
        // KEY'S CLASS, so entrySet() materialized __entry_key__ as a STRING
        // and Map$Entry.getKey() answered a String where the app expects the
        // box: logback RollingCalendar.computePeriodicityType does
        // getKey() → check-cast Character → charValue() → datePattern.indexOf.
        // With a String key charValue() fell to the typed default 0,
        // indexOf(0) never matched, and the loop returned
        // PeriodicityType.ERRONEOUS → "Unknown periodicity type." → the
        // logger module died before AlarmManager.set*. Keep the identity
        // beside the normalized string so the ENTRY can still hand back the
        // real box while equality keeps working on the string form.
        std::map<std::string, uint32_t> map_key_oids;      // key → box object_id
        std::map<std::string, std::string> map_key_classes; // key → box class
        size_t iterator_position = 0;
        bool is_map = false;
        // ── F-064 (R-NEW-288): typed elements for keySet()/values()/
        // entrySet() live views. Views must iterate TYPED elements —
        // string-typed map values and Map.Entry objects cannot live in
        // elements (object ids only). kind: 0=none, 1=object, 2=string,
        // 3=int — mirrors TagValue::Kind semantics.
        struct ViewElem {
            uint8_t kind = 0;
            uint32_t object_id = 0;
            std::string string_val;
            int32_t int_val = 0;
        };
        std::vector<ViewElem> view_elements;
        bool is_view = false;
    };

    std::string name() const override { return "Collection"; }
    void init(HeapAllocator* heap) override { heap_ = heap; }

    bool handles_class(const std::string& class_name) const override {
        return class_name == "Ljava/util/ArrayList;" ||
               class_name == "Ljava/util/LinkedList;" ||
               class_name == "Ljava/util/List;" ||
               class_name == "Ljava/util/Collection;" ||
               class_name == "Ljava/util/Iterable;" ||  // F-064: view iteration via interface call site
               class_name == "Ljava/util/CopyOnWriteArrayList;" ||
               class_name == "Ljava/util/HashMap;" ||
               // S108 ROOT-026 (EnumMap family law): invoke-interface bridges
               // with the RECEIVER'S runtime class (R-NEW-318 api_cls law) —
               // an EnumMap receiver (Telegram's desugared StreamFlags v6
               // builds EnumMap<u6,Integer> per flag) missed handles_class,
               // so Map.put/get on it silently answered null →
               // v6.k "flag.a.get(column)" NPE'd at Integer.intValue →
               // MessagesController singleton died. EnumMap/TreeMap/
               // Hashtable/ConcurrentHashMap/SimpleArrayMap are Maps — the
               // same CollectionShadow map laws apply.
               class_name == "Ljava/util/EnumMap;" ||
               class_name == "Ljava/util/TreeMap;" ||
               class_name == "Ljava/util/Hashtable;" ||
               class_name == "Ljava/util/IdentityHashMap;" ||
               // S83-B2 (R-NEW-403): dooz18 evidence — Glide's lifecycle
               // registry (Lg/b; = RequestManagerFragment Tracker) is a
               // WeakHashMap; with no handles_class entry every WeakHashMap
               // op REC-MISSed and keySet() answered null → Set.iterator()
               // NPE killed onCreate. Route the whole family to the real
               // CollectionShadow map laws (put/get/keySet/values/entrySet).
               class_name == "Ljava/util/WeakHashMap;" ||
               class_name == "Ljava/util/LinkedHashMap;" ||  // F-064: Kotlin Reflection clinit uses it directly
               class_name == "Ljava/util/Map;" ||
               class_name == "Ljava/util/Map$Entry;" ||  // F-064: entrySet() elements (getKey/getValue)
               class_name == "Ljava/util/HashSet;" ||
               class_name == "Ljava/util/Set;" ||
               // S107 ROOT-014 LINKEDHASHSET-CLAIM: LinkedHashSet is Kotlin's
               // default toSet()/setOf() materialization (dooz nav-graph
               // route iteration: Lcx0;.o pc=50 — LinkedHashSet.iterator
               // answered null → Iterator.hasNext NPE → composition unwind).
               // A missing handles_class entry is the same failure shape the
               // WeakHashMap entry fixed for Glide (S83-B2).
               class_name == "Ljava/util/LinkedHashSet;" ||
               class_name == "Ljava/util/TreeSet;" ||
               // [R342-COWSET] java.util.concurrent CopyOnWrite family —
               // dooz23 evidence: MainActivity.<init> registers the Hilt
               // members-injector (Lae0; = LifecycleEventObserver) into the
               // androidx lifecycle registry's CopyOnWriteArraySet
               // (Ljm;.f → Leq;->a .add). A REC-MISS here silently dropped
               // the injector → deferred field injection never ran →
               // "lateinit property settings has not been initialized"
               // killed the Compose resume (Le;.q @944). Also fixes the
               // missing "concurrent/" segment in the COWAL path.
               class_name == "Ljava/util/concurrent/CopyOnWriteArrayList;" ||
               class_name == "Ljava/util/concurrent/CopyOnWriteArraySet;" ||
               class_name == "Ljava/util/Arrays$ArrayList;" ||
               class_name == "Ljava/util/Collections;" ||  // M3 F-ROOM-CHAIN: static factories
               class_name == "Ljava/util/Collections$UnmodifiableRandomAccessList;" ||
               class_name == "Ljava/util/Collections$SingletonList;" ||
               class_name == "Ljava/util/Iterator;" ||
               class_name == "Ljava/util/ListIterator;" ||
               // ── F-NEW-259g-b (CONT-16): java.util.Vector claim ───────
               // `new Vector().iterator()` NPE'd: Vector was claimed by NO
               // shadow and the F-NEW-246 engine law (bridge_to_api) covers
               // <init>/addElement/add/size/isEmpty/get/elementAt/elements/
               // hasMoreElements/nextElement but NOT the iterator() mint —
               // the call answered null → Iterator.hasNext NPE (f259g probe
               // row L). Claimed here so the generic F-237 iterator-box law
               // mints a box over the Vector's engine array-fields store
               // (__array_length__ + array[i] — the F-NEW-246 convention),
               // which hasNext/next already read. The F-NEW-246 law keeps
               // precedence for its own methods (bridge_to_api returns
               // before the shadow dispatch).
               class_name == "Ljava/util/Vector;" ||
               // LAW-D (CONT-18): ArrayDeque routes to the same generic
               // collection laws (add append / peek / poll front / size /
               // iterator) — the class was absent from this list entirely,
               // so every ArrayDeque op REC-MISSed and peek answered null
               // (fcol probe K5). No app names, pure java.util family.
               class_name == "Ljava/util/ArrayDeque;" ||
               // F-NEW-520 (CONT-29 W1): PriorityQueue claim — the class
               // was claimed by NO shadow: iterator() answered NULL and
               // Iterator.hasNext NPE'd (wocheneinkauf Ly7;.a face). Same
               // generic java.util family law as the ArrayDeque entry.
               class_name == "Ljava/util/PriorityQueue;" ||
               // LAW-F (CONT-18): stream-pipeline family claims — the
               // source/collector boxes minted by the stream law dispatch
               // through their own class descriptors; without the claims
               // every of/filter/collect face REC-MISSed to the generic
               // stub (fcol probe K15 NPE).
               class_name == "Ljava/util/stream/Stream;" ||
               class_name == "Ljava/util/stream/Collectors;" ||
               class_name.find("/ArrayList;") != std::string::npos ||
               class_name.find("/HashMap;") != std::string::npos ||
               class_name.find("/HashSet;") != std::string::npos ||
               class_name.find("/LinkedHashMap;") != std::string::npos ||
               class_name.find("ConcurrentHashMap") != std::string::npos;
    }

    CallResult dispatch(const CallContext& ctx) override;

    // ── F-C4-602 (W12): SINGLE-TRUTH COLLECTION RENDER ─────────────────
    // OpenJDK AbstractCollection.toString(): "[e1, e2, ...]" with each
    // element's own String.valueOf(e) rendering ("null" for null,
    // "(this Collection)" for a self-reference). The ENGINE's
    // StringBuilder.append(Object) render (F-C4-564, dalvik_engine)
    // previously read ONLY the heap `__array_length__`/`array[i]` field
    // store — the Arrays.asList/F-101 copy-product convention — while
    // CollectionShadow stores EVERY add()/insert() element in its own
    // parallel stores (elements/elem_kinds/elem_strings/elem_ints). A
    // list built by add() rendered "[]" while isEmpty() read the real
    // shadow state (ConnectBot NavDestinationBuilder: the
    // missingRequiredArguments list non-empty by isEmpty() but rendered
    // "[]" in the IAE message — the split-brain lie). Law: the render
    // reads THE SAME store every reader reads — this method. Returns
    // false when the shadow holds no state for the object (caller then
    // falls back to the engine-array-fields convention).
    bool render_list_string(uint32_t object_id, std::string& out) const;

    // ── F-NEW-236d: APP-DEFINED EQUALITY RESOLVER ───────────────────────
    // OpenJDK HashSet.add/contains and ArrayList.contains classify by the
    // element's own equals(Object). The shadow cannot execute DEX code;
    // the ENGINE installs this resolver (set_shadow_registry →
    // install_collection_equality_law) and answers two heap ids under the
    // app's law (identity when no app override exists). Slot pattern
    // avoids an ODR-visible static member.
    using AppEqualsFn = std::function<bool(uint32_t, uint32_t)>;
    static AppEqualsFn& app_equals_slot() {
        static AppEqualsFn fn;
        return fn;
    }

    // ── LAW-C/E/F (CONT-18): DEX CALLABLE INVOCATION CHANNEL ────────────
    // OpenJDK Java-8 collection default methods (removeIf/sort/forEach/
    // merge/computeIfAbsent) and the stream pipeline take FUNCTIONAL
    // INTERFACE arguments whose bodies are real DEX code (D8-desugared
    // lambda classes). The shadow cannot execute DEX code, so — same
    // pattern as app_equals_slot — the engine installs an invoker at
    // set_shadow_registry time: it runs the named method on the callee's
    // runtime class (try_recursive_invoke, receiver identity preserved)
    // and converts the result. ok=false = no DEX body resolved: the
    // shadow law MUST then decline (not_handled) — never fake a result.
    struct DexCallOutcome {
        bool ok = false;
        // Kind tag of the returned value: 0=null, 1=bool/int, 2=object,
        // 3=string, 4=long, 5=double, 6=float.
        uint8_t kind = 0;
        int32_t int_val = 0;
        int64_t long_val = 0;
        double  dbl_val = 0.0;
        float   flt_val = 0.0f;
        bool    bool_val = false;
        uint32_t obj_id = 0;
        std::string obj_class;
        std::string str_val;
        static DexCallOutcome fail() { return DexCallOutcome(); }
        static DexCallOutcome of_null() { DexCallOutcome o; o.ok = true; return o; }
        static DexCallOutcome of_int(int32_t v) { DexCallOutcome o; o.ok = true; o.kind = 1; o.int_val = v; return o; }
        static DexCallOutcome of_bool(bool b) { DexCallOutcome o; o.ok = true; o.kind = 1; o.bool_val = b; o.int_val = b ? 1 : 0; return o; }
        static DexCallOutcome of_obj(uint32_t id, std::string cls) { DexCallOutcome o; o.ok = true; o.kind = 2; o.obj_id = id; o.obj_class = std::move(cls); return o; }
        static DexCallOutcome of_str(std::string s) { DexCallOutcome o; o.ok = true; o.kind = 3; o.str_val = std::move(s); return o; }
    };
    using DexInvokeFn = std::function<DexCallOutcome(
        uint32_t callee_obj, const std::string& method,
        const std::vector<CallContext::Arg>& args)>;
    static DexInvokeFn& dex_invoke_slot() {
        static DexInvokeFn fn;
        return fn;
    }

    std::vector<std::string> implemented_methods() const override {
        return {"add", "get", "size", "isEmpty", "clear", "remove",
                "contains", "iterator", "hasNext", "next", "toArray",
                // S186f: ArrayDeque.descendingIterator — the OnBackPressed
                // Dispatcher.hasEnabledCallbacks walk (foehnix #126 chain).
                "descendingIterator",
                "put", "containsKey", "keySet", "values", "entrySet",
                "putAll", "getKey", "getValue", "singletonMap",
                "getIndex", "set",
                // LAW-C/E/F (CONT-18): Java-8 default-method + view +
                // stream faces (were STUBBED/absent — silent no-ops).
                "removeIf", "sort", "forEach", "removeAll", "retainAll",
                "merge", "computeIfAbsent", "getOrDefault", "subList",
                "of", "filter", "collect", "toList"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"listIterator"};
    }

    // Get or create CollectionState for a heap object.
    CollectionState* get_or_create(uint32_t object_id, bool is_map = false);

private:
    std::map<uint32_t, CollectionState> collections_;
};
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_APP_H

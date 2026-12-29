// fbg2241_bridge_laws_test.cpp — the F-BG-22..41 integration law battery
// (ANDROID-RUNTIME-06, issue #775; carrier F_BG_22_41_CUMULATIVE.patch,
// 77 transport parts, sha256 82fa38cc...bbe2d).
//
// One row group per ADOPTED law of the recovered series, each row pinned
// against the LIVE split TUs (DALVIK_SPLIT=1). The carrier's own evidence
// ran only on com.better.alarm 3.15.04; these rows prove the laws on
// synthetic receivers so they hold for every consumer.
//
//   F-BG-23  Pattern.compile(String,int) keeps its flags; Matcher
//            inherits CASE_INSENSITIVE (find + matches), control row.
//   F-BG-22  caller-specified launch Intent: LaunchSpec::active, the
//            one-shot apply (setIntent must win afterwards), the applied
//            action/component/categories/typed extras, and the empty-spec
//            control (ACTION_MAIN law byte-identical).
//
// Bridge rows call engine.bridge_to_api directly; shadow rows dispatch
// through the registered shadow (the s236 / n62 battery pattern).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_activity.h"
#include "../src/framework/shadow_app.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;
using flw::CallContext;
using flw::CallResult;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out, ApiCallTrace::Status* st_out = nullptr) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    const bool ok = e.bridge_to_api(cls, m, args, out, st, 0);
    if (st_out) *st_out = st;
    return ok;
}

static int32_t int_field(DalvikExecutionEngine& e, uint32_t oid,
                         const char* f) {
    auto v = e.get_heap_public().get_object_field(oid, f);
    return v && v->type == DalvikType::INT32 ? v->int_val : -1;
}

// ── F-BG-23 ────────────────────────────────────────────────────────────
static void run_fbg23(DalvikExecutionEngine& e) {
    std::cout << "-- F-BG-23 Pattern flags --\n";
    enum { CASE_INSENSITIVE = 0x02 };
    auto compile = [&](const std::string& rx, int32_t flags) {
        DalvikValue out;
        bridge(e, "Ljava/util/regex/Pattern;", "compile",
               {DalvikValue::make_string(rx, 0), DalvikValue::make_int(flags)},
               out);
        return out.type == DalvikType::OBJECT_REF ? out.object_id : 0;
    };
    auto matcher = [&](uint32_t pid, const std::string& input) {
        DalvikValue out;
        bridge(e, "Ljava/util/regex/Pattern;", "matcher",
               {DalvikValue::make_object(pid, "Ljava/util/regex/Pattern;"),
                DalvikValue::make_string(input, 0)}, out);
        return out.type == DalvikType::OBJECT_REF ? out.object_id : 0;
    };
    auto find = [&](uint32_t mid) {
        DalvikValue out;
        bridge(e, "Ljava/util/regex/Matcher;", "find",
               {DalvikValue::make_object(mid, "Ljava/util/regex/Matcher;")}, out);
        return out.type == DalvikType::BOOLEAN ? out.bool_val != 0 : false;
    };
    auto matches = [&](uint32_t mid) {
        DalvikValue out;
        bridge(e, "Ljava/util/regex/Matcher;", "matches",
               {DalvikValue::make_object(mid, "Ljava/util/regex/Matcher;")}, out);
        return out.type == DalvikType::BOOLEAN ? out.bool_val != 0 : false;
    };

    const uint32_t p_icase = compile("([0-9]+)\\s*(|kb|mb|gb)", CASE_INSENSITIVE);
    const uint32_t p_plain = compile("([0-9]+)\\s*(|kb|mb|gb)", 0);
    record("r23.1 compile(String,int) records CASE_INSENSITIVE on the Pattern",
           p_icase != 0 && int_field(e, p_icase, "flags") == CASE_INSENSITIVE,
           "flags=" + std::to_string(int_field(e, p_icase, "flags")));
    record("r23.2 compile(String,0) records flags 0",
           p_plain != 0 && int_field(e, p_plain, "flags") == 0,
           "flags=" + std::to_string(int_field(e, p_plain, "flags")));

    const uint32_t m_icase = matcher(p_icase, "800KB");
    const uint32_t m_plain = matcher(p_plain, "800KB");
    record("r23.3 Matcher inherits the parent Pattern's flags",
           m_icase != 0 && int_field(e, m_icase, "flags") == CASE_INSENSITIVE &&
               m_plain != 0 && int_field(e, m_plain, "flags") == 0,
           "icase=" + std::to_string(int_field(e, m_icase, "flags")) +
               " plain=" + std::to_string(int_field(e, m_plain, "flags")));
    record("r23.4 find() honours CASE_INSENSITIVE (\"800KB\" matches)",
           m_icase != 0 && find(m_icase));
    // Control with a pattern that REQUIRES the suffix: only the flag makes
    // "KB" match "kb".
    const uint32_t p_sfx = compile("[0-9]+(kb|mb|gb)", CASE_INSENSITIVE);
    const uint32_t p_sfx0 = compile("[0-9]+(kb|mb|gb)", 0);
    const uint32_t m_sfx = matcher(p_sfx, "800KB");
    const uint32_t m_sfx0 = matcher(p_sfx0, "800KB");
    record("r23.5 control: without the flag the same input does not match",
           m_sfx != 0 && m_sfx0 != 0 && find(m_sfx) && !find(m_sfx0));

    const uint32_t p_lower = compile("abc", CASE_INSENSITIVE);
    const uint32_t p_lower0 = compile("abc", 0);
    const uint32_t m_lower = matcher(p_lower, "ABC");
    const uint32_t m_lower0 = matcher(p_lower0, "ABC");
    record("r23.6 matches() honours CASE_INSENSITIVE",
           m_lower != 0 && matches(m_lower));
    record("r23.7 control: matches() stays case-sensitive without the flag",
           m_lower0 != 0 && !matches(m_lower0));

    // The one-arg overload must keep answering flags 0 (no regression on
    // the pre-law path).
    DalvikValue one;
    bridge(e, "Ljava/util/regex/Pattern;", "compile",
           {DalvikValue::make_string("x", 0)}, one);
    const uint32_t p_one = one.type == DalvikType::OBJECT_REF ? one.object_id : 0;
    record("r23.8 compile(String) (one arg) keeps flags 0",
           p_one != 0 && int_field(e, p_one, "flags") == 0);
}

// ── F-BG-22 ────────────────────────────────────────────────────────────
static CallContext mk_get_intent(uint32_t act) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = act;
    c.receiver_class = "Landroid/app/Activity;";
    c.class_name = "Landroid/app/Activity;";
    c.method = "getIntent";
    c.descriptor = "()Landroid/content/Intent;";
    return c;
}

static void run_fbg22(DalvikExecutionEngine& e, flw::ShadowRegistry& reg) {
    std::cout << "-- F-BG-22 launch Intent --\n";
    auto& heap = e.get_heap_public();
    auto* as = reg.find_as<flw::ActivityShadow>();
    auto* ish = reg.find_as<flw::IntentShadow>();
    if (!as || !ish) {
        record("r22.0 ActivityShadow + IntentShadow registered", false);
        return;
    }
    using Spec = flw::ActivityShadow::LaunchSpec;

    Spec empty;
    Spec action_only;
    action_only.action = "android.intent.action.SET_ALARM";
    Spec extra_only;
    extra_only.extras_bool["z"] = true;
    record("r22.1 LaunchSpec::active: empty is inactive; any field is active",
           !empty.active() && action_only.active() && extra_only.active());

    // One-shot apply on the shadow object itself.
    as->set_launch_spec(action_only);
    const bool first = as->take_launch_spec_apply();
    const bool second = as->take_launch_spec_apply();
    as->set_launch_spec(action_only);
    const bool third = as->take_launch_spec_apply();
    as->set_launch_spec(Spec{});
    const bool inactive = as->take_launch_spec_apply();
    record("r22.2 take_launch_spec_apply is one-shot per set_launch_spec",
           first && !second && third && !inactive);

    // Control: empty spec leaves the ACTION_MAIN launcher law intact.
    const uint32_t act0 = heap.allocate("Landroid/app/Activity;", 0, 0);
    as->set_current_activity(act0, "Landroid/app/Activity;");
    as->set_launch_spec(Spec{});
    CallResult r0 = reg.dispatch(mk_get_intent(act0));
    auto pi0 = (r0.handled && ish->get_or_create_intent(r0.object_id))
                   ? ish->get_or_create_intent(r0.object_id) : nullptr;
    record("r22.3 control: empty spec keeps the ACTION_MAIN launcher intent",
           r0.handled && pi0 && pi0->action == "android.intent.action.MAIN",
           std::string("action=") + (pi0 ? pi0->action : std::string("<none>")));
    // Through dispatch: the synthetic launch Intent carries the spec.
    const uint32_t act = heap.allocate("Landroid/app/Activity;", 0, 0);
    as->set_current_activity(act, "Landroid/app/Activity;");
    Spec spec;
    spec.action = "android.intent.action.SET_ALARM";
    spec.component_class = "com.example.AlarmHandler";
    spec.component_package = "com.example";
    spec.categories = {"android.intent.category.DEFAULT"};
    spec.extras_int["hour"] = 7;
    spec.extras_long["at"] = 1700000000000LL;
    spec.extras_string["label"] = "wake";
    spec.extras_bool["skip"] = true;
    as->set_launch_spec(spec);
    CallResult r = reg.dispatch(mk_get_intent(act));
    const uint32_t iid = r.handled ? r.object_id : 0;
    auto pi = iid ? ish->get_or_create_intent(iid) : nullptr;
    bool ok = r.handled && pi != nullptr;
    if (pi) {
        ok = ok && pi->action == "android.intent.action.SET_ALARM" &&
             pi->component_class == "com.example.AlarmHandler" &&
             pi->component_package == "com.example" &&
             pi->categories.size() >= 1 &&
             pi->categories.back() == "android.intent.category.DEFAULT" &&
             pi->extras_int.count("hour") && pi->extras_int["hour"] == 7 &&
             pi->extras_int.count("at") &&
             pi->extras_int["at"] ==
                 static_cast<int32_t>(1700000000000LL) &&
             pi->extras_string.count("label") &&
             pi->extras_string["label"] == "wake" &&
             pi->extras_bool.count("skip") && pi->extras_bool["skip"];
    }
    record("r22.4 getIntent() serves the caller-specified launch Intent",
           ok, std::string("intent=") + std::to_string(iid));

    // The app owns mIntent after launch: a later mutation (setIntent or
    // the app's own putExtra) survives further getIntent() calls.
    if (pi) pi->action = "com.example.MUTATED";
    CallResult r2 = reg.dispatch(mk_get_intent(act));
    auto pi2 = (r2.handled && ish->get_or_create_intent(r2.object_id))
                   ? ish->get_or_create_intent(r2.object_id) : nullptr;
    record("r22.5 the spec is applied exactly once (later intent state wins)",
           r2.handled && pi2 && pi2->action == "com.example.MUTATED",
           std::string("action=") + (pi2 ? pi2->action : std::string("<none>")));

}


// ── F-C4-634 port + F-BG-29 (Properties store and views) ──────────────
static void run_fbg29(DalvikExecutionEngine& e) {
    std::cout << "-- F-C4-634/F-BG-29 Properties store + views --\n";
    auto& heap = e.get_heap_public();
    const uint32_t props = heap.allocate("Ljava/util/Properties;", 0, 0);
    const std::string P = "Ljava/util/Properties;";
    auto call = [&](const std::string& m, std::vector<DalvikValue> a,
                    ApiCallTrace::Status* st = nullptr) {
        a.insert(a.begin(), DalvikValue::make_object(props, P));
        DalvikValue out;
        bridge(e, P, m, a, out, st);
        return out;
    };
    DalvikValue r;
    r = call("setProperty", {DalvikValue::make_string("k1", 0), DalvikValue::make_string("v1", 0)});
    record("r29.1 setProperty on a first key answers null (OpenJDK: previous value)",
           r.type == DalvikType::NULL_REF || r.type == DalvikType::VOID_,
           "type=" + std::to_string((int)r.type));
    r = call("setProperty", {DalvikValue::make_string("k1", 0), DalvikValue::make_string("v2", 0)});
    record("r29.2 setProperty on an existing key answers the previous value",
           r.type == DalvikType::STRING_REF && std::string(r.string_val) == "v1");
    r = call("getProperty", {DalvikValue::make_string("k1", 0)});
    record("r29.3 getProperty answers the stored value",
           r.type == DalvikType::STRING_REF && std::string(r.string_val) == "v2");
    r = call("getProperty", {DalvikValue::make_string("nope", 0)});
    record("r29.4 getProperty miss answers null",
           r.type == DalvikType::NULL_REF);
    r = call("getProperty", {DalvikValue::make_string("nope", 0), DalvikValue::make_string("def", 0)});
    record("r29.5 getProperty(key, def) miss answers def",
           r.type == DalvikType::STRING_REF && std::string(r.string_val) == "def");
    r = call("put", {DalvikValue::make_string("k2", 0), DalvikValue::make_string("v2b", 0)});
    r = call("size", {});
    record("r29.6 put + size (Properties is a Hashtable)",
           r.type == DalvikType::INT32 && r.int_val == 2, "size=" + std::to_string(r.type == DalvikType::INT32 ? r.int_val : -1));

    // Views: a non-null Set whose iteration yields the keys.
    auto iter_names = [&](uint32_t set) {
        std::vector<std::string> names;
        DalvikValue it;
        bridge(e, "Ljava/util/Set;", "iterator",
               {DalvikValue::make_object(set, "Ljava/util/Set;")}, it);
        if (it.type != DalvikType::OBJECT_REF || it.object_id == 0) return names;
        for (int guard = 0; guard < 16; ++guard) {
            DalvikValue has, nx;
            bridge(e, "Ljava/util/Iterator;", "hasNext",
                   {DalvikValue::make_object(it.object_id, "Ljava/util/Iterator;")}, has);
            if (has.type != DalvikType::BOOLEAN || !has.bool_val) break;
            bridge(e, "Ljava/util/Iterator;", "next",
                   {DalvikValue::make_object(it.object_id, "Ljava/util/Iterator;")}, nx);
            if (nx.type == DalvikType::STRING_REF) names.emplace_back(nx.string_val);
            else if (nx.type == DalvikType::OBJECT_REF) names.push_back("o" + std::to_string(nx.object_id));
        }
        return names;
    };
    ApiCallTrace::Status st;
    r = call("stringPropertyNames", {}, &st);
    const bool spn_obj = r.type == DalvikType::OBJECT_REF && r.object_id != 0;
    const auto names = spn_obj ? iter_names(r.object_id) : std::vector<std::string>{};
    record("r29.7 stringPropertyNames answers a non-null Set (IMPLEMENTED)",
           spn_obj && st == ApiCallTrace::Status::IMPLEMENTED);
    record("r29.8 the stringPropertyNames Set iterates the stored keys",
           names.size() == 2 && names[0] == "k1" && names[1] == "k2",
           "n=" + std::to_string(names.size()));
    r = call("keySet", {}, &st);
    const auto keys = (r.type == DalvikType::OBJECT_REF && r.object_id)
                          ? iter_names(r.object_id) : std::vector<std::string>{};
    record("r29.9 keySet answers a non-null Set with the same keys",
           st == ApiCallTrace::Status::IMPLEMENTED && keys.size() == 2 && keys[0] == "k1" && keys[1] == "k2");

    // entrySet: Map.Entry elements with getKey()/getValue().
    r = call("entrySet", {}, &st);
    bool entry_ok = r.type == DalvikType::OBJECT_REF && r.object_id != 0 &&
                    st == ApiCallTrace::Status::IMPLEMENTED;
    std::string ek, ev;
    if (entry_ok) {
        DalvikValue it;
        bridge(e, "Ljava/util/Set;", "iterator",
               {DalvikValue::make_object(r.object_id, "Ljava/util/Set;")}, it);
        DalvikValue has, nx;
        bridge(e, "Ljava/util/Iterator;", "hasNext",
               {DalvikValue::make_object(it.object_id, "Ljava/util/Iterator;")}, has);
        bridge(e, "Ljava/util/Iterator;", "next",
               {DalvikValue::make_object(it.object_id, "Ljava/util/Iterator;")}, nx);
        if (nx.type == DalvikType::OBJECT_REF && nx.object_id != 0) {
            // The engine hands the receiver's RUNTIME class (the F-C4-576
            // arm keys on SimpleImmutableEntry), as the invoke path does.
            std::string eclz = "Ljava/util/Map$Entry;";
            heap.get_object_class(nx.object_id, eclz);
            DalvikValue k, v;
            bridge(e, eclz, "getKey",
                   {DalvikValue::make_object(nx.object_id, eclz)}, k);
            bridge(e, eclz, "getValue",
                   {DalvikValue::make_object(nx.object_id, eclz)}, v);
            if (k.type == DalvikType::STRING_REF) ek = k.string_val;
            if (v.type == DalvikType::STRING_REF) ev = v.string_val;
        }
    }
    record("r29.10 entrySet elements are Map.Entry with getKey()/getValue()",
           entry_ok && ek == "k1" && ev == "v2",
           "key=" + ek + " value=" + ev);

    // Empty table: non-null, empty views (OpenJDK law).
    const uint32_t empty_props = heap.allocate("Ljava/util/Properties;", 0, 0);
    DalvikValue er;
    bridge(e, P, "stringPropertyNames",
           {DalvikValue::make_object(empty_props, P)}, er, &st);
    const auto en = (er.type == DalvikType::OBJECT_REF && er.object_id)
                        ? iter_names(er.object_id) : std::vector<std::string>{"?"};
    record("r29.11 an empty Properties answers a non-null EMPTY stringPropertyNames",
           er.type == DalvikType::OBJECT_REF && er.object_id != 0 && en.empty(),
           "n=" + std::to_string(en.size()));
}

// ── F-BG-31 (Enum.<init> ordinal) ──────────────────────────────────────
static void run_fbg31(DalvikExecutionEngine& e) {
    std::cout << "-- F-BG-31 Enum.<init> --\n";
    auto& heap = e.get_heap_public();
    auto mk = [&](const char* name, int32_t ord) {
        const uint32_t o = heap.allocate("Lcom/example/Color;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st;
        bridge(e, "Ljava/lang/Enum;", "<init>",
               {DalvikValue::make_object(o, "Lcom/example/Color;"),
                DalvikValue::make_string(name, 0), DalvikValue::make_int(ord)}, out, &st);
        return std::make_pair(o, st == ApiCallTrace::Status::IMPLEMENTED);
    };
    auto [red, ok1] = mk("RED", 0);
    auto [green, ok2] = mk("GREEN", 1);
    auto [blue, ok3] = mk("BLUE", 2);
    record("r31.1 Enum.<init>(name, ordinal) is IMPLEMENTED and stores ordinal",
           ok1 && ok2 && ok3 && int_field(e, red, "ordinal") == 0 &&
               int_field(e, green, "ordinal") == 1 && int_field(e, blue, "ordinal") == 2,
           "ordinals=" + std::to_string(int_field(e, red, "ordinal")) + "," +
               std::to_string(int_field(e, green, "ordinal")) + "," +
               std::to_string(int_field(e, blue, "ordinal")));
    auto nm = heap.get_object_field(green, "enum_name");
    record("r31.2 Enum.<init> stores the constant name",
           nm && nm->type == DalvikType::STRING_REF && std::string(nm->string_val) == "GREEN");
    DalvikValue o2;
    bridge(e, "Ljava/lang/Enum;", "ordinal",
           {DalvikValue::make_object(blue, "Lcom/example/Color;")}, o2);
    record("r31.3 Enum.ordinal() answers the declaration order per constant",
           o2.type == DalvikType::INT32 && o2.int_val == 2,
           "ordinal=" + std::to_string(o2.type == DalvikType::INT32 ? o2.int_val : -1));
    DalvikValue n2;
    bridge(e, "Ljava/lang/Enum;", "name",
           {DalvikValue::make_object(blue, "Lcom/example/Color;")}, n2);
    record("r31.4 Enum.name() answers the stored name",
           n2.type == DalvikType::STRING_REF && std::string(n2.string_val) == "BLUE",
           "name=" + std::string(n2.type == DalvikType::STRING_REF ? n2.string_val : "<null>"));
}

// ── F-BG-34 (Character identifier laws) ────────────────────────────────
static void run_fbg34(DalvikExecutionEngine& e) {
    std::cout << "-- F-BG-34 Character identifier laws --\n";
    auto law = [&](const char* m, DalvikType t, int32_t c) {
        DalvikValue a;
        if (t == DalvikType::CHAR) a = DalvikValue::make_char((uint16_t)c);
        else a = DalvikValue::make_int(c);
        DalvikValue out;
        ApiCallTrace::Status st;
        bridge(e, "Ljava/lang/Character;", m, {a}, out, &st);
        return std::make_pair(st == ApiCallTrace::Status::IMPLEMENTED &&
                                  out.type == DalvikType::BOOLEAN && out.bool_val,
                              st == ApiCallTrace::Status::IMPLEMENTED);
    };
    using DT = DalvikType;
    struct Row { const char* m; DT t; int32_t c; bool want; const char* what; };
    const Row rows[] = {
        {"isJavaIdentifierStart", DT::INT32, 't', true, "letter starts"},
        {"isJavaIdentifierStart", DT::INT32, '_', true, "_ starts"},
        {"isJavaIdentifierStart", DT::INT32, '$', true, "$ starts"},
        {"isJavaIdentifierStart", DT::INT32, '9', false, "digit does not start"},
        {"isJavaIdentifierStart", DT::INT32, ' ', false, "space does not start"},
        {"isJavaIdentifierStart", DT::INT32, '-', false, "'-' does not start"},
        {"isJavaIdentifierPart", DT::INT32, '9', true, "digit is a part"},
        {"isJavaIdentifierPart", DT::INT32, 'h', true, "letter is a part"},
        {"isJavaIdentifierPart", DT::INT32, '-', false, "'-' is not a part"},
        {"isJavaIdentifierPart", DT::INT32, 0x7F, true, "DEL is identifier-ignorable (part)"},
        {"isJavaIdentifierStart", DT::CHAR, 'x', true, "CHAR-typed argument is accepted"},
        {"isJavaIdentifierPart", DT::CHAR, '5', true, "CHAR-typed digit is a part"},
        {"isJavaIdentifierStart", DT::INT32, 0x00E9, true, "non-ASCII BMP treated as identifier char (documented approximation)"},
    };
    int n = 1;
    for (const auto& r : rows) {
        auto [got, impl] = law(r.m, r.t, r.c);
        record(std::string("r34.") + std::to_string(n++) + " " + r.m + "(" +
                   std::to_string(r.c) + ") " + r.what,
               impl && got == r.want);
    }
}

// ── F-BG-39 / F-BG-40 (Date constructor and getTime) ───────────────────
static void run_fbg3940(DalvikExecutionEngine& e) {
    std::cout << "-- F-BG-39/40 Date ctor + getTime --\n";
    auto& heap = e.get_heap_public();
    const int64_t ms = 1600000000123LL;
    const uint32_t d = heap.allocate("Ljava/util/Date;", 0, 0);
    DalvikValue out;
    ApiCallTrace::Status st;
    bridge(e, "Ljava/util/Date;", "<init>",
           {DalvikValue::make_object(d, "Ljava/util/Date;"), DalvikValue::make_long(ms)},
           out, &st);
    auto f = heap.get_object_field(d, "__cal_millis__");
    record("r39.1 Date.<init>(long) initializes the RECEIVER object",
           st == ApiCallTrace::Status::IMPLEMENTED && f && f->type == DalvikType::INT64 &&
               f->long_val == ms,
           "millis=" + std::to_string(f && f->type == DalvikType::INT64 ? f->long_val : -1));
    record("r39.2 Date.<init> never answers a different fresh object",
           !(out.type == DalvikType::OBJECT_REF && out.object_id != 0 && out.object_id != d));
    DalvikValue t;
    bridge(e, "Ljava/util/Date;", "getTime",
           {DalvikValue::make_object(d, "Ljava/util/Date;")}, t, &st);
    record("r40.1 Date.getTime() answers a long (the millis)",
           st == ApiCallTrace::Status::IMPLEMENTED && t.type == DalvikType::INT64 && t.long_val == ms,
           "type=" + std::to_string((int)t.type));
    // Control: Calendar.getTime() still answers a Date object.
    const uint32_t cal = heap.allocate("Ljava/util/GregorianCalendar;", 0, 0);
    heap.set_object_field(cal, "__cal_millis__", DalvikValue::make_long(ms));
    DalvikValue ct;
    bridge(e, "Ljava/util/GregorianCalendar;", "getTime",
           {DalvikValue::make_object(cal, "Ljava/util/GregorianCalendar;")}, ct, &st);
    bool ok = ct.type == DalvikType::OBJECT_REF && ct.object_id != 0;
    if (ok) {
        auto cm = heap.get_object_field(ct.object_id, "__cal_millis__");
        ok = cm && cm->type == DalvikType::INT64 && cm->long_val == ms;
    }
    record("r40.2 control: Calendar.getTime() answers a Date object carrying the millis", ok);
}

// ── F-BG-38 (boxed-key fidelity through the CollectionShadow) ──────────
static void run_fbg38(DalvikExecutionEngine& e, flw::ShadowRegistry& reg) {
    std::cout << "-- F-BG-38 boxed-key fidelity --\n";
    auto& heap = e.get_heap_public();
    const uint32_t map = heap.allocate("Ljava/util/HashMap;", 0, 0);
    const uint32_t box = heap.allocate("Ljava/lang/Character;", 0, 0);
    heap.set_object_field(box, "__string_value__", DalvikValue::make_string("d", 0));
    heap.set_object_field(box, "value", DalvikValue::make_int('d'));
    auto dispatch = [&](const std::string& m, std::vector<flw::CallContext::Arg> args,
                        const std::string& cls = "Ljava/util/HashMap;") {
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = map;
        c.receiver_class = cls;
        c.class_name = cls;
        c.method = m;
        c.args = std::move(args);
        return reg.dispatch(c);
    };
    auto obj_arg = [&](uint32_t oid, const std::string& cls) {
        flw::CallContext::Arg a;
        a.kind = flw::CallContext::Arg::Kind::OBJECT;
        a.object_id = oid;
        a.object_class = cls;
        return a;
    };
    auto str_arg = [&](const std::string& sv) {
        flw::CallContext::Arg a;
        a.kind = flw::CallContext::Arg::Kind::STRING;
        a.string_val = sv;
        return a;
    };
    auto rput = dispatch("put", {obj_arg(box, "Ljava/lang/Character;"), str_arg("x")});
    auto rget = dispatch("get", {obj_arg(box, "Ljava/lang/Character;")});
    record("r38.1 control: HashMap.put/get with a boxed Character key (value equality)",
           rput.handled && rget.handled && rget.ret_kind == flw::CallResult::RetKind::STRING &&
               rget.string_val == "x",
           std::string("get=") + (rget.ret_kind == flw::CallResult::RetKind::STRING ? rget.string_val : std::string("<other>")));
    auto res = dispatch("entrySet", {}, "Ljava/util/HashMap;");
    bool ok = res.handled && res.ret_kind == flw::CallResult::RetKind::OBJECT && res.object_id != 0;
    std::string key_desc;
    if (ok) {
        auto* cs = reg.find_as<flw::CollectionShadow>();
        auto* st = cs ? cs->get_or_create(res.object_id, false) : nullptr;
        // The shadow's entrySet materializes Map$Entry objects into the
        // typed view_elements list (kind 1 = object).
        uint32_t entry = st && !st->view_elements.empty() &&
                                 st->view_elements[0].kind == 1
                             ? st->view_elements[0].object_id : 0;
        if (entry != 0) {
            CallContext kc;
            kc.has_receiver = true;
            kc.receiver_id = entry;
            kc.receiver_class = "Ljava/util/Map$Entry;";
            kc.class_name = "Ljava/util/Map$Entry;";
            kc.method = "getKey";
            auto kr = reg.dispatch(kc);
            if (kr.handled && kr.ret_kind == flw::CallResult::RetKind::OBJECT && kr.object_id != 0) {
                key_desc = "object:o" + std::to_string(kr.object_id);
                ok = ok && kr.object_id == box;  // the SAME box, class preserved
            } else if (kr.handled) {
                key_desc = "kind=" + std::to_string((int)kr.ret_kind);
            }
        } else {
            key_desc = "no-entry";
        }
    }
    record("r38.2 entrySet().getKey() hands back the real Character box, not the normalized string",
           ok && key_desc.rfind("object:", 0) == 0, key_desc);
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== fbg2241_bridge_laws — F-BG-22..41 integration battery ==\n";
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);

    run_fbg23(engine);
    run_fbg22(engine, registry);
    run_fbg29(engine);
    run_fbg31(engine);
    run_fbg34(engine);
    run_fbg3940(engine);
    run_fbg38(engine, registry);

    std::cout << "fbg2241_bridge_laws: " << g_pass << " passed, " << g_fail
              << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

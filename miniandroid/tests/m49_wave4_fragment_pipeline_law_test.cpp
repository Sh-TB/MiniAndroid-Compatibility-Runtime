// M49 WAVE-4 FRAGMENT-PIPELINE LAW TEST — battery member #110.
//
// WHY THIS TEST EXISTS: the Wave-4 fragment-pipeline laws pinned a chain
// of generic runtime defects that kept R8-obfuscated androidx fragment
// apps (and one canonical app) at DEFAULT_BACKGROUND_ONLY. This test
// law-pins the unit-level contracts:
//
// F-NEW-946a (the inflater-context law): AOSP LayoutInflater.from(ctx)
// wraps the Context; getContext() answers it. Real androidx
// onCreateView bodies read inflater.context as their FIRST statement
// (itsfrz tictactoe-5 NavHostFragment.t's Kotlin intrinsic:
// "inflater.context must not be null" — the pre-law null killed the
// whole fragment view chain). cloneInContext rebinds; an unbound
// inflater passes through (honest miss).
//
// F-NEW-946e (the TypedArray STRING stage): AOSP AttributeResolution
// serves EVERY attr type from the XML stage. The pre-law F-NEW-175
// producer served int-family only — a real-Dex constructor reading a
// STRING attr (the FragmentContainerView internal ctor's android:name)
// answered NULL and the ctor's WHOLE fragment transaction block skipped
// (itsfrz: no factory instantiate, no add, no commitNow; the app died
// at the NavHostFragment cast). LAW: STRING-typed XML recs land in
// array_string[i] (the F-M41-911c reader slot) with presence + type.

#include <cstdio>
#include <string>
#include <vector>
#include "../src/dex/dalvik_engine_types.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/resources/attribute_set_store.h"
#include "../src/resources/res_value.h"

using miniandroid::dalvik::DalvikHeap;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
namespace flw = miniandroid::framework;
namespace res = miniandroid::resources;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& name,
                  const std::string& detail = "") {
    std::printf("%s %s%s%s\n", ok ? "[PASS]" : "[FAIL]", name.c_str(),
                detail.empty() ? "" : " — ", detail.c_str());
    ok ? ++g_pass : ++g_fail;
}

static flw::CallContext::Arg obj_arg(uint32_t oid,
                                     const std::string& cls) {
    flw::CallContext::Arg a;
    a.kind = flw::CallContext::Arg::Kind::OBJECT;
    a.object_id = oid;
    a.object_class = cls;
    return a;
}

// ── I: the inflater-context law (F-NEW-946a) ────────────────────────────
static void test_inflater_context() {
    std::printf("[I] F-NEW-946a the inflater-context law\n");
    DalvikHeap heap;
    flw::DalvikHeapAdapter adapter{&heap};
    flw::LayoutInflaterShadow inflater;
    inflater.init(&adapter);

    // I1: from(Context) answers the shared singleton.
    uint32_t ctx1 = heap.allocate("Landroid/app/Activity;", 0, 0);
    uint32_t singleton = 0;
    {
        flw::CallContext ctx;
        ctx.method = "from";
        ctx.args.push_back(obj_arg(ctx1, "Landroid/app/Activity;"));
        auto rx = inflater.dispatch(ctx);
        check(rx.handled &&
                  rx.ret_kind == flw::CallResult::RetKind::OBJECT &&
                  rx.object_id != 0,
              "I1 from(Context) answers the shared singleton");
        singleton = rx.object_id;
    }
    // I2: getContext on the singleton answers the bound context.
    {
        flw::CallContext c2;
        c2.method = "getContext";
        c2.has_receiver = true;
        c2.receiver_id = singleton;
        auto r2 = inflater.dispatch(c2);
        check(r2.handled && r2.ret_kind == flw::CallResult::RetKind::OBJECT &&
                  r2.object_id == ctx1,
              "I2 getContext answers the from() context");
    }
    // I3: cloneInContext(Context2) rebinds (the AOSP clone contract).
    uint32_t ctx2 = heap.allocate("Landroid/app/Activity;", 0, 0);
    {
        flw::CallContext ctx;
        ctx.method = "cloneInContext";
        ctx.args.push_back(obj_arg(ctx2, "Landroid/app/Activity;"));
        auto rx = inflater.dispatch(ctx);
        check(rx.handled && rx.object_id != 0, "I3a cloneInContext answers");
        flw::CallContext c2;
        c2.method = "getContext";
        c2.has_receiver = true;
        c2.receiver_id = rx.object_id;
        auto r2 = inflater.dispatch(c2);
        std::string db = "handled=" + std::to_string(r2.handled ? 1 : 0) +
                         " oid=" + std::to_string(r2.object_id) +
                         " want=" + std::to_string(ctx2);
        check(r2.handled && r2.object_id == ctx2,
              "I3b getContext answers the CLONED context", db);
    }
    // I4: getContext on an UNBOUND inflater passes through (honest miss).
    {
        uint32_t fresh = heap.allocate("Landroid/view/LayoutInflater;", 0, 0);
        flw::CallContext c2;
        c2.method = "getContext";
        c2.has_receiver = true;
        c2.receiver_id = fresh;
        auto r2 = inflater.dispatch(c2);
        check(!r2.handled, "I4 unbound inflater getContext passes through");
    }
}

// ── T: the TypedArray STRING stage (F-NEW-946e) ─────────────────────────
static void test_typedarray_string_stage() {
    std::printf("[T] F-NEW-946e the TypedArray STRING stage\n");
    DalvikHeap heap;
    flw::DalvikHeapAdapter adapter{&heap};
    flw::ActivityShadow acts;
    acts.init(&adapter);

    // The XML AttributeSet marker carrying android:name (resid
    // 0x01010003) as a STRING — the FCV element's real shape.
    uint32_t attrs = heap.allocate("Landroid/util/AttributeSet;", 0, 0);
    {
        std::vector<res::XmlAttrRecord> recs;
        res::XmlAttrRecord r;
        r.resid = 0x01010003;  // android:name
        r.type = res::DataType::STRING;
        r.str = "androidx.navigation.fragment.NavHostFragment";
        recs.push_back(r);
        res::AttributeSetStore::instance().install(attrs, recs);
    }
    // The styleable int[] (F-036 heap-array convention): [android:name].
    uint32_t styleable = heap.allocate("[I", 0, 0);
    {
        if (auto* o = heap.get(styleable)) {
            o->is_array = true;
            o->array_store.push_back(DalvikValue::make_int(0x01010003));
            o->fields["__array_length__"] = DalvikValue::make_int(1);
        }
    }

    // T1: obtainStyledAttributes(attrs, styleable) materializes the TA.
    uint32_t ta = 0;
    {
        flw::CallContext ctx;
        ctx.method = "obtainStyledAttributes";
        ctx.args.push_back(obj_arg(attrs, "Landroid/util/AttributeSet;"));
        ctx.args.push_back(obj_arg(styleable, "[I"));
        auto rx = acts.dispatch(ctx);
        check(rx.handled && rx.ret_kind == flw::CallResult::RetKind::OBJECT &&
                  rx.object_id != 0,
              "T1 obtainStyledAttributes answers a TypedArray");
        ta = rx.object_id;
    }
    // T2: the STRING slot law — array_string[0] holds the XML string.
    {
        bool found = false;
        std::string sv;
        if (auto* o = heap.get(ta)) {
            auto sf = o->fields.find("array_string[0]");
            if (sf != o->fields.end() &&
                sf->second.type == DalvikType::STRING_REF) {
                sv = sf->second.string_val;
                found = true;
            }
        }
        check(found && sv == "androidx.navigation.fragment.NavHostFragment",
              "T2 the STRING slot holds the XML value",
              sv.substr(0, 44));
    }
    // T3: presence + type agree with THIS call (the F-NEW-197 staleness
    // law extended to string slots).
    {
        bool ok = false;
        if (auto* o = heap.get(ta)) {
            auto pf = o->fields.find("array_present[0]");
            auto tf = o->fields.find("array_type[0]");
            ok = pf != o->fields.end() &&
                 pf->second.type == DalvikType::INT32 &&
                 pf->second.int_val == 1 &&
                 tf != o->fields.end() &&
                 tf->second.type == DalvikType::INT32 &&
                 tf->second.int_val == (int32_t)res::DataType::STRING;
        }
        check(ok, "T3 presence=1 and type=STRING recorded");
    }
    // T4: an int-family attr still rides the legacy path (no string
    // slot, decoded data present) — the law changed ONLY the STRING arm.
    {
        uint32_t attrs2 = heap.allocate("Landroid/util/AttributeSet;", 0, 0);
        {
            std::vector<res::XmlAttrRecord> recs;
            res::XmlAttrRecord r;
            r.resid = 0x01010014;  // android:id-ish int slot
            r.type = res::DataType::INT_BOOLEAN;
            r.data = 1;
            recs.push_back(r);
            res::AttributeSetStore::instance().install(attrs2, recs);
        }
        uint32_t st2 = heap.allocate("[I", 0, 0);
        if (auto* o = heap.get(st2)) {
            o->is_array = true;
            o->array_store.push_back(DalvikValue::make_int(0x01010014));
            o->fields["__array_length__"] = DalvikValue::make_int(1);
        }
        flw::CallContext ctx;
        ctx.method = "obtainStyledAttributes";
        ctx.args.push_back(obj_arg(attrs2, "Landroid/util/AttributeSet;"));
        ctx.args.push_back(obj_arg(st2, "[I"));
        auto rx = acts.dispatch(ctx);
        bool ok = false;
        if (rx.handled && rx.object_id != 0) {
            if (auto* o = heap.get(rx.object_id)) {
                auto df = o->fields.find("array[0]");
                auto sf = o->fields.find("array_string[0]");
                ok = df != o->fields.end() &&
                     df->second.type == DalvikType::INT32 &&
                     df->second.int_val == 1 &&
                     sf == o->fields.end();
            }
        }
        check(ok, "T4 int-family slots unchanged (no string slot, raw data)");
    }
}

int main() {
    std::printf("M49 Wave-4 fragment-pipeline law test (battery #110)\n");
    test_inflater_context();
    test_typedarray_string_stage();
    std::printf("=== m49_wave4: %d pass, %d fail ===\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

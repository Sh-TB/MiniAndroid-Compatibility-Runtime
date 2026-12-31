// intent_extras_law_test.cpp — F-BG-18 revalidation (#775 comment 8232908270).
//
// AOSP contract (Intent / Bundle): an extra is stored by the INVOKED putExtra
// overload — putExtra(String, boolean) stores a Boolean, putExtra(String, int)
// an Integer, putExtra(String, String) a String. Each typed getter reads ONLY
// its own type: a value of another type answers the caller's default (Bundle
// logs a type warning), an absent key answers the default too. No cross-type
// conversion exists on Android, so none is modelled here.
//
// The engine's #705 BOOLEAN-ARG law remaps a Dalvik Z register to an INT-kind
// shadow argument (both payloads), so the shadow decides by the call-site
// prototype carried in CallContext.descriptor (F-BG-18, this campaign).
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_activity.h"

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
static const char* IC = "Landroid/content/Intent;";
static flw::CallContext::Arg sarg(const std::string& s) { flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::STRING; a.string_val = s; return a; }
static flw::CallContext::Arg iarg(int32_t v) { flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::INT; a.int_val = v; a.bool_val = (v != 0); return a; }  // the #705 remap shape
static flw::CallContext::Arg barg(bool v) { flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::BOOL; a.bool_val = v; a.int_val = v ? 1 : 0; return a; }

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== intent_extras_law — F-BG-18 put/get typed extras ==\n";
    DalvikExecutionEngine e;
    e.config_.trace_cap = 4000;
    flw::ShadowRegistry reg;
    flw::register_platform_shadows(reg);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(&e.get_heap_public(), &e);
    reg.set_heap(heap_adapter.get());
    e.set_shadow_registry(&reg);
    const uint32_t intent = e.get_heap_public().allocate(IC, 0, 0);

    auto call = [&](const std::string& m, const std::string& proto, std::vector<flw::CallContext::Arg> a) {
        CallContext c;
        c.has_receiver = true; c.receiver_id = intent; c.receiver_class = IC;
        c.class_name = IC; c.method = m; c.descriptor = proto; c.args = std::move(a);
        return reg.dispatch(c);
    };
    auto put_i = [&](const char* k, int32_t v) { return call("putExtra", "(Ljava/lang/String;I)Landroid/content/Intent;", {sarg(k), iarg(v)}); };
    auto put_z = [&](const char* k, int32_t v) { return call("putExtra", "(Ljava/lang/String;Z)Landroid/content/Intent;", {sarg(k), iarg(v)}); };  // Z register arrives INT-kind
    auto put_s = [&](const char* k, const char* v) { return call("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;", {sarg(k), sarg(v)}); };
    auto get_i = [&](const char* k, int32_t d) { return call("getIntExtra", "(Ljava/lang/String;I)I", {sarg(k), iarg(d)}).int_val; };
    auto get_z = [&](const char* k, bool d) { return call("getBooleanExtra", "(Ljava/lang/String;Z)Z", {sarg(k), barg(d)}).bool_val; };
    auto get_s = [&](const char* k) { return call("getStringExtra", "(Ljava/lang/String;)Ljava/lang/String;", {sarg(k)}); };

    put_i("num", 7);
    record("e.1 putExtra(num, 7) → getIntExtra(num, -1) == 7", get_i("num", -1) == 7);
    put_z("flag", 1);
    record("e.2 putExtra(flag, true) [Z register, INT-kind arg] → getBooleanExtra(flag, false) == true  (the reported defect)", get_z("flag", false) == true);
    put_z("off", 0);
    record("e.3 putExtra(off, false) → getBooleanExtra(off, true) == false (a false value is not the default)", get_z("off", true) == false);
    CallResult r4 = call("putExtra", "(Ljava/lang/String;Z)Landroid/content/Intent;", {sarg("flag2"), barg(true)});
    record("e.4 putExtra(flag2, true) with a BOOL-kind argument → getBooleanExtra(flag2, false) == true",
           r4.handled && get_z("flag2", false) == true);
    put_s("text", "x");
    record("e.5 putExtra(text, \"x\") → getStringExtra(text) == \"x\"", get_s("text").handled && get_s("text").string_val == "x");
    record("e.6 missing keys answer the caller's default (int 42 / boolean true / String null)",
           get_i("zz", 42) == 42 && get_z("zz", true) == true && get_s("zz").ret_kind == flw::CallResult::RetKind::NULL_REF);
    record("e.7 cross-type reads answer the default — no conversion: getIntExtra(flag) == -1, getBooleanExtra(num) == true (default)",
           get_i("flag", -1) == -1 && get_z("num", true) == true);
    record("e.8 an Integer 1 is not a Boolean: putExtra(one, 1) [I proto] → getBooleanExtra(one, false) == false",
           put_i("one", 1).handled && get_z("one", false) == false);
    record("e.9 a Boolean is not an Integer: getIntExtra(off, 5) == 5 (default)", get_i("off", 5) == 5);
    record("e.10 a String is not an Integer: getIntExtra(text, 5) == 5", get_i("text", 5) == 5);
    record("e.11 hasExtra sees every typed table", call("hasExtra", "(Ljava/lang/String;)Z", {sarg("flag")}).bool_val &&
           call("hasExtra", "(Ljava/lang/String;)Z", {sarg("num")}).bool_val && call("hasExtra", "(Ljava/lang/String;)Z", {sarg("text")}).bool_val &&
           !call("hasExtra", "(Ljava/lang/String;)Z", {sarg("zz")}).bool_val);
    CallResult rm = call("removeExtra", "(Ljava/lang/String;)Landroid/content/Intent;", {sarg("num")});
    record("e.12 removeExtra(num) → getIntExtra(num, -1) == -1 and hasExtra(num) is false; absent key is a no-op",
           rm.handled && get_i("num", -1) == -1 && !call("hasExtra", "(Ljava/lang/String;)Z", {sarg("num")}).bool_val &&
           call("removeExtra", "(Ljava/lang/String;)Landroid/content/Intent;", {sarg("zz")}).handled);
    record("e.13 the other extras survive removeExtra", get_z("flag", false) == true && get_s("text").string_val == "x");
    std::cout << "intent_extras_law: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

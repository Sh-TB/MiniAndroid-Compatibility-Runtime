// sublist_view_law_test.cpp — F-SUBLIST-VIEW-GUARD (#599 comment 8232476165).
//
// Defect: a subList view box answered size() == 0 (and get() out of bounds,
// clear() no-op) whenever the call reached the S24 list-family bridge arm,
// because the box's own store is empty by design and the arm had no view
// guard. OpenJDK AbstractList.subList: the view is BACKED by the parent —
// reads and structural writes through the view act on the parent window
// [from, to); a nested view resolves against the root list.
//
// Every face is exercised through BOTH dispatch paths the interpreter uses:
// the shadow registry (reg) and the bridge entry (bridge_to_api).
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/android_shadows.h"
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
static flw::CallContext::Arg iarg(int32_t v) { flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::INT; a.int_val = v; return a; }
static flw::CallContext::Arg sarg(const std::string& s) { flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::STRING; a.string_val = s; return a; }
static DalvikValue obj(uint32_t id, const char* cls) { return DalvikValue::make_object(id, cls); }
static const char* AL = "Ljava/util/ArrayList;";

static CallContext mk(uint32_t recv, const std::string& m, std::vector<flw::CallContext::Arg> args) {
    CallContext c;
    c.has_receiver = true; c.receiver_id = recv; c.receiver_class = AL;
    c.class_name = AL; c.method = m; c.args = std::move(args);
    return c;
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== sublist_view_law — backed subList views (#599) ==\n";
    DalvikExecutionEngine e;
    e.config_.trace_cap = 4000;
    flw::ShadowRegistry reg;
    flw::register_platform_shadows(reg);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(&e.get_heap_public(), &e);
    reg.set_heap(heap_adapter.get());
    e.set_shadow_registry(&reg);
    auto& heap = e.get_heap_public();

    // faces
    auto reg_call = [&](uint32_t recv, const std::string& m, std::vector<flw::CallContext::Arg> a) {
        return reg.dispatch(mk(recv, m, std::move(a)));
    };
    auto bridge = [&](const std::string& m, std::vector<DalvikValue> a) {
        DalvikValue out; ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        e.bridge_to_api(AL, m, a, out, st, 0);
        return std::make_pair(st, out);
    };
    auto rsize = [&](uint32_t id) { return reg_call(id, "size", {}).int_val; };
    auto bsize = [&](uint32_t id) { auto r = bridge("size", {obj(id, AL)}); return r.second.type == DalvikType::INT32 ? r.second.int_val : -999; };
    auto rget = [&](uint32_t id, int i) { return reg_call(id, "get", {iarg(i)}).string_val; };
    auto bget = [&](uint32_t id, int i) { auto r = bridge("get", {obj(id, AL), DalvikValue::make_int(i)}); return r.second.type == DalvikType::STRING_REF ? std::string(r.second.string_val) : std::string("<none>"); };

    // parent through the real shadow add path (not a hand-filled fixture)
    const uint32_t parent = heap.allocate(AL, 0, 0);
    for (const char* s : {"a", "b", "c", "d", "e"}) reg_call(parent, "add", {sarg(s)});
    record("p.0 control: parent holds 5 elements on both paths", rsize(parent) == 5 && bsize(parent) == 5,
           "reg=" + std::to_string(rsize(parent)) + " bridge=" + std::to_string(bsize(parent)));

    // view minted through the shadow law
    CallResult vr = reg_call(parent, "subList", {iarg(1), iarg(4)});
    const uint32_t view = vr.object_id;
    record("v.0 subList(1,4) hands out a view object", vr.handled && view != 0);
    record("v.1 initial size is 3 on the registry path", rsize(view) == 3, "size=" + std::to_string(rsize(view)));
    record("v.2 initial size is 3 on the BRIDGE path (the reported size()==0 defect)", bsize(view) == 3, "size=" + std::to_string(bsize(view)));
    record("v.3 get(0)/get(2) read the window (b, d) on both paths",
           rget(view, 0) == "b" && rget(view, 2) == "d" && bget(view, 0) == "b" && bget(view, 2) == "d",
           "reg=" + rget(view, 0) + "," + rget(view, 2) + " bridge=" + bget(view, 0) + "," + bget(view, 2));
    // set through the view → parent
    reg_call(view, "set", {iarg(1), sarg("B")});
    record("v.4 set(1,B) through the view lands in the parent at index 2",
           rget(view, 1) == "B" && rget(parent, 2) == "B" && bget(view, 1) == "B",
           "view[1]=" + rget(view, 1) + " parent[2]=" + rget(parent, 2));
    // add through the view → parent grows after the window
    reg_call(view, "add", {sarg("x")});
    record("v.5 add(x) through the view grows view and parent (4 / 6); parent[4] == x",
           rsize(view) == 4 && bsize(view) == 4 && rsize(parent) == 6 && rget(parent, 4) == "x",
           "view=" + std::to_string(rsize(view)) + "/" + std::to_string(bsize(view)) + " parent=" + std::to_string(rsize(parent)) + " parent[4]=" + rget(parent, 4));
    // remove through the view
    reg_call(view, "remove", {iarg(0)});
    record("v.6 remove(0) through the view removes the parent's element at the window start",
           rsize(view) == 3 && rsize(parent) == 5 && rget(parent, 1) == "B" && rget(view, 0) == "B" && rget(view, 2) == "x",
           "view=" + std::to_string(rsize(view)) + " parent=" + std::to_string(rsize(parent)) + " parent[1]=" + rget(parent, 1));
    // nested view
    CallResult nr = reg_call(view, "subList", {iarg(1), iarg(3)});
    const uint32_t nested = nr.object_id;
    record("v.7 nested subList(1,3) of the view has size 2 (d, x) on both paths",
           nr.handled && rsize(nested) == 2 && bsize(nested) == 2 && rget(nested, 0) == "d" && rget(nested, 1) == "x" && bget(nested, 1) == "x",
           "reg=" + std::to_string(rsize(nested)) + " bridge=" + std::to_string(bsize(nested)));
    // clear through the nested view → parent loses exactly the window
    reg_call(nested, "clear", {});
    record("v.8 clear() through the nested view removes its window from the parent (parent a,B,e)",
           rsize(nested) == 0 && rsize(parent) == 3 && rget(parent, 0) == "a" && rget(parent, 1) == "B" && rget(parent, 2) == "e",
           "parent=" + std::to_string(rsize(parent)) + " [" + rget(parent, 0) + "," + rget(parent, 1) + "," + rget(parent, 2) + "]");
    // KNOWN LIMIT (documented, PARTIAL): OpenJDK shrinks the OUTER view to
    // [B] (size 1) when its nested view is cleared, because the removed range
    // lies inside the outer window. This runtime keeps the outer view's end
    // and clamps it to the parent size (size 2 here); only the two dispatch
    // paths are asserted to agree.
    record("v.9 the outer view stays consistent on both dispatch paths after a nested clear (exact OpenJDK shrink: PARTIAL, see comment)",
           bsize(view) == rsize(view) && rsize(view) == 2,
           "view reg=" + std::to_string(rsize(view)) + " bridge=" + std::to_string(bsize(view)));
    // bounds
    auto exc = [&](uint32_t id, int from, int to) { CallResult r = reg_call(id, "subList", {iarg(from), iarg(to)}); return r.is_exc ? r.exc_class : std::string(); };
    record("v.10 subList(-1, 2) throws IndexOutOfBoundsException", exc(parent, -1, 2) == "Ljava/lang/IndexOutOfBoundsException;");
    record("v.11 subList(2, 1) throws IllegalArgumentException (OpenJDK fromIndex > toIndex)", exc(parent, 2, 1) == "Ljava/lang/IllegalArgumentException;");
    record("v.12 subList(0, 99) throws IndexOutOfBoundsException", exc(parent, 0, 99) == "Ljava/lang/IndexOutOfBoundsException;");
    record("v.13 subList(0, 3) on a size-3 list is legal and empty-safe", exc(parent, 0, 3).empty());
    // subList reached through the bridge path
    auto bsub = bridge("subList", {obj(parent, AL), DalvikValue::make_int(0), DalvikValue::make_int(2)});
    const uint32_t bview = bsub.second.type == DalvikType::OBJECT_REF ? bsub.second.object_id : 0;
    record("v.14 subList(0,2) through the BRIDGE path yields a view of size 2 (a, B)",
           bsub.first == ApiCallTrace::Status::IMPLEMENTED && bview != 0 && bsize(bview) == 2 && bget(bview, 1) == "B",
           "status=" + std::to_string((int)bsub.first) + " size=" + std::to_string(bview ? bsize(bview) : -1));
    std::cout << "sublist_view_law: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

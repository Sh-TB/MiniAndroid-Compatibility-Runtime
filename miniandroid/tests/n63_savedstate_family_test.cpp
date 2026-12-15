// n63_savedstate_family_test.cpp — the W46 savedstate family battery
// (M27 FOCUSED RE-DERIVATION, 2026-12-15).
//
// PROVENANCE: the original n63 battery (18 rows, engine-driven) was built
// on the lost REC-22 lineage (#597 comment 7709450160, commit 52040fb20 —
// never pushed); its law diff + the 18/18 run log survive sha256-verified
// in Artifact #76 and the LAWS are re-landed here through that artifact.
// This M27 re-derivation drives the REGISTRY-LEVEL rows on current main:
//   W46-1a/1b/1c  the ActivityShadow onSaveInstanceState base face +
//                 the saved-state Bundle store side (round-trip law)
// The engine-level rows (ViewModelStore put/get/keys/clear with the
// onCleared recursive-invoke REPLACE/CLEAR laws, SavedStateHandle
// set/get/contains/getLiveData stable identity, BaseBundle getLong/size,
// the onPause→onSaveInstanceState→onStop cascade) are NOT re-stamped
// here: their bridge entry (DalvikExecutionEngine::bridge_app_runtime_p4)
// is private to the engine and their recorded green faces live in
// Artifact #76's n63_run.log. The laws themselves are on the tree (this
// commit) and the zero-regression proof is battery-seq + the 7-anchor
// gates.
#include "../src/framework/shadow_registry.h"
#include "../src/framework/shadow_view.h"
#include "../src/framework/shadow_activity.h"
#include "../src/framework/shadow_threading.h"
#include <cstdio>
#include <string>

using miniandroid::framework::ShadowRegistry;
using miniandroid::framework::ViewShadow;
using miniandroid::framework::ActivityShadow;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

int main() {
    std::cout << "== n63 — the W46 savedstate family (registry rows) ==\n";

    ShadowRegistry reg;
    reg.register_shadow<ViewShadow>();
    auto* as = reg.register_shadow<ActivityShadow>();

    const uint32_t ACT = 9500, BUNDLE = 9600;
    as->set_current_activity(ACT, "Landroid/app/Activity;");

    // ── W46-1a: onSaveInstanceState handled, void face ────────────────
    {
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = ACT;
        c.receiver_class = "Landroid/app/Activity;";
        c.class_name = "Landroid/app/Activity;";
        c.method = "onSaveInstanceState";
        CallContext::Arg a; a.kind = CallContext::Arg::Kind::OBJECT;
        a.object_id = BUNDLE;
        c.args.push_back(a);
        auto r = reg.dispatch(c);
        record("W46-1a onSaveInstanceState handled (void)",
               r.handled && r.ret_kind == CallResult::RetKind::VOID,
               std::string("handled=") + (r.handled ? "1" : "0"));
    }
    // ── W46-1b: the Bundle is STORED (the round-trip store side) ──────
    {
        record("W46-1b saved-state bundle stored on the shadow",
               as->saved_state_bundle_id() == BUNDLE,
               "bundle=" + std::to_string(as->saved_state_bundle_id()));
    }
    // ── W46-1c: the no-arg super face still handled, store unchanged ──
    {
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = ACT;
        c.receiver_class = "Landroid/app/Activity;";
        c.class_name = "Landroid/app/Activity;";
        c.method = "onSaveInstanceState";
        auto r = reg.dispatch(c);
        record("W46-1c no-arg super face handled, store unchanged",
               r.handled && as->saved_state_bundle_id() == BUNDLE);
    }
    // ── W46-1d: a LATER save replaces the stored Bundle ───────────────
    {
        const uint32_t BUNDLE2 = 9700;
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = ACT;
        c.receiver_class = "Landroid/app/Activity;";
        c.class_name = "Landroid/app/Activity;";
        c.method = "onSaveInstanceState";
        CallContext::Arg a; a.kind = CallContext::Arg::Kind::OBJECT;
        a.object_id = BUNDLE2;
        c.args.push_back(a);
        auto r = reg.dispatch(c);
        record("W46-1d later save replaces the stored bundle",
               r.handled && as->saved_state_bundle_id() == BUNDLE2,
               "bundle=" + std::to_string(as->saved_state_bundle_id()));
    }

    std::cout << "\n== n63 RESULT: " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}

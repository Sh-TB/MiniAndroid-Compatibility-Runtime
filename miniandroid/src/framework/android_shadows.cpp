// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// EXP-051 — Concrete Android framework shadows (implementation)

#include "android_shadows.h"
#include "shadow_registry.h"  // S13 split: registry_->find_as (direct, was carrier)
#include "shadow_allocator.h"  // S13 split: heap_-> field/element access

// UNIFIED_007: real resource pipeline
#include "../resources/resource_runtime.h"
#include "../resources/res_id.h"  // F-NEW-327: complex_unit_to_dimension_pixel_size
#include "../resources/attribute_set_store.h"  // F-NEW-197: XML AttributeSet law
#include "../webview/webview_engine.h"
// ADDITIONAL-AUDIT P1-2: canonical Bitmap pixel store (setImageBitmap law)
#include "bitmap_shadow.h"
#include "default_measure_content.h"  // F-NEW-880 (S42): the default-measure CONTENT law
#include "view_ancestry.h"  // F-NEW-880b (M69): framework_is_subclass — the factual AOSP class table for the shadow-layer family gate
#include "matrix_shadow.h"  // F-NEW-267: the compose hit-test coordinate laws
// S133 WEB-001: the S100 NET-001 HTTPS client is the runtime's existing
// fetch substrate — REUSED for network document loads (no new network code).
#include "../api/http_client.h"
// CODER7 WAVE-7: the ACT-XPKG-RESOLVE / ACT-START launch-gate evidence rows
// (the same FileIoTrace channel the engine dispatch sites record through).
#include "../diagnostics/file_io_trace.h"
#include "../diagnostics/resource_trace.h"  // S16-F GATE 3: consumer assignment events

#include <atomic>
#include <algorithm>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <queue>
#include <sstream>
#include <utility>

// EXP-087 Phase 3 (B2 FIX): JSON for layout_cache.json parsing
#include "../../third_party/nlohmann_json/include/nlohmann/json.hpp"

namespace miniandroid { namespace framework {

using json = nlohmann::json;

// F-NEW-267 (CONT-61): the engine sets this while a DEX touch override
// executes; the CollectionShadow size law probes it for [TOUCHWIN-SIZE].
std::atomic<bool> g_touch_window_active{false};

// ─────────────────────────────────────────────────────────────────────────
// ADDITIONAL-AUDIT P0-3 (runtime class-identity law): every View-returning
// shadow bridge must answer the node's REAL class descriptor, not a generic
// "Landroid/view/View;". AOSP: findViewById/getChildAt/getContentView
// return the actual runtime object — app code check-casts it
// (MaterialButton/Subclass) and instance-of tests it; a wrong identity
// throws CCE or takes the wrong dispatch branch and UI construction dies.
// Object id stays the key; only the descriptor becomes truthful. Falls
// back to the given static descriptor when the node is unknown (legacy
// synthetic objects that have no ViewNode).
// ─────────────────────────────────────────────────────────────────────────
static std::string real_view_class(ViewShadow* views, uint32_t oid,
                                   const std::string& fallback) {
    if (views && oid != 0) {
        if (const auto* n = views->find_node(oid)) {
            if (!n->class_desc.empty()) return n->class_desc;
        }
    }
    return fallback;
}

// ─────────────────────────────────────────────────────────────────────────
// F-120 (R-NEW-387) — AOSP Button default-style gravity law.
//
// S66 visual forensics found Button text painted at the view's top-left
// (TicTacToe R-NEW-358 win frame: marks at cell top-left instead of cell
// centers). Root cause, from the law (NOT the symptom):
//   Upstream platform_frameworks_base:
//     widget/Button.java — every Button constructor resolves
//     com.android.internal.R.attr.buttonStyle:
//         super(context, attrs, com.android.internal.R.attr.buttonStyle)
//     res/values/styles.xml — Widget.Material.Button (the theme's
//     buttonStyle default) declares
//         <item name="android:gravity">center_horizontal|center_vertical</item>
//     widget/TextView.java — the constructor consumes the style bag:
//         case R.styleable.TextView_gravity: mGravity = a.getInt(attr, mGravity)
//   Therefore a freshly constructed Button answers getGravity() ==
//   CENTER_HORIZONTAL|CENTER_VERTICAL before any XML attribute or
//   setGravity() call — the center gravity comes from the STYLE, which is
//   invisible to this runtime's per-attribute inflate path (it only sees
//   android:gravity when the XML literally declares it). Without the
//   style-resolved default, text_gravity stays 0 (top|left) and the text
//   stage (execution_engine.cpp G36/G47 block) positions the label at
//   padding origin.
// Generic fix: apply the style-resolved default ONCE at node creation for
// the center-gravity Button family. Later writes keep precedence exactly
// as upstream: XML android:gravity (apply_element_attrs) and DEX
// Button.setGravity (set_text_gravity) both run after creation and
// overwrite this value. CompoundButton children (CheckBox/RadioButton/
// Switch) carry their own start-aligned compound styles and ImageButton
// centers content via scaleType — all excluded by the class-shape guard.
// ─────────────────────────────────────────────────────────────────────────
static bool is_center_gravity_button_class(const std::string& cd) {
    if (cd.find("Button;") == std::string::npos) return false;
    if (cd.find("ImageButton;") != std::string::npos ||
        cd.find("RadioButton;") != std::string::npos ||
        cd.find("CheckBox;") != std::string::npos ||
        cd.find("CompoundButton;") != std::string::npos ||
        cd.find("Switch;") != std::string::npos) {
        return false;
    }
    return true;
}

// AOSP Gravity bit encoding used by this runtime (see ViewNode lp_gravity
// docs): CENTER_HORIZONTAL = 0x1, CENTER_VERTICAL = 0x10, CENTER = 0x11.
static constexpr int kButtonStyleDefaultGravity = 0x11;

// ============================================================================
// EXP-087 Phase 3 (B2 FIX): inflate_view_tree — recursively create ViewShadow
// nodes from the layout cache JSON. Each node has:
//   tag       → View class name (e.g. "LinearLayout", "TextView", "Button")
//   attributes → key-value pairs (e.g. "text" → "Push buttons to roll!")
//   children  → child nodes
// ============================================================================
static uint32_t inflate_view_tree(ViewShadow* vs, const json& node, uint32_t parent_id) {
    if (!vs || node.is_null()) return 0;

    std::string tag = node.value("tag", "");
    if (tag.empty()) return 0;

    // Map XML tag → DEX class descriptor
    std::string class_desc;
    if (tag == "LinearLayout") class_desc = "Landroid/widget/LinearLayout;";
    else if (tag == "TextView") class_desc = "Landroid/widget/TextView;";
    else if (tag == "Button") class_desc = "Landroid/widget/Button;";
    else if (tag == "ImageView") class_desc = "Landroid/widget/ImageView;";
    else if (tag == "ImageButton") class_desc = "Landroid/widget/ImageButton;";
    else if (tag == "EditText") class_desc = "Landroid/widget/EditText;";
    else if (tag == "FrameLayout") class_desc = "Landroid/widget/FrameLayout;";
    else if (tag == "ScrollView") class_desc = "Landroid/widget/ScrollView;";
    else if (tag == "ListView") class_desc = "Landroid/widget/ListView;";
    else if (tag == "RelativeLayout") class_desc = "Landroid/widget/RelativeLayout;";
    else if (tag == "TableLayout") class_desc = "Landroid/widget/TableLayout;";
    else if (tag == "TableRow") class_desc = "Landroid/widget/TableRow;";
    else if (tag == "merge") class_desc = "Landroid/view/ViewGroup;";
    else class_desc = "Landroid/view/View;";  // Generic fallback

    // Create the ViewShadow node
    uint32_t view_id = vs->create_view(class_desc);
    if (view_id == 0) return 0;

    // Get or create the ViewNode
    auto* vnode = vs->get_or_create_node(view_id, class_desc);
    if (!vnode) return 0;

    // Apply attributes
    if (node.contains("attributes") && node["attributes"].is_object()) {
        for (auto it = node["attributes"].begin(); it != node["attributes"].end(); ++it) {
            const std::string& attr_name = it.key();
            std::string attr_val = it.value().is_string() ?
                it.value().get<std::string>() :
                it.value().dump();

            if (attr_name == "text") {
                vnode->text = attr_val;
            } else if (attr_name == "id") {
                if (attr_val.size() > 4 && attr_val.substr(0, 4) == "@0x7") {
                    try {
                        vnode->android_view_id = std::stoul(attr_val.substr(1), nullptr, 16);
                    } catch (...) {}
                }
            } else if (attr_name == "layout_width") {
                if (attr_val == "-1") vnode->width = -1;  // MATCH_PARENT
                else if (attr_val == "-2") vnode->width = -2;  // WRAP_CONTENT
                else { try { vnode->width = std::stoi(attr_val); } catch (...) {} }
            } else if (attr_name == "layout_height") {
                if (attr_val == "-1") vnode->height = -1;
                else if (attr_val == "-2") vnode->height = -2;
                else { try { vnode->height = std::stoi(attr_val); } catch (...) {} }
            } else if (attr_name == "src") {
                // EXP-088 Phase A4: Capture drawable source path for
                // ImageView/ImageButton. The value is a direct APK path
                // like "res/drawable-mdpi-v4/lock.png".
                if (!attr_val.empty() && attr_val.find("res/") == 0) {
                    vnode->image_drawable_path = attr_val;
                    std::cerr << "[EXP088-A4] Captured image path: " << attr_val
                              << " for " << class_desc << std::endl;
                }
            } else if (attr_name == "background") {
                // Capture background drawable reference if it's a direct path
                if (!attr_val.empty() && attr_val.find("res/") == 0) {
                    // Store as a custom attribute for renderer
                }
            }
        }
    }

    // Add to parent if not root
    if (parent_id != 0) {
        vs->add_child(parent_id, view_id);
    }

    // Recursively inflate children
    if (node.contains("children") && node["children"].is_array()) {
        for (const auto& child : node["children"]) {
            inflate_view_tree(vs, child, view_id);
        }
    }

    return view_id;
}

// ─────────────────────────────────────────────────────────────────────────
// Helpers — convert CallContext args into CallResult values
// ─────────────────────────────────────────────────────────────────────────
namespace {

// True if class_name matches an Android Context-derived class.
bool is_context_class(const std::string& class_name) {
    return class_name.find("Context;")   != std::string::npos ||
           class_name.find("Activity;")   != std::string::npos ||
           class_name.find("Application;")!= std::string::npos;
}

} // anonymous namespace

// ─────────────────────────────────────────────────────────────────────────
// CollectionShadow — real List/ArrayList/Map semantics.
// ─────────────────────────────────────────────────────────────────────────
CollectionShadow::CollectionState* CollectionShadow::get_or_create(uint32_t object_id, bool is_map) {
    auto it = collections_.find(object_id);
    if (it != collections_.end()) {
        if (is_map) it->second.is_map = true;
        return &it->second;
    }
    auto& state = collections_[object_id];
    state.is_map = is_map;
    return &state;
}

// ── #371 CLOSEOUT (Suntimes/ActivityResult chain): OpenJDK Map key
// equality law — boxed primitive keys (Integer/Long/Short/Byte/Character/
// Boolean/Float/Double) compare by VALUE (Integer.equals/hashCode), never
// by box identity. The engine allocates a fresh box for every
// Integer.valueOf outside the cache range, so identity-derived keys
// ("obj:<id>") made put(boxA) → get(boxB of the same value) MISS, and
// ActivityResultLaunchHelper.registerForActivityResultCompat returned null
// → SuntimesLaunchActivity.showWelcome NPE → NO_ROOT white screen.
static std::string map_key_value_law(const CallContext& ctx, size_t i,
                                     HeapAllocator* heap) {
    if (i >= ctx.args.size()) return "";
    const auto& a = ctx.args[i];
    if (a.kind == CallContext::Arg::Kind::STRING) return a.string_val;
    if (a.kind == CallContext::Arg::Kind::OBJECT && a.object_id != 0 && heap) {
        std::string cls;
        if (heap->get_object_class(a.object_id, cls)) {
            // ── F-NEW-248: STRING-KEY CONTENT LAW (OpenJDK String.equals) ──
            // A java.util.Map key is classified by the key OBJECT'S equals()
            // — for String keys that is CONTENT equality, never identity.
            // Runtime proof (sudokusolver, CONT-6): NavigatorProvider is a
            // real-DEX LinkedHashMap wrapper (Lwq1;: field a = LinkedHashMap,
            // addNavigator = Map.put(name, navigator), getNavigator =
            // Map.get(name)). addNavigator derives the name from the
            // @Navigator.Name annotation via reflection — a String HEAP
            // OBJECT — while the nav-DSL getNavigator("composable") passes a
            // const-string. Identity-keying stored the annotation String
            // under "obj:<id>" and the const-string get answered null →
            // ISE "Could not find Navigator with name "composable"" → the
            // NavGraphBuilder died before any destination existed → 0 Compose
            // draw ops. Law: a String-object key unwraps to its
            // __string_value__ CONTENT (same normalization the boxed-Number
            // law below already applies); both put-side and get-side then
            // agree regardless of which String materialization the call
            // site used. Unreadable (unmaterialized) receivers fall back to
            // identity keying — no fabricated content.
            if (cls == "Ljava/lang/String;") {
                std::string sv;
                if (heap->get_object_string_field(a.object_id,
                                                  "__string_value__", sv))
                    return sv;
            }
            static const char* kBoxes[] = {
                "Ljava/lang/Integer;", "Ljava/lang/Long;", "Ljava/lang/Short;",
                "Ljava/lang/Byte;", "Ljava/lang/Character;",
                "Ljava/lang/Boolean;", "Ljava/lang/Float;",
                "Ljava/lang/Double;"};
            bool boxed = false;
            for (const char* b : kBoxes)
                if (cls == b) { boxed = true; break; }
            if (boxed) {
                int32_t iv = 0;
                int64_t lv = 0;
                if (heap->get_object_int_field(a.object_id, "value", iv))
                    return "int:" + std::to_string(iv);
                if (heap->get_object_long_field(a.object_id, "value", lv))
                    return "long:" + std::to_string(lv);
            }
        }
        return "obj:" + std::to_string(a.object_id);
    }
    return ctx.arg_as_string(i);
}

// ── LAW-D (CONT-18): KIND-AWARE SLOT SERVE (shared deque read law) ────
// OpenJDK deque read faces (getFirst/getLast/peek/element) return the
// ELEMENT, not the internal storage slot. MiniAndroid's kind-2/3 slots
// carry their value in the parallel stores with elements[idx]==0 by
// design — serving elements[idx] as an object id handed apps a zero-id
// "object" (fcol K4 getFirst, K5 peek = null faces).
static CallResult lawa_serve_slot(CollectionShadow::CollectionState& st,
                                  int32_t idx) {
    if (idx < 0 || static_cast<size_t>(idx) >= st.elements.size())
        return CallResult::handled_null();
    uint8_t k = idx < static_cast<int32_t>(st.elem_kinds.size())
                    ? st.elem_kinds[idx]
                    : (st.elements[idx] != 0 ? uint8_t{1} : uint8_t{0});
    if (k == 4)  // F-NEW-271: null element → typed null
        return CallResult::handled_null();
    if (k == 3)
        return CallResult::handled_int(
            idx < static_cast<int32_t>(st.elem_ints.size())
                ? st.elem_ints[idx]
                : 0);
    if (k == 2)
        return CallResult::handled_string(
            idx < static_cast<int32_t>(st.elem_strings.size())
                ? st.elem_strings[idx]
                : std::string());
    if (st.elements[idx] != 0)
        return CallResult::handled_object(st.elements[idx],
                                          "Ljava/lang/Object;");
    return CallResult::handled_null();
}

// ── LAW-A (CONT-18): KIND-FAITHFUL REMOVE-BY-INDEX (shared) ─────────────
// OpenJDK ArrayList.remove(int) fastRemove()s the ONE backing array and
// returns the removed element. MiniAndroid's CollectionState models that
// single array as FOUR parallel stores (elements/elem_kinds/elem_strings/
// elem_ints — the R-NEW-464/F-NEW-238 fidelity laws). Two intercept sites
// in CollectionShadow::dispatch serve remove(int) (the deque-family early
// block and the List remove block); BOTH must move all four stores in
// lockstep and serve the removed element kind-faithfully. Pre-LAW-A the
// deque-site erased only `elements` — remove(1) on [a,b,c] left
// strings=["a","B","c"] and kinds=[2,2,2] behind → get(1) served the
// STALE "B" (fcol probe K1 g2=false; live trace run/cont18/k1trace3).
static CallResult lawa_remove_index(CollectionShadow::CollectionState& st,
                                    int32_t idx) {
    if (idx < 0 || static_cast<size_t>(idx) >= st.elements.size())
        return CallResult::not_handled();
    uint32_t removed = st.elements[idx];
    uint8_t rk = idx < static_cast<int32_t>(st.elem_kinds.size())
                     ? st.elem_kinds[idx]
                     : (removed != 0 ? uint8_t{1} : uint8_t{2});
    std::string rs = idx < static_cast<int32_t>(st.elem_strings.size())
                         ? st.elem_strings[idx]
                         : std::string();
    int32_t ri = idx < static_cast<int32_t>(st.elem_ints.size())
                     ? st.elem_ints[idx]
                     : 0;
    st.elements.erase(st.elements.begin() + idx);
    if (idx < static_cast<int32_t>(st.elem_kinds.size()))
        st.elem_kinds.erase(st.elem_kinds.begin() + idx);
    if (idx < static_cast<int32_t>(st.elem_strings.size()))
        st.elem_strings.erase(st.elem_strings.begin() + idx);
    if (idx < static_cast<int32_t>(st.elem_ints.size()))
        st.elem_ints.erase(st.elem_ints.begin() + idx);
    // Kind-faithful removed-element serve (OpenJDK returns the element
    // itself — for a List<String> that is the string, for List<Integer>
    // the unboxed int law flows through the caller's check-cast).
    // F-NEW-271: kind 4 = null element → typed null (OpenJDK ArrayList
    // "permits all elements, including null"; remove(int) returns it AS
    // null — never the fabricated "" String the kind-2 encoding leaked).
    if (rk == 4) return CallResult::handled_null();
    if (rk == 3) return CallResult::handled_int(ri);
    if (rk == 2) return CallResult::handled_string(rs);
    if (removed != 0)
        return CallResult::handled_object(removed, "Ljava/lang/Object;");
    return CallResult::handled_null();
}

// ── LAW-B (CONT-18): kind classification shared by the iterator
// write-back faces — mirrors the add()/set() kind law (R-NEW-464 string
// fidelity, F-NEW-238 int fidelity): INT/BOOL/LONG arg -> kind 3 with the
// numeric value; non-zero object ref -> kind 1; STRING arg (or zero-ref
// fallback) -> kind 2 with the string content; NULL_REF stays kind 2 with
// an empty value = the documented null-element representation.
// ── F-NEW-271 NULL-ELEMENT KIND LAW (CONT-20): the kind-2+"" encoding was
// LOSSY — a genuine empty-string element and a null element stored
// identically, so every serve path answered a fabricated STRING_REF ""
// where OpenJDK returns typed null (ArrayList "permits all elements,
// including null"; remove(int)/get(int) return the stored element). Null
// elements now carry their own kind 4 (elements[idx]==0, strings[idx]="",
// ints[idx]=0) and every reader serves kind 4 as typed null. STRING args —
// INCLUDING the empty string — stay kind 2, so the genuine-""
// round-trip is preserved bit-for-bit. Generic: no class/package checks;
// every current and future writer/readers of the four parallel stores
// obey one law.
static void lawb_classify_arg(const CallContext::Arg& a, uint32_t item,
                              uint8_t& kind, int32_t& ival,
                              std::string& sval) {
    kind = 2; ival = 0; sval.clear();
    const bool is_int = a.kind == CallContext::Arg::Kind::INT ||
                        a.kind == CallContext::Arg::Kind::BOOL ||
                        a.kind == CallContext::Arg::Kind::LONG;
    if (is_int) {
        kind = 3;
        ival = a.kind == CallContext::Arg::Kind::INT
                   ? a.int_val
                   : (a.kind == CallContext::Arg::Kind::BOOL
                          ? (a.bool_val ? 1 : 0)
                          : static_cast<int32_t>(a.long_val));
    } else if (item != 0) {
        kind = 1;
    } else if (a.kind == CallContext::Arg::Kind::STRING) {
        sval = a.string_val;
    } else {
        // F-NEW-271: NULL_REF (and the zero-ref object face — ART has no
        // object 0; a zero ref in a register IS null) → kind 4, the
        // unambiguous null element. Previously kind 2 + "" — the lossy
        // encoding that fabricated "" Strings on every serve.
        kind = 4;
    }
}

// ── F-C4-602 (W12): SINGLE-TRUTH COLLECTION RENDER ──────────────────────
// OpenJDK AbstractCollection.toString() over the shadow's own parallel
// stores — the SAME store isEmpty()/size()/iterator() read (see the
// header law note for the split-brain root). Element rendering mirrors
// String.valueOf: kind 2 string, kind 3 int, kind 4 null, kind 1 object
// (self-reference → "(this Collection)"; otherwise the recursive
// identity/class form is the CALLER's job — the engine's append(Object)
// path re-enters its own render for object elements, so here we only
// mark them; the caller renders nested objects by class, keeping the
// bounded-recursion design of the F-C4-564 site).
bool CollectionShadow::render_list_string(uint32_t object_id,
                                          std::string& out) const {
    auto it = collections_.find(object_id);
    if (it == collections_.end()) return false;
    const CollectionState& st = it->second;
    if (st.is_map) return false;  // Map.toString has its own {k=v} law
    // An EMPTY shadow state is ambiguous (F-101 engine-array products
    // legitimately carry zero shadow elements) — decline so the caller
    // keeps its heap-array-fields fallback for those.
    if (st.elements.empty() && st.view_elements.empty()) return false;
    out = "[";
    const bool is_view = !st.view_elements.empty();
    const size_t n = is_view ? st.view_elements.size() : st.elements.size();
    bool first = true;
    for (size_t i = 0; i < n && i < 512; ++i) {
        if (!first) out += ", ";
        first = false;
        uint8_t kind = 0;
        std::string sval;
        int32_t ival = 0;
        uint32_t oid = 0;
        if (is_view) {
            const auto& ve = st.view_elements[i];
            kind = ve.kind;
            if (kind == 2) sval = ve.string_val;
            else if (kind == 3) ival = ve.int_val;
            else if (kind == 1) oid = ve.object_id;
        } else {
            oid = st.elements[i];
            kind = i < st.elem_kinds.size() ? st.elem_kinds[i]
                                            : (oid != 0 ? uint8_t{1} : uint8_t{2});
            if (kind == 2 && i < st.elem_strings.size())
                sval = st.elem_strings[i];
            if (kind == 3 && i < st.elem_ints.size())
                ival = st.elem_ints[i];
        }
        if (kind == 4) {
            out += "null";
        } else if (kind == 3) {
            out += std::to_string(ival);
        } else if (kind == 2) {
            out += sval;
        } else if (oid == object_id) {
            out += "(this Collection)";
        } else {
            // kind 1 non-self object: render the heap-object identity form
            // (Class@hash). The F-C4-564 site's own nested-object render
            // handles boxes/enums/app toString; a conservative identity
            // here is exactly OpenJDK's fallback for objects whose
            // toString is Object.toString.
            std::string cls = "Ljava/lang/Object;";
            if (heap_) {
                std::string c2;
                if (heap_->get_object_class(oid, c2) && !c2.empty()) cls = c2;
            }
            out += cls + "@" + std::to_string(oid);
        }
    }
    out += "]";
    return true;
}

CallResult CollectionShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    uint32_t obj_id = ctx.receiver_id;

    // LAW-C/E/F DETERMINATION DIAG (CONT-18, bounded 60/env-gated): does
    // the collection shadow see the default-method / view / stream faces?
    // Paired with [LAWCEF-ENG] — if ENG fires but this does not, another
    // shadow claims the call first; if neither fires, the call dies before
    // try_shadow_dispatch.
    {
        static const bool lawcef_on =
            std::getenv("MINIANDROID_LAWCEF_TRACE") != nullptr;
        static const char* lawcef_faces[] = {
            "removeIf", "getOrDefault", "forEach", "merge",
            "computeIfAbsent", "compute", "sort", "removeAll",
            "retainAll", "subList", "stream", "streamOf",
            "remove", "containsKey", "size", "of", "filter", "collect",
            "toList",
            // ── S27-W5 instrument: the mutation/mint faces — the pz tap
            // path (Board.placeTilesRandom) minted its source list EMPTY
            // in every store; this receipt names every (class, method,
            // recv) the CollectionShadow SEES so the unmodeled fill path
            // is one-run visible.
            "add", "addAll", "iterator", "get", "set", "<init>"};
        if (lawcef_on) {
            for (const char* f : lawcef_faces) {
                if (m == f) {
                    static thread_local uint64_t lawcef_n = 0;
                    if (lawcef_n++ < 60)
                        std::cerr << "[LAWCEF-COL] " << ctx.class_name << "."
                                  << m << " recv=" << obj_id
                                  << " rcls=" << ctx.receiver_class
                                  << " nargs=" << ctx.args.size() << std::endl;
                    break;
                }
            }
        }
    }

    // ── F-NEW-520 (CONT-29 W1): PRIORITYQUEUE CLAIM + HEAP-FAMILY LAWS ──
    // java.util.PriorityQueue was claimed by NO shadow: add/offer/poll/
    // peek/iterator all REC-MISSed → iterator() answered null →
    // Iterator.hasNext NPE killed the caller (decoded face: wocheneinkauf
    // Ly7;.a — PriorityQueue.iterator() at pc 0xe4 → hasNext at 0xec on a
    // NULL; the BreakIterator line-breaking worklist never ran).
    // OpenJDK law: PriorityQueue is an unbounded priority heap. iterator()
    // walks the internal ARRAY in array order (the doc guarantees "no
    // particular order" — array order IS faithful, no sorted law needed);
    // poll()/peek() return the LEAST element under the comparator/
    // Comparable. Shadow-side ordering scope: INT/STRING elements order
    // correctly (engine-side value semantics); APP-OBJECT elements have no
    // shadow-side compareTo — poll()/peek() fall back to FIFO-head and
    // this comment RECORDS the approximation (the decoded consumer's
    // order-sensitive path feeds a text-layout quality metric, not a
    // crash frontier; a compareTo-bridge is the follow-up lever).
    if (ctx.class_name == "Ljava/util/PriorityQueue;") {
        auto* pq = get_or_create(obj_id, /*is_map=*/false);
        if (m == "<init>") {
            // Unbounded heap: every ctor shape (none/capacity/comparator/
            // collection) starts an empty store (a collection-seeded ctor
            // re-adds through addAll → add, reaching this same law).
            pq->elements.clear();
            pq->elem_kinds.clear();
            pq->elem_strings.clear();
            pq->elem_ints.clear();
            return CallResult::handled_void();
        }
        if (m == "add" || m == "offer") {
            if (!ctx.args.empty()) {
                const auto& a0 = ctx.args[0];
                const bool a0_is_int =
                    a0.kind == CallContext::Arg::Kind::INT ||
                    a0.kind == CallContext::Arg::Kind::BOOL ||
                    a0.kind == CallContext::Arg::Kind::LONG;
                uint32_t item = ctx.arg_as_object(0, 0);
                uint8_t kind = 2;
                int32_t ival = 0;
                std::string sval;
                if (a0_is_int) {
                    kind = 3;
                    ival = a0.kind == CallContext::Arg::Kind::INT
                               ? a0.int_val
                               : (a0.kind == CallContext::Arg::Kind::BOOL
                                      ? (a0.bool_val ? 1 : 0)
                                      : static_cast<int32_t>(a0.long_val));
                } else if (item != 0) {
                    kind = 1;
                    // F520 probe finding: autoboxed Integer elements arrive
                    // as OBJECT refs (Integer.valueOf) — the natural-
                    // ordering law needs the UNBOXED key. Kind 5 = object
                    // element with an int ordering key (serve returns the
                    // OBJECT faithfully — the caller's check-cast to
                    // Integer stays lawful; only the ORDER uses the key).
                    std::string box_cls;
                    if (heap_ &&
                        heap_->get_object_class(item, box_cls) &&
                        box_cls == "Ljava/lang/Integer;") {
                        int32_t bv = 0;
                        if (heap_->get_object_int_field(item, "value", bv)) {
                            kind = 5;
                            ival = bv;
                        }
                    }
                } else if (a0.kind == CallContext::Arg::Kind::STRING) {
                    sval = ctx.arg_as_string(0);
                } else {
                    kind = 4;  // typed null element
                }
                if (obj_id == 268) std::cerr << "[W268] push at line 592 kind_avil" << std::endl;
                pq->elements.push_back(item);
                pq->elem_kinds.push_back(kind);
                pq->elem_strings.push_back(sval);
                pq->elem_ints.push_back(ival);
            }
            return CallResult::handled_bool(true);  // unbounded: never false
        }
        if (m == "peek" || m == "poll") {
            if (pq->elements.empty()) return CallResult::handled_null();
            // least-element law: all elements with int keys (kind 3 raw
            // int / kind 5 int-boxed) -> min value; all-STRING ->
            // lexicographic min; anything else -> head (FIFO fallback,
            // recorded above).
            size_t pick = 0;
            bool all_int = true, all_str = true;
            for (uint8_t k : pq->elem_kinds) {
                if (k != 3 && k != 5) all_int = false;
                if (k != 2) all_str = false;
            }
            if (all_int) {
                for (size_t i = 1; i < pq->elem_ints.size(); ++i)
                    if (pq->elem_ints[i] < pq->elem_ints[pick]) pick = i;
            } else if (all_str) {
                for (size_t i = 1; i < pq->elem_strings.size(); ++i)
                    if (pq->elem_strings[i] < pq->elem_strings[pick]) pick = i;
            }
            uint8_t k = pq->elem_kinds[pick];
            std::string pick_cls;
            if ((k == 1 || k == 5) && heap_)
                heap_->get_object_class(pq->elements[pick], pick_cls);
            CallResult out = (k == 2)
                ? CallResult::handled_string(pq->elem_strings[pick])
                : (k == 3 ? CallResult::handled_int(pq->elem_ints[pick])
                          : ((k == 1 || k == 5) && pq->elements[pick] != 0
                                 ? CallResult::handled_object(
                                       pq->elements[pick], pick_cls)
                                 : CallResult::handled_null()));
            if (m == "poll") {
                pq->elements.erase(pq->elements.begin() + pick);
                pq->elem_kinds.erase(pq->elem_kinds.begin() + pick);
                pq->elem_strings.erase(pq->elem_strings.begin() + pick);
                pq->elem_ints.erase(pq->elem_ints.begin() + pick);
            }
            return out;
        }
        if (m == "size")
            return CallResult::handled_int((int)pq->elements.size());
        if (m == "isEmpty")
            return CallResult::handled_bool(pq->elements.empty());
        if (m == "clear") {
            pq->elements.clear();
            pq->elem_kinds.clear();
            pq->elem_strings.clear();
            pq->elem_ints.clear();
            return CallResult::handled_void();
        }
        if (m == "contains") {
            // identity/content scan over the parallel stores (Set-family
            // equality scope is NOT the law here — PriorityQueue.contains
            // is an O(n) scan, no dedup on add).
            if (!ctx.args.empty()) {
                const auto& a0 = ctx.args[0];
                // Autoboxed-primitive args: contains(42) arrives as an
                // Integer OBJECT (Integer.valueOf) — unbox the ordering key
                // and compare it against the kind-3/5 element keys.
                int32_t a0_box_key = 0;
                bool a0_has_box_key = false;
                std::string a0_cls;
                if (a0.kind == CallContext::Arg::Kind::OBJECT &&
                    a0.object_id != 0 && heap_ &&
                    heap_->get_object_class(a0.object_id, a0_cls) &&
                    a0_cls == "Ljava/lang/Integer;" &&
                    heap_->get_object_int_field(a0.object_id, "value",
                                                a0_box_key)) {
                    a0_has_box_key = true;
                }
                for (size_t i = 0; i < pq->elements.size(); ++i) {
                    uint8_t k = pq->elem_kinds[i];
                    if (a0.kind == CallContext::Arg::Kind::STRING) {
                        if (k == 2 && pq->elem_strings[i] ==
                                          ctx.arg_as_string(0))
                            return CallResult::handled_bool(true);
                    } else if (a0.kind == CallContext::Arg::Kind::INT) {
                        if ((k == 3 || k == 5) && pq->elem_ints[i] == a0.int_val)
                            return CallResult::handled_bool(true);
                    } else if (a0_has_box_key) {
                        if ((k == 3 || k == 5) &&
                            pq->elem_ints[i] == a0_box_key)
                            return CallResult::handled_bool(true);
                    } else if (k == 1 &&
                               pq->elements[i] == ctx.arg_as_object(0, 0)) {
                        return CallResult::handled_bool(true);
                    }
                }
            }
            return CallResult::handled_bool(false);
        }
        // iterator()/toArray()/forEach(...) fall through to the generic
        // Iterable laws below — they read the SAME elements store in array
        // order (OpenJDK iterator() = "no particular order", faithful).
    }

    // ── F-NEW-252 wave-2 (S102 ServiceLoader decline law) ────────────────
    // java.util.ServiceLoader is NOT a collection. The generic iterator
    // law below claims any Iterable-shaped receiver and answers
    // hasNext()=false for an unregistered state — which silently emptied
    // ServiceLoader provider discovery (dooz Dispatchers.Main frontier;
    // synthetic f252_probe SLPOS). The S102 load() marker field `service`
    // on the receiver identifies a live ServiceLoader: DECLINE it so the
    // engine's S102 META-INF/services law (dalvik_engine bridge_to_api)
    // materializes the providers per the OpenJDK LazyIterator contract.
    // Generic: keyed on the load marker, not on any app class name.
    if (m == "iterator" || m == "hasNext" || m == "next") {
        if (heap_) {
            std::string sld_svc;
            if (heap_->get_object_string_field(obj_id, "service", sld_svc) &&
                !sld_svc.empty()) {
                return CallResult::not_handled();
            }
        }
    }

    // ── LAW-B (CONT-18): ITERATOR WRITE-BACK LAW ─────────────────────────
    // OpenJDK AbstractList.Itr / ListItr contracts for the WRITE faces of
    // an iterator: ListIterator.set(Object) overwrites the lastReturned
    // slot in the BACKING list; Iterator.remove() removes lastReturned
    // (IllegalStateException when no element has been returned yet or when
    // called twice without an intervening next/previous);
    // ListIterator.add(Object) inserts at the cursor, advances the cursor
    // past the new element, and invalidates lastReturned.
    //
    // The F-NEW-237 real-iterator box carries __iterator_parent__ (source
    // identity) + __iterator_pos__ (cursor) — the read faces are kind-aware
    // and real. The write faces had NO handler: ListIterator.set fell into
    // the LIST set(index,item) arm (args!=2 -> silent handled_void),
    // Iterator.remove was a silent no-op, ListIterator.add mutated the
    // BOX's own (wrong) state — the fcol probe rows K2/K11/K12 divergences.
    // Generic: keyed on the box marker field, never on a class name.
    //
    // lastReturned tracking: next()/previous() record the served index in
    // __iterator_last_ret__ (box int field, -1 = none). Array-backed
    // parents (Arrays.asList products) are read-only on this channel —
    // write faces DECLINE for them (loud handled_void → next shadow),
    // matching the documented read-only layering.
    if (heap_ && (m == "set" || m == "remove" || m == "add")) {
        uint32_t lawb_parent = 0;
        bool lawb_box =
            heap_->get_object_ref_field(obj_id, "__iterator_parent__",
                                        lawb_parent) &&
            lawb_parent != 0;
        if (lawb_box) {
            auto* pstate = get_or_create(lawb_parent);
            if (!pstate->is_view && !pstate->elements.empty()) {
                int32_t pos = 0;
                int32_t last = -1;
                heap_->get_object_int_field(obj_id, "__iterator_pos__", pos);
                heap_->get_object_int_field(obj_id, "__iterator_last_ret__",
                                            last);
                if (m == "set") {
                    if (ctx.args.empty())
                        return CallResult::handled_void();
                    if (last < 0 || last >= static_cast<int32_t>(
                                             pstate->elements.size()))
                        return CallResult::handled_exception(
                            "Ljava/lang/IllegalStateException;",
                            "ListIterator.set: no last returned element");
                    uint32_t item = ctx.arg_as_object(0, 0);
                    uint8_t kind = 2;
                    int32_t ival = 0;
                    std::string sval;
                    lawb_classify_arg(ctx.args[0], item, kind, ival, sval);
                    pstate->elements[last] = item;
                    if (last < static_cast<int32_t>(pstate->elem_kinds.size()))
                        pstate->elem_kinds[last] = kind;
                    if (last <
                        static_cast<int32_t>(pstate->elem_strings.size()))
                        pstate->elem_strings[last] = sval;
                    if (last < static_cast<int32_t>(pstate->elem_ints.size()))
                        pstate->elem_ints[last] = ival;
                    return CallResult::handled_void();
                }
                if (m == "remove") {
                    if (last < 0 || last >= static_cast<int32_t>(
                                             pstate->elements.size()))
                        return CallResult::handled_exception(
                            "Ljava/lang/IllegalStateException;",
                            "Iterator.remove: no last returned element "
                            "(double remove)");
                    CallResult r = lawa_remove_index(*pstate, last);
                    // JDK cursor law: cursor = lastRet after removal; the
                    // next element shifts into that index.
                    heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                last);
                    heap_->set_object_int_field(obj_id,
                                                "__iterator_last_ret__", -1);
                    if (r.handled) return r;
                    return CallResult::handled_exception(
                        "Ljava/lang/IllegalStateException;",
                        "Iterator.remove: backing store shrank");
                }
                // m == "add" — insert at the cursor, all four stores in
                // lockstep (same as the add(index,item) law).
                if (!ctx.args.empty()) {
                    uint32_t item = ctx.arg_as_object(0, 0);
                    uint8_t kind = 2;
                    int32_t ival = 0;
                    std::string sval;
                    lawb_classify_arg(ctx.args[0], item, kind, ival, sval);
                    if (pos < 0) pos = 0;
                    if (pos > static_cast<int32_t>(pstate->elements.size()))
                        pos = static_cast<int32_t>(pstate->elements.size());
                    pstate->elements.insert(pstate->elements.begin() + pos,
                                            item);
                    pstate->elem_kinds.insert(pstate->elem_kinds.begin() + pos,
                                              kind);
                    pstate->elem_strings.insert(
                        pstate->elem_strings.begin() + pos, sval);
                    pstate->elem_ints.insert(pstate->elem_ints.begin() + pos,
                                             ival);
                    heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                pos + 1);
                    heap_->set_object_int_field(obj_id,
                                                "__iterator_last_ret__", -1);
                    return CallResult::handled_void();
                }
                return CallResult::handled_void();
            }
            // View-backed or empty-store iterators: DECLINE to the legacy
            // faces (no behavior change this wave).
        }
    }

    // S24 probe (env-gated, bounded): the Navigator-attach loop zero-iterates
    // because a Kotlin `toReadOnlyMap(providerMap).values` chain answers
    // empty; this reveals which collection op breaks the chain.
    {
        static thread_local uint64_t s24_coll = 0;
        if (std::getenv("MINIANDROID_S24_TRACE") != nullptr && s24_coll < 500) {
            bool interesting =
                (m == "put" || m == "size" || m == "entrySet" ||
                 m == "values" || m == "iterator" ||
                 m == "hasNext" || m == "next" || m == "getKey" ||
                 m == "getValue" ||
                 // [R342-COWSET] lifecycle-registry injection probe
                 m == "add") &&
                (ctx.class_name == "Ljava/util/LinkedHashMap;" ||
                 ctx.class_name == "Ljava/util/HashMap;" ||
                 ctx.class_name == "Ljava/util/Map;" ||
                 ctx.class_name == "Ljava/util/Map$Entry;" ||
                 ctx.class_name == "Ljava/util/Collection;" ||
                 ctx.class_name == "Ljava/util/Iterable;" ||
                 ctx.class_name == "Ljava/util/Set;" ||
                 ctx.class_name == "Ljava/util/concurrent/CopyOnWriteArraySet;" ||
                 ctx.class_name == "Ljava/util/concurrent/CopyOnWriteArrayList;") &&
                (obj_id >= 2400 || obj_id == 0 ||
                 // [R342-COWSET] probe: the lifecycle set is allocated early
                 ctx.class_name.find("CopyOnWrite") != std::string::npos);
            if (interesting) {
                ++s24_coll;
                const CollectionState* st = nullptr;
                auto it = collections_.find(obj_id);
                if (it != collections_.end()) st = &it->second;
                size_t n_entries = st ? (st->map_entries.size() +
                                         st->map_string_entries.size())
                                      : 0;
                size_t n_elems =
                    st ? (st->elements.size() + st->view_elements.size()) : 0;
                std::cerr << "[S24-COLL] " << ctx.class_name << "." << m
                          << " obj=" << obj_id << " entries=" << n_entries
                          << " elems=" << n_elems;
                // CONT-6 navigator-diag: the resolved map key (the
                // map_key_value_law derivation) for put/get — shows whether
                // a String-object key and a const-string key normalize to
                // the same entry (NavigatorProvider put/get coherence).
                if ((m == "put" || m == "get") && ctx.args.size() >= 2) {
                    std::cerr << " key=\"" << map_key_value_law(ctx, 1, heap_)
                              << "\"";
                    const auto& ka = ctx.args[1];
                    if (ka.kind == CallContext::Arg::Kind::OBJECT)
                        std::cerr << " key_arg{oid=" << ka.object_id
                                  << " cls=" << ka.object_class
                                  << " svlen=" << ka.string_val.size() << "}";
                    else if (ka.kind == CallContext::Arg::Kind::STRING)
                        std::cerr << " key_arg{STRING len="
                                  << ka.string_val.size() << "}";
                }
                std::cerr << std::endl;
            }
        }
    }

    // S35 (R-NEW-334): collection size truth probe — env-gated
    // MINIANDROID_S35_TRACE=1, bounded 120. Prints the SHADOW-SIDE element
    // count for List/Collection size()/iterator() calls, so the heap-side
    // [S35] probes can be correlated with real element counts (heap fields
    // cannot see ShadowState::elements).
    {
        static thread_local uint64_t s35_coll = 0;
        if (std::getenv("MINIANDROID_S35_TRACE") != nullptr && s35_coll < 120) {
            bool interesting =
                (m == "size" || m == "iterator" || m == "isEmpty") &&
                (ctx.class_name == "Ljava/util/List;" ||
                 ctx.class_name == "Ljava/util/ArrayList;" ||
                 ctx.class_name == "Ljava/util/Collection;" ||
                 ctx.class_name == "Ljava/lang/Iterable;" ||
                 ctx.class_name == "Ljava/util/AbstractList;" ||
                 ctx.class_name ==
                     "Ljava/util/concurrent/CopyOnWriteArrayList;") &&
                (obj_id == 2901 || obj_id == 2914 || obj_id == 2919 ||
                 obj_id == 2990 || obj_id == 3013 || obj_id == 130 ||
                 obj_id == 2803 || obj_id == 2906 || obj_id > 3013);
            if (interesting) {
                ++s35_coll;
                const CollectionState* st35 = nullptr;
                auto it35 = collections_.find(obj_id);
                if (it35 != collections_.end()) st35 = &it35->second;
                size_t e35 = st35 ? (st35->elements.size() +
                                     st35->view_elements.size()) : 0;
                std::cerr << "[S35-COLL] " << ctx.class_name << "." << m
                          << " obj=" << obj_id << " elems=" << e35
                          << " caller=" << ctx.descriptor << std::endl;
            }
        }
    }

    // S36 (R-NEW-334): OBJECT-KEY map truth probe — env-gated
    // MINIANDROID_S36_TRACE=1, bounded 60. Prints the put/get/containsKey
    // traffic for maps keyed by OBJECTS (the updateBackStackLifecycle
    // upwardStateTransitions HashMap family), including the derived key and
    // the HIT/MISS outcome — so the maxLifecycle chain can be pinned live.
    {
        static thread_local uint64_t s36_coll = 0;
        if (std::getenv("MINIANDROID_S36_TRACE") != nullptr && s36_coll < 60) {
            bool obj_keyed =
                (m == "put" || m == "get" || m == "containsKey") &&
                !ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0;
            if (obj_keyed) {
                ++s36_coll;
                const CollectionState* st36 = get_or_create(obj_id);
                std::string key36 = "obj:" + std::to_string(ctx.args[0].object_id);
                bool have36 = st36 ? (st36->map_entries.count(key36) > 0 ||
                                      st36->map_string_entries.count(key36) > 0)
                                    : false;
                std::cerr << "[S36-COLL] " << ctx.class_name << "." << m
                          << " map=" << obj_id
                          << " key_obj=" << ctx.args[0].object_id
                          << " is_map=" << (st36 ? (int)st36->is_map : -1)
                          << " present=" << (int)have36
                          << " caller=" << ctx.descriptor << std::endl;
            }
        }
    }

    // ────────────────────────────────────────────────────────────────────────
    // M3 F-ROOM-CHAIN: java.util.Collections static factories.
    //
    // microtimer v8 (R8): Room's generated Database.<init> checks
    // `Collections.synchronizedMap(mutableMapOf())` and Le/o.<init> checks
    // `Collections.newSetFromMap(IdentityHashMap())` with R8-inlined Kotlin
    // Intrinsics (La/e;.h). Both previously returned NULL → NPE → swallowed
    // by the uncaught-tail compatibility policy → Room init chain silently
    // broken → Alarm.expiresMs never persisted → timer could not tick.
    //
    // Java laws implemented here:
    //  * synchronizedMap(m)   — returns a wrapper Map delegating to m. On the
    //    single-threaded deterministic runtime the wrapper's OBSERVABLE Map
    //    behavior is identical to the backing map (synchronization is a
    //    no-op concept), so returning m itself preserves every observable
    //    semantic. Documented deviation: wrapper identity/monitor.
    //  * newSetFromMap(m)     — per OpenJDK the map must be EMPTY and becomes
    //    exclusively owned by the returned Set; the returned object behaves
    //    as a Set (add/contains/size/iterator). Modeled as a HashSet-backed
    //    CollectionState (same observable Set semantics).
    //  * singletonList(e)     — immutable 1-element list (SingletonList).
    //  * singleton(e)         — immutable 1-element set.
    //  * emptyList()          — immutable empty list.
    // ────────────────────────────────────────────────────────────────────────
    if (ctx.class_name == "Ljava/util/Collections;" && !ctx.has_receiver) {
        // ── F-C4-621 (W15, Coder-4): Collections.sort(List) NATURAL ORDER ──
        // OpenJDK contract: in-place stable sort by each element's OWN
        // natural ordering (Comparable.compareTo), TimSort-visible as a
        // stable total order. Pre-fix: NO handler for the static 1-arg
        // form (the K14 face covers only the instance
        // List.sort(Comparator)) → the typed-default no-op left lists
        // UNORDERED — live root (Tusky 33.1, W12 chain, re-measured W15
        // on main@912f644a): okio's BOM table (R8-relocated into the
        // glide package, Lcom/bumptech/glide/h;.d) is built from a list
        // the app sorts with Collections.sort — unsorted → binary-search
        // AIOOBE at pc=0x5b/0x1a8/0x11b ×N → glide request manager init
        // dies → every avatar/emoji list stays empty. Element-kind law:
        // string slots compare with the String.compareTo char order
        // inline (no DEX round-trip), int slots with Integer natural
        // order, object slots with the element's REAL DEX compareTo on
        // its runtime class (the engine dispatches the app's own
        // Comparable). Mixed kinds / non-Comparable / >4096 elements →
        // honest not_handled (K14 parity bound).
        if (m == "sort" && ctx.args.size() >= 1) {
            const auto& dex_invoke = CollectionShadow::dex_invoke_slot();
            uint32_t list_id = ctx.arg_as_object(0, 0);
            if (list_id == 0) return CallResult::not_handled();
            auto* sstate = get_or_create(list_id, /*is_map=*/false);
            if (!sstate || sstate->is_map)
                return CallResult::not_handled();
            const int32_t n = static_cast<int32_t>(sstate->elements.size());
            if (n < 2) return CallResult::handled_void();
            if (n > 4096) return CallResult::not_handled();  // honesty bound
            auto slot_to_arg621 = [](const CollectionState& st,
                                     int32_t i) -> CallContext::Arg {
                CallContext::Arg a;
                uint8_t k = i < static_cast<int32_t>(st.elem_kinds.size())
                                ? st.elem_kinds[i]
                                : (st.elements[i] != 0 ? uint8_t{1} : uint8_t{0});
                if (k == 4) {
                    a.kind = CallContext::Arg::Kind::NULL_REF;
                } else if (k == 3) {
                    a.kind = CallContext::Arg::Kind::INT;
                    a.int_val = i < static_cast<int32_t>(st.elem_ints.size())
                                    ? st.elem_ints[i] : 0;
                } else if (k == 2) {
                    a.kind = CallContext::Arg::Kind::STRING;
                    a.string_val = i < static_cast<int32_t>(st.elem_strings.size())
                                       ? st.elem_strings[i] : std::string();
                } else {
                    a.kind = CallContext::Arg::Kind::OBJECT;
                    a.object_id = st.elements[i];
                }
                return a;
            };
            // Natural compare of slots a<b; false = cannot order honestly.
            auto nat_cmp = [&](int32_t a, int32_t b,
                               int32_t& out) -> bool {
                const uint8_t ka = a < (int32_t)sstate->elem_kinds.size()
                                       ? sstate->elem_kinds[a] : uint8_t{0};
                const uint8_t kb = b < (int32_t)sstate->elem_kinds.size()
                                       ? sstate->elem_kinds[b] : uint8_t{0};
                if (ka == 2 && kb == 2) {
                    // OpenJDK String.compareTo: char-wise, then length.
                    const std::string& x = sstate->elem_strings[a];
                    const std::string& y = sstate->elem_strings[b];
                    size_t i = 0;
                    while (i < x.size() && i < y.size() && x[i] == y[i]) ++i;
                    const int32_t cx = i < x.size()
                                           ? (int32_t)(unsigned char)x[i] : 0;
                    const int32_t cy = i < y.size()
                                           ? (int32_t)(unsigned char)y[i] : 0;
                    out = cx != cy
                              ? (cx - cy)
                              : ((int32_t)x.size() - (int32_t)y.size());
                    return true;
                }
                if (ka == 3 && kb == 3) {
                    // Integer natural order (64-bit diff — no overflow).
                    out = (int32_t)((int64_t)sstate->elem_ints[a] -
                                    (int64_t)sstate->elem_ints[b]);
                    return true;
                }
                if (ka == 1 && kb == 1 && sstate->elements[a] != 0 &&
                    sstate->elements[b] != 0) {
                    if (!dex_invoke) return false;
                    DexCallOutcome o = dex_invoke(
                        sstate->elements[a], "compareTo",
                        {slot_to_arg621(*sstate, b)});
                    if (!o.ok || o.kind != 1) return false;
                    out = o.int_val;
                    return true;
                }
                return false;  // mixed/non-Comparable — honest decline
            };
            // Stable insertion sort (TimSort's visible contract for small
            // runs: stable, total, natural-order driven).
            for (int32_t i = 1; i < n; ++i) {
                for (int32_t j = i; j > 0; --j) {
                    int32_t c = 0;
                    if (!nat_cmp(j - 1, j, c))
                        return CallResult::not_handled();
                    if (c <= 0) break;  // in order (stable: <= keeps)
                    std::swap(sstate->elements[j - 1], sstate->elements[j]);
                    std::swap(sstate->elem_kinds[j - 1], sstate->elem_kinds[j]);
                    std::swap(sstate->elem_strings[j - 1],
                              sstate->elem_strings[j]);
                    std::swap(sstate->elem_ints[j - 1], sstate->elem_ints[j]);
                }
            }
            std::cerr << "[F-C4-621] Collections.sort natural order -> "
                      << n << " elements reordered on list oid=" << list_id
                      << " (caller " << ctx.descriptor << ")" << std::endl;
            return CallResult::handled_void();
        }
        if (m == "synchronizedMap") {
            std::cerr << "[COLLECTIONS] synchronizedMap → backing map (single-thread law)"
                      << std::endl;
            return CallResult::handled_object(ctx.arg_as_object(0, 0),
                                              "Ljava/util/Map;");
        }
        // ── F-C4-646 (W18, Coder-4): Collections.reverse(List) law ────
        // OpenJDK Collections.reverse: in-place element reversal
        // (SwapRows: for i<n/2 swap(i, n-1-i)). Live: CB 3 (the
        // ConnectBot host-list ordering). Kind-faithful: all four
        // parallel stores swap in lockstep (the LAW-A coherence law).
        if (m == "reverse" && ctx.args.size() >= 1) {
            uint32_t list_id = ctx.arg_as_object(0, 0);
            if (list_id == 0) return CallResult::not_handled();
            auto* sstate = get_or_create(list_id, /*is_map=*/false);
            if (!sstate || sstate->is_map)
                return CallResult::not_handled();
            const int32_t n = static_cast<int32_t>(
                sstate->elements.size());
            for (int32_t i = 0; i < n / 2; ++i) {
                const int32_t j = n - 1 - i;
                std::swap(sstate->elements[i], sstate->elements[j]);
                if (i < (int32_t)sstate->elem_kinds.size() &&
                    j < (int32_t)sstate->elem_kinds.size())
                    std::swap(sstate->elem_kinds[i],
                              sstate->elem_kinds[j]);
                if (i < (int32_t)sstate->elem_strings.size() &&
                    j < (int32_t)sstate->elem_strings.size())
                    std::swap(sstate->elem_strings[i],
                              sstate->elem_strings[j]);
                if (i < (int32_t)sstate->elem_ints.size() &&
                    j < (int32_t)sstate->elem_ints.size())
                    std::swap(sstate->elem_ints[i],
                              sstate->elem_ints[j]);
            }
            return CallResult::handled_void();
        }
        if (m == "newSetFromMap") {
            uint32_t set_id = heap_->allocate("Ljava/util/HashSet;");
            get_or_create(set_id, /*is_map=*/false);
            std::cerr << "[COLLECTIONS] newSetFromMap → set oid=" << set_id
                      << std::endl;
            return CallResult::handled_object(set_id, "Ljava/util/HashSet;");
        }
        if (m == "singletonList") {
            uint32_t list_id = heap_->allocate("Ljava/util/Collections$SingletonList;");
            auto* st = get_or_create(list_id, /*is_map=*/false);
            if (obj_id == 268) std::cerr << "[W268] push at line 988 kind_avil" << std::endl;
            st->elements.push_back(ctx.arg_as_object(0, 0));
            return CallResult::handled_object(list_id,
                                              "Ljava/util/Collections$SingletonList;");
        }
        // F-064: Collections.singletonMap(k, v) — immutable 1-entry map.
        // Kotlin Reflection clinit calls it when the class list has exactly
        // one element; previously unhandled → null → Intrinsics NPE.
        if (m == "singletonMap") {
            uint32_t map_id = heap_->allocate("Ljava/util/LinkedHashMap;");
            auto* st = get_or_create(map_id, /*is_map=*/true);
            std::string key = map_key_value_law(ctx, 0, heap_);
            if (!ctx.args.empty() && ctx.args.size() >= 2 &&
                ctx.args[1].kind == CallContext::Arg::Kind::STRING) {
                st->map_string_entries[key] = ctx.args[1].string_val;
                st->map_entries.erase(key);
            } else if (ctx.args.size() >= 2) {
                st->map_entries[key] = ctx.arg_as_object(1, 0);
                st->map_string_entries.erase(key);
            }
            return CallResult::handled_object(map_id, "Ljava/util/Map;");
        }
        if (m == "singleton") {
            uint32_t set_id = heap_->allocate("Ljava/util/Collections$SingletonList;");
            auto* st = get_or_create(set_id, /*is_map=*/false);
            if (obj_id == 268) std::cerr << "[W268] push at line 1012 kind_avil" << std::endl;
            st->elements.push_back(ctx.arg_as_object(0, 0));
            return CallResult::handled_object(set_id, "Ljava/util/Set;");
        }
        if (m == "emptyList") {
            uint32_t list_id = heap_->allocate("Ljava/util/ArrayList;");
            get_or_create(list_id, /*is_map=*/false);
            return CallResult::handled_object(list_id, "Ljava/util/List;");
        }
        // ── F-C4-606 (W12, 4APP4 Coder-4): Collections.sort(List) and
        // Collections.sort(List, Comparator) — the NATURAL-ORDER static.
        // OpenJDK Collections.sort: `list.sort(null)` — TimSort with the
        // elements' OWN compareTo when no comparator is given; with a
        // comparator, list.sort(comparator). Pre-law: NO handler → the
        // call fell to the fail-soft void no-op → THE LIST STAYED
        // UNSORTED while every caller believed it sorted. LIVE ROOT
        // (Tusky v33.1, the MainActivity.onCreate AIOOBE frontier):
        // glide's R8-renamed okio Options builder
        // (Lcom/bumptech/glide/h;.B → decodeHex'd Unicode-BOM ByteStrings
        // [efbbbf, feff, fffe0000, fffe, 0000feff]) calls
        // Collections.sort(list) then builds its select directory — the
        // binary-search select invariant (sorted order) broke on the
        // unsorted list, h.d compared byteAt(2) on the 2-byte "feff"
        // option → AIOOBE "length=2; index=2" → MainActivity.onCreate
        // died at the APP boundary (the whole activity tree missing).
        // Law: stable insertion sort (TimSort's small-run contract) over
        // the shadow's four parallel stores — comparator case invokes the
        // app comparator's compare via DEX (the K14 machinery), natural
        // case invokes the ELEMENT's own compareTo (DEX; strings/ints via
        // their own stores), then re-syncs heap array[i] fields for
        // dual-store lists. n ≤ 4096 honesty bound (K14's).
        if (m == "sort") {
            // (dex_invoke arrives via the class-level dex_invoke_slot() —
            // bound here because this static face dispatches BEFORE the
            // instance-method binding at dispatch() mid-body.)
            const auto& f606_dex = CollectionShadow::dex_invoke_slot();
            uint32_t lid = ctx.arg_as_object(0, 0);
            uint32_t cmp = ctx.args.size() >= 2
                               ? ctx.arg_as_object(1, 0) : 0;
            if (lid == 0) return CallResult::not_handled();
            auto* st = get_or_create(lid, /*is_map=*/false);
            if (!st || st->is_map || st->is_view)
                return CallResult::not_handled();
            const int32_t n = static_cast<int32_t>(
                st->elements.size() + st->view_elements.size());
            if (n < 2) return CallResult::handled_void();
            if (n > 4096) return CallResult::not_handled();
            auto f606_elem = [&](int32_t i) -> CallContext::Arg {
                CallContext::Arg a;
                if (!st->view_elements.empty()) {
                    const auto& ve = st->view_elements[i];
                    if (ve.kind == 4) {
                        a.kind = CallContext::Arg::Kind::NULL_REF;
                    } else if (ve.kind == 3) {
                        a.kind = CallContext::Arg::Kind::INT;
                        a.int_val = ve.int_val;
                    } else if (ve.kind == 2) {
                        a.kind = CallContext::Arg::Kind::STRING;
                        a.string_val = ve.string_val;
                    } else {
                        a.kind = CallContext::Arg::Kind::OBJECT;
                        a.object_id = ve.object_id;
                    }
                    return a;
                }
                // Materialize a view of the dense-store slot.
                uint32_t oid = i < (int32_t)st->elements.size()
                                   ? st->elements[i] : 0;
                uint8_t k = i < (int32_t)st->elem_kinds.size()
                                ? st->elem_kinds[i]
                                : (oid ? 1 : 2);
                if (k == 4) {
                    a.kind = CallContext::Arg::Kind::NULL_REF;
                } else if (k == 3 && i < (int32_t)st->elem_ints.size()) {
                    a.kind = CallContext::Arg::Kind::INT;
                    a.int_val = st->elem_ints[i];
                } else if (k == 2 && i < (int32_t)st->elem_strings.size()) {
                    a.kind = CallContext::Arg::Kind::STRING;
                    a.string_val = st->elem_strings[i];
                } else {
                    a.kind = CallContext::Arg::Kind::OBJECT;
                    a.object_id = oid;
                }
                return a;
            };
            auto f606_cmp = [&](const CallContext::Arg& x,
                                const CallContext::Arg& y) -> int {
                // <0 : x<y · 0 : equal · >0 : x>y · INT_MIN : decline
                if (cmp != 0) {
                    DexCallOutcome o = f606_dex(cmp, "compare", {x, y});
                    if (!o.ok || o.kind != 1) return INT_MIN;
                    return o.int_val;
                }
                // Natural ordering: the element's own compareTo.
                if (x.kind == CallContext::Arg::Kind::STRING &&
                    y.kind == CallContext::Arg::Kind::STRING) {
                    // Java String.compareTo: UTF-16 code-unit order.
                    return x.string_val.compare(y.string_val);
                }
                if (x.kind == CallContext::Arg::Kind::INT &&
                    y.kind == CallContext::Arg::Kind::INT) {
                    return x.int_val < y.int_val ? -1
                                                 : (x.int_val > y.int_val
                                                        ? 1 : 0);
                }
                if (x.kind == CallContext::Arg::Kind::OBJECT &&
                    x.object_id != 0 &&
                    y.kind == CallContext::Arg::Kind::OBJECT &&
                    y.object_id != 0) {
                    DexCallOutcome o = f606_dex(x.object_id, "compareTo",
                                                  {y});
                    if (!o.ok || o.kind != 1) return INT_MIN;
                    return o.int_val;
                }
                return INT_MIN;  // mixed kinds — decline (loud)
            };
            for (int32_t i = 1; i < n; ++i) {
                for (int32_t j = i; j > 0; --j) {
                    int c = f606_cmp(f606_elem(j - 1), f606_elem(j));
                    if (c == INT_MIN) return CallResult::not_handled();
                    if (c <= 0) break;  // stable: equal keeps order
                    // Swap slots j-1 <-> j across ALL stores.
                    if (!st->view_elements.empty()) {
                        std::swap(st->view_elements[j - 1],
                                  st->view_elements[j]);
                        continue;
                    }
                    std::swap(st->elements[j - 1], st->elements[j]);
                    if (j - 1 < (int32_t)st->elem_kinds.size() &&
                        j < (int32_t)st->elem_kinds.size())
                        std::swap(st->elem_kinds[j - 1], st->elem_kinds[j]);
                    if (j - 1 < (int32_t)st->elem_strings.size() &&
                        j < (int32_t)st->elem_strings.size())
                        std::swap(st->elem_strings[j - 1],
                                  st->elem_strings[j]);
                    if (j - 1 < (int32_t)st->elem_ints.size() &&
                        j < (int32_t)st->elem_ints.size())
                        std::swap(st->elem_ints[j - 1], st->elem_ints[j]);
                }
            }
            // Dual-store coherence: refresh heap array[i] fields when the
            // list also carries the engine-array shape (Arrays.asList /
            // F-101 products), so heap-field readers see the sorted order.
            if (heap_) {
                int32_t alen = -1;
                if (heap_->get_object_array_length(lid, alen) && alen == n) {
                    for (int32_t i = 0; i < n; ++i) {
                        CallContext::Arg a = f606_elem(i);
                        const std::string fname =
                            "array[" + std::to_string(i) + "]";
                        if (a.kind == CallContext::Arg::Kind::STRING) {
                            heap_->set_object_string_field(lid, fname,
                                                           a.string_val);
                        } else if (a.kind == CallContext::Arg::Kind::INT) {
                            heap_->set_object_int_field(lid, fname,
                                                        a.int_val);
                        } else if (a.object_id != 0) {
                            heap_->set_object_ref_field(
                                lid, fname, a.object_id,
                                "Ljava/lang/Object;", "", false);
                        }
                    }
                }
            }
            {
                static thread_local uint64_t f606_diag = 0;
                if (f606_diag++ < 8) {
                    std::cerr << "[F-C4-606] Collections.sort sorted " << n
                              << " element(s) ("
                              << (cmp ? "comparator" : "natural order")
                              << ", stable)" << std::endl;
                }
            }
            return CallResult::handled_void();
        }

        // ── A-R5 (S218, R23 delivery): the Collections ALGORITHMIC static face ──
        // Finding R23 (issue #576, A-R1): the engine's only two
        // Ljava/util/Collections; blocks were the synchronized*/factories
        // family (dalvik_engine.cpp) and the singleton/empty family
        // (this block); CollectionShadow::handles_class claimed the class but
        // its dispatch contained NO algorithmic arm. Every void-returning
        // algorithmic entry (reverse/shuffle/swap/rotate/fill/copy) fell to
        // the typed-void tail — THE LIST STAYED UNTRANSFORMED while every
        // caller believed it mutated (the exact silent-wrong shape W12 closed
        // for sort; okio Options was its live face). Value-returning entries
        // (min/max/binarySearch/frequency/…) answered typed defaults.
        //
        // Law (Tier 1, OpenJDK java.util.Collections): reverse/shuffle/swap/
        // rotate/fill/copy mutate the list per the specified contract;
        // nCopies/addAll produce; min/max/binarySearch are comparator/
        // Comparable-driven queries with NoSuchElementException (empty) and
        // ClassCastException (incomparable) contracts; frequency/disjoint/
        // replaceAll/indexOfSubList/lastIndexOfSubList classify by
        // Objects.equals (the F-NEW-238/236d equality machinery below).
        // Machinery reuse: the F-606 static-sort face already proved the
        // whole shape — arg_as_object takes the list from args[0] on static
        // calls, the four parallel stores carry elements (kinds 1/2/3/4),
        // the K14 dex_invoke_slot drives app comparators/compareTo, and the
        // heap array[i] re-sync keeps dual-store lists coherent.
        //
        // Determinism note (the runtime's global determinism law — corpus
        // goldens are byte-exact): shuffle uses a FIXED-seed splitmix64
        // stream. OpenJDK seeds shuffle's internal Random from nanoTime —
        // a nondeterminism this runtime intentionally does NOT reproduce.
        // Successive shuffles in one process advance the same stream (like
        // the shared unseeded-Random lane F-C8-170), and the stream resets
        // per process, so runs stay byte-reproducible.
        {
            const auto& r23_dex = CollectionShadow::dex_invoke_slot();
            const auto& r23_app_eq = CollectionShadow::app_equals_slot();

            // Element count across both store shapes (dense + view).
            auto r23_n = [](const CollectionShadow::CollectionState* st)
                -> int32_t {
                return static_cast<int32_t>(st->elements.size() +
                                            st->view_elements.size());
            };

            // Read slot i as a CallContext::Arg (same normalization the
            // F-606 sort face uses; kind 4 = typed null per F-NEW-271).
            auto r23_elem = [&](const CollectionShadow::CollectionState* st,
                                int32_t i) -> CallContext::Arg {
                CallContext::Arg a;
                if (!st->view_elements.empty()) {
                    const auto& ve = st->view_elements[i];
                    if (ve.kind == 4) a.kind = CallContext::Arg::Kind::NULL_REF;
                    else if (ve.kind == 3) { a.kind = CallContext::Arg::Kind::INT; a.int_val = ve.int_val; }
                    else if (ve.kind == 2) { a.kind = CallContext::Arg::Kind::STRING; a.string_val = ve.string_val; }
                    else { a.kind = CallContext::Arg::Kind::OBJECT; a.object_id = ve.object_id; }
                    return a;
                }
                uint32_t oid = i < (int32_t)st->elements.size() ? st->elements[i] : 0;
                uint8_t k = i < (int32_t)st->elem_kinds.size()
                                ? st->elem_kinds[i] : (oid ? 1 : 2);
                if (k == 4) a.kind = CallContext::Arg::Kind::NULL_REF;
                else if (k == 3 && i < (int32_t)st->elem_ints.size()) { a.kind = CallContext::Arg::Kind::INT; a.int_val = st->elem_ints[i]; }
                else if (k == 2 && i < (int32_t)st->elem_strings.size()) { a.kind = CallContext::Arg::Kind::STRING; a.string_val = st->elem_strings[i]; }
                else { a.kind = CallContext::Arg::Kind::OBJECT; a.object_id = oid; }
                return a;
            };

            // Classify an Arg into the (item, kind, ival, sval) store tuple
            // (same law as lawb_classify_arg: int-family → 3, string → 2,
            // object → 1, null/zero-ref → 4).
            auto r23_classify = [](const CallContext::Arg& a, uint32_t& item,
                                   uint8_t& kind, int32_t& ival,
                                   std::string& sval) {
                item = 0; kind = 2; ival = 0; sval.clear();
                if (a.kind == CallContext::Arg::Kind::INT ||
                    a.kind == CallContext::Arg::Kind::BOOL ||
                    a.kind == CallContext::Arg::Kind::LONG) {
                    kind = 3;
                    ival = a.kind == CallContext::Arg::Kind::INT
                               ? a.int_val
                               : (a.kind == CallContext::Arg::Kind::BOOL
                                      ? (a.bool_val ? 1 : 0)
                                      : static_cast<int32_t>(a.long_val));
                } else if (a.kind == CallContext::Arg::Kind::STRING) {
                    sval = a.string_val;
                } else if (a.kind == CallContext::Arg::Kind::OBJECT &&
                           a.object_id != 0) {
                    item = a.object_id;
                    kind = 1;
                } else {
                    kind = 4;  // F-NEW-271 typed null
                }
            };

            // Write slot i from an Arg across the right store shape
            // (view-backed lists write ViewElem; dense lists keep all four
            // parallel stores index-aligned).
            auto r23_write = [&](CollectionShadow::CollectionState* st,
                                 int32_t i, const CallContext::Arg& a) {
                uint32_t item = 0; uint8_t kind = 2;
                int32_t ival = 0; std::string sval;
                r23_classify(a, item, kind, ival, sval);
                if (!st->view_elements.empty()) {
                    if (i < 0 || i >= (int32_t)st->view_elements.size()) return;
                    auto& ve = st->view_elements[i];
                    ve.kind = kind; ve.object_id = item;
                    ve.string_val = sval; ve.int_val = ival;
                    return;
                }
                size_t need = static_cast<size_t>(i) + 1;
                if (st->elem_kinds.size() < need) {
                    st->elements.resize(need, 0);
                    st->elem_kinds.resize(need, 2);
                    st->elem_strings.resize(need, std::string());
                    st->elem_ints.resize(need, 0);
                }
                st->elements[i] = item;
                st->elem_kinds[i] = kind;
                st->elem_strings[i] = sval;
                st->elem_ints[i] = ival;
            };

            // Swap two slots across ALL stores (the F-606 swap law).
            auto r23_swap = [&](CollectionShadow::CollectionState* st,
                                int32_t i, int32_t j) {
                if (!st->view_elements.empty()) {
                    std::swap(st->view_elements[i], st->view_elements[j]);
                    return;
                }
                std::swap(st->elements[i], st->elements[j]);
                if ((size_t)i < st->elem_kinds.size() &&
                    (size_t)j < st->elem_kinds.size())
                    std::swap(st->elem_kinds[i], st->elem_kinds[j]);
                if ((size_t)i < st->elem_strings.size() &&
                    (size_t)j < st->elem_strings.size())
                    std::swap(st->elem_strings[i], st->elem_strings[j]);
                if ((size_t)i < st->elem_ints.size() &&
                    (size_t)j < st->elem_ints.size())
                    std::swap(st->elem_ints[i], st->elem_ints[j]);
            };

            // Dual-store coherence: refresh heap array[i] fields when the
            // list also carries the engine-array shape (same as the sort
            // face's re-sync).
            auto r23_sync = [&](uint32_t lid,
                                const CollectionShadow::CollectionState* st,
                                int32_t n) {
                if (!heap_) return;
                int32_t alen = -1;
                if (!heap_->get_object_array_length(lid, alen) || alen != n)
                    return;
                for (int32_t i = 0; i < n; ++i) {
                    CallContext::Arg a = r23_elem(st, i);
                    const std::string fname =
                        "array[" + std::to_string(i) + "]";
                    if (a.kind == CallContext::Arg::Kind::STRING)
                        heap_->set_object_string_field(lid, fname,
                                                       a.string_val);
                    else if (a.kind == CallContext::Arg::Kind::INT)
                        heap_->set_object_int_field(lid, fname, a.int_val);
                    else if (a.kind == CallContext::Arg::Kind::OBJECT &&
                             a.object_id != 0)
                        heap_->set_object_ref_field(
                            lid, fname, a.object_id, "Ljava/lang/Object;",
                            "", false);
                }
            };

            // Bounded diagnostic (same shape as the F-606 diag).
            auto r23_diag = [](const char* what, int32_t n) {
                static thread_local uint64_t r23_diag_n = 0;
                if (r23_diag_n++ < 12)
                    std::cerr << "[R23-COL] Collections." << what
                              << " n=" << n << std::endl;
            };

            // OpenJDK Objects.equals law (the F-NEW-238/236d machinery):
            // null×null true; string content; int value; object pairs via
            // the app-defined equals resolver (identity fallback).
            auto r23_equal = [&](const CallContext::Arg& x,
                                 const CallContext::Arg& y) -> bool {
                bool xn = x.kind == CallContext::Arg::Kind::NULL_REF ||
                          (x.kind == CallContext::Arg::Kind::OBJECT &&
                           x.object_id == 0);
                bool yn = y.kind == CallContext::Arg::Kind::NULL_REF ||
                          (y.kind == CallContext::Arg::Kind::OBJECT &&
                           y.object_id == 0);
                if (xn || yn) return xn && yn;
                if (x.kind == CallContext::Arg::Kind::STRING &&
                    y.kind == CallContext::Arg::Kind::STRING)
                    return x.string_val == y.string_val;
                auto intv = [](const CallContext::Arg& a) -> int32_t {
                    if (a.kind == CallContext::Arg::Kind::INT) return a.int_val;
                    if (a.kind == CallContext::Arg::Kind::BOOL) return a.bool_val ? 1 : 0;
                    return static_cast<int32_t>(a.long_val);
                };
                auto is_int = [](const CallContext::Arg& a) {
                    return a.kind == CallContext::Arg::Kind::INT ||
                           a.kind == CallContext::Arg::Kind::BOOL ||
                           a.kind == CallContext::Arg::Kind::LONG;
                };
                if (is_int(x) && is_int(y)) return intv(x) == intv(y);
                // String content law across materializations: a STRING arg
                // equals a String heap-object element by CONTENT (F-NEW-248).
                auto str_heap = [&](const CallContext::Arg& a,
                                    std::string& out) -> bool {
                    if (a.kind != CallContext::Arg::Kind::OBJECT ||
                        a.object_id == 0 || !heap_)
                        return false;
                    return heap_->get_object_string_field(
                        a.object_id, "__string_value__", out);
                };
                std::string xs, ys;
                bool xh = str_heap(x, xs), yh = str_heap(y, ys);
                if (xh || yh) {
                    std::string xcs = x.kind == CallContext::Arg::Kind::STRING
                                          ? x.string_val : xs;
                    std::string ycs = y.kind == CallContext::Arg::Kind::STRING
                                          ? y.string_val : ys;
                    if (xh || x.kind == CallContext::Arg::Kind::STRING) {
                        if (yh || y.kind == CallContext::Arg::Kind::STRING)
                            return xcs == ycs;
                        return false;
                    }
                    return false;
                }
                if (x.kind == CallContext::Arg::Kind::OBJECT &&
                    y.kind == CallContext::Arg::Kind::OBJECT &&
                    x.object_id != 0 && y.object_id != 0) {
                    if (x.object_id == y.object_id) return true;
                    if (r23_app_eq) return r23_app_eq(x.object_id, y.object_id);
                    return false;
                }
                return false;
            };

            // Comparator/Comparable query law (same shape as F-606's
            // f606_cmp: comparator dex compare, natural string/int/
            // app compareTo; INT_MIN = incomparable → loud decline).
            auto r23_cmp = [&](const CallContext::Arg& x,
                               const CallContext::Arg& y,
                               uint32_t cmp_oid) -> int {
                if (cmp_oid != 0) {
                    auto o = r23_dex(cmp_oid, "compare", {x, y});
                    if (!o.ok || o.kind != 1) return INT_MIN;
                    return o.int_val;
                }
                if (x.kind == CallContext::Arg::Kind::STRING &&
                    y.kind == CallContext::Arg::Kind::STRING)
                    return x.string_val.compare(y.string_val);
                auto intv = [](const CallContext::Arg& a) -> int32_t {
                    if (a.kind == CallContext::Arg::Kind::INT) return a.int_val;
                    if (a.kind == CallContext::Arg::Kind::BOOL) return a.bool_val ? 1 : 0;
                    return static_cast<int32_t>(a.long_val);
                };
                auto is_int = [](const CallContext::Arg& a) {
                    return a.kind == CallContext::Arg::Kind::INT ||
                           a.kind == CallContext::Arg::Kind::BOOL ||
                           a.kind == CallContext::Arg::Kind::LONG;
                };
                if (is_int(x) && is_int(y))
                    return intv(x) < intv(y) ? -1 : (intv(x) > intv(y) ? 1 : 0);
                if (x.kind == CallContext::Arg::Kind::OBJECT &&
                    x.object_id != 0 && y.kind == CallContext::Arg::Kind::OBJECT &&
                    y.object_id != 0) {
                    auto o = r23_dex(x.object_id, "compareTo", {y});
                    if (!o.ok || o.kind != 1) return INT_MIN;
                    return o.int_val;
                }
                return INT_MIN;
            };

            // Resolve the list argument; decline maps/unknown receivers.
            auto r23_list = [&](uint32_t oid)
                -> CollectionShadow::CollectionState* {
                if (oid == 0) return nullptr;
                auto* st = get_or_create(oid, /*is_map=*/false);
                if (!st || st->is_map) return nullptr;
                return st;
            };

            // Serve an element Arg as the call's return value.
            auto r23_serve = [&](const CallContext::Arg& a) -> CallResult {
                if (a.kind == CallContext::Arg::Kind::STRING)
                    return CallResult::handled_string(a.string_val);
                if (a.kind == CallContext::Arg::Kind::INT)
                    return CallResult::handled_int(a.int_val);
                if (a.kind == CallContext::Arg::Kind::NULL_REF)
                    return CallResult::handled_null();
                std::string cls;
                if (heap_ && a.object_id != 0 &&
                    heap_->get_object_class(a.object_id, cls))
                    return CallResult::handled_object(a.object_id, cls);
                return CallResult::handled_object(a.object_id,
                                                  "Ljava/lang/Object;");
            };

            // ── reverse(List) — OpenJDK reverse law ──
            if (m == "reverse") {
                auto* st = r23_list(ctx.arg_as_object(0, 0));
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                for (int32_t i = 0, j = n - 1; i < j; ++i, --j)
                    r23_swap(st, i, j);
                r23_sync(ctx.arg_as_object(0, 0), st, n);
                r23_diag("reverse", n);
                return CallResult::handled_void();
            }

            // ── shuffle(List) — deterministic Fisher-Yates (fixed-seed
            // splitmix64; see the determinism note above) ──
            if (m == "shuffle") {
                uint32_t lid = ctx.arg_as_object(0, 0);
                auto* st = r23_list(lid);
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                static thread_local uint64_t r23_shuf_state =
                    0x4D494E49414E4452ULL;  // "MINIANDR" — fixed seed
                auto r23_next = [](uint64_t& s) -> uint64_t {
                    s += 0x9E3779B97F4A7C15ULL;
                    uint64_t z = s;
                    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
                    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
                    return z ^ (z >> 31);
                };
                for (int32_t i = n - 1; i > 0; --i) {
                    uint64_t d = r23_next(r23_shuf_state);
                    int32_t j = static_cast<int32_t>(d % static_cast<uint64_t>(i + 1));
                    r23_swap(st, i, j);
                }
                r23_sync(lid, st, n);
                r23_diag("shuffle", n);
                return CallResult::handled_void();
            }

            // ── swap(List, int, int) — AIOOBE law on bad indices ──
            if (m == "swap") {
                uint32_t lid = ctx.arg_as_object(0, 0);
                auto* st = r23_list(lid);
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (ctx.args.size() < 3) return CallResult::not_handled();
                auto intv = [](const CallContext::Arg& a) -> int32_t {
                    if (a.kind == CallContext::Arg::Kind::INT) return a.int_val;
                    if (a.kind == CallContext::Arg::Kind::BOOL) return a.bool_val ? 1 : 0;
                    return static_cast<int32_t>(a.long_val);
                };
                int32_t i = intv(ctx.args[1]), j = intv(ctx.args[2]);
                if (i < 0 || i >= n || j < 0 || j >= n)
                    return CallResult::handled_exception(
                        "Ljava/lang/IndexOutOfBoundsException;",
                        "Index " + std::to_string(i < 0 || i >= n ? i : j) +
                        " out of bounds for length " + std::to_string(n));
                r23_swap(st, i, j);
                r23_sync(lid, st, n);
                return CallResult::handled_void();
            }

            // ── rotate(List, int) — (i + d) mod n law ──
            if (m == "rotate") {
                uint32_t lid = ctx.arg_as_object(0, 0);
                auto* st = r23_list(lid);
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                if (ctx.args.size() < 2) return CallResult::not_handled();
                auto intv = [](const CallContext::Arg& a) -> int32_t {
                    if (a.kind == CallContext::Arg::Kind::INT) return a.int_val;
                    if (a.kind == CallContext::Arg::Kind::BOOL) return a.bool_val ? 1 : 0;
                    return static_cast<int32_t>(a.long_val);
                };
                int32_t d = intv(ctx.args[1]);
                if (n == 0 || d % n == 0) return CallResult::handled_void();
                int32_t dist = ((d % n) + n) % n;
                std::vector<CallContext::Arg> tmp;
                for (int32_t i = 0; i < n; ++i) tmp.push_back(r23_elem(st, i));
                for (int32_t i = 0; i < n; ++i)
                    r23_write(st, (i + dist) % n, tmp[i]);
                r23_sync(lid, st, n);
                r23_diag("rotate", n);
                return CallResult::handled_void();
            }

            // ── fill(List, T) / fill(T[], T) — both OpenJDK overloads ──
            if (m == "fill") {
                if (ctx.args.size() < 2) return CallResult::not_handled();
                uint32_t lid = ctx.arg_as_object(0, 0);
                int32_t alen = -1;
                if (lid != 0 && heap_ &&
                    heap_->get_object_array_length(lid, alen) && alen >= 0) {
                    if (alen > 4096) return CallResult::not_handled();
                    const CallContext::Arg& v = ctx.args[1];
                    for (int32_t i = 0; i < alen; ++i) {
                        const std::string fname =
                            "array[" + std::to_string(i) + "]";
                        if (v.kind == CallContext::Arg::Kind::STRING)
                            heap_->set_object_string_field(lid, fname,
                                                           v.string_val);
                        else if (v.kind == CallContext::Arg::Kind::INT ||
                                 v.kind == CallContext::Arg::Kind::BOOL ||
                                 v.kind == CallContext::Arg::Kind::LONG)
                            heap_->set_object_int_field(lid, fname,
                                                        v.kind ==
                                                                CallContext::Arg::Kind::INT
                                                            ? v.int_val
                                                            : 0);
                        else if (v.kind == CallContext::Arg::Kind::OBJECT &&
                                 v.object_id != 0)
                            heap_->set_object_ref_field(
                                lid, fname, v.object_id, "Ljava/lang/Object;",
                                "", false);
                    }
                    r23_diag("fill[]", alen);
                    return CallResult::handled_void();
                }
                auto* st = r23_list(lid);
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                for (int32_t i = 0; i < n; ++i)
                    r23_write(st, i, ctx.args[1]);
                r23_sync(lid, st, n);
                r23_diag("fill", n);
                return CallResult::handled_void();
            }

            // ── copy(List dest, List src) — IOOBE when src does not fit ──
            if (m == "copy") {
                uint32_t did = ctx.arg_as_object(0, 0);
                uint32_t sid = ctx.arg_as_object(1, 0);
                auto* dst = r23_list(did);
                auto* src = r23_list(sid);
                if (!dst || !src) return CallResult::not_handled();
                int32_t dn = r23_n(dst), sn = r23_n(src);
                if (sn > dn)
                    return CallResult::handled_exception(
                        "Ljava/lang/IndexOutOfBoundsException;",
                        "Source does not fit in dest");
                for (int32_t i = 0; i < sn; ++i)
                    r23_write(dst, i, r23_elem(src, i));
                r23_sync(did, dst, dn);
                r23_diag("copy", sn);
                return CallResult::handled_void();
            }

            // ── nCopies(int, T) — IAE on n<0; fresh list of n copies ──
            if (m == "nCopies") {
                if (ctx.args.empty()) return CallResult::not_handled();
                auto intv = [](const CallContext::Arg& a) -> int32_t {
                    if (a.kind == CallContext::Arg::Kind::INT) return a.int_val;
                    if (a.kind == CallContext::Arg::Kind::BOOL) return a.bool_val ? 1 : 0;
                    return static_cast<int32_t>(a.long_val);
                };
                int32_t nc = intv(ctx.args[0]);
                if (nc < 0)
                    return CallResult::handled_exception(
                        "Ljava/lang/IllegalArgumentException;",
                        "List length = " + std::to_string(nc));
                if (nc > 4096) return CallResult::not_handled();
                uint32_t list_id = heap_
                                       ? heap_->allocate("Ljava/util/ArrayList;")
                                       : 0;
                if (list_id == 0) return CallResult::not_handled();
                auto* st = get_or_create(list_id, /*is_map=*/false);
                CallContext::Arg e = ctx.args.size() >= 2
                                         ? ctx.args[1]
                                         : CallContext::Arg{};
                for (int32_t i = 0; i < nc; ++i) {
                    if (obj_id == 268) std::cerr << "[W268] push at line 1656 kind_avil" << std::endl;
                    st->elements.push_back(0);
                    st->elem_kinds.push_back(2);
                    st->elem_strings.push_back(std::string());
                    st->elem_ints.push_back(0);
                    r23_write(st, i, e);
                }
                r23_diag("nCopies", nc);
                return CallResult::handled_object(list_id,
                                                  "Ljava/util/List;");
            }

            // ── addAll(Collection, T...) — varargs array append law ──
            if (m == "addAll") {
                if (ctx.args.size() < 2) return CallResult::not_handled();
                uint32_t cid = ctx.arg_as_object(0, 0);
                auto* st = r23_list(cid);
                if (!st) return CallResult::not_handled();
                uint32_t arr = ctx.arg_as_object(1, 0);
                int32_t alen = -1;
                if (arr == 0 || !heap_ ||
                    !heap_->get_object_array_length(arr, alen) || alen < 0)
                    return CallResult::not_handled();
                if (alen > 4096) return CallResult::not_handled();
                for (int32_t i = 0; i < alen; ++i) {
                    CallContext::Arg a;
                    uint32_t ref = 0;
                    std::string sv;
                    if (heap_->get_object_array_ref_element(arr, (size_t)i, ref) &&
                        ref != 0) {
                        std::string content;
                        if (heap_->get_object_string_field(ref, "__string_value__", content))
                            a.kind = CallContext::Arg::Kind::STRING,
                            a.string_val = content;
                        else {
                            a.kind = CallContext::Arg::Kind::OBJECT;
                            a.object_id = ref;
                        }
                    } else if (heap_->get_object_array_string_element(arr, (size_t)i, sv)) {
                        a.kind = CallContext::Arg::Kind::STRING;
                        a.string_val = sv;
                    } else {
                        a.kind = CallContext::Arg::Kind::NULL_REF;
                    }
                    int32_t before = r23_n(st);
                    if (obj_id == 268) std::cerr << "[W268] push at line 1700 kind_avil" << std::endl;
                    st->elements.push_back(0);
                    st->elem_kinds.push_back(2);
                    st->elem_strings.push_back(std::string());
                    st->elem_ints.push_back(0);
                    r23_write(st, before, a);
                }
                r23_sync(cid, st, r23_n(st));
                r23_diag("addAll", alen);
                return CallResult::handled_bool(true);
            }

            // ── min/max(Collection[, Comparator]) — NoSuchElementException
            // on empty; ClassCastException (loud, via decline) when
            // incomparable per the OpenJDK contracts ──
            if (m == "min" || m == "max") {
                auto* st = r23_list(ctx.arg_as_object(0, 0));
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n == 0)
                    return CallResult::handled_exception(
                        "Ljava/util/NoSuchElementException;",
                        "Collection is empty");
                if (n > 4096) return CallResult::not_handled();
                uint32_t cmp = ctx.args.size() >= 2
                                   ? ctx.arg_as_object(1, 0) : 0;
                CallContext::Arg best = r23_elem(st, 0);
                for (int32_t i = 1; i < n; ++i) {
                    CallContext::Arg e = r23_elem(st, i);
                    int c = r23_cmp(e, best, cmp);
                    if (c == INT_MIN)
                        return CallResult::handled_exception(
                            "Ljava/lang/ClassCastException;",
                            "incomparable elements in " + m);
                    bool better = (m == "min") ? (c < 0) : (c > 0);
                    if (better) best = e;
                }
                r23_diag(m.c_str(), n);
                return r23_serve(best);
            }

            // ── binarySearch(List, key[, Comparator]) — the sorted-list
            // contract; ClassCastException on incomparable ──
            if (m == "binarySearch") {
                auto* st = r23_list(ctx.arg_as_object(0, 0));
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                if (ctx.args.size() < 2) return CallResult::not_handled();
                uint32_t cmp = ctx.args.size() >= 3
                                   ? ctx.arg_as_object(2, 0) : 0;
                CallContext::Arg key = ctx.args[1];
                int32_t lo = 0, hi = n - 1;
                while (lo <= hi) {
                    int32_t mid = (lo + hi) / 2;
                    int c = r23_cmp(r23_elem(st, mid), key, cmp);
                    if (c == INT_MIN)
                        return CallResult::handled_exception(
                            "Ljava/lang/ClassCastException;",
                            "incomparable key in binarySearch");
                    if (c < 0) lo = mid + 1;
                    else if (c > 0) hi = mid - 1;
                    else return CallResult::handled_int(mid);
                }
                return CallResult::handled_int(-(lo + 1));
            }

            // ── frequency(Collection, Object) — Objects.equals count ──
            if (m == "frequency") {
                auto* st = r23_list(ctx.arg_as_object(0, 0));
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                if (ctx.args.size() < 2) return CallResult::not_handled();
                int32_t hits = 0;
                for (int32_t i = 0; i < n; ++i)
                    if (r23_equal(r23_elem(st, i), ctx.args[1])) ++hits;
                return CallResult::handled_int(hits);
            }

            // ── disjoint(c1, c2) — no common element under Objects.equals ──
            if (m == "disjoint") {
                auto* a = r23_list(ctx.arg_as_object(0, 0));
                auto* b = r23_list(ctx.arg_as_object(1, 0));
                if (!a || !b) return CallResult::not_handled();
                int32_t na = r23_n(a), nb = r23_n(b);
                if ((int64_t)na * nb > 1000000LL)
                    return CallResult::not_handled();
                for (int32_t i = 0; i < na; ++i)
                    for (int32_t j = 0; j < nb; ++j)
                        if (r23_equal(r23_elem(a, i), r23_elem(b, j)))
                            return CallResult::handled_bool(false);
                return CallResult::handled_bool(true);
            }

            // ── replaceAll(List, old, new) — true when any replaced ──
            if (m == "replaceAll") {
                uint32_t lid = ctx.arg_as_object(0, 0);
                auto* st = r23_list(lid);
                if (!st) return CallResult::not_handled();
                int32_t n = r23_n(st);
                if (n > 4096) return CallResult::not_handled();
                if (ctx.args.size() < 3) return CallResult::not_handled();
                bool any = false;
                for (int32_t i = 0; i < n; ++i) {
                    if (r23_equal(r23_elem(st, i), ctx.args[1])) {
                        r23_write(st, i, ctx.args[2]);
                        any = true;
                    }
                }
                if (any) r23_sync(lid, st, n);
                return CallResult::handled_bool(any);
            }

            // ── indexOfSubList / lastIndexOfSubList — window scan ──
            if (m == "indexOfSubList" || m == "lastIndexOfSubList") {
                auto* src = r23_list(ctx.arg_as_object(0, 0));
                auto* tgt = r23_list(ctx.arg_as_object(1, 0));
                if (!src || !tgt) return CallResult::not_handled();
                int32_t sn = r23_n(src), tn = r23_n(tgt);
                if (sn > 4096 || tn > 4096) return CallResult::not_handled();
                if (tn > sn) return CallResult::handled_int(-1);
                if (tn == 0)
                    return CallResult::handled_int(
                        m == "indexOfSubList" ? 0 : sn);
                int32_t found = -1;
                for (int32_t i = 0; i + tn <= sn; ++i) {
                    bool ok = true;
                    for (int32_t j = 0; j < tn; ++j)
                        if (!r23_equal(r23_elem(src, i + j),
                                       r23_elem(tgt, j))) {
                            ok = false;
                            break;
                        }
                    if (ok) {
                        found = i;
                        if (m == "indexOfSubList") break;
                    }
                }
                return CallResult::handled_int(found);
            }
        }
    }

    // EXP-056: Do not handle calls on null objects (object_id=0).
    // When a method returns null (e.g., getFragmentStack returns null
    // because the field was never initialized), calling isEmpty() on
    // that null should NOT create a fake empty collection — it should
    // fall through to the legacy bridge which returns void/default.
    // Otherwise, isEmpty() returns true on a null list, which causes
    // if-nez to branch incorrectly.
    // LAW-F (CONT-18): static stream faces carry NO receiver (obj_id == 0)
    // — exempt them from the no-receiver decline gate below, or every
    // Stream.of / Collectors.toList call answers the generic stub null and
    // the first downstream pipeline op NPEs (fcol probe K15).
    const bool static_stream_face =
        (ctx.class_name == "Ljava/util/stream/Stream;" && m == "of") ||
        (ctx.class_name == "Ljava/util/stream/Collectors;" &&
         (m == "toList" || m == "toSet"));
    if (obj_id == 0 && m != "<init>" && !static_stream_face) {
        return CallResult::not_handled();
    }

    // <init> — mark the collection as existing.
    // F-090h (R-NEW-321): the copy-constructor family —
    // OpenJDK HashMap(Map)/LinkedHashMap(Map)/LinkedHashMap(Map) and
    // ArrayList(Collection)/HashSet(Collection): the new collection starts
    // with EVERY entry/element of the source. Kotlin lowers its
    // `toReadOnlyMap`/`toList`/`toSet` builtins to exactly these
    // constructors (dooz evidence: z1/A.H = `new LinkedHashMap(source)`);
    // an empty copy zero-iterated androidx.navigation's Navigator attach
    // loop → "You cannot access the Navigator's state until the Navigator
    // is attached" ISE → MainActivity.onCreate died → Compose never
    // composed. Capacity/int-form constructors remain no-ops.
    if (m == "<init>") {
        // W6 (Coder-4) probe: every collection ctor entry with args —
        // the hollow-includes-list forensics (F-C4-570 root-pinning).
        {
            static thread_local const bool w6c_on =
                std::getenv("MINIANDROID_W6_CTOR_PROBE") != nullptr;
            static thread_local uint64_t w6c_n = 0;
            if (w6c_on && w6c_n++ < 200) {
                std::cerr << "[W6-CTOR] " << ctx.class_name << ".<init> obj#"
                          << obj_id << " nargs=" << ctx.args.size();
                for (size_t w6c_i = 0;
                     w6c_i < ctx.args.size() && w6c_i < 2; ++w6c_i) {
                    const auto& w6c_a = ctx.args[w6c_i];
                    std::cerr << " a" << w6c_i << ":k"
                              << static_cast<int>(w6c_a.kind)
                              << "/o" << w6c_a.object_id
                              << "/c" << (w6c_a.object_class.empty()
                                              ? std::string("-")
                                              : w6c_a.object_class);
                }
                std::cerr << " caller=" << ctx.caller << std::endl;
            }
        }
        // ── F-NEW-236b (fairymahjong F-235 probe face): SET vs MAP family
        // law. OpenJDK HashSet/LinkedHashSet/TreeSet are NOT maps — the old
        // find("Set") clause stamped every set's CollectionState is_map=true,
        // so add() appended to elements while size()/isEmpty() read
        // map_entries (always 0): a LinkedHashSet grew nowhere (probe
        // F235-P07: 3 adds → size 0; game face: toSet() 50 adds → size 0 →
        // Kotlin's EmptySet arm → the BoardShape dedup gate threw the game's
        // own IAE "Duplicate tile position"). Law: only Map classes are
        // is_map; the whole Set family stays element-backed.
        bool is_map =
            ctx.class_name.find("Map") != std::string::npos;
        auto* st = get_or_create(obj_id, is_map);
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0 &&
            ctx.args[0].object_id != obj_id) {
            if (is_map) {
                auto* src = get_or_create(ctx.args[0].object_id, true);
                for (auto& kv : src->map_entries)
                    st->map_entries[kv.first] = kv.second;
                for (auto& kv : src->map_string_entries)
                    st->map_string_entries[kv.first] = kv.second;
            } else {
                auto* src = get_or_create(ctx.args[0].object_id, false);
                st->elements = src->elements;
                // R-NEW-464 closeout: the copy carries the string-element
                // parallel stores too (OpenJDK ArrayList(Collection) copies
                // c.toArray() verbatim — string identity included).
                st->elem_kinds = src->elem_kinds;
                st->elem_strings = src->elem_strings;
                st->view_elements = src->view_elements;
                // ── R-NEW-360 (S45 GAME PLAYABILITY GATE): ARRAY-BACKED
                // SOURCE COPY LAW ────────────────────────────────────────
                // OpenJDK ArrayList(Collection c) iterates c's elements —
                // whatever internal store c uses. kotlin's
                // `arrayListOf(*array)` / `toList()` lower to
                // `new ArrayList(Arrays$ArrayList(array))` where the SOURCE
                // collection's only storage IS the raw array object. R8
                // renames Arrays$ArrayList (dooz23: Lzc;) so the shadow
                // cannot claim it by name and its CollectionState stays
                // empty — the copy-ctor copied ZERO elements and the
                // downstream `last()` threw NoSuchElementException("List is
                // empty.") inside NavController.popBackStack, killing the
                // first composition (dooz23 blank frame, rc=1 face of
                // R-NEW-344). Generic law: when the source CollectionState
                // carries no elements, probe the source heap object's fields
                // for an ARRAY reference ([... with __array_length__] +
                // array[i] element fields) and copy those elements. This is
                // name-agnostic — every wrapper-collection family benefits.
                if (st->elements.empty() && st->view_elements.empty() && heap_) {
                    std::vector<std::string> fields =
                        heap_->get_object_field_names(ctx.args[0].object_id);
                    {
                        static thread_local uint64_t r360_diag = 0;
                        if (r360_diag++ < 40) {
                            std::cerr << "[R360-DIAG] copy-ctor src="
                                      << ctx.args[0].object_id
                                      << " class="
                                      << (ctx.args[0].object_class.empty()
                                              ? "?"
                                              : ctx.args[0].object_class)
                                      << " fields=" << fields.size();
                            for (size_t di = 0; di < fields.size() && di < 6; ++di)
                                std::cerr << " \"" << fields[di] << "\"";
                            std::cerr << std::endl;
                        }
                    }
                    for (const auto& fname : fields) {
                        // The wrapper's field must reference an ARRAY object
                        // (engine arrays carry __array_length__).
                        uint32_t backing_arr = 0;
                        if (!heap_->get_object_ref_field(ctx.args[0].object_id,
                                                         fname, backing_arr) ||
                            backing_arr == 0)
                            continue;
                        int32_t alen = -1;
                        if (!heap_->get_object_array_length(backing_arr, alen) ||
                            alen < 0 || alen > 4096)
                            continue;  // sanity bound
                        bool complete = true;
                        for (int32_t ai = 0; ai < alen; ++ai) {
                            uint32_t elem = 0;
                            if (!heap_->get_object_array_ref_element(
                                    backing_arr, (size_t)ai, elem) ||
                                elem == 0) {
                                complete = false;
                                break;
                            }
                            if (obj_id == 268) std::cerr << "[W268] push at line 1984 kind_avil" << std::endl;
                            st->elements.push_back(elem);
                        }
                        if (complete && alen > 0) {
                            // S48 §25: forensic probe output is env-gated.
                            if (std::getenv("MINIANDROID_PROBE")) std::cerr << "[R360-COPY] ArrayList(Collection) src="
                                      << ctx.args[0].object_id
                                      << " via field=\"" << fname
                                      << "\" arr=" << backing_arr
                                      << " elems=" << alen << std::endl;
                            break;
                        }
                        st->elements.clear();  // incomplete probe — try next
                    }
                }
            }
        }
        return CallResult::handled_void();
    }

    // List operations
    if (m == "add") {
        // add(item) or add(index, item)
        // ── F-SUBLIST-VIEW-GUARD (#599): a view box's add() is BACKED — the
        // element is inserted into the PARENT at the window offset and the
        // view's end moves with it (OpenJDK SubList.add). Before this guard
        // the generic arm appended to the view's own (empty) state and the
        // parent never grew.
        int32_t vg_p = 0, vg_off = 0, vg_to = -1;
        if (heap_ && obj_id != 0 &&
            heap_->get_object_int_field(obj_id, "__sublist_parent__", vg_p) &&
            vg_p != 0 &&
            heap_->get_object_int_field(obj_id, "__sublist_off__", vg_off)) {
            auto* vg_ps = get_or_create(static_cast<uint32_t>(vg_p));
            if (vg_ps && !vg_ps->is_map) {
                if (!heap_->get_object_int_field(obj_id, "__sublist_to__", vg_to) || vg_to < 0)
                    vg_to = static_cast<int32_t>(vg_ps->elements.size());
                int32_t vg_at = vg_to - vg_off;
                if (ctx.args.size() >= 2) {
                    vg_at = ctx.arg_as_int(0, -1);
                    if (vg_at < 0 || vg_at > vg_to - vg_off)
                        return CallResult::handled_exception(
                            "Ljava/lang/IndexOutOfBoundsException;",
                            "Index: " + std::to_string(vg_at) + ", Size: " +
                                std::to_string(vg_to - vg_off));
                }
                const int32_t vg_ai = vg_off + vg_at;
                uint32_t vg_item = ctx.arg_as_object(ctx.args.size() >= 2 ? 1 : 0, 0);
                uint8_t vg_kind = 2;
                int32_t vg_ival = 0;
                std::string vg_sval;
                lawb_classify_arg(ctx.args[ctx.args.size() >= 2 ? 1 : 0], vg_item, vg_kind, vg_ival, vg_sval);
                auto vg_ins = [&](auto& vec, auto val) {
                    vec.insert(vec.begin() + std::min<int32_t>(vg_ai, static_cast<int32_t>(vec.size())), val);
                };
                vg_ins(vg_ps->elements, vg_item);
                vg_ins(vg_ps->elem_kinds, vg_kind);
                vg_ins(vg_ps->elem_strings, vg_sval);
                vg_ins(vg_ps->elem_ints, vg_ival);
                heap_->set_object_int_field(obj_id, "__sublist_to__", vg_to + 1);
                return CallResult::handled_bool(true);
            }
        }
        auto* state = get_or_create(obj_id);
        if (ctx.args.size() >= 2) {
            // add(index, item)
            int32_t idx = ctx.arg_as_int(0);
            {
                static const bool lat2_on =
                    std::getenv("MINIANDROID_LISTADD_TRACE") != nullptr;
                static thread_local uint64_t lat2_n = 0;
                if (lat2_on && lat2_n < 200) {
                    ++lat2_n;
                    std::cerr << "[LISTADD2] map=" << obj_id
                              << " idx=" << idx
                              << " kind=" << (int)ctx.args[1].kind
                              << " caller=" << ctx.caller << std::endl;
                }
            }
            // F-NEW-238: kind-aware insert keeps all four parallel stores
            // index-aligned (elements/kinds/strings/ints).
            const auto& a1 = ctx.args[1];
            bool a1_is_int =
                a1.kind == CallContext::Arg::Kind::INT ||
                a1.kind == CallContext::Arg::Kind::BOOL ||
                a1.kind == CallContext::Arg::Kind::LONG;
            uint32_t item = ctx.arg_as_object(1, 0);
            uint8_t kind = 2;
            int32_t ival = 0;
            std::string sval;
            if (a1_is_int) {
                kind = 3;
                ival = a1.kind == CallContext::Arg::Kind::INT
                           ? a1.int_val
                           : (a1.kind == CallContext::Arg::Kind::BOOL
                                  ? (a1.bool_val ? 1 : 0)
                                  : static_cast<int32_t>(a1.long_val));
            } else if (a1.kind == CallContext::Arg::Kind::FLOAT ||
                       a1.kind == CallContext::Arg::Kind::DOUBLE) {
                // F-LIST-FP (S226): add(index, item) twin of the add(item)
                // law — box the raw float slot (valueOf shape), kind-1
                // object element; the Number-unbox law answers the reads.
                const char* ffp_cls =
                    a1.kind == CallContext::Arg::Kind::FLOAT
                        ? "Ljava/lang/Float;" : "Ljava/lang/Double;";
                if (heap_) {
                    uint32_t ffp_box = heap_->allocate(ffp_cls);
                    if (a1.kind == CallContext::Arg::Kind::FLOAT)
                        heap_->set_object_float_field(ffp_box, "value",
                                                      a1.float_val);
                    else
                        heap_->set_object_double_field(ffp_box, "value",
                                                       a1.double_val);
                    item = ffp_box;
                }
                kind = item != 0 ? 1 : 4;
            } else if (item != 0) {
                kind = 1;
            } else if (a1.kind == CallContext::Arg::Kind::STRING) {
                // F-NEW-271: a genuine empty-string element stays kind 2.
                sval = ctx.arg_as_string(1);
            } else {
                // F-NEW-271: NULL_REF / zero-ref object → kind 4 null
                // element (typed null on every serve).
                kind = 4;
            }
            if (idx >= 0 && (size_t)idx <= state->elements.size()) {
                state->elements.insert(state->elements.begin() + idx, item);
                state->elem_kinds.insert(state->elem_kinds.begin() + idx,
                                         kind);
                state->elem_strings.insert(
                    state->elem_strings.begin() + idx, sval);
                state->elem_ints.insert(state->elem_ints.begin() + idx, ival);
            }
        } else if (ctx.args.size() >= 1) {
            // add(item) — R-NEW-464 closeout: STRING args keep their value
            // (kind 2) instead of collapsing to object id 0.
            const auto& a0 = ctx.args[0];
            // ── F-NEW-238: INT-ELEMENT FIDELITY (kind 3) — INT/BOOL/LONG
            // args keep their numeric value; arg_as_object(0)=0 poisoned
            // every Integer element to a kind-2 EMPTY string pre-fix.
            const bool a0_is_int =
                a0.kind == CallContext::Arg::Kind::INT ||
                a0.kind == CallContext::Arg::Kind::BOOL ||
                a0.kind == CallContext::Arg::Kind::LONG;
            auto a0_int_value = [&]() -> int32_t {
                if (a0.kind == CallContext::Arg::Kind::INT) return a0.int_val;
                if (a0.kind == CallContext::Arg::Kind::BOOL) return a0.bool_val ? 1 : 0;
                return static_cast<int32_t>(a0.long_val);
            };
            // ── F-NEW-236c: SET-FAMILY ADD DEDUP LAW (OpenJDK
            // HashSet.add → map.put(e, PRESENT) == null test). For every
            // Set class the element is inserted ONLY when no equal element
            // is already present, and the return value carries the real
            // insert outcome. Equality scope: object-id identity, string
            // content, and — via the F-NEW-236d engine-installed resolver —
            // the element's own app-defined equals(Object).
            const bool set_family =
                ctx.class_name.find("Set") != std::string::npos;
            if (set_family) {
                // alias to the engine-installed resolver (readable name)
                auto& AppEqualsFnSlot = CollectionShadow::app_equals_slot;
                uint32_t incoming = ctx.arg_as_object(0, 0);
                std::string incoming_str;
                bool has_str = false;
                if (a0.kind == CallContext::Arg::Kind::STRING ||
                    (a0.kind == CallContext::Arg::Kind::OBJECT &&
                     a0.object_id == 0 && !a0.string_val.empty())) {
                    incoming_str = ctx.arg_as_string(0);
                    has_str = true;
                } else if (incoming != 0 && heap_) {
                    // string-heap elements compare by content
                    heap_->get_object_string_field(
                        incoming, "__string_value__", incoming_str);
                }
                bool present = false;
                const auto& app_eq = AppEqualsFnSlot();
                for (size_t ei = 0; ei < state->elements.size(); ++ei) {
                    uint32_t e = state->elements[ei];
                    std::string es;
                    bool e_is_str =
                        ei < state->elem_kinds.size() &&
                        state->elem_kinds[ei] == 2;
                    // F-NEW-238: kind-3 int elements compare by value.
                    bool e_is_int =
                        ei < state->elem_kinds.size() &&
                        state->elem_kinds[ei] == 3;
                    if (e_is_int) {
                        if (a0_is_int) {
                            int32_t ev = ei < state->elem_ints.size()
                                             ? state->elem_ints[ei] : 0;
                            if (ev == a0_int_value()) { present = true; break; }
                        }
                        continue;
                    }
                    if (e_is_str) {
                        es = ei < state->elem_strings.size()
                                 ? state->elem_strings[ei]
                                 : std::string();
                        if (has_str && es == incoming_str) { present = true; break; }
                        continue;
                    }
                    if (has_str) {
                        // element may itself be a string-heap object
                        if (e != 0 && heap_ &&
                            heap_->get_object_string_field(
                                e, "__string_value__", es) &&
                            es == incoming_str) { present = true; break; }
                        continue;
                    }
                    if (incoming != 0 && e == incoming) { present = true; break; }
                    // F-NEW-236d: distinct heap objects — the app's own
                    // equals(Object) law decides (engine-installed).
                    if (incoming != 0 && e != 0 && app_eq &&
                        app_eq(e, incoming)) { present = true; break; }
                }
                if (present) return CallResult::handled_bool(false);
            }
            if (a0.kind == CallContext::Arg::Kind::STRING ||
                (a0.kind == CallContext::Arg::Kind::OBJECT &&
                 a0.object_id == 0 && !a0.string_val.empty())) {
                if (obj_id == 268) std::cerr << "[W268] push at line 2164 kind_avil" << std::endl;
                state->elements.push_back(0);
                state->elem_kinds.push_back(2);
                state->elem_strings.push_back(ctx.arg_as_string(0));
                state->elem_ints.push_back(0);
            } else if (a0_is_int) {
                // F-NEW-238: kind-3 slot — the value survives in elem_ints.
                if (obj_id == 268) std::cerr << "[W268] push at line 2170 kind_avil" << std::endl;
                state->elements.push_back(0);
                state->elem_kinds.push_back(3);
                state->elem_strings.push_back(std::string());
                state->elem_ints.push_back(a0_int_value());
            {
                static const bool lat_on =
                    std::getenv("MINIANDROID_LISTADD_TRACE") != nullptr;
                static thread_local uint64_t lat_n = 0;
                if (lat_on && lat_n < 20000) {
                    ++lat_n;
                    std::cerr << "[LISTADD] map=" << obj_id
                              << " kind=" << (int)a0.kind
                              << " caller=" << ctx.caller << std::endl;
                }
            }
            } else if (a0.kind == CallContext::Arg::Kind::FLOAT ||
                       a0.kind == CallContext::Arg::Kind::DOUBLE) {
                // ── F-LIST-FP (S226; #508 Vector-Pinball Color.fromList chain):
                // FLOAT/DOUBLE ELEMENT FIDELITY. OpenJDK ArrayList<Double>.add
                // autoboxes the raw float slot through Double.valueOf. The
                // pre-law arm classified every float arg as
                // arg_as_object(0)=0 → the kind-4 TYPED-NULL encoding →
                // bouncy's Color.fromList(List<Double>) read
                // (Number)list.get(i) → null → NPE at pc=16 (the ballcolor/
                // launchPosition table lists — the SECOND APP-BOUNDARY death
                // after the F-JSON-NULL sentinel fix, same live run). Law:
                // box the raw value through the valueOf shape (a heap box
                // with the "value" field — the same convention the engine's
                // Double.valueOf law mints) and store a kind-1 object
                // element; the Number-unbox law answers the reads.
                const char* ffp_cls =
                    a0.kind == CallContext::Arg::Kind::FLOAT
                        ? "Ljava/lang/Float;" : "Ljava/lang/Double;";
                if (heap_) {
                    uint32_t ffp_box = heap_->allocate(ffp_cls);
                    if (a0.kind == CallContext::Arg::Kind::FLOAT)
                        heap_->set_object_float_field(ffp_box, "value",
                                                      a0.float_val);
                    else
                        heap_->set_object_double_field(ffp_box, "value",
                                                       a0.double_val);
                    if (obj_id == 268) std::cerr << "[W268] push at line 2211 kind_avil" << std::endl;
                    state->elements.push_back(ffp_box);
                    state->elem_kinds.push_back(1);
                    state->elem_strings.push_back(std::string());
                    state->elem_ints.push_back(0);
                } else {
                    if (obj_id == 268) std::cerr << "[W268] push at line 2216 kind_avil" << std::endl;
                    state->elements.push_back(0);
                    state->elem_kinds.push_back(4);
                    state->elem_strings.push_back(std::string());
                    state->elem_ints.push_back(0);
                }
            } else {
                uint32_t item = ctx.arg_as_object(0, 0);
                // [R342-COWSET] Set semantics: CopyOnWriteArraySet.add is a
                // no-op returning false when the element is already present
                // (AOSP: backed by CopyOnWriteArrayList.addIfAbsent).
                if (ctx.class_name.find("CopyOnWriteArraySet") !=
                    std::string::npos) {
                    for (uint32_t e : state->elements) {
                        if (e == item) return CallResult::handled_bool(false);
                    }
                }
                if (obj_id == 268) std::cerr << "[W268] push at line 2232 kind_avil" << std::endl;
                state->elements.push_back(item);
                // F-NEW-271: this branch is reached only for non-string,
                // non-int args, so item == 0 here IS a null element
                // (NULL_REF / zero-ref object) → kind 4, not the lossy
                // kind-2 + "" encoding that fabricated "" Strings.
                state->elem_kinds.push_back(item != 0 ? 1 : 4);
                state->elem_strings.push_back(std::string());
                state->elem_ints.push_back(0);
            }
        }
        return CallResult::handled_bool(true);
    }

    // ────────────────────────────────────────────────────────────────────
    // LAW-F (CONT-18): SUBLIST VIEW LAW.
    // OpenJDK List.subList(fromIdx, toIdx) returns a VIEW: every element
    // op on the view resolves against the BACKING list at fromIdx + idx
    // (AbstractList.SubList), and every op on the backing list inside the
    // window reads back through the view. The pre-law shadow had no
    // subList handler at all — the call answered null and the consumer's
    // first element op NPE'd (fcol probe K3 "threw NPE").
    //
    // Mint: the view is a heap box carrying __sublist_parent__ (the
    // backing store's shadow object id) + __sublist_off__ (fromIdx). The
    // redirect below serves get/set/add/remove/size/isEmpty against the
    // parent state at the offset. Structural parent mutation OUTSIDE the
    // view window is the OpenJDK ConcurrentModificationException boundary
    // — untracked here (documented bound: fail-faithful CoMod detection
    // DEFERRED; the window math below stays coherent for non-structural
    // interleavings, which is the OpenJDK contract for read/write faces).
    // ────────────────────────────────────────────────────────────────────
    if (m == "subList" && ctx.args.size() >= 2 && obj_id != 0) {
        // ── CONT-69 (F-NEW-369 root family): NESTED-VIEW resolution law ──
        // OpenJDK AbstractList.subList: `new SubList(this, from, to)` — a
        // subList of a subList nests: the window resolves against the
        // receiver's OWN window (offset + bounds), and the product binds to
        // the ROOT backing list. Pre-fix: a view receiver entered
        // get_or_create(view_box) → a FRESH EMPTY state → n=0 → every
        // nested subList(from>0) threw the bogus
        // IndexOutOfBoundsException("... with size 0") (llk probe P8).
        int32_t root_parent = static_cast<int32_t>(obj_id);
        int32_t win_off = 0, win_to = -1;
        int32_t up_parent = 0, up_off = 0, up_to = 0;
        if (heap_ &&
            heap_->get_object_int_field(obj_id, "__sublist_parent__",
                                        up_parent) &&
            up_parent != 0 &&
            heap_->get_object_int_field(obj_id, "__sublist_off__", up_off)) {
            int32_t up_to = -1;
            heap_->get_object_int_field(obj_id, "__sublist_to__", up_to);
            auto* up_state = get_or_create(static_cast<uint32_t>(up_parent));
            if (up_to < 0)
                up_to = static_cast<int32_t>(up_state->elements.size());
            root_parent = up_parent;
            win_off = up_off;
            win_to = up_to;
        }
        auto* parent = get_or_create(static_cast<uint32_t>(root_parent));
        if (parent->is_map) return CallResult::not_handled();
        const int32_t from = ctx.arg_as_int(0, -1);
        const int32_t to = ctx.arg_as_int(1, -1);
        // The bounds check runs against the RECEIVER's own window size
        // (AOSP: SubList.size() == to - off of the receiver's window).
        int32_t n = (win_to >= 0)
                       ? (win_to - win_off)
                       : static_cast<int32_t>(parent->elements.size());
        // ── F-NEW-948 (M50/M53 recovery, M55 re-land; #780): the
        // bounds-check size must be the AUTHORITATIVE size mirror, not the
        // shadow elements vector alone. Arrays.asList products (S25-W1c
        // dual store: slot store + elements vector) carry an EMPTY shadow
        // vector while __array_length__ holds the truth — subList(4, 11)
        // answered "with size 0" and the kotlin Intrinsics sanitize died
        // (clock_3 config thread). ART contract: AbstractList.subList
        // validates against the parent's size().
        if (win_to < 0) {
            int32_t f948_alen = -1;
            if (parent->elements.empty() && heap_ &&
                heap_->get_object_array_length(
                    static_cast<uint32_t>(root_parent), f948_alen) &&
                f948_alen >= 0) {
                n = f948_alen;
            }
        }
        // OpenJDK AbstractList.subList bounds law: from > to throws
        // IllegalArgumentException ("fromIndex(x) > toIndex(y)"); any other
        // out-of-range pair throws IndexOutOfBoundsException (OpenJDK 21
        // oracle: tests/fixtures/sublist/SubListOracle.java).
        if (from > to)
            return CallResult::handled_exception(
                "Ljava/lang/IllegalArgumentException;",
                "fromIndex(" + std::to_string(from) + ") > toIndex(" +
                    std::to_string(to) + ")");
        if (from < 0 || to > n)
            return CallResult::handled_exception(
                "Ljava/lang/IndexOutOfBoundsException;",
                "subList(" + std::to_string(from) + ", " +
                    std::to_string(to) + ") with size " + std::to_string(n));
        uint32_t box = heap_->allocate("Ljava/util/ArrayList;");
        heap_->set_object_int_field(box, "__sublist_parent__", root_parent);
        // The window is [win_off + from, win_off + to) on the ROOT state —
        // the AOSP SubList(offset + fromIndex, offset + toIndex) law. The
        // exclusive end is stored too: size()/get()/add() bounds must use
        // the window, not parent.size() - off (which is only correct when
        // to == parent.size()).
        heap_->set_object_int_field(box, "__sublist_off__", win_off + from);
        heap_->set_object_int_field(box, "__sublist_to__", win_off + to);
        return CallResult::handled_object(box, "Ljava/util/List;");
    }

    // SubList VIEW redirect: the receiver carries the view marker → every
    // element face resolves against the parent store window
    // [__sublist_off__, __sublist_to__) (AOSP SubList law; the exclusive
    // end defaults to the parent size for markers minted before the
    // __sublist_to__ field existed).
    {
        int32_t slp = 0, slo = 0;
        if (heap_ && obj_id != 0 &&
            heap_->get_object_int_field(obj_id, "__sublist_parent__", slp) &&
            slp != 0 &&
            heap_->get_object_int_field(obj_id, "__sublist_off__", slo)) {
            auto* ps = get_or_create(static_cast<uint32_t>(slp));
            int32_t sto = -1;
            heap_->get_object_int_field(obj_id, "__sublist_to__", sto);
            if (sto < 0 ||
                sto > static_cast<int32_t>(ps->elements.size()))
                sto = static_cast<int32_t>(ps->elements.size());
            if (m == "size")
                return CallResult::handled_int(sto - slo);
            if (m == "isEmpty")
                return CallResult::handled_bool(sto <= slo);
            // ── CONT-69 (F-NEW-369 ROOT): iterator on a view box ─────────
            // The redirect previously declined every face it did not list
            // ("Unknown face on a view box: decline loudly") — iterator()
            // answered NULL and the app's first for-each over the subList
            // NPE'd at hasNext (memory cold path: reduce() returns
            // list.subList(0,n) → ResIdAdapter.getResourceName for-each →
            // SplashActivity.onCreate unwind → white face). AOSP law:
            // SubList.iterator() = the parent list's iterator restricted
            // to the window [off, to). The box binds to the VIEW object;
            // hasNext/next resolve the window through the same markers.
            if (m == "iterator") {
                if (!heap_) return CallResult::not_handled();
                uint32_t it_id = heap_->allocate("Ljava/util/Iterator;");
                heap_->set_object_ref_field(it_id, "__iterator_parent__",
                                            obj_id, ctx.class_name, "",
                                            false);
                heap_->set_object_int_field(it_id, "__iterator_pos__", 0);
                return CallResult::handled_object(it_id,
                                                  "Ljava/util/Iterator;");
            }
            if (m == "get") {
                int32_t gi = ctx.arg_as_int(0, -1);
                int32_t ai = slo + gi;
                if (gi < 0 || ai >= sto)
                    return CallResult::handled_exception(
                        "Ljava/lang/IndexOutOfBoundsException;",
                        "subList.get(" + std::to_string(gi) + ")");
                return lawa_serve_slot(*ps, ai);
            }
            if (m == "set") {
                int32_t si = ctx.arg_as_int(0, -1);
                int32_t ai = slo + si;
                if (si < 0 || ai >= sto)
                    return CallResult::handled_exception(
                        "Ljava/lang/IndexOutOfBoundsException;",
                        "subList.set(" + std::to_string(si) + ", e)");
                uint32_t prev = ps->elements[ai];
                uint8_t prev_kind =
                    ai < static_cast<int32_t>(ps->elem_kinds.size())
                        ? ps->elem_kinds[ai]
                        : uint8_t{0};
                std::string prev_str =
                    ai < static_cast<int32_t>(ps->elem_strings.size())
                        ? ps->elem_strings[ai]
                        : std::string();
                int32_t prev_int =
                    ai < static_cast<int32_t>(ps->elem_ints.size())
                        ? ps->elem_ints[ai]
                        : 0;
                uint32_t item = ctx.arg_as_object(1, 0);
                uint8_t kind = 2;
                int32_t ival = 0;
                std::string sval;
                if (ctx.args.size() >= 2)
                    lawb_classify_arg(ctx.args[1], item, kind, ival, sval);
                ps->elements[ai] = item;
                if (ai < static_cast<int32_t>(ps->elem_kinds.size()))
                    ps->elem_kinds[ai] = kind;
                if (ai < static_cast<int32_t>(ps->elem_strings.size()))
                    ps->elem_strings[ai] = sval;
                if (ai < static_cast<int32_t>(ps->elem_ints.size()))
                    ps->elem_ints[ai] = ival;
                if (prev_kind == 3) return CallResult::handled_int(prev_int);
                if (prev_kind == 2) return CallResult::handled_string(prev_str);
                if (prev != 0)
                    return CallResult::handled_object(prev,
                                                       "Ljava/lang/Object;");
                return CallResult::handled_null();
            }
            if (m == "add") {
                // add(e) appends at the window end; add(idx, e) inserts.
                // Bounds are the WINDOW [slo, sto) — AOSP SubList.add
                // inserts inside the view and shifts the parent tail.
                int32_t at = sto - slo;
                if (ctx.args.size() >= 2) {
                    at = ctx.arg_as_int(0, -1);
                    if (at < 0 || at > sto - slo)
                        return CallResult::handled_exception(
                            "Ljava/lang/IndexOutOfBoundsException;",
                            "subList.add(" + std::to_string(at) + ", e)");
                }
                int32_t ai = slo + at;
                uint32_t item = ctx.arg_as_object(
                    ctx.args.size() >= 2 ? 1 : 0, 0);
                uint8_t kind = 2;
                int32_t ival = 0;
                std::string sval;
                lawb_classify_arg(ctx.args[ctx.args.size() >= 2 ? 1 : 0],
                                  item, kind, ival, sval);
                ps->elements.insert(ps->elements.begin() + ai, item);
                ps->elem_kinds.insert(ps->elem_kinds.begin() + ai, kind);
                ps->elem_strings.insert(ps->elem_strings.begin() + ai, sval);
                ps->elem_ints.insert(ps->elem_ints.begin() + ai, ival);
                return CallResult::handled_bool(true);
            }
            if (m == "remove") {
                int32_t ri = ctx.arg_as_int(0, -1);
                int32_t ai = slo + ri;
                if (ri < 0 || ai >= sto)
                    return CallResult::handled_exception(
                        "Ljava/lang/IndexOutOfBoundsException;",
                        "subList.remove(" + std::to_string(ri) + ")");
                // F-SUBLIST-VIEW-GUARD (#599): a removal through the view
                // shrinks the view as well as the parent (OpenJDK SubList).
                CallResult vg_rr = lawa_remove_index(*ps, ai);
                heap_->set_object_int_field(obj_id, "__sublist_to__", sto - 1);
                return vg_rr;
            }
            // ── F-SUBLIST-VIEW-GUARD (#599): clear() through a view removes
            // exactly the window from the parent and empties the view
            // (OpenJDK SubList.removeRange).
            if (m == "clear") {
                for (int32_t ck = 0; ck < sto - slo; ++ck)
                    lawa_remove_index(*ps, slo);
                heap_->set_object_int_field(obj_id, "__sublist_to__", slo);
                return CallResult::handled_void();
            }
            // Unknown face on a view box: decline loudly — the registry
            // falls through instead of corrupting the parent store.
            return CallResult::not_handled();
        }
    }

    // ────────────────────────────────────────────────────────────────────
    // LAW-C/E (CONT-18): JAVA-8 COLLECTION DEFAULT-METHOD FAMILY LAW.
    // OpenJDK Collection/List/Map Java-8 defaults execute against the REAL
    // backing store with real semantics: removeIf (conditional bulk remove,
    // returns changed), sort (merged comparator sort), forEach (element/
    // entry action), removeAll/retainAll (bulk equality remove), Map.merge
    // (remapping function), Map.computeIfAbsent (mapping function),
    // Map.getOrDefault (mapping-or-default). The shadow channel had NO
    // handlers for any of these faces — the registry declined, the bridge
    // generic stub answered null/false and every face silently no-op'd
    // (fcol probe K6 getOrDefault/remOk, K13 removeIf, K14 sort, K16 bulk,
    // K17 merge/compute, K18 forEach).
    //
    // Functional arguments are REAL DEX code (D8-desugared lambda classes):
    // they run through the engine-installed dex_invoke_slot() (same
    // channel discipline as app_equals_slot). When the channel cannot
    // resolve the callee the law DECLINES — loud not-handled, never a
    // faked result (no suppression discipline).
    // ────────────────────────────────────────────────────────────────────
    const auto& dex_invoke = CollectionShadow::dex_invoke_slot();

    // Element-face precondition: non-map element store. Maps take the
    // Map faces below; element stores never enter them.
    auto* lstate = (obj_id != 0) ? get_or_create(obj_id) : nullptr;
    const bool is_list_state = lstate && !lstate->is_map;

    // Convert a stored slot into a CallContext::Arg for the callback.
    auto slot_to_arg = [](const CollectionState& st,
                          int32_t i) -> CallContext::Arg {
        CallContext::Arg a;
        uint8_t k = i < static_cast<int32_t>(st.elem_kinds.size())
                        ? st.elem_kinds[i]
                        : (st.elements[i] != 0 ? uint8_t{1} : uint8_t{0});
        if (k == 4) {  // F-NEW-271: null element → typed null arg
            a.kind = CallContext::Arg::Kind::NULL_REF;
        } else if (k == 3) {
            a.kind = CallContext::Arg::Kind::INT;
            a.int_val = i < static_cast<int32_t>(st.elem_ints.size())
                            ? st.elem_ints[i]
                            : 0;
        } else if (k == 2) {
            a.kind = CallContext::Arg::Kind::STRING;
            a.string_val =
                i < static_cast<int32_t>(st.elem_strings.size())
                    ? st.elem_strings[i]
                    : std::string();
        } else if (st.elements[i] != 0) {
            a.kind = CallContext::Arg::Kind::OBJECT;
            a.object_id = st.elements[i];
        } else {
            a.kind = CallContext::Arg::Kind::NULL_REF;
        }
        return a;
    };

    // ── K13 face: Collection.removeIf(Predicate) ────────────────────────
    if (m == "removeIf" && ctx.args.size() >= 1 && is_list_state) {
        if (!dex_invoke) return CallResult::not_handled();
        uint32_t pred = ctx.arg_as_object(0, 0);
        if (pred == 0) return CallResult::not_handled();
        bool changed = false;
        const int32_t n = static_cast<int32_t>(lstate->elements.size());
        // Descending pass: OpenJDK removeIf compacts the backing array in
        // one sweep; descending index keeps every surviving slot stable
        // while earlier slots are still tested (same visible contract).
        for (int32_t i = n - 1; i >= 0; --i) {
            std::vector<CallContext::Arg> cargs;
            cargs.push_back(slot_to_arg(*lstate, i));
            DexCallOutcome o = dex_invoke(pred, "test", cargs);
            if (!o.ok) return CallResult::not_handled();  // loud decline
            const bool hit = o.kind == 1
                                 ? (o.bool_val || o.int_val != 0)
                                 : false;
            if (hit) {
                CallResult r = lawa_remove_index(*lstate, i);
                if (r.handled) changed = true;
            }
        }
        return CallResult::handled_bool(changed);
    }

    // ── K14 face: List.sort(Comparator) ─────────────────────────────────
    if (m == "sort" && ctx.args.size() >= 1 && is_list_state) {
        if (!dex_invoke) return CallResult::not_handled();
        uint32_t cmp = ctx.arg_as_object(0, 0);
        if (cmp == 0) return CallResult::not_handled();
        const int32_t n = static_cast<int32_t>(lstate->elements.size());
        if (n < 2) return CallResult::handled_void();
        if (n > 4096) return CallResult::not_handled();  // honesty bound
        // Stable insertion sort over the four parallel stores moved in
        // lockstep (TimSort's visible contract for small runs: stable,
        // total, comparator-driven).
        for (int32_t i = 1; i < n; ++i) {
            for (int32_t j = i; j > 0; --j) {
                DexCallOutcome o = dex_invoke(cmp, "compare",
                    {slot_to_arg(*lstate, j - 1), slot_to_arg(*lstate, j)});
                if (!o.ok) return CallResult::not_handled();  // loud decline
                if (o.kind != 1) return CallResult::not_handled();
                if (o.int_val <= 0) break;  // in order (stable: <= keeps)
                // Swap slots j-1 <-> j across all four stores.
                std::swap(lstate->elements[j - 1], lstate->elements[j]);
                std::swap(lstate->elem_kinds[j - 1], lstate->elem_kinds[j]);
                std::swap(lstate->elem_strings[j - 1],
                          lstate->elem_strings[j]);
                std::swap(lstate->elem_ints[j - 1], lstate->elem_ints[j]);
            }
        }
        return CallResult::handled_void();
    }

    // ── K18 face: Iterable.forEach(Consumer) / Map.forEach(BiConsumer) ──
    if (m == "forEach" && ctx.args.size() >= 1) {
        if (!dex_invoke) return CallResult::not_handled();
        uint32_t action = ctx.arg_as_object(0, 0);
        if (action == 0) return CallResult::not_handled();
        auto* fstate = (obj_id != 0) ? get_or_create(obj_id) : nullptr;
        if (!fstate) return CallResult::not_handled();
        if (fstate->is_map) {
            // BiConsumer.accept(key, value) — string keys verbatim; object
            // keys as their derived identity arg (same convention as put).
            for (const auto& kv : fstate->map_string_entries) {
                CallContext::Arg ka, va;
                ka.kind = CallContext::Arg::Kind::STRING;
                ka.string_val = kv.first;
                va.kind = CallContext::Arg::Kind::STRING;
                va.string_val = kv.second;
                DexCallOutcome o = dex_invoke(action, "accept", {ka, va});
                if (!o.ok) return CallResult::not_handled();
            }
            for (const auto& kv : fstate->map_entries) {
                CallContext::Arg ka, va;
                ka.kind = CallContext::Arg::Kind::STRING;
                ka.string_val = kv.first;
                va.kind = CallContext::Arg::Kind::OBJECT;
                va.object_id = kv.second;
                DexCallOutcome o = dex_invoke(action, "accept", {ka, va});
                if (!o.ok) return CallResult::not_handled();
            }
            return CallResult::handled_void();
        }
        const int32_t n = static_cast<int32_t>(fstate->elements.size());
        for (int32_t i = 0; i < n; ++i) {
            DexCallOutcome o = dex_invoke(action, "accept",
                                          {slot_to_arg(*fstate, i)});
            if (!o.ok) return CallResult::not_handled();  // loud decline
        }
        return CallResult::handled_void();
    }

    // ── K16 faces: Collection.removeAll/retainAll(Collection) ───────────
    // OpenJDK bulk law: membership by the element's own equality (string
    // content / numeric value / the app's equals via app_equals_slot);
    // removeAll erases members, retainAll erases non-members; both return
    // whether the store changed.
    if ((m == "removeAll" || m == "retainAll") && ctx.args.size() >= 1 &&
        is_list_state) {
        uint32_t other_id = ctx.arg_as_object(0, 0);
        if (other_id == 0) return CallResult::not_handled();
        auto* ostate = get_or_create(other_id);
        const bool want_removed = (m == "removeAll");
        bool changed = false;
        const auto& app_eq = CollectionShadow::app_equals_slot();
        auto member_of_other = [&](int32_t i) -> bool {
            uint8_t k = i < static_cast<int32_t>(lstate->elem_kinds.size())
                            ? lstate->elem_kinds[i]
                            : (lstate->elements[i] != 0 ? uint8_t{1}
                                                        : uint8_t{0});
            for (size_t j = 0; j < ostate->elements.size(); ++j) {
                uint8_t ok2 =
                    j < ostate->elem_kinds.size()
                        ? ostate->elem_kinds[j]
                        : (ostate->elements[j] != 0 ? uint8_t{1}
                                                    : uint8_t{0});
                if (k != ok2) continue;
                if (k == 4) return true;  // F-NEW-271: null == null element
                if (k == 3) {
                    if (lstate->elem_ints[i] == ostate->elem_ints[j])
                        return true;
                } else if (k == 2) {
                    if (lstate->elem_strings[i] == ostate->elem_strings[j])
                        return true;
                } else if (app_eq &&
                           app_eq(lstate->elements[i], ostate->elements[j])) {
                    return true;
                }
            }
            return false;
        };
        for (int32_t i = static_cast<int32_t>(lstate->elements.size()) - 1;
             i >= 0; --i) {
            const bool hit = member_of_other(i);
            if (hit == want_removed) {
                lawa_remove_index(*lstate, i);
                changed = true;
            }
        }
        return CallResult::handled_bool(changed);
    }

    // ── Map faces (K17 merge/computeIfAbsent, K6 getOrDefault) ──────────
    if ((m == "merge" || m == "computeIfAbsent" || m == "getOrDefault") &&
        obj_id != 0) {
        auto* mstate = get_or_create(obj_id, true);
        if (!mstate->is_map) return CallResult::not_handled();
        std::string key = map_key_value_law(ctx, 0, heap_);
        // Map value lookup — string entries first (same precedence as get).
        auto lookup = [&]() -> CallResult {
            auto sit = mstate->map_string_entries.find(key);
            if (sit != mstate->map_string_entries.end())
                return CallResult::handled_string(sit->second);
            auto it = mstate->map_entries.find(key);
            if (it != mstate->map_entries.end() && it->second != 0)
                return CallResult::handled_object(it->second,
                                                   "Ljava/lang/Object;");
            return CallResult::not_handled();
        };
        // Store a value kind-aware (string verbatim / object id), mirroring
        // the put law's two-store split.
        auto store = [&](const CallContext::Arg& va) {
            if (va.kind == CallContext::Arg::Kind::STRING)
                mstate->map_string_entries[key] = va.string_val;
            else if (va.kind == CallContext::Arg::Kind::OBJECT)
                mstate->map_entries[key] = va.object_id;
        };
        if (m == "getOrDefault") {
            // OpenJDK Map.getOrDefault: mapping present → the mapping,
            // else the default (the default is returned VERBATIM — same
            // object identity; never re-boxed).
            CallResult hit = lookup();
            if (hit.handled) return hit;
            if (ctx.args.size() >= 2) {
                const auto& da = ctx.args[1];
                if (da.kind == CallContext::Arg::Kind::STRING)
                    return CallResult::handled_string(da.string_val);
                if (da.kind == CallContext::Arg::Kind::OBJECT)
                    return CallResult::handled_object(
                        da.object_id, da.object_class.empty()
                                          ? "Ljava/lang/Object;"
                                          : da.object_class);
                if (da.kind == CallContext::Arg::Kind::INT)
                    return CallResult::handled_int(da.int_val);
            }
            return CallResult::handled_null();
        }
        if (!dex_invoke) return CallResult::not_handled();
        if (m == "computeIfAbsent") {
            // OpenJDK: present → the mapping (function NOT invoked);
            // absent → key = function.apply(key); null result → no
            // mapping recorded, return null; else record + return.
            CallResult hit = lookup();
            if (hit.handled) return hit;
            uint32_t fn = ctx.args.size() >= 2 ? ctx.arg_as_object(1, 0) : 0;
            if (fn == 0) return CallResult::not_handled();
            CallContext::Arg ka;
            ka.kind = CallContext::Arg::Kind::STRING;
            ka.string_val = key;
            DexCallOutcome o = dex_invoke(fn, "apply", {ka});
            if (!o.ok) return CallResult::not_handled();  // loud decline
            if (o.kind == 0) return CallResult::handled_null();
            CallContext::Arg va;
            if (o.kind == 2) {
                va.kind = CallContext::Arg::Kind::OBJECT;
                va.object_id = o.obj_id;
            } else if (o.kind == 3) {
                va.kind = CallContext::Arg::Kind::STRING;
                va.string_val = o.str_val;
            } else {
                return CallResult::not_handled();
            }
            store(va);
            if (o.kind == 2)
                return CallResult::handled_object(o.obj_id, o.obj_class);
            return CallResult::handled_string(o.str_val);
        }
        // merge(key, val, remFunc): absent → put(val); present →
        // put(remFunc.apply(old, val)); null remap → REMOVE the entry
        // (OpenJDK merge law) and return null.
        if (ctx.args.size() < 3) return CallResult::not_handled();
        uint32_t fn = ctx.arg_as_object(2, 0);
        CallResult hit = lookup();
        if (!hit.handled) {
            // Absent: record the new value verbatim (never invoke the fn).
            const auto& va = ctx.args[1];
            store(va);
            if (va.kind == CallContext::Arg::Kind::STRING)
                return CallResult::handled_string(va.string_val);
            if (va.kind == CallContext::Arg::Kind::OBJECT)
                return CallResult::handled_object(
                    va.object_id,
                    va.object_class.empty() ? "Ljava/lang/Object;"
                                            : va.object_class);
            return CallResult::handled_int(va.int_val);
        }
        if (fn == 0) return CallResult::not_handled();
        // Present: derive the OLD value arg kind-faithfully.
        CallContext::Arg old_arg;
        {
            auto sit = mstate->map_string_entries.find(key);
            auto it = mstate->map_entries.find(key);
            if (sit != mstate->map_string_entries.end()) {
                old_arg.kind = CallContext::Arg::Kind::STRING;
                old_arg.string_val = sit->second;
            } else if (it != mstate->map_entries.end()) {
                old_arg.kind = CallContext::Arg::Kind::OBJECT;
                old_arg.object_id = it->second;
            } else {
                return CallResult::not_handled();
            }
        }
        DexCallOutcome o = dex_invoke(fn, "apply", {old_arg, ctx.args[1]});
        if (!o.ok) return CallResult::not_handled();  // loud decline
        if (o.kind == 0) {
            // OpenJDK: null remap → remove the mapping, return null.
            mstate->map_string_entries.erase(key);
            mstate->map_entries.erase(key);
            return CallResult::handled_null();
        }
        CallContext::Arg va;
        if (o.kind == 2) {
            va.kind = CallContext::Arg::Kind::OBJECT;
            va.object_id = o.obj_id;
        } else if (o.kind == 3) {
            va.kind = CallContext::Arg::Kind::STRING;
            va.string_val = o.str_val;
        } else {
            return CallResult::not_handled();
        }
        store(va);
        if (o.kind == 2)
            return CallResult::handled_object(o.obj_id, o.obj_class);
        return CallResult::handled_string(o.str_val);
    }

    // ────────────────────────────────────────────────────────────────────
    // LAW-F (CONT-18): STREAM PIPELINE LAW (bounded face set).
    // OpenJDK java.util.stream: a linear of→filter→collect pipeline
    // materializes a source, applies each predicate stage, and the
    // terminal collect(toList()) produces a real List whose elements are
    // the surviving source elements. Faces (all keyed on the stream
    // FAMILY — no app names):
    //   Stream.of(T...)            [static]  → source stream box
    //   Collectors.toList()        [static]  → collector box
    //   Stream.filter(Predicate)   [virtual] → eager stage evaluation
    //   Stream.collect(Collector)  [virtual] → materialized ArrayList
    // EAGER evaluation is the honest bound: laziness is unobservable
    // within a linear of→filter→collect chain (no short-circuit terminal
    // in this face set). The rest of the stream family (map/flatMap/
    // sorted/primitive streams/spliterators) stays DEFERRED — unimplemented
    // faces decline loudly below.
    // ────────────────────────────────────────────────────────────────────
    if (ctx.class_name == "Ljava/util/stream/Collectors;" && m == "toList") {
        uint32_t cbox = heap_->allocate("Ljava/util/stream/Collector;");
        heap_->set_object_int_field(cbox, "__collector_kind__", 1);
        return CallResult::handled_object(cbox,
                                           "Ljava/util/stream/Collector;");
    }
    if (ctx.class_name == "Ljava/util/stream/Stream;" && m == "of") {
        // Varargs: args[0] is the T[] array box (engine array convention:
        // __array_length__ + array[i] fields, read through the shadow
        // heap's array accessors).
        if (std::getenv("MINIANDROID_LAWCEF_TRACE"))
            std::cerr << "[LAWCEF-OF] of-law entered nargs=" << ctx.args.size() << std::endl;
        uint32_t sbox = heap_->allocate("Ljava/util/stream/Stream;");
        heap_->set_object_int_field(sbox, "__stream_stage__", 0);
        auto* st2 = get_or_create(sbox, false);
        if (ctx.args.size() >= 1 &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            uint32_t arr = ctx.args[0].object_id;
            int32_t alen = 0;
            heap_->get_object_array_length(arr, alen);
            if (alen > 4096) return CallResult::not_handled();
            for (int32_t ai = 0; ai < alen; ++ai) {
                uint32_t item = 0;
                uint8_t kind = 2;
                int32_t ival = 0;
                std::string sval;
                if (heap_->get_object_array_string_element(
                        arr, static_cast<size_t>(ai), sval)) {
                    kind = 2;
                } else if (heap_->get_object_array_ref_element(
                               arr, static_cast<size_t>(ai), item)) {
                    kind = 1;
                } else {
                    // F-NEW-271: unknown/null element representation →
                    // kind 4 (typed null on serve), not the lossy kind-2
                    // + "" encoding.
                    kind = 4;
                }
                if (obj_id == 268) std::cerr << "[W268] push at line 2837 kind_avil" << std::endl;
                st2->elements.push_back(item);
                st2->elem_kinds.push_back(kind);
                st2->elem_strings.push_back(sval);
                st2->elem_ints.push_back(ival);
            }
        }
        return CallResult::handled_object(sbox, "Ljava/util/stream/Stream;");
    }
    if (ctx.class_name.find("Ljava/util/stream/") == 0 &&
        (m == "filter" || m == "collect") && obj_id != 0) {
        int32_t stage = 0;
        if (!heap_->get_object_int_field(obj_id, "__stream_stage__", stage))
            return CallResult::not_handled();  // not a stream box
        auto* st3 = get_or_create(obj_id, false);
        if (m == "filter") {
            if (!dex_invoke) return CallResult::not_handled();
            uint32_t pred = ctx.args.size() >= 1 ? ctx.arg_as_object(0, 0) : 0;
            if (pred == 0) return CallResult::not_handled();
            std::vector<uint32_t> ne;
            std::vector<uint8_t> nk;
            std::vector<std::string> ns;
            std::vector<int32_t> ni;
            const int32_t n = static_cast<int32_t>(st3->elements.size());
            for (int32_t i = 0; i < n; ++i) {
                DexCallOutcome o = dex_invoke(pred, "test",
                                              {slot_to_arg(*st3, i)});
                if (!o.ok) return CallResult::not_handled();  // loud decline
                const bool keep =
                    o.kind == 1 && (o.bool_val || o.int_val != 0);
                if (keep) {
                    ne.push_back(st3->elements[i]);
                    nk.push_back(i < static_cast<int32_t>(st3->elem_kinds.size())
                                     ? st3->elem_kinds[i]
                                     : uint8_t{0});
                    ns.push_back(i < static_cast<int32_t>(st3->elem_strings.size())
                                     ? st3->elem_strings[i]
                                     : std::string());
                    ni.push_back(i < static_cast<int32_t>(st3->elem_ints.size())
                                     ? st3->elem_ints[i]
                                     : 0);
                }
            }
            st3->elements = std::move(ne);
            st3->elem_kinds = std::move(nk);
            st3->elem_strings = std::move(ns);
            st3->elem_ints = std::move(ni);
            heap_->set_object_int_field(obj_id, "__stream_stage__", 1);
            return CallResult::handled_object(obj_id,
                                               "Ljava/util/stream/Stream;");
        }
        // collect(Collector) — the only supported collector kind is
        // __collector_kind__=1 (toList): materialize a real ArrayList
        // whose store carries the surviving elements.
        if (m == "collect") {
            int32_t ckind = 0;
            uint32_t col = ctx.args.size() >= 1 ? ctx.arg_as_object(0, 0) : 0;
            if (col == 0 ||
                !heap_->get_object_int_field(col, "__collector_kind__",
                                             ckind) ||
                ckind != 1)
                return CallResult::not_handled();  // unknown collector
            uint32_t lbox = heap_->allocate("Ljava/util/ArrayList;");
            auto* lst = get_or_create(lbox, false);
            lst->elements = st3->elements;
            lst->elem_kinds = st3->elem_kinds;
            lst->elem_strings = st3->elem_strings;
            lst->elem_ints = st3->elem_ints;
            return CallResult::handled_object(lbox, "Ljava/util/ArrayList;");
        }
    }

    if (m == "get") {
        auto* state = get_or_create(obj_id);
        // ── F-GLZ-DIAG (S226; bouncy FieldElement.createFromParameters
        // chain): bounded map-get truth probe. The live run answered NULL
        // for params.get("class") after map_string_entries recorded the
        // pair — surface the RESOLVED key + entry counts + arg kinds so
        // the miss is attributable (put/get convention vs state identity).
        if (std::getenv("MINIANDROID_MAPGET_TRACE") != nullptr) {
            static thread_local uint64_t mgt_n = 0;
            std::string mgt_key =
                state->is_map ? map_key_value_law(ctx, 0, heap_) : "<list>";
            bool mgt_hit_str = state->map_string_entries.count(mgt_key) > 0;
            if ((mgt_key == "class" ||
                 ctx.caller.find("createFromParameters") != std::string::npos) &&
                mgt_n < 40) {
                ++mgt_n;
                std::cerr << "[MAPGET] map=" << obj_id << " is_map="
                          << (state->is_map ? 1 : 0) << " argc="
                          << ctx.args.size()
                          << " key=\"" << mgt_key << "\""
                          << " hit=" << (mgt_hit_str ? 1 : 0)
                          << " str_entries=" << state->map_string_entries.size()
                          << " obj_entries=" << state->map_entries.size()
                          << " caller=" << ctx.caller
                          << std::endl;
            }
        }
        // ── F-NEW-946 (M50/M53 recovery, M55 re-land; #778): Map-class
        // receiver — the receiver's class IS the map contract. A Map-family
        // receiver whose CollectionState materialized lazily (the R414
        // default-init path: no prior put → is_map=false, an empty
        // List-shaped store) must NEVER take the int-key-as-index path
        // (F-NEW-259g-a converts the key into an index against size 0 →
        // IndexOutOfBoundsException "Index: 2131230808, Size: 0" — ART
        // answers null for a missing key). Branch on the receiver class
        // BEFORE any range/index law can fire.
        if (!state->is_map && !ctx.receiver_class.empty()) {
            static const char* const kF946MapFamily[] = {
                "Ljava/util/WeakHashMap;",   "Ljava/util/HashMap;",
                "Ljava/util/LinkedHashMap;", "Ljava/util/TreeMap;",
                "Ljava/util/Hashtable;",     "Ljava/util/IdentityHashMap;",
                "Ljava/util/EnumMap;",
                "Ljava/util/concurrent/ConcurrentHashMap;",
                "Ljava/util/concurrent/ConcurrentSkipListMap;",
                "Landroid/util/ArrayMap;",   "Landroid/util/SimpleArrayMap;",
                "Landroid/util/ArraySet;"};
            for (const char* mk : kF946MapFamily) {
                if (ctx.receiver_class == mk) {
                    // Map semantics: string/object entry lookup, null on
                    // miss — the is_map branch below, verbatim.
                    std::string f946_key = map_key_value_law(ctx, 0, heap_);
                    auto f946_sit = state->map_string_entries.find(f946_key);
                    if (f946_sit != state->map_string_entries.end())
                        return CallResult::handled_string(f946_sit->second);
                    auto f946_it = state->map_entries.find(f946_key);
                    if (f946_it != state->map_entries.end() &&
                        f946_it->second != 0)
                        return CallResult::handled_object(
                            f946_it->second, "Ljava/lang/Object;");
                    return CallResult::handled_null();
                }
            }
        }
        // EXP-071 Phase 7: For Map collections (HashMap, ConcurrentHashMap),
        // get(key) uses the key string to look up map_entries or
        // map_string_entries. For List collections (ArrayList, LinkedList),
        // get(index) uses the integer index to look up elements[].
        if (state->is_map) {
            std::string key = map_key_value_law(ctx, 0, heap_);
            // ── W20 F-C4-718 forensics (env-gated MINIANDROID_W20_MAP): ──
            // the maybeInject get — the key + hit state + (first miss) a
            // full dump of the injector map's stored key set.
            if (std::getenv("MINIANDROID_W20_MAP") != nullptr &&
                ctx.caller.find("maybeInject") != std::string::npos) {
                bool w20_hit =
                    state->map_string_entries.count(key) > 0 ||
                    (state->map_entries.count(key) > 0 &&
                     state->map_entries[key] != 0);
                static thread_local uint64_t w20_get_n = 0;
                if (w20_get_n < 40) {
                    ++w20_get_n;
                    std::cerr << "[W20-GET] map=" << obj_id
                              << " key=\"" << key << "\" hit="
                              << (w20_hit ? 1 : 0)
                              << " obj_entries="
                              << state->map_entries.size()
                              << " str_entries="
                              << state->map_string_entries.size()
                              << std::endl;
                    if (!w20_hit) {
                        for (const auto& wk : state->map_entries)
                            std::cerr << "    MAPKEY(obj): " << wk.first
                                      << std::endl;
                        for (const auto& wk : state->map_string_entries)
                            std::cerr << "    MAPKEY(str): " << wk.first
                                      << std::endl;
                    }
                }
            }
            // S173 NDFE probe (env-gated, bounded 64): the Koin instance
            // index lookups for the featureflag family — the residual
            // NoDefinitionFoundException unwinding Scope.get→resolve→
            // resolveInstance→resolveFromContext (S172 frontier). Logs the
            // RAW get-key so it can be byte-compared against the stored
            // index key "…BaseCatalogFeatureFlagProvider:local:_root_".
            if (key.find("featureflag") != std::string::npos &&
                std::getenv("MINIANDROID_S173_PROBE") != nullptr) {
                static thread_local uint64_t s173_mapget = 0;
                if (s173_mapget < 64) {
                    ++s173_mapget;
                    bool s173_hit =
                        state->map_string_entries.count(key) > 0 ||
                        (state->map_entries.count(key) > 0 &&
                         state->map_entries[key] != 0);
                    std::cerr << "[S173-MAPGET] map=" << obj_id
                              << " key=\"" << key << "\""
                              << " hit=" << (s173_hit ? 1 : 0)
                              << " obj_entries="
                              << state->map_entries.size()
                              << " str_entries="
                              << state->map_string_entries.size()
                              << " caller=" << ctx.class_name << "."
                              << ctx.method << std::endl;
                }
            }
            // ── M56 Koin-index probe (#787, env-gated): every "::"-bearing
            // index key (Koin's IndexKey format "type::qualifier") — put
            // AND get — with the shadow store's live state, so a put→get
            // miss on the same receiver is attributable in ONE run.
            if (key.find("::") != std::string::npos &&
                std::getenv("MINIANDROID_M56_KOIN_PROBE") != nullptr) {
                static thread_local uint64_t m56sh_n = 0;
                if (m56sh_n++ < 300) {
                    bool m56sh_hit =
                        state->map_string_entries.count(key) > 0 ||
                        (state->map_entries.count(key) > 0 &&
                         state->map_entries[key] != 0);
                    std::cerr << "[M56-KOIN-SH] get map=" << obj_id
                              << " key=\"" << key << "\" hit="
                              << (m56sh_hit ? 1 : 0)
                              << " obj_entries="
                              << state->map_entries.size()
                              << " str_entries="
                              << state->map_string_entries.size()
                              << " caller=" << ctx.caller
                              << std::endl;
                    if (!m56sh_hit) {
                        for (const auto& mk : state->map_entries)
                            std::cerr << "    M56K-OBJKEY: " << mk.first
                                      << std::endl;
                        for (const auto& mk : state->map_string_entries)
                            std::cerr << "    M56K-STRKEY: " << mk.first
                                      << std::endl;
                    }
                }
            }
            // EXP-071 diagnostic
            if (key.find("US") != std::string::npos) {
                std::cerr << "[EXP071-CS-GET] map=" << obj_id
                          << " key=\"" << key << "\""
                          << " is_map=" << state->is_map
                          << " str_entries=" << state->map_string_entries.size()
                          << " obj_entries=" << state->map_entries.size()
                          << " caller=" << ctx.class_name << std::endl;
            }
            // S90 DIAG (F-NEW-162): trace lifecycle-walk map gets
            if (!key.empty() && key[0] == 'L' &&
                key.find("lifecycle") != std::string::npos) {
                std::cerr << "[S90-LIFECYCLE-GET] map=" << obj_id
                          << " key=\"" << key << "\""
                          << " obj_entries=" << state->map_entries.size()
                          << " caller=" << ctx.class_name << "."
                          << ctx.method << std::endl;
            }
            // Check string entries first.
            auto sit = state->map_string_entries.find(key);
            if (sit != state->map_string_entries.end()) {
                return CallResult::handled_string(sit->second);
            }
            // Then check object entries.
            auto it = state->map_entries.find(key);
            if (it != state->map_entries.end() && it->second != 0) {
                return CallResult::handled_object(it->second, "Ljava/lang/Object;");
            }
            return CallResult::handled_null();
        }
        // List: get(index) → element (R-NEW-464: kind-2 string fidelity)
        int32_t idx = ctx.arg_as_int(0, -1);
        // ── F-NEW-259g-a: JDK LIST GET RANGE LAW (CONT-16) ──────────────
        // OpenJDK ArrayList.get/LinkedList.get → rangeCheck(index):
        //   index < 0 || index >= size → IndexOutOfBoundsException
        //   ("Index: N, Size: S"). AbstractList$Itr.next() RELIES on the
        //   concrete get() to bound the walk (f259g probe row K: size()
        //   = 4 through the inherited salt field, backing size 2 → the
        //   extra get(2)/get(3) MUST throw — the old channel answered
        //   null and the iterator walked 4 iterations, masking the law).
        // Authoritative size mirrors the size() law: the shadow store
        // when non-empty, else the engine array-fields store
        // (__array_length__ — the F-101/Arrays.asList convention).
        {
            int32_t eff_size = static_cast<int32_t>(state->elements.size());
            if (state->elements.empty() && heap_) {
                int32_t alen = 0;
                if (heap_->get_object_array_length(obj_id, alen) && alen >= 0)
                    eff_size = alen;
            }
            if (idx < 0 || idx >= eff_size) {
                return CallResult::handled_exception(
                    "Ljava/lang/IndexOutOfBoundsException;",
                    "Index: " + std::to_string(idx) +
                        ", Size: " + std::to_string(eff_size));
            }
        }
        // ── F-NEW-237b: engine-array-backed fallback — serve the element
        // from the heap "array[i]" store (Arrays.asList / F-101 products)
        // when the shadow state is empty (see the size() law).
        if (!state->is_map && state->elements.empty() && heap_ && idx >= 0) {
            int32_t alen = 0;
            if (heap_->get_object_array_length(obj_id, alen) && alen >= 0 &&
                idx < alen) {
                uint32_t relem = 0;
                std::string rcls, rstr;
                bool r_is_str = false;
                if (heap_->get_object_ref_field(obj_id,
                                                "array[" + std::to_string(idx) + "]",
                                                relem, rcls, rstr, r_is_str)) {
                    if (r_is_str) return CallResult::handled_string(rstr);
                    if (relem != 0) {
                        std::string ecls;
                        if (heap_->get_object_class(relem, ecls))
                            return CallResult::handled_object(relem, ecls);
                        return CallResult::handled_object(relem,
                                                          "Ljava/lang/Object;");
                    }
                    return CallResult::handled_null();
                }
                // F-NEW-238: INT-typed array slots — the ref-field read
                // misses on them; the int read keeps typed rows honest.
                int32_t ielem = 0;
                if (heap_->get_object_int_field(
                        obj_id, "array[" + std::to_string(idx) + "]", ielem))
                    return CallResult::handled_int(ielem);
            }
        }
        if (idx >= 0 && (size_t)idx < state->elements.size()) {
        if (std::getenv("MINIANDROID_LISTADD_TRACE") != nullptr) {
            static thread_local uint64_t lgt_n = 0;
            if (lgt_n < 40) {
                ++lgt_n;
                std::cerr << "[LISTGET] map=" << obj_id << " idx=" << idx
                          << " kind="
                          << (idx < (int32_t)state->elem_kinds.size()
                                  ? (int)state->elem_kinds[idx] : -1)
                          << " caller=" << ctx.caller << std::endl;
            }
        }
            if (idx < (int32_t)state->elem_kinds.size() &&
                state->elem_kinds[idx] == 3) {
                // F-NEW-238: kind-3 int element — the value survives.
                // F-BOX-SERVE (S226): the ART face of List.get on an
                // Integer element is a BOXED object (ArrayList.get returns
                // Object = Integer.valueOf(...)). Serving the RAW int put
                // an INT32 DalvikValue into the caller's OBJECT register —
                // the following invoke-virtual (check-cast Number →
                // intValue, bouncy Color.fromList pc=16) saw a non-object
                // receiver and NPE'd (f141-null-recv). Law: mint the
                // Integer.valueOf shape (a heap box with "value") — the
                // Number-unbox law answers the reads.
                int32_t iv = idx < (int32_t)state->elem_ints.size()
                                 ? state->elem_ints[idx] : 0;
                if (heap_) {
                    uint32_t ibox = heap_->allocate("Ljava/lang/Integer;");
                    heap_->set_object_int_field(ibox, "value", iv);
                    return CallResult::handled_object(
                        ibox, "Ljava/lang/Integer;");
                }
                return CallResult::handled_int(iv);
            }
            if (idx < (int32_t)state->elem_kinds.size() &&
                state->elem_kinds[idx] == 2)
                return CallResult::handled_string(state->elem_strings[idx]);
            uint32_t elem = state->elements[idx];
            if (elem != 0) {
                return CallResult::handled_object(elem, "Ljava/lang/Object;");
            }
            // ── F-NEW-238 DIAG (bounded): a zero object-id slot inside a
            // NON-empty shadow store is a real null ELEMENT (poisoned or
            // never-written) — surface it with the store shape.
            {
                static thread_local uint64_t f238_get_null = 0;
                if (f238_get_null < 24) {
                    ++f238_get_null;
                    int32_t f238_alen = -1;
                    if (heap_) heap_->get_object_array_length(obj_id, f238_alen);
                    std::cerr << "[F-NEW-238-GET] NULL slot obj=" << obj_id
                              << " idx=" << idx
                              << " shadow_n=" << state->elements.size()
                              << " heap_len=" << f238_alen
                              << " caller=" << ctx.class_name << "."
                              << ctx.method << std::endl;
                }
            }
            return CallResult::handled_null();
        }
        // ── F-NEW-238 DIAG (bounded): out-of-range list get against a
        // NON-empty store (size/get disagreement candidate).
        if (idx >= 0 && !state->elements.empty()) {
            static thread_local uint64_t f238_get_oob = 0;
            if (f238_get_oob < 24) {
                ++f238_get_oob;
                int32_t f238_alen = -1;
                if (heap_) heap_->get_object_array_length(obj_id, f238_alen);
                std::cerr << "[F-NEW-238-GET] OOB obj=" << obj_id
                          << " idx=" << idx
                          << " shadow_n=" << state->elements.size()
                          << " heap_len=" << f238_alen
                          << " caller=" << ctx.class_name << "."
                          << ctx.method << std::endl;
            }
        }
        return CallResult::handled_null();
    }

    if (m == "size") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) {
            // EXP-071 Phase 7: Count both object and string entries.
            return CallResult::handled_int(static_cast<int32_t>(
                state->map_entries.size() + state->map_string_entries.size()));
        }
        // F-NEW-527 (CONT-34, telegram Firebase ra/a face): keySet/values/
        // entrySet VIEW boxes (keySet law ~3163) carry their elements in
        // view_elements — the pre-fix size answered 0 on a fully-populated
        // keySet view, so 'priorities.keySet().size() < enum.values().length'
        // threw IllegalStateException "Not all priorities have been
        // configured" at APP BOUNDARY. The iterator law (hasNext ~2711)
        // already counts view_elements; size/isEmpty must agree with it.
        // Count BOTH stores (the dual-store shape 782/833 already use) —
        // a view box populates exactly one of them.
        if (state->is_view) {
            return CallResult::handled_int(static_cast<int32_t>(
                state->elements.size() + state->view_elements.size()));
        }
        // ── F-NEW-237b (fairymahjong butterfly face): ENGINE-ARRAY-BACKED
        // list fallback. Lists produced by engine laws that store elements
        // as heap "array[i]" fields (Arrays.asList products — F-036 — and
        // the F-101 copy write-back) carry an EMPTY CollectionState: the
        // pre-fix size() answered 0 on a 10-row list and Kotlin first()
        // threw NoSuchElementException("List is empty.") on a valid board.
        // OpenJDK law: the list's OWN authoritative store decides — heap
        // __array_length__ when the shadow state is empty.
        if (state->elements.empty() && heap_) {
            int32_t alen = 0;
            if (heap_->get_object_array_length(obj_id, alen) && alen >= 0)
                return CallResult::handled_int(alen);
        }
        // ── F-C4-571 (W6, 4APP4): VIEW-DELEGATE SIZE LAW (size sibling —
        // see the isEmpty law for the full statement + live root). A view
        // wrapper with no own store answers from its delegate's store.
        if (state->elements.empty() && heap_) {
            int32_t f571_self_alen = -1;
            if (!heap_->get_object_array_length(obj_id, f571_self_alen)) {
                auto f571_names = heap_->get_object_field_names(obj_id);
                for (const auto& f571_fname : f571_names) {
                    uint32_t f571_d = 0;
                    if (!heap_->get_object_ref_field(obj_id, f571_fname,
                                                     f571_d) ||
                        f571_d == 0 || f571_d == obj_id)
                        continue;
                    auto* f571_dst = get_or_create(f571_d, false);
                    int32_t f571_dlen = -1;
                    bool f571_has_store =
                        (f571_dst &&
                         (!f571_dst->elements.empty() ||
                          !f571_dst->view_elements.empty()));
                    if (!f571_has_store)
                        f571_has_store =
                            heap_->get_object_array_length(f571_d, f571_dlen);
                    if (f571_has_store) {
                        int32_t f571_dn = 0;
                        if (f571_dst && !f571_dst->elements.empty())
                            f571_dn = static_cast<int32_t>(
                                f571_dst->elements.size());
                        else if (f571_dst &&
                                 !f571_dst->view_elements.empty())
                            f571_dn = static_cast<int32_t>(
                                f571_dst->view_elements.size());
                        else if (f571_dlen >= 0)
                            f571_dn = f571_dlen;
                        return CallResult::handled_int(f571_dn);
                    }
                }
            }
        }
        // F-NEW-267 (CONT-61): the touch-window size probe — what the
        // compose pointer-input filter dispatch saw.
        if (g_touch_window_active.load(std::memory_order_relaxed)) {
            int32_t sz = static_cast<int32_t>(state->elements.size());
            if (sz == 0 && heap_) {
                int32_t alen = -1;
                if (heap_->get_object_array_length(obj_id, alen))
                    sz = alen;
            }
            static thread_local uint64_t tws_n = 0;
            if (tws_n++ < 40)
                std::cerr << "[TOUCHWIN-SIZE] obj#" << obj_id << " -> " << sz
                          << " caller=" << ctx.class_name << "."
                          << ctx.method << std::endl;
        }
        return CallResult::handled_int(static_cast<int32_t>(state->elements.size()));
    }

    if (m == "isEmpty") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) {
            // EXP-071 Phase 7: Check both object and string entries.
            return CallResult::handled_bool(
                state->map_entries.empty() && state->map_string_entries.empty());
        }
        // F-NEW-527: view boxes — agree with the size law (see above).
        if (state->is_view) {
            return CallResult::handled_bool(
                state->elements.empty() && state->view_elements.empty());
        }
        // F-NEW-237b: engine-array-backed fallback (see size).
        if (state->elements.empty() && heap_) {
            int32_t alen = 0;
            if (heap_->get_object_array_length(obj_id, alen) && alen >= 0)
                return CallResult::handled_bool(alen == 0);
        }
        // ── F-C4-571 (W6, 4APP4): VIEW-DELEGATE SIZE LAW ──────────────
        // A VIEW wrapper (kotlin ReversedList/ReversedListReadOnly,
        // subList boxes, unmodifiable wrappers) carries NO store of its
        // own — its emptiness IS its delegate's. When the view's own
        // shadow state is empty AND it has no __array_length__, resolve
        // ONE reference-field hop to a delegate object that carries a
        // store (shadow elements, view_elements, or heap __array_length__)
        // and answer from THERE. OpenJDK law: a delegating collection's
        // isEmpty() == delegate.isEmpty(). Live root (Thunderbird v24,
        // Koin flatten): the includes ReversedList view answered
        // isEmpty()=true over a non-empty delegate chain → the worklist
        // enqueue no-opped → the DI graph starved (NDFE ×32).
        if (state->elements.empty() && heap_) {
            int32_t f571_self_alen = -1;
            if (!heap_->get_object_array_length(obj_id, f571_self_alen)) {
                auto f571_names = heap_->get_object_field_names(obj_id);
                for (const auto& f571_fname : f571_names) {
                    uint32_t f571_d = 0;
                    if (!heap_->get_object_ref_field(obj_id, f571_fname,
                                                     f571_d) ||
                        f571_d == 0 || f571_d == obj_id)
                        continue;
                    auto* f571_dst = get_or_create(f571_d, false);
                    int32_t f571_dlen = -1;
                    bool f571_has_store =
                        (f571_dst &&
                         (!f571_dst->elements.empty() ||
                          !f571_dst->view_elements.empty()));
                    if (!f571_has_store)
                        f571_has_store =
                            heap_->get_object_array_length(f571_d, f571_dlen);
                    if (f571_has_store) {
                        int32_t f571_dn = 0;
                        if (f571_dst && !f571_dst->elements.empty())
                            f571_dn = static_cast<int32_t>(
                                f571_dst->elements.size());
                        else if (f571_dst &&
                                 !f571_dst->view_elements.empty())
                            f571_dn = static_cast<int32_t>(
                                f571_dst->view_elements.size());
                        else if (f571_dlen >= 0)
                            f571_dn = f571_dlen;
                        return CallResult::handled_bool(f571_dn == 0);
                    }
                }
            }
        }
        return CallResult::handled_bool(state->elements.empty());
    }

    // ── F-NEW-165 (S86): java.util.Deque/LinkedList end-access family ────
    // AOSP java.util.LinkedList implements Deque: getFirst/getLast/peek*/
    // poll*/removeFirst/removeLast/offer*/push/pop/addFirst/addLast are
    // real element accessors, NOT unknown methods. Ground truth (upstream
    // source read this wave): dozingcat Dodge FrameRateManager keeps its
    // frame-timestamp history in a LinkedList<Long> — frameStarted() add()s
    // Long boxes, nanosToWaitUntilNextFrame() getLast()s them. With no
    // Deque law, getLast() fell through to null → Long.longValue unbox NPE
    // killed the game thread at APP BOUNDARY (rc=1) before a single frame
    // was drawn. Elements are heap object ids (boxed via the Long/Integer
    // valueOf law); unboxing resolves through the box "value" field law.
    // Divergence note (documented): AOSP throws NoSuchElementException on
    // getFirst/getLast/removeFirst/removeLast/pop of an EMPTY deque; the
    // engine has no shadow-side exception channel, so the empty case
    // answers null (the caller-side isEmpty guard covers honest apps).
    if (m == "getFirst" || m == "element" || m == "peek" || m == "peekFirst") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) return CallResult::not_handled();
        if (state->elements.empty()) return CallResult::handled_null();
        // LAW-D (CONT-18): kind-aware front serve.
        return lawa_serve_slot(*state, 0);
    }
    if (m == "getLast" || m == "peekLast") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) return CallResult::not_handled();
        if (state->elements.empty()) return CallResult::handled_null();
        // LAW-D (CONT-18): kind-aware back serve.
        return lawa_serve_slot(*state,
                               static_cast<int32_t>(state->elements.size()) -
                                   1);
    }
    if (m == "removeFirst" || m == "remove" || m == "pop" || m == "poll" ||
        m == "pollFirst") {
        auto* state = get_or_create(obj_id);
        {
            static const bool lc = std::getenv("MINIANDROID_LAWCEF_TRACE") != nullptr;
            if (lc && m == "remove") {
                static thread_local uint64_t n1 = 0;
                if (n1++ < 40)
                    std::cerr << "[LAWCEF-DEQUE] remove recv=" << obj_id
                              << " is_map=" << state->is_map
                              << " n_elem=" << state->elements.size()
                              << " n_mentry=" << state->map_entries.size()
                              << " n_str=" << state->map_string_entries.size()
                              << std::endl;
            }
        }
        // ── LAW-E FIX A (CONT-18): MAP FALL-THROUGH LAW ─────────────────
        // The pre-fix shape was `if (state->is_map) return not_handled();`
        // — but every other path of this block RETURNS, so the decline
        // terminated the ENTIRE CollectionShadow::dispatch. The real
        // Map.remove law (F-063 / R-NEW-287) lives BELOW this block and
        // was unreachable dead code for every remove call since the deque
        // family landed here: Map.remove silently no-op'd, stale entries
        // stayed reachable (fcol K6 remOk=false, got=@33) and
        // getOrDefault-everywhere answered the generic stub. OpenJDK law:
        // a Map receiver has NO deque faces — route it to the map laws
        // below by falling through, never by exiting the dispatch.
        if (!state->is_map) {
        if (m == "remove" && !ctx.args.empty()) {
            // ── #371 PHASE B1 fix (probe-discovered, generic): List.remove
            // has TWO AOSP overloads. With an INT argument this is
            // remove(int index) — removes the position, shifts left, and
            // RETURNS THE REMOVED ELEMENT (OpenJDK ArrayList.remove(int)):
            // the previous code treated every arg as an element reference,
            // so remove(index) silently matched nothing and returned false
            // (GateProvider probe TABLE.remove(TABLE.size()-1) kept stale
            // rows → content:// delete state change lost).
            if (ctx.args[0].kind == CallContext::Arg::Kind::INT &&
                ctx.class_name != "Ljava/util/HashSet;" &&
                ctx.class_name != "Ljava/util/LinkedHashSet;") {
                int32_t idx = ctx.args[0].int_val;
                // LAW-A (CONT-18): the shared kind-faithful 4-store
                // remove — the deque-site pre-LAW-A erase desynced the
                // parallel stores (fcol K1 g2=false divergence).
                CallResult r = lawa_remove_index(*state, idx);
                if (r.handled)
                    return r;
                // AOSP: index out of range → IndexOutOfBoundsException;
                // the shadow channel has no exception kind yet — loud bool
                // false, never a silent success.
                return CallResult::handled_bool(false);
            }
            // remove(Object) — remove first occurrence of the arg element.
            uint32_t item = ctx.arg_as_object(0, 0);
            for (auto it = state->elements.begin();
                 it != state->elements.end(); ++it) {
                if (*it == item) {
                    state->elements.erase(it);
                    return CallResult::handled_bool(true);
                }
            }
            return CallResult::handled_bool(false);
        }
        if (state->elements.empty()) return CallResult::handled_null();
        // LAW-A/D (CONT-18): kind-faithful front removal — the four
        // parallel stores move in lockstep (lawa_remove_index) and the
        // serve is kind-aware (a deque of strings pops "f", not a zero
        // object id).
        return lawa_remove_index(*state, 0);
        }  // !is_map element path (map receivers fall through above)
    }
    if (m == "removeLast" || m == "pollLast") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) return CallResult::not_handled();
        if (state->elements.empty()) return CallResult::handled_null();
        return lawa_remove_index(*state,
                                 static_cast<int32_t>(state->elements.size()) -
                                     1);
    }
    if (m == "addFirst" || m == "push" || m == "offerFirst") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) return CallResult::not_handled();
        // LAW-D (CONT-18): kind-aware 4-store front insert — the pre-fix
        // elements-only insert desynced kinds/strings/ints (fcol K4:
        // addFirst("f") poisoned slot 0 -> order "mnull").
        uint32_t item = ctx.arg_as_object(0, 0);
        uint8_t kind = 2;
        int32_t ival = 0;
        std::string sval;
        if (!ctx.args.empty())
            lawb_classify_arg(ctx.args[0], item, kind, ival, sval);
        state->elements.insert(state->elements.begin(), item);
        state->elem_kinds.insert(state->elem_kinds.begin(), kind);
        state->elem_strings.insert(state->elem_strings.begin(), sval);
        state->elem_ints.insert(state->elem_ints.begin(), ival);
        return m == "offerFirst" ? CallResult::handled_bool(true)
                                 : CallResult::handled_void();
    }
    if (m == "addLast" || m == "offer" || m == "offerLast") {
        auto* state = get_or_create(obj_id);
        if (state->is_map) return CallResult::not_handled();
        // LAW-D (CONT-18): kind-aware 4-store back append (same coherence
        // law as addFirst).
        uint32_t item = ctx.arg_as_object(0, 0);
        uint8_t kind = 2;
        int32_t ival = 0;
        std::string sval;
        if (!ctx.args.empty())
            lawb_classify_arg(ctx.args[0], item, kind, ival, sval);
        if (obj_id == 268) std::cerr << "[W268] push at line 3431 kind_avil" << std::endl;
        state->elements.push_back(item);
        state->elem_kinds.push_back(kind);
        state->elem_strings.push_back(sval);
        state->elem_ints.push_back(ival);
        return (m == "offer" || m == "offerLast")
                   ? CallResult::handled_bool(true)
                   : CallResult::handled_void();
    }

    if (m == "clear") {
        auto* state = get_or_create(obj_id);
        state->elements.clear();
        state->map_entries.clear();
        state->map_string_entries.clear();
        state->iterator_position = 0;
        return CallResult::handled_void();
    }

    if (m == "remove") {
        auto* state = get_or_create(obj_id);
        {
            static const bool lc = std::getenv("MINIANDROID_LAWCEF_TRACE") != nullptr;
            if (lc) {
                static thread_local uint64_t n2 = 0;
                if (n2++ < 40)
                    std::cerr << "[LAWCEF-REM] handler recv=" << obj_id
                              << " is_map=" << state->is_map
                              << " cls=" << ctx.class_name
                              << std::endl;
            }
        }
        // LAW-E DIAG (CONT-18, bounded): Map.remove dispatch visibility —
        // fcol K6 face: remove(Object) after put(Object) left the stale
        // value reachable via get() (got=@33). This shows whether the map
        // law is reached, with the receiver identity, derived key and
        // both stores' occupancy at the moment of dispatch.
        {
            static thread_local uint64_t lawe_rem = 0;
            if (state->is_map && lawe_rem < 40) {
                ++lawe_rem;
                std::string lawe_key = ctx.args.empty()
                                           ? std::string()
                                           : map_key_value_law(ctx, 0, heap_);
                std::cerr << "[F089-REMOVE] map=" << obj_id
                          << " cls=" << ctx.class_name
                          << " key=\"" << lawe_key << "\""
                          << " obj_entries=" << state->map_entries.size()
                          << " str_entries=" << state->map_string_entries.size()
                          << " caller=" << ctx.class_name << "." << ctx.method
                          << std::endl;
            }
        }
        // ── F-063 (R-NEW-287): java.util.Map.remove(Object key) law ────────
        // OpenJDK (java.util.Map#remove): removes the mapping for the key
        // IF PRESENT and returns the previous value (null when absent). A
        // key that is absent must NOT mutate the map. Previously this
        // handler treated the key as a LIST index (arg_as_int → -1 for
        // object keys), so Map.remove was a silent NO-OP and returned void.
        //
        // Real-APK failure chain (dooz, androidx.arch.core.internal
        // FastSafeIterableMap, R8-renamed g/a): remove(key) = super.remove
        // (linked-list unlink) + mHashMap.remove(key). With the no-op the
        // stale key stayed in mHashMap; the NEXT removeObserver for the
        // same observer found the already-unlinked entry via get() →
        // SafeIterableMap.remove decremented mSize and rewired
        // mStart/mEnd = null → LifecycleRegistry.sync() (Kotlin isSynced
        // uses eldest()!!) threw bare NPE → dooz first frame died before
        // composition. Evidence: /tmp/s18_ft2.log FIELD-TRACE (put-obj
        // Lg/b;.i obj#15 value=obj#0 after the second Lg/b;.d).
        //
        // Key derivation MUST match get/put/containsKey exactly
        // (string keys verbatim; object keys as "obj:<id>").
        if (state->is_map) {
            std::string key = map_key_value_law(ctx, 0, heap_);
            // String entries first — same precedence as get().
            auto sit = state->map_string_entries.find(key);
            if (sit != state->map_string_entries.end()) {
                std::string prev = sit->second;
                state->map_string_entries.erase(sit);
                return CallResult::handled_string(prev);
            }
            auto it = state->map_entries.find(key);
            if (it != state->map_entries.end()) {
                uint32_t prev = it->second;
                state->map_entries.erase(it);
                if (prev != 0) {
                    return CallResult::handled_object(prev,
                                                       "Ljava/lang/Object;");
                }
            }
            // Absent key: no mutation, return null (OpenJDK law). This is
            // what makes a double removeObserver() a safe no-op upstream.
            return CallResult::handled_null();
        }
        // List receiver: remove(int index) → removed element (OpenJDK
        // returns it; previously void was returned — callers that consume
        // the element got garbage). Out-of-range: no mutation.
        //
        // ── LAW-A (CONT-18): PARALLEL-STORE COHERENCE LAW ───────────────
        // OpenJDK ArrayList.remove(int) fastRemove()s the SINGLE backing
        // array. MiniAndroid's shadow models that one array as FOUR
        // parallel stores (elements/elem_kinds/elem_strings/elem_ints —
        // the R-NEW-464/F-NEW-238 fidelity laws). The pre-LAW-A code
        // erased ONLY elements: after remove(1) on [a,b,c] the kind/
        // string/int stores kept 3 rows → get(1) served the STALE
        // strings[1]="B" instead of "c" (fcol probe K1 first divergence,
        // live trace run/cont18/k1trace). Coherence law: a writer moves
        // all four stores in lockstep, a reader resolves kind-aware.
        if (ctx.args.size() >= 1) {
            int32_t idx = ctx.arg_as_int(0, -1);
            // LAW-A (CONT-18): the shared kind-faithful 4-store remove.
            CallResult r = lawa_remove_index(*state, idx);
            if (r.handled)
                return r;
        }
        return CallResult::handled_void();
    }

    if (m == "contains") {
        // GATE A G-6 (issue #370 §4): OpenJDK ArrayList.contains law —
        // element.equals(o), never reference identity. Two backing stores:
        // (a) the canonical heap "array[i]" fields (the Arrays.asList /
        //     engine-materialized lists live THERE — the shadow-private
        //     vector never saw them), (b) this shadow's own element vector
        //     (the Collection.add path). Pre-fix: identity-only compare
        //     over (b) — an asList-backed list had an EMPTY private state,
        //     so contains answered false for content-present lists (probe
        //     IO-08 "fileList has stream_io.bin=false" while the file
        //     existed; ASSET-01 nameLens disproved the trailing-NUL
        //     materialization suspicion).
        static const CallContext::Arg kNullArg{};
        const CallContext::Arg& item =
            ctx.args.empty() ? kNullArg : ctx.args[0];
        // W7 (Coder-4) F-C4-572 probe: contains() return forensics for
        // object-element sets — the Koin flatten visited-guard. Bounded,
        // env-gated, zero behavior change.
        static thread_local uint64_t f572c_n = 0;
        static thread_local const bool f572c_diag =
            std::getenv("MINIANDROID_F572_PROBE") != nullptr;
        if (f572c_diag && f572c_n < 60 &&
            item.kind == CallContext::Arg::Kind::OBJECT) {
            ++f572c_n;
            std::cerr << "[F572-CONTAINS-ENTER] recv=" << obj_id
                      << " cls=" << ctx.class_name << " item=o"
                      << item.object_id << " item_cls="
                      << (item.object_class.empty() ? std::string("?")
                                                    : item.object_class)
                      << " caller=" << ctx.class_name << "." << ctx.method
                      << std::endl;
        }
        // ── W17 (Coder-4) F-C4-629 PROBE: contains() forensics for the
        // CB NavHost death — getArgumentsNames().contains(name) answered
        // FALSE for a list whose toString printed the element. Captures:
        // the item kind + value, the backing-store census (array fields
        // vs shadow elems + their kinds), and the final answer. Env-gated
        // MINIANDROID_F624_PROBE=1, bounded 40, zero behavior change.
        static thread_local uint64_t f624p_n = 0;
        static thread_local const bool f624p_diag =
            std::getenv("MINIANDROID_F624_PROBE") != nullptr;
        bool f624p_logged = false;
        if (f624p_diag && f624p_n < 40 &&
            item.kind == CallContext::Arg::Kind::STRING) {
            ++f624p_n;
            f624p_logged = true;
            int32_t f624p_alen = -1;
            heap_->get_object_array_length(obj_id, f624p_alen);
            auto* f624p_st = get_or_create(obj_id);
            size_t f624p_n2 = 0, f624p_n1 = 0, f624p_n3 = 0, f624p_n4 = 0,
                   f624p_n0 = 0;
            if (f624p_st && !f624p_st->is_map) {
                for (uint8_t k : f624p_st->elem_kinds) {
                    if (k == 2) ++f624p_n2;
                    else if (k == 1) ++f624p_n1;
                    else if (k == 3) ++f624p_n3;
                    else if (k == 4) ++f624p_n4;
                    else ++f624p_n0;
                }
            }
            std::string f624p_kinds;
            if (f624p_st && !f624p_st->is_map &&
                f624p_st->elem_kinds.size() <= 8) {
                for (uint8_t k : f624p_st->elem_kinds)
                    f624p_kinds += std::to_string((int)k);
            }
            std::cerr << "[F624-PROBE] contains recv=" << obj_id
                      << " cls=" << ctx.class_name << " item=\""
                      << item.string_val.substr(0, 32) << "\" array_len="
                      << f624p_alen << " shadow_n="
                      << (f624p_st && !f624p_st->is_map
                              ? f624p_st->elements.size()
                              : 0)
                      << " (k1=" << f624p_n1 << " k2=" << f624p_n2
                      << " k3=" << f624p_n3 << " k4=" << f624p_n4
                      << " k0=" << f624p_n0 << ") kinds=" << f624p_kinds
                      << " caller=" << ctx.class_name << "." << ctx.method
                      << std::endl;
        }
        // ── F-C4-629 (W17, Coder-4): DUAL-STORE COHERENCE — the shadow
        // store answers FIRST when it has elements. ROOT (live, ConnectBot
        // 1.11.1 on main@9bc2a115): NavDestinationBuilder.build →
        // missingRequiredArguments filters the destination arguments map,
        // then calls the lambda `!deepLink.getArgumentsNames().contains(
        // name)`; getArgumentsNames is a CollectionsKt.plus product whose
        // add()s land in the SHADOW store (kind-2 string "hostId") while
        // the list ALSO carries engine-materialized array fields
        // (array_len=1, the F-101 write-back family). The OLD order ran
        // the heap-array branch first: get_object_array_string_element
        // only reads STRING_REF array[i] slots — this list's array[0] held
        // a non-string form, the element was SKIPPED, and contains
        // answered false while toString printed "[hostId]" → the IAE
        // "Cannot set route ... missing: [hostId]" → the whole NavHost
        // composition died. Law: same precedence the F-C4-602 single-truth
        // render already uses — shadow store (when non-empty) is the
        // answer; the heap-array branch stays authoritative for the
        // asList/F-101 products whose shadow state is EMPTY.
        auto* state = get_or_create(obj_id);
        const bool f629_shadow_has =
            state && !state->is_map && !state->elements.empty();
        if (!f629_shadow_has && heap_) {
            int32_t n = 0;
            if (heap_->get_object_array_length(obj_id, n) && n > 0) {
                bool found = false;
                for (int32_t i = 0; i < n && !found; ++i) {
                    if (item.kind == CallContext::Arg::Kind::STRING) {
                        std::string s;
                        if (heap_->get_object_array_string_element(
                                obj_id, static_cast<size_t>(i), s) &&
                            s == item.string_val)
                            found = true;
                    } else if (item.kind == CallContext::Arg::Kind::OBJECT) {
                        uint32_t e = 0;
                        if (item.object_id != 0 &&
                            heap_->get_object_array_ref_element(
                                obj_id, static_cast<size_t>(i), e) &&
                            e == item.object_id)
                            found = true;
                    }
                }
                // Array-backed list: the heap fields are authoritative —
                // answer from them, never from the (empty) private vector.
                if (f572c_diag && f572c_n <= 60 &&
                    item.kind == CallContext::Arg::Kind::OBJECT)
                    std::cerr << "[F572-CONTAINS-RET] path=array recv="
                              << obj_id << " item=o" << item.object_id
                              << " found=" << (found ? 1 : 0) << std::endl;
                if (f572c_diag && f572c_n <= 60 &&
                    item.kind == CallContext::Arg::Kind::OBJECT)
                    std::cerr << "[F572-CONTAINS-RET] path=array recv="
                              << obj_id << " item=o" << item.object_id
                              << " found=" << (found ? 1 : 0) << std::endl;
                return CallResult::handled_bool(found);
            }
        }
        // F-NEW-236d: distinct heap object ids must consult the element's
        // own app-defined equals(Object) law (OpenJDK contains contract),
        // not bare identity. Resolver identity: engine-installed; absent
        // (no engine attach) → G-6's original identity scope.
        const auto& app_eq = CollectionShadow::app_equals_slot();
        for (size_t ei = 0; ei < state->elements.size(); ++ei) {
            uint32_t e = state->elements[ei];
            // ── LAW-A (CONT-18): kind-aware slot resolution — kind-2/3
            // elements carry their value in the PARALLEL stores
            // (elem_strings/elem_ints) with elements[ei]==0 by design
            // (R-NEW-464/F-NEW-238). The pre-LAW-A loop compared only the
            // heap object id, so contains("c") on a List<String> answered
            // FALSE for content-present lists (fcol K1 divergence).
            // OpenJDK contains = o.equals(elementData[ei]) regardless of
            // which store holds the element's value.
            if (item.kind == CallContext::Arg::Kind::STRING &&
                ei < state->elem_kinds.size() &&
                state->elem_kinds[ei] == 2 &&
                ei < state->elem_strings.size() &&
                state->elem_strings[ei] == item.string_val)
                return CallResult::handled_bool(true);
            if ((item.kind == CallContext::Arg::Kind::INT ||
                 item.kind == CallContext::Arg::Kind::BOOL ||
                 item.kind == CallContext::Arg::Kind::LONG) &&
                ei < state->elem_kinds.size() &&
                state->elem_kinds[ei] == 3 &&
                ei < state->elem_ints.size()) {
                int32_t want =
                    item.kind == CallContext::Arg::Kind::INT
                        ? item.int_val
                        : (item.kind == CallContext::Arg::Kind::BOOL
                               ? (item.bool_val ? 1 : 0)
                               : static_cast<int32_t>(item.long_val));
                if (state->elem_ints[ei] == want)
                    return CallResult::handled_bool(true);
            }
            if (item.kind == CallContext::Arg::Kind::OBJECT &&
                item.object_id != 0 && e == item.object_id) {
                if (f572c_diag && f572c_n <= 60)
                    std::cerr << "[F572-CONTAINS-RET] path=ident recv="
                              << obj_id << " item=o" << item.object_id
                              << " TRUE" << std::endl;
                return CallResult::handled_bool(true);
            }
            // F-NEW-271: contains(null) matches ONLY kind-4 null elements
            // (OpenJDK indexOf(o): o==null ? e==null : o.equals(e)) — the
            // identity check below would otherwise match every kind-2/3
            // slot (their stored id is 0 too).
            if (item.kind == CallContext::Arg::Kind::NULL_REF &&
                ei < state->elem_kinds.size() &&
                state->elem_kinds[ei] == 4)
                return CallResult::handled_bool(true);
            if (item.kind == CallContext::Arg::Kind::NULL_REF &&
                !(ei < state->elem_kinds.size() &&
                  state->elem_kinds[ei] == 4))
                continue;
            if (item.kind == CallContext::Arg::Kind::OBJECT &&
                item.object_id != 0 && e != 0 && e != item.object_id &&
                app_eq && app_eq(e, item.object_id))
                return CallResult::handled_bool(true);
            if (item.kind == CallContext::Arg::Kind::STRING && heap_ &&
                e != 0) {
                // AOSP: o.equals(element) — string content equality for
                // string-heap elements, identity otherwise.
                // F-C4-629: the heap-string content convention is the
                // THREE-field fallback (sb_value / value /
                // __string_value__) — a single-field read missed elements
                // whose String object carried another field name.
                std::string es;
                if ((heap_->get_object_string_field(e, "__string_value__",
                                                     es) ||
                     heap_->get_object_string_field(e, "value", es) ||
                     heap_->get_object_string_field(e, "sb_value", es)) &&
                    es == item.string_val)
                    return CallResult::handled_bool(true);
            }
            // ── F-C4-629 arm B: the ITEM is a String OBJECT and the
            // element is an inline kind-2 string — OpenJDK
            // String.equals(String) is CONTENT equality.
            if (item.kind == CallContext::Arg::Kind::OBJECT &&
                item.object_id != 0 && heap_ &&
                ei < state->elem_kinds.size() &&
                state->elem_kinds[ei] == 2 &&
                ei < state->elem_strings.size()) {
                std::string item_cls629;
                const bool cls_known629 =
                    heap_->get_object_class(item.object_id, item_cls629);
                if (!cls_known629 ||
                    item_cls629 == "Ljava/lang/String;") {
                    std::string is629;
                    if ((heap_->get_object_string_field(
                             item.object_id, "__string_value__", is629) ||
                         heap_->get_object_string_field(
                             item.object_id, "value", is629) ||
                         heap_->get_object_string_field(
                             item.object_id, "sb_value", is629)) &&
                        is629 == state->elem_strings[ei])
                        return CallResult::handled_bool(true);
                }
            }
            // ── F-C4-629 arm C: BOTH sides are String objects with
            // different heap oids — content equality (String.equals).
            if (item.kind == CallContext::Arg::Kind::OBJECT &&
                item.object_id != 0 && e != 0 && e != item.object_id &&
                heap_) {
                std::string item_cls629, el_cls629;
                const bool item_is_str629 =
                    heap_->get_object_class(item.object_id, item_cls629) &&
                    item_cls629 == "Ljava/lang/String;";
                const bool el_is_str629 =
                    heap_->get_object_class(e, el_cls629) &&
                    el_cls629 == "Ljava/lang/String;";
                if (item_is_str629 && el_is_str629) {
                    std::string is629, es629;
                    if ((heap_->get_object_string_field(
                             item.object_id, "__string_value__", is629) ||
                         heap_->get_object_string_field(
                             item.object_id, "value", is629) ||
                         heap_->get_object_string_field(
                             item.object_id, "sb_value", is629)) &&
                        (heap_->get_object_string_field(
                             e, "__string_value__", es629) ||
                         heap_->get_object_string_field(e, "value", es629) ||
                         heap_->get_object_string_field(
                             e, "sb_value", es629)) &&
                        is629 == es629)
                        return CallResult::handled_bool(true);
                }
            }
        }
        if (f624p_diag && f624p_logged) {
            std::cerr << "[F624-PROBE] contains ANSWER=false recv=" << obj_id
                      << " (shadow path, no match)" << std::endl;
        }
        if (f572c_diag && f572c_n <= 60 &&
            item.kind == CallContext::Arg::Kind::OBJECT)
            std::cerr << "[F572-CONTAINS-RET] path=final-false recv="
                      << obj_id << " item=o" << item.object_id << std::endl;
        return CallResult::handled_bool(false);
    }

    // ── LAW-A (CONT-18): indexOf/lastIndexOf REAL HANDLER ────────────────
    // OpenJDK ArrayList.indexOf(Object o)/lastIndexOf(Object o):
    //   first/last index i with o.equals(elementData[i]); -1 when absent.
    // The shadow channel previously had NO handler for either — the
    // generic-stub answer served a divergence (fcol probe K1:
    // indexOf("B") on a 3-element list failed the row). Reader side of
    // the PARALLEL-STORE COHERENCE LAW: kind-aware scan — kind-2 slots
    // compare string content, kind-3 slots compare int values, kind-1
    // slots compare object ids (plus the F-NEW-236d app-equals resolver
    // when installed). NULL_REF arg matches kind-0/zero slots (null
    // elements). Layering identical to contains/get: the heap "array[i]"
    // store is consulted when the shadow store is empty (Arrays.asList /
    // F-101 engine products).
    if (m == "indexOf" || m == "lastIndexOf") {
        auto* state = get_or_create(obj_id);
        if (!state->is_map && !ctx.args.empty()) {
            const CallContext::Arg& a0 = ctx.args[0];
            const bool from_back = (m == "lastIndexOf");
            int32_t n = static_cast<int32_t>(state->elements.size());
            auto match_at = [&](int32_t i) -> bool {
                uint8_t k = i < static_cast<int32_t>(state->elem_kinds.size())
                                ? state->elem_kinds[i]
                                : (state->elements[i] != 0 ? uint8_t{1}
                                                           : uint8_t{0});
                switch (a0.kind) {
                case CallContext::Arg::Kind::STRING:
                    if (k == 2 &&
                        i < static_cast<int32_t>(state->elem_strings.size()) &&
                        state->elem_strings[i] == a0.string_val)
                        return true;
                    if (k == 1 && state->elements[i] != 0 && heap_) {
                        std::string es;
                        if (heap_->get_object_string_field(
                                state->elements[i], "__string_value__", es) &&
                            es == a0.string_val)
                            return true;
                    }
                    return false;
                case CallContext::Arg::Kind::INT:
                case CallContext::Arg::Kind::BOOL:
                case CallContext::Arg::Kind::LONG: {
                    if (k != 3)
                        return false;
                    int32_t want =
                        a0.kind == CallContext::Arg::Kind::INT
                            ? a0.int_val
                            : (a0.kind == CallContext::Arg::Kind::BOOL
                                   ? (a0.bool_val ? 1 : 0)
                                   : static_cast<int32_t>(a0.long_val));
                    return i < static_cast<int32_t>(state->elem_ints.size()) &&
                           state->elem_ints[i] == want;
                }
                case CallContext::Arg::Kind::OBJECT: {
                    if (a0.object_id == 0)
                        return false;
                    if (state->elements[i] == a0.object_id)
                        return true;
                    const auto& app_eq = CollectionShadow::app_equals_slot();
                    return k == 1 && state->elements[i] != 0 && app_eq &&
                           app_eq(state->elements[i], a0.object_id);
                }
                case CallContext::Arg::Kind::NULL_REF:
                    return k != 1 && state->elements[i] == 0;
                default:
                    return false;
                }
            };
            for (int32_t step = 0; step < n; ++step) {
                int32_t i = from_back ? (n - 1 - step) : step;
                if (match_at(i)) return CallResult::handled_int(i);
            }
            // Heap array-backed fallback (engine-materialized lists).
            if (n == 0 && heap_) {
                int32_t alen = 0;
                if (heap_->get_object_array_length(obj_id, alen) && alen >= 0) {
                    for (int32_t step = 0; step < alen; ++step) {
                        int32_t i = from_back ? (alen - 1 - step) : step;
                        if (a0.kind == CallContext::Arg::Kind::STRING) {
                            std::string s;
                            if (heap_->get_object_array_string_element(
                                    obj_id, static_cast<size_t>(i), s) &&
                                s == a0.string_val)
                                return CallResult::handled_int(i);
                        } else if (a0.kind == CallContext::Arg::Kind::OBJECT &&
                                   a0.object_id != 0) {
                            uint32_t e = 0;
                            if (heap_->get_object_array_ref_element(
                                    obj_id, static_cast<size_t>(i), e) &&
                                e == a0.object_id)
                                return CallResult::handled_int(i);
                        }
                    }
                }
            }
            return CallResult::handled_int(-1);
        }
    }

    if (m == "iterator") {
        auto* state = get_or_create(obj_id);
        {
            static thread_local uint64_t f237_i = 0;
            static thread_local const bool f237_diag = std::getenv("MINIANDROID_F235_DIAG") != nullptr;
            if (f237_diag && f237_i++ < 40)
                std::cerr << "[F237-ITER] obj=" << obj_id
                          << " class=" << ctx.class_name
                          << std::endl;
        }
        state->iterator_position = 0;
        // ── F-NEW-237 (fairymahjong F-235 face): REAL PER-ITERATOR
        // CURSOR LAW (OpenJDK ArrayList.Itr / AbstractList.Itr: every
        // iterator() call returns a FRESH iterator with its OWN cursor).
        // The old self-as-iterator law returned the RECEIVER object, so
        // every iteration of one collection shared ONE iterator_position:
        // interleaved iteration — the universal Kotlin pair/combination
        // pattern `for (tile in tiles) for (other in tiles.take(i))` —
        // made the inner take() copy-loop and the outer for-each consume
        // each other's cursor → duplicated candidates → the game's own
        // overlap validator threw IAE "Tiles overlap within one layer"
        // on a valid board (after the F-NEW-236 a/b/c fixes).
        // The box carries __iterator_parent__ (source identity) + its
        // own __iterator_pos__; hasNext/next read THIS box. Self-iterator
        // remains only as the no-heap legacy fallback.
        if (heap_) {
            uint32_t it_id = heap_->allocate("Ljava/util/Iterator;");
            heap_->set_object_ref_field(it_id, "__iterator_parent__",
                                        obj_id, ctx.class_name, "", false);
            heap_->set_object_int_field(it_id, "__iterator_pos__", 0);
            {
                static thread_local uint64_t f237_n = 0;
                static thread_local const bool f237_diag = std::getenv("MINIANDROID_F235_DIAG") != nullptr;
                if (f237_diag && f237_n++ < 60)
                    std::cerr << "[F237-NEW] box=" << it_id
                              << " parent=" << obj_id
                              << " caller=" << ctx.class_name
                              << std::endl;
            }
            return CallResult::handled_object(it_id, "Ljava/util/Iterator;");
        }
        return CallResult::handled_object(obj_id, ctx.class_name);
    }

    // ── S186f (stuck-battery #126 foehnix.widget + #132 aoc_normal):
    // ArrayDeque.descendingIterator law — OpenJDK ArrayDeque.descending
    // Iterator() walks LAST-ADDED-FIRST (the Deque contract). androidx
    // OnBackPressedDispatcher.hasEnabledCallbacks() is compiled against it;
    // with no arm the shadow declined → null iterator → "Iterator.hasNext
    // on null object reference" NPE → addCallback → FragmentManager
    // .attachController → updateBackInvokedCallbackState → onCreate death
    // (foehnix live chain: [SYNTH-EXC] at hasEnabledCallbacks pc=6, 10
    // uncaught). Law: mint a fresh iterator box over a REVERSED snapshot
    // parent — the exact box contract hasNext/next already implement
    // (F-NEW-237 per-iterator cursor), reverse order = the Deque descending
    // contract. Single-threaded init-path equivalence documented (same
    // style as the R-NEW-391 canonical ≡ absolute equivalence): no
    // concurrent mutation between the snapshot and the walk.
    // W14 env-gate (probe scaffolding): MINIANDROID_S186F_DEQUE=0 restores
    // the pre-S186f decline byte-for-byte — the sunpiano b/m;.<init>
    // bisect eliminated the S186h laws, leaving this law as the carrier.
    if (m == "descendingIterator" && heap_ &&
        !(std::getenv("MINIANDROID_S186F_DEQUE") != nullptr &&
          std::getenv("MINIANDROID_S186F_DEQUE")[0] == '0' &&
          std::getenv("MINIANDROID_S186F_DEQUE")[1] == '\0')) {
        auto* src_state = get_or_create(obj_id);
        uint32_t desc_parent = heap_->allocate("Ljava/util/ArrayDeque;");
        auto* desc_state = get_or_create(desc_parent);
        desc_state->elements.assign(src_state->elements.rbegin(),
                                    src_state->elements.rend());
        desc_state->elem_kinds.assign(src_state->elem_kinds.rbegin(),
                                      src_state->elem_kinds.rend());
        desc_state->elem_strings.assign(src_state->elem_strings.rbegin(),
                                        src_state->elem_strings.rend());
        desc_state->elem_ints.assign(src_state->elem_ints.rbegin(),
                                     src_state->elem_ints.rend());
        uint32_t it_id = heap_->allocate("Ljava/util/Iterator;");
        heap_->set_object_ref_field(it_id, "__iterator_parent__", desc_parent,
                                    "Ljava/util/ArrayDeque;", "", false);
        heap_->set_object_int_field(it_id, "__iterator_pos__", 0);
        return CallResult::handled_object(it_id, "Ljava/util/Iterator;");
    }

    // ── W8 (F-NEW-510): the EXP-093 Bundle.keySet/ContentValues keySet
    // materialization shape — the engine answers keySet with an
    // "Ljava/util/ArrayList;" WRAPPER whose backing array hangs off the
    // "array" field; the wrapper itself carries NO __array_length__.
    // Resolve one wrapper hop so the array-backed fallback below sees the
    // real length/elements. Shared-primitive evidence (W8 survivalmanual):
    // androidx.startup AppInitializer iterating metadata.keySet() saw
    // hasNext=false over a 4-entry metaData Bundle → ZERO initializers
    // discovered → Kotpref "has not been initialized" ISE ×34 uncaught.
    // Scope law: the hop fires ONLY when the parent lacks
    // __array_length__ but carries a REF "array" field — every other
    // parent shape is untouched.
    auto f510_resolve_wrapper = [&](uint32_t& parent_var) {
        if (heap_) {
            int32_t f510_len = 0;
            if (!heap_->get_object_int_field(parent_var, "__array_length__",
                                             f510_len)) {
                uint32_t f510_back = 0;
                if (heap_->get_object_ref_field(parent_var, "array",
                                                f510_back) &&
                    f510_back != 0)
                    parent_var = f510_back;
            }
        }
    };
    if (m == "hasNext") {
        // F-NEW-237: the receiver is either (a) a fresh iterator box
        // carrying __iterator_parent__ — cursor lives on the box, elements
        // live on the parent state — or (b) a legacy self-as-iterator
        // collection (no-heap fallback + engine-side Itr products).
        uint32_t parent_id = obj_id;
        bool is_box = false;
        uint32_t box_parent = 0;
        if (heap_ &&
            heap_->get_object_ref_field(obj_id, "__iterator_parent__",
                                        box_parent) &&
            box_parent != 0) {
            parent_id = box_parent;
            is_box = true;
        }
        // ── F-NEW-897 probe (the routing half of the one-run receipt,
        // env-gated MINIANDROID_F897_DIAG): proves the CollectionShadow
        // hasNext arm WAS reached for the box and names the resolved
        // parent + its live element count (the #408 brick-field
        // diagnosis needed exactly this: mint shape + arrival).
        {
            static thread_local const bool f897s_diag =
                std::getenv("MINIANDROID_F897_DIAG") != nullptr;
            if (f897s_diag) {
                static thread_local uint64_t f897s_n = 0;
                if (f897s_n++ < 240) {
                    auto* f897s_st = get_or_create(parent_id);
                    std::cerr << "[F897-SHADOW-HASNEXT] recv=o" << obj_id
                              << " cls=" << ctx.class_name
                              << " is_box=" << (is_box ? 1 : 0)
                              << " parent=o" << parent_id
                              << " shadow_elems="
                              << f897s_st->elements.size()
                              << " is_view="
                              << (f897s_st->is_view ? 1 : 0)
                              << " view_elems="
                              << f897s_st->view_elements.size()
                              << std::endl;
                }
            }
        }
        f510_resolve_wrapper(parent_id);
        // ── CONT-69 (F-NEW-369 root): SUBLIST-WINDOW resolution ─────────
        // The iterator's parent may be a subList VIEW box (the CONT-69
        // view-iterator mint binds __iterator_parent__ to the view). The
        // window [slo, sto) on the ROOT parent state is the iteration
        // domain; the box cursor counts INSIDE the window (AOSP
        // SubList.iterator cursor law).
        int32_t view_off = 0, view_to = -1;
        {
            int32_t slp = 0;
            if (heap_ &&
                heap_->get_object_int_field(parent_id, "__sublist_parent__",
                                            slp) &&
                slp != 0) {
                int32_t slo = 0, sto = -1;
                heap_->get_object_int_field(parent_id, "__sublist_off__",
                                            slo);
                heap_->get_object_int_field(parent_id, "__sublist_to__",
                                            sto);
                auto* root_state = get_or_create(static_cast<uint32_t>(slp));
                if (sto < 0 ||
                    sto > static_cast<int32_t>(root_state->elements.size()))
                    sto = static_cast<int32_t>(root_state->elements.size());
                parent_id = static_cast<uint32_t>(slp);
                view_off = slo;
                view_to = sto;
            }
        }
        auto* state = get_or_create(parent_id);
        int32_t pos = 0;
        if (is_box) {
            heap_->get_object_int_field(obj_id, "__iterator_pos__", pos);
        } else {
            pos = static_cast<int32_t>(state->iterator_position);
        }
        if (view_to >= 0)
            return CallResult::handled_bool(pos < (view_to - view_off));
        // F-NEW-237 array-backed parent fallback: the parent may be an
        // ENGINE-modeled array list (array[i] + __array_length__ fields,
        // F-101 copy products) with an EMPTY shadow state. Read the heap
        // length instead of answering false.
        if (!state->is_view && state->elements.empty() && heap_) {
            int32_t alen = 0;
            if (heap_->get_object_array_length(parent_id, alen) && alen >= 0)
                return CallResult::handled_bool(pos < alen);
            // ── F-NEW-537p (#619): the S24 slot-store bound. A W4-copy
            // list carries ONLY __al_n__ + __al_i<k>__ (no mirror, no
            // shadow entries) — without this layer hasNext answers false
            // for a non-empty list and the forward walk drops its data.
            int32_t aln537p = 0;
            if (heap_->get_object_int_field(parent_id, "__al_n__",
                                            aln537p) &&
                aln537p >= 0)
                return CallResult::handled_bool(pos < aln537p);
        }
        if (state->is_view) {
            return CallResult::handled_bool(pos <
                                            static_cast<int32_t>(state->view_elements.size()));
        }
        return CallResult::handled_bool(pos <
                                        static_cast<int32_t>(state->elements.size()));
    }

    if (m == "next") {
        uint32_t parent_id = obj_id;
        bool is_box = false;
        uint32_t box_parent = 0;
        if (heap_ &&
            heap_->get_object_ref_field(obj_id, "__iterator_parent__",
                                        box_parent) &&
            box_parent != 0) {
            parent_id = box_parent;
            is_box = true;
        }
        f510_resolve_wrapper(parent_id);
        // ── CONT-69 (F-NEW-369 root): SUBLIST-WINDOW resolution ─────────
        // Same window law as hasNext(): the parent may be a subList view
        // box; the served slot is view_off + cursor and the window end
        // bounds the iteration (AOSP SubList.Itr).
        int32_t view_off = 0, view_to = -1;
        {
            int32_t slp = 0;
            if (heap_ &&
                heap_->get_object_int_field(parent_id, "__sublist_parent__",
                                            slp) &&
                slp != 0) {
                int32_t slo = 0, sto = -1;
                heap_->get_object_int_field(parent_id, "__sublist_off__",
                                            slo);
                heap_->get_object_int_field(parent_id, "__sublist_to__",
                                            sto);
                auto* root_state = get_or_create(static_cast<uint32_t>(slp));
                if (sto < 0 ||
                    sto > static_cast<int32_t>(root_state->elements.size()))
                    sto = static_cast<int32_t>(root_state->elements.size());
                parent_id = static_cast<uint32_t>(slp);
                view_off = slo;
                view_to = sto;
            }
        }
        auto* state = get_or_create(parent_id);
        int32_t pos = 0;
        if (is_box) {
            heap_->get_object_int_field(obj_id, "__iterator_pos__", pos);
        } else {
            pos = static_cast<int32_t>(state->iterator_position);
        }
        if (view_to >= 0) {
            // AOSP NoSuchElementException law: next() past the window end
            // throws (the pre-fix law answered handled_null and every
            // defensive while(it.hasNext()) misuse silently read nulls —
            // llk probe P6).
            if (pos >= (view_to - view_off))
                return CallResult::handled_exception(
                    "Ljava/util/NoSuchElementException;",
                    "subList iterator exhausted (pos=" + std::to_string(pos) +
                        ")");
            if (is_box)
                heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                            pos + 1);
            else
                state->iterator_position = pos + 1;
            return lawa_serve_slot(*state, view_off + pos);
        }
        // LAW-B (CONT-18): lastReturned tracking — a next() that SERVES
        // (any layer) returns element[pos]; every successful serve below
        // advances the cursor, so recording pos here is exact for all
        // serve paths and stale-safe for the null-at-end paths (their
        // LAW-B remove() then hits the size bound -> ISE, JDK-honest).
        if (is_box)
            heap_->set_object_int_field(obj_id, "__iterator_last_ret__", pos);
        if (state->is_view) {
            if (pos < static_cast<int32_t>(state->view_elements.size())) {
                const auto& el = state->view_elements[pos];
                if (is_box)
                    heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                pos + 1);
                else
                    state->iterator_position++;
                if (el.kind == 2) return CallResult::handled_string(el.string_val);
                if (el.kind == 3) return CallResult::handled_int(el.int_val);
                if (el.kind == 1 && el.object_id != 0)
                    return CallResult::handled_object(el.object_id,
                                                      "Ljava/lang/Object;");
                return CallResult::handled_null();
            }
            return CallResult::handled_null();
        }
        // ── F-NEW-537p (#619): the S24 SLOT-STORE serve layer ─────────────
        // A list materialized by the W4 copy-ctor keeps its elements ONLY
        // in the S24 slot store (__al_n__ + __al_i<k>__ heap fields — the
        // store the S24 add/remove/clear/get/size/iterator laws own); it
        // carries NO F-036 array mirror and NO CollectionShadow entries.
        // The pre-law cascade (shadow → array mirror) served null for
        // such lists. The slot layer is the S24-authoritative read: it
        // fires ONLY when the shadow state is empty, so every list the
        // old cascade served correctly is untouched.
        {
            int32_t aln537p = -1;
            if (state->elements.empty() && heap_ &&
                heap_->get_object_int_field(parent_id, "__al_n__",
                                            aln537p) &&
                aln537p > pos && pos >= 0) {
                CallContext::Arg slot537p{};
                if (heap_->get_value_field(
                        parent_id,
                        "__al_i" + std::to_string(pos) + "__", slot537p)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id,
                                                    "__iterator_pos__",
                                                    pos + 1);
                    else
                        state->iterator_position = pos + 1;
                    static thread_local uint64_t n537p = 0;
                    if (n537p++ < 16)
                        std::cerr << "[F537p-SLOT] next parent=" << parent_id
                                  << " pos=" << pos << " al_n=" << aln537p
                                  << std::endl;
                    if (slot537p.kind == CallContext::Arg::Kind::STRING)
                        return CallResult::handled_string(
                            slot537p.string_val);
                    if (slot537p.kind == CallContext::Arg::Kind::INT)
                        return CallResult::handled_int(slot537p.int_val);
                    if (slot537p.kind == CallContext::Arg::Kind::OBJECT &&
                        slot537p.object_id != 0) {
                        std::string cls537p;
                        if (heap_->get_object_class(slot537p.object_id,
                                                    cls537p))
                            return CallResult::handled_object(
                                slot537p.object_id, cls537p);
                        return CallResult::handled_object(
                            slot537p.object_id, "Ljava/lang/Object;");
                    }
                    return CallResult::handled_null();
                }
            }
        }
        // F-NEW-237 array-backed parent fallback (see hasNext): serve the
        // element from the parent's array[i] store when the shadow state
        // is empty but the heap fields are present. The F-235 wave note:
        // the store is TYPED — Arrays.asList products hold STRING-typed
        // slots (DalvikValue::make_string), reference lists hold
        // OBJECT-typed slots; a ref-only read answered null for every
        // string row (the butterfly layer-list NPE face: String.length on
        // a null element inside a non-empty row list).
        {
            int32_t alen = 0;
            if (state->elements.empty() && heap_ &&
                heap_->get_object_array_length(parent_id, alen) && alen >= 0 &&
                pos < alen) {
                std::string selem;
                if (heap_->get_object_array_string_element(
                        parent_id, static_cast<size_t>(pos), selem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                    pos + 1);
                    else
                        state->iterator_position = pos + 1;
                    return CallResult::handled_string(selem);
                }
                // F-NEW-238: INT-typed array slots (Integer elements) — the
                // ref/string reads miss on them; the int field read keeps
                // the iterator honest for typed rows.
                int32_t ielem = 0;
                if (heap_->get_object_int_field(
                        parent_id,
                        "array[" + std::to_string(pos) + "]", ielem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                    pos + 1);
                    else
                        state->iterator_position = pos + 1;
                    return CallResult::handled_int(ielem);
                }
                uint32_t relem = 0;
                if (std::getenv("MINIANDROID_F244_DIAG") != nullptr) {
                    static thread_local uint64_t f244_nx = 0;
                    if (parent_id > 400 && f244_nx++ < 200)
                        std::cerr << "[F244-NEXT] parent=" << parent_id
                                  << " pos=" << pos
                                  << " str=" << (heap_->get_object_array_string_element(parent_id, static_cast<size_t>(pos), selem) ? 1 : 0)
                                  << std::endl;
                }
                if (heap_->get_object_array_ref_element(parent_id,
                                                        static_cast<size_t>(pos),
                                                        relem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                    pos + 1);
                    else
                        state->iterator_position = pos + 1;
                    if (relem != 0) {
                        std::string relem_cls;
                        if (heap_->get_object_class(relem, relem_cls))
                            return CallResult::handled_object(relem, relem_cls);
                        return CallResult::handled_object(relem,
                                                          "Ljava/lang/Object;");
                    }
                    return CallResult::handled_null();
                }
            }
        }
        if (pos < static_cast<int32_t>(state->elements.size())) {
            uint32_t elem = state->elements[pos];
            if (is_box) {
                heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                            pos + 1);
            } else {
                state->iterator_position = pos + 1;
            }
            // F-NEW-271: kind-4 null elements serve typed null.
            if (pos < static_cast<int32_t>(state->elem_kinds.size()) &&
                state->elem_kinds[pos] == 4) {
                return CallResult::handled_null();
            }
            // R-NEW-464 closeout: kind-2 string elements serve their value.
            if (pos < static_cast<int32_t>(state->elem_kinds.size()) &&
                state->elem_kinds[pos] == 2) {
                std::string sv =
                    pos < static_cast<int32_t>(state->elem_strings.size())
                        ? state->elem_strings[pos]
                        : std::string();
                return CallResult::handled_string(sv);
            }
            // F-NEW-238: kind-3 int elements serve their value.
            if (pos < static_cast<int32_t>(state->elem_kinds.size()) &&
                state->elem_kinds[pos] == 3) {
                int32_t iv =
                    pos < static_cast<int32_t>(state->elem_ints.size())
                        ? state->elem_ints[pos]
                        : 0;
                return CallResult::handled_int(iv);
            }
            if (elem != 0) {
                // [R342-COWSET] return the element's REAL runtime class —
                // "Ljava/lang/Object;" breaks invoke-interface/vtable
                // dispatch on the returned object (lifecycle observer
                // dispatch, dooz23 Hilt injection chain).
                std::string elem_cls;
                if (heap_ && heap_->get_object_class(elem, elem_cls)) {
                    return CallResult::handled_object(elem, elem_cls);
                }
                return CallResult::handled_object(elem, "Ljava/lang/Object;");
            }
            return CallResult::handled_null();
        }
        // ── CONT-69: AOSP NoSuchElementException law (llk probe P6) ──────
        // OpenJDK ArrayList.Itr.next(): `checkForComodification();
        // int i = cursor; if (i >= size) throw new NoSuchElementException();
        // ...` — next() past the end THROWS. The pre-fix law answered
        // handled_null, so a defensive next() misused beyond hasNext()
        // silently read nulls instead of failing the JDK-honest way.
        return CallResult::handled_exception(
            "Ljava/util/NoSuchElementException;",
            "iterator exhausted (pos=" + std::to_string(pos) + ")");
    }

    // ── F-NEW-255 (CONT-7 W3): GENERIC LISTITERATOR LAW — OpenJDK
    // AbstractList.ListItr semantics on the shadow channel, box-compatible
    // with the F-NEW-237 iterator law (same __iterator_parent__ +
    // __iterator_pos__ fields, so hasNext/next interoperate on the SAME
    // box). Live face (dooz v23): List.listIterator() fell into the
    // handled_void() stub — an OBJECT-returning method answered NULL —
    // the app's ListIterator wrapper stored the null as its backing
    // iterator and ListIterator.hasPrevious threw the NPE that killed
    // composition before the first app frame. ART law: listIterator()
    // never returns null; listIterator(int) starts at the requested
    // index; hasPrevious/previous walk the SAME cursor backward;
    // nextIndex/previousIndex are pure cursor arithmetic.
    if (m == "listIterator") {
        auto* state = get_or_create(obj_id);
        int32_t start = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::INT)
            start = ctx.args[0].int_val > 0 ? ctx.args[0].int_val : 0;
        if (heap_) {
            uint32_t it_id = heap_->allocate("Ljava/util/ListIterator;");
            heap_->set_object_ref_field(it_id, "__iterator_parent__", obj_id,
                                        ctx.class_name, "", false);
            heap_->set_object_int_field(it_id, "__iterator_pos__", start);
            {
                // W5 (Coder-4) DIAG: reversed-iterator seeding forensics —
                // Koin loadModules seed loop. Bounded, env-gated.
                static thread_local uint64_t f566_li_n = 0;
                static thread_local const bool f566_diag =
                    std::getenv("MINIANDROID_F566_ITER_DIAG") != nullptr;
                if (f566_diag && f566_li_n++ < 40)
                    std::cerr << "[F566-LI] listIterator(" << start
                              << ") box=" << it_id << " parent=" << obj_id
                              << " cls=" << ctx.class_name << std::endl;
            }
            return CallResult::handled_object(it_id,
                                              "Ljava/util/ListIterator;");
        }
        state->iterator_position = start;
        return CallResult::handled_object(obj_id, ctx.class_name);
    }
    if (m == "hasPrevious") {
        uint32_t parent_id = obj_id;
        bool is_box = false;
        uint32_t box_parent = 0;
        if (heap_ &&
            heap_->get_object_ref_field(obj_id, "__iterator_parent__",
                                        box_parent) &&
            box_parent != 0) {
            parent_id = box_parent;
            is_box = true;
        }
        auto* state = get_or_create(parent_id);
        int32_t pos = 0;
        if (is_box) {
            heap_->get_object_int_field(obj_id, "__iterator_pos__", pos);
        } else {
            pos = static_cast<int32_t>(state->iterator_position);
        }
        {
            // W5 (Coder-4) DIAG: reversed-iterator seeding forensics.
            static thread_local uint64_t f566_hp_n = 0;
            static thread_local const bool f566_diag =
                std::getenv("MINIANDROID_F566_ITER_DIAG") != nullptr;
            if (f566_diag && f566_hp_n++ < 40)
                std::cerr << "[F566-HP] hasPrevious box=" << obj_id
                          << " is_box=" << (is_box ? 1 : 0)
                          << " parent=" << parent_id << " pos=" << pos
                          << " -> " << (pos > 0 ? 1 : 0) << std::endl;
        }
        return CallResult::handled_bool(pos > 0);
    }
    if (m == "previous" || m == "nextIndex" || m == "previousIndex") {
        uint32_t parent_id = obj_id;
        bool is_box = false;
        uint32_t box_parent = 0;
        if (heap_ &&
            heap_->get_object_ref_field(obj_id, "__iterator_parent__",
                                        box_parent) &&
            box_parent != 0) {
            parent_id = box_parent;
            is_box = true;
        }
        auto* state = get_or_create(parent_id);
        int32_t pos = 0;
        if (is_box) {
            heap_->get_object_int_field(obj_id, "__iterator_pos__", pos);
        } else {
            pos = static_cast<int32_t>(state->iterator_position);
        }
        if (m == "nextIndex") return CallResult::handled_int(pos);
        if (m == "previousIndex") return CallResult::handled_int(pos - 1);
        // previous(): AOSP serves element[pos-1] and moves the cursor back.
        // Out-of-range previous (no previous element) answers null on the
        // shadow channel — the guarded call pattern (hasPrevious first)
        // never reaches it, same honesty law as next() out-of-range.
        if (pos <= 0) return CallResult::handled_null();
        // ── F-NEW-537p (#619): the S24 SLOT-STORE serve layer (previous
        // direction) — the same law as next(): a W4-copy list carries
        // ONLY __al_n__ + __al_i<k>__. Root evidence (TicTacToe #619):
        // the SpecialEffectsController's running-operations list
        // (al_n=1, arr_len=-1, shadow_n=0) served null from previous()
        // and updateOperationOrdering (LU1/i;.b pc=106 iget) died on the
        // null Operation mid-fragment-transaction.
        {
            int32_t aln537p = -1;
            const int32_t idx537p = pos - 1;
            if (state->elements.empty() && heap_ &&
                heap_->get_object_int_field(parent_id, "__al_n__",
                                            aln537p) &&
                aln537p > idx537p && idx537p >= 0) {
                CallContext::Arg slot537p{};
                if (heap_->get_value_field(
                        parent_id,
                        "__al_i" + std::to_string(idx537p) + "__",
                        slot537p)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id,
                                                    "__iterator_pos__",
                                                    idx537p);
                    else
                        state->iterator_position = idx537p;
                    static thread_local uint64_t p537p = 0;
                    if (p537p++ < 16)
                        std::cerr << "[F537p-SLOT] previous parent="
                                  << parent_id << " idx=" << idx537p
                                  << " al_n=" << aln537p << std::endl;
                    if (slot537p.kind == CallContext::Arg::Kind::STRING)
                        return CallResult::handled_string(
                            slot537p.string_val);
                    if (slot537p.kind == CallContext::Arg::Kind::INT)
                        return CallResult::handled_int(slot537p.int_val);
                    if (slot537p.kind == CallContext::Arg::Kind::OBJECT &&
                        slot537p.object_id != 0) {
                        std::string cls537p;
                        if (heap_->get_object_class(slot537p.object_id,
                                                    cls537p))
                            return CallResult::handled_object(
                                slot537p.object_id, cls537p);
                        return CallResult::handled_object(
                            slot537p.object_id, "Ljava/lang/Object;");
                    }
                    return CallResult::handled_null();
                }
            }
        }
        // LAW-B (CONT-18): lastReturned tracking — previous() serves
        // element[pos-1] on every successful path below.
        if (is_box)
            heap_->set_object_int_field(obj_id, "__iterator_last_ret__",
                                        pos - 1);
        int32_t idx = pos - 1;
        if (state->is_view) {
            if (idx < static_cast<int32_t>(state->view_elements.size())) {
                const auto& el = state->view_elements[idx];
                if (is_box)
                    heap_->set_object_int_field(obj_id, "__iterator_pos__",
                                                idx);
                else
                    state->iterator_position = idx;
                if (el.kind == 2) return CallResult::handled_string(el.string_val);
                if (el.kind == 3) return CallResult::handled_int(el.int_val);
                if (el.kind == 1 && el.object_id != 0)
                    return CallResult::handled_object(el.object_id,
                                                      "Ljava/lang/Object;");
                return CallResult::handled_null();
            }
            return CallResult::handled_null();
        }
        // Array-backed parent fallback (same layering as next()).
        {
            int32_t alen = 0;
            if (state->elements.empty() && heap_ &&
                heap_->get_object_array_length(parent_id, alen) &&
                alen >= 0 && idx < alen) {
                std::string selem;
                if (heap_->get_object_array_string_element(
                        parent_id, static_cast<size_t>(idx), selem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id,
                                                    "__iterator_pos__", idx);
                    else
                        state->iterator_position = idx;
                    return CallResult::handled_string(selem);
                }
                int32_t ielem = 0;
                if (heap_->get_object_int_field(
                        parent_id,
                        "array[" + std::to_string(idx) + "]", ielem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id,
                                                    "__iterator_pos__", idx);
                    else
                        state->iterator_position = idx;
                    return CallResult::handled_int(ielem);
                }
                uint32_t relem = 0;
                if (heap_->get_object_array_ref_element(
                        parent_id, static_cast<size_t>(idx), relem)) {
                    if (is_box)
                        heap_->set_object_int_field(obj_id,
                                                    "__iterator_pos__", idx);
                    else
                        state->iterator_position = idx;
                    if (relem != 0) {
                        std::string relem_cls;
                        if (heap_->get_object_class(relem, relem_cls))
                            return CallResult::handled_object(relem, relem_cls);
                        return CallResult::handled_object(relem,
                                                          "Ljava/lang/Object;");
                    }
                    return CallResult::handled_null();
                }
            }
        }
        if (idx < static_cast<int32_t>(state->elements.size())) {
            uint32_t elem = state->elements[idx];
            if (is_box) {
                heap_->set_object_int_field(obj_id, "__iterator_pos__", idx);
            } else {
                state->iterator_position = idx;
            }
            if (idx < static_cast<int32_t>(state->elem_kinds.size()) &&
                state->elem_kinds[idx] == 2) {
                std::string sv =
                    idx < static_cast<int32_t>(state->elem_strings.size())
                        ? state->elem_strings[idx]
                        : std::string();
                return CallResult::handled_string(sv);
            }
            if (idx < static_cast<int32_t>(state->elem_kinds.size()) &&
                state->elem_kinds[idx] == 3) {
                int32_t iv =
                    idx < static_cast<int32_t>(state->elem_ints.size())
                        ? state->elem_ints[idx]
                        : 0;
                return CallResult::handled_int(iv);
            }
            if (elem != 0) {
                std::string elem_cls;
                if (heap_ && heap_->get_object_class(elem, elem_cls)) {
                    return CallResult::handled_object(elem, elem_cls);
                }
                return CallResult::handled_object(elem, "Ljava/lang/Object;");
            }
            return CallResult::handled_null();
        }
        return CallResult::handled_null();
    }

    // Map operations
    if (m == "put") {
        auto* state = get_or_create(obj_id, true);
        if (ctx.args.size() >= 2) {
            // ── W20 F-C4-718 forensics (env-gated MINIANDROID_W20_MAP): ──
            // the dagger DispatchingAndroidInjector merge put — EVERY key
            // (unbounded for this caller) so the injector map's true key
            // set is attributable when a maybeInject get misses.
            if (std::getenv("MINIANDROID_W20_MAP") != nullptr &&
                ctx.caller.find("DispatchingAndroidInjector") !=
                    std::string::npos) {
                std::cerr << "[W20-PUT] map=" << obj_id
                          << " key=\"" << map_key_value_law(ctx, 0, heap_)
                          << "\" argkind=" << (int)ctx.args[0].kind
                          << " caller=" << ctx.caller << std::endl;
            }
            std::string key = map_key_value_law(ctx, 0, heap_);

            // F-BG-38: remember the original boxed key so entrySet() can hand
            // back a real Character/Integer instead of the normalized string.
            if (ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0 && heap_ != nullptr) {
                std::string kcls;
                if (heap_->get_object_class(ctx.args[0].object_id, kcls)) {
                    state->map_key_oids[key] = ctx.args[0].object_id;
                    state->map_key_classes[key] = kcls;
                }
            }
            // F-089 diagnostics (bounded): Map.put visibility for the
            // navigation registration chain (dooz "composable" frontier).
            {
                static thread_local uint64_t f089_put = 0;
                static const bool mput_on =
                    std::getenv("MINIANDROID_MAPGET_TRACE") != nullptr;
                if (mput_on &&
                    (key == "class" ||
                     ctx.caller.find("mapFromJSONObject") != std::string::npos) &&
                    f089_put < 40) {
                    ++f089_put;
                    std::cerr << "[MAPPUT] map=" << obj_id
                              << " key=\"" << key << "\""
                              << " arg0_kind=" << (int)ctx.args[0].kind
                              << " arg0_str=\"" << ctx.args[0].string_val << "\""
                              << " arg0_obj=" << ctx.args[0].object_id
                              << " arg0_cls=" << ctx.args[0].object_class
                              << " val_kind="
                              << (ctx.args.size() >= 2
                                      ? (int)ctx.args[1].kind : -1)
                              << " nargs=" << ctx.args.size()
                              << " caller=" << ctx.caller << std::endl;
                }
            }
            // EXP-071 Phase 7: Check if the value is a STRING or OBJECT.
            // For STRING values, store in map_string_entries.
            // For OBJECT values, store in map_entries.
            const auto& val_arg = ctx.args[1];
            if (val_arg.kind == CallContext::Arg::Kind::STRING) {
                state->map_string_entries[key] = val_arg.string_val;
                // Also remove from object entries if it was previously there.
                state->map_entries.erase(key);
                // EXP-071 diagnostic
                if (key.find("US") != std::string::npos || key == "US") {
                    std::cerr << "[EXP071-PUT-STR] map=" << obj_id
                              << " key=\"" << key << "\" val=\"" << val_arg.string_val << "\""
                              << " caller=" << ctx.class_name << std::endl;
                }
            } else {
                uint32_t value = ctx.arg_as_object(1, 0);
                state->map_entries[key] = value;
                // Also remove from string entries if it was previously there.
                state->map_string_entries.erase(key);
            }
            // ── M56 Koin-index probe (#787, env-gated): the store's live
            // state right after a "::"-bearing (Koin IndexKey) put.
            if (key.find("::") != std::string::npos &&
                std::getenv("MINIANDROID_M56_KOIN_PROBE") != nullptr) {
                static thread_local uint64_t m56shp_n = 0;
                if (m56shp_n++ < 300) {
                    std::cerr << "[M56-KOIN-SH] put map=" << obj_id
                              << " key=\"" << key << "\""
                              << " now_obj_entries="
                              << state->map_entries.size()
                              << " now_str_entries="
                              << state->map_string_entries.size()
                              << " caller=" << ctx.caller
                              << std::endl;
                }
            }
        }
        return CallResult::handled_null();
    }

    // ── [S192-C8] F-C8-169 — ConcurrentMap interface family ────────────
    // OpenJDK law (Map/ConcurrentMap default methods): putIfAbsent(k, v)
    // — absent → store + null; present → the existing value VERBATIM,
    // no store. remove(Object key) — present → remove + the old value;
    // absent → null. replace(k, v) — present → store + the old value;
    // absent → null (NO mapping created). The 5 canonical APKs consume
    // the family (14 sites, decode evidence); before this law the calls
    // fell through (get/put/containsKey already handled here). Keyed by
    // the is_map state only — method names cannot collide with the
    // element stores (remove(e) for lists is handled upstream where the
    // receiver state is NOT a map).
    if (m == "putIfAbsent" || m == "replace" ||
        (m == "remove" && ctx.args.size() >= 1 &&
         ctx.args[0].kind != CallContext::Arg::Kind::INT)) {
        // JDK Map.remove(Object key) takes a KEY (ref/string) — the INT
        // form is List.remove(int index) and NEVER enters this law. And
        // a remove requires the state to ALREADY be a map: never flip a
        // list state to map here (List.remove(Object) on a list keeps
        // its own upstream law).
        CollectionState* mstate = nullptr;
        if (m == "remove") {
            auto it = collections_.find(obj_id);
            if (it == collections_.end() || !it->second.is_map)
                return CallResult::not_handled();
            mstate = &it->second;
        } else {
            mstate = get_or_create(obj_id, true);
        }
        if (!mstate->is_map) return CallResult::not_handled();
        std::string key = map_key_value_law(ctx, 0, heap_);
        auto lookup_prev = [&](bool& is_str, std::string& sval,
                               uint32_t& oid) -> bool {
            auto sit = mstate->map_string_entries.find(key);
            if (sit != mstate->map_string_entries.end()) {
                is_str = true; sval = sit->second; oid = 0;
                return true;
            }
            auto it = mstate->map_entries.find(key);
            if (it != mstate->map_entries.end()) {
                is_str = false; sval.clear(); oid = it->second;
                return true;
            }
            return false;
        };
        auto serve_prev = [&](bool is_str, const std::string& sval,
                              uint32_t oid) -> CallResult {
            if (is_str) return CallResult::handled_string(sval);
            if (oid != 0) return CallResult::handled_object(
                oid, "Ljava/lang/Object;");
            return CallResult::handled_null();
        };
        bool prev_is_str = false;
        std::string prev_sval;
        uint32_t prev_oid = 0;
        const bool present = lookup_prev(prev_is_str, prev_sval, prev_oid);
        if (m == "putIfAbsent") {
            if (present) {
                std::cerr << "[C8-CHM] putIfAbsent o" << obj_id << " key=\""
                          << key << "\" — present, NO store (JDK law)"
                          << std::endl;
                return serve_prev(prev_is_str, prev_sval, prev_oid);
            }
            if (ctx.args.size() >= 2) {
                const auto& va = ctx.args[1];
                if (va.kind == CallContext::Arg::Kind::STRING) {
                    mstate->map_string_entries[key] = va.string_val;
                    mstate->map_entries.erase(key);
                } else {
                    mstate->map_entries[key] = ctx.arg_as_object(1, 0);
                    mstate->map_string_entries.erase(key);
                }
            }
            std::cerr << "[C8-CHM] putIfAbsent o" << obj_id << " key=\""
                      << key << "\" — stored (was absent)" << std::endl;
            return CallResult::handled_null();
        }
        if (m == "remove") {
            if (!present) return CallResult::handled_null();
            mstate->map_entries.erase(key);
            mstate->map_string_entries.erase(key);
            std::cerr << "[C8-CHM] remove o" << obj_id << " key=\""
                      << key << "\" — removed (JDK law: old value)"
                      << std::endl;
            return serve_prev(prev_is_str, prev_sval, prev_oid);
        }
        // replace(k, v)
        if (!present) {
            std::cerr << "[C8-CHM] replace o" << obj_id << " key=\""
                      << key << "\" — absent, NO mapping created (JDK law)"
                      << std::endl;
            return CallResult::handled_null();
        }
        if (ctx.args.size() >= 2) {
            const auto& va = ctx.args[1];
            if (va.kind == CallContext::Arg::Kind::STRING) {
                mstate->map_string_entries[key] = va.string_val;
                mstate->map_entries.erase(key);
            } else {
                mstate->map_entries[key] = ctx.arg_as_object(1, 0);
                mstate->map_string_entries.erase(key);
            }
        }
        std::cerr << "[C8-CHM] replace o" << obj_id << " key=\""
                  << key << "\" — replaced (JDK law: old value)"
                  << std::endl;
        return serve_prev(prev_is_str, prev_sval, prev_oid);
    }

    if (m == "containsKey") {
        auto* state = get_or_create(obj_id, true);
        std::string key = map_key_value_law(ctx, 0, heap_);
        // EXP-071 Phase 7: Check both object and string entries.
        bool found = (state->map_entries.count(key) > 0) ||
                     (state->map_string_entries.count(key) > 0);
        return CallResult::handled_bool(found);
    }

    // ── F-064 (R-NEW-288): Map view family — keySet()/values()/entrySet() ──
    // OpenJDK (java.util.HashMap): keySet() returns a live Set view of the
    // keys, values() a Collection view of the values, entrySet() a Set of
    // Map.Entry. All three MUST return non-null, iterable, size-correct
    // views. Previously all three fell into the handled_void() stub, so
    // DEX code read them as NULL → Intrinsics NPE in Kotlin Reflection's
    // class-proto mapper (LM1/d.<clinit>: `HashMap.values()` checked with
    // "<get-values>(...) must not be null") → SavedStateHandlesVM creation
    // died → dooz first frame died. Views are materialized as fresh heap
    // objects with a typed view_elements list (object/string/int).
    if (m == "keySet" || m == "values" || m == "entrySet") {
        auto* src = get_or_create(obj_id, true);
        const char* view_cls = (m == "values") ? "Ljava/util/ArrayList;"
                                               : "Ljava/util/HashSet;";
        uint32_t view_id = heap_->allocate(view_cls);
        auto* dst = get_or_create(view_id, /*is_map=*/false);
        dst->is_view = true;
        dst->iterator_position = 0;
        auto push_str = [&](const std::string& s) {
            dst->view_elements.push_back({2, 0, s, 0});
        };
        auto push_obj = [&](uint32_t oid) {
            if (oid != 0) dst->view_elements.push_back({1, oid, "", 0});
        };
        auto key_to_elem = [&](const std::string& k) {
            if (k.rfind("obj:", 0) == 0) {
                push_obj((uint32_t)std::strtoul(k.c_str() + 4, nullptr, 10));
            } else if (!k.empty()) {
                push_str(k);
            }
        };
        if (m == "values") {
            for (auto& kv : src->map_entries) push_obj(kv.second);
            for (auto& kv : src->map_string_entries) push_str(kv.second);
        } else if (m == "keySet") {
            for (auto& kv : src->map_entries) key_to_elem(kv.first);
            for (auto& kv : src->map_string_entries) key_to_elem(kv.first);
        } else {  // entrySet — entries carry key+value via heap ref fields
            auto mk_entry = [&](const std::string& k, uint32_t v_oid,
                                const std::string& v_str, bool v_is_str) {
                std::string k_payload;
                bool k_is_str = false;
                uint32_t k_oid = 0;
                if (k.rfind("obj:", 0) == 0) {
                    k_oid = (uint32_t)std::strtoul(k.c_str() + 4, nullptr, 10);
                } else if (!k.empty()) {
                    k_payload = k;
                    k_is_str = true;
                }
                // F-BG-38: if this key came from a boxed object, hand the
                // ENTRY the real box (class + value), not the normalized
                // "int:<v>" string — the consumer casts to Character/Integer.
                if (k_oid == 0 && k_is_str) {
                    auto oid_it = src->map_key_oids.find(k);
                    if (oid_it != src->map_key_oids.end() && oid_it->second != 0) {
                        k_oid = oid_it->second;
                        auto cls_it = src->map_key_classes.find(k);
                        k_payload = (cls_it != src->map_key_classes.end())
                                        ? cls_it->second
                                        : std::string("Ljava/lang/Object;");
                        k_is_str = false;
                    }
                }
                uint32_t e_id = heap_->allocate("Ljava/util/Map$Entry;");
                heap_->set_object_ref_field(e_id, "__entry_key__", k_oid,
                                            "Ljava/lang/Object;", k_payload,
                                            k_is_str);
                heap_->set_object_ref_field(e_id, "__entry_val__", v_oid,
                                            "Ljava/lang/Object;", v_str,
                                            v_is_str);
                dst->view_elements.push_back({1, e_id, "", 0});
            };
            for (auto& kv : src->map_entries) {
                mk_entry(kv.first, kv.second, "", false);
            }
            for (auto& kv : src->map_string_entries) {
                mk_entry(kv.first, 0, kv.second, true);
            }
        }
        // ── F-NEW-878b (#573 dooz Navigator-attach gate): the S27-W5
        // dual-store law, shadow side. The values() view is
        // ArrayList-classed, and the engine's S24 list-family iterator
        // claims ArrayList-classed receivers BY RUNTIME CLASS — reading
        // the heap slot store (__al_n__/__al_i<k>__), not this shadow's
        // view_elements. Without the heap slots the minted cursor saw
        // live_n=0 and every values() iteration walked EMPTY (dooz: the
        // NavHost back-stack values loop → the Navigator never constructed
        // → ry0.b answered the Navigator-attach ISE → app-boundary death,
        // face d602648e). Store BOTH: the shadow view_elements stay, and
        // every element also lands in __al_i<k>__ + __al_n__ (string
        // elems as STRING_REF, object elems as OBJECT_REF, ints as
        // INT32 — the same typed-fidelity law as elements).
        heap_->set_object_int_field(view_id, "__al_n__",
                                    (int32_t)dst->view_elements.size());
        for (size_t i878 = 0; i878 < dst->view_elements.size(); ++i878) {
            const auto& ve878 = dst->view_elements[i878];
            const std::string slot878 =
                "__al_i" + std::to_string(i878) + "__";
            if (ve878.kind == 2)
                heap_->set_object_ref_field(view_id, slot878, 0, "",
                                           ve878.string_val, true);
            else if (ve878.kind == 3)
                heap_->set_object_int_field(view_id, slot878,
                                             ve878.int_val);
            else if (ve878.object_id != 0)
                heap_->set_object_ref_field(view_id, slot878,
                                            ve878.object_id,
                                            "Ljava/lang/Object;", "", false);
        }
        return CallResult::handled_object(
            view_id, m == "values" ? "Ljava/util/Collection;"
                                   : "Ljava/util/Set;");
    }

    // F-064: Map.putAll(Map) — copy every entry of the source map.
    if (m == "putAll") {
        auto* dst = get_or_create(obj_id, true);
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            auto* src = get_or_create(ctx.args[0].object_id, true);
            for (auto& kv : src->map_entries)
                dst->map_entries[kv.first] = kv.second;
            for (auto& kv : src->map_string_entries)
                dst->map_string_entries[kv.first] = kv.second;
        }
        return CallResult::handled_void();
    }

    // F-064: Map.Entry.getKey()/getValue() — entries materialized by the
    // entrySet() law above carry key/value in heap ref fields (objects and
    // strings both round-trip identity-verbatim).
    if (m == "getKey" || m == "getValue") {
        const char* field = (m == "getKey") ? "__entry_key__" : "__entry_val__";
        uint32_t oid = 0;
        std::string cls, sval;
        bool is_str = false;
        if (heap_->get_object_ref_field(obj_id, field, oid, cls, sval, is_str)) {
            if (is_str) return CallResult::handled_string(sval);
            if (oid != 0) return CallResult::handled_object(oid, cls);
            return CallResult::handled_null();
        }
        return CallResult::handled_null();
    }

    // ── F-066 (R-NEW-290): Collection.toArray() / toArray(T[]) law ──────
    // OpenJDK (java.util.ArrayList#toArray):
    //   * toArray()        → a NEW array containing all elements in order.
    //   * toArray(T[] a)   → if a.length >= size the elements are written
    //     INTO a (a null-terminator follows size when a is larger) and a
    //     itself is RETURNED (identity law); otherwise a new array of the
    //     same length as the list is returned.
    // Previously toArray fell into the handled_void() stub, so every
    // caller read NULL — the Kotlin `listOf(...).toTypedArray()` idiom
    // (ArrayList.toArray(zero-length) → Arrays.copyOf(result, len)) fed
    // Arrays.copyOf a null array and threw NPE. Real-APK hit: dooz
    // SavedStateHandlesVM.create (Landroidx/lifecycle/y;.c pc=45) — the
    // constructor-ref list became null and the first frame died again.
    // Array heap convention mirrors NEW_ARRAY / F-060 copyOf: "Larray;"
    // object + "__array_length__" + "array[i]" ref fields.
    if (m == "toArray") {
        auto* state = get_or_create(obj_id);
        size_t n = state->is_view ? state->view_elements.size()
                                  : state->elements.size();
        // F-C4-547 (4APP4 W2, Coder-4): HEAP ARRAY-FIELDS CASCADE. The
        // asList law (dalvik_engine F-036) and NEW_ARRAY minted collection
        // objects store their elements in the RECEIVER's heap fields
        // (__array_length__ + array[i]) — NOT in this shadow's store — so
        // this handler answered a ZERO-length array for them (the F-NEW-238
        // bridge cascade could never run: the shadow layer answers first).
        // Live evidence (Tusky 33.1 vc145, S154 HEAD): OkHttp
        // ConnectionSpec.<clinit> builds APPROVED_CIPHER_SUITES via
        // Arrays.asList (Arrays$ArrayList heap object) → Collection.toArray
        // → THIS handler with an empty store → n=0 → Builder.build() threw
        // the app's own IAE "At least one cipher suite is required" → the
        // whole OkHttp TLS stack died at class-init. OpenJDK law: toArray
        // reflects the receiver's REAL contents; source the heap fields
        // when the shadow store is empty.
        bool f547_heap_sourced = false;
        int32_t f547_heap_len = -1;
        if (!state->is_view && n == 0) {
            heap_->get_object_int_field(obj_id, "__array_length__",
                                        f547_heap_len);
            if (f547_heap_len > 0) {
                f547_heap_sourced = true;
                n = (size_t)f547_heap_len;
            }
        }
        uint32_t dst_id = 0;
        int32_t m56_alen_dbg = -999;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            // toArray(T[] a): reuse the caller's array when it fits.
            int32_t a_len = -1;
            heap_->get_object_int_field(ctx.args[0].object_id,
                                        "__array_length__", a_len);
            m56_alen_dbg = a_len;
            if (a_len >= 0 && (size_t)a_len >= n) {
                dst_id = ctx.args[0].object_id;
            }
        }
        if (dst_id == 0) {
            dst_id = heap_->allocate("Larray;");
        }
        heap_->set_object_int_field(dst_id, "__array_length__", (int32_t)n);
        heap_->set_object_int_field(dst_id, "__new_array_length__", (int32_t)n);
        // F-C4-547: heap-sourced element copy — the receiver's own
        // array[i] fields carry the real elements (typed readers, cascade
        // string → ref → int, element class from the heap authority).
        if (f547_heap_sourced) {
            for (int32_t i = 0; i < f547_heap_len && i < (int32_t)n; ++i) {
                std::string slot = "array[" + std::to_string(i) + "]";
                std::string sv;
                uint32_t ov = 0;
                int32_t iv = 0;
                if (heap_->get_object_string_field(obj_id, slot, sv)) {
                    heap_->set_object_ref_field(dst_id, slot, 0,
                                                "Ljava/lang/String;", sv,
                                                true);
                } else if (heap_->get_object_ref_field(obj_id, slot, ov) &&
                           ov != 0) {
                    std::string ecls = "Ljava/lang/Object;";
                    heap_->get_object_class(ov, ecls);
                    heap_->set_object_ref_field(dst_id, slot, ov, ecls, "",
                                                false);
                } else if (heap_->get_object_int_field(obj_id, slot, iv)) {
                    heap_->set_object_int_field(dst_id, slot, iv);
                }
            }
        } else {
        auto put_elem = [&](size_t i, bool is_str, uint32_t oid,
                            const std::string& s, int32_t iv) {
            std::string slot = "array[" + std::to_string(i) + "]";
            if (is_str) {
                heap_->set_object_ref_field(dst_id, slot, 0,
                                             "Ljava/lang/String;", s, true);
            } else if (oid != 0) {
                heap_->set_object_ref_field(dst_id, slot, oid,
                                             "Ljava/lang/Object;", "", false);
            } else {
                heap_->set_object_int_field(dst_id, slot, iv);
            }
        };
        if (state->is_view) {
            for (size_t i = 0; i < state->view_elements.size(); ++i) {
                const auto& el = state->view_elements[i];
                put_elem(i, el.kind == 2, el.object_id, el.string_val,
                         el.int_val);
            }
        } else {
            // ── M56 diagnostic (env-gated, bounded): prove the producer of
            // the #783 typed-zero — the shadow-store loop's kind-blind
            // element write (kind-2 strings hit the int arm).
            static thread_local const bool m56tz =
                std::getenv("MINIANDROID_M56_TZ_PROBE") != nullptr;
            if (m56tz) {
                static thread_local uint64_t m56tz_n = 0;
                if (m56tz_n++ < 40) {
                    std::string kinds;
                    for (size_t k = 0;
                         k < state->elements.size() && k < 8; ++k) {
                        if (k) kinds += ",";
                        kinds += std::to_string(
                            k < state->elem_kinds.size()
                                ? (int)state->elem_kinds[k] : -1);
                    }
                    std::string argd;
                    for (size_t ak = 0;
                         ak < ctx.args.size() && ak < 4; ++ak) {
                        if (ak) argd += ",";
                        argd += "k" + std::to_string((int)ctx.args[ak].kind) +
                                "/o" + std::to_string(
                                           ctx.args[ak].object_id);
                    }
                    std::cerr << "[M56-TZ-PROBE] CollectionShadow.toArray "
                                 "recv=o" << obj_id << " cls="
                              << ctx.class_name << " n=" << n << " kinds=["
                              << kinds << "] dst=o" << dst_id
                              << " reuse_arg="
                              << (!ctx.args.empty() &&
                                  ctx.args[0].kind ==
                                      CallContext::Arg::Kind::OBJECT &&
                                  ctx.args[0].object_id == dst_id)
                              << " a_len=" << m56_alen_dbg
                              << " args=[" << argd << "]" << std::endl;
                }
            }
            for (size_t i = 0; i < state->elements.size(); ++i) {
                // ── F-NEW-953 (#783, M56): TYPED-ELEMENT toArray law.
                // The shadow-store loop was KIND-BLIND — it wrote
                // elements[i] (an OBJECT ID) for every slot, but the
                // parallel stores keep real STRING elements in
                // elem_strings (kind 2, elements[i]==0) and INT elements
                // in elem_ints (kind 3). OpenJDK
                // ArrayList/HashSet.toArray answers the TYPED element, so
                // every kind-2 slot landed as INT32-0 in the minted
                // array. Live evidence (clock_3, #783, probe4):
                // [M56-TZ-PROBE] CollectionShadow.toArray
                // cls=Ljava/util/HashSet; n=1 kinds=[2] — commons/c/g.b
                // (SMT getStoragePaths) returned paths.toTypedArray() =
                // [INT32-0] where ART answers ["/storage/emulated/0"];
                // g.a's loop fed that element to kotlin trimEnd (h/m.a)
                // and Intrinsics.checkParameterIsNotNull threw the
                // recorded IAE (kotlin/d/b/f;.c pc=69, 81 throw traces per
                // run, verified 81/81/81 across the repro probes; the 81+81
                // trimEnd census: 81 real-String + 81 typed-zero per
                // config cycle). LAW: dispatch on
                // elem_kinds — kind 2 → the string ref, kind 3 → the int,
                // kind 4 → a TYPED NULL_REF slot (the null-element law,
                // NOT a lossy int 0), else the object ref (the R360
                // copy-ctor legacy pushes elements WITHOUT kinds: an
                // absent kind IS a kind-1 object).
                const uint8_t k953 =
                    i < state->elem_kinds.size() ? state->elem_kinds[i] : 1;
                if (k953 == 2) {
                    put_elem(i, true, 0,
                             i < state->elem_strings.size()
                                 ? state->elem_strings[i]
                                 : std::string(),
                             0);
                } else if (k953 == 3) {
                    put_elem(i, false, 0, "",
                             i < state->elem_ints.size()
                                 ? state->elem_ints[i]
                                 : 0);
                } else if (k953 == 4) {
                    heap_->set_object_ref_field(
                        dst_id, "array[" + std::to_string(i) + "]", 0,
                        "Ljava/lang/Object;", "", false);
                } else {
                    put_elem(i, false, state->elements[i], "", 0);
                }
            }
        }
        }  // end F-C4-547 else (shadow-store element path)
        // toArray(T[]) identity: a null terminator follows size in the
        // larger destination (OpenJDK law) — clear stale tail slots.
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id == dst_id) {
            int32_t a_len = 0;
            heap_->get_object_int_field(dst_id, "__array_length__", a_len);
            for (int32_t i = (int32_t)n; i < a_len; ++i) {
                heap_->set_object_ref_field(dst_id,
                                             "array[" + std::to_string(i) + "]",
                                             0, "Ljava/lang/Object;", "",
                                             false);
            }
        }
        return CallResult::handled_object(dst_id, "Larray;");
    }

    if (m == "set") {
        // set(index, item) — replace element at index
        auto* state = get_or_create(obj_id);
        if (ctx.args.size() >= 2) {
            int32_t idx = ctx.arg_as_int(0, -1);
            // ── F-NEW-239: set() RETURNS THE PREVIOUS ELEMENT ───────────
            // OpenJDK ArrayList.set(int, E): capture oldValue, overwrite,
            // return oldValue. CONT-4 root cause (fairymahjong "Even face
            // counts always permit a completion" ISE — classified RUNTIME
            // ROOT, not app bug): Kotlin shuffled(rng) implements the
            // Fisher-Yates swap as `list[i] = list.set(j, list[i])` — the
            // return of set IS the temporary. The pre-fix handled_void
            // return left move-result-object UNSET → the engine converted
            // the void to a null/empty-string element on the NEXT set() →
            // every swap poisoned a slot with "" → toSet(take(shuffled))
            // became a set of empty strings → the solver's face-count
            // initialization undercounted (sum 46 vs 68 tiles) → the
            // game's own parity guard fired. Generic: every swap-via-set
            // idiom (Collections.shuffle, Kotlin shuffled, sort internals)
            // reads the return. Kind-faithful old-value serve below.
            const bool f239_valid_idx =
                idx >= 0 && idx < static_cast<int32_t>(state->elements.size());
            uint32_t old_item = 0;
            uint8_t old_kind = 0;
            int32_t old_ival = 0;
            std::string old_sval;
            if (f239_valid_idx) {
                old_item = state->elements[idx];
                old_kind = idx < static_cast<int32_t>(state->elem_kinds.size())
                               ? state->elem_kinds[idx]
                               : 1;
                old_ival = idx < static_cast<int32_t>(state->elem_ints.size())
                               ? state->elem_ints[idx]
                               : 0;
                old_sval =
                    idx < static_cast<int32_t>(state->elem_strings.size())
                        ? state->elem_strings[idx]
                        : std::string();
            }
            // F-NEW-238: kind-aware replace across all four parallel stores.
            const auto& a1 = ctx.args[1];
            bool a1_is_int =
                a1.kind == CallContext::Arg::Kind::INT ||
                a1.kind == CallContext::Arg::Kind::BOOL ||
                a1.kind == CallContext::Arg::Kind::LONG;
            uint32_t item = ctx.arg_as_object(1, 0);
            uint8_t kind = 2;
            int32_t ival = 0;
            std::string sval;
            if (a1_is_int) {
                kind = 3;
                ival = a1.kind == CallContext::Arg::Kind::INT
                           ? a1.int_val
                           : (a1.kind == CallContext::Arg::Kind::BOOL
                                  ? (a1.bool_val ? 1 : 0)
                                  : static_cast<int32_t>(a1.long_val));
            } else if (a1.kind == CallContext::Arg::Kind::FLOAT ||
                       a1.kind == CallContext::Arg::Kind::DOUBLE) {
                // F-LIST-FP (S226): add(index, item) twin of the add(item)
                // law — box the raw float slot (valueOf shape), kind-1
                // object element; the Number-unbox law answers the reads.
                const char* ffp_cls =
                    a1.kind == CallContext::Arg::Kind::FLOAT
                        ? "Ljava/lang/Float;" : "Ljava/lang/Double;";
                if (heap_) {
                    uint32_t ffp_box = heap_->allocate(ffp_cls);
                    if (a1.kind == CallContext::Arg::Kind::FLOAT)
                        heap_->set_object_float_field(ffp_box, "value",
                                                      a1.float_val);
                    else
                        heap_->set_object_double_field(ffp_box, "value",
                                                       a1.double_val);
                    item = ffp_box;
                }
                kind = item != 0 ? 1 : 4;
            } else if (item != 0) {
                kind = 1;
            } else if (a1.kind == CallContext::Arg::Kind::STRING) {
                // F-NEW-271: a genuine empty-string element stays kind 2.
                sval = ctx.arg_as_string(1);
            } else {
                // F-NEW-271: NULL_REF / zero-ref object → kind 4 null
                // element (typed null on every serve).
                kind = 4;
            }
            // ── F-NEW-238 DIAG (bounded): silent-write audit. The F-101
            // dual-store law keeps heap array[i] and shadow elements
            // coherent; any set() that is DROPPED (idx outside the shadow
            // store) or POISONS a slot (item==0 for a non-null arg) is the
            // null-generator candidate for downstream get() reads.
            {
                static thread_local uint64_t f238_set_diag = 0;
                bool f238_dropped =
                    idx < 0 || (size_t)idx >= state->elements.size();
                // LAW-A (CONT-18): kind-2 with a STRING arg is the DESIGNED
                // string-element representation (value lives in
                // elem_strings; item==0 is correct there). The old
                // predicate flagged every legal string write as POISON
                // (fcol K1 live trace: arg_kind=5 POISON on a valid
                // set(1,"B")). Real poison = a kind-2 slot written from a
                // non-string, non-null arg — the value silently collapses
                // to "" (the fairymahjong F-NEW-238 face).
                bool f238_poison = (item == 0 && kind == 2 && sval.empty()) &&
                    ctx.args[1].kind != CallContext::Arg::Kind::STRING &&
                    ctx.args[1].kind != CallContext::Arg::Kind::NULL_REF;
                if ((f238_dropped || f238_poison) && f238_set_diag < 24) {
                    ++f238_set_diag;
                    int32_t f238_alen = -1;
                    if (heap_) heap_->get_object_array_length(obj_id, f238_alen);
                    std::cerr << "[F-NEW-238-SET] obj=" << obj_id
                              << " idx=" << idx
                              << " shadow_n=" << state->elements.size()
                              << " heap_len=" << f238_alen
                              << " item=" << item
                              << " arg_kind="
                              << (int)ctx.args[1].kind
                              << (f238_dropped ? " DROPPED" : " POISON")
                              << " caller=" << ctx.class_name << "."
                              << ctx.method << std::endl;
                }
            }
            if (idx >= 0 && (size_t)idx < state->elements.size()) {
                state->elements[idx] = item;
                if (idx < (int32_t)state->elem_kinds.size())
                    state->elem_kinds[idx] = kind;
                if (idx < (int32_t)state->elem_strings.size())
                    state->elem_strings[idx] = sval;
                if (idx < (int32_t)state->elem_ints.size())
                    state->elem_ints[idx] = ival;
            }
            // F-NEW-239: serve the PREVIOUS element (kind-faithful).
            // Out-of-range set() (no previous element, no store mutation):
            // AOSP throws IndexOutOfBoundsException; the shadow channel has
            // no exception kind — null with the divergence documented in the
            // F-165 precedent, and the dropped-write diag above stays loud.
            if (!f239_valid_idx) return CallResult::handled_null();
            if (old_kind == 3) return CallResult::handled_int(old_ival);
            if (old_kind == 2) return CallResult::handled_string(old_sval);
            if (old_item != 0) {
                std::string old_cls = "Ljava/lang/Object;";
                if (heap_) heap_->get_object_class(old_item, old_cls);
                return CallResult::handled_object(old_item, old_cls);
            }
            return CallResult::handled_null();
        }
        return CallResult::handled_void();
    }

    // Generic stubs for less common methods.
    // (toArray moved to the F-066 real implementation above.)
    // (listIterator family moved to the F-NEW-255 real implementation above.)
    if (m == "keySet" || m == "values" || m == "entrySet" ||
        m == "subList" ||
        m == "sort" || m == "getIndex") {
        return CallResult::handled_void();
    }

    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// ArchTaskExecutorShadow
// ─────────────────────────────────────────────────────────────────────────
CallResult ArchTaskExecutorShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    if (m == "getInstance") {
        // Returns the singleton ArchTaskExecutor instance.
        if (instance_id_ == 0 && heap_) {
            instance_id_ = heap_->get_or_create("Landroidx/arch/core/executor/ArchTaskExecutor;");
        }
        return CallResult::handled_object(instance_id_,
                                           "Landroidx/arch/core/executor/ArchTaskExecutor;");
    }
    if (m == "isMainThread") {
        // Real semantics: mDelegate.isMainThread() which (for DefaultTaskExecutor)
        // does: return Looper.getMainLooper().getThread() == Thread.currentThread().
        //
        // We don't have an mDelegate instance to call into, but we DO have the
        // ThreadShadow + LooperShadow identity contract. Both Looper.getThread()
        // and Thread.currentThread() return the SAME object_id. So this is true.
        //
        // To prove the identity, look up both shadows via the registry and
        // verify they're bound to the same id.
        uint32_t main_thread = 0, bound = 0;
        if (registry_) {
            if (auto* ts = registry_->find_as<ThreadShadow>())
                main_thread = ts->main_thread_id();
            if (auto* ls = registry_->find_as<LooperShadow>())
                bound = ls->bound_thread_id();
            if (main_thread != 0 && main_thread == bound) {
                // Identity contract holds — return true.
                return CallResult::handled_bool(true);
            }
        }
        // F-NEW-203 THREAD-IDENTITY OBSERVABILITY LAW: identity UNKNOWN is
        // never silently converted into a background answer. When the
        // ThreadShadow/LooperShadow identity contract is not established
        // (either shadow missing, main unbound, or main != bound), the
        // UNKNOWN state is EXPOSED via a bounded evidence line — the
        // first-divergence rule (user-mandated: MAIN / BACKGROUND / UNKNOWN
        // must be distinguishable; the previous silent `false` could hide
        // an executor gap until the UI stayed white). The boolean still
        // answers false (background-classified) for compatibility, but the
        // divergence is named.
        {
            static thread_local uint64_t f203_log = 0;
            if (f203_log < 8) {
                ++f203_log;
                std::cerr << "[F-NEW-203] isMainThread identity UNKNOWN "
                          << "(main_thread=" << main_thread
                          << ", bound=" << bound << ") -> false "
                          << "(background-classified, divergence exposed)"
                          << std::endl;
            }
        }
        return CallResult::handled_bool(false);
    }
    if (m == "executeOnDiskIO" || m == "postToMainThread" ||
        m == "delegate" || m == "setDelegate") {
        // F-NEW-199 DISK-IO EXECUTION LAW (AOSP ArchTaskExecutor.executeOn
        // DiskIO -> DefaultTaskExecutor.executeOnDiskIO): the Runnable MUST
        // actually execute. The previous behavior: "enqueue on disk thread
        // (we use a no-op)" — the runnable was DROPPED, so an AndroidX app
        // that computes on the background executor and posts the result to
        // main (executeOnDiskIO -> compute -> postToMainThread -> UI update)
        // left the UI white forever (user-mandated P0: the background
        // executor gap). Deterministic virtual execution law: real OS
        // threads are not required — the runnable is enqueued on the
        // canonical pump queue (delay 0) and executes deterministically at
        // the next drain point, exactly like postToMainThread below.
        // Post-completion ordering: AOSP runs disk work concurrently; the
        // deterministic subset serializes it — the observable contract
        // (background work executes, state changes, main callback fires)
        // holds.
        if (m == "executeOnDiskIO" && registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>()) {
                uint32_t r = HandlerShadow::extract_runnable(ctx, 0);
                if (r != 0) {
                    hs->enqueue(r, 0, /*cls=*/"ArchTaskExecutor-DiskIO");
                    static thread_local uint64_t f199_log = 0;
                    if (f199_log < 8) {
                        ++f199_log;
                        std::cerr << "[F-NEW-199] executeOnDiskIO runnable="
                                  << r << " enqueued (deterministic "
                                  << "background execution law)"
                                  << std::endl;
                    }
                }
            }
        }
        if (m == "postToMainThread" && registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>()) {
                uint32_t r = HandlerShadow::extract_runnable(ctx, 0);
                if (r != 0) hs->enqueue(r, 0, /*cls=*/"ArchTaskExecutor");
            }
        }
        return CallResult::handled_void();
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// ThreadShadow
// ─────────────────────────────────────────────────────────────────────────
CallResult ThreadShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    // M3 F-THREAD-TICK: record the thread's target Runnable at construction
    // (overloads: (Runnable), (Runnable,String), (ThreadGroup,Runnable,String)
    // [,long] — the Runnable is the FIRST OBJECT_REF arg after `this`).
    if (m == "<init>" && ctx.has_receiver) {
        for (size_t i = 0; i < ctx.args.size(); i++) {
            const auto& a = ctx.args[i];
            if (a.kind == CallContext::Arg::Kind::OBJECT && a.object_id != 0) {
                record_target(ctx.receiver_id, a.object_id);
                break;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "currentThread") {
        // MASTER-TRIAGE: cap-limited identity evidence (Looper.getThread vs
        // Thread.currentThread object ids) — the androidx main-thread law
        // depends on these being the SAME heap object.
        // F-110d (S62+): CURRENT-THREAD IDENTITY LAW — inside a drained
        // run-to-completion thread body, currentThread() returns THAT
        // thread's heap object (AOSP: the thread executing the code);
        // outside one, the main thread singleton (unchanged androidx law).
        uint32_t tid = current_thread_id();
        static thread_local uint64_t tid_log = 0;
        if (tid_log < 8) {
            tid_log++;
            std::cerr << "[THREAD-ID] currentThread -> obj=" << tid
                      << " (class=" << ctx.class_name
                      << (active_drained_thread_ != 0 ? ", drained-body identity)"
                                                      : ", main identity)")
                      << ")" << std::endl;
        }
        return CallResult::handled_object(tid, "Ljava/lang/Thread;");
    }
    if (m == "getName") {
        // [S193-C8] F-C8-185 NAME LAW: per-thread name (setName stores;
        // main answers "main"; unnamed threads answer Thread-<tid>). Was:
        // literal "main" for EVERY thread.
        uint32_t who = ctx.has_receiver ? ctx.receiver_id : main_thread_id_;
        return CallResult::handled_string(thread_name_of(who));
    }
    if (m == "getId") {
        // [S193-C8] F-C8-185 TID LAW: main = 1, monotonic per thread. Was:
        // main tid (1) for EVERY thread.
        uint32_t who = ctx.has_receiver ? ctx.receiver_id : main_thread_id_;
        return CallResult::handled_long(tid_of(who));
    }
    if (m == "getStackTrace") {
        // CAMPAIGN 010 R14 (recovered via UNIFIED_011.1): do NOT handle here —
        // fall through to the engine's real implementation (UC010-STACKTRACE),
        // which materializes actual interpreter frames as StackTraceElement[]
        // so Kotlin Intrinsics' null-check walk terminates at the true caller
        // (fixes the dooz HALT-LOOP livelock in LM1/i;.f). The old null-return
        // made the walk loop forever on out-of-bounds aget-object reads.
        return CallResult::not_handled();
    }
    if (m == "isAlive") {
        // [S193-C8] F-C8-185 LIFECYCLE LAW: a thread whose body ran to
        // completion is TERMINATED — isAlive answers false. Was: literal
        // true forever (the join() pair defect on this line).
        uint32_t who = ctx.has_receiver ? ctx.receiver_id : main_thread_id_;
        return CallResult::handled_bool(!thread_terminated(who));
    }
    if (m == "isDaemon")
        return CallResult::handled_bool(
            thread_daemon_of(ctx.has_receiver ? ctx.receiver_id : 0));
    if (m == "isInterrupted")return CallResult::handled_bool(false);
    if (m == "getPriority") {
        // [S193-C8] F-C8-185 PRIORITY LAW: setPriority stores 1..10;
        // getPriority answers it (NORM_PRIORITY default). Was: no
        // handler — the F-150 family swallowed setPriority and
        // getPriority answered a constant.
        uint32_t who = ctx.has_receiver ? ctx.receiver_id : main_thread_id_;
        return CallResult::handled_int(thread_priority_of(who));
    }
    if (m == "start" || m == "run") {
        // M3 F-THREAD-TICK: deterministic inline execution. If this thread has
        // a recorded target Runnable, queue a pending inline run for the
        // ENGINE to drain immediately after this dispatch (run-to-completion
        // virtual-thread law). Without a recorded target this is a no-op
        // thread (framework bookkeeping object).
        auto it = runnables_.find(ctx.receiver_id);
        if (it != runnables_.end()) {
            pending_starts_.emplace_back(ctx.receiver_id, it->second);
            static thread_local uint64_t start_log = 0;
            if (start_log < 12) {
                start_log++;
                std::cerr << "[THREAD-START] thread_oid=" << ctx.receiver_id
                          << " runnable_oid=" << it->second
                          << " → pending inline run (deterministic law)"
                          << std::endl;
            }
        } else if (ctx.receiver_id != 0) {
            // R-NEW-345 SELF-RUN LAW (generic): Thread SUBCLASSES (kotlinx
            // scheduler Worker, LooperThread, OkHttp threads) override run()
            // and are started with NO Runnable ctor target. AOSP
            // Thread.start() virtual-dispatches to the receiver's own run();
            // queue a SELF-run (thread, thread) so the engine drain invokes
            // the subclass's REAL DEX run() body. No class-name special
            // casing: every Thread subclass shares the law.
            pending_starts_.emplace_back(ctx.receiver_id, ctx.receiver_id);
            static thread_local uint64_t self_log = 0;
            if (self_log < 12) {
                self_log++;
                std::cerr << "[THREAD-START] thread_oid=" << ctx.receiver_id
                          << " (subclass self-run law) → pending inline run"
                          << std::endl;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "interrupt" || m == "join" ||
        m == "yield" || m == "holdsLock" ||
        m == "getContextClassLoader" || m == "setContextClassLoader") {
        // F-150 (S72-W4): "sleep" REMOVED from this no-op family — it was
        // shadowing the real Thread.sleep law (dalvik_engine DEX-bridge:
        // advance the ONE virtual clock + F-110b yield when inside a
        // drained thread body). With the no-op, every app game-loop
        // (while(!done){tick; sleep(T);}) spun at its loop head until the
        // F-084 visit cap (50001 visits) — silent wrongness (§038), first
        // observed on zhangman.github.snake GameMainThread.run.
        // CONT-11 (#387) reconciliation: "get/setUncaughtExceptionHandler"
        // REMOVED the same way — the registry shadow dispatch reaches this
        // family BEFORE the engine's F-NEW-272 law in try_shadow_dispatch,
        // so the handled_void no-op answered the STATIC
        // Thread.getDefaultUncaughtExceptionHandler() with UNSET (probe
        // cont11 F273-A1 null; F273-A3 set-then-get fail) and the app's
        // chained kotlinx fallback NPE'd. The engine-level F-NEW-272 law
        // (default = RuntimeInit$KillApplicationHandler, never null) now
        // receives these calls.
        return CallResult::handled_void();
    }
    // [S193-C8] F-C8-185 CONFIG LAWS (removed from the F-150 no-op
    // family above): setName/setPriority/setDaemon store per-thread
    // state the observables answer back. interrupt/join stay in the
    // family (the wave-8 engine laws own interrupt delivery; join is
    // coherent with the inline-run + termination marking).
    if (m == "setName" && !ctx.args.empty() &&
        ctx.args[0].kind == CallContext::Arg::Kind::STRING) {
        set_thread_name(ctx.receiver_id, ctx.args[0].string_val);
        return CallResult::handled_void();
    }
    if (m == "setPriority" && !ctx.args.empty() &&
        ctx.args[0].kind == CallContext::Arg::Kind::INT) {
        int32_t prio = ctx.args[0].int_val;
        if (prio < 1 || prio > 10) {
            // JDK IllegalArgumentException law (Thread.setPriority).
            CallResult exc;
            exc.handled = true;
            exc.is_exc = true;
            exc.exc_class = "Ljava/lang/IllegalArgumentException;";
            exc.exc_msg = "priority out of range: " +
                          std::to_string(prio);
            return exc;
        }
        set_thread_priority(ctx.receiver_id, prio);
        return CallResult::handled_void();
    }
    if (m == "setDaemon" && !ctx.args.empty()) {
        set_thread_daemon(ctx.receiver_id,
                          ctx.args[0].kind == CallContext::Arg::Kind::INT
                              ? ctx.args[0].int_val != 0
                              : false);
        return CallResult::handled_void();
    }
    if (m == "equals") {
        // [S193-C8] F-C8-185 IDENTITY LAW: JDK Thread.equals compares the
        // heap objects THIS receiver vs the argument. Was: comparison
        // against the main singleton (wrong for every non-main thread).
        uint32_t other = ctx.arg_as_object(0, 0);
        return CallResult::handled_bool(ctx.has_receiver &&
                                        other == ctx.receiver_id);
    }
    if (m == "hashCode") {
        return CallResult::handled_int(static_cast<int32_t>(tid_of(
            ctx.has_receiver ? ctx.receiver_id : main_thread_id_)));
    }
    if (m == "toString") {
        // [S193-C8] F-C8-185: AOSP Thread.toString law —
        // "Thread[" + getName() + "," + getPriority() + "," + group + "]".
        uint32_t who = ctx.has_receiver ? ctx.receiver_id : main_thread_id_;
        std::string s = "Thread[" + thread_name_of(who) + "," +
                        std::to_string(thread_priority_of(who)) + ",main]";
        return CallResult::handled_string(s);
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// LooperShadow
// ─────────────────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────────────────
// RuntimeShadow (F-141 chain, S72-W3): OpenJDK Runtime.java law.
// getRuntime() returns the class-initialized singleton — the SAME
// object_id on every call (identity contract). availableProcessors()
// returns the fixed device-profile core count (deterministic run ×3 law;
// MINIANDROID_CORES env override for controlled probes). Static getRuntime
// arrives with no receiver; instance methods dispatch on the singleton.
// ─────────────────────────────────────────────────────────────────────────
CallResult FragmentManagerShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    // M42 F-NEW-188d — the androidx CANONICAL-layout FM arm. The
    // F-NEW-188 critical intercept answers getSupportFragmentManager with
    // a singleton materialized as the ABSTRACT
    // Landroidx/fragment/app/FragmentManager; (its beginTransaction is
    // abstract — no bytecode; try_recursive_invoke skips it, the super
    // walk reaches Object and never the Impl subclass). For
    // R8-obfuscated layouts the F-NEW-188c realinit aliases the singleton
    // onto the RENAMED concrete class so beginTransaction runs real DEX;
    // for CANONICAL layouts (unobfuscated androidx from AAR-gradle apps,
    // first live face: diceroller #616 DialogFragment.show →
    // manager.beginTransaction() → S186I-STUB null → f141 NPE at the app
    // boundary) the realinit finds no obfuscated signature and skips —
    // the call fell through the shadow (which claimed only the platform
    // Landroid/app/FragmentManager;) into the typed-null stub. LAW: the
    // canonical androidx FragmentManager surface shares the engine's
    // transaction/drain machinery (beginTransaction → the op-record tx →
    // add/commit → the PendingTx queue → the M40/M41 fragment drain —
    // all class-agnostic engine records). Same AOSP contract, canonical
    // descriptor.
    const bool fm_m42_androidx =
        ctx.class_name == "Landroidx/fragment/app/FragmentManager;";
    if (ctx.class_name == "Landroid/app/FragmentManager;" ||
        fm_m42_androidx) {
        if (m == "findFragmentByTag") {
            // F-NEW-304: answer the ACTIVE fragment record by tag (AOSP
            // FragmentManagerImpl.findFragmentByTag walks mActive). Null
            // remains the honest answer before any commit drained.
            const std::string tag = ctx.arg_as_string(0, "");
            for (const auto& r : fragments_) {
                if (!tag.empty() && r.tag == tag && r.frag != 0)
                    return CallResult::handled_object(
                        r.frag, "Landroid/app/Fragment;");
            }
            return CallResult::handled_null();
        }
        if (m == "findFragmentById") {
            const int32_t id = ctx.arg_as_int(0, 0);
            for (const auto& r : fragments_) {
                if (r.frag != 0 && r.container == (uint32_t)id)
                    return CallResult::handled_object(
                        r.frag, "Landroid/app/Fragment;");
            }
            return CallResult::handled_null();
        }
        if (m == "beginTransaction") {
            if (!heap_) return CallResult::not_handled();
            uint32_t tx_id = heap_->allocate("Landroid/app/FragmentTransaction;");
            // AOSP BackStackRecord starts with an EMPTY op list.
            heap_->set_object_int_field(tx_id, "__ftx_n__", 0);
            return CallResult::handled_object(tx_id,
                                              "Landroid/app/FragmentTransaction;");
        }
        if (m == "executePendingTransactions") {
            // AOSP: execPendingActions() runs NOW. The engine consumes the
            // flag at the next lifecycle boundary (same observable order
            // for the host-created window this runtime models).
            set_drain_requested();
            return CallResult::handled_bool(true);
        }
    }
    if (ctx.class_name == "Landroid/app/FragmentTransaction;" ||
        ctx.class_name == "Landroidx/fragment/app/FragmentTransaction;") {
        if (m == "add" || m == "replace" || m == "remove" || m == "hide" ||
            m == "show" || m == "detach" || m == "attach") {
            // BackStackRecord fluent law: every op returns the SAME
            // transaction (this) — object identity is part of the contract.
            // F-NEW-304: the op itself is RECORDED on the tx object:
            //   __ftx_n__                              op count
            //   __ftx_<i>_type__      int              0=add 1=replace
            //                         2=remove 3=hide 4=show 5=detach 6=attach
            //   __ftx_<i>_container__ int              container view id
            //   __ftx_<i>_frag__      ref              Fragment object
            //   __ftx_<i>_tag__       string           optional tag
            // Argument shapes (AOSP BackStackRecord):
            //   add(int, Fragment) / add(int, Fragment, String)
            //   add(Fragment, String) / replace(int, Fragment[, String])
            //   remove/hide/show/detach/attach(Fragment)
            if (!heap_) return CallResult::not_handled();
            if (ctx.has_receiver && ctx.receiver_id != 0) {
                int type = (m == "add") ? 0 : (m == "replace") ? 1
                         : (m == "remove") ? 2 : (m == "hide") ? 3
                         : (m == "show") ? 4 : (m == "detach") ? 5 : 6;
                uint32_t container = 0, frag = 0;
                std::string tag;
                for (size_t i = 0; i < ctx.args.size(); ++i) {
                    const auto& a = ctx.args[i];
                    if (a.kind == CallContext::Arg::Kind::INT)
                        container = (uint32_t)a.int_val;
                    else if (a.kind == CallContext::Arg::Kind::STRING)
                        tag = a.string_val;
                    else if (a.kind == CallContext::Arg::Kind::OBJECT &&
                             a.object_id != 0)
                        frag = a.object_id;
                }
                int n = 0;
                heap_->get_object_int_field(ctx.receiver_id, "__ftx_n__", n);
                if (n < 64) {  // AOSP has no hard cap; bounded for safety
                    const std::string p =
                        "__ftx_" + std::to_string(n) + "_";
                    heap_->set_object_int_field(ctx.receiver_id, p + "type__", type);
                    heap_->set_object_int_field(ctx.receiver_id, p + "container__",
                                                (int32_t)container);
                    if (frag != 0)
                        heap_->set_object_ref_field(ctx.receiver_id, p + "frag__",
                                                    frag, "Landroid/app/Fragment;",
                                                    "", false);
                    if (!tag.empty())
                        heap_->set_object_string_field(ctx.receiver_id, p + "tag__",
                                                       tag);
                    heap_->set_object_int_field(ctx.receiver_id, "__ftx_n__", n + 1);
                }
                return CallResult::handled_object(ctx.receiver_id,
                                                  ctx.class_name);
            }
            return CallResult::handled_void();
        }
        if (m == "commitNow" || m == "commitNowAllowingStateLoss" ||
            m == "commit" || m == "commitAllowingStateLoss") {
            // F-NEW-304 harvest: the op record moves onto the
            // FragmentManager queue; commit()/commitNow() answer the
            // BackStackRecord id (AOSP: mIndex, non-negative).
            if (!heap_) return CallResult::not_handled();
            const bool immediate =
                (m == "commitNow" || m == "commitNowAllowingStateLoss");
            PendingTx tx;
            tx.immediate = immediate;
            tx.id = next_tx_id_++;
            int n = 0;
            if (!heap_->get_object_int_field(ctx.receiver_id, "__ftx_n__", n))
                n = 0;
            for (int i = 0; i < n && i < 64; ++i) {
                const std::string p = "__ftx_" + std::to_string(i) + "_";
                PendingOp op;
                int t = 0, c = 0;
                heap_->get_object_int_field(ctx.receiver_id, p + "type__", t);
                heap_->get_object_int_field(ctx.receiver_id, p + "container__", c);
                op.type = t;
                op.container = (uint32_t)c;
                uint32_t f = 0;
                heap_->get_object_ref_field(ctx.receiver_id, p + "frag__", f);
                op.frag = f;
                heap_->get_object_string_field(ctx.receiver_id, p + "tag__",
                                               op.tag);
                tx.ops.push_back(op);
            }
            // Fragment records registered at COMMIT time (AOSP: the
            // fragment becomes active when the op executes; findFragmentByTag
            // answers after execPendingActions — the engine boundary that
            // consumes this queue runs within the same host event).
            for (const auto& op : tx.ops) {
                if (op.frag != 0 &&
                    (op.type == 0 || op.type == 1)) {  // add / replace
                FragmentRec r;
                r.frag = op.frag;
                r.container = op.container;
                r.tag = op.tag;
                record_fragment(r);
                // Stage 0 = queued; the engine advances __frag_stage__ as
                // lifecycle callbacks fire.
                heap_->set_object_int_field(op.frag, "__frag_stage__", 0);
                heap_->set_object_int_field(op.frag, "__frag_container__",
                                            (int32_t)op.container);
                if (!op.tag.empty())
                    heap_->set_object_string_field(op.frag, "__frag_tag__",
                                                   op.tag);
                }
            }
            committed_.push_back(tx);
            return CallResult::handled_int(tx.id);
        }
    }
    if (ctx.class_name == "Landroid/app/Fragment;") {
        // F-NEW-304 fragment state getters — all answered from the state
        // fields the commit/drain laws maintain on the fragment object.
        if (m == "getTag") {
            std::string tag;
            if (heap_) heap_->get_object_string_field(ctx.receiver_id,
                                                      "__frag_tag__", tag);
            if (tag.empty()) return CallResult::handled_null();
            return CallResult::handled_string(tag);
        }
        if (m == "getId") {
            int32_t c = 0;
            if (heap_) heap_->get_object_int_field(ctx.receiver_id,
                                                   "__frag_container__", c);
            return CallResult::handled_int(c);
        }
        if (m == "getView") {
            uint32_t v = 0;
            if (heap_) heap_->get_object_ref_field(ctx.receiver_id,
                                                   "__frag_view__", v);
            if (v == 0) return CallResult::handled_null();
            return CallResult::handled_object(v, "Landroid/view/View;");
        }
        if (m == "isAdded" || m == "isVisible") {
            int s = 0;
            if (heap_) heap_->get_object_int_field(ctx.receiver_id,
                                                   "__frag_stage__", s);
            return CallResult::handled_bool(s >= 1);
        }
        if (m == "getArguments") {
            uint32_t b = 0;
            if (heap_) heap_->get_object_ref_field(ctx.receiver_id,
                                                   "__frag_args__", b);
            if (b == 0) return CallResult::handled_null();
            return CallResult::handled_object(b, "Landroid/os/Bundle;");
        }
        // ── F-NEW-644 (S235-1, #588 Wave-5 lane): AOSP Fragment.getActivity
        // law — conversations ConversationFragment.setupIme pc=6 NPE: the
        // getter had NO arm → typed-default null → null-receiver NPE. The
        // created-drain already records the host on the fragment object
        // (F-NEW-304: __frag_host__ = the Activity the pending-op drain
        // runs within), so the getter is a pure field read.
        if (m == "getActivity") {
            uint32_t h = 0;
            if (heap_) heap_->get_object_ref_field(ctx.receiver_id,
                                                   "__frag_host__", h);
            if (h == 0) return CallResult::handled_null();
            return CallResult::handled_object(h, "Landroid/app/Activity;");
        }
    }
    return CallResult::not_handled();
}

CallResult RuntimeShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    if (m == "getRuntime") {
        if (!heap_ || runtime_id_ == 0) return CallResult::not_handled();
        return CallResult::handled_object(runtime_id_, "Ljava/lang/Runtime;");
    }
    if (m == "availableProcessors") {
        static const int32_t kCores = []() {
            if (const char* env = std::getenv("MINIANDROID_CORES")) {
                int v = std::atoi(env);
                if (v > 0) return v;
            }
            return 4;  // deterministic device profile
        }();
        return CallResult::handled_int(kCores);
    }
    return CallResult::not_handled();
}

// ── F-NEW-689 (#599, AOSP Looper.java): the drained-worker identity
// mirror. AOSP: Looper.myLooper() returns the CALLING thread's looper —
// null for a thread that never called Looper.prepare(). The engine's
// prepare is the documented no-op, so a drained worker (the app's
// GatherThread body running under the F-110d identity law) owns NO
// looper → myLooper() must answer null, which forces
// Dispatchers.Main.immediate to POST the continuation to the main queue
// instead of running it inline on the worker (the CPU Stats row-data
// crossing: updateUsage must re-render on the main identity, else
// androidx's own main-thread check throws IllegalStateException
// "addObserver must be called on the main thread"). The F-110d state
// lives on the ThreadShadow instance; this TU-local mirror carries the
// same value for the LooperShadow arm (single writer: the setter).
std::atomic<uint32_t> g_f689_active_drained{0};
std::atomic<int64_t> g_f642_sc_park_wake{INT64_MIN};
// F-NEW-868 (S35, #599): the sleep-first resume-skip channel — definition
// (declared in shadow_threading.h). 1 = the NEXT sleep executed by a
// depth-1 drained body is ALREADY ELAPSED (set by run_thread_start_body
// when re-draining a sleep-first-classified body; the sleep arms consume
// it once and return immediately — no park, no clock advance).
std::atomic<int> g_f868_skip_sleep_once{0};
CallResult LooperShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    // M3 FIX-M3-014 (§9 event loop / deterministic time law):
    // SystemClock must read the SAME deterministic virtual clock that the
    // G07 Handler/Looper machinery schedules against. AOSP law:
    //   * elapsedRealtime(): ms since boot incl. deep sleep — the app-visible
    //     monotonic base for absolute-time math (Alarm expiresMs = ERT + N).
    //   * uptimeMillis(): ms since boot excl. deep sleep — no sleep model in
    //     this headless runtime, so it equals elapsedRealtime.
    //   * currentTimeMillis(): epoch wall time — mapped to the virtual clock
    //     with a FIXED base so runs stay byte-identical (no wall clock).
    // Evidence: microtimer v8 Alarm.unpause/update compute
    // expiresMs = elapsedRealtime() + totalSeconds*1000 and compare against
    // elapsedRealtime() each tick; with the bridge returning garbage the
    // math collapsed (nowMs >= expiresMs immediately → alarm expired at
    // tick 1 → Vibration.start instead of the postDelayed countdown).
    // One clock, one authority: Looper scheduling and SystemClock agree.
    // ── F-NEW-817 (ENG-002): android.system.Os.sysconf — bionic contract.
    // DroidTop's sampler (Lb/W0;.c) calls Os.sysconf(OsConstants._SC_PAGESIZE)
    // and Os.sysconf(OsConstants._SC_CLK_TCK) before every statm/rss×pagesize
    // and cpu% computation. Without this law the call missed the dispatch →
    // 0 → mem "0K" rows and Δticks/(elapsed×0) = inf → "inf?" chips.
    // Values mirror the OsConstants synthesis in framework_static_int
    // (engine.cpp F-NEW-817 block): PAGESIZE=39→4096, CLK_TCK=40→100,
    // NPROCESSORS 96/97→4. Unknown name → -1 (bionic EINVAL semantics).
    if (ctx.class_name == "Landroid/system/Os;" && m == "sysconf") {
        int f817_name = ctx.args.empty()
                            ? -1
                            : ctx.arg_as_int(0, -1);  // _SC_* name code
        int f817_val = -1;
        switch (f817_name) {
            case 39: f817_val = 4096; break;              // _SC_PAGESIZE
            case 40: f817_val = 100; break;               // _SC_CLK_TCK
            case 96: case 97: f817_val = 4; break;        // _SC_NPROCESSORS_*
            default: break;                               // bionic: -1
        }
        {
            static thread_local uint64_t f817_log = 0;
            if (f817_log++ < 12)
                std::cerr << "[F-NEW-817-SYSCONF] name=" << f817_name
                          << " -> " << f817_val << std::endl;
        }
        return CallResult::handled_long(f817_val);
    }
    if (ctx.class_name == "Landroid/os/SystemClock;") {
        int64_t now = 0;
        if (registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>())
                // F-NEW-621 (S200 device-clock law): app-visible absolute
                // time = persisted device boot base + local virtual now.
                // The base makes elapsedRealtime monotonic ACROSS runs that
                // share a data-root (AOSP: monotonic since device boot,
                // shared by every process) — microtimer v8 restores its
                // persisted Alarm.expires_ms against the same non-rewinding
                // clock it was written with. Looper scheduling stays on the
                // raw local clock; this is the one offset boundary.
                now = hs->device_now_ms();
        }
        if (m == "elapsedRealtime" || m == "uptimeMillis" ||
            m == "elapsedRealtimeNanos") {
            if (m == "elapsedRealtimeNanos") {
                static const int64_t kNanosPerMs = 1000000LL;
                return CallResult::handled_long(now * kNanosPerMs);
            }
            static thread_local uint64_t sc_log = 0;
            // M3-CLOCK-2 (AG diagnostic): also print the HandlerShadow
            // instance id so clock-authority divergence (multiple shadow
            // instances) becomes visible in the evidence trail. Bounded:
            // diagnostics must never flood a full-corpus run.
            if (sc_log < 24) {
                sc_log++;
                std::cerr << "[M3-CLOCK] SystemClock." << m << " -> " << now
                          << "ms virtual hs=" << (const void*)registry_
                          << std::endl;
            }
            return CallResult::handled_long(now);
        }
        if (m == "currentThreadTimeMillis" || m == "currentTimeMillis") {
            return CallResult::handled_long(now);
        }
        if (m == "sleep") {
            // SystemClock.sleep(ms) — sleeps WITHOUT interrupt handling.
            // Deterministic subset: advance the virtual clock by the
            // requested delta (no wall time, no thread suspension).
            // ── F-NEW-642 (CS-2, #599): WALL-PACING OPTION for resident
            // polling apps. Determinism default: sleep advances ONLY the
            // virtual clock (byte-reproducible goldens). But a resident
            // polling app (jp.takke.cpustats' UsageUpdateService
            // GatherThread: while(active){ execTask();
            // SystemClock.sleep(intervalMs); }) executes as a SPIN loop
            // under the virtual clock — measured ~3,600 execTask
            // cycles/second of interpreter work that starves the
            // main-thread measure/draw pass and floods the heap with
            // per-cycle objects (OOM at the 45 s evidence run).
            // MINIANDROID_WALL_SLEEP=1 opts the run into the DEVICE law
            // instead: the virtual clock still advances (timeline
            // unchanged) AND the host thread sleeps the same delta
            // (bounded at 1 s so a rogue sleep can never freeze a run),
            // matching the real-device polling cadence. Goldens never
            // enable it; interactive/evidence runs may.
            //
            // ── F-NEW-868 (S35, #599): the SLEEP-FIRST RESUME SKIP. The
            // park protocol re-drains a parked body's run() from pc=0; a
            // sleep-first loop (while(r){ sleep(T); work(); }) would
            // re-enter the loop-head sleep BEFORE the work on every
            // resume and never sample (verified: run C, 3 resumes, 0
            // /proc/stat reads). When the engine re-drains a body it
            // classified sleep-first (first park with a bridge-only
            // prefix), it sets g_f868_skip_sleep_once: THIS sleep already
            // elapsed on the virtual clock (wake <= now), so return
            // immediately — no park, no advance — and let the body run
            // its work; the NEXT sleep parks fresh (the new iteration).
            if (miniandroid::framework::g_f868_skip_sleep_once
                    .load(std::memory_order_relaxed) != 0) {
                // Identity law: the skip belongs to ONE resumed body — the
                // oid encoded in the channel must equal THIS body's active
                // drained identity (set by run_thread_start_body), so a
                // nested worker started before the resumed body's own
                // sleep can never steal the skip.
                const int f868_owner =
                    miniandroid::framework::g_f868_skip_sleep_once.load(
                        std::memory_order_relaxed);
                const uint32_t f868_active =
                    miniandroid::framework::g_f689_active_drained.load(
                        std::memory_order_relaxed);
                if (f868_owner == static_cast<int>(f868_active)) {
                    miniandroid::framework::g_f868_skip_sleep_once.store(
                        0, std::memory_order_relaxed);
                    static thread_local uint64_t f868_log = 0;
                    if (f868_log++ < 12)
                        std::cerr << "[F868-SKIP] SystemClock.sleep("
                                  << (ctx.args.empty() ? 0 : ctx.args[0].long_val)
                                  << "ms) elapsed — resume skip (sleep-first body o"
                                  << f868_owner << ")" << std::endl;
                    return CallResult::handled_void();
                }
            }
            static const bool wall_pace =
                std::getenv("MINIANDROID_WALL_SLEEP") != nullptr;
            if (!ctx.args.empty()) {
                int64_t ms = ctx.args[0].long_val;
                // ── F-NEW-642 half-2: the drained-body PARK law ──────────
                // AOSP: SystemClock.sleep == Thread.sleep without
                // interrupts — inside a drained worker body the sleep
                // PARKS the body (wake = now + ms; the boundary owns the
                // clock) exactly like the F-150 Thread.sleep law. Outside
                // drained bodies (main-thread quiescence) the legacy
                // advance law stands. Bounded receipt.
                auto* f642_ts = registry_ ? registry_->find_as<ThreadShadow>()
                                          : nullptr;
                bool f642_drained =
                    f642_ts && f642_ts->current_thread_id() !=
                                   f642_ts->main_thread_id();
                if (f642_drained && ms > 0) {
                    int64_t wake = 0;
                    if (auto* hs = registry_->find_as<HandlerShadow>())
                        wake = hs->virtual_now_ms() + ms;
                    g_f642_sc_park_wake.store(
                        wake ? wake : INT64_MAX,
                        std::memory_order_relaxed);
                    static thread_local uint64_t f642_log = 0;
                    if (f642_log++ < 6)
                        std::cerr << "[F642-SC-PARK] SystemClock.sleep("
                                  << ms << "ms) in drained body → park"
                                  << " (wake=" << wake << ")" << std::endl;
                    return CallResult::handled_void();
                }
                if (auto* hs = registry_ ? registry_->find_as<HandlerShadow>()
                                         : nullptr)
                    hs->advance_virtual(ms < 0 ? 0 : ms);
                if (wall_pace && ms > 0) {
                    int64_t wms = ms > 1000 ? 1000 : ms;
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(wms));
                }
            }
            return CallResult::handled_void();
        }
    }
    if (ctx.class_name == "Landroid/os/Looper;") {
        if (m == "getMainLooper") {
            return CallResult::handled_object(main_looper_id_, "Landroid/os/Looper;");
        }
        if (m == "myLooper") {
            // F-NEW-689: myLooper() is the CALLING thread's looper. A
            // drained body (F-110d active identity != main) owns no
            // looper → null (the engine's prepare is the documented
            // no-op). Bounded receipt for the acceptance evidence.
            bool f689_is_main = g_f689_active_drained.load(
                                    std::memory_order_relaxed) == 0;
            static thread_local uint64_t f689_log = 0;
            if (!f689_is_main && f689_log < 4) {
                ++f689_log;
                std::cerr << "[F689-MYLOOPER] null (drained worker has no"
                          << " looper)" << std::endl;
            }
            return f689_is_main
                       ? CallResult::handled_object(main_looper_id_,
                                                    "Landroid/os/Looper;")
                       : CallResult::handled_null();
        }
        if (m == "getThread") {
            // Critical identity contract: Looper.getThread() must return
            // the SAME object_id as Thread.currentThread(). The bridge
            // binds this id at startup via bind_to_thread().
            uint32_t tid = bound_thread_id_;
            if (tid == 0 && heap_) {
                // Lazy bind: ask the heap for the main Thread singleton.
                tid = heap_->get_or_create("Ljava/lang/Thread;");
                bound_thread_id_ = tid;
            }
            static thread_local uint64_t gt_log = 0;
            if (gt_log < 8) {
                gt_log++;
                std::cerr << "[THREAD-ID] Looper.getThread -> obj=" << tid
                          << " main_looper=" << main_looper_id_ << std::endl;
            }
            return CallResult::handled_object(tid, "Ljava/lang/Thread;");
        }
        if (m == "getQueue" || m == "myQueue") {
            return CallResult::handled_object(main_queue_id_, "Landroid/os/MessageQueue;");
        }
        if (m == "prepare" || m == "loop" || m == "prepareMainLooper" ||
            m == "quit" || m == "quitSafely") {
            return CallResult::handled_void();
        }
        if (m == "isCurrentThread") {
            return CallResult::handled_bool(true);
        }
        if (m == "getMainLooperId" || m == "toString" || m == "dump") {
            return CallResult::handled_void();
        }
    }
    if (ctx.class_name == "Landroid/os/MessageQueue;") {
        // MessageQueue — no real implementation needed.
        if (m == "<init>" || m == "quit" || m == "enqueueMessage" ||
            m == "removeMessages" || m == "hasMessages") {
            return CallResult::handled_void();
        }
        if (m == "next" || m == "pollOnce") {
            // No real messages — return null. Engine's null check will exit
            // Looper.loop() immediately if a real loop is reached.
            return CallResult::handled_null();
        }
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// HandlerShadow
// ─────────────────────────────────────────────────────────────────────────
uint32_t HandlerShadow::extract_runnable(const CallContext& ctx, size_t arg_idx) {
    if (arg_idx >= ctx.args.size()) return 0;
    const auto& a = ctx.args[arg_idx];
    if (a.kind == CallContext::Arg::Kind::OBJECT)  return a.object_id;
    if (a.kind == CallContext::Arg::Kind::NULL_REF) return 0;
    return 0;
}

void HandlerShadow::enqueue(uint32_t runnable_id, int64_t delay_ms,
                            const std::string& cls) {
    enqueue_tokened(runnable_id, delay_ms, cls, /*token_id=*/0);
}

// F-NEW-776a (#721, M29 re-derivation): Handler.sendMessage /
// sendEmptyMessage / Message.sendToTarget — a MESSAGE rides the ONE
// deterministic MessageQueue under the same (when, FIFO) law as posts
// (AOSP: one MessageQueue per Looper; posts ARE messages under the hood).
// The engine's drain routes is_message entries to the handleMessage law
// (AOSP Handler.dispatchMessage) instead of the Runnable run() path.
bool HandlerShadow::enqueue_message(uint32_t msg_id, int64_t delay_ms,
                                    const std::string& origin) {
    if (msg_id == 0) return false;
    QueuedRunnable q;
    q.runnable_id = msg_id;   // the Message's heap object_id
    q.enqueue_seq = next_seq_++;
    q.ready_at_ms = virtual_now_ms_ + delay_ms;  // deterministic Looper time
    q.runnable_class = origin;
    q.is_message = true;
    queue_.push_back(std::move(q));
    std::cerr << "[F-NEW-776] message id=" << msg_id
              << " enqueued (delay=" << delay_ms << "ms, ready_at="
              << virtual_now_ms_ + delay_ms << "ms virtual, origin=" << origin
              << ")" << std::endl;
    return true;
}

// F-C4-593 (W10): executor-delivered task — the queue entry carries the
// DELIVERY THREAD identity (0 = main stays the Handler.post default).
void HandlerShadow::enqueue_on_thread(uint32_t runnable_id, int64_t delay_ms,
                                      const std::string& cls,
                                      uint32_t thread_id) {
    if (runnable_id == 0) return;
    QueuedRunnable q;
    q.runnable_id = runnable_id;
    q.enqueue_seq = next_seq_++;
    q.ready_at_ms = virtual_now_ms_ + delay_ms;
    q.runnable_class = cls;
    q.token_id = 0;
    q.delivery_thread_id = thread_id;
    queue_.push_back(std::move(q));
    std::cerr << "[F-C4-593] Executor task id=" << runnable_id
              << " enqueued on thread o" << thread_id
              << " (delay=" << delay_ms << "ms)" << std::endl;
}

void HandlerShadow::enqueue_tokened(uint32_t runnable_id, int64_t delay_ms,
                                    const std::string& cls,
                                    uint32_t token_id) {
    if (runnable_id == 0) return;
    QueuedRunnable q;
    q.runnable_id = runnable_id;
    q.enqueue_seq = next_seq_++;
    // Deterministic Looper time: ready at (virtual now + delay). No wall
    // clock anywhere — the same APK + the same command produce the same
    // schedule on every run and every platform.
    q.ready_at_ms = virtual_now_ms_ + delay_ms;
    q.runnable_class = cls;
    q.token_id = token_id;
    queue_.push_back(std::move(q));
    std::cerr << "[QUEUE] Runnable id=" << runnable_id
              << " enqueued (delay=" << delay_ms << "ms"
              << ", ready_at=" << q.ready_at_ms << "ms virtual"
              << ", queue_depth=" << queue_.size()
              << (token_id ? (", token=" + std::to_string(token_id)) : "")
              << (cls.empty() ? "" : (", source=" + cls))
              << ")" << std::endl;
}

// [S193-C8] F-C8-181 — anchored enqueue (base + delay): the
// CountDownTimer chain re-posts its next tick at its OWN beat + interval
// (AOSP live-Looper semantics), never at the possibly idle-settle-jumped
// now. Deterministic: same inputs → same schedule.
void HandlerShadow::enqueue_from(uint32_t runnable_id, int64_t base_ms,
                                 int64_t delay_ms, const std::string& cls) {
    if (runnable_id == 0) return;
    QueuedRunnable q;
    q.runnable_id = runnable_id;
    q.enqueue_seq = next_seq_++;
    q.ready_at_ms = base_ms + (delay_ms < 0 ? 0 : delay_ms);
    q.runnable_class = cls;
    q.token_id = 0;
    queue_.push_back(std::move(q));
    std::cerr << "[QUEUE] Runnable id=" << runnable_id
              << " enqueued FROM base=" << base_ms << "ms"
              << " (delay=" << delay_ms << "ms"
              << ", ready_at=" << q.ready_at_ms << "ms virtual"
              << ", queue_depth=" << queue_.size()
              << (cls.empty() ? "" : (", source=" + cls))
              << ")" << std::endl;
}

// R500 ROOT-PFQ-ORDER — AOSP Handler.sendMessageAtFrontOfQueue:
//   public final boolean sendMessageAtFrontOfQueue(Message msg) {
//       return enqueueMessage(queue, msg, 0);   // when = 0
//   }
// The message is enqueued with when=0: always due, and the queue's
// (ready_at, seq) ordering places it BEFORE every message with a real
// deadline — the front-post jumps already-posted work. Deterministic:
// no wall clock, and FIFO among multiple front-posts (documented subset).
void HandlerShadow::enqueue_front(uint32_t runnable_id,
                                  const std::string& cls) {
    if (runnable_id == 0) return;
    QueuedRunnable q;
    q.runnable_id = runnable_id;
    q.enqueue_seq = next_seq_++;
    q.from_front = true;
    q.ready_at_ms = 0;
    q.runnable_class = cls;
    q.token_id = 0;
    queue_.push_back(std::move(q));
    std::cerr << "[QUEUE] Runnable id=" << runnable_id
              << " enqueued FRONT-OF-QUEUE (when=0, ready_at=0ms virtual"
              << ", queue_depth=" << queue_.size()
              << (cls.empty() ? "" : (", source=" + cls))
              << ")" << std::endl;
}

// AOSP removeCallbacksAndMessages(token) for a non-null token: identity
// match against Message.obj. Token 0 (no token) is handled by remove_all.
size_t HandlerShadow::remove_by_token(uint32_t token_id) {
    if (token_id == 0) return remove_all();
    size_t removed = 0;
    auto it = queue_.begin();
    while (it != queue_.end()) {
        if (it->token_id == token_id) {
            it = queue_.erase(it);
            removed++;
        } else {
            ++it;
        }
    }
    return removed;
}

bool HandlerShadow::has_due_at(int64_t now_ms) const {
    // M3 F-ROOM-CHAIN: read-only twin of drain_ready's due test.
    for (const auto& q : queue_)
        if (q.ready_at_ms <= now_ms) return true;
    return false;
}

int64_t HandlerShadow::next_ready_ms() const {
    // M3 FINDING-009: earliest `when` in the queue — the poll-timeout
    // target of AOSP MessageQueue.next(). The drain loop fast-forwards the
    // deterministic virtual clock by exactly (next_ready - now) when no
    // entry is due at the current instant, mirroring
    // nativePollOnce(nextPollTimeoutMillis) with zero wall-clock input.
    int64_t best = std::numeric_limits<int64_t>::max();
    for (const auto& q : queue_)
        if (q.ready_at_ms < best) best = q.ready_at_ms;
    return best;
}

void HandlerShadow::settle() {
    // F-NEW-202 SETTLE-TIME LAW (idle-settle honesty): the idle-settle
    // jump must land on the FARTHEST pending entry's ready time — "every
    // pending entry is now due" — never on now+1e9. The old unconditional
    // +1000000000LL left the ONE virtual clock (shared by the Scroller/
    // GestureDetectorShadow now-fns and the F-150 Thread.sleep wake law)
    // 11.5 days in the future after every settle point: scroll
    // animations self-finish (progress = (now-start)/duration saturates),
    // cross-settle gesture intervals (double-tap timeout) never reopen.
    // Same drain set (max(ready_at) makes every pending entry due by
    // construction), but the clock stays on a real work boundary.
    // Empty queue → no jump (nothing to make due).
    int64_t farthest = std::numeric_limits<int64_t>::min();
    for (const auto& q : queue_)
        if (q.ready_at_ms > farthest) farthest = q.ready_at_ms;
    if (farthest != std::numeric_limits<int64_t>::min() &&
        farthest > virtual_now_ms_)
        virtual_now_ms_ = farthest;
}

void HandlerShadow::advance_virtual(int64_t delta_ms) {
    if (delta_ms < 0) delta_ms = 0;
    virtual_now_ms_ += delta_ms;
}

size_t HandlerShadow::drain_ready(std::vector<uint32_t>* out_drained) {
    // F-C4-593 (W10): identity-preserving facade — the single drain law
    // below (drain_ready_ex) carries the delivery thread; the legacy
    // vector<uint32_t> callers keep their exact contract.
    if (!out_drained) return 0;
    std::vector<std::pair<uint32_t, uint32_t>> pairs;
    size_t n = drain_ready_ex(&pairs);
    out_drained->clear();
    out_drained->reserve(pairs.size());
    for (auto& p : pairs) out_drained->push_back(p.first);
    return n;
}

size_t HandlerShadow::drain_ready_ex(
    std::vector<std::pair<uint32_t, uint32_t>>* out_drained) {
    if (!out_drained) return 0;
    // AOSP Handler/Looper model, made deterministic through the virtual
    // clock: a message fires when the Looper time reaches its ready time.
    // Entries posted with delay=0 (or whose delay has already elapsed on
    // the virtual clock) are dispatched in FIFO order; entries scheduled
    // for a later virtual time remain queued until a future gate advances
    // the clock (e.g. --frames time-driven capture, one advance per frame).
    //
    // The historical behavior ("drain everything immediately") is exactly
    // what an idle-settle point produces on the new model: settle() jumps
    // the clock far into the future, making every entry posted so far due.
    // EXP-088's acceptance law is therefore preserved verbatim:
    //   post(A), post(B), postDelayed(C,400), removeCallbacks(B), drain → A, C
    // FIND-G07-003 (fixed): the drain was HEAD-GATED FIFO — it stopped at
    // the first not-yet-due entry, so a due message queued behind a
    // longer-delay message NEVER fired. AOSP law (MessageQueue.next):
    // messages dispatch in (when, enqueue order) — insertion position is
    // irrelevant; the earliest-`when` due message runs first.
    size_t drained = 0;
    std::vector<size_t> due_idx;
    for (size_t i = 0; i < queue_.size(); ++i)
        if (queue_[i].ready_at_ms <= virtual_now_ms_) due_idx.push_back(i);
    if (due_idx.empty()) return 0;
    // [S193-C8] F-C8-181: fresh drain batch — record each popped entry's
    // SCHEDULED ready time so the dispatch layer (CountDownTimer law)
    // computes countdowns against the beat, not the jumped clock.
    drained_due_.clear();
    // R500 ROOT-PFQ-ORDER: within the same ready time, a front-of-queue
    // message (AOSP when=0 law) precedes normally-posted work.
    std::stable_sort(due_idx.begin(), due_idx.end(),
                     [&](size_t a, size_t b) {
                         if (queue_[a].ready_at_ms != queue_[b].ready_at_ms)
                             return queue_[a].ready_at_ms < queue_[b].ready_at_ms;
                         if (queue_[a].from_front != queue_[b].from_front)
                             return queue_[a].from_front;  // front first
                         return queue_[a].enqueue_seq < queue_[b].enqueue_seq;
                     });
    std::vector<QueuedRunnable> taken;
    taken.reserve(due_idx.size());
    for (size_t i : due_idx) taken.push_back(std::move(queue_[i]));
    // Erase the taken slots (descending index order keeps offsets valid).
    std::sort(due_idx.begin(), due_idx.end(), std::greater<size_t>());
    for (size_t i : due_idx) queue_.erase(queue_.begin() + static_cast<long>(i));
    for (auto& q : taken) {
        out_drained->emplace_back(q.runnable_id, q.delivery_thread_id);
        drained_due_[q.runnable_id] = q.ready_at_ms;
        std::cerr << "[QUEUE] Runnable id=" << q.runnable_id
                  << " dequeued (ready_at=" << q.ready_at_ms
                  << "ms <= now=" << virtual_now_ms_ << "ms virtual"
                  << (q.delivery_thread_id
                          ? (", thread=o" +
                             std::to_string(q.delivery_thread_id))
                          : ", thread=main")
                  << ")" << std::endl;
        drained++;
    }
    return drained;
}

// EXP-088 Phase F: Real removeCallbacks implementation.
// Previously this was a no-op stub — removeCallbacks(R) was acknowledged
// but did nothing. Now it actually removes matching Runnables from the
// queue. This is necessary for the user's Phase F acceptance scenario:
//   post(A), post(B), postDelayed(C), removeCallbacks(B), drain → A, C
//
// Returns the number of Runnables removed.
size_t HandlerShadow::remove_callbacks(uint32_t runnable_id) {
    if (runnable_id == 0) return 0;
    size_t removed = 0;
    auto it = queue_.begin();
    while (it != queue_.end()) {
        if (it->runnable_id == runnable_id) {
            std::cerr << "[QUEUE] Runnable id=" << runnable_id
                      << " removed (was at depth=" << std::distance(queue_.begin(), it)
                      << ")" << std::endl;
            it = queue_.erase(it);
            removed++;
        } else {
            ++it;
        }
    }
    return removed;
}

// EXP-088 Phase F: removeCallbacksAndMessages(null) — clear entire queue.
size_t HandlerShadow::remove_all() {
    size_t n = queue_.size();
    std::cerr << "[QUEUE] Clearing " << n << " queued Runnables" << std::endl;
    queue_.clear();
    return n;
}

CallResult HandlerShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;

    if (ctx.class_name == "Landroid/os/Handler;") {
        // M4 F-029a — Handler.createAsync(Looper) hidden static API.
        // AndroidX HandlerCompat.createAsync (X1/h in dooz's R8 graph)
        // reflects exactly this method on API >= 28 to build the main
        // async Handler for the Recomposer's effect dispatcher. AOSP law
        // (Handler.java): createAsync(looper) returns a Handler bound to
        // the given looper with asynchronous-message semantics. The engine
        // runs one deterministic main Looper, so the singleton main
        // Handler IS the createAsync result (identity preserved across
        // calls — the androidx clinit caches it anyway).
        if (m == "createAsync") {
            return CallResult::handled_object(main_handler_id_,
                                              "Landroid/os/Handler;");
        }
        if (m == "<init>") {
            // Handler() and Handler(Looper) and Handler(Callback) — no-op,
            // the heap object already exists (allocated by new-instance).
            return CallResult::handled_void();
        }
        if (m == "post") {
            uint32_t r = extract_runnable(ctx, 0);
            if (r == 0) return CallResult::handled_bool(false);
            enqueue(r, 0, /*cls=*/"");
            return CallResult::handled_bool(true);
        }
        if (m == "postAtFrontOfQueue") {
            // R500 ROOT-PFQ-ORDER: front-of-queue insertion (AOSP when=0
            // law) — the runnable drains BEFORE already-posted work.
            uint32_t r = extract_runnable(ctx, 0);
            if (r == 0) return CallResult::handled_bool(false);
            enqueue_front(r, /*cls=*/"");
            return CallResult::handled_bool(true);
        }
        if (m == "postDelayed") {
            uint32_t r = extract_runnable(ctx, 0);
            if (r == 0) return CallResult::handled_bool(false);
            // FINDING-004 (M3 F-ROOM-CHAIN): two AOSP overloads exist.
            //   public  postDelayed(Runnable r, long delayMillis)
            //   hidden  postDelayed(Runnable r, Object token, long delayMillis)
            //           (Handler.java: sendMessageDelayed(obtainMessage(r, token), delay))
            // Real demand: MicroTimer v8's K/e.b tick loop posts with the
            // token form (token = boxed expires Long) and cancels the old
            // tick with removeCallbacksAndMessages(oldToken). Reading
            // args[1].long_val on the token form treated the token object
            // id as the delay and the tick was never scheduled correctly.
            if (ctx.args.size() >= 3 &&
                (ctx.args[1].kind == CallContext::Arg::Kind::OBJECT ||
                 ctx.args[1].kind == CallContext::Arg::Kind::NULL_REF) &&
                ctx.args[2].kind == CallContext::Arg::Kind::LONG) {
                uint32_t token = extract_runnable(ctx, 1);
                int64_t delay = ctx.args[2].long_val;
                enqueue_tokened(r, delay, /*cls=*/"", token);
            } else {
                int64_t delay = ctx.args.size() >= 2 ? ctx.args[1].long_val : 0;
                enqueue(r, delay, /*cls=*/"");
            }
            return CallResult::handled_bool(true);
        }
        // [S192-C8] F-C8-163 — Handler.postAtTime (absolute-uptime law).
        // AOSP (Handler.java): postAtTime(r, uptimeMillis) and
        // postAtTime(r, Object token, uptimeMillis) enqueue at the
        // ABSOLUTE uptimeMillis instant (SystemClock.uptimeMillis clock).
        // Engine: the absolute when converts to a RELATIVE delay against
        // the deterministic virtual clock (delay = max(0, when - now));
        // the token form rides enqueue_tokened (FINDING-004 shape).
        // klondike consumes it (4 sites, decode evidence); before this
        // law the call fell through unhandled.
        if (m == "postAtTime") {
            uint32_t r = extract_runnable(ctx, 0);
            if (r == 0) return CallResult::handled_bool(false);
            const bool token_form = ctx.args.size() >= 3;
            const int64_t when_idx = token_form ? 2 : 1;
            int64_t when = 0;
            if (ctx.args.size() > static_cast<size_t>(when_idx) &&
                ctx.args[when_idx].kind == CallContext::Arg::Kind::LONG)
                when = ctx.args[when_idx].long_val;
            else if (ctx.args.size() > static_cast<size_t>(when_idx))
                when = ctx.args[when_idx].int_val;
            int64_t now = virtual_now_ms();
            int64_t delay = when - now;
            if (delay < 0) delay = 0;  // past when: fire on the next drain
            if (token_form &&
                (ctx.args[1].kind == CallContext::Arg::Kind::OBJECT ||
                 ctx.args[1].kind == CallContext::Arg::Kind::NULL_REF)) {
                uint32_t token = extract_runnable(ctx, 1);
                enqueue_tokened(r, delay, /*cls=*/"", token);
            } else {
                enqueue(r, delay, /*cls=*/"");
            }
            std::cerr << "[QUEUE] postAtTime r=" << r << " when=" << when
                      << " now=" << now << " delay=" << delay << "ms"
                      << std::endl;
            return CallResult::handled_bool(true);
        }
        if (m == "removeCallbacks" || m == "removeMessages" || m == "hasMessages" || m == "hasCallbacks") {
            // EXP-088 Phase F: removeCallbacks(Runnable) — actually remove
            // matching Runnables from the queue. Previously this was a no-op.
            uint32_t r = extract_runnable(ctx, 0);
            if (r != 0) {
                size_t removed = remove_callbacks(r);
                std::cerr << "[QUEUE] removeCallbacks(runnable=" << r
                          << ") removed " << removed << " entries" << std::endl;
            }
            return CallResult::handled_void();
        }
        if (m == "removeCallbacksAndMessages") {
            // AOSP law (Handler.removeCallbacksAndMessages(Object token)):
            //   token == null → remove EVERY pending post;
            //   token != null → remove only posts riding that token object
            //                   (identity — Message.obj == token).
            // MicroTimer's pause/cancel path calls this with the boxed
            // expires Long of one timer while OTHER timers' pending ticks
            // must survive, so the old always-clear-all behavior was
            // observably wrong for multi-timer apps.
            uint32_t token = extract_runnable(ctx, 0);
            size_t removed = 0;
            if (token == 0) {
                removed = remove_all();
            } else {
                removed = remove_by_token(token);
            }
            std::cerr << "[QUEUE] removeCallbacksAndMessages(token="
                      << (token == 0 ? "null" : std::to_string(token))
                      << ") removed " << removed << " entries" << std::endl;
            return CallResult::handled_void();
        }
        if (m == "getLooper") {
            // Return the main Looper singleton (not strictly correct if
            // this Handler was created with a worker Looper, but we have
            // only one Looper in the model).
            if (heap_) {
                uint32_t lid = heap_->get_or_create("Landroid/os/Looper;");
                return CallResult::handled_object(lid, "Landroid/os/Looper;");
            }
            return CallResult::handled_null();
        }
        if (m == "sendEmptyMessage" || m == "sendMessage" ||
            m == "sendMessageDelayed" || m == "sendMessageAtTime" ||
            m == "sendEmptyMessageDelayed" || m == "sendEmptyMessageAtTime") {
            // F-NEW-776a (#721, M29 re-derivation) — the REAL message law.
            // The previous body was `return handled_bool(true);` — a claim
            // with NOTHING enqueued: the exact silent no-op #721 was filed
            // for (TetrisCtrl's gravity: sendEmptyMessageDelayed(0, gap)
            // answered true, the queue stayed empty, handleMessage never
            // ran, the piece froze). AOSP law: every send* ends at
            // enqueueMessage → msg.target = this → TRUE; sendEmptyMessage*
            // build the Message (obtain sugar, what field); *Delayed rides
            // the delay; *AtTime converts the ABSOLUTE uptime to
            // max(0, when - now) on the deterministic virtual clock. The
            // drain side (ExecutionEngine::invoke_handler_runnable) routes
            // Message entries to handleMessage on the target's class.
            if (!heap_) return CallResult::handled_bool(false);
            const bool empty776 =
                m.rfind("sendEmptyMessage", 0) == 0;
            uint32_t msg776 = 0;
            if (!empty776) {
                // the caller's Message: the first OBJECT arg whose class
                // is a Message (never the Handler receiver).
                for (const auto& a : ctx.args) {
                    if (a.kind == CallContext::Arg::Kind::OBJECT &&
                        a.object_id != 0 &&
                        a.object_class.find("Message") !=
                            std::string::npos) {
                        msg776 = a.object_id;
                        break;
                    }
                }
                if (msg776 == 0) {
                    for (const auto& a : ctx.args) {
                        if (a.kind == CallContext::Arg::Kind::OBJECT &&
                            a.object_id != 0 &&
                            a.object_id != ctx.receiver_id) {
                            msg776 = a.object_id;
                            break;
                        }
                    }
                }
            } else {
                int32_t what776 = 0;
                for (const auto& a : ctx.args) {
                    if (a.kind == CallContext::Arg::Kind::INT) {
                        what776 = a.int_val;
                        break;
                    }
                    if (a.kind == CallContext::Arg::Kind::LONG) {
                        what776 = (int32_t)a.long_val;
                        break;
                    }
                }
                msg776 = heap_->allocate("Landroid/os/Message;");
                if (msg776 != 0)
                    heap_->set_object_int_field(msg776, "__what__",
                                                what776);
            }
            if (msg776 == 0) {
                // AOSP sendMessage(null) NPEs; answer FALSE loudly.
                std::cerr << "[F-NEW-776] Handler." << m
                          << " null message → false (AOSP NPE law)"
                          << std::endl;
                return CallResult::handled_bool(false);
            }
            // AOSP enqueueMessage: msg.target = this.
            heap_->set_object_ref_field(
                msg776, "__target__", ctx.receiver_id,
                ctx.class_name.empty() ? "Landroid/os/Handler;"
                                       : ctx.class_name,
                "", false);
            // Delay extraction: the FIRST numeric arg at/after the empty
            // forms' `what` (skip=1) / the message forms' msg (skip=0).
            // sendEmptyMessage(what): what alone → delay 0 (the FIRST
            // implementation's "last INT" read mistook what for a delay).
            int64_t delay776 = 0;
            {
                const size_t skip776 = empty776 ? 1 : 0;
                size_t seen776 = 0;
                for (const auto& a : ctx.args) {
                    if (a.kind == CallContext::Arg::Kind::LONG) {
                        if (seen776 >= skip776) {
                            delay776 = a.long_val;
                            break;
                        }
                        ++seen776;
                    } else if (a.kind == CallContext::Arg::Kind::INT) {
                        if (seen776 >= skip776)
                            delay776 =
                                a.int_val;  // keep the LAST int at/after
                                            // skip (INT-encoded delay)
                        ++seen776;
                    }
                }
            }
            if (m == "sendMessageAtTime" || m == "sendEmptyMessageAtTime") {
                // absolute uptime → relative delay (clamped at 0).
                const int64_t now776 = virtual_now_ms();
                delay776 = delay776 - now776;
                if (delay776 < 0) delay776 = 0;
            }
            enqueue_message(msg776, delay776,
                            "Landroid/os/Handler;." + m);
            return CallResult::handled_bool(true);
        }
        if (m == "obtainMessage") {
            // [S191-C8] F-C8-144b — AOSP law (Handler.java): obtainMessage()
            // RETURNS A REAL MESSAGE with msg.target = this. The old
            // handled_bool(true) answered a boolean for an
            // object-returning method — the caller's `msg` register then
            // carried no heap object, and Message.sendToTarget /
            // setAsynchronous / isAsynchronous had nothing to operate on
            // (probe face: message_async_send NPE). Overloads:
            //   () / (what) / (what, obj) / (what, arg1, arg2) /
            //   (what, arg1, arg2, obj)
            if (!heap_) return CallResult::handled_bool(true);
            uint32_t msg_id = heap_->allocate("Landroid/os/Message;");
            heap_->set_object_ref_field(msg_id, "__target__",
                                        ctx.receiver_id, ctx.class_name, "",
                                        false);
            // AOSP Message.obtain(h, what, obj...) argument binding.
            size_t ai = 0;  // args[0] = receiver (engine arg shift)
            auto arg_at = [&](size_t i) -> const CallContext::Arg* {
                return (ctx.args.size() > i) ? &ctx.args[i] : nullptr;
            };
            if (const CallContext::Arg* a = arg_at(1)) {
                if (a->kind == CallContext::Arg::Kind::INT)
                    heap_->set_object_int_field(msg_id, "__what__", a->int_val);
            }
            if (const CallContext::Arg* a = arg_at(2)) {
                if (a->kind == CallContext::Arg::Kind::OBJECT && a->object_id)
                    heap_->set_object_ref_field(msg_id, "__obj__", a->object_id,
                                                a->object_class, "", false);
            }
            if (const CallContext::Arg* a = arg_at(3)) {
                if (a->kind == CallContext::Arg::Kind::INT)
                    heap_->set_object_int_field(msg_id, "__arg1__", a->int_val);
            }
            if (const CallContext::Arg* a = arg_at(4)) {
                if (a->kind == CallContext::Arg::Kind::INT)
                    heap_->set_object_int_field(msg_id, "__arg2__", a->int_val);
            }
            std::cerr << "[C8-MSG] obtainMessage handler=o" << ctx.receiver_id
                      << " → msg=o" << msg_id << " (target bound, AOSP law)"
                      << std::endl;
            return CallResult::handled_object(msg_id, "Landroid/os/Message;");
        }
        if (m == "toString") return CallResult::handled_string("Handler");
    }

    if (ctx.class_name == "Lorg/telegram/messenger/AndroidUtilities;") {
        // Telegram-specific UI scheduling wrappers.
        // EXP-071 Phase 8: handle BOTH overloads:
        //   * runOnUIThread(Runnable)             — delay=0
        //   * runOnUIThread(Runnable, long delay) — delay=arg[1]
        // The animateProgress() and lambda$onConfirm$1() callers use the
        // 2-arg overload with delays of 400ms and 150ms respectively.
        // Without honoring the delay, the runnables would all drain at once,
        // which is actually fine for our deterministic runtime — but we
        // still respect the relative ordering by capturing the delay
        // timestamp so future code that drains incrementally works correctly.
        if (m == "runOnUIThread" || m == "executeOnUIThread") {
            uint32_t r = extract_runnable(ctx, 0);
            // EXP-071: handle (Runnable, long) overload — read delay from
            // ctx.args[1].long_val. The single-arg form passes delay=0.
            int64_t delay = 0;
            if (ctx.args.size() >= 2) {
                // The second arg can be either a LONG (delay) or an OBJECT
                // (some overloads pass a second Runnable as a continuation).
                if (ctx.args[1].kind == CallContext::Arg::Kind::LONG) {
                    delay = ctx.args[1].long_val;
                } else if (ctx.args[1].kind == CallContext::Arg::Kind::INT) {
                    delay = static_cast<int64_t>(ctx.args[1].int_val);
                }
            }
            if (r == 0) return CallResult::handled_void();
            int64_t delay_ms = 0;
            if (ctx.args.size() >= 2) {
                // The second argument is the delay (J = long).
                // dalvik_value_to_arg stores it as long_val.
                delay_ms = ctx.args[1].long_val;
            }
            // CONT-47 T4 (F-NEW-567 family, env-gated): the 8 stuck
            // telegram runnables sit at ready_at=1080040ms — 4 of them
            // enqueued with delay=240010ms from this bridge. Witness the
            // caller so the D5/T5 fix can name the scheduling site.
            // Bounded 32, prints only for delays > 1000ms.
            {
                static thread_local uint64_t t4_n = 0;
                if (delay_ms > 1000 && t4_n < 32) {
                    ++t4_n;
                    std::cerr << "[T4-QUEUE] AndroidUtilities."
                              << m << " delay=" << delay_ms
                              << "ms caller=" << ctx.caller
                              << " runnable_id=" << r << std::endl;
                }
            }
            enqueue(r, delay_ms, /*cls=*/"AndroidUtilities");
            return CallResult::handled_void();
        }
        if (m == "cancelRunOnUIThread") {
            // Remove a Runnable from the queue by object_id.
            uint32_t r = extract_runnable(ctx, 0);
            if (r != 0) {
                std::deque<QueuedRunnable> kept;
                while (!queue_.empty()) {
                    auto q = std::move(queue_.front()); queue_.pop_front();
                    if (q.runnable_id != r) kept.push_back(std::move(q));
                }
                queue_ = std::move(kept);
            }
            return CallResult::handled_void();
        }
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// IntentShadow
// ─────────────────────────────────────────────────────────────────────────
std::shared_ptr<IntentShadow::PendingIntent> IntentShadow::get_or_create_intent(uint32_t object_id) {
    auto it = intents_.find(object_id);
    if (it != intents_.end()) return it->second;
    auto p = std::make_shared<PendingIntent>();
    intents_[object_id] = p;
    return p;
}

CallResult IntentShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    // ── CODER7 WAVE-12: the Intent factory statics (AOSP Intent.java,
    // android-14 source-verified) ────────────────────────────────────────
    // makeMainActivity(ComponentName): new Intent(ACTION_MAIN) +
    // setComponent(mainActivity) + addCategory(CATEGORY_LAUNCHER).
    // makeRestartActivityTask(ComponentName): makeMainActivity +
    // FLAG_ACTIVITY_NEW_TASK | FLAG_ACTIVITY_CLEAR_TASK — "Make an Intent
    // that can be used to relaunch the activity's task in its root
    // state" (the launcher/notifications restart law). Both are STATIC:
    // no receiver — a fresh Intent heap object + the IntentShadow
    // record, exactly the state every instance-side Intent law reads.
    if (m == "makeMainActivity" || m == "makeRestartActivityTask") {
        if (!heap_) return CallResult::not_handled();
        uint32_t c7_ni = heap_->get_or_create("Landroid/content/Intent;");
        auto c7_pi = get_or_create_intent(c7_ni);
        c7_pi->action = "android.intent.action.MAIN";  // AOSP ACTION_MAIN
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            // Arg 0: the ComponentName heap object (mPackage/mClass, the
            // F-116 field convention the engine's PM laws also read).
            std::string c7_pk, c7_cl;
            heap_->get_object_string_field(ctx.args[0].object_id,
                                           "mPackage", c7_pk);
            heap_->get_object_string_field(ctx.args[0].object_id,
                                           "mClass", c7_cl);
            if (!c7_pk.empty()) c7_pi->component_package = c7_pk;
            if (!c7_cl.empty()) c7_pi->component_class = c7_cl;
        }
        c7_pi->categories.push_back(
            "android.intent.category.LAUNCHER");  // AOSP CATEGORY_LAUNCHER
        if (m == "makeRestartActivityTask") {
            // AOSP Intent.java: FLAG_ACTIVITY_NEW_TASK = 0x10000000,
            // FLAG_ACTIVITY_CLEAR_TASK = 0x00008000 (source-verified).
            static const int32_t kNewTask = 0x10000000;
            static const int32_t kClearTask = 0x00008000;
            c7_pi->flags |= (kNewTask | kClearTask);
        }
        std::cerr << "[C7-INTENT-FACTORY] " << m
                  << " comp=" << c7_pi->component_package << "/"
                  << c7_pi->component_class << " flags=0x" << std::hex
                  << c7_pi->flags << std::dec << std::endl;
        return CallResult::handled_object(c7_ni, "Landroid/content/Intent;");
    }
    // The Intent object_id is the receiver for instance methods.
    if (m == "<init>") {
        // Intent(), Intent(String action), Intent(Context, Class),
        // Intent(String action, Uri) — all initialize the receiver.
        auto pi = get_or_create_intent(ctx.receiver_id);
        {
            // S123 DIAG (bounded): ctor arg shapes as the shadow sees them.
            static thread_local uint64_t ictor_n = 0;
            if (ictor_n < 12) {
                ictor_n++;
                std::cerr << "[S123-ICTOR2] Intent.<init> recv=" << ctx.receiver_id
                          << " args=" << ctx.args.size();
                for (size_t ii = 0; ii < ctx.args.size() && ii < 3; ++ii) {
                    std::cerr << " a" << ii << "k" << static_cast<int>(ctx.args[ii].kind);
                    if (!ctx.args[ii].string_val.empty())
                        std::cerr << "=\"" << ctx.args[ii].string_val << "\"";
                }
                std::cerr << std::endl;
            }
        }
        if (ctx.args.size() >= 1) {
            // First arg can be action (String) or Context (Object).
            // S123 STRING-ARG-SHAPE law: a const-string register may reach
            // the bridge as kind=STRING (string literal) OR kind=OBJECT
            // (materialized heap String carrying string_val — EXP-091
            // translation law, same shape arg_as_string already honors).
            // FlappyCow live evidence: new Intent("com.quchen.flappycow.
            // Game") left pi->action EMPTY (kind=OBJECT) → startActivity
            // dead-ended "no component set" and the game never opened.
            const auto& a = ctx.args[0];
            if (a.kind == CallContext::Arg::Kind::STRING) {
                pi->action = a.string_val;
            } else if (a.kind == CallContext::Arg::Kind::OBJECT &&
                       !a.string_val.empty()) {
                // A String object arg is an ACTION only when the ctor arity
                // is 1 (Intent(String)); Intent(Context, Class) passes a
                // Context at arg0 — never treat that as an action string.
                if (ctx.args.size() == 1) pi->action = a.string_val;
            }
        }
        // MASTER-2 FIX-INTENT-001: Intent(Context, Class) — arg 1 is a
        // Class object whose descriptor IS the component class (AOSP
        // Intent(Context, Class) = setClass(ctx, cls)). Without this the
        // constructor left the component unset and the G08 launch drained
        // to ACTIVITY_NOT_FOUND (unote addNote → NoteEdit).
        //
        // S107 ROOT-015 INTENT-URI-DATA-LAW: `Intent(String action, Uri)` —
        // AOSP stores the Uri as DATA, never as the component. The old
        // shape-only claim grabbed the Uri heap object as component_class
        // once Uri.parse answered a real object (S107 ROOT-013) → G08
        // launched a synthetic "Landroid/net/Uri; activity" (microtimer
        // onCreate flow: 93→5 frames, taps target=0). Law now:
        //   * arg is a java.lang.Class token → component = __referent_desc
        //   * arg is a framework DATA type (Uri…) → intent data, NOT
        //     component (an activity component is an app class by
        //     construction — PackageParser would reject android.*)
        //   * other app-shaped L…; classes keep the MASTER-2 claim.
        if (ctx.args.size() >= 2) {
            const auto& c = ctx.args[1];
            std::cerr << "[S123-ICTOR] intent_ctor args=" << ctx.args.size()
                      << " arg1_kind=" << static_cast<int>(c.kind)
                      << " arg1_class=" << c.object_class
                      << " arg1_id=" << c.object_id << std::endl;
            if (c.kind == CallContext::Arg::Kind::OBJECT &&
                c.object_class.size() > 1 && c.object_class.front() == 'L' &&
                c.object_class.back() == ';') {
                // CODER7 WAVE-8 FIX (probe-discovered dead branch): the old
                // shape was
                //   if (Class || Landroid/* || Ljava/*) { Class-token law }
                //   else if (Uri) { data law }        ← UNREACHABLE
                //   else if (not framework) { component }
                // "Landroid/net/Uri;" matches the Landroid/* catch-all, so
                // the ctor's data-URI law was DEAD CODE (the W3 matchData
                // half never ran on the ctor path; only setData() filled
                // the dims). Live evidence: the priority-10 singleTask
                // fixture resolved for EVERY example.org URL because
                // host/path never reached the index law. The chain below
                // expresses the three arms directly — no catch-all can
                // swallow the Uri arm anymore.
                if (c.object_class == "Ljava/lang/Class;" && heap_) {
                    // S123 CLASS-TOKEN-COMPONENT law: AOSP
                    // Intent(Context, Class) = setClass(ctx, cls) — the
                    // component IS the Class token's referent. The engine's
                    // const-class materialization (F-069 family) stores the
                    // referent descriptor in the token's __referent_desc
                    // string field; a token arg therefore RESOLVES to an app
                    // activity component, never a framework one. Live
                    // evidence (flappycow): the start screen's tap handler
                    // ran startActivity(new Intent(this, Game.class)) →
                    // component empty → "[INTENT] startActivity called (no
                    // component set)" → the Game activity never launched
                    // and the game could not be started by tap input.
                    std::string referent;
                    if (heap_->get_object_string_field(
                            c.object_id, "__referent_desc", referent) &&
                        referent.size() > 1 && referent.front() == 'L' &&
                        referent.back() == ';' &&
                        referent.rfind("Landroid/", 0) != 0 &&
                        referent.rfind("Ljava/", 0) != 0 &&
                        referent.rfind("Landroidx/", 0) != 0) {
                        pi->component_class = referent;
                    }
                } else if (c.object_class == "Landroid/net/Uri;") {
                    // Intent(String, Uri) — the DATA law (S107 ROOT-015:
                    // the Uri is intent data, never the component).
                    pi->data_uri_object = c.object_id;
                    pi->data_uri_class = c.object_class;
                    // CODER7 WAVE-3: parse the data URI's match dimensions
                    // (scheme/host/path) — the IntentFilter.matchData half.
                    if (heap_) {
                        std::string c7_uraw;
                        if (heap_->get_object_string_field(
                                c.object_id, "uri_raw", c7_uraw) ||
                            heap_->get_object_string_field(
                                c.object_id, "uri", c7_uraw)) {
                            // scheme://host/path
                            size_t colon = c7_uraw.find(':');
                            if (colon != std::string::npos) {
                                pi->data_scheme = c7_uraw.substr(0, colon);
                                std::string rest = c7_uraw.substr(colon + 1);
                                if (rest.rfind("//", 0) == 0)
                                    rest = rest.substr(2);
                                size_t slash = rest.find('/');
                                size_t qmark = rest.find('?');
                                std::string auth = rest.substr(
                                    0, std::min(slash, qmark) ==
                                               std::string::npos
                                           ? rest.size()
                                           : std::min(slash, qmark));
                                size_t at = auth.find('@');
                                if (at != std::string::npos)
                                    auth = auth.substr(at + 1);
                                size_t colon2 = auth.rfind(':');
                                if (colon2 != std::string::npos)
                                    auth = auth.substr(0, colon2);
                                pi->data_host = auth;
                                if (slash != std::string::npos &&
                                    (qmark == std::string::npos ||
                                     slash < qmark)) {
                                    size_t take =
                                        qmark == std::string::npos
                                            ? std::string::npos
                                            : qmark - slash;
                                    pi->data_path =
                                        rest.substr(slash, take);
                                }
                            }
                        }
                    }
                } else if (c.object_class.rfind("Landroid/", 0) != 0 &&
                           c.object_class.rfind("Ljava/", 0) != 0 &&
                           c.object_class.rfind("Landroidx/", 0) != 0) {
                    // MASTER-2: other app-shaped classes claim the component
                    // (framework classes never become components).
                    pi->component_class = c.object_class;
                }
            }
        }
        return CallResult::handled_void();
    }
    auto pi = get_or_create_intent(ctx.receiver_id);
    if (pi == nullptr) return CallResult::not_handled();

    if (m == "setAction") {
        pi->action = ctx.arg_as_string(0);
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    if (m == "getAction") {
        // EXP-056: Real Android returns null from Intent.getAction() when
        // no action is set.
        if (pi->action.empty()) {
            return CallResult::handled_null();
        }
        return CallResult::handled_string(pi->action);
    }
    // ── CODER7 ORDERED-BCAST law: Intent category state (AOSP Intent
    // addCategory appends; hasCategory answers membership). The broadcast
    // dispatch matches every intent category against the receiver filter
    // (IntentFilter.matchCategories).
    if (m == "addCategory") {
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::STRING)
            pi->categories.push_back(ctx.args[0].string_val);
        return CallResult::handled_object(ctx.receiver_id,
                                          "Landroid/content/Intent;");
    }
    if (m == "hasCategory") {
        std::string want =
            !ctx.args.empty() ? ctx.arg_as_string(0) : std::string();
        for (const auto& c : pi->categories)
            if (c == want) return CallResult::handled_bool(true);
        return CallResult::handled_bool(false);
    }
    if (m == "getData") {
        // EXP-056 + S-5 FIX (LOADING-CAMPAIGN): the ctor/setData path
        // RECORDS the Uri object (data_uri_object above) — getData must
        // return it (AOSP Intent.getData: the Uri the Intent was started
        // with, null only when none). The old hardwired null broke every
        // ACTION_VIEW/deep-link consumer (Intent.getData().getPath() NPE).
        if (pi->data_uri_object != 0) {
            return CallResult::handled_object(pi->data_uri_object,
                                              pi->data_uri_class);
        }
        return CallResult::handled_null();
    }
    // ── CODER7 WAVE-3: the Intent.setType / setData / setDataAndType law
    // (AOSP Intent.java): setType records the explicit MIME;
    // setDataAndType records BOTH; setData records only the Uri. The
    // IntentFilter.matchData dispatch (broadcast) and resolution
    // (PackageManager) laws read these dimensions. setData accepts a Uri
    // heap object and reads its raw string (the uri_raw field convention).
    if (m == "setType" || m == "setData" || m == "setDataAndType") {
        auto c7_uri_string_of = [&](uint32_t uid) -> std::string {
            if (uid == 0 || !heap_ || !heap_->has_object(uid)) return {};
            // The engine's Uri convention: the raw string lives in the
            // "uri_raw" field (or "uri").
            std::string raw;
            if (heap_->get_object_string_field(uid, "uri_raw", raw)) return raw;
            if (heap_->get_object_string_field(uid, "uri", raw)) return raw;
            return {};
        };
        auto c7_parse_dims = [&](const std::string& uraw) {
            pi->data_scheme.clear();
            pi->data_host.clear();
            pi->data_path.clear();
            size_t colon = uraw.find(':');
            if (colon == std::string::npos) return;
            pi->data_scheme = uraw.substr(0, colon);
            std::string rest = uraw.substr(colon + 1);
            if (rest.rfind("//", 0) == 0) rest = rest.substr(2);
            size_t slash = rest.find('/');
            size_t qmark = rest.find('?');
            size_t auth_end =
                std::min(slash, qmark) == std::string::npos
                    ? rest.size()
                    : std::min(slash, qmark);
            std::string auth = rest.substr(0, auth_end);
            size_t at = auth.find('@');
            if (at != std::string::npos) auth = auth.substr(at + 1);
            size_t colon2 = auth.rfind(':');
            if (colon2 != std::string::npos) auth = auth.substr(0, colon2);
            pi->data_host = auth;
            if (slash != std::string::npos &&
                (qmark == std::string::npos || slash < qmark)) {
                size_t take = qmark == std::string::npos
                                  ? std::string::npos
                                  : qmark - slash;
                pi->data_path = rest.substr(slash, take);
            }
        };
        if (m == "setType") {
            // ── CODER7 WAVE-9 (AOSP Intent.setType, frameworks/base
            // Intent.java: "This method automatically clears any data
            // that was previously set"): mType = type; mData = null.
            // The W8 tree kept BOTH — every mixed-data consumer saw a
            // filter shape AOSP never produces.
            pi->type = ctx.arg_as_string(0);
            pi->data_uri_object = 0;
            pi->data_scheme.clear();
            pi->data_host.clear();
            pi->data_path.clear();
        } else if (m == "setData") {
            // ── CODER7 WAVE-9 (AOSP Intent.setData: "automatically
            // clears any type that was previously set"): mData = data;
            // mType = null.
            pi->type.clear();
            if (!ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0) {
                pi->data_uri_object = ctx.args[0].object_id;
                pi->data_uri_class =
                    ctx.args[0].object_class.empty()
                        ? std::string("Landroid/net/Uri;")
                        : ctx.args[0].object_class;
                c7_parse_dims(c7_uri_string_of(ctx.args[0].object_id));
            }
        } else {  // setDataAndType — the ONLY setter that records BOTH
            if (!ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0) {
                pi->data_uri_object = ctx.args[0].object_id;
                pi->data_uri_class =
                    ctx.args[0].object_class.empty()
                        ? std::string("Landroid/net/Uri;")
                        : ctx.args[0].object_class;
                c7_parse_dims(c7_uri_string_of(ctx.args[0].object_id));
            }
            if (ctx.args.size() >= 2)
                pi->type = ctx.arg_as_string(1);
        }
        return CallResult::handled_object(ctx.receiver_id,
                                          "Landroid/content/Intent;");
    }
    if (m == "getType") {
        // AOSP Intent.getType: null when no explicit MIME was set.
        if (pi->type.empty()) return CallResult::handled_null();
        return CallResult::handled_string(pi->type);
    }
    if (m == "setDataAndNormalize" || m == "setTypeAndNormalize" ||
        m == "setDataAndTypeAndNormalize") {
        // ── CODER7 WAVE-11 (AOSP Intent.java, android-14): the
        // normalize family DELEGATES to the base setters with the
        // normalizeMimeType law applied:
        //   setTypeAndNormalize(t)    = setType(normalizeMimeType(t))
        //     (setData law intact: the data is CLEARED)
        //   setDataAndNormalize(d)    = setData(d).setTypeAndNormalize(
        //                                 d.getType())
        //   setDataAndTypeAndNormalize(d, t) =
        //     setDataAndType(d, normalizeMimeType(t)) (BOTH kept)
        // The W10 tree had NO normalize setters: apps using them saw a
        // filter shape AOSP never produces (raw case, ";parameter"
        // residue). The Uri's own MIME (d.getType()) is read from the
        // engine Uri's "mime"/"type" string field when present.
        static auto c7_normalize = [](const std::string& raw) {
            static auto isspace = [](char c) {
                return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
                       c == '\f' || c == '\v';
            };
            std::string t = raw;
            size_t b = 0, e = t.size();
            while (b < e && isspace(t[b])) b++;
            while (e > b && isspace(t[e - 1])) e--;
            t = t.substr(b, e - b);
            size_t semi = t.find(';');
            if (semi != std::string::npos) t = t.substr(0, semi);
            for (auto& c : t)
                if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
            return t;
        };
        auto c7_uri_mime = [&](uint32_t uid) -> std::string {
            if (uid == 0 || !heap_ || !heap_->has_object(uid)) return {};
            std::string mt;
            if (heap_->get_object_string_field(uid, "mime", mt)) return mt;
            if (heap_->get_object_string_field(uid, "type", mt)) return mt;
            return {};
        };
        auto c7_uri_obj = [&]() -> uint32_t {
            return (!ctx.args.empty() &&
                    ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
                       ? ctx.args[0].object_id
                       : 0;
        };
        if (m == "setTypeAndNormalize") {
            // setType(normalizeMimeType(t)) — clears the data (the
            // setType law the AOSP delegation rides).
            pi->type = c7_normalize(ctx.arg_as_string(0));
            pi->data_uri_object = 0;
            pi->data_scheme.clear();
            pi->data_host.clear();
            pi->data_path.clear();
        } else if (m == "setDataAndNormalize") {
            uint32_t uid = c7_uri_obj();
            pi->type.clear();
            pi->data_uri_object = uid;
            if (uid != 0) {
                pi->data_uri_class =
                    ctx.args[0].object_class.empty()
                        ? std::string("Landroid/net/Uri;")
                        : ctx.args[0].object_class;
            }
            pi->type = c7_normalize(c7_uri_mime(uid));
        } else {  // setDataAndTypeAndNormalize
            uint32_t uid = c7_uri_obj();
            pi->data_uri_object = uid;
            if (uid != 0) {
                pi->data_uri_class =
                    ctx.args[0].object_class.empty()
                        ? std::string("Landroid/net/Uri;")
                        : ctx.args[0].object_class;
            }
            if (ctx.args.size() >= 2)
                pi->type = c7_normalize(ctx.arg_as_string(1));
        }
        return CallResult::handled_object(ctx.receiver_id,
                                          "Landroid/content/Intent;");
    }
    if (m == "setIdentifier" || m == "getIdentifier") {
        // ── CODER7 WAVE-11 (AOSP Intent.setIdentifier/getIdentifier,
        // API 29): the opaque identity string; filterEquals INCLUDES it.
        if (m == "setIdentifier") {
            pi->identifier = ctx.arg_as_string(0);
            return CallResult::handled_object(ctx.receiver_id,
                                              "Landroid/content/Intent;");
        }
        if (pi->identifier.empty()) return CallResult::handled_null();
        return CallResult::handled_string(pi->identifier);
    }
    if (m == "getDataString") {
        // ── CODER7 WAVE-9: AOSP Intent.getDataString — the raw form of
        // the data Uri (null when no data). The W8 tree had NO
        // implementation: every consumer (chooser deep-links, view
        // actions, the filter matchers' debug paths) saw a fabricated
        // null.
        if (pi->data_uri_object == 0 || heap_ == nullptr ||
            !heap_->has_object(pi->data_uri_object))
            return CallResult::handled_null();
        std::string raw;
        if (heap_->get_object_string_field(pi->data_uri_object,
                                           "uri_raw", raw) &&
            !raw.empty())
            return CallResult::handled_string(raw);
        if (heap_->get_object_string_field(pi->data_uri_object,
                                           "uri", raw) &&
            !raw.empty())
            return CallResult::handled_string(raw);
        return CallResult::handled_null();
    }
    if (m == "filterEquals") {
        // ── CODER7 WAVE-9 (AOSP Intent.filterEquals — read from the
        // android-14/main source): equality over action, data, type,
        // identifier, package, component, categories. EXTRAS and flags
        // are deliberately EXCLUDED. The W8 tree had NO implementation:
        // every filter-equality consumer saw "false".
        uint32_t other_id = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            other_id = ctx.args[0].object_id;
        if (other_id == 0) return CallResult::handled_bool(false);
        auto po = get_or_create_intent(other_id);
        if (po == nullptr) return CallResult::handled_bool(false);
        bool same_action = pi->action == po->action;
        bool same_data = (pi->data_uri_object == 0) ==
                         (po->data_uri_object == 0);
        if (same_data && pi->data_uri_object != 0 && heap_ != nullptr) {
            std::string a, b;
            heap_->get_object_string_field(pi->data_uri_object,
                                           "uri_raw", a);
            heap_->get_object_string_field(po->data_uri_object,
                                           "uri_raw", b);
            same_data = a == b;
        }
        bool same_type = pi->type == po->type;
        bool same_pkg = pi->package_name == po->package_name;
        bool same_comp = pi->component_class == po->component_class &&
                         pi->component_package == po->component_package;
        bool same_cats = pi->categories.size() == po->categories.size();
        if (same_cats) {
            for (const auto& c : pi->categories) {
                bool found = false;
                for (const auto& d : po->categories)
                    if (d == c) { found = true; break; }
                if (!found) { same_cats = false; break; }
            }
        }
        // CODER7 WAVE-11: the identifier conjunct (AOSP filterEquals —
        // "the identity of the intent"; the W9 law named it, the field
        // now exists and MUST take part in the equality).
        bool same_ident = pi->identifier == po->identifier;
        return CallResult::handled_bool(same_action && same_data &&
                                        same_type && same_pkg &&
                                        same_comp && same_cats &&
                                        same_ident);
    }
    if (m == "fillIn") {
        // ── CODER7 WAVE-9 (AOSP Intent.fillIn, android-14/main — the
        // return bitset marks fields that were CHANGED; data+type copy
        // as a UNIT when the destination has NEITHER; the component is
        // special: copied ONLY when FILL_IN_COMPONENT is explicit).
        // FILL_IN_ACTION=1 FILL_IN_DATA=2 FILL_IN_TYPES=4
        // FILL_IN_COMPONENT=8 FILL_IN_PACKAGE=16 FILL_IN_CATEGORIES=32.
        uint32_t other_id = 0;
        int flags = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            other_id = ctx.args[0].object_id;
        if (ctx.args.size() >= 2 &&
            ctx.args[1].kind == CallContext::Arg::Kind::INT)
            flags = ctx.args[1].int_val;
        if (other_id == 0)
            return CallResult::handled_int(0);
        auto po = get_or_create_intent(other_id);
        if (po == nullptr) return CallResult::handled_int(0);
        int changes = 0;
        if (!po->action.empty() &&
            (pi->action.empty() || (flags & 1) != 0)) {
            pi->action = po->action;
            changes |= 1;
        }
        bool other_has_data = po->data_uri_object != 0 ||
                              !po->type.empty();
        bool dest_has_either =
            pi->data_uri_object != 0 || !pi->type.empty();
        if (other_has_data && (!dest_has_either || (flags & 2) != 0)) {
            pi->data_uri_object = po->data_uri_object;
            pi->data_uri_class = po->data_uri_class;
            pi->data_scheme = po->data_scheme;
            pi->data_host = po->data_host;
            pi->data_path = po->data_path;
            pi->type = po->type;
            changes |= 2;
        }
        if (!po->package_name.empty() &&
            (pi->package_name.empty() || (flags & 16) != 0)) {
            pi->package_name = po->package_name;
            changes |= 16;
        }
        if (!po->component_class.empty() && (flags & 8) != 0) {
            pi->component_class = po->component_class;
            pi->component_package = po->component_package;
            changes |= 8;
        }
        if (!po->categories.empty() &&
            (pi->categories.empty() || (flags & 32) != 0)) {
            pi->categories = po->categories;
            changes |= 32;
        }
        pi->flags |= po->flags;
        return CallResult::handled_int(changes);
    }
    if (m == "normalizeMimeType") {
        // ── CODER7 WAVE-9 (AOSP Intent.normalizeMimeType — read from
        // the android-14/main source): null passthrough; trim + toLowerCase
        // (ROOT); strip the ";parameter" suffix. Static method — the
        // receiver slot is the class.
        std::string t = ctx.arg_as_string(0);
        if (t.empty() &&
            (ctx.args.empty() ||
             ctx.args[0].kind != CallContext::Arg::Kind::STRING))
            return CallResult::handled_null();
        static auto c7_isspace = [](char c) {
            return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
                   c == '\f' || c == '\v';
        };
        size_t b = 0, e = t.size();
        while (b < e && c7_isspace(t[b])) b++;
        while (e > b && c7_isspace(t[e - 1])) e--;
        t = t.substr(b, e - b);
        size_t semi = t.find(';');
        if (semi != std::string::npos) t = t.substr(0, semi);
        for (auto& c : t)
            if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        return CallResult::handled_string(t);
    }
    if (m == "setClass" || m == "setClassName" || m == "setComponent") {
        // setClass(Context, Class), setClassName(Context, String),
        // setClassName(String pkg, String cls), setComponent(ComponentName).
        // R-NEW-283 (CONT-122): BOTH halves of the component are recorded
        // — the old path kept only the class string, so getComponent()
        // answered a fresh EMPTY ComponentName and the identity round-trip
        // failed (probe c122 U10 pre-fix face).
        if (m == "setClass") {
            // Arg 1 is a Class object — its heap class_desc is the Activity class.
            if (ctx.args.size() >= 2 && ctx.args[1].kind == CallContext::Arg::Kind::OBJECT) {
                pi->component_class = ctx.args[1].object_class;
            }
        } else if (m == "setComponent") {
            // Arg 0 is a ComponentName heap object carrying mPackage/mClass
            // (the F-116 field convention).
            if (heap_ && !ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0) {
                std::string pk, cl;
                heap_->get_object_string_field(ctx.args[0].object_id,
                                               "mPackage", pk);
                heap_->get_object_string_field(ctx.args[0].object_id,
                                               "mClass", cl);
                if (!pk.empty()) pi->component_package = pk;
                if (!cl.empty()) pi->component_class = cl;
            }
        } else {
            // setClassName(Context, String): (ctx, cls); setClassName(pkg, cls):
            // (pkg, cls) — arg 1 is the class in both shapes; setClassName(pkg,cls)
            // additionally records the package from arg 0.
            std::string s = ctx.arg_as_string(ctx.args.size() >= 2 ? 1 : 0);
            if (!s.empty()) pi->component_class = s;
            if (m == "setClassName" && ctx.args.size() >= 2) {
                std::string p = ctx.arg_as_string(0);
                // The (pkg, cls) shape passes the package as arg 0 — a real
                // package string, not a Context object reference.
                if (ctx.args[0].kind == CallContext::Arg::Kind::STRING && !p.empty())
                    pi->component_package = p;
            }
        }
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    if (m == "getComponent") {
        if (pi->component_class.empty()) return CallResult::handled_null();
        // Return a ComponentName heap object carrying BOTH halves
        // (R-NEW-283 identity law; F-116 mPackage/mClass convention).
        if (heap_) {
            // CODER7 WAVE-12 (AOSP ComponentName identity): getComponent
            // returns a NEW ComponentName per call — the get_or_create
            // singleton law aliased every caller's CN onto ONE object
            // (W12 evidence: three stacked getComponent reads answered
            // the LAST materialized class). allocate() = the AOSP law.
            uint32_t cn = heap_->allocate("Landroid/content/ComponentName;");
            std::string pk = pi->component_package;
            if (pk.empty()) {
                // AOSP Intent.getComponent after setClassName(pkg,cls) answers
                // ComponentName(pkg, cls); derive the package from the recorded
                // intent package, else the runtime package.
                pk = pi->package_name;
            }
            if (!pk.empty()) heap_->set_string_field(cn, "mPackage", pk);
            // CODER7 WAVE-12 (AOSP ComponentName.getClassName contract):
            // the class half is the DOTTED BINARY name — the record may
            // hold the descriptor form ("Lc7/w12/RootAct;" from the
            // Intent(Context, Class) ctor storage); descriptor → dotted
            // here (trim the L...; wrapper, slashes → dots). The
            // engine-side info laws normalize CN reads either way, so
            // this change is downstream-safe.
            std::string c7_cls = pi->component_class;
            if (c7_cls.size() >= 2 && c7_cls.front() == 'L' &&
                c7_cls.back() == ';')
                c7_cls = c7_cls.substr(1, c7_cls.size() - 2);
            for (auto& ch : c7_cls)
                if (ch == '/') ch = '.';
            heap_->set_string_field(cn, "mClass", c7_cls);
            return CallResult::handled_object(cn, "Landroid/content/ComponentName;");
        }
        return CallResult::handled_null();
    }
    if (m == "putExtra") {
        if (ctx.args.size() >= 2) {
            const auto& key = ctx.args[0];
            const auto& val = ctx.args[1];
            std::string k = (key.kind == CallContext::Arg::Kind::STRING) ? key.string_val : "";
            if (val.kind == CallContext::Arg::Kind::STRING) {
                pi->extras_string[k] = val.string_val;
            } else if (val.kind == CallContext::Arg::Kind::INT) {
                // ── F-BG-18-PUTBOOL-1 (ANDROID-RUNTIME-06): AOSP stores an
                // extra by the INVOKED overload — putExtra(String, boolean)
                // stores a Boolean, putExtra(String, int) an Integer. The
                // engine's #705 BOOLEAN-ARG law remaps a Dalvik Z register to
                // Kind::INT (both payloads), so the value kind alone cannot
                // tell the overloads apart: before this law putExtra(k, true)
                // landed in the int table and getBooleanExtra(k) answered the
                // default (false) — the reported defect. The call-site
                // prototype (DEX method reference) decides when present; an
                // INT value with no prototype keeps the int table.
                const bool fbg18_z_proto =
                    ctx.descriptor.rfind("(Ljava/lang/String;Z)", 0) == 0;
                if (fbg18_z_proto)
                    pi->extras_bool[k] = (val.int_val != 0 || val.bool_val);
                else
                    pi->extras_int[k] = val.int_val;
            } else if (val.kind == CallContext::Arg::Kind::BOOL) {
                pi->extras_bool[k] = val.bool_val;
            } else if (val.kind == CallContext::Arg::Kind::LONG) {
                pi->extras_int[k] = static_cast<int32_t>(val.long_val);
            } else if (val.kind == CallContext::Arg::Kind::OBJECT &&
                       val.object_id != 0 && heap_) {
                // ── F-NEW-723 (W14): boxed-primitive putExtra law ────────
                // AOSP Intent.putExtra(String, T) overloads accept boxed
                // values (the Serializable/Parcelable faces): the app calls
                // putExtra(String, Integer). The engine resolves the call
                // with an OBJECT-kind arg (the F-NEW-141 box law: the box
                // object's `value` heap field carries the primitive) — the
                // old law silently DROPPED every OBJECT extra, so the
                // result-delivery payload vanished and the caller read the
                // default (n-Puzzle: "Image selection page did not return
                // an image" IllegalStateException at GamePlay.onActivityResult
                // pc=49 — putExtra("selected_image_id", <Integer>) ×2
                // dropped, F723-PUTEXTRA val_kind=6 evidence).
                // Unbox through the box's value field; classes the box laws
                // mint are Integer/Long/Boolean/String.
                std::string box_cls;
                heap_->get_object_class(val.object_id, box_cls);
                if (box_cls == "Ljava/lang/Integer;") {
                    int32_t iv = 0;
                    if (heap_->get_object_int_field(val.object_id, "value",
                                                    iv))
                        pi->extras_int[k] = iv;
                } else if (box_cls == "Ljava/lang/Long;") {
                    int64_t lv = 0;
                    if (heap_->get_object_long_field(val.object_id, "value",
                                                     lv))
                        pi->extras_int[k] = static_cast<int32_t>(lv);
                } else if (box_cls == "Ljava/lang/Boolean;") {
                    // Engine convention: boolean fields are int32 0/1.
                    int32_t bv = 0;
                    if (heap_->get_object_int_field(val.object_id, "value",
                                                    bv))
                        pi->extras_bool[k] = (bv != 0);
                } else if (box_cls == "Ljava/lang/String;") {
                    std::string sv;
                    if (heap_->get_object_string_field(val.object_id, "value",
                                                       sv))
                        pi->extras_string[k] = sv;
                }
                // The RAW object always rides the intent heap object under
                // "extra:obj:<key>" — enum/Serializable/Parcelable extras
                // (Game$Level, custom bundles) are read back through
                // getSerializableExtra/getParcelableExtra, never the typed
                // maps. ctx.receiver_id IS the intent heap object.
                heap_->set_object_ref_field(
                    ctx.receiver_id, "extra:obj:" + k, val.object_id,
                    val.object_class.empty() ? "Ljava/lang/Object;"
                                             : val.object_class,
                    std::string(), false);
            }
            // F-723 diagnostic (bounded): the result-delivery payload — an
            // extra dropped here is invisible downstream (n-Puzzle:
            // onActivityResult threw "did not return an image" with zero
            // putExtra evidence in the trace). Also surfaces OBJECT-kind
            // values, which the law currently does NOT store.
            static thread_local uint64_t f723_put = 0;
            if (f723_put++ < 16) {
                std::string f723_cls;
                if (val.kind == CallContext::Arg::Kind::OBJECT &&
                    val.object_id != 0 && heap_)
                    heap_->get_object_class(val.object_id, f723_cls);
                std::cerr << "[F723-PUTEXTRA] intent=" << ctx.receiver_id
                          << " key=\"" << k << "\""
                          << " val_kind=" << (int)val.kind
                          << (val.kind == CallContext::Arg::Kind::OBJECT
                                  ? (" cls=" + f723_cls +
                                     (pi->extras_int.count(k) ||
                                              pi->extras_bool.count(k) ||
                                              pi->extras_string.count(k)
                                          ? " UNBOXED"
                                          : " NOT-STORED"))
                                  : "")
                          << " caller=" << ctx.caller << std::endl;
            }
        }
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    if (m == "getStringExtra") {
        std::string k = ctx.arg_as_string(0);
        auto it = pi->extras_string.find(k);
        if (it != pi->extras_string.end()) return CallResult::handled_string(it->second);
        return CallResult::handled_null();
    }
    // ── F-BG-22 follow-up (ANDROID-RUNTIME-06): Intent.hasExtra(String) ──
    // AOSP Intent.hasExtra: true iff an extra of that name was put. The
    // method had no arm, so the typed default answered false for EVERY
    // name — Better Alarm's HandleSetAlarm.onCreate (pc=38) branches on
    // hasExtra(EXTRA_SKIP_UI) and took the wrong arm (measured on
    // bd6452ed + the F-BG-22 launch Intent).
    if (m == "hasExtra") {
        std::string k = ctx.arg_as_string(0);
        return CallResult::handled_bool(pi->extras_string.count(k) > 0 ||
                                        pi->extras_int.count(k) > 0 ||
                                        pi->extras_bool.count(k) > 0);
    }
    // ── F-BG-18 follow-up (ANDROID-RUNTIME-06): Intent.removeExtra(String) ─
    // AOSP: removes the extra of that name from every typed table and is a
    // no-op for an absent name; answers the Intent itself.
    if (m == "removeExtra") {
        std::string k = ctx.arg_as_string(0);
        pi->extras_string.erase(k);
        pi->extras_int.erase(k);
        pi->extras_bool.erase(k);
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    if (m == "getIntExtra") {
        std::string k = ctx.arg_as_string(0);
        int32_t def = ctx.arg_as_int(1, 0);
        auto it = pi->extras_int.find(k);
        return CallResult::handled_int(it != pi->extras_int.end() ? it->second : def);
    }
    if (m == "getBooleanExtra") {
        std::string k = ctx.arg_as_string(0);
        bool def = ctx.arg_as_bool(1, false);
        auto it = pi->extras_bool.find(k);
        return CallResult::handled_bool(it != pi->extras_bool.end() ? it->second : def);
    }
    if (m == "getSerializableExtra" || m == "getParcelableExtra") {
        // ── F-NEW-723b (W14): the object-extra read face ──────────────────
        // AOSP Intent.getSerializableExtra/getParcelableExtra return the
        // object stored by putExtra(String, Serializable/Parcelable).
        // n-Puzzle's GamePlay.onActivityResult reads the picker's payload
        // through this face — no handler meant the typed-default stub
        // answered null and the app threw "Image selection page did not
        // return an image". Resolution order: the raw stored object
        // (extra:obj:<key> — covers enums, custom Serializables), then the
        // typed maps re-boxed (Integer box for int extras, the canonical
        // AOSP Bundle round trip), else null (the honest AOSP answer for a
        // missing key).
        std::string k = ctx.arg_as_string(0);
        if (heap_) {
            uint32_t ro = 0;
            std::string rcls, rstr;
            bool r_is_str = false;
            if (heap_->get_object_ref_field(ctx.receiver_id,
                                            "extra:obj:" + k, ro, rcls,
                                            rstr, r_is_str) &&
                ro != 0 && !r_is_str) {
                return CallResult::handled_object(ro, rcls);
            }
        }
        auto it_i = pi->extras_int.find(k);
        if (it_i != pi->extras_int.end() && heap_) {
            uint32_t box = heap_->allocate("Ljava/lang/Integer;");
            heap_->set_object_int_field(box, "value", it_i->second);
            return CallResult::handled_object(box, "Ljava/lang/Integer;");
        }
        auto it_s = pi->extras_string.find(k);
        if (it_s != pi->extras_string.end())
            return CallResult::handled_string(it_s->second);
        auto it_b = pi->extras_bool.find(k);
        if (it_b != pi->extras_bool.end() && heap_) {
            uint32_t box = heap_->allocate("Ljava/lang/Boolean;");
            heap_->set_object_int_field(box, "value", it_b->second ? 1 : 0);
            return CallResult::handled_object(box, "Ljava/lang/Boolean;");
        }
        return CallResult::handled_null();
    }
    if (m == "getLongExtra") {
        // AOSP Intent.getLongExtra — n-Puzzle persists the move counter
        // (EXTRA_MOVE_COUNT) as a long; the stub default answered 0 which
        // silently forged game state. Extras are stored through
        // putExtra(String, long) into extras_int (int32 cast); the read
        // face widens back (documented: the runtime stores extras at
        // int32 width — an existing F-723 law note).
        std::string k = ctx.arg_as_string(0);
        int64_t def = ctx.args.size() >= 2 &&
                              ctx.args[1].kind == CallContext::Arg::Kind::LONG
                          ? ctx.args[1].long_val
                          : (int64_t)ctx.arg_as_int(1, 0);
        auto it = pi->extras_int.find(k);
        return CallResult::handled_long(it != pi->extras_int.end()
                                            ? (int64_t)it->second
                                            : def);
    }
    if (m == "setFlags" || m == "addFlags") {
        int32_t f = ctx.arg_as_int(0);
        if (m == "setFlags") pi->flags = f; else pi->flags |= f;
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    if (m == "getFlags") {
        return CallResult::handled_int(pi->flags);
    }
    if (m == "setPackage") {
        pi->package_name = ctx.arg_as_string(0);
        return CallResult::handled_object(ctx.receiver_id, "Landroid/content/Intent;");
    }
    // ── F-NEW-642 (S235-1, #588 Wave-5 lane): AOSP Intent.getExtras law ──
    // OIFM EulaActivity.onCreate pc=20 NPE: the app reads
    // getExtras().getBoolean(...) — the engine had NO getExtras handler →
    // the typed-default stub answered null → null-receiver NPE at
    // Bundle.getBoolean. AOSP contract: getExtras returns the intent's
    // extras Bundle (null ONLY when no extras were ever put), and the
    // returned Bundle carries every put* value under the canonical
    // "bundle:<key>" fields so the engine's Bundle getter laws (EXP-093)
    // answer them — the round trip is one law, not two.
    if (m == "getExtras") {
        const bool any_extras =
            !pi->extras_string.empty() || !pi->extras_int.empty() ||
            !pi->extras_bool.empty();
        if (!any_extras) return CallResult::handled_null();
        if (!heap_) return CallResult::handled_null();
        uint32_t b = heap_->allocate("Landroid/os/Bundle;");
        for (const auto& [k, v] : pi->extras_string)
            heap_->set_string_field(b, "bundle:" + k, v);
        for (const auto& [k, v] : pi->extras_int)
            heap_->set_object_int_field(b, "bundle:" + k, v);
        for (const auto& [k, v] : pi->extras_bool) {
            CallContext::Arg a;
            a.kind = CallContext::Arg::Kind::BOOL;
            a.bool_val = v;
            heap_->set_value_field(b, "bundle:" + k, a);
        }
        return CallResult::handled_object(b, "Landroid/os/Bundle;");
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// ActivityShadow
// ─────────────────────────────────────────────────────────────────────────
CallResult ActivityShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;    // ── F-NEW-951 (M54; #787; retromusic 10.7.0 root): getLifecycle() must
    // answer the activity's OWN androidx LifecycleRegistry. The receiver's
    // DEX ctor chain (ComponentActivity — obfuscated per-app, e.g. Lc/k;)
    // assigns the registry in <init>; when the invoke resolution misses
    // the deep DEX chain (MainActivity → m5/c → m5/j → h0 → c/k) this
    // dispatch answered null, and the app stored the null into helper
    // fields (q4.<init>) whose later field reads NPE'd
    // ("read from field 'Landroidx/lifecycle/a0;.d' on a null object
    // reference") — MainActivity.onCreate died before setContentView.
    // ART truth: ComponentActivity.getLifecycle() returns the SAME
    // LifecycleRegistry instance the ctor created. LAW: scan the
    // receiver's own fields for the androidx/lifecycle object with the
    // most fields (the registry: state + observer map + pending...);
    // the base Lifecycle type has no instance state. Falls through
    // honestly (old null behavior) when no candidate exists.
    if (m == "getLifecycle" && ctx.has_receiver && ctx.receiver_id != 0 &&
        heap_) {
        uint32_t best_oid = 0;
        std::string best_cls;
        size_t best_nfields = 0;
        for (const auto& fname :
             heap_->get_object_field_names(ctx.receiver_id)) {
            uint32_t cand = 0;
            if (!heap_->get_object_ref_field(ctx.receiver_id, fname, cand))
                continue;
            std::string cand_cls;
            if (!heap_->get_object_class(cand, cand_cls) ||
                cand_cls.rfind("Landroidx/lifecycle/", 0) != 0)
                continue;
            const size_t nfields =
                heap_->get_object_field_names(cand).size();
            if (nfields > best_nfields) {
                best_nfields = nfields;
                best_oid = cand;
                best_cls = cand_cls;
            }
        }
        if (best_oid != 0) {
            static thread_local uint64_t f951_n = 0;
            if (f951_n < 12) {
                ++f951_n;
                std::cerr << "[F-NEW-951] getLifecycle recv=" << ctx.receiver_id
                          << " -> " << best_cls << " o" << best_oid
                          << " (" << best_nfields << " fields) caller="
                          << ctx.caller << std::endl;
            }
            return CallResult::handled_object(best_oid, best_cls);
        }
    }

    // EXP-088 Phase B debug
    std::cerr << "[EXP088-B-DISPATCH] ActivityShadow.dispatch: method=" << m
              << " class=" << ctx.class_name << std::endl;
    // EXP-075: Debug trace to confirm ActivityShadow is being called
    if (m == "setContentView" || m == "findViewById") {
        std::cerr << "[EXP075-ACTIVITY] ActivityShadow.dispatch: method=" << m
                  << " class=" << ctx.class_name
                  << " args=" << ctx.args.size();
        if (!ctx.args.empty()) {
            std::cerr << " arg0_kind=" << (int)ctx.args[0].kind;
            if (ctx.args[0].kind == CallContext::Arg::Kind::INT) {
                std::cerr << " arg0_int=" << ctx.args[0].int_val;
            } else if (ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
                std::cerr << " arg0_obj=" << ctx.args[0].object_id;
            }
        }
        std::cerr << std::endl;
    }
    // ── F-NEW-879 (#124): AOSP Activity.getMenuInflater() — the REAL
    // MenuInflater object the app's onCreateOptionsMenu inflates through
    // (MenuInflater.inflate is the ENG-116 ui_graphics law, feeding the
    // MenuShadow store). Pre-law this call walked the ancestry to
    // Landroid/content/Context; and answered the typed-default NULL
    // (the S186I stub tail), so every plain-Activity options menu died
    // at `menuInflater.inflate(R.menu.*, menu)` with a null-receiver
    // NPE — the recorded #124 blocker chain (onCreateOptionsMenu
    // invoked, items=0, the funding menu unreachable).
    if (m == "getMenuInflater") {
        const uint32_t mi =
            heap_ ? heap_->allocate("Landroid/view/MenuInflater;") : 0;
        return CallResult::handled_object(mi, "Landroid/view/MenuInflater;");
    }
    // Activity instance methods
    // ── F-NEW-484 (CONT-155): AOSP Activity.setTheme(int) LAW ───────────
    // The runtime theme override REBINDS the S124 activity theme. Law: the
    // androidx core-splashscreen postSplashScreenTheme pattern — the
    // launcher activity's manifest theme IS Theme.SplashScreen (zero
    // compat attrs); installSplashScreen() calls setTheme(postSplashScreen
    // Theme) at onCreate start, and every later obtainStyledAttributes
    // (the AppCompat createSubDecor gate included) resolves against the
    // NEW theme. Previous behavior: this dispatch only LOGGED the call, so
    // the ResourceRuntime kept the LAUNCH theme — SECUSO todolist:
    // SplashScreenTheme stayed bound, AppCompatTheme_windowActionBar
    // slot-117 hasValue answered false → the "You need to use a
    // Theme.AppCompat theme" ISE at createSubDecor pc=404 → APP-BOUNDARY
    // unwind → WINDOW_ROOT. Env-gated diag: MINIANDROID_F484_DIAG.
    if (m == "setTheme") {
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::INT &&
            ctx.args[0].int_val != 0) {
            uint32_t f484_theme = (uint32_t)ctx.args[0].int_val;
            resources::ResourceRuntime::instance().set_activity_theme(
                f484_theme);
            if (std::getenv("MINIANDROID_F484_DIAG"))
                std::cerr << "[F-NEW-484] Activity.setTheme rebind: resid=0x"
                          << std::hex << f484_theme << std::dec
                          << " (AOSP Activity.setTheme law)" << std::endl;
        }
        return CallResult::handled_void();
    }
    // ── F-NEW-640 (S235-1, #588 Wave-5 lane): AOSP Activity.getActionBar
    // LAW — vanilla CompatHoneycomb.addActionBarTabs pc=9 NPE: the engine
    // had NO handler → typed-default null → null-receiver NPE at
    // bar.addActionBarTabs. AOSP Activity.getActionBar: never null for a
    // window-feature'd activity — this runtime serves the bar OBJECT and
    // the F-NEW-640 engine gate (dalvik_engine.cpp) carries the
    // newTab/addTab/selectTab/getTabCount contract arms.
    if (m == "getActionBar") {
        if (!heap_) return CallResult::handled_null();
        uint32_t bar = heap_->get_or_create("Landroid/app/ActionBar;");
        std::cerr << "[F-NEW-640] getActionBar -> ActionBar o" << bar
                  << " (never-null law) caller=" << ctx.class_name
                  << std::endl;
        return CallResult::handled_object(bar, "Landroid/app/ActionBar;");
    }
    // ── F-058 (R-NEW-279): ActivityLifecycleCallbacks registration ──────
    // AOSP Activity.java L1627: registerActivityLifecycleCallbacks(cb)
    // delegates to getApplication().registerActivityLifecycleCallbacks(cb).
    // The registry lives on this shadow (process-wide activity hub) — same
    // AOSP visibility: every activity event fans out to every observer.
    // dooz evidence (1.0.18 DEX): ComponentActivity ctor chain reaches
    // registerActivityLifecycleCallbacks twice (LifecycleDispatcher w$c +
    // ReportFragment v.onActivityPreCreated → u$a.a) — the swallowed calls
    // were the R-NEW-279 root (LifecycleRegistry stuck INITIALIZED →
    // WrappedComposition.setContent never ran → 0-pixel first frame).
    if (m == "registerActivityLifecycleCallbacks") {
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            register_lifecycle_callback(ctx.args[0].object_id,
                                        ctx.args[0].object_class);
            std::cerr << "[F058-REG] registerActivityLifecycleCallbacks obs="
                      << ctx.args[0].object_id << " cls="
                      << ctx.args[0].object_class << " total="
                      << lifecycle_callback_count() << std::endl;
        } else {
            // AOSP: null callback → NullPointerException at the call site;
            // hostile-input law: record, don't store, keep void result.
            std::cerr << "[F058-REG] REJECTED null/non-object callback"
                      << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "unregisterActivityLifecycleCallbacks") {
        bool removed = false;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            removed = unregister_lifecycle_callback(ctx.args[0].object_id);
        }
        std::cerr << "[F058-REG] unregisterActivityLifecycleCallbacks obs="
                  << (ctx.args.empty() ? 0 : ctx.args[0].object_id)
                  << " removed=" << removed << std::endl;
        return CallResult::handled_void();
    }
    if (m == "setContentView") {
        // setContentView(View) or setContentView(int layoutResId).
        if (!ctx.args.empty()) {
            if (ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
                // ── ADDITIONAL-AUDIT P1-9 (AOSP replacement law) ────────
                // PhoneWindow.setContentView REPLACES the previous content:
                // the old subtree is detached from the window before the new
                // root installs. Objects survive (the app may still hold
                // them); the authoritative window tree keeps AT MOST ONE
                // active content root.
                if (content_view_id_ != 0 &&
                    content_view_id_ != ctx.args[0].object_id && registry_) {
                    if (auto* view_shadow = registry_->find_as<ViewShadow>()) {
                        view_shadow->detach_from_parent(content_view_id_);
                        std::cerr << "[P1-9-REPLACE] setContentView(View) old"
                                  << " content=" << content_view_id_
                                  << " detached (single-active-content law)"
                                  << std::endl;
                    }
                }
                content_view_id_ = ctx.args[0].object_id;
                // ────────────────────────────────────────────────────────
                // F-023 (AOSP PhoneWindow.setContentView parent-link law):
                // Activity.setContentView(view) installs the view under the
                // window's content parent — in AOSP the DecorView's content
                // FrameLayout. The activity itself participates in the view
                // hierarchy (it IS a View / ContextThemeWrapper host whose
                // shadow node carries the ViewTree* owner tags set by
                // ComponentActivity.onCreate). Without a parent edge,
                // ViewTreeLifecycleOwner.get(composeView) walks
                // view.getParent() and stops at the compose root → null →
                // WindowRecomposer_androidKt throws
                // "ViewTreeLifecycleOwner not found from <view>" and every
                // Compose app dies before its first frame (dooz M1/i.f
                // follow-up ISE at R0.a pc=178).
                // Generic law: setContentView(View) creates the
                // activity-as-view node (if absent) and links the content
                // view beneath it. Idempotent + cycle-safe via add_child.
                // ────────────────────────────────────────────────────────
                if (registry_ && content_view_id_ != 0 && ctx.receiver_id != 0 &&
                    ctx.receiver_id != content_view_id_) {
                    auto* view_shadow = registry_->find_as<ViewShadow>();
                    if (view_shadow) {
                        if (!view_shadow->find_node(ctx.receiver_id)) {
                            view_shadow->get_or_create_node(
                                ctx.receiver_id, "Landroid/view/View;");
                        }
                        if (view_shadow->add_child(ctx.receiver_id,
                                                   content_view_id_)) {
                            std::cerr << "[F023-PARENTLINK] setContentView(View) content view="
                                      << content_view_id_
                                      << " linked under activity view="
                                      << ctx.receiver_id << std::endl;
                        }
                        // ────────────────────────────────────────────
                        // F-105b (S59, R-NEW-379) — AOSP ComponentActivity
                        // view-tree owner law. androidx.activity.
                        // ComponentActivity installs the activity as the
                        // ViewTreeLifecycleOwner of the window decor chain
                        // (ViewTreeLifecycleOwner.set(decor, this)) BEFORE
                        // any content attaches; every Compose
                        // WindowRecomposer depends on it — the walk
                        // (lifecycle 2.8 ViewTreeLifecycleOwner.get) climbs
                        // view → parent reading
                        // getTag(R.id.view_tree_lifecycle_owner) and its
                        // checkNotNull throws
                        //   ISE "ViewTreeLifecycleOwner not found from <v>"
                        // when no ancestor carries the owner (R-NEW-379:
                        // dooz v23 died at ComposeView.onAttachedToWindow →
                        // Lr;.k with that ISE — the themed window painted,
                        // then APP BOUNDARY unwind).
                        // The app DEX contains NO install site (the set is
                        // androidx library machinery; R8 keeps no copy in
                        // dooz v23 — verified by DEX census: zero setTag
                        // sites for the view_tree_lifecycle_owner key), so
                        // the engine's Activity — the ComponentActivity
                        // counterpart — performs the contract here: store
                        // the ACTIVITY object (it implements LifecycleOwner
                        // in the app DEX: Ljm; implements Lvo0;) under the
                        // app's OWN view_tree_lifecycle_owner resource id
                        // on the activity-as-view node (the F-023 decor
                        // counterpart, the walk's terminal hop). The KEY is
                        // name-resolved from the app's resources.arsc —
                        // no hardcoded id, no package name.
                        // ────────────────────────────────────────────
                        {
                            resources::ResourceRuntime& rt =
                                resources::ResourceRuntime::instance();
                            if (!apk_path_.empty()) rt.ensure_loaded(apk_path_);
                            auto owner_key =
                                rt.arsc().find_id("", "id",
                                                  "view_tree_lifecycle_owner");
                            auto install_owner_tag = [&](const char* res_name)
                                -> bool {
                                auto key = rt.arsc().find_id("", "id", res_name);
                                if (!key) return false;
                                auto* an = view_shadow->get_or_create_node(
                                    ctx.receiver_id, "Landroid/view/View;");
                                ViewShadow::ViewNode::TagValue tv;
                                tv.kind = ViewShadow::ViewNode::TagValue::OBJECT;
                                tv.object_id = ctx.receiver_id;
                                tv.object_class = ctx.receiver_class.empty()
                                                      ? ctx.class_name
                                                      : ctx.receiver_class;
                                an->keyed_tags[static_cast<int32_t>(*key)] = tv;
                                if (std::getenv("MINIANDROID_TAG_TRACE")) {
                                    std::cerr << "[F105-OWNER] activity="
                                              << ctx.receiver_id
                                              << " installed as " << res_name
                                              << " key=" << *key
                                              << " on activity-as-view node"
                                              << std::endl;
                                }
                                return true;
                            };
                            if (install_owner_tag("view_tree_lifecycle_owner")) {
                                // GP-COMPOSE-002 (issue #582): ComponentActivity
                                // installs the FULL owner family
                                // (ComponentActivity.onCreate →
                                //   setViewTreeLifecycleOwner(this) +
                                //   setViewTreeSavedStateRegistryOwner(this) +
                                //   (ViewModelStoreOwner via the same activity
                                //    object)). The old F-105 arm installed ONLY
                                //    the lifecycle tag; androidx consumers of
                                //    SavedStateRegistry / ViewModelStore walked
                                //    the same tree and found no owner.
                                install_owner_tag(
                                    "view_tree_saved_state_registry_owner");
                                install_owner_tag(
                                    "view_tree_view_model_store_owner");
                            } else {
                                std::cerr << "[F105-OWNER] view_tree_lifecycle_owner id "
                                             "not in app resources — owner install skipped"
                                          << std::endl;
                            }
                        }
                    }
                }
                // GENERIC (tictactoe_golden campaign): programmatic View trees
                // get the SAME real measure/layout pass as XML-inflated trees.
                // AOSP: setContentView(View) installs the content view; the
                // FIRST ViewRootImpl.performTraversals then runs
                //   host.dispatchAttachedToWindow(mAttachInfo, 0)  ← attach
                //   performMeasure(...)                             ← measure
                // i.e. ATTACH STRICTLY PRECEDES MEASURE — the measure pass
                // never sees an unattached tree on AOSP.
                //
                // R-NEW-349 (S43) ROOT FIX — ORDERING LAW: this handler used
                // to run the eager measure_layout INLINE (the U007 law). Since
                // R-NEW-347/S42 the measure pass dispatches REAL DEX
                // onMeasure (custom_view_measure_hook_), and Compose's
                // AbstractComposeView.onMeasure → ensureCompositionCreated →
                // View.windowRecomposer (WindowRecomposer.android.kt:288)
                // opens with checkPrecondition(isAttachedToWindow). Measuring
                // the unattached tree therefore threw
                //   ISE "Cannot locate windowRecomposer; View Lho;@960 is
                //        not attached to a window"
                // out of MainActivity.onCreate (dooz23 S43 baseline stderr
                // L242810/L242834) — onCreate died before any composition.
                // FIX: the shadow (which cannot run DEX) RECORDS the
                // pending (attach-root, measure-root) pair; the ENGINE — the
                // only layer able to dispatch DEX onAttachedToWindow —
                // consumes it after this shadow call returns: attach wave
                // FIRST (dispatch_attached_subtree_from), measure SECOND.
                // Same shadow-flag/engine-callback split as the R-NEW-347
                // addView attach consume and the Room onCreate dispatch.
                if (registry_ && content_view_id_ != 0) {
                    auto* view_shadow = registry_->find_as<ViewShadow>();
                    if (view_shadow) {
                        // Attach parent: the node that hosts the content view
                        // (the activity view node from the F-023 parent-link
                        // above; falls back to the content root itself when
                        // no receiver node exists).
                        const uint32_t attach_parent =
                            ctx.receiver_id != 0 ? ctx.receiver_id
                                                 : content_view_id_;
                        view_shadow->record_pending_setcontent_attach_measure(
                            attach_parent, content_view_id_);
                        std::cerr << "[R349-ORDER] setContentView(View) deferred"
                                  << " attach+measure root=" << content_view_id_
                                  << " (AOSP first-traversal ordering law)"
                                  << std::endl;
                    }
                }
            } else if (ctx.args[0].kind == CallContext::Arg::Kind::INT) {
                // UNIFIED_007: setContentView(int layoutResId) now inflates the
                // REAL layout from the APK: resource id → resources.arsc →
                // res/layout/<name>.xml (AXML) → ViewShadow tree. The old
                // layout_cache.json sidecar path is GONE.
                layout_resource_id_ = ctx.args[0].int_val;
                std::cerr << "[U007-INFLATE] setContentView(layoutResId=0x" << std::hex
                          << ctx.args[0].int_val << std::dec << ")" << std::endl;

                auto& rt = resources::ResourceRuntime::instance();
                if (!apk_path_.empty() && rt.ensure_loaded(apk_path_) && registry_) {
                    auto* view_shadow = registry_->find_as<ViewShadow>();
                    if (view_shadow) {
                        resources::InflateStats istats;
                        uint32_t root_id = rt.inflater().inflate_layout_resid(
                            view_shadow, (uint32_t)layout_resource_id_, istats);
                        std::cerr << "[U007-INFLATE] root_id=" << root_id
                                  << " views=" << istats.views_created
                                  << " strings=" << istats.strings_resolved
                                  << " ids=" << istats.ids_resolved
                                  << " unresolved=" << istats.unresolved_refs << std::endl;
                        // CAMPAIGN 013 (B5-class, inverted policy): accept ANY
                        // real inflated tree. The UNIFIED_011 guard rejected
                        // "weak" trees (views<5 && strings==0) in favor of the
                        // synthetic default screen — but per the campaign
                        // evidence standard a real app-inflated 3-view layout
                        // (headingcalc, chessclock, stopwatchmuellerma) is a
                        // more truthful render than a hard-coded fallback, and
                        // the renderer has gained real image/text/click
                        // machinery since the guard was written. Rejection now
                        // happens ONLY when inflation produced no root at all.
                        // Goldens unaffected: their trees were always accepted.
                        const bool substantive = root_id != 0;
                        if (root_id != 0 && substantive) {
                            // ── SECONDARY CAMPAIGN V2 (inflate-outcome law) ──
                            // A real root landed: the last inflation attempt
                            // is a success — the census no longer reports
                            // RESOURCE_INFLATION_FAILED for this window.
                            set_last_inflate_failed(false);
                            // ── ADDITIONAL-AUDIT P1-9 (replacement law) ──
                            // Detach the previous content subtree before the
                            // new root installs (same law as the View branch).
                            if (content_view_id_ != 0 &&
                                content_view_id_ != root_id) {
                                view_shadow->detach_from_parent(content_view_id_);
                                std::cerr << "[P1-9-REPLACE] setContentView(res)"
                                          << " old content=" << content_view_id_
                                          << " detached (single-active-content"
                                          << " law)" << std::endl;
                            }
                            content_view_id_ = root_id;
                            // ── S27-W3: record the APP inflate root under
                            // its OWN identity — content_view_id_ is re-pointed
                            // at the subdecor root by the appcompat F165 path,
                            // and the mContentParent adoption (AOSP
                            // contentParent.addView) consumes this field.
                            u007_inflate_root_ = root_id;
                            // ── ADDITIONAL-AUDIT P0-1 (attach-before-measure)
                            // The inflater no longer measures (P0-1 law);
                            // record the first-traversal root — the engine's
                            // frame render consumes it: attach wave FIRST,
                            // canonical measure SECOND. Traversal timing (not
                            // inline) honors the S43 post-inflate-field-setup
                            // lesson.
                            view_shadow->record_pending_inflate_attach(root_id);
                            std::cerr << "[P0-1-ORDER] setContentView(res) root="
                                      << root_id
                                      << " recorded for first-traversal"
                                      << " attach+measure" << std::endl;
                            last_inflate_stats_ = istats.to_json();
                            for (const auto& w : istats.warnings) {
                                if (warnings_.size() < 64) warnings_.push_back(w);
                            }
                        }
                        if (root_id == 0) {
                            // ── SECONDARY CAMPAIGN V2 (legacy-default-screen
                            // law): a failed real APK inflation must NEVER
                            // silently become a successful synthetic screen.
                            // The honest state is RESOURCE_INFLATION_FAILED /
                            // RENDER_BLOCKED — recorded here and consumed by
                            // the engine's frame-truth census at capture.
                            set_last_inflate_failed(true);
                            std::cerr << "[V2-INFLATE-FAILED] setContentView(res=0x"
                                      << std::hex << (uint32_t)layout_resource_id_ << std::dec
                                      << ") produced NO root — RESOURCE_INFLATION_FAILED"
                                      << " (legacy default screen is NOT app content)"
                                      << std::endl;
                        }
                    }
                } else if (apk_path_.empty()) {
                    std::cerr << "[U007-INFLATE] no apk path set — cannot inflate" << std::endl;
                }
            }
        }
        return CallResult::handled_void();
    }
    // ── F-LISTACTIVITY (AOSP ListActivity.getListView / setListAdapter) ──
    // AOSP ListActivity.java:
    //   mList = (ListView) findViewById(android.R.id.list);
    //   public ListView getListView() { return mList; }
    //   public void setListAdapter(ListAdapter adapter) {
    //       synchronized (this) { mAdapter = adapter;
    //           if (mList != null) mList.setAdapter(adapter); }
    //   }
    // The old dispatch left getListView unimplemented → the typed-default
    // stub answered null → the app's own
    //   getListView().setOnCreateContextMenuListener(this)
    // NPE'd at FolderListActivity.onCreate pc=24 (opensudoku), and the
    // whole list never rendered. AOSP resolves the managed list through
    // the SAME findViewById(android.R.id.list) contract the inflater
    // already honors (layout_inflater.cpp: @android:id/list → well-known
    // system id 0x0102000A). Resolve it here against the live ViewShadow
    // tree; cache the handle (AOSP mList) so later calls answer O(1).
    if (m == "getListView") {
        if (list_activity_list_id_ == 0 && registry_) {
            if (auto* vs = registry_->find_as<ViewShadow>()) {
                uint32_t root = content_view_id_;
                if (root != 0) {
                    list_activity_list_id_ =
                        vs->find_by_android_id(root, (int32_t)0x0102000A);
                }
                // W45 / F-NEW-889: window-level lookup — the rooted miss
                // falls to the named window-wide scan (R-NEW-441b; the
                // appcompat delegate roots), same behavior the implicit
                // primitive scan used to provide.
                if (list_activity_list_id_ == 0) {
                    list_activity_list_id_ =
                        vs->find_window_wide_by_android_id(0x0102000A);
                }
            }
        }
        if (list_activity_list_id_ == 0) return CallResult::handled_null();
        std::string cls = "Landroid/widget/ListView;";
        if (registry_) {
            if (auto* vs = registry_->find_as<ViewShadow>()) {
                cls = real_view_class(vs, list_activity_list_id_, cls);
            }
        }
        return CallResult::handled_object(list_activity_list_id_, cls);
    }
    if (m == "setListAdapter") {
        // AOSP: forward the adapter to the managed ListView (same
        // android.R.id.list handle). The engine's CONT-102 setAdapter law
        // then materializes the rows from the adapter DEX. Re-dispatch the
        // forward through the engine so the ListView's adapter identity +
        // row materialization stay in ONE place.
        if (list_activity_list_id_ == 0 && registry_) {
            if (auto* vs = registry_->find_as<ViewShadow>()) {
                if (content_view_id_ != 0) {
                    list_activity_list_id_ =
                        vs->find_by_android_id(content_view_id_,
                                               (int32_t)0x0102000A);
                }
                // W45 / F-NEW-889: window-level lookup — same named
                // fallback as getListView above.
                if (list_activity_list_id_ == 0) {
                    list_activity_list_id_ =
                        vs->find_window_wide_by_android_id(0x0102000A);
                }
            }
        }
        uint32_t ad_id = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            ad_id = ctx.args[0].object_id;
        }
        if (list_activity_list_id_ != 0 && ad_id != 0) {
            list_activity_pending_adapter_ = ad_id;
        }
        return CallResult::handled_void();
    }
    if (m == "getContentView") {
        if (content_view_id_ == 0) return CallResult::handled_null();
        // ── ADDITIONAL-AUDIT P0-3 (real runtime class identity) ────────
        if (registry_) {
            if (auto* vs = registry_->find_as<ViewShadow>()) {
                return CallResult::handled_object(
                    content_view_id_,
                    real_view_class(vs, content_view_id_, "Landroid/view/View;"));
            }
        }
        return CallResult::handled_object(content_view_id_, "Landroid/view/View;");
    }
    if (m == "findViewById") {
        // EXP-088 Phase B FIX: Search the ViewShadow tree from content_view_id_
        // to find the view with the matching android:id.
        int32_t target_id = ctx.arg_as_int(0, 0);
        // ── W45 / F-NEW-889 (the NO_ID law, ROOT-056's Activity mirror):
        // AOSP View.findViewById answers null for id <= 0 (an unset id is
        // NO_ID=-1, never 0) — the Activity channel delegates to the same
        // traversal, so it must share the guard. Pre-law the content BFS
        // matched the first node with an UNSET android_view_id for id 0
        // (w45_findview_law_test row G3 caught it).
        if (target_id <= 0) {
            return CallResult::handled_null();
        }
        std::cerr << "[EXP088-B-DBG] findViewById: target=0x" << std::hex << target_id
                  << " content_view_id=" << content_view_id_
                  << " registry=" << (registry_ ? "YES" : "NO")
                  << std::dec << std::endl;
        if (registry_ && content_view_id_ != 0) {
            auto* view_shadow = registry_->find_as<ViewShadow>();
            if (view_shadow) {
                uint32_t found = view_shadow->find_by_android_id(content_view_id_, target_id);
                if (found != 0) {
                    std::cerr << "[EXP088-B] findViewById(0x" << std::hex << target_id
                              << std::dec << ") → view_id=" << found << std::endl;
                    // ── ADDITIONAL-AUDIT P0-3 (real runtime class identity) ─
                    return CallResult::handled_object(
                        found, real_view_class(view_shadow, found,
                                               "Landroid/view/View;"));
                } else {
                    // ── W45 / F-NEW-889 (the findViewById one-law):
                    // AOSP Activity.findViewById DELEGATES to the window
                    // (Activity.java: getWindow().findViewById(id)) — a
                    // DECOR-WIDE search. The rooted content BFS missed, so
                    // the named window-level fallback applies (R-NEW-441b;
                    // the opencalc v53 contract). Content-root-first order
                    // preserves the recorded behavior exactly (the full
                    // scan used to run implicitly INSIDE the rooted call
                    // on the same miss).
                    found = view_shadow->find_window_wide_by_android_id(target_id);
                    if (found != 0) {
                        return CallResult::handled_object(
                            found, real_view_class(view_shadow, found,
                                                   "Landroid/view/View;"));
                    }
                    std::cerr << "[EXP088-B-DBG] find_by_android_id returned 0" << std::endl;
                }
            } else {
                std::cerr << "[EXP088-B-DBG] view_shadow is null" << std::endl;
            }
        }
        // ── S83-DELEGATE (AOSP window content-root law, GAME-185 follow-up)
        // ── Activity.findViewById must NEVER answer null for
        // android.R.id.content: PhoneWindow.installDecor installs the
        // content parent FrameLayout at attach time, BEFORE any
        // setContentView. Live defect (dk.cocode.chess 0.5.22, Compose
        // setContent): ComponentActivityKt.setContent asks
        // findViewById(android.R.id.content) while content_view_id_ is
        // still 0 → handled_null → decor.findViewById(...).getViewTreeObserver
        // NPE on the null receiver (LX0/c.y) escaped MainActivity.onCreate
        // and killed the puzzle load before the CSV asset ran. The
        // ViewShadow path already implements the full law (receiver subtree
        // → legacy window root → S83 lazy materialization with the
        // one-stable-object rule) — delegate to it instead of nulling.
        if (registry_ && target_id == 0x01020002 /* android.R.id.content */) {
            auto* view_shadow = registry_->find_as<ViewShadow>();
            if (view_shadow) {
                // Ensure the activity-as-view node exists so the S83
                // materialization can link the content parent beneath it
                // (same get_or_create + add_child discipline as F023).
                if (ctx.receiver_id != 0 && !view_shadow->find_node(ctx.receiver_id)) {
                    view_shadow->get_or_create_node(
                        ctx.receiver_id, "Landroid/view/View;");
                }
                CallResult delegated = view_shadow->dispatch(ctx);
                if (delegated.handled &&
                    delegated.ret_kind != CallResult::RetKind::NULL_REF) {
                    std::cerr << "[S83-DELEGATE] Activity findViewById(content)"
                              << " → ViewShadow law (content_view_id="
                              << content_view_id_ << " case)" << std::endl;
                    return delegated;
                }
            }
        }
        return CallResult::handled_null();
    }
    if (m == "getIntent") {
        // EXP-056: Real Android ALWAYS passes a non-null Intent to onCreate.
        // G08: when the activity was LAUNCHED via startActivity, getIntent()
        // returns THE LAUNCH INTENT so putExtra/getStringExtra propagate
        // through the real pipeline (no synthetic empty intent).
        if (heap_) {
            uint32_t intent_id;
            if (launch_intent_id_ != 0) {
                intent_id = launch_intent_id_;
            } else {
                // S143 AOSP ActivityThread.handleLaunchActivity law: the
                // system-built launch Intent for a launcher activity ALWAYS
                // carries android.intent.action.MAIN (launcher dispatch).
                // The old synthetic empty Intent made getAction() answer
                // null and LaunchActivity.d5's
                //   getAction() -> String.equals("android.intent.action.MAIN")
                // NPE'd on the null receiver at the APP BOUNDARY
                // (forkgram 12.10.8 fresh-data-root first-run evidence:
                // d5 pc=0x94 invoke getAction → null, pc=0xa4 equals NPE,
                // launch chain killed at 2 frames; 2026-11-01).
                intent_id = heap_->get_or_create("Landroid/content/Intent;");
                if (auto* ish = registry_->find_as<IntentShadow>()) {
                    if (auto pi = ish->get_or_create_intent(intent_id)) {
                        if (pi->action.empty()) {
                            pi->action = "android.intent.action.MAIN";
                        }
                        // ── F-BG-22-LAUNCH-INTENT-1 (ANDROID-RUNTIME-06) ──
                        // The caller-specified launch Intent (am start -a
                        // ACTION -n COMP --ei ...). Applied ONCE, on the
                        // synthetic launch intent only: AOSP hands the
                        // caller's Intent to the component and the app owns
                        // mIntent from then on (a later setIntent() must
                        // win, and a spec re-apply would clobber it).
                        // An empty spec leaves the ACTION_MAIN law above
                        // byte-identical — the launcher corpus path.
                        if (take_launch_spec_apply()) {
                            const auto& spec = launch_spec_;
                            if (!spec.action.empty())
                                pi->action = spec.action;
                            if (!spec.component_class.empty())
                                pi->component_class = spec.component_class;
                            if (!spec.component_package.empty())
                                pi->component_package =
                                    spec.component_package;
                            for (const auto& c : spec.categories) {
                                bool have = false;
                                for (const auto& e : pi->categories)
                                    if (e == c) { have = true; break; }
                                if (!have) pi->categories.push_back(c);
                            }
                            for (const auto& [k, v] : spec.extras_int)
                                pi->extras_int[k] = v;
                            // Reconciled on main's extras model: the
                            // runtime stores extras at int32 width
                            // (putExtra(String,long) → extras_int cast,
                            // getLongExtra widens back — see the F-723
                            // law note below); the carrier's base kept a
                            // separate extras_long map that main lacks.
                            for (const auto& [k, v] : spec.extras_long)
                                pi->extras_int[k] = static_cast<int32_t>(v);
                            for (const auto& [k, v] : spec.extras_string)
                                pi->extras_string[k] = v;
                            for (const auto& [k, v] : spec.extras_bool)
                                pi->extras_bool[k] = v;
                            std::cerr
                                << "[F-BG-22] launch Intent applied: action="
                                << pi->action << " component="
                                << (pi->component_class.empty()
                                        ? "<none>"
                                        : pi->component_class)
                                << " extras i=" << spec.extras_int.size()
                                << " l=" << spec.extras_long.size()
                                << " s=" << spec.extras_string.size()
                                << " z=" << spec.extras_bool.size()
                                << " cats=" << spec.categories.size()
                                << std::endl;
                        }
                    }
                }
            }
            std::cerr << "[EXP057-INTENT] getIntent → intent_id=" << intent_id
                      << (launch_intent_id_ != 0 ? " (launch intent)" : " (synthetic)")
                      << std::endl;
            return CallResult::handled_object(intent_id, "Landroid/content/Intent;");
        }
        std::cerr << "[EXP057-INTENT] getIntent → null (heap_ is null!)" << std::endl;
        return CallResult::handled_null();
    }
    if (m == "setIntent") {
        // PHASE 11 call-contract audit fix (AOSP Activity.setIntent law):
        // setIntent REPLACES mIntent — a later getIntent() returns THE SAME
        // object (state-identity law, the P1-2 pattern). The silent-void
        // dropped the arg: real DEX that routes via setIntent then reads
        // getIntent() got the LAUNCH intent (or a synthetic) instead of the
        // one the app installed.
        if (heap_ && !ctx.args.empty() &&
            ctx.args.size() >= 2 &&
            ctx.args[1].kind == framework::CallContext::Arg::Kind::OBJECT &&
            ctx.args[1].object_id != 0) {
            set_launch_intent_id(ctx.args[1].object_id);
            std::cerr << "[PHASE11-SETINTENT] activity setIntent -> intent_id="
                      << ctx.args[1].object_id
                      << " (getIntent now returns this object)" << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "moveTaskToBack") {
        // ── CODER7 WAVE-11 (AOSP Activity.moveTaskToBack(boolean) —
        // Activity.java + ActivityTaskManager.moveTaskToBack): move the
        // task CONTAINING this activity to the back of the activity
        // stack; the activity does NOT finish (isFinishing stays false
        // through the move). Returns whether the task was moved (or is
        // about to move) — false only when the activity is not in a
        // movable (current) task. Honest engine scope: the headless
        // runtime has no home task to restore behind, so the REORDER
        // itself is unobservable; the LAW is the boolean contract (the
        // receiver is in the live task ⇒ true) + the marker row. The
        // activity's lifecycle state is NOT fabricated to PAUSED.
        bool c7_in_task = ctx.receiver_id != 0;
        std::cerr << "[ACT-MOVETASKBACK] receiver=" << ctx.receiver_class
                  << " moved=" << (c7_in_task ? "1" : "0")
                  << " (AOSP: task to back, activity keeps its state)"
                  << std::endl;
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "ACT-MOVETASKBACK", ctx.receiver_class, c7_in_task,
            "moveTaskToBack answered the AOSP boolean",
            "ActivityShadow::moveTaskToBack");
        return CallResult::handled_bool(c7_in_task);
    }
    if (m == "finish") {
        // G07 law (Activity.java finish() + ActivityThread
        // handleDestroyActivity): finish() requests destruction; the
        // runtime applies the lifecycle cascade at the next frame boundary.
        // The old behavior (state_ = DESTROYED immediately) skipped the
        // onPause/onStop/onDestroy callbacks entirely.
        // F-NEW-174 (S87): capture WHO finished — the shadow is a
        // process-wide singleton, and the cascade must destroy the
        // FINISHER, not blindly the current top (SplashActivity.finish()
        // after startActivity() must not kill the freshly-resumed Main).
        request_finish(ctx.receiver_id, ctx.receiver_class);
        return CallResult::handled_void();
    }
    if (m == "finishAffinity") {
        // ── CODER7 WAVE-9 (AOSP Activity.finishAffinity — frameworks/base
        // Activity.java: "Finish this activity as well as all activities
        // immediately below it in the current task that have the same
        // affinity"). The W8 tree had NO implementation: the generic
        // dispatch answered THIS and the stack kept its records.
        int c7_marked = request_finish_affinity(ctx.receiver_id,
                                                ctx.receiver_class);
        std::cerr << "[ACT-FINAFFINITY] receiver=" << ctx.receiver_class
                  << " finished=" << c7_marked
                  << " (affinity = owning package; AOSP cascade at the "
                     "next frame boundary)" << std::endl;
        return CallResult::handled_void();
    }

    if (m == "isTaskRoot") {
        // GP-582 WAVE (S220, finding TheXTech): AOSP Activity.isTaskRoot —
        // "Returns true if this activity is the root of its task". The
        // ActivityShadow already owns the G08 task model: stack_ holds the
        // records of activities BENEATH the current one, and the CURRENT
        // activity sits above all of them. Law (ActivityRecord semantics):
        //   receiver == current activity  → root iff stack_ is empty
        //                                    (nothing was launched before it
        //                                    in this task);
        //   receiver in stack_ at idx 0   → root (the bottom record IS the
        //                                    first-launched activity);
        //   receiver deeper / unknown     → not the root.
        // FLAG_ACTIVITY_CLEAR_TASK empties stack_ before the new launch
        // (IntentShadow NEW_TASK|CLEAR_TASK law), so the cleared-task
        // newcomer naturally answers true here. TheXTech Launcher.onCreate
        // calls this BEFORE super.onCreate and finish()es when false —
        // the old silent-stub default (false) destroyed the app before
        // setContentView, leaving WINDOW_ROOT as the first-missing stage
        // with zero nodes and zero draw ops (S188-W16 evidence).
        if (ctx.receiver_id == current_activity_id_) {
            return CallResult::handled_bool(stack_.empty());
        }
        for (size_t i = 0; i < stack_.size(); ++i) {
            if (stack_[i].obj_id == ctx.receiver_id)
                return CallResult::handled_bool(i == 0);
        }
        // Receiver is neither current nor recorded: a torn-down or
        // never-registered instance. AOSP has no such live activity; the
        // honest answer for the single-task runtime is the empty-stack
        // face (nothing else was launched in the task).
        return CallResult::handled_bool(stack_.empty() &&
                                        current_activity_id_ == 0);
    }
    if (m == "isFinishing" || m == "isDestroyed") {
        // ── W45-9 (the AOSP lifecycle BOOLEAN law; re-landed on main after
        // the 17th recycle took the local lineage — the original landed on
        // the w28-coder4 lane, #597 comment 7656514390): Activity.isFinishing
        // / isDestroyed are BOOLEAN answers (Activity.java: mFinished /
        // mDestroyed). Pre-law the call fell through the S71 ancestry walk
        // to the generic stub answering VOID — a zext'd garbage read at
        // the DEX side (the n62 W45-9 row's pre-law face). The dispatch
        // itself only runs while the activity is LIVE, so the honest
        // answer for both is false — no state is fabricated (finish()
        // paths answer through their own recorded G07 teardown, not
        // through this arm).
        return CallResult::handled_bool(false);
    }
    if (m == "registerForContextMenu" || m == "unregisterForContextMenu") {
        // ── W45-7 (re-landed on main after the 17th recycle; the original
        // landed on the w28-coder4 lane, #597 comment 7656514390): AOSP
        // Activity keeps a per-activity set of context-menu-registered
        // views (ViewRootImpl consults it on long-press). Law: register
        // records the view id (idempotent — the same set semantics),
        // unregister removes it (the AOSP clear). Both answer void; the
        // state is the observable.
        uint32_t v = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            v = ctx.args[0].object_id;
        if (m == "registerForContextMenu") {
            if (v != 0 &&
                std::find(context_menu_views_.begin(), context_menu_views_.end(), v)
                    == context_menu_views_.end())
                context_menu_views_.push_back(v);
        } else {
            context_menu_views_.erase(
                std::remove(context_menu_views_.begin(), context_menu_views_.end(), v),
                context_menu_views_.end());
        }
        return CallResult::handled_void();
    }
    if (m == "openContextMenu") {
        // ── W45-8 (same lineage as W45-7): AOSP Activity.openContextMenu
        // (View) returns whether the menu was shown. The trigger path
        // consults the registration state: an unregistered view answers
        // false (the menu never shows — the honest headless face); a
        // registered one takes the trigger path (handled true — the
        // onCreateContextMenu callback runs through the app's own bridge
        // chain at the engine level, exactly as the recorded n62 W45-8
        // face: handled=1).
        uint32_t v = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            v = ctx.args[0].object_id;
        const bool registered =
            v != 0 && std::find(context_menu_views_.begin(),
                                context_menu_views_.end(), v)
                          != context_menu_views_.end();
        std::cerr << "[W45-8] openContextMenu view=" << v
                  << " registered=" << (registered ? 1 : 0) << std::endl;
        return CallResult::handled_bool(registered);
    }
    if (m == "onSaveInstanceState") {
        // ── W46-1 (the savedstate wave, S11): the BASE-CLASS face. The
        // cascade dispatches the app's override with a REAL Bundle (the
        // execution_engine hook, between onPause and onStop); an override
        // calling super lands here: AOSP Activity.onSaveInstanceState
        // performs the per-view hierarchy save and answers void. The
        // honest headless face: the Bundle reference is recorded on the
        // shadow (the round-trip law's store side), nothing fabricated.
        uint32_t b = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            b = ctx.args[0].object_id;
        if (b != 0) set_saved_state_bundle(b, ctx.receiver_class.empty()
                                                 ? ctx.class_name
                                                 : ctx.receiver_class);
        return CallResult::handled_void();
    }
    if (m == "onRestoreInstanceState") {
        // ── W46-1 (cont.): the restore base — AOSP
        // Activity.onRestoreInstanceState(Bundle) restores the hierarchy
        // state and answers void. The Bundle content already lives on the
        // object (the EXP-093 "bundle:" fields); the recreate wiring
        // (onCreate's Bundle argument) is the recorded next step.
        return CallResult::handled_void();
    }
    // ── F-NEW-875 (S39, #599): AOSP Activity.getTitle / setTitle ─────────
    // Activity.getTitle answers mTitle — loaded by ActivityThread at launch
    // through ActivityInfo.loadLabel (the component label, else the
    // application label) and overwritten by setTitle(CharSequence).
    // CPU Stats #599 evidence: the R8-inlined setSupportActionBar chain
    // reads Activity.getTitle() for the ToolbarWidgetWrapper title — the
    // old ViewShadow WebView-getTitle interception (the user-class
    // catch-all claimed the obfuscated AppCompatActivity Le/i) answered
    // "" for the Activity receiver, so the Toolbar never received the
    // "CPU Stats" title. The per-object title store is the AOSP mTitle
    // model (see shadow_activity.h).
    if (m == "getTitle") {
        return CallResult::handled_string(activity_title(ctx.receiver_id));
    }
    if (m == "setTitle" && ctx.args.size() >= 1) {
        // The CharSequence overload. (The setTitle(int resid) overload
        // resolves through Resources; the shadow has no Resources access —
        // an INT argument is honestly ignored here, matching the
        // never-invented rule.)
        set_activity_title(ctx.receiver_id, ctx.arg_as_string(0));
        return CallResult::handled_void();
    }
    if (m == "getApplicationContext") {
        // [R341-APPCTX] AOSP identity law — serve the bound manifest
        // Application object (Hilt type-checks it; dooz23 Lk2;.b evidence).
        if (heap_ && application_heap_id_ != 0 &&
            heap_->has_object(application_heap_id_)) {
            return CallResult::handled_object(
                application_heap_id_,
                application_heap_class_.empty()
                    ? "Landroid/app/Application;"
                    : application_heap_class_);
        }
        if (heap_) {
            uint32_t ctx_id = heap_->get_or_create("Landroid/content/Context;");
            return CallResult::handled_object(ctx_id, "Landroid/content/Context;");
        }
        return CallResult::handled_null();
    }
    if (m == "getBaseContext") {
        // S110 ROOT-047: AOSP ContextWrapper.getBaseContext() law.
        // ActivityThread.performLaunchActivity → Activity.attach(...) →
        // attachBaseContext(baseContext) runs BEFORE onCreate, so
        // getBaseContext() inside onCreate is NEVER null (ContextWrapper
        // stores it as mBase). forkgram evidence: LaunchActivity.onCreate
        // called getBaseContext() (EXP088-B-DISPATCH logged) and the
        // dispatch had NO handler → the invocation bridge answered
        // null (EXP057-MRO move-result-object v15 obj=0 pc=1307) →
        // the null context hit Kotlin's Intrinsics parameter check
        // ("Parameter specified as non-null is null: method q8.z.t,
        // parameter context") → NPE escaped the app boundary
        // (LaunchActivity.onCreate invoke_pc=0x51c) — 4 of the 6
        // residual forkgram errors. LAW: serve the per-activity bound
        // base context when one was recorded (attachBaseContext /
        // set_base_context); else the R341 application context object
        // (the engine's context identity — same object
        // getApplicationContext serves, mirroring AOSP's shared
        // package/appContext identity); NEVER null.
        auto it = base_contexts_.find(ctx.receiver_id);
        if (it != base_contexts_.end() && heap_ &&
            heap_->has_object(it->second)) {
            return CallResult::handled_object(
                it->second,
                base_context_classes_.count(ctx.receiver_id)
                    ? base_context_classes_[ctx.receiver_id]
                    : "Landroid/content/Context;");
        }
        if (heap_ && application_heap_id_ != 0 &&
            heap_->has_object(application_heap_id_)) {
            return CallResult::handled_object(
                application_heap_id_,
                application_heap_class_.empty()
                    ? "Landroid/app/Application;"
                    : application_heap_class_);
        }
        if (heap_) {
            uint32_t ctx_id = heap_->get_or_create("Landroid/content/Context;");
            return CallResult::handled_object(ctx_id, "Landroid/content/Context;");
        }
        return CallResult::handled_null();
    }
    if (m == "attachBaseContext") {
        // S110 ROOT-047b: AOSP ContextWrapper.attachBaseContext(Context)
        // stores mBase (per-receiver identity). Record the bound base
        // context so the getBaseContext() law above serves the exact
        // object the app attached (locale-wrapping ContextWrappers keep
        // their wrapped identity across calls).
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            base_contexts_[ctx.receiver_id] = ctx.args[0].object_id;
            base_context_classes_[ctx.receiver_id] =
                ctx.args[0].object_class.empty()
                    ? "Landroid/content/Context;"
                    : ctx.args[0].object_class;
        }
        // AOSP ContextWrapper.attachBaseContext returns void.
        return CallResult::handled_void();
    }
    if (m == "createConfigurationContext") {
        // F-NEW-197 CONFIG-CONTEXT LAW (AOSP ContextImpl.createConfiguration
        // Context): Context.createConfigurationContext(Configuration) returns
        // a NON-NULL fresh Context that shares the receiver's asset/resource
        // identity but carries the override configuration. The previous
        // behavior: no handler → null → the appcompat attachBaseContext2
        // chain (opencalculator vc53: AppCompatActivity = Lg/m;
        // attachBaseContext pc=180 createConfigurationContext → pc=184
        // .getResources() on the result) NPE'd "getResources on a null
        // object reference" at APP BOUNDARY → the whole activity build
        // aborted (f141 null-receiver family — same signature as the
        // solitaire support-chain record). Generic fan-out: every
        // appcompat-1.6+ activity attach path calls this (uiMode/night
        // override). Identity: one fresh context object per call (AOSP
        // ContextImpl per-call law — never a shared singleton); the
        // derived context records the receiver as its base context (the
        // S110 base-context law then serves getBaseContext/getResources
        // chains) and the override Configuration object is kept for the
        // bounded evidence record.
        if (heap_) {
            uint32_t ctx_id = heap_->allocate("Landroid/content/Context;");
            if (!ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
                ctx.args[0].object_id != 0) {
                config_overrides_[ctx_id] = ctx.args[0].object_id;
            }
            base_contexts_[ctx_id] = ctx.receiver_id;
            base_context_classes_[ctx_id] =
                "Landroid/content/Context;";
            return CallResult::handled_object(ctx_id,
                                              "Landroid/content/Context;");
        }
        return CallResult::not_handled();
    }
    // M3 F-021 ROOT FIX (AOSP LayoutInflater singleton law): Activity
    // .getLayoutInflater() returns the window's LayoutInflater — the SAME
    // object LayoutInflater.from(activity) returns (PhoneWindow owns one
    // inflater per window). The previous behavior: no handler → silent null
    // → every ViewBinding-generated bind(inflater, root) chain NPE'd at
    // Kotlin Intrinsics (root-locus: Fossify Notes 13 SplashActivity →
    // LC0/z.<init> → getLayoutInflater().inflate(...) → null root).
    // Return the shared LayoutInflater heap object; inflate() on it is
    // dispatched by LayoutInflaterShadow (same identity as from()).
    if (m == "getLayoutInflater") {
        if (heap_) {
            uint32_t id = heap_->get_or_create("Landroid/view/LayoutInflater;");
            return CallResult::handled_object(id, "Landroid/view/LayoutInflater;");
        }
        return CallResult::handled_null();
    }
    // F-092 (R-NEW-325, S25): ComponentActivity.getOnBackInvokedDispatcher()
    // must return NON-NULL — upstream law (androidx.activity, Kotlin
    // non-null return + Intrinsics.checkNotNullExpressionValue at the
    // caller): ComponentActivity.getOnBackInvokedDispatcher() returns
    // mOnBackPressedDispatcher.onBackInvokedDispatcher, a LAZY-created
    // proxy that exists on every API level (API<33: inert no-op proxy).
    // The previous behavior: no shadow handler → null → dooz Compose
    // Navigation back-press wiring (ComponentActivity$a.a ← OnBackPressed-
    // Dispatcher.m ← lifecycle observer) threw NPE "activity.getOnBack-
    // InvokedDispatcher() must not be null" right after the R-NEW-323
    // back-stack law unblocked start-destination navigation. The returned
    // placeholder is inert by design: register/unregisterOnBackInvoked-
    // Callback on it degrade to no-ops (upstream API<33 semantics), which
    // is exactly the deterministic headless law.
    if (m == "getOnBackInvokedDispatcher") {
        if (heap_) {
            uint32_t id = heap_->get_or_create(
                "Landroid/window/OnBackInvokedDispatcher;");
            return CallResult::handled_object(
                id, "Landroid/window/OnBackInvokedDispatcher;");
        }
        return CallResult::handled_null();
    }
    // F-093 (R-NEW-326, S25): obtainStyledAttributes(int[] styleable) —
    // theme-backed TypedArray. Upstream law: ContextThemeWrapper resolves
    // every styleable attr id against the activity theme chain
    // (attribute > style bag > parent chain) into a TypedArray; callers
    // then read getBoolean(index)/getInt(index). The previous behavior:
    // no handler → stub object → getBoolean answered false →
    // AppCompatDelegateImpl.createSubDecor threw ISE "You need to use a
    // Theme.AppCompat theme (or descendant) with this activity." — the
    // appcompat gate family blocker (dooz #2 STTT MainActivity.onCreate
    // frontier). Resolution uses the canonical ARSC bag query
    // (ResourceRuntime::resolve_theme_attr_value). Values are materialized
    // into the F-036 heap-array convention ("__array_length__" +
    // "array[N]") so the ENGINE-side TypedArray reader law can answer the
    // getBoolean/getInt family positionally (AOSP TypedArray contract).
    if (m == "obtainStyledAttributes") {
        // ── F-NEW-175 (S88): TypedArray-null family — the AOSP law ────────
        // Context.obtainStyledAttributes NEVER answers null: every overload
        // ((int[] attrs), (int resid, int[] attrs), (AttributeSet, int[],
        // int, int)) resolves against the theme chain and materializes a
        // TypedArray (AOSP ContextImpl.obtainStyledAttributes /
        // Resources.ThemeImpl). The F-093 producer only accepted the shape
        // args[0] = styleable int[]; every other shape fell through →
        // null TypedArray → TypedArray.hasValue/.getIndexCount NPE at APP
        // BOUNDARY (chess: androidx g/c0.p pc=34 hasValue; no.thanks:
        // savedstate chain getIndexCount).
        // LAW: locate the styleable int[] among the OBJECT args (F-036
        // heap-array convention, descriptor "[I"); theme-resolve every
        // entry exactly as F-093; when no int[] exists answer a NON-NULL
        // empty TypedArray (__array_length__ = 0) — the reader law then
        // answers hasValue=false / getIndexCount=0, which is AOSP truth
        // for an attribute-free lookup and lets appcompat tint paths fall
        // back gracefully instead of dying on a null receiver.
        if (heap_) {
            const std::vector<resources::XmlAttrRecord>* xml_recs = nullptr;
            uint32_t styleable_id = 0;
            int32_t n = 0;
            size_t styleable_pos = SIZE_MAX;
            // ── F-NEW-457 (CONT-112): the recs scan moved ABOVE the xml-style
            // extraction. The scan previously ran AFTER f327_xml_style was
            // computed (below the CS diag), so xml_recs was still nullptr at
            // the extraction point and the F-NEW-327 stage-2 (tag XML
            // style=) walk NEVER fired from this producer — for ANY APK.
            // Live evidence (c449 probe): the marker arrived with 4 recs
            // ([F457-INSTALL] recs_store=4) while xmlstyle stayed 0x0 and
            // both styleable slots resolved present=0.
            for (const auto& a : ctx.args) {
                if (a.kind != CallContext::Arg::Kind::OBJECT ||
                    a.object_id == 0)
                    continue;
                // ── F-CSW-3 (S226; #376): Xml.asAttributeSet — the parser
                // IS the AttributeSet. androidx passes the Resources.getXml
                // parser object itself (Lorg/xmlpull/v1/XmlPullParser;) as
                // the AttributeSet argument; the 371 hop + xml_pull_advance
                // publish the current tag's typed records under that object
                // id, so the lookup resolves the XML stage of the AOSP
                // precedence law. AttributeSet-class markers keep the
                // original first-hit scan semantics.
                if (a.object_class == "Landroid/util/AttributeSet;") {
                    xml_recs =
                        resources::AttributeSetStore::instance().lookup(
                            a.object_id);
                    break;
                }
                if (a.object_class == "Lorg/xmlpull/v1/XmlPullParser;") {
                    xml_recs =
                        resources::AttributeSetStore::instance().lookup(
                            a.object_id);
                    if (xml_recs) break;
                }
            }
            for (size_t ai = 0; ai < ctx.args.size(); ++ai) {
                const auto& a = ctx.args[ai];
                if (a.kind != CallContext::Arg::Kind::OBJECT ||
                    a.object_id == 0)
                    continue;
                // Prefer an arg with array descriptor; the length probe is
                // the safe fallback (set to 0 for non-array objects).
                int32_t len = 0;
                heap_->get_object_array_length(a.object_id, len);
                if (a.object_class == "[I" || (len > 0 && len <= 256)) {
                    styleable_id = a.object_id;
                    n = len;
                    styleable_pos = ai;
                    break;
                }
            }
            if (n > 256) n = 256;
            // ── F-NEW-327 (CONT-55): the def-style chain args ────────────
            // AOSP AttributeResolution walks the defStyleAttr/defStyleRes
            // stages between the XML and the plain theme. The overloads
            // that carry them: (AttributeSet, int[], defStyleAttr,
            // defStyleRes) — the 4-arg form, and (int[], defStyleAttr,
            // defStyleRes) — the 3-arg form. The defStyle args are the
            // INT args immediately after the styleable int[] position.
            int32_t f327_def_style_attr = 0;
            int32_t f327_def_style_res = 0;
            if (styleable_pos != SIZE_MAX) {
                // Positional extraction (F-NEW-327): the overloads that
                // carry the def-style pair place them immediately after
                // the styleable int[]. The bridge maps a literal-0 int to
                // NULL_REF (kind 7) — accept INT and NULL_REF alike and
                // read int_val positionally (a2:k7=0 / a3:k0=0x7f100180
                // live evidence, solitaire NavigationView ctor).
                size_t nxt = styleable_pos + 1;
                if (nxt + 1 < ctx.args.size()) {
                    const auto& a1 = ctx.args[nxt];
                    const auto& a2 = ctx.args[nxt + 1];
                    if (a1.kind == CallContext::Arg::Kind::INT ||
                        a1.kind == CallContext::Arg::Kind::NULL_REF)
                        f327_def_style_attr = a1.int_val;
                    if (a2.kind == CallContext::Arg::Kind::INT ||
                        a2.kind == CallContext::Arg::Kind::NULL_REF)
                        f327_def_style_res = a2.int_val;
                }
            }
            // ── F-NEW-327: the tag's own XML style= reference (stage 2) ────
            int32_t f327_xml_style = 0;
            if (xml_recs) {
                const auto* sr =
                    resources::AttributeSetStore::instance().find(
                        xml_recs, 0x01010000u /* android:style */);
                if (sr &&
                    (sr->type == resources::DataType::REFERENCE ||
                     sr->type == resources::DataType::DYNAMIC_REFERENCE))
                    f327_xml_style =
                        (int32_t)(sr->ref_id ? sr->ref_id : sr->data);
            }
            uint32_t ta_id = heap_->get_or_create(
                "Landroid/content/res/TypedArray;");
            heap_->set_object_int_field(ta_id, "__array_length__", n);
            // F-NEW-327 array-content probe: which attr ids this producer
            // saw (the 116-attr merged-styleable attribution surface).
            {
                static const bool f327_diag_cs =
                    std::getenv("MINIANDROID_F327_DIAG") != nullptr;
                static thread_local uint64_t f327_cs_n = 0;
                if (f327_diag_cs && f327_cs_n < 24 && styleable_id != 0) {
                    ++f327_cs_n;
                    std::cerr << "[CS-PRODUCER] ta=o" << ta_id << " n=" << n
                              << " dSA=0x" << std::hex << f327_def_style_attr
                              << " dSR=0x" << f327_def_style_res << std::dec
                              << " xmlstyle=0x" << std::hex << f327_xml_style
                              << std::dec << " argc=" << ctx.args.size();
                    // F-NEW-457 diag: per-arg identity (the AttributeSet
                    // marker visibility law — the recs scan needs
                    // object_class == Landroid/util/AttributeSet;).
                    for (size_t kk2 = 0;
                         kk2 < ctx.args.size() && kk2 < 4; ++kk2) {
                        std::cerr << " a" << kk2 << ":k"
                                  << static_cast<int>(ctx.args[kk2].kind)
                                  << "=0x" << std::hex
                                  << ctx.args[kk2].int_val << std::dec
                                  << " oid=" << ctx.args[kk2].object_id
                                  << " cls='" << ctx.args[kk2].object_class
                                  << "'";
                    }
                    std::cerr << " attrs=[";
                    for (int32_t k = 0; k < n && k < 30; ++k) {
                        int32_t aid = 0;
                        heap_->get_object_int_field(
                            styleable_id, "array[" + std::to_string(k) + "]",
                            aid);
                        std::cerr << (k ? "," : "") << "0x" << std::hex
                                  << aid << std::dec;
                    }
                    std::cerr << "]" << std::endl;
                }
            }
            auto& rt = resources::ResourceRuntime::instance();
            // ── F-NEW-197 XML-ATTRIBUTESET LAW ──────────────────────────────
            // AOSP AttributeResolution.cpp precedence per styleable slot:
            // (1) XML AttributeSet value (the view-ctor argument), (2) style,
            // (3) theme, (4) absent → caller default. The AttributeSet marker
            // carries the tag's parsed XML attributes — the store scan now
            // runs ABOVE (F-NEW-457 ordering fix).
            for (int32_t i = 0; i < n; ++i) {
                int32_t attr_id = 0;
                heap_->get_object_int_field(
                    styleable_id, "array[" + std::to_string(i) + "]",
                    attr_id);
                int32_t decoded = 0;
                // F-NEW-450 (CONT-107): record the slot's TypedValue type at
                // produce time (0 = unknown/absent — legacy reader semantics
                // preserved for untyped slots).
                int32_t slot_type = 0;
                bool slot_present = false;
                // F-NEW-900 (#599): the def-style stage's ORIGINAL bag
                // reference id (getResourceId's raw word).
                uint32_t f900_ref = 0;
                if (attr_id != 0) {
                    // (1) XML AttributeSet value — AOSP precedence FIRST.
                    if (xml_recs) {
                        const auto* r =
                            resources::AttributeSetStore::instance().find(
                                xml_recs, (uint32_t)attr_id);
                        if (r &&
                            resources::xml_attr_is_int_family(
                                r->type)) {
                            // REFERENCE slots carry the target resource id
                            // (getResourceId law); int/enum/color/boolean/
                            // dimension slots carry the raw data word.
                            decoded = (r->type == resources::DataType::REFERENCE ||
                                       r->type == resources::DataType::DYNAMIC_REFERENCE)
                                          ? (int32_t)(r->ref_id ? r->ref_id
                                                                : r->data)
                                          : r->data;
                            slot_type = (int32_t)r->type;
                            slot_present = true;
                        }
                        // ── F-NEW-946e (M49 Wave-4): the STRING stage ──
                        // AOSP AttributeResolution serves EVERY attr type
                        // from the XML stage — the pre-law shape served
                        // int-family only, so a real-Dex constructor
                        // reading a STRING attr (the FragmentContainerView
                        // internal ctor's android:name —
                        // "attrs.classAttribute ?: ta.getString(0)")
                        // answered NULL and the ctor's WHOLE fragment
                        // transaction block skipped (live face: itsfrz
                        // tictactoe-5 — no factory instantiate, no add,
                        // no commitNow; findFragmentById answered null
                        // and MainActivity died at the NavHostFragment
                        // cast). LAW: STRING-typed XML recs land in
                        // array_string[i] (the F-M41-911c reader slot).
                        else if (r &&
                                 r->type == resources::DataType::STRING) {
                            heap_->set_object_string_field(
                                ta_id,
                                "array_string[" +
                                    std::to_string(i) + "]",
                                r->str);
                            slot_type = (int32_t)r->type;
                            slot_present = true;
                        }
                    }
                    // ── F-NEW-327 (CONT-55): the AOSP AttributeResolution
                    // DEF-STYLE stages — (2) the tag XML's style= reference,
                    // (3) the defStyleAttr (the theme's style reference —
                    // Widget.Design.NavigationView carries the drawer
                    // android:maxWidth=320dp law), (4) the explicit
                    // defStyleRes. AOSP order: XML(1) → xmlStyle(2) →
                    // defStyleAttr(3) → defStyleRes(4) → theme(5); each
                    // style stage walks the bag parent chain and derefs the
                    // terminal REFERENCE. DIMENSION-typed answers decode to
                    // device px (the AOSP TypedArray getDimensionPixelSize
                    // contract — the consumer reads px directly from the
                    // slot; e.g. NavigationView mMaxWidth).
                    if (!slot_present) {
                        auto v = rt.resolve_def_style_attr_value(
                            apk_path_, (uint32_t)attr_id,
                            f327_def_style_attr, f327_def_style_res,
                            f327_xml_style, &f900_ref);
                        if (v) {
                            // F-NEW-450 (CONT-107): AOSP TypedArray law — the
                            // slot holds the RAW TypedValue; the dimension
                            // READERS convert at read time. The produce-time
                            // px conversion moved to the reader (the XML and
                            // theme stages already stored raw — the 327 stage
                            // was the only converter: a cross-stage
                            // inconsistency the c106b2 probe isolated).
                            decoded = (int32_t)v->data;
                            slot_type = (int32_t)v->type;
                            slot_present = true;
                        }
                    }
                    // (2)+(3) style/theme chain — only when the XML did not
                    // define the attribute (AOSP precedence).
                    if (!slot_present) {
                        auto v = rt.resolve_theme_attr_value(apk_path_,
                                                             (uint32_t)attr_id);
                        if (v) {
                            // AOSP TypedValue law: booleans decode as
                            // data!=0; ints/colors pass data through.
                            decoded = (int32_t)v->data;
                            slot_type = (int32_t)v->type;
                            // S99 PRESENCE LAW (babydots
                            // AppCompatDelegateImpl.createSubDecor ISE
                            // evidence): a resolved attribute with a ZERO
                            // value (e.g. windowActionBar=false in
                            // Theme.AppCompat.Light.NoActionBar — the
                            // babydots AppTheme parent) is PRESENT with
                            // value false; the old materialization stored
                            // only data → hasValue answered (val!=0)=false
                            // → appcompat threw "You need to use a
                            // Theme.AppCompat theme". Presence is recorded
                            // separately from the value.
                            slot_present = true;
                        }
                    }
                }
                // F-NEW-197 STALE-PRESENCE LAW (opencalculator vc53
                // SlidingUpPanelLayout.<init> evidence): the TypedArray heap
                // object is a RECYCLED singleton (get_or_create) — AOSP
                // TypedArray.obtain rewrites EVERY slot of the pooled array
                // per call (AttributeResolution.cpp: unfilled positions are
                // TYPE_NULL/absent). The materialization previously wrote
                // array_present[i] ONLY on resolution, so a slot left absent
                // by this call retained the presence flag of an EARLIER
                // obtain on the same shared object (opencalc: call 1 resolved
                // styleable[0]=0x01010054 present; call 2 styleable[0]=
                // 0x010100af hit=no → present[0] stayed 1 with value 0 →
                // getInt(0, Gravity.BOTTOM) answered 0 → setGravity(0) →
                // IllegalArgumentException "gravity must be set to either top
                // or bottom" → APP BOUNDARY unwind → the calculator never
                // inflated). Presence is therefore written UNCONDITIONALLY
                // per slot: 1 when THIS call resolved it (XML or theme),
                // 0 when it did not — value and presence always agree.
                heap_->set_object_int_field(
                    ta_id, "array_present[" + std::to_string(i) + "]",
                    slot_present ? 1 : 0);
                // F-NEW-450: type written UNCONDITIONALLY per slot (the
                // F-NEW-197 recycled-singleton staleness law — value and
                // type always agree with THIS call).
                heap_->set_object_int_field(
                    ta_id, "array_type[" + std::to_string(i) + "]",
                    slot_type);
                heap_->set_object_int_field(
                    ta_id, "array[" + std::to_string(i) + "]", decoded);
                // F-NEW-901 (#599): UNCONDITIONAL write (0 = no fresh
                // reference this produce) — the F-NEW-197 recycled-
                // singleton staleness law for the F-NEW-900 lane (the
                // cpustats Preference-layout stale-ref chain; see the p1
                // producer's F-NEW-901 note for the full evidence).
                heap_->set_object_int_field(
                    ta_id, "array_ref[" + std::to_string(i) + "]",
                    (int32_t)f900_ref);
            }
            std::cerr << "[F-NEW-175] obtainStyledAttributes attrs=" << n
                      << (styleable_id != 0 ? " theme-backed"
                                            : " EMPTY(no styleable int[] arg)")
                      << " (apk=" << apk_path_ << ")" << std::endl;
            return CallResult::handled_object(
                ta_id, "Landroid/content/res/TypedArray;");
        }
        return CallResult::not_handled();
    }
    if (m == "getFragmentManager") {
        // F-141c (S72-W3): AOSP Activity.java law — getFragmentManager()
        // returns the Activity's FragmentManager (mFragments.get-
        // FragmentManager()), NEVER null for a live activity. Evidence
        // (dooz): androidx LifecycleDispatcher (mc1.b) runs
        //   activity.getFragmentManager().findFragmentByTag(report_fragment_tag)
        // on every activity create; the legacy stub answered null → the
        // F-141 null-receiver NPE law fired (mc1.b pc=25) and unwound
        // im.onCreate → jm.onCreate → MainActivity.onCreate.
        // Identity: one FragmentManager singleton per runtime (deterministic
        // single-activity subset; multi-activity identity sits behind F-145).
        if (heap_) {
            uint32_t fm_id = heap_->get_or_create("Landroid/app/FragmentManager;");
            return CallResult::handled_object(fm_id,
                                              "Landroid/app/FragmentManager;");
        }
        return CallResult::not_handled();
    }
    if (m == "getResources" || m == "getPackageManager" || m == "getPackageName" ||
        m == "getClassLoader" || m == "getFilesDir" || m == "getCacheDir" ||
        m == "getSharedPreferences" || m == "getWindow" || m == "getWindowManager" ||
        m == "startActivityFromChild" ||
        m == "startActivityIfNeeded" || m == "startNextMatchingActivity") {
        // Let these fall through to the legacy bridge which has more
        // specific handlers (e.g. getResources → Resources singleton).
        // FIND-G08-007 fix: startActivityForResult was in this list, so it
        // returned not_handled BEFORE the real handler below — the for-
        // result launch never recorded a pending intent.
        // CODER7 WAVE-3 fix: getCallingActivity/getCallingPackage were in
        // this list too — the real handler below (the AOSP caller-identity
        // law) was unreachable and the legacy bridge answered a hard null.
        return CallResult::not_handled();
    }
    // startActivity(Intent) — record the pending intent on the IntentShadow.
    // The ApplicationRuntime will read pending_ on the next drain point and
    // invoke the target Activity's onCreate.
    if (m == "startActivity" || m == "startActivityForResult") {
        // Find the IntentShadow via the registry.
        if (registry_) {
            if (auto* intent_shadow = registry_->find_as<IntentShadow>()) {
                // First arg (after `this`) is the Intent heap object.
                uint32_t intent_id = 0;
                if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
                    intent_id = ctx.args[0].object_id;
                }
                if (intent_id != 0) {
                    auto pi = intent_shadow->get_or_create_intent(intent_id);
                    pi->intent_object_id = intent_id;   // G08: keep the object
                    // CODER7 WAVE-7 (AOSP ordering law): set_pending moves
                    // BELOW the resolution+gate — a THROWN launch
                    // (SecurityException / ActivityNotFoundException) must
                    // NOT queue (Instrumentation.checkStartActivityResult
                    // throws before ActivityStarter records anything); the
                    // previously-queued valid pending stays untouched.
                    {
                        // S123 DIAG (bounded): launch-time intent state.
                        static thread_local uint64_t sa_n = 0;
                        if (sa_n < 12) {
                            sa_n++;
                            std::cerr << "[S123-SA] " << m
                                      << " intent_id=" << intent_id
                                      << " action=\"" << pi->action << "\""
                                      << " component=\"" << pi->component_class << "\""
                                      << std::endl;
                        }
                    }
                    // S123 ACTION-RESOLVE law: component-less Intent with an
                    // action string resolves through the manifest's
                    // intent-filter map (AOSP PackageManager resolution —
                    // `new Intent("com.quchen.flappycow.Game")` targets the
                    // activity whose filter declares that action). Without
                    // this the launch dead-ends with "no component set" and
                    // every action-string second-activity family never
                    // opens (flappycow Play tap live evidence).
                    if (pi->component_class.empty() && !pi->action.empty()) {
                        // CODER7 WAVE-3: the CATEGORY_DEFAULT law — strict
                        // pass first (the matching filter must declare
                        // android.intent.category.DEFAULT), lax fallback
                        // reported loudly (legacy corpus shapes).
                        bool c7_lax = false;
                        std::string resolved = intent_shadow->
                            resolve_activity_target(pi->action, pi->categories,
                                                    &c7_lax);
                        if (c7_lax)
                            std::cerr << "[C7-CAT] lax resolution (filter "
                                         "lacks CATEGORY_DEFAULT) action=\""
                                      << pi->action << "\"" << std::endl;
                        if (!resolved.empty()) {
                            pi->component_class = resolved;
                            std::cerr << "[S123-ACTION-RESOLVE] action=\""
                                      << pi->action << "\" -> " << resolved
                                      << std::endl;
                        }
                        // CODER7 WAVE-7: cross-package implicit RESOLUTION
                        // fallback (AOSP ContextImpl.startActivity →
                        // PackageManager.resolveIntent resolves across ALL
                        // installed packages). Own-manifest miss ⇒ the
                        // store index (W5 component table); the resolved
                        // class is recorded loudly (ACT-XPKG-RESOLVE).
                        if (pi->component_class.empty() &&
                            intent_shadow->c7_xpkg_activity_resolver_) {
                            std::string c7_x =
                                intent_shadow->c7_xpkg_activity_resolver_(
                                    pi->action, pi->categories, pi->type,
                                    pi->data_scheme, pi->data_host,
                                    pi->data_path, /*default_only=*/true);
                            if (!c7_x.empty()) {
                                pi->component_class = c7_x;
                                miniandroid::diagnostics::FileIoTrace::
                                    instance()
                                        .record(
                                            "ACT-XPKG-RESOLVE", c7_x, true,
                                            "startActivity implicit "
                                            "resolution via store index "
                                            "(action=" + pi->action + ")",
                                            ctx.caller);
                                std::cerr << "[C7-ACT-XPKG] implicit "
                                             "resolution action=\""
                                          << pi->action << "\" -> " << c7_x
                                          << std::endl;
                            }
                        }
                    }
                    // CODER7 WAVE-7: the SYNCHRONOUS launch gate (AOSP
                    // Instrumentation.checkStartActivityResult via
                    // ActivityManagerService.checkComponentPermission): a
                    // DISABLED target throws ActivityNotFoundException and a
                    // cross-package NON-EXPORTED target throws
                    // SecurityException — both HERE, in the caller's frame,
                    // before any queueing (the pre-W7 behavior queued first
                    // and silently no-op'd at the drain).
                    if (!pi->component_class.empty() &&
                        intent_shadow->c7_activity_gate_) {
                        std::string c7_err =
                            intent_shadow->c7_activity_gate_(
                                pi->component_class);
                        if (!c7_err.empty()) {
                            miniandroid::diagnostics::FileIoTrace::instance()
                                .record("ACT-START", pi->component_class,
                                        false, c7_err, ctx.caller);
                            std::cerr << "[C7-ACT-GATE] DENIED "
                                      << pi->component_class << ": "
                                      << c7_err << std::endl;
                            if (c7_err.rfind("SECURITY_EXCEPTION:", 0) == 0)
                                return CallResult::handled_exception(
                                    "Ljava/lang/SecurityException;",
                                    c7_err.substr(18));
                            return CallResult::handled_exception(
                                "Landroid/content/"
                                "ActivityNotFoundException;",
                                c7_err.substr(c7_err.find(':') + 1));
                        }
                    }
                    // CODER7 WAVE-7: the gate PASSED — only NOW does the
                    // launch record queue (AOSP ActivityStarter order:
                    // checkComponentPermission BEFORE the task insert).
                    intent_shadow->set_pending(pi);
                    // G08: startActivityForResult(Intent, int) — capture the
                    // request code for onActivityResult delivery on pop.
                    if (m == "startActivityForResult" && ctx.args.size() >= 2 &&
                        ctx.args[1].kind == CallContext::Arg::Kind::INT) {
                        set_pending_launch_request_code(
                            static_cast<int>(ctx.args[1].int_val));
                        // CODER7 WAVE-3 (AOSP Activity.startActivityFor-
                        // Result → ActivityThread): the CALLER identity is
                        // the activity that was current at the call — the
                        // launched activity answers it via
                        // getCallingActivity()/getCallingPackage(). The
                        // receiver IS the caller when the shadow's current
                        // slot is empty (first-frame launches).
                        {
                            std::string c7_caller =
                                current_activity_class();
                            if (c7_caller.empty() &&
                                !ctx.receiver_class.empty())
                                c7_caller = ctx.receiver_class;
                            if (c7_caller.empty() && !ctx.class_name.empty())
                                c7_caller = ctx.class_name;
                            set_pending_launch_caller(c7_caller);
                        }
                    }
                    if (!pi->component_class.empty()) {
                        std::cerr << "[INTENT] " << m << " called → "
                                  << pi->component_class << std::endl;
                    } else {
                        std::cerr << "[INTENT] " << m
                                  << " called (no component set)"
                                  << std::endl;
                    }
                }
            }
        }
        return CallResult::handled_void();
    }
    if (m == "setResult") {
        // Activity.setResult(int resultCode, Intent data) — the result is
        // delivered to the caller by Activity.onActivityResult when THIS
        // activity finishes (G08 result law).
        int rc = ctx.arg_as_int(0, 0);
        uint32_t data_id = 0;
        if (ctx.args.size() >= 2 && ctx.args[1].kind == CallContext::Arg::Kind::OBJECT) {
            data_id = ctx.args[1].object_id;
        }
        set_result(rc, data_id);
        std::cerr << "[G08-RESULT] setResult(" << rc
                  << ", intent_id=" << data_id << ")" << std::endl;
        return CallResult::handled_void();
    }
    if (m == "getCallingActivity" || m == "getCallingPackage") {
        // ── CODER7 WAVE-3 (AOSP Activity.getCallingActivity / getCalling-
        // Package): the ComponentName of the activity that called
        // startActivityForResult to launch THIS activity; null when no
        // caller exists (plain startActivity launches). The old stub
        // answered a hard null — a fabricated negative.
        if (current_caller_cls_.empty()) return CallResult::handled_null();
        if (m == "getCallingPackage") {
            if (runtime_package_.empty()) return CallResult::handled_null();
            return CallResult::handled_string(runtime_package_);
        }
        if (!heap_) return CallResult::handled_null();
        uint32_t cn_id = heap_->allocate("Landroid/content/ComponentName;");
        std::string dotted = current_caller_cls_;
        if (!dotted.empty() && dotted.front() == 'L') {
            dotted = dotted.substr(1, dotted.size() - 2);
            for (auto& c : dotted)
                if (c == '/') c = '.';
        }
        heap_->set_string_field(cn_id, "mPackage", runtime_package_);
        heap_->set_string_field(cn_id, "mClass", dotted);
        return CallResult::handled_object(cn_id,
                                          "Landroid/content/ComponentName;");
    }
    if (m == "runOnUiThread") {
        // ── R-NEW-359 (S45): AOSP Activity.runOnUiThread law ──────────────
        // AOSP Activity.java:
        //   public final void runOnUiThread(Runnable action) {
        //       if (Thread.currentThread() != mUiThread) {
        //           mHandler.post(action);
        //       } else { action.run(); }
        //   }
        // The engine executes the app deterministically on ONE virtual main
        // thread, but a shadow dispatch is NOT an inline DEX execution site,
        // so the runnable must ride the main MessageQueue (the same queue
        // Handler.post feeds). The old code returned handled_void with the
        // runnable dropped — every runOnUiThread task silently vanished.
        if (registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>()) {
                uint32_t r = HandlerShadow::extract_runnable(ctx, 0);
                if (r != 0) {
                    hs->enqueue(r, 0, /*cls=*/"Activity.runOnUiThread");
                    std::cerr << "[R359-UI] runOnUiThread runnable=" << r
                              << " (enqueued on main queue)" << std::endl;
                }
            }
        }
        return CallResult::handled_void();
    }
    return CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// ViewShadow
// ─────────────────────────────────────────────────────────────────────────
uint32_t ViewShadow::create_view(const std::string& class_desc) {
    if (!heap_) return 0;
    uint32_t id = heap_->allocate(class_desc);
    auto node = std::make_unique<ViewNode>();
    node->view_id = id;
    node->class_desc = class_desc;
    // F-120 (R-NEW-387): resolve the Button default-style gravity at node
    // creation (Button.java buttonStyle → Widget.Material.Button
    // android:gravity=center). XML/DEX overrides later keep precedence.
    if (is_center_gravity_button_class(node->class_desc))
        node->text_gravity = kButtonStyleDefaultGravity;
    nodes_[id] = std::move(node);
    return id;
}

ViewShadow::ViewNode* ViewShadow::get_or_create_node(uint32_t view_id,
                                                      const std::string& class_desc) {
    auto it = nodes_.find(view_id);
    if (it != nodes_.end()) return it->second.get();
    auto node = std::make_unique<ViewNode>();
    node->view_id = view_id;
    // EXP-071: prefer ctx.receiver_class over ctx.class_name.
    // The caller passes the static class_name (from the DEX method_ids
    // table), which may be a parent class like "Landroid/view/View;" used
    // as a fallback for shadow dispatch. The receiver_class (the runtime
    // type of the actual View object) is more accurate for the ViewNode
    // — without this, downstream lookups by class substring (e.g.
    // "FragmentFloatingButton") fail because the node has the parent class.
    node->class_desc = class_desc;
    // F-120 (R-NEW-387): same Button style-gravity law as create_view —
    // DEX-allocated Buttons enter the tree through get_or_create_node.
    if (is_center_gravity_button_class(node->class_desc))
        node->text_gravity = kButtonStyleDefaultGravity;
    auto* raw = node.get();
    nodes_[view_id] = std::move(node);
    return raw;
}

ViewShadow::ViewNode* ViewShadow::webview_node_at(int x, int y) {
    ViewNode* best = nullptr;
    int best_area = -1;
    for (auto& kv : nodes_) {
        ViewNode* n = kv.second.get();
        if (!n || n->class_desc.find("WebView;") == std::string::npos)
            continue;
        if (n->visibility != 0) continue;  // VISIBLE=0 law
        if (x < n->x || y < n->y ||
            x >= n->x + n->measured_width ||
            y >= n->y + n->measured_height)
            continue;
        int area = n->measured_width * n->measured_height;
        if (area < best_area || best_area < 0) {
            best_area = area;
            best = n;
        }
    }
    return best;
}

const ViewShadow::ViewNode* ViewShadow::find_node(uint32_t view_id) const {
    auto it = nodes_.find(view_id);
    if (it != nodes_.end()) return it->second.get();
    return nullptr;
}

ViewShadow::ViewNode* ViewShadow::find_node(uint32_t view_id) {
    auto it = nodes_.find(view_id);
    if (it != nodes_.end()) return it->second.get();
    return nullptr;
}

bool ViewShadow::add_child(uint32_t parent_id, uint32_t child_id) {
    auto* parent = find_node(parent_id);
    auto* child  = find_node(child_id);
    if (!parent || !child) return false;
    // G11 hostile hardening (§28): a View is mounted exactly once.
    // AOSP ViewGroup.addView law: "The specified child already has a
    // parent" — a (re)mount that would create a second parent edge or a
    // parent/child cycle is rejected, not silently recorded.
    if (parent_id == child_id) {
        std::cerr << "[G11-HOSTILE] addView(self) rejected: view="
                  << parent_id << std::endl;
        return false;
    }
    if (child->parent_id == parent_id) {
        // Already mounted HERE: idempotent no-op (AOSP throws
        // IllegalStateException before mutating; the post-state — no
        // duplicate child entry, single parent edge — must hold either
        // way). Never push_back a second edge for the same child.
        return true;
    }
    // Ancestry-cycle guard: mounting `parent_id` UNDER `child_id` is only
    // legal when child_id is not an ancestor of parent_id (else the tree
    // gains A->B->A and every BFS/measure/layout pass recurses forever).
    for (uint32_t anc = parent_id; anc != 0;) {
        auto* n = find_node(anc);
        if (!n) break;
        if (anc == child_id) {
            std::cerr << "[G11-HOSTILE] addView cycle rejected: view="
                      << child_id << " is an ancestor of " << parent_id
                      << std::endl;
            return false;
        }
        anc = n->parent_id;
    }
    // Remove from previous parent if any.
    if (child->parent_id != 0 && child->parent_id != parent_id) {
        // GP-LAYOUT-003 (issue #582): AOSP ViewGroup.addView throws
        // IllegalStateException "The specified child already has a parent";
        // this path silently re-parented. The hard throw needs the
        // app-visible ISE channel audited against the adapter-recycling
        // flows first (RecyclerView detach/attach), so the violation is
        // LOUD now (one row per mount site) — zero behavior change, the
        // silent face is at least diagnosable. QUEUED: AOSP-exact throw.
        static thread_local uint64_t gp_l003_n = 0;
        if (gp_l003_n++ < 12)
            std::cerr << "[GP-LAYOUT-003] addView child=" << child_id
                      << " re-parented " << child->parent_id << " -> "
                      << parent_id << " (AOSP would throw IllegalStateException)"
                      << std::endl;
        if (auto* prev = find_node(child->parent_id)) {
            prev->children.erase(
                std::remove(prev->children.begin(), prev->children.end(), child_id),
                prev->children.end());
        }
    }
    child->parent_id = parent_id;
    parent->children.push_back(child_id);
    // R-NEW-302: AOSP addView(View) → requestLayout — the tree changed,
    // the next frame must re-run measure/layout.
    layout_dirty = true;
    return true;
}

bool ViewShadow::remove_child(uint32_t parent_id, uint32_t child_id) {
    auto* parent = find_node(parent_id);
    auto* child  = find_node(child_id);
    if (!parent || !child) return false;
    parent->children.erase(
        std::remove(parent->children.begin(), parent->children.end(), child_id),
        parent->children.end());
    if (child->parent_id == parent_id) child->parent_id = 0;
    // R-NEW-302: AOSP removeView(View) → requestLayout.
    layout_dirty = true;
    return true;
}

// ── ADDITIONAL-AUDIT P1-9 (AOSP PhoneWindow.setContentView replacement
// law): detach a view from its parent WITHOUT destroying it — the app may
// still hold references (ViewStub-advance, splash widgets). The window
// subtree simply stops reaching it (mContentParent.removeAllViews()).
void ViewShadow::detach_from_parent(uint32_t view_id) {
    auto* n = find_node(view_id);
    if (!n || n->parent_id == 0) return;
    if (auto* parent = find_node(n->parent_id)) {
        parent->children.erase(
            std::remove(parent->children.begin(), parent->children.end(), view_id),
            parent->children.end());
    }
    n->parent_id = 0;
    // AOSP: removing the previous content invalidates the window layout.
    layout_dirty = true;
}

// ── #676 (S83-CONTENT-CHILD; re-derived 2026-12-12 from the lane's
// published spec — their local commit de67485d was never published, and
// the defect shape is still live at the S83 lazy materialization site:
// the content parent gets linked UNDER the inflated root, the inverted
// tree). AOSP PhoneWindow.installDecor builds:
//     DecorView → android.R.id.content (FrameLayout) → inflated root
// so findViewById(android.R.id.content).getChildAt(0) IS the app's
// content root — the common AOSP idiom the simplestopwatch face NPE'd
// on (child0.setBackgroundColor → null receiver). Re-link the pair the
// AOSP way: the content parent takes the inflated root's place in the
// tree (inheriting the root's old parent), and the root becomes the
// content parent's child.
//   • no-op without a content root (setContentView never ran — the
//     pre-setContentView Compose lookups keep the legacy link shape);
//   • idempotent (the already-correct shape returns early; add_child
//     dedupes edges);
//   • one stable object (the content node identity never changes).
void ViewShadow::apply_content_parent_child_law(uint32_t content_id) {
    if (content_id == 0) return;
    auto* act_shadow =
        registry_ ? registry_->find_as<ActivityShadow>() : nullptr;
    const uint32_t root_id =
        act_shadow ? act_shadow->content_view_id() : 0;
    if (root_id == 0 || root_id == content_id) return;  // no content root
    auto* content = find_node(content_id);
    auto* root = find_node(root_id);
    if (!content || !root) return;
    if (root->parent_id == content_id) return;  // already the AOSP shape
    // Take the content parent out of wherever it is (also breaks the
    // inverted 'content under root' edge).
    if (content->parent_id != 0)
        remove_child(content->parent_id, content_id);
    // The content parent inherits the root's old place in the tree...
    const uint32_t old_parent = root->parent_id;
    if (old_parent != 0) {
        remove_child(old_parent, root_id);
        add_child(old_parent, content_id);
    }
    // ...and the inflated root becomes the content parent's child.
    add_child(content_id, root_id);
    std::cerr << "[S83-CONTENT-CHILD] relinked content=" << content_id
              << " (parent=" << old_parent << ") -> root=" << root_id
              << std::endl;
}

uint32_t ViewShadow::find_by_android_id(uint32_t root_id, int32_t android_id) const {
    // BFS — the PURE receiver-subtree law (W45 / F-NEW-889, 2026-12-13):
    // AOSP View.findViewById(id) searches THE RECEIVER'S SUBTREE only.
    // The R-NEW-441b full-node scan that used to live here (the opencalc
    // v53 fix) is a WINDOW-LEVEL fallback in AOSP terms — DecorView/
    // Activity/Window findViewById walk the whole decor — and it now
    // lives in its own named primitive (find_window_wide_by_android_id)
    // called ONLY from the window-level lookups. A plain View receiver
    // can no longer steal a node from outside its subtree (the identity
    // hazard the W45 census named: the same logical call answered by
    // different arms could return different objects; receiver isolation
    // restores the one-law guarantee).
    std::vector<uint32_t> frontier = {root_id};
    while (!frontier.empty()) {
        std::vector<uint32_t> next;
        for (uint32_t id : frontier) {
            const auto* n = find_node(id);
            if (!n) continue;
            if (n->android_view_id == android_id) return id;
            for (uint32_t c : n->children) next.push_back(c);
        }
        frontier = std::move(next);
    }
    return 0;
}

uint32_t ViewShadow::find_window_wide_by_android_id(
    int32_t android_id) const {
    // R-NEW-441b (S132) — the full-node scan, now the NAMED window-level
    // fallback (W45 / F-NEW-889): AOSP DecorView.findViewById walks the
    // WHOLE decor hierarchy, and Activity.findViewById DELEGATES to the
    // window (Activity.java: getWindow().findViewById) — so a window-
    // level lookup whose rooted BFS missed must still see every attached
    // node. The opencalc v53 evidence stays honored (the app's own
    // findViewById(R.id.resultDisplay) at click time must answer the
    // live view when the appcompat delegate left the Activity content
    // root unset); only the CALLERS change: window-level lookups
    // (ActivityShadow findViewById/getListView, the S122 Window arm,
    // the R005-DECOR content-parent law, the fragment container law),
    // never a plain View receiver.
    for (const auto& [id, node_ptr] : nodes_) {
        if (node_ptr && node_ptr->android_view_id == android_id &&
            node_ptr->parent_id != 0) {
            return id;
        }
    }
    return 0;
}

// F-NEW-220 CONTENT-PARENT REUSE LAW: first descendant (BFS, root
// excluded) whose class_desc contains class_substr. The appcompat
// subDecor case — the screen's own ContentFrameLayout BECOMES
// android.R.id.content via the delegate's id-swap; the content anchor
// must reuse it instead of materializing a parallel node the render
// walk can never reach (opencalc vc53 empty-shell face).
uint32_t ViewShadow::find_first_descendant_by_class(
    uint32_t root_id, const std::string& class_substr) const {
    std::vector<uint32_t> frontier;
    {
        const auto* rn = find_node(root_id);
        if (rn) frontier = rn->children;
    }
    while (!frontier.empty()) {
        std::vector<uint32_t> next;
        for (uint32_t id : frontier) {
            const auto* n = find_node(id);
            if (!n) continue;
            if (!class_substr.empty() &&
                n->class_desc.find(class_substr) != std::string::npos)
                return id;
            for (uint32_t c : n->children) next.push_back(c);
        }
        frontier = std::move(next);
    }
    return 0;
}

// R-NEW-357 (S44): name -> android resource id VALUE. AOSP
// Resources.getIdentifier(name, "id", pkg) resolves against the resource
// tables; our per-run id table is the inflated view tree's android:id
// names (the inflater records android_id_name per node). BFS from root,
// first name match answers its android_view_id; 0 = not found (AOSP law).
int32_t ViewShadow::find_android_id_by_name(uint32_t root_id,
                                            const std::string& name) const {
    std::vector<uint32_t> frontier = {root_id};
    while (!frontier.empty()) {
        std::vector<uint32_t> next;
        for (uint32_t id : frontier) {
            const auto* n = find_node(id);
            if (!n) continue;
            if (!name.empty() && n->android_id_name == name)
                return n->android_view_id;
            for (uint32_t c : n->children) next.push_back(c);
        }
        frontier = std::move(next);
    }
    return 0;
}

// EXP-060: Find the most-recently-created view whose class descriptor
// contains `substring`. Used to locate the startMessagingButton (a
// TextView subclass like IntroActivity$4) without knowing its Android
// view_id. Walks the nodes_ map in descending id order so the latest
// match wins.
uint32_t ViewShadow::find_by_class_substring(const std::string& substring) const {
    uint32_t best = 0;
    uint32_t best_seq = 0;
    for (const auto& [id, node] : nodes_) {
        if (node->class_desc.find(substring) != std::string::npos) {
            // Tie-break by view_id (which monotonically increases with
            // allocation order — later allocations have higher IDs).
            if (id >= best) {
                best = id;
                best_seq = id;
            }
        }
    }
    (void)best_seq;
    return best;
}

// EXP-100 (UNIFIED_002): all class-substring matches, ascending view_id.
// DIAGNOSTIC-only accessor so dispatch_click_by_class can record the full
// candidate set + the selection rule in the click audit (§9 of the
// master request). No behavior change for existing callers.
std::vector<uint32_t> ViewShadow::find_all_by_class_substring(
    const std::string& substring) const {
    std::vector<uint32_t> out;
    for (const auto& [id, node] : nodes_) {
        if (node->class_desc.find(substring) != std::string::npos) {
            out.push_back(id);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

// EXP-060: Return all views with a click listener whose class matches
// the substring. Used to dispatch synthetic clicks on multiple candidate
// Views (e.g. startMessagingButton + switchLanguageTextView) when we
// can't identify the exact one. Ordered by view_id descending so the
// most-recently-created View is tried first.
std::vector<uint32_t> ViewShadow::find_all_with_click_listener(
    const std::string& class_substring) const {
    std::vector<uint32_t> result;
    for (const auto& [id, node] : nodes_) {
        if (node->click_listener_id == 0) continue;
        if (!class_substring.empty() &&
            node->class_desc.find(class_substring) == std::string::npos) continue;
        result.push_back(id);
    }
    // Sort descending by view_id (most-recently-created first).
    std::sort(result.begin(), result.end(), std::greater<uint32_t>());
    return result;
}

// ── G11 FIX-G11-002 (AOSP LayoutInflater law) ───────────────────────────
// from(Context) → singleton; inflate(resid[, root[, attachToRoot]]).
// AOSP InflateException-free subset: inflate(resid, root) attaches the
// parsed tree into root and returns root; inflate(resid) returns the new
// root; the 3-arg overload honors the explicit attachToRoot flag.
CallResult LayoutInflaterShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;
    if (m == "from") {
        // static LayoutInflater.from(Context) — shared singleton.
        if (!heap_) return CallResult::not_handled();
        uint32_t id = heap_->get_or_create("Landroid/view/LayoutInflater;");
        // F-NEW-946a (M49 Wave-4): bind the caller's Context — AOSP
        // LayoutInflater.from wraps it and getContext() answers it. Real
        // androidx onCreateView bodies read inflater.context as their
        // FIRST statement (itsfrz NavHostFragment.t's Kotlin intrinsic:
        // "inflater.context must not be null").
        if (ctx.args.size() >= 1 &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            heap_->set_object_ref_field(
                id, "__inflater_context__", ctx.args[0].object_id,
                ctx.args[0].object_class.empty()
                    ? "Landroid/content/Context;"
                    : ctx.args[0].object_class,
                "", false);
        }
        return CallResult::handled_object(id, "Landroid/view/LayoutInflater;");
    }
    if (m == "getContext") {
        // F-NEW-946a: the inflater context law — answer the bound
        // Context (from()/cloneInContext() bind it; the fragment drains
        // bind the HOST activity per AOSP performGetLayoutInflater).
        if (!heap_) return CallResult::not_handled();
        uint32_t c946 = 0;
        heap_->get_object_ref_field(ctx.receiver_id,
                                    "__inflater_context__", c946);
        if (c946 != 0 && heap_->has_object(c946)) {
            std::string c946cls;
            heap_->get_object_class(c946, c946cls);
            return CallResult::handled_object(
                c946, c946cls.empty() ? "Landroid/content/Context;"
                                      : c946cls);
        }
        return CallResult::not_handled();
    }
    if (m == "cloneInContext") {
        // F-NEW-946a: the clone binds the requested context too (the
        // same law as from()).
        if (heap_ && ctx.args.size() >= 1 &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id != 0) {
            uint32_t id946c =
                heap_->get_or_create("Landroid/view/LayoutInflater;");
            heap_->set_object_ref_field(
                id946c, "__inflater_context__", ctx.args[0].object_id,
                ctx.args[0].object_class.empty()
                    ? "Landroid/content/Context;"
                    : ctx.args[0].object_class,
                "", false);
        }
        // F-NEW-313 (CONT-47): AOSP LayoutInflater.cloneInContext(Context)
        // returns a functional inflater bound to the cloned context
        // (PhoneLayoutInflater returns a new instance of its own class).
        // Measured gap (BMI, run/cont47/bmi_ft7): the fragment host's
        // real DEX onGetLayoutInflater ends in cloneInContext — with no
        // handler the invoke answered null, Fragment.mLayoutInflater went
        // null, the fragment's onCreateView dispatched inflate on a NULL
        // receiver ([ROOT-059] null-recv row), the result-slot never
        // wrote (the F-NEW-262 <unset> signature), and
        // Fragment.mView=<unset> meant the container addView never ran —
        // the fragment content could not materialize even with the state
        // machine live. The runtime's inflater model is the F-021 shared
        // singleton (same object LayoutInflater.from() and
        // Activity.getLayoutInflater() answer); the context-clone nuance
        // is not observable in this model, so the AOSP-observable
        // contract here is: cloneInContext answers a FUNCTIONAL
        // inflater — the shared one.
        if (!heap_) return CallResult::not_handled();
        uint32_t id = heap_->get_or_create("Landroid/view/LayoutInflater;");
        return CallResult::handled_object(id, "Landroid/view/LayoutInflater;");
    }
    if (m == "inflate") {
        if (!registry_ || !heap_) return CallResult::not_handled();
        auto* view_shadow = registry_->find_as<ViewShadow>();
        if (!view_shadow) return CallResult::not_handled();
        uint32_t resid = ctx.arg_as_int(0, 0);
        if (resid == 0) return CallResult::handled_null();

        bool has_root = ctx.args.size() >= 2 &&
                        ctx.args[1].kind == CallContext::Arg::Kind::OBJECT &&
                        ctx.args[1].object_id != 0;
        uint32_t root_id = has_root ? ctx.args[1].object_id : 0;
        // AOSP law: 2-arg inflate(resid, root) == inflate(resid, root,
        // root != null). The explicit 3-arg flag wins when present.
        bool attach = ctx.args.size() >= 3 ? ctx.arg_as_bool(2, false)
                                           : has_root;

        auto& rt = resources::ResourceRuntime::instance();
        resources::InflateStats st;
        uint32_t inflated = rt.inflater().inflate_layout_resid(
            view_shadow, resid, st, (attach && root_id != 0) ? root_id : 0);
        if (attach && root_id != 0) {
            // Attached into the caller's root — AOSP returns the ROOT.
            return CallResult::handled_object(root_id, "Landroid/view/View;");
        }
        if (inflated == 0) return CallResult::handled_null();
        return CallResult::handled_object(inflated, "Landroid/view/View;");
    }
    return CallResult::not_handled();
}

// F-062: APK-captured compose_view_saveable_id_tag key (see header).
std::atomic<int32_t> ViewShadow::compose_saveable_id_key_{0};

// ── S56 F-085: generic HTML→visible-text extraction ─────────────────────
// The WebView render law for a chromium-less engine: a loaded document is
// painted through the standard text pipeline after a framework-level
// visible-text extraction. App-agnostic by construction (the same pass
// serves ANY WebView family app: markdown viewers, help screens, BGClock-
// class WebView roots). Laws:
//   * <script>/<style> blocks are dropped whole (never visible on ART).
//   * block-closing tags (<br>, </p>, </div>, </hN>, </li>, </tr>, ...)
//     become a line break; all other tags are dropped.
//   * the five named entities + decimal/hex numeric entities decode.
//   * runs of blank lines collapse to one (document whitespace noise).
static std::string webview_html_to_text(const std::string& html) {
    std::string out;
    out.reserve(html.size());
    auto ieq = [&](size_t pos, const char* lit) {
        size_t n = std::strlen(lit);
        if (html.size() - pos < n) return false;
        for (size_t k = 0; k < n; ++k) {
            char a = html[pos + k];
            char b = lit[k];
            if (a >= 'A' && a <= 'Z') a = char(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = char(b - 'A' + 'a');
            if (a != b) return false;
        }
        return true;
    };
    bool in_script = false, in_style = false;
    for (size_t i = 0; i < html.size();) {
        if (html[i] == '<') {
            if (ieq(i + 1, "script")) in_script = true;
            else if (ieq(i + 1, "/script")) in_script = false;
            else if (ieq(i + 1, "style")) in_style = true;
            else if (ieq(i + 1, "/style")) in_style = false;
            // Block-level closers/newlines become a break.
            if (!in_script && !in_style) {
                if (ieq(i + 1, "br") || ieq(i + 1, "/p") || ieq(i + 1, "/div") ||
                    ieq(i + 1, "/h1") || ieq(i + 1, "/h2") || ieq(i + 1, "/h3") ||
                    ieq(i + 1, "/h4") || ieq(i + 1, "/h5") || ieq(i + 1, "/h6") ||
                    ieq(i + 1, "/li") || ieq(i + 1, "/tr") || ieq(i + 1, "/blockquote") ||
                    ieq(i + 1, "/pre") || ieq(i + 1, "/ul") || ieq(i + 1, "/ol")) {
                    out += '\n';
                }
            }
            // Skip the tag body.
            size_t end = html.find('>', i);
            if (end == std::string::npos) break;
            i = end + 1;
            continue;
        }
        if (in_script || in_style) { ++i; continue; }
        if (html[i] == '&') {
            // Named + numeric entity decode (bounded lookahead).
            if (ieq(i, "&amp;")) { out += '&'; i += 5; continue; }
            if (ieq(i, "&lt;")) { out += '<'; i += 4; continue; }
            if (ieq(i, "&gt;")) { out += '>'; i += 4; continue; }
            if (ieq(i, "&quot;")) { out += '"'; i += 6; continue; }
            if (ieq(i, "&apos;") || ieq(i, "&#39;")) { out += '\''; i += 6; continue; }
            if (ieq(i, "&nbsp;")) { out += ' '; i += 6; continue; }
            if (ieq(i, "&#x") || ieq(i, "&#X")) {
                size_t j = i + 3;
                unsigned v = 0; bool any = false;
                while (j < html.size() && isxdigit((unsigned char)html[j])) {
                    char c = html[j];
                    v = v * 16 + unsigned(isdigit((unsigned char)c) ? c - '0'
                        : (c | 0x20) - 'a' + 10);
                    ++j; any = true;
                }
                if (any && j < html.size() && html[j] == ';') {
                    out += (v < 128) ? char(v) : ' ';
                    i = j + 1; continue;
                }
            }
            if (ieq(i, "&#") ) {
                size_t j = i + 2;
                unsigned v = 0; bool any = false;
                while (j < html.size() && isdigit((unsigned char)html[j])) {
                    v = v * 10 + unsigned(html[j] - '0'); ++j; any = true;
                }
                if (any && j < html.size() && html[j] == ';') {
                    out += (v < 128) ? char(v) : ' ';
                    i = j + 1; continue;
                }
            }
            out += '&'; ++i; continue;
        }
        out += html[i]; ++i;
    }
    // Collapse 3+ consecutive newlines to one blank line.
    std::string tidy;
    tidy.reserve(out.size());
    int nl = 0;
    for (char c : out) {
        if (c == '\n') { if (nl < 2) tidy += c; ++nl; }
        else { nl = 0; tidy += c; }
    }
    // Trim trailing whitespace-only tail.
    while (!tidy.empty() && (tidy.back() == '\n' || tidy.back() == ' ' ||
                             tidy.back() == '\t' || tidy.back() == '\r'))
        tidy.pop_back();
    return tidy;
}

// S130 (R-NEW-432): THE focus law — AOSP ViewRootImpl keeps ONE focused
// view per window; requestFocus/clearFocus/dpad traversal converge here and
// the per-node `focused` flag mirrors it for DEX isFocused() readers.
void ViewShadow::set_focused_view(uint32_t view_id) {
    if (focused_view_id == view_id) return;
    if (auto* old = find_node(focused_view_id)) old->focused = false;
    focused_view_id = view_id;
    if (auto* nw = find_node(view_id)) nw->focused = true;
}

// ── S289 (coder-04, #722 re-derivation on main): WebView document
// pipeline helpers ─────────────────────────────────────────────────────
// One engine per view, and the engine's link-navigation hook always routes
// back through this shadow (the runtime owns asset resolution + the node
// bookkeeping; the engine owns the DOM).
std::shared_ptr<webview::WebViewEngine> ViewShadow::wv_engine(uint32_t view_id) {
    auto eng = webview::WebViewRegistry::instance().find(view_id);
    if (!eng) eng = webview::WebViewRegistry::instance().create(view_id);
    if (eng) {
        const uint32_t vid = view_id;
        eng->set_navigate_hook(
            [this, vid](const std::string& asset_path) {
                wv_load_asset_document(vid, asset_path);
            });
    }
    return eng;
}

void ViewShadow::wv_load_asset_document(uint32_t view_id,
                                        const std::string& asset_path) {
    auto* n = get_or_create_node(view_id, "Landroid/webkit/WebView;");
    if (n == nullptr) return;
    std::string apk;
    if (auto* act = registry_ ? registry_->find_as<ActivityShadow>() : nullptr)
        apk = act->apk_path();
    if (apk.empty() ||
        !resources::ResourceRuntime::instance().ensure_loaded(apk)) {
        std::cerr << "[S289-WV-LINK] no APK loaded for " << asset_path
                  << std::endl;
        return;
    }
    auto bytes =
        resources::ResourceRuntime::instance().apk().extract_entry_cached(
            asset_path);
    if (bytes.empty()) {
        std::cerr << "[S289-WV-LINK] asset MISSING: " << asset_path
                  << " (honest, not invented)" << std::endl;
        return;
    }
    std::string html(bytes.begin(), bytes.end());
    n->web_url = "file:///android_asset/" + asset_path;
    n->web_data = html;
    n->web_mime = "text/html";
    auto eng = wv_engine(view_id);
    if (eng && eng->load_document(asset_path, html, apk)) {
        n->text.clear();
    } else {
        n->text = webview_html_to_text(html);
    }
    n->num_lines = 0;
    layout_dirty = true;
    std::cerr << "[S289-WV-LINK] navigated view=o" << view_id << " -> "
              << asset_path << " bytes=" << html.size() << std::endl;
}

CallResult ViewShadow::dispatch(const CallContext& ctx) {
    const auto& m = ctx.method;

    // ── FIX-D12 (CONT-120): AOSP ViewRootImpl.checkThread law ───────────
    // AOSP ViewRootImpl.checkThread: "Only the original thread that created
    // a view hierarchy can touch their views." (CalledFromWrongThread-
    // Exception, raised from requestLayout/invalidate and every mutation
    // that reaches them — TextView.setText → checkForRelayout →
    // requestLayout, setVisibility → requestLayout, ...). This runtime
    // serializes background-thread bodies (F-110d current-thread identity
    // law): while a drained body is active, current_thread_id() !=
    // main_thread_id() is the exact "wrong thread" condition. The view
    // hierarchy here is main-thread-owned (inflate/setContentView run on
    // the main identity), so a View-tree mutation from a drained body
    // raises CalledFromWrongThreadException with the AOSP message — while
    // a Handler.post'ed runnable stays LEGAL (the Looper drain re-binds
    // the identity to the posted-to Looper's thread before the body runs,
    // F-110d — the same law AOSP runs on).
    // Env: MINIANDROID_D12_LAW=0 disables the check (default ON,
    // battery-verified zero anchor drift this wave).
    {
        static const bool d12_law = [] {
            const char* e = std::getenv("MINIANDROID_D12_LAW");
            return !e || e[0] != '0';
        }();
        static const char* const kD12Mutators[] = {
            "requestLayout", "invalidate", "setText", "setTextSize",
            "setTextColor", "setVisibility", "setLayoutParams",
            "setBackgroundColor", "setBackgroundResource", "setEnabled",
            "setPadding", "setTranslationX", "setTranslationY",
            "setAlpha", "setClickable", "setFocusable"};
        if (d12_law && ctx.receiver_id != 0) {
            bool is_mutator = false;
            for (const char* mm : kD12Mutators)
                if (m == mm) { is_mutator = true; break; }
            if (is_mutator && registry_) {
                if (auto* ts = registry_->find_as<ThreadShadow>()) {
                    if (ts->current_thread_id() != ts->main_thread_id()) {
                        std::cerr << "[FIX-D12] CalledFromWrongThreadException: "
                                  << ctx.class_name << "." << m
                                  << " from a drained thread body "
                                  << "(main-thread view-hierarchy law)"
                                  << std::endl;
                        return CallResult::handled_exception(
                            "Landroid/view/CalledFromWrongThreadException;",
                            "Only the original thread that created a view "
                            "hierarchy can touch their views.");
                    }
                }
            }
        }
    }

    // ── ROOT-053: WebView availability probe (AOSP android.webkit law) ──
    // WebView.getCurrentWebViewPackage (API 26+, static) returns a non-null
    // WebViewPackageInfo on any device that ships a WebView implementation.
    // This runtime SHIPS one (the S109 HTML5/QuickJS engine), so the lawful
    // answer is a materialized package object — NOT null. Capacitor/Cordova
    // apps gate their whole startup on this probe: blidraughts
    // (CapacitorWebView) asked it, got the generic-miss null, and rendered
    // "This app requires a WebView to work" instead of its own UI.
    // ── ROOT-057 (S112): CookieManager.getInstance() singleton law ──────
    // AOSP CookieManager.getInstance() NEVER returns null when a WebView
    // implementation ships (WebViewFactory.getProvider().getCookieManager()
    // materializes the singleton at provider init). Capacitor's Cordova
    // compat layer calls it in CapacitorCordovaCookieManager.<init> →
    // setAcceptThirdPartyCookies — the old generic-miss null killed the
    // Bridge build (MockCordovaWebViewImpl.init NPE → Bridge$Builder.create
    // unwind → APP BOUNDARY). Law: materialize ONE process-wide singleton
    // and serve the cookie surface on it. Honest store: empty (no cookies
    // ever recorded) — getCookie answers null, hasCookies false.
    if (ctx.class_name == "Landroid/webkit/CookieManager;") {
        static uint32_t cookie_mgr_obj = 0;
        if (m == "getInstance") {
            if (cookie_mgr_obj == 0) {
                cookie_mgr_obj = heap_->allocate("Landroid/webkit/CookieManager;");
                std::cerr << "[ROOT-057] CookieManager singleton materialized o"
                          << cookie_mgr_obj << std::endl;
            }
            return CallResult::handled_object(cookie_mgr_obj,
                                              "Landroid/webkit/CookieManager;");
        }
        if (m == "setAcceptCookie" || m == "setAcceptThirdPartyCookies" ||
            m == "setAcceptFileSchemeCookies" || m == "flush" ||
            m == "setCookie" || m == "removeAllCookies" ||
            m == "removeSessionCookies" || m == "removeExpiredCookies") {
            // Accepted-but-empty store: the runtime records no cookies, so
            // the write surface is a lawful no-op on the singleton.
            return CallResult::handled_void();
        }
        if (m == "getAcceptCookie" || m == "acceptCookie") {
            return CallResult::handled_bool(true);
        }
        if (m == "hasCookies") {
            return CallResult::handled_bool(false);
        }
        if (m == "getCookie") {
            // No cookie store — AOSP answers null when no cookie matches.
            return CallResult::handled_null();
        }
    }

    // ── R-NEW-552 (CONT-41): ServiceWorkerController.getInstance() ──────
    // AOSP android.webkit.ServiceWorkerController.getInstance() returns
    // the process-wide singleton — NEVER null (the WebView provider
    // materializes it at startup). Capacitor's Bridge.loadWebView asks
    // it on every boot: swController.setServiceWorkerClient(...) — the
    // generic-miss null made the NEXT invoke a null-receiver NPE at
    // loadWebView pc=141 (uncaught → Bridge.<init> unwind → APP BOUNDARY;
    // live faces: voyager/how2vote/leradar/subster, the whole capacitor
    // family). Law: materialize ONE singleton; setServiceWorkerClient
    // stores the client field (faithful); getServiceWorkerWebSettings
    // serves a second singleton settings object (never null).
    if (ctx.class_name == "Landroid/webkit/ServiceWorkerController;") {
        static uint32_t swc_obj = 0;
        static uint32_t swc_settings = 0;
        if (m == "getInstance") {
            if (swc_obj == 0) {
                swc_obj = heap_->allocate("Landroid/webkit/ServiceWorkerController;");
                std::cerr << "[R552] ServiceWorkerController singleton materialized o"
                          << swc_obj << std::endl;
            }
            return CallResult::handled_object(
                swc_obj, "Landroid/webkit/ServiceWorkerController;");
        }
        if (m == "setServiceWorkerClient" || m == "registerServiceWorkerClient") {
            // Faithful store on the singleton (the client is recorded so
            // later reads observe a non-null client).
            if (swc_obj != 0 && ctx.args.size() >= 1 &&
                ctx.args[0].kind == miniandroid::framework::CallContext::Arg::Kind::OBJECT) {
                heap_->set_object_ref_field(
                    swc_obj, "service_worker_client", ctx.args[0].object_id,
                    ctx.args[0].object_class, "", false);
            }
            return CallResult::handled_void();
        }
        if (m == "getServiceWorkerWebSettings") {
            if (swc_settings == 0)
                swc_settings = heap_->allocate(
                    "Landroid/webkit/ServiceWorkerWebSettings;");
            return CallResult::handled_object(
                swc_settings, "Landroid/webkit/ServiceWorkerWebSettings;");
        }
        if (m == "getServiceWorkerClient") {
            uint32_t cl_id = 0;
            std::string cl_cls, cl_str;
            bool cl_is_str = false;
            if (heap_->get_object_ref_field(swc_obj, "service_worker_client",
                                            cl_id, cl_cls, cl_str, cl_is_str))
                return CallResult::handled_object(cl_id, cl_cls);
            return CallResult::handled_null();
        }
    }

    if (ctx.class_name == "Landroid/webkit/WebView;" && m == "getCurrentWebViewPackage") {
        std::cerr << "[ROOT-053] WebView.getCurrentWebViewPackage probe → non-null WebViewPackageInfo"
                  << std::endl;
        uint32_t pkg = heap_->allocate("Landroid/webkit/WebViewPackageInfo;");
        // Seed BOTH access paths: the getter shadows below AND the raw heap
        // fields (Kotlin/desugared accessors and field reads must both see a
        // real provider identity — the null versionName flowed into
        // String.split and killed blidraughts' onCreate at pc=37).
        //
        // ── ROOT-054 (S112): WebView provider identity is PLATFORM BUILD
        // METADATA, not an engine-capability claim. The runtime already
        // declares Build.VERSION.SDK_INT=34 (platform metadata of the same
        // class); a WebView provider contemporary with API 34 is a modern
        // Chromium (Android 14 era). Apps legitimately gate startup on the
        // provider's major version (blidraughts: parseInt(versionName
        // .split("\\.")[0]) < MIN_VERSION → its own "Update required!"
        // dialog instead of its UI). The provider package id is the AOSP
        // one (com.android.webview) — this runtime IS an AOSP-style
        // compatibility runtime and the WebView provider on it.
        // HONESTY NOTE: this is the provider version every app sees (no
        // package checks, no per-app branches); per-API capability gaps
        // still surface as their own engine errors — those are the
        // next roots, exactly like ROOT-048..053 surfaced from Breakout.
        // Overridable for experiments: MINIANDROID_WEBVIEW_VERSION env.
        const char* env_ver = getenv("MINIANDROID_WEBVIEW_VERSION");
        const std::string webview_version = env_ver && *env_ver
                                                ? std::string(env_ver)
                                                : std::string("120.0.6099.144");
        std::cerr << "[ROOT-054] WebView provider metadata: packageName=com.android.webview versionName="
                  << webview_version << std::endl;
        heap_->set_string_field(pkg, "versionName", webview_version);
        heap_->set_string_field(pkg, "packageName", "com.android.webview");
        return CallResult::handled_object(pkg, "Landroid/webkit/WebViewPackageInfo;");
    }
    if (ctx.class_name == "Landroid/webkit/WebViewPackageInfo;" &&
        (m == "getVersionName" || m == "getPackageName" || m == "getName")) {
        // Same platform metadata through the getter path (ROOT-054 law).
        const char* env_ver_g = getenv("MINIANDROID_WEBVIEW_VERSION");
        const std::string ver_g = env_ver_g && *env_ver_g
                                      ? std::string(env_ver_g)
                                      : std::string("120.0.6099.144");
        return CallResult::handled_string(m == "getVersionName"
                                              ? ver_g
                                              : "com.android.webview");
    }

    // View instance methods — receiver_id is the View heap object_id.

    // MASTER CAMPAIGN FIX (F10 real-DEX onMeasure): View.setMeasuredDimension
    // is the measure contract's write-back (AOSP View.measure → onMeasure →
    // setMeasuredDimension). When an app's REAL onMeasure bytecode executes,
    // this dispatch captures the result onto the node so the measure pass
    // can consume it (dex_measured_w/h + dex_measure_valid).
    // R-NEW-347 (S42): AOSP one-store law — View.setMeasuredDimension sets
    // mMeasuredWidth/mMeasuredHeight (View.java L18641: setMeasuredDimension
    // → mMeasuredWidth = measuredWidth) and View.getMeasuredWidth() reads
    // that same store. The DEX measure chain reads the values back
    // IMMEDIATELY after the child measure (AbstractComposeView.onMeasure:
    // child.measure(spec) → child.getMeasuredWidth()), before any later
    // pass could copy them — so the write-through to measured_* is part of
    // the same contract, not a convenience.
    if (m == "setMeasuredDimension") {
        auto* n = find_node(ctx.receiver_id);
        if (n && ctx.args.size() >= 2) {
            ::miniandroid::framework::m35_geo_trace(
                n, "setMeasuredDimension");
            n->dex_measured_w = ctx.arg_as_int(0);
            n->dex_measured_h = ctx.arg_as_int(1);
            n->dex_measure_valid = true;
            n->measured_width = n->dex_measured_w;
            n->measured_height = n->dex_measured_h;
        }
        return CallResult::handled_void();
    }
    // R-NEW-347 (S42) — AOSP View.getMeasuredWidth/Height law. AOSP
    // View.java: getMeasuredWidth() = mMeasuredWidth & MEASURED_SIZE_MASK.
    // Real demand (dooz_23): AbstractComposeView.onMeasure measures the
    // AndroidComposeView child then reads child.getMeasuredWidth/Height to
    // compute its own setMeasuredDimension — the accessors previously had
    // NO implementation (generic fallback 0), so the compose container
    // always reported 0x0 regardless of the child's real measure result.
    if (m == "getMeasuredWidth" || m == "getMeasuredHeight") {
        const auto* n = find_node(ctx.receiver_id);
        if (n && n->dex_measure_valid) {
            // Fresh DEX measure write-back is the authoritative store
            // (dex_* and measured_* are kept in sync by the write-through
            // above; read dex_* so a measure that raced a native law still
            // answers the newest contract value).
            return CallResult::handled_int(m == "getMeasuredWidth"
                                               ? n->dex_measured_w
                                               : n->dex_measured_h);
        }
        return CallResult::handled_int(n ? (m == "getMeasuredWidth"
                                                ? n->measured_width
                                                : n->measured_height)
                                         : 0);
    }
    // ─────────────────────────────────────────────────────────────────────
    // F-NEW-267 (CONT-61): the compose hit-test coordinate laws.
    //
    // ROOT CAUSE: compose's hit test (dooz v23 measured, [TOUCHWIN-BRIDGE])
    // computes each LayoutNode's global bounds through the HOST view's
    // getLocationOnScreen/getLocationInWindow/transformMatrixToGlobal —
    // all three had NO law (typed-default: the int[] stayed zeros, the
    // Matrix stayed identity) → every node's bounds math answered garbage
    // → the pointer missed every node → the hit list EMPTY
    // ([TOUCHWIN-SIZE] obj#2554 -> 0) → dispatchTouchEvent returned false
    // → every compose interactive surface tap-dead.
    //
    // AOSP laws (View.java):
    //   getLocationInWindow(int[] outLocation): the view's position in its
    //     window = the parent-chain sum (each hop mLeft/mTop — the engine's
    //     ViewShadow (x, y) IS the laid-out position, the same numbers the
    //     render path paints at).
    //   getLocationOnScreen(int[] outLocation): inWindow + the window's
    //     screen origin (fullscreen window → the same values).
    //   transformMatrixToGlobal(Matrix m): preTranslate the accumulated
    //     chain translate — m' = T(total) ∘ m (pure-translate composition;
    //     the engine node chain carries no rotations/scales on this path —
    //     the render draw walks the same (x,y) chain).
    //   transformMatrixToLocal(Matrix m): the inverse mapping — m' = m ∘
    //     T(-total) (post law; maps global→local for the hit-test descent).
    // ─────────────────────────────────────────────────────────────────────
    if (m == "getLocationOnScreen" || m == "getLocationInWindow") {
        const auto* n = find_node(ctx.receiver_id);
        // CONT-99 T2 (F-NEW-410): AOSP View.getLocationInWindow = Σ of the
        // PARENT-RELATIVE mLeft/mTop hops == the view's ABSOLUTE window
        // position (View.java). The engine stores absolute laid-out
        // geometry, so the answer is (x, y) directly. The previous chain
        // sum added every hop's ABSOLUTE x/y and double-counted each
        // non-origin ancestor (probe: childH in rowG@(0,900) answered
        // (0,1800) instead of (0,900)). onScreen adds the window's screen
        // origin (fullscreen window → the same values).
        int ax = n ? n->x : 0, ay = n ? n->y : 0;
        if (n && (g_touch_window_active.load(std::memory_order_relaxed))) {
            static thread_local uint64_t lcs_n = 0;
            if (lcs_n++ < 40)
                std::cerr << "[TOUCHWIN-LOC] " << n->class_desc
                          << " id=" << n->view_id << " abs=(" << ax << ","
                          << ay << ") " << n->width << "x" << n->height
                          << std::endl;
        }
        if (ctx.args.size() >= 1) {
            const uint32_t arr = ctx.arg_as_object(0, 0);
            if (arr && heap_) {
                heap_->set_object_int_field(arr, "array[0]", ax);
                heap_->set_object_int_field(arr, "array[1]", ay);
            }
        }
        return CallResult::handled_void();
    }
    if (m == "transformMatrixToGlobal" || m == "transformMatrixToLocal") {
        const auto* n = find_node(ctx.receiver_id);
        // CONT-99 T2 (F-NEW-410): the accumulated translate IS the view's
        // absolute window position (Σ parent-relative hops). Direct answer
        // from the absolute stored geometry — same law as getLocationInWindow.
        int ax = n ? n->x : 0, ay = n ? n->y : 0;
        if (ctx.args.size() >= 1) {
            const uint32_t mat = ctx.arg_as_object(0, 0);
            if (mat && heap_) {
                MatrixShadow::M33 mtx;
                MatrixShadow::read_matrix(heap_, mat, mtx);
                if (m == "transformMatrixToGlobal") {
                    // m' = T(total) ∘ m  (pre law): x'' = a·x + b·y + c+tx
                    // (the translate composes AFTER m — pure addition).
                    mtx.v[2] += ax;
                    mtx.v[5] += ay;
                } else {
                    // m' = m ∘ T(-total)  (post law): c' = a·(-tx) + b·(-ty)
                    // + c — the translate applies to the point FIRST.
                    mtx.v[2] -= ax * mtx.v[0] + ay * mtx.v[1];
                    mtx.v[5] -= ax * mtx.v[3] + ay * mtx.v[4];
                }
                MatrixShadow::write_matrix(heap_, mat, mtx);
            }
        }
        return CallResult::handled_void();
    }

    // UC009: AOSP View attach state (mAttachInfo != null). Compose's
    // ensureCompositionCreated path queries isAttachedToWindow; the
    // dispatchAttachedToWindow entry point marks the node BEFORE
    // onAttachedToWindow is invoked (same order as AOSP).
    if (m == "isAttachedToWindow") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_bool(n ? n->attached_to_window : false);
    }
    // ── F-NEW-442 (CONT-104): AOSP View.getRootWindowInsets attach law.
    // AOSP View.java (API 23+): mAttachInfo != null →
    // attachInfo.mViewRootImpl.getWindowInsets() — NON-NULL on every attached
    // view; no AttachInfo yet → null. The null side is already lawful here
    // (probe row PREATTACH null=true); the missing side is the attached face:
    // the API bridge fell through to a silent stub null, and androidx's
    // WindowInsetsCompat.toWindowInsetsCompat (Ln0/k1;.c — R8-inlined
    // requireNonNull via getClass()) threw NPE x8 → start.onCreate
    // APP-BOUNDARY unwind → white frame. Real-APK oracle:
    // chess_jwtc_298 RecyclerView.onAttachedToWindow →
    // ViewCompat.getRootWindowInsets(view) → null → NPE (run/cont104/chess_pre).
    // The answer object is the SAME root-insets model the F-NEW-384
    // frame-boundary dispatch materializes (Landroid/view/WindowInsets;
    // + __root_insets__=1) — one model, two delivery laws (pull at
    // attach-time consumers, push at frame boundary). Probes:
    // fixtures/cont104_insets_probe rows ATTACHED nonnull / PREATTACH null.
    if (m == "getRootWindowInsets") {
        static thread_local uint32_t f580_enter_n = 0;
        if (f580_enter_n < 12) {
            ++f580_enter_n;
            std::cerr << "[F-NEW-580-ENTER] getRootWindowInsets bridge"
                      << " view=" << ctx.receiver_id
                      << " cls=" << ctx.class_name << std::endl;
        }
        const auto* n = find_node(ctx.receiver_id);
        if (!n || !n->attached_to_window) {
            // ── F-NEW-580 (S188 W6): in-window pre-attach face ────────────
            // AOSP never reaches the pre-attach read: ViewRootImpl
            // .performTraversals dispatches attached-to-window BEFORE
            // measure, so every framework consumer (DrawerLayout.onMeasure
            // → ViewCompat.getRootWindowInsets(this)) reads POST-attach.
            // The runtime's single-window measure pass reaches measure
            // PRE-attach (tranquilstopwatch ts_w6ft: DrawerLayout
            // getRootWindowInsets → null → WindowInsetsCompat chain
            // h0.c(null) → Insets.left read on null NPE ×2 → onCreate
            // APP-BOUNDARY unwind). The OBSERVABLE AOSP contract for a view
            // that lives in the window tree is the root insets — null is
            // reserved for true orphans (the AOSP mAttachInfo==null face:
            // fixtures/cont104_insets_probe C104-PREATTACH row null=true
            // preserved — its detached View has NO parent and is NOT the
            // window-content root, both predicates below stay false).
            // In-window predicate (bounded, honest):
            //  (a) the node has a parent in the runtime view tree, or
            //  (b) the node IS the activity's window-content root (the
            //      setContentView target — AOSP wraps it in DecorView,
            //      always attached; the runtime treats it as the window
            //      root itself).
            bool in_window = false;
            if (n && n->parent_id != 0) {
                in_window = true;
            } else if (n && registry_) {
                if (auto* act = registry_->find_as<ActivityShadow>()) {
                    in_window = (act->content_view_id() != 0 &&
                                 act->content_view_id() == ctx.receiver_id);
                }
            }
            if (!in_window) {
                static thread_local uint32_t f580_miss_n = 0;
                if (f580_miss_n < 12) {
                    ++f580_miss_n;
                    uint32_t cv = 0;
                    if (auto* act2 = registry_
                                         ? registry_->find_as<ActivityShadow>()
                                         : nullptr)
                        cv = act2->content_view_id();
                    std::cerr << "[F-NEW-580-MISS] root-insets null face"
                              << " view=" << ctx.receiver_id
                              << " parent=" << (n ? n->parent_id : 0)
                              << " attached="
                              << (n && n->attached_to_window ? 1 : 0)
                              << " content_root=" << cv << std::endl;
                }
                return CallResult::handled_null();
            }
            static thread_local uint32_t f580_n = 0;
            if (f580_n < 16) {
                ++f580_n;
                std::cerr << "[F-NEW-580] root-insets pre-attach in-window"
                          << " view=" << ctx.receiver_id
                          << (n && n->parent_id != 0 ? " parented"
                                                     : " content-root")
                          << std::endl;
            }
        }
        if (!heap_) return CallResult::handled_null();
        uint32_t wi = heap_->allocate("Landroid/view/WindowInsets;");
        heap_->set_object_int_field(wi, "__root_insets__", 1);
        return CallResult::handled_object(wi, "Landroid/view/WindowInsets;");
    }
    // ── F-NEW-442b (CONT-104): AOSP View.computeSystemWindowInsets law.
    // AOSP View.java: NEVER returns null for a non-null insets input —
    //   attached path: ViewRootImpl dispatch sets outLocalInsets, then the
    //   CONSUMED variant is returned; no-AttachInfo fast path:
    //   outLocalInsets.setEmpty() + the SAME insets object.
    // The runtime's single-window model (F-NEW-384 zero-inset window)
    // satisfies the consumed-of-zero ≡ input identity, so the lawful answer
    // here is setEmpty() + the input object — matching BOTH AOSP paths'
    // observable behavior. Real-APK oracle: chess androidx
    // ActionBarOverlayLayout.onApplyWindowInsets → ViewCompat
    // Api23Impl.computeSystemWindowInsets (Ln0/f0;.b: k1.b() platform non-null
    // → view.computeSystemWindowInsets → k1.c(result, view) with the
    // R8-inlined requireNonNull getClass()) — the silent stub null was the
    // second k1.c NPE source ×8 (run/cont104/chess_ct CL-TRACE d=3).
    if (m == "computeSystemWindowInsets") {
        const uint32_t insets = ctx.arg_as_object(0, 0);
        const uint32_t rect = ctx.arg_as_object(1, 0);
        if (rect != 0 && heap_) {
            heap_->set_object_int_field(rect, "left", 0);
            heap_->set_object_int_field(rect, "top", 0);
            heap_->set_object_int_field(rect, "right", 0);
            heap_->set_object_int_field(rect, "bottom", 0);
        }
        if (insets == 0) return CallResult::handled_null();
        return CallResult::handled_object(insets, "Landroid/view/WindowInsets;");
    }
    // ── F-NEW-442e (CONT-104): AOSP View.dispatchApplyWindowInsets law.
    // AOSP View.java: dispatchApplyWindowInsets(insets) → the registered
    // OnApplyWindowInsetsListener if present, else onApplyWindowInsets(insets);
    // the platform DEFAULT answers the insets object — NEVER null for a
    // non-null input. The runtime's F-NEW-384 walk already dispatches into
    // DEX-level overrides (dispatchApplyWindowInsets/onApplyWindowInsets
    // try_recursive_invoke) BEFORE this bridge is reached, so the lawful
    // bridge face here is the no-listener/no-override pass-through: return
    // the input insets. Real-APK oracle: chess androidx d0.a (R8-renamed
    // ViewCompat Api21 dispatch wrapper — a pure
    // `view.dispatchApplyWindowInsets(insets)` delegation) called from
    // ActionBarOverlayLayout.onMeasure → k1.c(stripped, content) with the
    // silent stub null → the FOURTH k1.c NPE source ×8
    // (run/cont104/chess_ct3 CL-TRACE d=2).
    if (m == "dispatchApplyWindowInsets") {
        const uint32_t insets = ctx.arg_as_object(0, 0);
        if (insets == 0) return CallResult::handled_null();
        return CallResult::handled_object(insets, "Landroid/view/WindowInsets;");
    }
    if (m == "dispatchAttachedToWindow") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->attached_to_window = true;
        return CallResult::handled_void();
    }
    if (m == "dispatchDetachedFromWindow") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->attached_to_window = false;
        return CallResult::handled_void();
    }
    if (m == "isLaidOut") {
        // AOSP: mLeft != mRight || mTop != mBottom — after performLayout.
        const auto* n = find_node(ctx.receiver_id);
        bool laid = n && (n->width > 0 && n->height > 0);
        return CallResult::handled_bool(laid);
    }

    if (m == "<init>") {
        // View(Context), View(Context, AttributeSet), View(Context, AttributeSet, int)
        // Allocate a fresh node bound to this receiver.
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // F-031 (MASTER-5 §B) — AOSP View.mContext law: View.<init> stores
        // its FIRST Context argument and getContext() returns it for the
        // lifetime of the view (AOSP View.java: mContext = context in every
        // ctor; `public final Context getContext() { return mContext; }`).
        // The EXP-071 capture block below this point was DEAD CODE — the
        // early return here shadowed it, so context_object_id was never
        // stored and getContext() returned null for every View. First
        // real-APK hit: dooz Compose chain — ComposeView.getContext -> null
        // -> AndroidComposeView built with null context ->
        // Context.getSystemService NPE inside
        // AndroidComposeViewAccessibilityDelegateCompat.<init> ->
        // composition killed before any content node existed.
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            uint32_t ctx_id = ctx.args[0].object_id;
            if (ctx_id != 0 && ctx_id != ctx.receiver_id) {
                n->context_object_id = ctx_id;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "setId") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->android_view_id = ctx.arg_as_int(0);
        return CallResult::handled_void();
    }
    if (m == "getId") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? n->android_view_id : 0);
    }
    if (m == "getParent") {
        const auto* n = find_node(ctx.receiver_id);
        // GATE A G-7 (issue #370 §4): the F-057 duality route calls this
        // shadow for EVERY getParent receiver — including non-view classes
        // (java.io.File.getParent). A receiver with NO ViewShadow node is
        // not part of the view tree: for a view-family class the
        // detached-view null stays authoritative (AOSP View.getParent can
        // legitimately be null pre-attach); for any other receiver the
        // call is NOT ours — not_handled lets class-based routing reach
        // the owning law (R-NEW-347 File name-component law). Pre-fix the
        // node-less branch answered handled_null for ALL receivers and the
        // File law starved (probe FILE-10 parent=null for an absolute
        // parent).
        if (!n) {
            const std::string cls =
                ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class;
            if (handles_class(cls)) return CallResult::handled_null();
            return CallResult::not_handled();
        }
        if (std::getenv("MINIANDROID_TAG_TRACE")) {
            std::cerr << "[TAG-TRACE] getParent view=" << ctx.receiver_id
                      << " found=" << (n ? 1 : 0)
                      << " parent=" << (n ? n->parent_id : 0)
                      << std::endl;
        }
        if (n->parent_id == 0) return CallResult::handled_null();
        // F-023 (AOSP View.getParent type law): the static return type is
        // ViewParent, but the RUNTIME object is always a ViewGroup (a View
        // subclass). Callers do `parent as? View` (Kotlin) or check-cast —
        // returning the interface type as the runtime class breaks that
        // cast and the ViewTree* owner parent-walk dead-ends.
        // Return the parent node's REAL class descriptor.
        const auto* pn = find_node(n->parent_id);
        std::string pcls = (pn && !pn->class_desc.empty())
                               ? pn->class_desc : "Landroid/view/View;";
        return CallResult::handled_object(n->parent_id, pcls);
    }
    if (m == "addView" || m == "addViewInLayout") {
        uint32_t child = ctx.arg_as_object(0, 0);
        // EXP-061: Trace addView to debug why PhoneView's children aren't connected
        std::cerr << "[EXP061-ADDVIEW] parent=" << ctx.receiver_id
                  << " parent_class=" << ctx.class_name
                  << " child=" << child
                  << std::endl;
        if (child == 0) return CallResult::handled_void();
        add_child(ctx.receiver_id, child);
        // ─────────────────────────────────────────────────────────────────
        // R-NEW-347 (S42) — AOSP addViewInner attach law (record side).
        // AOSP ViewGroup.addViewInner(): when the PARENT is already
        // attached (mAttachInfo != null and the
        // FLAG_PREVENT_DISPATCH_ATTACHED_TO_WINDOW guard is clear — the
        // engine models no group flags, so the guard is always clear),
        // the child is attached IMMEDIATELY:
        //     child.dispatchAttachedToWindow(mAttachInfo, visibility);
        // The shadow cannot invoke DEX code, so it only records the
        // pending attach; the engine consumes it right after this call
        // returns (bridge_to_api pending-consume law) and runs the
        // child's real onAttachedToWindow() chain — see
        // dispatch_attached_subtree_from() in dalvik_engine.cpp.
        // Demand: compose 2026.06.01 (dooz_23) addViews the
        // AndroidComposeView into the already-attached ComposeView during
        // the first onMeasure; AndroidComposeView.onAttachedToWindow() is
        // the ONLY consumer of the pending onReadyForComposition request
        // (Lt4;->n0) — the composition start.
        // ─────────────────────────────────────────────────────────────────
        if (auto* pn = find_node(ctx.receiver_id)) {
            if (pn->attached_to_window) {
                record_pending_child_attach(ctx.receiver_id, child);
                std::cerr << "[R347-ATTACH] parent=" << ctx.receiver_id
                          << " attached -> pending child-attach child="
                          << child << std::endl;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "removeView" || m == "removeViewInLayout") {
        uint32_t child = ctx.arg_as_object(0, 0);
        if (child != 0) remove_child(ctx.receiver_id, child);
        return CallResult::handled_void();
    }
    // ── F-NEW-685 (W31): the ViewGroup INDEX-based removal family ──────
    // The runtime had the object-identity removal arms (removeView /
    // removeViewInLayout above) but NONE of the index arms AOSP apps
    // drive teardown through: ListView/LinearLayout cleanup code calls
    // removeViewAt(int) / removeViews(int,int) / removeViewsInLayout(
    // int,int); every call fell through to the generic stub tail (silent
    // no-op — the child stayed in mChildren and the app face kept the
    // removed row). AOSP ViewGroup.java laws (the R-NEW-302 removal
    // doctrine extended to the index family):
    //   removeViewAt(int index): getChildAt(index) supplies the child —
    //     an out-of-range index throws IndexOutOfBoundsException from
    //     getChildAt's bounds check BEFORE any removal; a valid index
    //     removes the child (mChildren compacts, child.mParent cleared)
    //     and requestLayout() fires (the R-NEW-302 full-removal law —
    //     remove_child() already sets it).
    //   removeViews(int start, int count): the RANGE removal; the
    //     out-of-layout form finishes with requestLayout().
    //   removeViewsInLayout(int start, int count): the layout-pass form —
    //     identical removal, NO requestLayout (AOSP removeViewInLayout
    //     contract; the detachViewFromParent family below documents the
    //     same in-pass rule — a layout request inside the pass it serves
    //     is meaningless and AOSP does not issue one).
    //   An invalid range (start<0, count<0, start+count>childCount) walks
    //     AOSP's raw mChildren[start+i] access → ArrayIndexOutOfBounds-
    //     Exception; the engine's deferred-throw law carries it as the
    //     JDK index family (IndexOutOfBoundsException) — the same
    //     normalization the subList-style bounds arms use. count==0 is
    //     AOSP's empty-loop no-op (no exception even for a degenerate
    //     start).
    if (m == "removeViewAt") {
        auto* n = find_node(ctx.receiver_id);
        if (n == nullptr) return CallResult::handled_void();
        int32_t idx = ctx.arg_as_int(0, -1);
        if (idx < 0 || static_cast<size_t>(idx) >= n->children.size()) {
            // AOSP getChildAt bounds check throws before any removal.
            return CallResult::handled_exception(
                "Ljava/lang/IndexOutOfBoundsException;",
                "index=" + std::to_string(idx) + " childCount=" +
                    std::to_string(n->children.size()));
        }
        remove_child(ctx.receiver_id, n->children[static_cast<size_t>(idx)]);
        return CallResult::handled_void();
    }
    if (m == "removeViews" || m == "removeViewsInLayout") {
        auto* n = find_node(ctx.receiver_id);
        if (n == nullptr) return CallResult::handled_void();
        int32_t start = ctx.arg_as_int(0, -1);
        int32_t count = ctx.arg_as_int(1, 0);
        if (count == 0) return CallResult::handled_void();
        if (start < 0 || count < 0 ||
            static_cast<size_t>(start) + static_cast<size_t>(count) >
                n->children.size()) {
            return CallResult::handled_exception(
                "Ljava/lang/IndexOutOfBoundsException;",
                "removeViews start=" + std::to_string(start) +
                    " count=" + std::to_string(count) + " childCount=" +
                    std::to_string(n->children.size()));
        }
        // AOSP removeViewsInLayout iterates BACKWARD (count-1 .. 0) so
        // the erases stay index-stable; keep the same order.
        for (int32_t i = count - 1; i >= 0; --i) {
            const uint32_t child =
                n->children[static_cast<size_t>(start) +
                            static_cast<size_t>(i)];
            if (auto* cn = find_node(child)) cn->parent_id = 0;
            n->children.erase(n->children.begin() + start + i);
        }
        if (m == "removeViews") {
            // R-NEW-302: the out-of-layout range form → requestLayout.
            layout_dirty = true;
        }
        return CallResult::handled_void();
    }
    // ── F-NEW-323 (CONT-51): the AOSP ViewGroup detach/attach family ──
    // RecyclerView's ChildHelper drives this family through REAL DEX
    // (solitaire ay$5.c = ChildHelper.Callback.detachViewFromParent,
    // ay.a synthetic accesses → ay.detachViewFromParent(I) /
    // ay.attachViewToParent(V,I,LP)). The runtime had NO bridge for any
    // of them — every call was a silent no-op, so after the FIRST
    // detach the children table stayed at full length and the NEXT
    // detachAndScrap cycle re-caught the same (FLAG_TMP_DETACHED)
    // child, tripping the DEX-side defense: IAE "called detach on an
    // already detached child …" → GameSelector.onCreate died (the
    // recorded CONT-51 first divergence). AOSP ViewGroup.java laws:
    //   detachViewFromParent(int|View): child leaves mChildren
    //     (childCount decrements, array compacts) but child.mParent is
    //     KEPT — detachment is a transient state inside ONE layout
    //     traversal; no requestLayout (the caller reattaches or removes
    //     within the same pass).
    //   attachViewToParent(View, int, LayoutParams): child.mParent kept,
    //     child re-inserted at the given index (index<0 → append), and
    //     child.mLayoutParams = params (AOSP View.mLayoutParams
    //     single-slot law — F-NEW-322's record keeps getLayoutParams
    //     identity-faithful afterwards).
    //   removeDetachedView(View, boolean): the FULL removal — mParent
    //     cleared (removeView semantics; R-NEW-302 requestLayout too).
    if (m == "detachViewFromParent") {
        auto* n = find_node(ctx.receiver_id);
        if (n != nullptr && !n->children.empty()) {
            int32_t idx = -1;
            if (ctx.args.size() >= 1 && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
                uint32_t child = ctx.arg_as_object(0, 0);
                for (size_t k = 0; k < n->children.size(); ++k) {
                    if (n->children[k] == child) { idx = static_cast<int32_t>(k); break; }
                }
            } else {
                idx = ctx.arg_as_int(0, -1);
            }
            if (idx >= 0 && static_cast<size_t>(idx) < n->children.size()) {
                // AOSP: mChildren compaction — the child node itself is
                // kept alive (the app/DEX still holds it) and parent_id
                // is NOT cleared (child.mParent survives the detach).
                const uint32_t detached_child = n->children[static_cast<size_t>(idx)];
                n->children.erase(n->children.begin() + idx);
                std::cerr << "[F-NEW-323] detachViewFromParent parent="
                          << ctx.receiver_id << " idx=" << idx
                          << " child=" << detached_child
                          << " left=" << n->children.size()
                          << std::endl;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "attachViewToParent") {
        // AOSP attachViewToParent(View child, int index, LayoutParams
        // params): mParent kept, mChildren[index] = child (index<0 →
        // append), mLayoutParams = params.
        uint32_t child = ctx.arg_as_object(0, 0);
        if (child != 0) {
            auto* cn = find_node(child);
            if (cn != nullptr) {
                if (cn->parent_id == 0) cn->parent_id = ctx.receiver_id;
                auto* n = find_node(ctx.receiver_id);
                if (n != nullptr) {
                    // no double-add (AOSP asserts the child is detached)
                    bool present = false;
                    for (uint32_t c : n->children) if (c == child) { present = true; break; }
                    if (!present) {
                        int32_t idx = ctx.arg_as_int(1, -1);
                        if (idx < 0 || static_cast<size_t>(idx) > n->children.size())
                            n->children.push_back(child);
                        else
                            n->children.insert(n->children.begin() + idx, child);
                    }
                    // F-NEW-322 cooperation: the params argument becomes
                    // the child's mLayoutParams object identity.
                    if (ctx.args.size() >= 3 && ctx.args[2].kind == CallContext::Arg::Kind::OBJECT) {
                        uint32_t lp = ctx.arg_as_object(2, 0);
                        if (lp != 0 && heap_->has_object(lp)) {
                            std::string lp_cls;
                            heap_->get_object_class(lp, lp_cls);
                            cn->layout_params_object = lp;
                            if (!lp_cls.empty()) cn->layout_params_class = lp_cls;
                        }
                    }
                }
            }
        }
        return CallResult::handled_void();
    }
    if (m == "removeDetachedView") {
        uint32_t child = ctx.arg_as_object(0, 0);
        if (child != 0) remove_child(ctx.receiver_id, child);
        return CallResult::handled_void();
    }
    if (m == "removeAllViews" || m == "removeAllViewsInLayout") {
        auto* n = find_node(ctx.receiver_id);
        if (n) {
            for (uint32_t c : n->children) {
                if (auto* child = find_node(c)) child->parent_id = 0;
            }
            n->children.clear();
        }
        // R-NEW-302: removeAllViews → requestLayout.
        layout_dirty = true;
        return CallResult::handled_void();
    }
    if (m == "getChildAt") {
        auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_null();
        int32_t idx = ctx.arg_as_int(0, -1);
        if (idx < 0 || (size_t)idx >= n->children.size()) return CallResult::handled_null();
        // ── ADDITIONAL-AUDIT P0-3 (real class identity law) ────────────
        // AOSP ViewGroup.getChildAt returns the ACTUAL child object; app
        // code check-casts it (AppCompat delegate: content.getChildAt →
        // ViewGroup/ComposeView) — a generic View descriptor broke every
        // subclass dispatch while the object id was correct.
        return CallResult::handled_object(
            n->children[idx],
            real_view_class(this, n->children[idx], "Landroid/view/View;"));
    }
    if (m == "getChildCount") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? static_cast<int32_t>(n->children.size()) : 0);
    }
    // ── CONT-101 T6 (F-NEW-418): AOSP ViewGroup child-order laws ────────
    // indexOfChild(View): AOSP ViewGroup.indexOfChild — array identity
    // scan, -1 when the view is not a child of the receiver.
    // ROOT CAUSE (c99zo PRE probe): unimplemented → answered the generic
    // 0 for EVERY child ("first child" for all) — app z-order bookkeeping
    // and adapter code reading indices were silently wrong.
    if (m == "indexOfChild") {
        const auto* n = find_node(ctx.receiver_id);
        uint32_t child = ctx.arg_as_object(0, 0);
        if (!n || child == 0) return CallResult::handled_int(-1);
        for (size_t i = 0; i < n->children.size(); ++i)
            if (n->children[i] == child)
                return CallResult::handled_int(static_cast<int32_t>(i));
        return CallResult::handled_int(-1);
    }
    // bringToFront(): AOSP View.bringToFront → parent.bringChildToFront:
    // the child is REMOVED from the parent's children array and RE-ADDED
    // at the END (paint order = array order → the moved child paints
    // LAST = on top), then requestLayout+invalidate. ROOT CAUSE (c99zo
    // PRE probe): silent no-op — PHASE2 raster identical to PHASE1
    // (Q1/Q2 diverged: B/C stayed on top of the brought-to-front A).
    if (m == "bringToFront") {
        auto* n = find_node(ctx.receiver_id);
        if (n && n->parent_id) {
            if (auto* p = find_node(n->parent_id)) {
                for (size_t i = 0; i < p->children.size(); ++i) {
                    if (p->children[i] == ctx.receiver_id) {
                        p->children.erase(p->children.begin() + i);
                        p->children.push_back(ctx.receiver_id);
                        break;
                    }
                }
                layout_dirty = true;  // requestLayout+invalidate equivalent
            }
        }
        return CallResult::handled_void();
    }
    // bringChildToFront(View): the ViewGroup-side AOSP entry point
    // (View.bringToFront forwards here when the parent is a ViewGroup).
    if (m == "bringChildToFront") {
        auto* p = find_node(ctx.receiver_id);
        uint32_t child = ctx.arg_as_object(0, 0);
        if (p && child != 0) {
            for (size_t i = 0; i < p->children.size(); ++i) {
                if (p->children[i] == child) {
                    p->children.erase(p->children.begin() + i);
                    p->children.push_back(child);
                    break;
                }
            }
            layout_dirty = true;
        }
        return CallResult::handled_void();
    }
    if (m == "findViewById") {
        int32_t target_id = ctx.arg_as_int(0, 0);
        // ── ROOT-056 (S112): AOSP NO_ID lookup law ─────────────────────
        // View.NO_ID == -1 and no View ever carries id 0 or -1
        // (AOSP View.findViewById: id <= 0 can only answer null —
        // "view.getId() < 0" is the unset-id contract). The old path
        // searched the tree anyway and resolveAnchorView's NO_ID probe
        // (findViewById(mAnchorId==0 after iget default)) accidentally
        // matched the ROOT node (android_view_id unset → matched by
        // position) → "View can not be anchored to the parent
        // CoordinatorLayout" IllegalStateException → bridge died.
        // Law: id 0 / -1 → null, no search.
        if (target_id <= 0) {
            return CallResult::handled_null();
        }
        // S99 AOSP LAW FIX (babydots AppCompatDelegateImpl.createSubDecor
        // pc=326 evidence): View.findViewById(id) searches THE RECEIVER'S
        // SUBTREE (View.java) — the old path force-overrode the receiver
        // with the Activity window content root, so a NOT-YET-ATTACHED
        // subdecor root (abc_screen_simple FitWindowsLinearLayout,
        // receiver=1104) searched the WRONG tree and answered null →
        // ContentFrameLayout.setAttachListener NPE at the next pc.
        // Order: (1) receiver subtree (AOSP truth), (2) window content
        // root (legacy compat for receivers that are unattached nodes or
        // views inflated outside the content tree), (3) the S83 lazy
        // android.R.id.content materialization below.
        // W45 / F-NEW-889 (the findViewById one-law): a View receiver
        // NEVER falls back to a cross-tree scan — the R-NEW-441b full
        // node scan no longer runs implicitly inside find_by_android_id,
        // so a receiver whose subtree and the window content root both
        // miss answers NULL (AOSP receiver isolation — the old implicit
        // scan could steal a node from anywhere in the window, an
        // identity hazard when the same logical lookup also ran through
        // a window-level arm with a different, decor-wide answer).
        uint32_t found = 0;
        uint32_t search_root = ctx.receiver_id;
        if (registry_) {
            auto* act_shadow = registry_->find_as<ActivityShadow>();
            if (act_shadow && act_shadow->content_view_id() != 0) {
                // Legacy compat root (window content).
                uint32_t legacy_root = act_shadow->content_view_id();
                // (1) AOSP receiver-subtree search first.
                if (ctx.receiver_id != 0) {
                    if (std::getenv("MINIANDROID_FINDVIEW_DIAG")) {
                        std::cerr << "[FINDVIEW-DIAG] receiver=" << ctx.receiver_id
                                  << " cls=" << ctx.receiver_class
                                  << " node=" << (find_node(ctx.receiver_id) ? "YES" : "NO")
                                  << " target=0x" << std::hex << target_id << std::dec
                                  << std::endl;
                    }
                    found = find_by_android_id(ctx.receiver_id, target_id);
                    if (found != 0) {
                        std::cerr << "[EXP088-B-VS] findViewById: target=0x"
                                  << std::hex << target_id << " receiver="
                                  << ctx.receiver_id << std::dec
                                  << " → FOUND view_id=" << found
                                  << " (receiver subtree)" << std::endl;
                        // ── ADDITIONAL-AUDIT P0-3 (real class identity) ──
                        return CallResult::handled_object(
                            found, real_view_class(this, found,
                                                   "Landroid/view/View;"));
                    }
                }
                search_root = legacy_root;
            }
        }
        std::cerr << "[EXP088-B-VS] findViewById: target=0x" << std::hex << target_id
                  << " search_root=" << search_root << std::dec << std::endl;
        if (found == 0) found = find_by_android_id(search_root, target_id);
        if (found != 0) {
            std::cerr << "[EXP088-B-VS] FOUND view_id=" << found << std::endl;
            // ── ADDITIONAL-AUDIT P0-3 (real class identity) ───────────
            return CallResult::handled_object(
                found, real_view_class(this, found, "Landroid/view/View;"));
        }
        // ── S83-GFX-BASE (AOSP window content-root law) ──────────────────
        // android.R.id.content (0x01020002) ALWAYS resolves on a live
        // window: PhoneWindow installs a content parent (FrameLayout) under
        // the DecorView at attach time. androidx ComposeView.setContent
        // does `decor.findViewById<ViewGroup>(R.id.content)` then calls
        // getChildAt/addView on it — a null here NPEs the whole Compose
        // root (APP-001 exact trace: ComponentActivityKt.setContent pc=18
        // "getChildAt on null object reference"). Lazily materialize the
        // content parent on first lookup.
        //
        // ── ADDITIONAL-AUDIT P0-2 (ONE STABLE CONTENT OBJECT LAW) ────────
        // The old implementation allocated a NEW FrameLayout on EVERY call
        // (next_window_content_id_++ inside the lookup) while the comment
        // claimed idempotence. AOSP PhoneWindow law: the content parent is
        // ONE object per window — DecorView.findViewById(android.R.id.
        // content) answers the SAME instance every call; framework
        // machinery (AppCompat ContentFrameLayout attach, ComposeView
        // setContent, fragment containers) attaches children to that
        // instance. Two identities = split ViewTree = owner/tag lookups
        // reach the wrong branch = blank/partial screens.
        // Resolution order:
        //   (1) an existing content node inside the searched subtree,
        //   (2) the per-window remembered node (window_content_nodes_),
        //   (3) only then materialize a new node and remember it.
        // add_child (not raw push_back) dedupes repeated parent-child edges.
        if (target_id == 0x01020002 /* android.R.id.content */) {
            const std::string content_cls = "Landroid/widget/FrameLayout;";
            uint32_t existing = search_root != 0
                                    ? find_by_android_id(search_root, 0x01020002)
                                    : 0;
            if (existing == 0 && search_root != 0) {
                auto it = window_content_nodes_.find(search_root);
                if (it != window_content_nodes_.end()) existing = it->second;
            }
            // ── S25-W1a (PH1, flip DataBinding chain): the content-parent
            // UNIFICATION law, materialize-branch guard. findViewById
            // (android.R.id.content) whose rooted BFS missed MUST reuse the
            // live ContentFrameLayout-family node instead of materializing
            // a parallel FrameLayout. AOSP answers ONE content parent per
            // window (PhoneWindow.mContentParent): a parallel node has no
            // children — the S24-W1 adoption lives on the REAL content
            // frame inside the sub-decor stack — so framework iteration
            // over the parallel node sees an empty host and answers null
            // (flip_a_coin: DataBindingUtil.setContentView → bind(null) →
            // generated ActivityMainBinding.setPresenter NPE at onCreate
            // pc=22, baseline rc=1 ×3; F-NEW-220 already documents the same
            // trap for the materialized-anchor face). Class-family keyed —
            // never package-name keyed; the BFS-root miss covers both the
            // unstamped id (the sub-decor id-swap never executed on this
            // node) and the inside-subtree search-root face.
            if (existing == 0) {
                static const bool s25_scan_diag =
                    std::getenv("MINIANDROID_INFLATE_DIAG") != nullptr;
                size_t s25_cfl = 0;
                for (const auto& [s25_nid, s25_n] : nodes_) {
                    // Class-family match only — the sub-decor's
                    // ContentFrameLayout may be RECORDED without a parent
                    // mount (the R005 path links the FitWindows stack, the
                    // content frame itself is reached through the children
                    // walk), so a parent_id filter would reject the very
                    // node this law exists to reuse (flip_w1 measured face).
                    // The 0x01020002-stamped node matches too: the S25-W1a
                    // bind-time host (dalvik_bridge.cpp) is a FrameLayout —
                    // when a lookup's BFS roots BELOW the host (the legacy
                    // search root is the activity content root), the
                    // upward host is invisible to the subtree walk and the
                    // id-stamp is the only identity that survives.
                    if (s25_n &&
                        (s25_n->class_desc.find("ContentFrameLayout") !=
                             std::string::npos ||
                         s25_n->android_view_id == 0x01020002)) {
                        ++s25_cfl;
                        if (existing == 0) existing = s25_nid;
                    }
                }
                if (s25_scan_diag)
                    std::cerr << "[S25-W1-SCAN] content lookup: nodes="
                              << nodes_.size() << " ContentFrameLayout="
                              << s25_cfl << " chosen=" << existing
                              << std::endl;
            }
            if (existing != 0 && find_node(existing)) {
                std::cerr << "[P0-2-CONTENT] android.R.id.content REUSED node="
                          << existing << " (window=" << search_root
                          << ", one-stable-object law)" << std::endl;
                if (search_root != 0)
                    window_content_nodes_[search_root] = existing;
                // #676 (S83-CONTENT-CHILD): enforce the AOSP DecorView →
                // content → root shape on the reused node too (the lazy
                // materialization may have linked it under the root).
                apply_content_parent_child_law(existing);
                return CallResult::handled_object(
                    existing, real_view_class(this, existing, content_cls));
            }
            const uint32_t content_id = next_window_content_id_++;
            auto* content = get_or_create_node(content_id, content_cls);
            content->android_view_id = 0x01020002;
            if (search_root != 0) {
                add_child(search_root, content_id);   // edge-deduping law
                window_content_nodes_[search_root] = content_id;
                std::cerr << "[S83-CONTENT] android.R.id.content node="
                          << content_id << " linked under view="
                          << search_root << " (single stable object)"
                          << std::endl;
            }
            // #676 (S83-CONTENT-CHILD): re-link the AOSP PhoneWindow
            // installDecor shape — DecorView → content parent → inflated
            // root (the legacy link above stays for the no-setContentView
            // case; the law is a no-op then). Pre-law the content parent
            // was a CHILD of the root: getChildAt(0) answered null and the
            // simplestopwatch child0.setBackgroundColor NPE killed
            // onCreate (issue #676).
            apply_content_parent_child_law(content_id);
            return CallResult::handled_object(content_id, content_cls);
        }
        std::cerr << "[EXP088-B-VS] NOT FOUND" << std::endl;
        return CallResult::handled_null();
    }
    if (m == "findViewWithTag") {
        // Tag is an Object — we don't track tags.
        return CallResult::handled_null();
    }
    // ── S83-GFX-BASE: View.getViewTreeObserver() law ─────────────────────
    if (m == "getViewTreeObserver") {
        return CallResult::handled_object(view_tree_observer_id_,
                                          "Landroid/view/ViewTreeObserver;");
    }
    if (ctx.class_name.find("ViewTreeObserver") != std::string::npos ||
        ctx.receiver_class.find("ViewTreeObserver") != std::string::npos) {
        if (m.rfind("addOn", 0) == 0 || m.rfind("removeOn", 0) == 0) {
            observer_listener_events_++;
            return CallResult::handled_void();
        }
        if (m == "isAlive") return CallResult::handled_bool(true);
        if (m == "checkAlive") return CallResult::handled_bool(true);
        if (m == "dispatchOnDraw" || m == "dispatchOnGlobalLayout" ||
            m == "dispatchOnPreDraw") {
            return CallResult::handled_bool(true);
        }
    }
    if (m == "setVisibility") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const int old_vis = n->visibility;
        n->visibility = ctx.arg_as_int(0, 0);
        // ── ADDITIONAL-AUDIT P1-1 (AOSP View.setVisibility law) ─────────
        // AOSP setVisibility → setFlags → (PFLAG_DRAWING_STATE_CHANGED +
        // requestLayout + invalidate). GONE changes LAYOUT INPUTS (the
        // node leaves the measure pass — siblings expand, weights rescale);
        // every transition invalidates the next traversal. Without the
        // requestLayout raise, DEX toggles kept the OLD measured geometry:
        // panels vanished but siblings stayed collapsed / content stayed
        // 0x0 → stale screenshot (black/white/stale family).
        // The canonical render-path measure (R-NEW-302 layout_dirty law)
        // consumes the flag at the NEXT authoritative traversal — no
        // ad-hoc inline re-measure here.
        if (n->visibility != old_vis) {
            layout_dirty = true;
            std::cerr << "[P1-1-VIS] view=" << ctx.receiver_id << " "
                      << n->class_desc << " visibility " << old_vis
                      << " -> " << n->visibility
                      << " (requestLayout raised)" << std::endl;
        }
        // R-NEW-441 diagnostic (S132): who hides whole panels? The
        // opencalculator pad (constraintLayout2) went INVISIBLE during the
        // first real-DEX SlidingUpPanelLayout lifecycle wave — this trace
        // names the receiver and the DEX caller for the root-cause step.
        if (n->visibility != 0 &&
            std::getenv("MINIANDROID_VIS_TRACE") != nullptr) {
            std::cerr << "[VIS-TRACE] setVisibility(" << n->visibility
                      << ") on view=" << ctx.receiver_id << " "
                      << n->class_desc << std::endl;
        }
        return CallResult::handled_void();
    }
    // ── S99 (babydots SpeedDialView.init pc→ViewPropertyAnimatorCompat.
    //     rotation): View.animate() AOSP law (View.java): NEVER null —
    //     lazily creates and CACHES one ViewPropertyAnimator per view
    //     (mAnimationInfo.getOrCreateAnimatorsView). The old default answer
    //     was null → ViewPropertyAnimatorCompat.rotation NPE'd on the null
    //     receiver and SpeedDialView.init unwound out of onCreate.
    if (m == "animate") {
        auto it = view_animators_.find(ctx.receiver_id);
        if (it != view_animators_.end()) {
            return CallResult::handled_object(it->second,
                                              "Landroid/view/ViewPropertyAnimator;");
        }
        uint32_t obj = heap_ ? heap_->allocate("Landroid/view/ViewPropertyAnimator;") : 0;
        if (obj == 0) return CallResult::handled_null();
        view_animators_[ctx.receiver_id] = obj;
        return CallResult::handled_object(obj, "Landroid/view/ViewPropertyAnimator;");
    }
    // ViewPropertyAnimator methods — AOSP: fluent property setters return
    // the animator itself; start()/cancel() void; setListener void.
    if (ctx.class_name.find("ViewPropertyAnimator") != std::string::npos ||
        ctx.receiver_class.find("ViewPropertyAnimator") != std::string::npos) {
        static const char* kFluentProps[] = {
            "alpha", "rotation", "rotationX", "rotationY", "scaleX", "scaleY",
            "translationX", "translationY", "translationZ", "translationXBy",
            "translationYBy", "translationZBy", "alphaBy", "scaleXBy", "scaleYBy",
            "rotationBy", "rotationXBy", "rotationYBy", "x", "y", "z",
            "xBy", "yBy", "zBy", "setDuration", "setStartDelay",
            "setInterpolator", "setListener", "setUpdateListener",
            "withLayer", "withEndAction", "setGetter", NULL};
        for (int i = 0; kFluentProps[i]; ++i) {
            if (m == kFluentProps[i]) {
                if (ctx.has_receiver && ctx.receiver_id != 0) {
                    // S130 (R-NEW-435): record the property command; start()
                    // applies the settled end-state (bounded-pump law, the
                    // per-frame interpolation walk is the recorded frontier).
                    std::string base = m;
                    bool is_by = false;
                    if (base.size() > 2 && base.compare(base.size() - 2, 2, "By") == 0) {
                        base = base.substr(0, base.size() - 2);
                        is_by = true;
                    }
                    if (!ctx.args.empty()) {
                        const float v = ctx.arg_as_float(0, 0.0f);
                        auto& tgt = vp_anim_props_[ctx.receiver_id][base];
                        tgt = is_by ? tgt + v : v;
                        vp_anim_by_[ctx.receiver_id][base] = is_by;
                    }
                    return CallResult::handled_object(
                        ctx.receiver_id, "Landroid/view/ViewPropertyAnimator;");
                }
                return CallResult::handled_void();
            }
        }
        if (m == "start" || m == "end") {
            // S130 settle law: apply recorded properties to the target view
            // (AOSP ViewPropertyAnimator.start runs them over the duration;
            // the bounded-pump runtime settles them on this frame and the
            // interpolated walk stays the documented frontier).
            for (auto& kv : view_animators_) {
                if (kv.second != ctx.receiver_id) continue;
                auto* n = find_node(kv.first);
                if (!n) break;
                auto pit = vp_anim_props_.find(ctx.receiver_id);
                if (pit == vp_anim_props_.end()) break;
                for (auto& pv : pit->second) {
                    const float v = pv.second;
                    if (pv.first == "alpha")
                        n->alpha = uint8_t(std::min(1.0f, std::max(0.0f, v)) * 255.0f);
                    else if (pv.first == "translationX") n->translation_x = v;
                    else if (pv.first == "translationY") n->translation_y = v;
                    else if (pv.first == "scaleX") n->scale_x = v;
                    else if (pv.first == "scaleY") n->scale_y = v;
                    else if (pv.first == "rotation") n->rotation_deg = v;
                    else if (pv.first == "x") n->translation_x = v - float(n->x);
                    else if (pv.first == "y") n->translation_y = v - float(n->y);
                    std::cerr << "[ANIM-SETTLE] view=" << kv.first << " "
                              << pv.first << "=" << v << std::endl;
                }
                vp_anim_props_.erase(pit);
                break;
            }
            return CallResult::handled_void();
        }
        if (m == "start" || m == "cancel" || m == "end" || m == "startDelay") {
            return CallResult::handled_void();
        }
        if (m == "isRunning" || m == "isStarted") return CallResult::handled_bool(false);
    }
    if (m == "getVisibility") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? n->visibility : 0);
    }
    // ── MG-123 (S98): View scroll-offset laws (View.java L14600+) ──────
    // scrollTo(x,y): mScrollX=x; mScrollY=y; onScrollChanged; invalidate.
    // scrollBy(x,y): scrollTo(mScrollX+x, mScrollY+y).
    // getScrollX/Y(): the offsets the CONTENT draws at (−scroll).
    if (m == "scrollTo") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const int old_x = n->scroll_x, old_y = n->scroll_y;
        n->scroll_x = ctx.arg_as_int(0, 0);
        n->scroll_y = ctx.arg_as_int(1, 0);
        // S130 (R-NEW-428): AOSP View.scrollTo fires onScrollChanged(l, t,
        // oldl, oldt) when the offsets actually changed (View.java).
        if ((old_x != n->scroll_x || old_y != n->scroll_y) && scroll_changed_hook)
            scroll_changed_hook(ctx.receiver_id, n->scroll_x, n->scroll_y,
                                old_x, old_y);
        return CallResult::handled_void();
    }
    if (m == "scrollBy") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const int old_x = n->scroll_x, old_y = n->scroll_y;
        n->scroll_x += ctx.arg_as_int(0, 0);
        n->scroll_y += ctx.arg_as_int(1, 0);
        if ((old_x != n->scroll_x || old_y != n->scroll_y) && scroll_changed_hook)
            scroll_changed_hook(ctx.receiver_id, n->scroll_x, n->scroll_y,
                                old_x, old_y);
        return CallResult::handled_void();
    }
    // ── CONT-99 T2 (F-NEW-411): AOSP View.setScrollX/setScrollY — single-
    // axis scrollTo arms (View.java: setScrollX(l) → scrollTo(l, mScrollY)).
    // The generic stub silently dropped these, leaving setScrollY(150) a
    // no-op while scrollTo worked (probe [C99-SCRLL] scrollY=0 exp=150).
    if (m == "setScrollX" || m == "setScrollY") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const int old_x = n->scroll_x, old_y = n->scroll_y;
        if (m == "setScrollX") n->scroll_x = ctx.arg_as_int(0, 0);
        else                   n->scroll_y = ctx.arg_as_int(0, 0);
        if ((old_x != n->scroll_x || old_y != n->scroll_y) && scroll_changed_hook)
            scroll_changed_hook(ctx.receiver_id, n->scroll_x, n->scroll_y,
                                old_x, old_y);
        return CallResult::handled_void();
    }
    if (m == "getScrollX") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? n->scroll_x : 0);
    }
    if (m == "getScrollY") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? n->scroll_y : 0);
    }

    // ── S130 MASS BATCH (R-NEW-428/432/433/434): CompoundButton, focus,
    // alpha laws ─────────────────────────────────────────────────────────
    if (m == "setChecked" || m == "toggle") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const bool new_checked = (m == "setChecked") ? ctx.arg_as_bool(0, false)
                                                     : !n->checked;
        if (new_checked != n->checked) {
            n->checked = new_checked;
            // AOSP CompoundButton.setChecked: fires onCheckedChanged BEFORE
            // the external listener broadcast.
            if (checked_hook) checked_hook(ctx.receiver_id, n->checked);
        }
        return CallResult::handled_void();
    }
    if (m == "isChecked") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_bool(n ? n->checked : false);
    }
    if (m == "setAlpha") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const float a = ctx.arg_as_float(0, 1.0f);
        n->alpha = uint8_t(std::min(1.0f, std::max(0.0f, a)) * 255.0f);
        return CallResult::handled_void();
    }
    if (m == "getAlpha") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? float(n->alpha) / 255.0f : 1.0f);
    }
    if (m == "setFocusable" || m == "setFocusableInTouchMode") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const bool v = ctx.arg_as_bool(0, true);
        if (m == "setFocusable") n->focusable = v;
        else n->focusable_in_touch_mode = v;
        return CallResult::handled_void();
    }
    if (m == "requestFocus") {
        // AOSP View.requestFocus → requestFocusNoLog: sets the focus chain.
        set_focused_view(ctx.receiver_id);
        return CallResult::handled_bool(true);
    }
    if (m == "clearFocus") {
        if (focused_view_id == ctx.receiver_id) focused_view_id = 0;
        if (auto* n = find_node(ctx.receiver_id)) n->focused = false;
        return CallResult::handled_void();
    }
    if (m == "isFocused") {
        return CallResult::handled_bool(focused_view_id == ctx.receiver_id);
    }
    if (m == "isFocusable") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_bool(n ? (n->focusable || n->focusable_in_touch_mode) : false);
    }
    // ── S129 (R-NEW-426, CAP-INPUT-110): View.setTouchDelegate law ──────
    // AOSP View.setTouchDelegate(TouchDelegate): mTouchDelegate = delegate.
    // The TouchDelegateShadow ctor recorded the (bounds, delegate view) pair
    // on the TouchDelegate heap object; here they are copied onto the owning
    // ViewNode so the dispatcher's View.onTouchEvent law can consult them
    // (View.java L17060-17064: delegate consulted BEFORE the clickable
    // switch). setTouchDelegate(null) clears (AOSP law).
    if (m == "setTouchDelegate") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty()
                                                         ? ctx.class_name
                                                         : ctx.receiver_class);
        if (ctx.args.empty() ||
            ctx.args[0].kind != CallContext::Arg::Kind::OBJECT ||
            ctx.args[0].object_id == 0) {
            n->touch_delegate_view = 0;
            return CallResult::handled_void();
        }
        const uint32_t td = ctx.args[0].object_id;
        int32_t l = 0, t = 0, r = 0, b = 0;
        if (heap_) {
            heap_->get_object_int_field(td, "__bounds_l__", l);
            heap_->get_object_int_field(td, "__bounds_t__", t);
            heap_->get_object_int_field(td, "__bounds_r__", r);
            heap_->get_object_int_field(td, "__bounds_b__", b);
        }
        uint32_t delegate_view = 0;
        if (heap_) {
            uint32_t oid = 0; std::string ocls, ostr; bool is_str = false;
            heap_->get_object_ref_field(td, "__delegate_view__", oid, ocls,
                                        ostr, is_str);
            delegate_view = oid;
        }
        n->delegate_bounds_left = l;
        n->delegate_bounds_top = t;
        n->delegate_bounds_right = r;
        n->delegate_bounds_bottom = b;
        n->touch_delegate_view = delegate_view;
        return CallResult::handled_void();
    }
    // ── MG-124..129 (S98): View transformation property laws (View.java
    // setTranslationX/getTranslationX, setScaleX/getScaleX, setRotation/
    // getRotation, setPivotX/getPivotX — defaults 0/1/0 per View.java:
    // mTranslationX=0, mScaleX=1, mRotation=0, pivot = view center at
    // first draw). Property STATE + getters live here; translation ALSO
    // applies in the draw walk; scale/rotation matrix application is the
    // recorded frontier (axis-aligned software walk).
    if (m == "setTranslationX") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->translation_x = ctx.arg_as_float(0, 0.0f);
        return CallResult::handled_void();
    }
    if (m == "setTranslationY") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->translation_y = ctx.arg_as_float(0, 0.0f);
        return CallResult::handled_void();
    }
    if (m == "getTranslationX") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->translation_x : 0.0f);
    }
    if (m == "getTranslationY") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->translation_y : 0.0f);
    }
    if (m == "setScaleX") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->scale_x = ctx.arg_as_float(0, 1.0f);
        static thread_local const bool f359_set_diag =
            std::getenv("MINIANDROID_STRCTOR") != nullptr;
        if (f359_set_diag)
            std::cerr << "[F359-SET] recv=" << ctx.receiver_id
                      << " node_id=" << n->view_id << " scale_x="
                      << n->scale_x << std::endl;
        return CallResult::handled_void();
    }
    if (m == "setScaleY") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->scale_y = ctx.arg_as_float(0, 1.0f);
        return CallResult::handled_void();
    }
    if (m == "getScaleX") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->scale_x : 1.0f);
    }
    if (m == "getScaleY") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->scale_y : 1.0f);
    }
    if (m == "setRotation") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->rotation_deg = ctx.arg_as_float(0, 0.0f);
        return CallResult::handled_void();
    }
    if (m == "getRotation") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->rotation_deg : 0.0f);
    }
    // ── R-NEW-193 (CONT-122): View.getMatrix() law (AOSP View.java
    // transformMatrix): the view's transformation matrix composes
    // rotation then scale about the pivot — m0..m8 (Android Matrix
    // convention: [MSCALE_X, MSKEW_X, MTRANS_X, MSKEW_Y, MSCALE_Y,
    // MTRANS_Y, MPERSP_*]); translationX/Y are NOT part of the matrix
    // (AOSP applies them separately in draw()). The engine keeps no
    // cached mMatrix identity, so each call materializes a fresh Matrix
    // heap object (honest note: AOSP reuses mMatrix — mutation identity
    // across getMatrix() calls is a named residual). pivot defaults are
    // the view center at layout time (MG-129); without layout, center of
    // the measured bounds, else 0 (AOSP mPivotX default before layout).
    if (m == "getMatrix") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_null();
        float rot = n->rotation_deg;
        float sx = n->scale_x, sy = n->scale_y;
        float px = n->pivot_x, py = n->pivot_y;
        if (!heap_) return CallResult::handled_null();
        uint32_t mx = heap_->get_or_create("Landroid/graphics/Matrix;");
        float rad = rot * 3.14159265358979323846f / 180.0f;
        float c = cosf(rad), s = sinf(rad);
        // R·S about pivot: [c*sx, -s*sx | s*sy, c*sy]; translation column
        // positions the pivot compensation.
        float m00 = c * sx, m01 = -s * sx;
        float m10 = s * sy, m11 = c * sy;
        float m02 = px - m00 * px - m01 * py;
        float m12 = py - m10 * px - m11 * py;
        heap_->set_object_float_field(mx, "m0", m00);
        heap_->set_object_float_field(mx, "m1", m01);
        heap_->set_object_float_field(mx, "m2", m02);
        heap_->set_object_float_field(mx, "m3", m10);
        heap_->set_object_float_field(mx, "m4", m11);
        heap_->set_object_float_field(mx, "m5", m12);
        heap_->set_object_float_field(mx, "m6", 0.0f);
        heap_->set_object_float_field(mx, "m7", 0.0f);
        heap_->set_object_float_field(mx, "m8", 1.0f);
        return CallResult::handled_object(mx, "Landroid/graphics/Matrix;");
    }
    // ── CONT-99 T2 (F-NEW-411): AOSP View.getX()/getY() = mLeft +
    // mTranslationX (mTop + mTranslationY) — parent-relative left/top plus
    // the own translation. The engine stores ABSOLUTE laid-out geometry, so
    // the parent-relative left = measured_left − parent's measured_left
    // (root answers its absolute position, AOSP mLeft of the root view).
    if (m == "getX" || m == "getY") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_float(0.0f);
        int rel = 0;
        if (n->laid_out) {
            rel = (m == "getX") ? n->measured_left : n->measured_top;
            if (n->parent_id) {
                const auto* p = find_node(n->parent_id);
                if (p && p->laid_out)
                    rel -= (m == "getX") ? p->measured_left : p->measured_top;
            }
        }
        const float t = (m == "getX") ? n->translation_x : n->translation_y;
        return CallResult::handled_float((float)rel + t);
    }
    // ── CONT-101 T6 (F-NEW-419): AOSP View elevation Z-state round-trip.
    // ROOT CAUSE (c99zo ZOEL row): setElevation was a silent no-op and
    // getElevation answered 0 unconditionally — app z-state bookkeeping
    // (ViewCompat Z, CardView shadows, Compose modifiers) never stuck.
    if (m == "setElevation") {
        auto* n = get_or_create_node(ctx.receiver_id,
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->elevation = ctx.arg_as_float(0, 0.0f);
        return CallResult::handled_void();
    }
    if (m == "getElevation") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->elevation : 0.0f);
    }
    // ── F-NEW-192 (CONT-123): the Z-state family (AOSP View.java):
    // setTranslationZ/getTranslationZ are the dynamic half of Z, and
    // getZ()/setZ() are the COMPOSITION accessors — Z = elevation +
    // translationZ. ViewPropertyAnimator/Objector-animator Z drives
    // translationZ, elevation stays static. Residual (named, honest):
    // the DRAW-WALK Z-sorting (RenderNode sibling ordering by Z + outline
    // shadow rasterization) is not modeled — the axis-aligned walk keeps
    // declaration order; the state family is what apps read back.
    if (m == "setTranslationZ") {
        auto* n = get_or_create_node(ctx.receiver_id,
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->translation_z = ctx.arg_as_float(0, 0.0f);
        return CallResult::handled_void();
    }
    if (m == "getTranslationZ") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? n->translation_z : 0.0f);
    }
    if (m == "getZ") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_float(n ? (n->elevation + n->translation_z)
                                           : 0.0f);
    }
    if (m == "setZ") {
        // AOSP setZ(z): elevation stays, translationZ = z - elevation.
        auto* n = get_or_create_node(ctx.receiver_id,
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->translation_z = ctx.arg_as_float(0, 0.0f) - n->elevation;
        return CallResult::handled_void();
    }
    if (m == "setPivotX") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->pivot_x = ctx.arg_as_float(0, 0.0f);
        n->pivot_x_set = true;  // F-NEW-359 AOSP mSetPivotX
        return CallResult::handled_void();
    }
    if (m == "setPivotY") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->pivot_y = ctx.arg_as_float(0, 0.0f);
        n->pivot_y_set = true;  // F-NEW-359 AOSP mSetPivotY
        return CallResult::handled_void();
    }
    if (m == "getPivotX") {
        // F-NEW-359: AOSP lazy default — center until explicitly set.
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_float(0.0f);
        return CallResult::handled_float(n->pivot_x_set ? n->pivot_x
                                                        : n->width / 2.0f);
    }
    if (m == "getPivotY") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_float(0.0f);
        return CallResult::handled_float(n->pivot_y_set ? n->pivot_y
                                                        : n->height / 2.0f);
    }
    // ── S86 §F-NEW-170: View dimension query laws ─────────────────────────
    // AOSP View.getWidth(): "Returns the width of your view" — the LAYOUT
    // width (mRight - mLeft), set after the first layout pass;
    // getMeasuredWidth() returns the measure-pass width. Both live on the
    // ViewNode after the render stage's real measure/layout (UNIFIED_007).
    // Ground truth: dozingcat Dodge FieldView.drawField sizes EVERYTHING
    // from getWidth() — bullet positions = position.x * getWidth(), goal
    // height = field.goalHeight() * getWidth(), bounds =
    // RectF(0, 0, getWidth(), getHeight()). With no law the bridge
    // answered 0 → every drawCircle/drawRect recorded zero geometry
    // (op-trace evidence: correct colors, all-zero coords) → the game
    // surface painted white even after the surface path went live.
    // ── S86 §F-NEW-170 + R500 ROOT-VIEW-FRAME: View dimension laws ──────
    // AOSP View.java:
    //   getWidth()  = mRight - mLeft   (LAYOUT frame — set by layout/setFrame)
    //   getHeight() = mBottom - mTop
    //   getMeasuredWidth/Height() = mMeasuredWidth/Height (MEASURE pass)
    // One store: the engine layout stage AND direct layout/setFrame writes
    // both land in measured_left/top/right/bottom, so a frame-based getWidth
    // serves engine-laid-out trees (Dodge FieldView draw geometry — the
    // F-NEW-170 evidence) and programmatic direct layouts identically.
    // A measure alone (setMeasuredDimension / default onMeasure) writes
    // measured_width/height ONLY — getWidth() must keep answering 0 until
    // layout materializes the frame (S103 W1/W2 probes: pre-layout 0 is
    // the CORRECT semantic).
    if (m == "getWidth" || m == "getMeasuredWidth") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_int(0);
        if (m == "getMeasuredWidth")
            return CallResult::handled_int(n->measured_width);
        return CallResult::handled_int(n->measured_right - n->measured_left);
    }
    if (m == "getHeight" || m == "getMeasuredHeight") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_int(0);
        if (m == "getMeasuredHeight")
            return CallResult::handled_int(n->measured_height);
        return CallResult::handled_int(n->measured_bottom - n->measured_top);
    }
    // ── R-NEW-441 (S132): AOSP View.getLeft/getTop/getRight/getBottom law.
    // View.java: mLeft/mTop/mRight/mBottom are set by View.layout(l,t,r,b)
    // and read by EVERY library that makes geometry decisions from view
    // bounds (umano SlidingUpPanelLayout dimChildToDimen L680-697: a child
    // is hidden only when its clamped bounds fall entirely INSIDE the
    // panel's rect). The runtime's layout phase assigns the SAME state to
    // measured_left/top/right/bottom — answer from there. Without this
    // bridge the getters fell to the generic stub answering 0, the cover
    // test saw 0,0,0,0 as "fully covered", and the whole opencalculator
    // pad (constraintLayout2) was setVisibility(INVISIBLE) during the
    // first real-DEX SlidingUpPanelLayout onLayout wave (S132 oc_fix7
    // [VIS-TRACE] evidence).
    if (m == "getLeft" || m == "getTop" || m == "getRight" || m == "getBottom") {
        const auto* n = find_node(ctx.receiver_id);
        if (!n) return CallResult::handled_int(0);
        // ── F-NEW-762 (O1 closure): if the current frame was written by a
        // DEX View.layout()/setFrame() call (dex_layout_frame == true), the
        // stored coordinates ARE ALREADY the parent-relative AOSP frame —
        // the DEX caller passed parent-local arguments (LayoutManager
        // layoutDecoratedWithMargins with RV-local rows, ...) and AOSP
        // setFrame stores them verbatim into mLeft/mTop/mRight/mBottom.
        // Answer verbatim. Subtracting the parent's absolute origin here
        // was the O1 dual-frame seam: OrientationHelper.getDecoratedStart/
        // End read −61/−147/−294 edges and a phantom 2128 gap, and
        // fixLayoutStartGap/EndGap launched a SECOND full fill generation
        // every onLayoutChildren pass (investigations/
        // O1-double-fill-root-cause-RESOLVED.md). The F-NEW-409 correction
        // below stays for engine-assigned absolute frames.
        if (n->dex_layout_frame) {
            static const bool f762_diag =
                std::getenv("MINIANDROID_F762_DIAG") != nullptr;
            if (f762_diag) {
                static thread_local uint64_t f762_n = 0;
                if (f762_n < 32) {
                    f762_n++;
                    std::cerr << "[F762-FRAME] " << m << " view="
                              << ctx.receiver_id << " " << n->class_desc
                              << " verbatim=(" << n->measured_left << ','
                              << n->measured_top << ',' << n->measured_right
                              << ',' << n->measured_bottom << ") caller="
                              << ctx.caller << std::endl;
                }
            }
            if (m == "getLeft")   return CallResult::handled_int(n->measured_left);
            if (m == "getTop")    return CallResult::handled_int(n->measured_top);
            if (m == "getRight")  return CallResult::handled_int(n->measured_right);
            return CallResult::handled_int(n->measured_bottom);
        }
        // CONT-99 T2 (F-NEW-409): AOSP View.getLeft/getTop/getRight/
        // getBottom are PARENT-RELATIVE (View.java: "Left position of this
        // view relative to its parent"). The engine stores ABSOLUTE
        // laid-out geometry, so the parent-relative answer = measured −
        // parent's measured (root answers its absolute window position —
        // AOSP mLeft of the root view). R-NEW-441 keeps its identity fix
        // (the getters answer the REAL layout phase state, not the generic
        // 0 stub); the frame is corrected to the AOSP parent-relative law.
        // Guard: an un-materialized parent (appcompat wrapper chain with
        // sentinel geometry) contributes nothing — the answer stays the
        // raw laid-out state those wrappers rely on (F-NEW-373 lever).
        int px = 0, py = 0;
        if (n->parent_id) {
            const auto* p = find_node(n->parent_id);
            if (p && p->laid_out) {
                px = p->measured_left;
                py = p->measured_top;
            }
        }
        if (m == "getLeft")   return CallResult::handled_int(n->measured_left - px);
        if (m == "getTop")    return CallResult::handled_int(n->measured_top - py);
        if (m == "getRight")  return CallResult::handled_int(n->measured_right - px);
        return CallResult::handled_int(n->measured_bottom - py);
    }
    // ── S83-GFX-BASE §19: ImageView.setScaleType law ─────────────────────
    // AOSP ImageView.setScaleType(ScaleType) stores the enum; the ordinal
    // drives scale_image_rect at draw (see ViewNode::scale_type).
    if (m == "setScaleType") {
        auto* n = get_or_create_node(ctx.receiver_id,
                                     ctx.receiver_class.empty()
                                         ? ctx.class_name : ctx.receiver_class);
        int32_t ord = 3;
        if (ctx.args.size() >= 1 &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT && heap_) {
            int32_t o = 0;
            if (heap_->get_object_int_field(ctx.args[0].object_id, "ordinal", o))
                ord = o;
        } else if (ctx.args.size() >= 1) {
            ord = ctx.arg_as_int(0, 3);
        }
        n->scale_type = (ord >= 0 && ord <= 7) ? (int)ord : 3;
        return CallResult::handled_void();
    }
    if (m == "getScaleType") {
        const auto* n = find_node(ctx.receiver_id);
        const int32_t ord = n ? n->scale_type : 3;
        if (heap_) {
            // ── CONT-99 T3 (F-NEW-415): AOSP enum-constant identity law
            // (ImageView.ScaleType — JVMS enum semantics): constants are
            // SINGLETONS PER CONSTANT — one shared object per ordinal,
            // each carrying its ordinal AND its declared name (the
            // Enum.toString()/name() law, F-NEW-413). The old mint was a
            // per-CLASS singleton (get_or_create) whose ordinal was
            // overwritten by every getter call — two views with different
            // scale types compared EQUAL, a view's scale type changed
            // under every other view's feet, and every toString printed
            // the identity form ("...ScaleType;@31"). Per-ordinal cache +
            // name table; ordinal order = the AOSP ScaleType enum order
            // (ImageView.java: MATRIX, FIT_XY, FIT_START, FIT_CENTER,
            // FIT_END, CENTER, CENTER_CROP, CENTER_INSIDE).
            static const char* k_st_names[] = {
                "MATRIX", "FIT_XY", "FIT_START", "FIT_CENTER",
                "FIT_END", "CENTER", "CENTER_CROP", "CENTER_INSIDE"};
            static std::map<int32_t, uint32_t> st_cache;
            uint32_t obj = 0;
            auto it = st_cache.find(ord);
            if (it != st_cache.end() && heap_->has_object(it->second)) {
                obj = it->second;
            } else {
                obj = heap_->allocate(
                    "Landroid/widget/ImageView$ScaleType;");
                heap_->set_object_int_field(obj, "ordinal", ord);
                heap_->set_string_field(
                    obj, "enum_name",
                    (ord >= 0 && ord < 8) ? k_st_names[ord] : "FIT_CENTER");
                st_cache[ord] = obj;
            }
            return CallResult::handled_object(
                obj, "Landroid/widget/ImageView$ScaleType;");
        }
        return CallResult::handled_null();
    }
    // ── S55 F-082: ViewAnimator displayed-child laws (AOSP
    // ViewAnimator.java, verified against the framework source family:
    // setDisplayedChild → clamp mWhichChild into [0, count-1] →
    // showOnly(mWhichChild): child i becomes VISIBLE iff i == whichChild,
    // every other child GONE → requestLayout() + invalidate(). This is
    // the mutation half of the G10 FIX-G10-002b inflate law (children
    // ≥1 start GONE = showOnly(0)); without it every
    // ViewSwitcher/ViewFlipper/ViewAnimator state machine is a silent
    // no-op (REC-MISS) and apps like billthefarmer Notes can never swap
    // their editor/FAB faces (edit↔accept). Generic: applies to ANY
    // ViewAnimator-family receiver via the view shadow.
    if (m == "setDisplayedChild") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        int32_t which = ctx.arg_as_int(0, 0);
        // AOSP clamp (ViewAnimator.java setDisplayedChild): whichChild >=
        // count → count-1; whichChild < 0 → 0. count=0 gives count-1 = -1
        // then the <0 clamp lands on 0 — the exact AOSP formula covers the
        // childless case without a special branch.
        int32_t count = static_cast<int32_t>(n->children.size());
        if (which >= count) which = count - 1;
        if (which < 0) which = 0;
        n->displayed_child = which;
        // showOnly(which) law — the exact visibility walk.
        for (size_t i = 0; i < n->children.size(); i++) {
            if (auto* cn = find_node(n->children[i]))
                cn->visibility = (static_cast<int32_t>(i) == which) ? 0 : 8;
        }
        // requestLayout() + invalidate() (ViewAnimator.showOnly tail):
        // flag the dirty chain so the next frame re-measures the newly
        // visible child (the measure pass skips GONE nodes, so the child
        // that just became visible has stale/zero geometry until now).
        layout_dirty = true;  // ViewShadow requestLayout flag (R-NEW-302 law)
        return CallResult::handled_void();
    }
    if (m == "getDisplayedChild") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_int(n ? n->displayed_child : 0);
    }
    // AOSP ViewAnimator.showNext/showPrevious: setDisplayedChild(
    // mWhichChild ± 1) — the clamp inside setDisplayedChild pins the
    // ends (no wraparound in AOSP).
    if (m == "showNext") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // Dispatch-equivalent of setDisplayedChild(displayed_child + 1)
        // with the EXACT AOSP clamp (see setDisplayedChild above).
        int32_t which = n->displayed_child + 1;
        int32_t count = static_cast<int32_t>(n->children.size());
        if (which >= count) which = count - 1;
        if (which < 0) which = 0;
        n->displayed_child = which;
        for (size_t i = 0; i < n->children.size(); i++) {
            if (auto* cn = find_node(n->children[i]))
                cn->visibility = (static_cast<int32_t>(i) == which) ? 0 : 8;
        }
        layout_dirty = true;  // ViewShadow requestLayout flag (R-NEW-302 law)
        return CallResult::handled_void();
    }
    if (m == "showPrevious") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        int32_t which = n->displayed_child - 1;
        int32_t count = static_cast<int32_t>(n->children.size());
        if (which >= count) which = count - 1;
        if (which < 0) which = 0;
        n->displayed_child = which;
        for (size_t i = 0; i < n->children.size(); i++) {
            if (auto* cn = find_node(n->children[i]))
                cn->visibility = (static_cast<int32_t>(i) == which) ? 0 : 8;
        }
        layout_dirty = true;  // ViewShadow requestLayout flag (R-NEW-302 law)
        return CallResult::handled_void();
    }
    if (m == "setEnabled") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->enabled = ctx.arg_as_bool(0, true);
        return CallResult::handled_void();
    }
    // ── W20-K (S237-WS9): AOSP View state-flag family (View.java setFlags
    // law @android-14: PFLAG_SELECTED/ACTIVATED/PRESSED/LONG_CLICKABLE/
    // HOVERED) — the whole family previously fell through to not_handled()
    // (REC-MISS silent no-op). Corpus DEX call-site demand: openlauncher 17,
    // stopwatch 3, tictactoe 2, opensudoku 2, dooz/a2048 1 each. The
    // state-list background re-picks EVERY frame, so the flag change reaches
    // rendering without an extra dirty pass.
    if (m == "setSelected") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->selected = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "isSelected") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->selected);
    }
    if (m == "setPressed") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->pressed = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "isPressed") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->pressed);
    }
    if (m == "setActivated") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->activated = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "isActivated") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->activated);
    }
    if (m == "setHovered") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->hovered = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "isHovered") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->hovered);
    }
    // ── Issue #757 small-API gap family (wave-2/3 nitty sweep): nine
    // setters that previously fell through to the stub tail (REC-MISS
    // silent no-op — the S186I-STUB failure mode). Corpus demand: login
    // forms (setError), strikethrough/underline price text (setPaintFlags),
    // uppercase button labels (setAllCaps), IME action hints
    // (setImeOptions), themed hint/link colors, programmatic alignment,
    // state-restore gating (setSaveEnabled), overflow layouts
    // (setClipChildren). AOSP View.performClick is the engine-layer arm
    // (dalvik_engine.cpp — the listener invoke needs the DEX dispatch).
    if (m == "setAllCaps") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->all_caps = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "setError") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            ctx.args[0].object_id == 0) {
            // AOSP: setError(null) clears the error affordance.
            n->error_text.clear();
            n->error_set = false;
        } else {
            n->error_text = ctx.arg_as_string(0);
            n->error_set = !n->error_text.empty();
        }
        return CallResult::handled_void();
    }
    if (m == "getError") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_string(n->error_text);
    }
    if (m == "setPaintFlags") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // #705 arm-side law: NO kind guard — arg_as_int coerces
        // BOOL/LONG/FLOAT/DOUBLE per the DEX value-bag widening rules.
        if (!ctx.args.empty()) {
            // Paint.flags: STRIKE_THRU_TEXT_FLAG=0x10, UNDERLINE_TEXT_FLAG=0x8
            // (the draw-time law applies them per glyph run in
            // ViewRenderer::draw_text_into).
            n->paint_flags = ctx.arg_as_int(0, 0);
        }
        return CallResult::handled_void();
    }
    if (m == "getPaintFlags") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_int(n->paint_flags);
    }
    if (m == "setHintTextColor") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty())
            n->hint_text_color = (uint32_t)ctx.arg_as_int(0, 0);
        return CallResult::handled_void();
    }
    if (m == "setLinkTextColor") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty())
            n->link_text_color = (uint32_t)ctx.arg_as_int(0, 0);
        return CallResult::handled_void();
    }
    if (m == "setImeOptions") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty())
            n->ime_options = ctx.arg_as_int(0, 0);
        return CallResult::handled_void();
    }
    if (m == "getImeOptions") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_int(n->ime_options);
    }
    if (m == "setTextAlignment") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty())
            n->text_alignment = ctx.arg_as_int(0, -1);
        return CallResult::handled_void();
    }
    if (m == "getTextAlignment") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_int(n->text_alignment);
    }
    if (m == "setSaveEnabled") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->save_enabled = ctx.arg_as_bool(0, true);
        return CallResult::handled_void();
    }
    if (m == "getSaveEnabled") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->save_enabled);
    }
    if (m == "setClipChildren") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->clip_children = ctx.arg_as_bool(0, true);
        // F-NEW-777 (#757, M32): the EXPLICIT-INTENT sticky bit — the walk's
        // clipChildren chain law activates only for explicitly-set flags.
        n->clip_children_set = true;
        return CallResult::handled_void();
    }
    if (m == "getClipChildren") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->clip_children);
    }
    if (m == "setLongClickable") {
        // AOSP: setLongClickable(true) is implicit when an
        // OnLongClickListener is attached; the stored listener wins.
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        bool v = ctx.arg_as_bool(0, false);
        n->long_clickable = v || n->long_click_listener_id != 0;
        return CallResult::handled_void();
    }
    if (m == "isLongClickable") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        return CallResult::handled_bool(n->long_clickable);
    }
    // ── M3 FINDING-011: AOSP View tag law (View.java mTag + mKeyedTags) ──
    // setTag(Object) → mTag; setTag(int key, Object) → mKeyedTags (SparseArray).
    // getTag() / getTag(int): absent value → null (AOSP returns null, never
    // throws). Tag values keep heap object identity: androidx retrieves the
    // owner and invokes methods on it, so OBJECT-kind tags round-trip the
    // object_id + runtime class verbatim.
    if (m == "setTag") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        ViewNode::TagValue tv;
        if (!ctx.args.empty()) {
            const auto& a = ctx.args[ctx.args.size() - 1];  // LAST arg = the tag
            switch (a.kind) {
                case CallContext::Arg::Kind::OBJECT:
                    tv.kind = ViewNode::TagValue::OBJECT;
                    tv.object_id = a.object_id;
                    tv.object_class = a.object_class;
                    break;
                case CallContext::Arg::Kind::STRING:
                    tv.kind = ViewNode::TagValue::STRING;
                    tv.string_val = a.string_val;
                    break;
                case CallContext::Arg::Kind::INT:
                    tv.kind = ViewNode::TagValue::INT;
                    tv.int_val = a.int_val;
                    break;
                default:
                    break;  // NULL_REF / numeric tag → NONE (AOSP stores null)
            }
        }
        if (ctx.args.size() >= 2) {
            // AOSP signature disambiguation: setTag(int key, Object tag).
            // (setTag(Object) has exactly 1 arg.)
            n->keyed_tags[ctx.arg_as_int(0)] = tv;
        } else {
            n->default_tag = tv;
        }
        if (std::getenv("MINIANDROID_TAG_TRACE")) {
            std::cerr << "[TAG-TRACE] setTag view=" << ctx.receiver_id
                      << " class=" << (ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class)
                      << " argc=" << ctx.args.size()
                      << " key=" << (ctx.args.size() >= 2 ? ctx.arg_as_int(0) : -1)
                      << " kind=" << (int)tv.kind
                      << " obj=" << tv.object_id
                      << std::endl;
        }
        return CallResult::handled_void();
    }
    // ── R-NEW-339: View.getAutofillId law ──────────────────────────────
    // AOSP (View.java, API 26+): every View carries a non-null AutofillId
    // once constructed (assigned in the View ctor; stable per view).
    // Compose's AndroidComposeView autofill wiring does
    //   checkNotNull(view.autofillId) (R8: Lob;.b → View.getAutofillId)
    // while building its AutofillManager holder (Lwd; wrapper field a) —
    // null here surfaced as ISE "Required value was null." in
    // Lt4;.<init> and killed the dooz first composition.
    // Law: lazily create ONE AutofillId heap object per view, memoized on
    // the view node ("autofill_id" field) — same object on every call.
    if (m == "getAutofillId") {
        if (!heap_) return CallResult::handled_null();
        const auto* n = find_node(ctx.receiver_id);
        if (n && n->autofill_id_obj != 0 &&
            heap_->has_object(n->autofill_id_obj)) {
            return CallResult::handled_object(n->autofill_id_obj,
                                              "Landroid/view/autofill/AutofillId;");
        }
        uint32_t aid = heap_->allocate("Landroid/view/autofill/AutofillId;");
        if (aid != 0) {
            // identity field: the id knows its owner view (deterministic,
            // no randomness — mirrors AOSP ViewID = userId:sequence)
            heap_->set_object_int_field(
                aid, "view_id", static_cast<int32_t>(ctx.receiver_id));
            // memoize on the mutable node lookup (the const* above is for
            // the fast hit path only)
            if (ViewShadow::ViewNode* mn = find_node(ctx.receiver_id))
                mn->autofill_id_obj = aid;
        }
        return CallResult::handled_object(
            aid, "Landroid/view/autofill/AutofillId;");
    }
    if (m == "getTag") {
        const auto* n = find_node(ctx.receiver_id);
        const ViewNode::TagValue* tv = nullptr;
        if (n) {
            if (ctx.args.size() >= 1) {
                auto it = n->keyed_tags.find(ctx.arg_as_int(0));
                if (it != n->keyed_tags.end()) tv = &it->second;
            } else {
                tv = &n->default_tag;
            }
        }
        if (std::getenv("MINIANDROID_TAG_TRACE")) {
            std::cerr << "[TAG-TRACE] getTag view=" << ctx.receiver_id
                      << " class=" << (ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class)
                      << " argc=" << ctx.args.size()
                      << " key=" << (ctx.args.size() >= 1 ? ctx.arg_as_int(0) : -1)
                      << " hit=" << (tv && tv->kind != ViewNode::TagValue::NONE ? 1 : 0)
                      << " parent=" << (n ? n->parent_id : 0)
                      << std::endl;
        }
        if (!n) return CallResult::handled_null();
        if (!tv || tv->kind == ViewNode::TagValue::NONE) {
            // ── F-062: compose saveable-id anchor law ───────────────────
            // androidx saved-state migration (compose ui 1.7) walks the
            // ancestor chain reading R.id.compose_view_saveable_id_tag and
            // force-unwraps each `parent as View` — on a real device the
            // walk terminates at the window root because an ancestor
            // carries the String anchor; a dead-end root (parent == null)
            // NPEs the migration mid-composition (dooz live evidence:
            // walk 477→102→8→101 → decor has no anchor → `parent as View`
            // NPE at the root hop → composition aborted before the first
            // frame). AOSP-equivalent behavior: the window-root decor
            // carries a stable String anchor under the saveable-id key.
            // The KEY is captured name-based from the app's own DEX
            // (execute_sget* → record_compose_saveable_id_key) — no
            // hardcoded resource id, no package name, deterministic value
            // (3-run law): "compose_view".
            if (n->parent_id == 0 && !ctx.args.empty() &&
                compose_saveable_id_key() != 0 &&
                ctx.arg_as_int(0) == compose_saveable_id_key()) {
                if (std::getenv("MINIANDROID_TAG_TRACE")) {
                    std::cerr << "[TAG-TRACE] F062 anchor hit view="
                              << ctx.receiver_id << " key="
                              << ctx.arg_as_int(0) << " -> \"compose_view\""
                              << std::endl;
                }
                return CallResult::handled_string("compose_view");
            }
            return CallResult::handled_null();
        }
        if (tv->kind == ViewNode::TagValue::OBJECT)
            return CallResult::handled_object(tv->object_id,
                                              tv->object_class.empty()
                                                  ? "Ljava/lang/Object;"
                                                  : tv->object_class);
        if (tv->kind == ViewNode::TagValue::STRING)
            return CallResult::handled_string(tv->string_val);
        return CallResult::handled_int(tv->int_val);
    }
    if (m == "isEnabled") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_bool(n ? n->enabled : true);
    }
    if (m == "setClickable") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->clickable = ctx.arg_as_bool(0, false);
        return CallResult::handled_void();
    }
    if (m == "isClickable") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_bool(n ? n->clickable : false);
    }
    if (m == "setImageResource") {
        // EXP-067: ImageView.setImageResource(int resid)
        // Store the resource ID so the renderer can look up the drawable path.
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->image_resource_id = ctx.arg_as_int(0, 0);
        std::cerr << "[EXP067-SETIMAGE] view_id=" << ctx.receiver_id
                  << " resid=0x" << std::hex << n->image_resource_id << std::dec
                  << std::endl;
        // S16-F GATE 3: CONSUMER_ASSIGNED — the view node really receives
        // the resource id (the draw pass resolves + paints it later;
        // DRAW_REACHED/FRAME_PRESENTED close the chain at render time).
        if (n->image_resource_id != 0) {
            char rb[32];
            std::snprintf(rb, sizeof rb, "0x%x", (uint32_t)n->image_resource_id);
            miniandroid::diagnostics::ResourceTrace::instance().stage(
                0, "CONSUMER_ASSIGNED",
                "ImageView.setImageResource node=" +
                    std::to_string(ctx.receiver_id) + " " +
                    (ctx.receiver_class.empty() ? ctx.class_name
                                                : ctx.receiver_class),
                true, rb);
        }
        return CallResult::handled_void();
    }
    // EXP-071: View.getContext() → returns the Context (Activity) that created this View.
    // This is needed by BaseFragment.getParentActivity() which does:
    //   getView().getContext() instanceof Activity
    // We store the context_object_id when the View constructor is called with a Context arg.
    if (m == "getContext") {
        auto* n = find_node(ctx.receiver_id);  // mutable: V6 fallback counter lives on the node
        // ── CONT-366 ROOT-C (receiver-identity law) ─────────────────────
        // AOSP View.getContext() is a VIEW contract. A receiver with no
        // ViewNode is NOT a view — it is some other Context consumer
        // (ContentProvider subclass during provider install, etc.) whose
        // getContext law belongs to its own layer (ContentProvider.attachInfo
        // → mContext per AOSP). Claiming the call here and answering
        // handled_null() converted every provider's getContext() into a
        // FALSE NULL during the provider-install window (no activity exists
        // yet → the S99 activity fallback missed → handled_null) — the
        // suntimes CalculatorProvider.onCreate "encountered null context"
        // ISE. A shadow must never answer for a receiver that is not its
        // own: pass through so the receiver's own law serves it.
        if (!n) {
            return CallResult::not_handled();
        }
        if (std::getenv("MINIANDROID_CTX_DIAG")) {
            std::cerr << "[CTX-GET] recv=obj#" << ctx.receiver_id
                      << " cls=" << ctx.receiver_class
                      << " node=" << (n ? "YES" : "NO")
                      << " ctx_id=" << (n ? n->context_object_id : 0)
                      << " caller_thread_ok" << std::endl;
        }
        // ── ADDITIONAL-AUDIT P0-4 (context runtime-identity law) ───────
        // AOSP View.getContext() returns the ACTUAL Context object the view
        // was constructed with — usually the Activity (a ContextThemeWrapper
        // subclass). App code does getContext() instanceof Activity and
        // check-cast Activity (BaseFragment.getParentActivity family). The
        // old bridge answered the correct OBJECT ID labeled with the generic
        // "Landroid/content/Context;" descriptor — the instanceof/check-cast
        // compared against the WRONG class and failed even though the heap
        // object WAS the activity. Resolve the heap object's real class;
        // identity laws stay aligned with ActivityShadow/Application.
        auto context_descriptor = [&](uint32_t ctx_oid,
                                      const std::string& fallback)
            -> std::string {
            if (heap_ && ctx_oid != 0) {
                std::string heap_cls;
                if (heap_->get_object_class(ctx_oid, heap_cls) &&
                    !heap_cls.empty()) {
                    return heap_cls;
                }
            }
            return fallback;
        };
        if (n && n->context_object_id != 0) {
            return CallResult::handled_object(
                n->context_object_id,
                context_descriptor(n->context_object_id,
                                   "Landroid/content/Context;"));
        }
        // S99 NEVER-NULL FALLBACK (babydots ToolbarWidgetWrapper.<init> →
        // TintTypedArray.obtainStyledAttributes(null,…) NPE evidence):
        // View.getContext() is NEVER null for a constructed view (AOSP
        // View.java). When the <init> capture missed (framework subclass
        // ctor chains dispatched before the capture law — Toolbar,
        // ViewStubCompat, …), answer the ACTIVITY context instead of
        // violating the never-null contract: the runtime models a single
        // activity context authority, and every framework widget captured
        // its context from that authority at attach time on ART.
        if (registry_) {
            if (auto* act = registry_->find_as<ActivityShadow>()) {
                uint32_t act_ctx = act->current_activity_id();
                if (act_ctx != 0) {
                    // ── SECONDARY CAMPAIGN V6 (observable-identity law) ──
                    // A missing constructor-captured Context is a REAL
                    // identity event and must be OBSERVABLE: the fallback
                    // to the activity context is recorded with a bounded
                    // counter — never a silent conversion of missing
                    // identity into an unrelated context object.
                    if (n->fallback_ctx_events < 255) n->fallback_ctx_events++;
                    std::cerr << "[V6-CTX-FALLBACK] view=obj#" << ctx.receiver_id
                              << " cls=" << ctx.receiver_class
                              << " ctor-context MISSING — falling back to"
                              << " activity context obj#" << act_ctx
                              << " (events=" << (int)n->fallback_ctx_events << ")"
                              << std::endl;
                    return CallResult::handled_object(
                        act_ctx,
                        context_descriptor(act_ctx,
                                           "Landroid/content/Context;"));
                }
            }
        }
        // Fall back to returning null — no context stored
        return CallResult::handled_null();
    }
    // EXP-071: View constructor — capture Context argument.
    // When a View subclass <init>(Context, ...) is called, the first arg is the Context
    // (usually the Activity). We store it so getContext() can return it later.
    // EXP-071 NOTE (F-031 merge): the View.<init> Context capture now lives
    // in the FIRST <init> handler above (this dispatch returns there for
    // every <init>; the old duplicate block here was unreachable dead code).
    if (false && m == "<init>" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
        if (std::getenv("MINIANDROID_CTX_DIAG")) {
            std::cerr << "[CTX-CAP] recv=obj#" << ctx.receiver_id
                      << " cls=" << (ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class)
                      << " ctx_arg=obj#" << ctx.args[0].object_id
                      << " (" << ctx.args[0].object_class << ")" << std::endl;
        }
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // Check if the first arg looks like a Context/Activity (it usually is)
        uint32_t ctx_id = ctx.args[0].object_id;
        if (ctx_id != 0 && ctx_id != ctx.receiver_id) {
            n->context_object_id = ctx_id;
        }
    }
    if (m == "setImageDrawable" || m == "setImageBitmap" ||
        m == "setImageIcon" || m == "setImageURI") {
        // ── ADDITIONAL-AUDIT P1-2 (one canonical image-state law) ───────
        // AOSP ImageView.java: EVERY image setter resolves the argument
        // into the internal drawee state, then requestLayout()+invalidate().
        // The old handler was a silent handled_void — programmatic images
        // (bitmaps decoded at runtime, URIs, icons) never reached the real
        // pipeline. Each setter now routes into the SAME canonical state
        // the renderer already consumes (src_drawable_path /
        // image_resource_id / stored-bitmap provenance) or records an
        // EXPLICIT BLOCKED event with evidence — never a silent drop.
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // AOSP: a new image assignment REPLACES the previous one.
        n->image_resource_id = 0;
        n->src_drawable_path.clear();
        n->image_drawable_path.clear();
        n->image_bitmap_object = 0;
        n->image_drawable_object = 0;
        bool reached_pipeline = false;
        std::string evidence;
        auto route_bitmap_object = [&](uint32_t bmp_oid) {
            n->image_bitmap_object = bmp_oid;
            const auto* sb = BitmapStore::instance().get(bmp_oid);
            if (sb && sb->has_pixels && !sb->source_desc.empty() &&
                sb->source_desc.find('/') != std::string::npos) {
                // decodeResource provenance IS the APK entry path → the
                // real path-decode pipeline draws these pixels.
                n->src_drawable_path = sb->source_desc;
                reached_pipeline = true;
                evidence = "bitmap provenance path: " + sb->source_desc;
                return;
            }
            if (sb && sb->has_pixels) {
                // S27-W1 (#633/#634): vector-decoded bitmaps ARE the pixels —
                // rasterized from the parsed vector XML at the C9-3 site —
                // and the renderer paints them through the SAME
                // direct-BitmapStore image law as every other stored bitmap.
                // No provenance re-decode (the vector XML is not a raster).
                if (sb->source_desc.rfind("vector-decode:", 0) == 0) {
                    reached_pipeline = true;
                    evidence = "S27-W1 vector-decoded pixels (" +
                               sb->source_desc +
                               ") → direct BitmapStore draw";
                    return;
                }
                evidence = "stored bitmap pixels without APK-path provenance "
                           "(source_desc=" + sb->source_desc +
                           ") — direct-pixel draw is a recorded frontier";
                return;
            }
            evidence = "bitmap heap object has no BitmapStore pixels";
        };
        if (m == "setImageBitmap") {
            const uint32_t bmp_oid =
                ctx.args.size() >= 1 && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT
                    ? ctx.args[0].object_id : 0;
            if (bmp_oid == 0) {
                // AOSP: setImageBitmap(null) clears the content — an honest
                // empty image IS the pipeline state.
                reached_pipeline = true;
                evidence = "null bitmap clears content";
            } else {
                route_bitmap_object(bmp_oid);
            }
        } else if (m == "setImageDrawable") {
            const uint32_t d_oid =
                ctx.args.size() >= 1 && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT
                    ? ctx.args[0].object_id : 0;
            if (d_oid == 0) {
                reached_pipeline = true;
                evidence = "null drawable clears content";
            } else {
                n->image_drawable_object = d_oid;
                // BitmapDrawable-family: probe the wrapper's bitmap field
                // (R-NEW-360 field-name scan — no class-name special cases).
                uint32_t inner = 0;
                for (const char* fn : {"bitmap", "mBitmap", "bitmapState",
                                       "mBitmapState", "drawable", "mDrawable"}) {
                    uint32_t v = 0;
                    if (heap_ && heap_->get_object_ref_field(d_oid, fn, v) &&
                        v != 0) {
                        inner = v;
                        break;
                    }
                }
                if (inner != 0) {
                    route_bitmap_object(inner);
                } else {
                    evidence = "drawable object without a probeable bitmap "
                               "field (wrapper class " +
                               [&]{ std::string c; return heap_ && heap_->get_object_class(d_oid, c) ? c : std::string("?"); }() +
                               ")";
                }
            }
        } else if (m == "setImageIcon") {
            const uint32_t i_oid =
                ctx.args.size() >= 1 && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT
                    ? ctx.args[0].object_id : 0;
            if (i_oid == 0) {
                reached_pipeline = true;
                evidence = "null icon clears content";
            } else {
                // Icon.TYPE_RESOURCE carries the resource id in a numeric
                // field (Icon.java mResId/mResInt1 family).
                for (const char* fn : {"resid", "mResId", "mRes", "resInt1",
                                       "mResInt1"}) {
                    int32_t v = 0;
                    if (heap_ && heap_->get_object_int_field(i_oid, fn, v) &&
                        v != 0) {
                        n->image_resource_id = v;
                        reached_pipeline = true;
                        evidence = "icon resource id captured";
                        break;
                    }
                }
                if (!reached_pipeline)
                    evidence = "icon object without a probeable resource id";
            }
        } else { // setImageURI
            const std::string uri = ctx.arg_as_string(0);
            n->image_uri = uri;
            if (uri.empty()) {
                reached_pipeline = true;
                evidence = "null uri clears content";
            } else if (uri.rfind("file:///android_asset/", 0) == 0) {
                n->src_drawable_path = uri.substr(strlen("file:///android_asset/"));
                reached_pipeline = true;
                evidence = "asset uri → " + n->src_drawable_path;
            } else if (uri.rfind("res/", 0) == 0 || uri.rfind("assets/", 0) == 0) {
                n->src_drawable_path = uri;
                reached_pipeline = true;
                evidence = "apk path uri";
            } else {
                evidence = "unsupported uri scheme (content:/http: family) "
                           "— recorded frontier";
            }
        }
        // AOSP: every assignment (and clear) requestLayout()+invalidate().
        layout_dirty = true;
        if (reached_pipeline) {
            std::cerr << "[P1-2-IMAGE] " << m << " view=" << ctx.receiver_id
                      << " → real pipeline (" << evidence << ")" << std::endl;
        } else {
            if (n->image_blocked_events < 255) n->image_blocked_events++;
            std::cerr << "[P1-2-IMAGE-BLOCKED] " << m << " view="
                      << ctx.receiver_id << " : " << evidence << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "setBackgroundResource") {
        // S82-GFX F-NEW-158: the resid is now captured engine-side
        // (dalvik_engine post-dispatch hook → ViewShadow::set_bg_resource)
        // into ViewNode.bg_resource_id. The previous handler REUSED
        // image_resource_id, which (a) clobbered an ImageView's src resid
        // set earlier and (b) was never consulted by the background paint
        // path for non-image views — every programmatic XML-drawable or
        // bitmap background was silently dropped (fixture l4 evidence).
        return CallResult::handled_void();
    }
    if (m == "setText") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // F-NEW-887 (S44 re-derivation, #599): setText REPLACE semantics —
        // every plain (string/int) setText clears the styled-span records;
        // a STYLED Spanned arg (Html.fromHtml's answer / an SSB after
        // setSpan) captures its text AND its __span_records__ records onto
        // the ViewNode for the draw path (the records' byte ranges index
        // the extracted text itself).
        n->styled_spans.clear();
        // EXP-091: Log ALL setText calls for diagnostics
        std::string text_val = ctx.arg_as_string(0);
        std::cerr << "[EXP091-SETTEXT] view_id=" << ctx.receiver_id
                  << " class=" << (ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class)
                  << " arg_kind=" << static_cast<int>(ctx.args.empty() ? CallContext::Arg::Kind::NULL_REF : ctx.args[0].kind)
                  << " text=\"" << text_val << "\""
                  << std::endl;
        // EXP-074: When setText(int resourceId) is called, capture the resource ID.
        // The Python renderer will resolve it via the ARSC string table.
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            n->text_resource_id = ctx.args[0].int_val;
            // CONT-97 T3 (F-NEW-399): AOSP TextView.setText(@StringRes int)
            // REPLACES the displayed text with the resolved string now
            // (Resources.getString law — also the getText() contract: the
            // framework caches the resolved value, not the id). Resolution
            // goes through the SAME canonical ARSC single-resolution path
            // the engine's Context.getString law uses (F-136/M3-007 — no
            // second table, no name-map shortcut). The "[resid:0x...]"
            // placeholder remains ONLY when the table cannot answer AND no
            // prior text exists (honest unknown — no invented content,
            // same posture as F-104's "[obj:N]" removal).
            // PRE evidence (fixtures/cont97_res_probe, apk 85079c82b203ee9c
            // at 79d93a6ada630e73 lineage): direct=[resid:0x2130771969],
            // string-then-res=STRING-FIRST (the resid setText silently
            // failed to overwrite) -> verdict=FAIL both rows.
            std::string res1_resolved;
            {
                auto& rt = resources::ResourceRuntime::instance();
                if (rt.loaded()) {
                    if (auto s = rt.arsc().resolve_string(
                            (uint32_t)ctx.args[0].int_val))
                        res1_resolved = *s;
                }
            }
            if (!res1_resolved.empty()) {
                n->text = res1_resolved;
            } else if (n->text.empty()) {
                n->text = "[resid:0x" + std::to_string(ctx.args[0].int_val) + "]";
            }
        } else if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            // F-NEW-887: does this arg carry styled-span records? (the
            // capture is tried BEFORE the text extraction branches — a
            // styled Spanned carries both its text and the records.)
            if (heap_ && ctx.args[0].object_id != 0 &&
                heap_->has_object(ctx.args[0].object_id)) {
                std::string wire;
                if (heap_->get_object_string_field(ctx.args[0].object_id,
                                                   "__span_records__",
                                                   wire) &&
                    !wire.empty()) {
                    std::vector<text::StyledSpan> recs;
                    if (text::parse_span_records(wire, &recs) &&
                        !recs.empty()) {
                        n->styled_spans = std::move(recs);
                        std::cerr << "[F-NEW-887] setText captured "
                                  << n->styled_spans.size()
                                  << " styled span(s) onto view#"
                                  << ctx.receiver_id << std::endl;
                    }
                }
            }
            // EXP-091: For OBJECT_REF args, try string_val first (may be populated
            // by dalvik_value_to_arg), then try resolving from the heap.
            if (!ctx.args[0].string_val.empty()) {
                n->text = ctx.args[0].string_val;
            } else if (heap_ && ctx.args[0].object_id != 0 &&
                       heap_->has_object(ctx.args[0].object_id)) {
                // F-104 (S58): CharSequence args are REAL heap objects whose
                // characters live in fields — StringBuilder accumulates into
                // "sb_value" (EXP-094 law). The old placeholder ("[obj:N]")
                // broke the Notes read face: the ReadTask's StringBuilder
                // text never reached the EditText model and the markdown
                // pipeline rendered an empty body.
                std::string extracted;
                for (const char* fn : {"sb_value", "value", "message", "text"}) {
                    std::string fv;
                    if (heap_->get_object_string_field(ctx.args[0].object_id,
                                                       fn, fv) &&
                        !fv.empty()) {
                        extracted = fv;
                        break;
                    }
                }
                n->text = extracted;
            } else {
                // Try to resolve the string from the heap
                // The object_id may point to a String created by LocaleController.getString()
                // For now, set a placeholder so the renderer knows there's text
                n->text = "[obj:" + std::to_string(ctx.args[0].object_id) + "]";
            }
        } else {
            n->text = ctx.arg_as_string(0);
        }
        return CallResult::handled_void();
    }
    // M3 FIX-M3-005b (§8/§15): TextView.setTextColor(int) — AOSP sets the
    // text color state on the view; the renderer must pick it up on the next
    // frame (timer-driven clocks recolor the active player every tick).
    // Previously this call fell through the shadow (no handler) into the
    // legacy substring stub and was discarded.
    if (m == "setTextColor") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            const uint32_t c = (uint32_t)ctx.args[0].int_val;
            // ── ADDITIONAL-AUDIT P1-10 (provenance replaces value guessing)
            // AOSP TextView.setTextColor(int) sets mTextColor EXPLICITLY —
            // the call IS the provenance. The old M3-007b heuristic (drop
            // bare 0xFF000000 when a style color exists) discarded genuine
            // explicit black and is removed. An EXPLICIT_RUNTIME color now
            // always wins over STYLE_RESOLVED; the style color is only
            // retained by colors that actually came from style resolution
            // (layout_inflater P1-10 provenance marks).
            const uint32_t prev = n->text_color;
            const uint8_t prev_prov = n->text_color_provenance;
            n->text_color = c;
            n->text_color_provenance =
                ViewNode::TEXT_COLOR_EXPLICIT_RUNTIME;
            std::cerr << "[M3-SETTEXTCOLOR] view_id=" << ctx.receiver_id
                      << " color=0x" << std::hex << n->text_color << std::dec
                      << " provenance=EXPLICIT_RUNTIME (prev=0x" << std::hex
                      << prev << std::dec << " prov=" << int(prev_prov)
                      << ")" << std::endl;
        } else if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            // ColorStateList variant: capture the heap object for the
            // renderer's state-list law (default color = the CSL default).
            n->text_color_state_object = ctx.args[0].object_id;
        }
        return CallResult::handled_void();
    }
    // CONT-39 (F-NEW-301): TextView.getCurrentTextColor() — AOSP returns
    // mCurTextColor, the color the view's text actually paints with. The
    // setter law above stores it on the ViewNode (text_color, provenance
    // tagged); the getter answers the SAME state and mirrors the
    // renderer's default law EXACTLY (view_renderer draw_text_into:
    // text_color==0 → opaque black, Button label → white), so a reader
    // of the getter observes the same color the rasterizer paints —
    // getter state and rendered pixels cannot diverge. A getter never
    // creates render nodes (find_node only). The ColorStateList variant's
    // default-color resolution stays the recorded draw-time gap (the
    // captured object has no failing consumer; NOT value-guessed here).
    if (m == "getCurrentTextColor") {
        static const uint32_t kDefaultBlack = 0xFF000000u;  // renderer default
        static const uint32_t kButtonWhite  = 0xFFFFFFFFu;  // button label default
        uint32_t col = kDefaultBlack;
        const auto* n = find_node(ctx.receiver_id);
        if (n && n->text_color != 0) {
            col = n->text_color;
        } else {
            const std::string& cls = n ? n->class_desc
                : (ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
            if (cls.find("Button;") != std::string::npos &&
                cls.find("ImageButton;") == std::string::npos)
                col = kButtonWhite;
        }
        static const bool s_tc_trace =
            std::getenv("MINIANDROID_TEXT_COLOR_TRACE") != nullptr;
        if (s_tc_trace) {
            std::cerr << "[F301-GETTEXTCOLOR] view_id=" << ctx.receiver_id
                      << " color=0x" << std::hex << col << std::dec
                      << " prov=" << (n ? int(n->text_color_provenance) : -1)
                      << std::endl;
        }
        return CallResult::handled_int((int32_t)col);
    }
    // EXP-065: Capture setHint / setHintText — EditText hint text is
    // important for the Login UI (e.g., "Phone number" appears as a hint).
    // Previously setHintText was stubbed at the engine level; now it's
    // allowed to dispatch here and we store the hint on the ViewNode.
    if (m == "setHint" || m == "setHintText") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->hint = ctx.arg_as_string(0);
        std::cerr << "[EXP065-SETHINT] view_id=" << ctx.receiver_id
                  << " class=" << ctx.class_name
                  << " hint=\"" << n->hint << "\""
                  << std::endl;
        return CallResult::handled_void();
    }
    // A-R5 (S211): View.setContentDescription / getContentDescription —
    // the accessibility one-line capture (roadmap §39 AK). Before this arm
    // `contentDescription` had ZERO hits in the entire runtime (#576 R5):
    // never captured on ViewNode, never exported in view_tree. Law mirrors
    // the EXP-065 hint capture verbatim (store on the ViewNode, round-trip
    // through the getter). AOSP View.java: mContentDescription — apps set
    // it for TalkBack; Compose populates it for merged semantics.
    if (m == "setContentDescription") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->content_desc = ctx.arg_as_string(0);
        std::cerr << "[A-R5-CONTENTDESC] view_id=" << ctx.receiver_id
                  << " class=" << ctx.class_name
                  << " contentDescription=\"" << n->content_desc << "\""
                  << std::endl;
        return CallResult::handled_void();
    }
    if (m == "getContentDescription") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_string(n ? n->content_desc : "");
    }
    if (m == "getText") {
        const auto* n = find_node(ctx.receiver_id);
        return CallResult::handled_string(n ? n->text : "");
    }
    // M3 F-005 FIX-B (AG, 2026-09-08): View.setForeground(Drawable) —
    // AOSP View.java mForeground: the foreground drawable draws OVER the
    // content, measured at the drawable's intrinsic size for wrap views
    // (ViewGroup measure uses foreground + background + padding minimums).
    // Microtimer row buttons carry their icons as foreground drawables —
    // without capture the buttons measured 0-tall and stayed invisible.
    if (m == "setForeground") {
        auto* n = get_or_create_node(ctx.receiver_id,
                                     ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (ctx.args.size() >= 1) {
            const auto& a = ctx.args[0];
            if (a.kind == CallContext::Arg::Kind::OBJECT && a.object_id != 0) {
                // Drawable heap object (M3 FIX-B getDrawable): resolve path.
                std::string p;
                if (heap_->get_object_string_field(a.object_id, "path", p) &&
                    !p.empty()) {
                    n->fg_drawable_path = p;
                    std::cerr << "[M3-FOREGROUND] view_id=" << ctx.receiver_id
                              << " setForeground path=" << p << std::endl;
                }
            } else if (a.kind == CallContext::Arg::Kind::NULL_REF ||
                       (a.kind == CallContext::Arg::Kind::OBJECT &&
                        a.object_id == 0)) {
                // AOSP setForeground(null) clears the drawable.
                n->fg_drawable_path.clear();
            }
        }
        return CallResult::handled_void();
    }
    if (m == "post" || m == "postDelayed" || m == "removeCallbacks") {
        // ── R-NEW-359 (S45 GAME PLAYABILITY GATE): AOSP View.post law ─────
        // AOSP View.java (android-34):
        //   public boolean post(Runnable action) {
        //       AttachInfo attachInfo = mAttachInfo;
        //       if (attachInfo != null) return attachInfo.mHandler.post(action);
        //       getRunQueue().post(action);  // run when attached
        //       return true;
        //   }
        //   postDelayed(action, delayMillis) → mHandler.postDelayed(action, delay)
        //   removeCallbacks(action)          → mHandler.removeCallbacks(action)
        // The old shadow silently swallowed the runnable (handled_void) —
        // the deferred compose-request chain (androidx.compose.ui.window
        // Ls7;.i posts the composition-start runnable via View.post when
        // Looper.myLooper() != view.handler.looper) never reached the main
        // MessageQueue → composeInitial never ran → AndroidComposeView
        // stayed children=0 0x0 → dooz23 blank frame (R-NEW-344 face).
        // One MessageQueue law: View.post rides the SAME HandlerShadow
        // queue as Handler.post (ordering preserved, virtual clock).
        // ── F-NEW-890 (MC16 / #617): the SECOND half of the same AOSP
        // law — the mAttachInfo==null branch above. R-NEW-359 wired BOTH
        // branches to the direct handler enqueue, so a post to a
        // NOT-YET-ATTACHED view became queue-ready immediately; the
        // launch drain then executed it before the first traversal and
        // the runnable observed pre-layout geometry (the Minos
        // GameMetrics cellSize = floor((0−2t)/cols) = −1 microscopic-maze
        // face — M15 census). AOSP's unattached branch parks the action
        // in the view's RunQueue (HandlerActionQueue) and transfers it to
        // the real handler only inside dispatchAttachedToWindow — so the
        // action always executes AFTER the traversal that attaches the
        // view. Implement: an unattached receiver records into
        // ViewShadow's pending queue; dispatch_attached_subtree_from
        // (the attach wave) flushes it to HandlerShadow with the
        // ORIGINAL delay. Kill-switch MINIANDROID_F890_DEFER=0 restores
        // the R-NEW-359 direct enqueue for A/B.
        if (registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>()) {
                uint32_t r = HandlerShadow::extract_runnable(ctx, 0);
                if (m == "removeCallbacks") {
                    if (r != 0) hs->remove_callbacks(r);
                    return CallResult::handled_void();
                }
                if (r != 0) {
                    int64_t delay = (m == "postDelayed" && ctx.args.size() >= 2)
                                        ? ctx.arg_as_int(1, 0)
                                        : 0;
                    // ── F-NEW-890: the mAttachInfo==null branch ──
                    // An unattached receiver parks the action in the
                    // pending queue (AOSP getRunQueue().post); the attach
                    // wave (dispatch_attached_subtree_from) transfers it.
                    // A receiver with no node yet (created but never
                    // addView'd) is unattached by construction — AOSP
                    // keeps such actions in the thread RunQueue until the
                    // view attaches (or forever, faithfully).
                    {
                        static const bool f890_defer_off = []() {
                            const char* e =
                                std::getenv("MINIANDROID_F890_DEFER");
                            return e && e[0] == '0' && e[1] == '\0';
                        }();
                        const auto* f890_node = find_node(ctx.receiver_id);
                        const bool f890_unattached =
                            f890_node == nullptr ||
                            !f890_node->attached_to_window;
                        if (!f890_defer_off && f890_unattached &&
                            m != "removeCallbacks") {
                            record_pending_unattached_post(r, delay,
                                                          "View.post");
                            if (std::getenv("MINIANDROID_PROBE"))
                                std::cerr << "[F890-VPOST-DEFER] View."
                                          << m << " runnable=" << r
                                          << " delay=" << delay
                                          << " view=" << ctx.receiver_id
                                          << " (unattached; parks in the"
                                             " RunQueue until the attach"
                                             " wave)"
                                          << std::endl;
                            return CallResult::handled_bool(true);
                        }
                    }
                    hs->enqueue(r, delay, /*cls=*/"View.post");
                    // S48 §25: forensic probe output is env-gated.
                    if (std::getenv("MINIANDROID_PROBE")) std::cerr << "[R359-VPOST] View." << m
                              << " runnable=" << r << " delay=" << delay
                              << " view=" << ctx.receiver_id << std::endl;
                    return CallResult::handled_bool(true);
                }
            }
        }
        // No runnable arg or no HandlerShadow — keep the legacy no-op.
        return CallResult::handled_void();
    }
    // ── R500 ROOT-VIEW-FRAME: layout materialization laws ────────────────
    // AOSP View.java laws (S103 U-004 probes W2/W3 proved the divergence;
    // the prior handlers were silent no-ops):
    //   * View.layout(l,t,r,b) → setFrame(l,t,r,b): stores
    //     mLeft/mTop/mRight/mBottom. getWidth() = mRight - mLeft,
    //     getHeight() = mBottom - mTop — pre-layout 0 is CORRECT, but a
    //     completed layout MUST materialize the frame.
    //   * View.measure(spec,spec) → default onMeasure →
    //     setMeasuredDimension(getDefaultSize(...)): mode EXACTLY or
    //     AT_MOST → specSize (the getDefaultSize law — AOSP keeps both);
    //     UNSPECIFIED → the suggested minimum (0 for a plain view).
    // The frame is written through the SAME ViewNode geometry store the
    // engine layout stage uses (measured_* + x/y/width/height + laid_out),
    // so reflection, DEX getters and the render stage all observe ONE
    // identity (field-identity law applied to view geometry).
    if (m == "layout" || m == "setFrame") {
        if (ctx.args.size() >= 4) {
            auto* n = get_or_create_node(
                ctx.receiver_id,
                ctx.receiver_class.empty() ? ctx.class_name
                                           : ctx.receiver_class);
            const int l = ctx.arg_as_int(0), t = ctx.arg_as_int(1);
            const int r = ctx.arg_as_int(2), b = ctx.arg_as_int(3);
            // ── S27-W4 (AOSP setFrame authority; the R-NEW-438 layout arm
            // defense net): a DEGENERATE layout write over a NON-degenerate
            // canonical frame assigned by the current pass is the
            // incomplete-emulation poison signature — MEASURED (flip
            // w4_diag4): the real androidx.ConstraintLayout.onLayout calls
            // child.layout(0,0,0,0) for every child every frame and the
            // faithful write clipped the coin face out of the draw walk.
            // The canonical frame is authoritative; the write is rejected
            // loudly (AOSP would never produce this shape from a healthy
            // container: onLayout geometry descends from onMeasure state).
            // GONE nodes are exempt (a collapsing write is lawful there).
            if ((r - l <= 0 && b - t <= 0) && n->visibility != 8 &&
                n->laid_out && n->measured_width > 0 &&
                n->measured_height > 0) {
                static thread_local uint64_t s27w4_rej_n = 0;
                if (s27w4_rej_n < 24)
                    std::cerr << "[S27-W4-FRAME-REJECT] view="
                              << ctx.receiver_id << " " << n->class_desc
                              << " layout(" << l << ',' << t << ',' << r
                              << ',' << b
                              << ") rejected over canonical ("
                              << n->measured_left << ',' << n->measured_top
                              << ' ' << n->measured_width << 'x'
                              << n->measured_height
                              << ") — degenerate DEX onLayout write (the "
                                 "R-NEW-438 layout arm)"
                              << std::endl;
                return m == "setFrame" ? CallResult::handled_bool(false)
                                       : CallResult::handled_void();
            }
            n->measured_left = l;
            n->measured_top = t;
            n->measured_right = r;
            n->measured_bottom = b;
            n->measured_width = r - l;
            n->measured_height = b - t;
            ::miniandroid::framework::m35_geo_trace_rect(
                n, "layout-setFrame", l, t, r, b);
            n->x = l;
            n->y = t;
            n->width = r - l;
            n->height = b - t;
            n->laid_out = true;
            // ── F-NEW-762 (O1 closure): this store is DEX-driven
            // (View.layout/setFrame reached from real bytecode) — AOSP
            // stores the caller's PARENT-LOCAL arguments verbatim, so the
            // R-NEW-441 getters must answer this frame WITHOUT the
            // F-NEW-409 parent-origin subtraction (see the getter law).
            n->dex_layout_frame = true;
            // CONT-97 T4 diag: who frames the ActionBarLayout (the 295x150
            // box source hunt at the Telegram login face).
            static const bool c97_fdiag =
                std::getenv("MINIANDROID_C97_LAYOUT_DIAG") != nullptr;
            if (c97_fdiag &&
                n->class_desc.find("ActionBarLayout") != std::string::npos) {
                std::cerr << "[C97-FRAME] view=" << ctx.receiver_id
                          << " layout(" << l << ',' << t << ',' << r << ','
                          << b << ") caller=" << ctx.caller << std::endl;
            }
            // TRAIN-58 (S144) the Lt4; frame law diag: EVERY layout/setFrame
            // shadow write, view id + class + rect + caller. Render-neutral,
            // stderr-only. Evidence: dooz Lr;.h (FrameLayout.onLayout verbatim)
            // computes child.layout(padL, padT, ...) — the diag decides
            // whether the call reaches the shadow for the compose child at
            // all (null-child early return vs wrong-receiver identity).
            static const bool t58_ldiag =
                std::getenv("MINIANDROID_LAYOUT_DIAG") != nullptr;
            if (t58_ldiag) {
                static thread_local uint64_t t58_n = 0;
                if (t58_n < 64) {
                    t58_n++;
                    std::cerr << "[T58-FRAME] view=" << ctx.receiver_id
                              << " " << n->class_desc << " layout("
                              << l << ',' << t << ',' << r << ',' << b
                              << ") laid_out=" << n->laid_out
                              << " caller=" << ctx.caller << std::endl;
                }
            }
            // AOSP: layout() is void; setFrame() returns "changed".
            return m == "setFrame" ? CallResult::handled_bool(true)
                                   : CallResult::handled_void();
        }
        return CallResult::handled_void();
    }
    if (m == "measure" && ctx.args.size() >= 2) {
        // Default onMeasure for framework/plain views (real DEX onMeasure
        // bodies are executed by the interpreter BEFORE this shadow is
        // reached — the F10 hook chain). AOSP View.getDefaultSize: mode
        // EXACTLY or AT_MOST answers specSize; UNSPECIFIED answers the
        // suggested minimum (0 for a plain view without background).
        auto* n = get_or_create_node(
            ctx.receiver_id,
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        auto spec_size = [](int32_t spec) -> int {
            return spec & 0x3FFFFFFF;
        };
        auto spec_mode = [](int32_t spec) -> int {
            return (spec >> 30) & 0x3;
        };
        auto default_size = [&](int32_t spec, bool width_axis) -> int {
            const int mode = spec_mode(spec);
            // ROOT-064 (AOSP Space law — Space.java getDefaultSize2,
            // "Compare to: View.getDefaultSize"): Space answers AT_MOST
            // with the CHILD'S OWN SIZE (suggested minimum = 0), NOT the
            // spec size; only EXACTLY forces the spec size. Evidence:
            // forkgram nr1 login — the bare addView(Space) spacer measured
            // the full column height under this shadow law and pushed the
            // entire login content below the screen.
            const std::string& sc = n->class_desc;
            const bool is_space =
                sc == "Landroid/widget/Space;" ||
                (sc.size() > 7 && sc.compare(sc.size() - 7, 7, "/Space;") == 0);
            if (is_space) return mode == 1 ? spec_size(spec) : 0;
            // ── F-NEW-880 (S42, #599; M69 class-specific narrowing) —
            // the default-measure CONTENT law (the shadow-layer site, the
            // fifth dispatch site): AT_MOST answers
            // min(specSize, content) where content = max(text extent via
            // TextShaper at the node's own text size, the family-correct
            // children term) + padding, floored at the F-NEW-448 suggested
            // minimum. The law applies ONLY to the content-measure
            // families — text carriers, the ImageView/TextView/ProgressBar
            // chains (this layer classifies through the factual AOSP
            // framework table — view_ancestry.h, incl. the appcompat
            // widget edges), and containers with children. A bare
            // framework View or a custom View WITHOUT an onMeasure
            // override keeps the AOSP base View.getDefaultSize contract
            // (AT_MOST/EXACTLY -> specSize) — the M68 universal
            // application over-generalized and this narrowing restores
            // it. EXACTLY keeps specSize; UNSPECIFIED answers the
            // suggested minimum; ROOT-064 Space keeps its priority.
            if (mode == 2) {
                const std::string& sc2 = n->class_desc;
                const bool content_leaf_family =
                    framework_is_subclass(sc2, "Landroid/widget/ImageView;") ||
                    framework_is_subclass(sc2, "Landroid/widget/TextView;") ||
                    framework_is_subclass(sc2,
                                          "Landroid/widget/ProgressBar;");
                const bool container_family =
                    framework_is_subclass(sc2, "Landroid/view/ViewGroup;");
                if (default_measure_content_applies(
                        n,
                        [this](uint32_t cid) -> const ViewNode* {
                            return find_node(cid);
                        },
                        content_leaf_family, container_family)) {
                    const int content = default_measure_content(
                        n, width_axis,
                        [this](uint32_t cid) -> const ViewNode* {
                            return find_node(cid);
                        },
                        framework_is_subclass(
                            sc2, "Landroid/widget/LinearLayout;"));
                    return std::min(content, spec_size(spec));
                }
                return spec_size(spec);  // AOSP base getDefaultSize
            }
            if (mode == 1) return spec_size(spec);   // EXACTLY
            // UNSPECIFIED -> the AOSP suggested minimum (F-NEW-448; the
            // drawable-background minimum is the documented unmodeled
            // residual).
            return width_axis ? n->min_width : n->min_height;
        };
        // M35 (#573): the View.measure shadow-arm writer — the instrumented
        // probe missed this site on the first pass (the collapse-frame write
        // bypassed all 22 prior sites). Log the RAW specs + the store the
        // arm is about to write.
        if (::miniandroid::framework::m35_geo_match(n->view_id)) {
            std::fprintf(stderr,
                         "[GEO-WRITE] view=%u site=view-measure-specs "
                         "raw_specs=(0x%x,0x%x)\n",
                         n->view_id, ctx.arg_as_int(0), ctx.arg_as_int(1));
        }
        ::miniandroid::framework::m35_geo_trace_rect(
            n, "view-measure-arm", 0, 0,
            default_size(ctx.arg_as_int(0), true),
            default_size(ctx.arg_as_int(1), false));
        n->measured_width = default_size(ctx.arg_as_int(0), true);
        n->measured_height = default_size(ctx.arg_as_int(1), false);
        // CONT-97 T4 diag: View.measure spec answers for the ActionBarLayout.
        static const bool c97_mdiag2 =
            std::getenv("MINIANDROID_C97_LAYOUT_DIAG") != nullptr;
        if (c97_mdiag2 &&
            n->class_desc.find("ActionBarLayout") != std::string::npos) {
            std::cerr << "[C97-MEASURESPEC] view=" << ctx.receiver_id
                      << " spec=0x" << std::hex << ctx.arg_as_int(0)
                      << ",0x" << ctx.arg_as_int(1) << std::dec
                      << " -> " << n->measured_width << "x"
                      << n->measured_height
                      << " caller=" << ctx.caller << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "setBackgroundColor" || m == "setBackground" ||
        m == "setBackgroundResource" || m == "setBackgroundDrawable" ||
        m == "draw") {
        return CallResult::handled_void();
    }
    if (m == "setPadding" || m == "setPaddingRelative") {
        // ── F-NEW-402 (CONT-99 T1): AOSP View.setPadding law ────────────
        // View.java: setPadding(left, top, right, bottom) writes
        // mPaddingLeft/mPaddingTop/mPaddingRight/mPaddingBottom and marks
        // the view for re-layout (the padding feeds EVERY container's
        // getChildMeasureSpec content box). setPaddingRelative maps
        // start→left / end→right (LTR resolution, the runtime's only
        // layout direction). The call previously fell to the generic stub
        // — programmatic padding silently vanished and every padded
        // container laid out children at the raw content origin (c99lay
        // probe: chip1 at (0,0) instead of the lawful (30,20)).
        if (auto* pn = get_or_create_node(
                ctx.receiver_id,
                ctx.receiver_class.empty() ? ctx.class_name
                                           : ctx.receiver_class)) {
            pn->padding_left = ctx.arg_as_int(0);
            pn->padding_top = ctx.arg_as_int(1);
            pn->padding_right = ctx.arg_as_int(2);
            pn->padding_bottom = ctx.arg_as_int(3);
            layout_dirty = true;
        }
        return CallResult::handled_void();
    }
    if (m == "getPaddingLeft" || m == "getPaddingStart" ||
        m == "getPaddingTop" || m == "getPaddingRight" ||
        m == "getPaddingEnd" || m == "getPaddingBottom") {
        // AOSP getters answer the LIVE node padding (0 pre-set, the AOSP
        // View default of zero padding). Previously the generic stub
        // answered 0 even for XML-padded nodes — any DEX layout code that
        // positions from getPaddingLeft/Top (the standard content-box
        // math) saw a lying origin.
        const auto* pn = find_node(ctx.receiver_id);
        if (pn == nullptr) return CallResult::handled_int(0);
        if (m == "getPaddingLeft" || m == "getPaddingStart")
            return CallResult::handled_int(pn->padding_left);
        if (m == "getPaddingTop") return CallResult::handled_int(pn->padding_top);
        if (m == "getPaddingRight" || m == "getPaddingEnd")
            return CallResult::handled_int(pn->padding_right);
        return CallResult::handled_int(pn->padding_bottom);
    }
    if (m == "startAnimation" || m == "setAnimation" ||
        m == "clearAnimation") {
        // ── F-NEW-895 (MC16b / #617): AOSP View animation attachment ──
        // startAnimation(animation) attaches the animation to THIS view
        // (mCurrentAnimation) and schedules the traversal that drives it
        // (View.java: start → setStartTime(now) + setAnimation +
        // invalidate). setAnimation attaches without restarting the
        // clock; clearAnimation detaches. The lifecycle drain at the
        // frame boundary (ExecutionEngine::
        // drain_view_animation_lifecycle) fires the app's REAL
        // AnimationListener.onAnimationStart/onAnimationEnd through the
        // DEX invoke path when the frame clock crosses the boundaries —
        // previously the call fell through to the S186I typed-default
        // stub, the listener was never stored, and every animation-
        // gated app state machine (Minos createMazeAnimation → PLAYING)
        // stalled forever.
        if (m == "clearAnimation") {
            clear_view_animation(ctx.receiver_id);
            return CallResult::handled_void();
        }
        uint32_t anim_oid = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
            anim_oid = ctx.args[0].object_id;
        if (anim_oid == 0) {
            // AOSP throws NPE on a null animation — the honest law keeps
            // the app's own exception path observable via handled_null.
            return CallResult::handled_void();
        }
        int64_t now_ms = 0;
        if (registry_) {
            if (auto* hs = registry_->find_as<HandlerShadow>())
                now_ms = hs->virtual_now_ms();
        }
        record_view_animation(ctx.receiver_id, anim_oid, now_ms);
        if (std::getenv("MINIANDROID_PROBE"))
            std::cerr << "[F895-ATTACH] View." << m
                      << " view=" << ctx.receiver_id << " anim=o" << anim_oid
                      << " at t=" << now_ms << "ms" << std::endl;
        return CallResult::handled_void();
    }
    if (m == "requestLayout") {
        // S106 (MG-115) FIX — AOSP View.requestLayout() law (View.java
        // L20000+: requestLayout -> mPrivateFlags |= PFLAG_FORCE_LAYOUT ->
        // propagates up to ViewRootImpl -> performTraversals re-measure).
        // The bridge previously swallowed the call as a no-op, so DEX-driven
        // requestLayout() never re-measured (the R-NEW-302 traversal flag
        // existed but this path never raised it).
        layout_dirty = true;
        return CallResult::handled_void();
    }
    if (m == "invalidate") {
        // AOSP invalidate = redraw-only; the per-frame renderer redraws the
        // whole tree, so accepting the call without forcing a re-LAYOUT is
        // the correct law (invalidate must NOT schedule measure/layout).
        return CallResult::handled_void();
    }
    // ── S28: AOSP ViewStub.inflate() law ────────────────────────────────
    // Real Android (API 34 ViewStub.replaceSelfWithRoot): inflate() reads
    // the stub's android:layout resource, inflates it INTO the stub's parent
    // at the stub's position, removes the stub, and returns the inflated
    // root (never null — a stub without android:layout throws
    // IllegalArgumentException on real Android; here the honest law is
    // handled_null so the app's own NPE path stays observable). Live kill
    // this closes: anothermonitor ActivityMain.onCreate pc=1778 —
    // ViewStub.inflate answered STUBBED null → mLWelcome null →
    // LinearLayout.getLayoutParams NPE → 4 app-boundary escapes (the
    // debugger's method_scope.py chain, S28 acceptance).
    if (m == "inflate" && ctx.receiver_id != 0) {
        auto* stub_node = find_node(ctx.receiver_id);
        if (stub_node && !stub_node->class_desc.empty() &&
            stub_node->class_desc.find("ViewStub") != std::string::npos) {
            const uint32_t layout_resid = stub_node->stub_layout_resid;
            const uint32_t stub_id = ctx.receiver_id;
            const uint32_t parent_id = stub_node->parent_id;
            if (layout_resid == 0) {
                return CallResult::handled_null();
            }
            auto& rt = resources::ResourceRuntime::instance();
            resources::InflateStats st;
            uint32_t root_id = rt.inflater().inflate_layout_resid(
                this, layout_resid, st, parent_id);
            if (root_id == 0) return CallResult::handled_null();
            if (parent_id != 0) {
                // replaceSelfWithRoot: parent.children[stub] = root
                remove_child(parent_id, stub_id);
                auto* pn = find_node(parent_id);
                if (pn) {
                    pn->children.push_back(root_id);
                    auto* rn = find_node(root_id);
                    if (rn) rn->parent_id = parent_id;
                }
                detach_from_parent(stub_id);
            }
            return CallResult::handled_object(root_id, "Landroid/view/View;");
        }
    }
    if (m == "getLayoutParams") {
        // ── ROOT-055 (S112): AOSP View.getLayoutParams law ────────────
        // After LayoutInflater.inflate / ViewGroup.addView a View's
        // mLayoutParams is NEVER null: the inflater attaches the parsed
        // layout_* params and ViewGroup.addView generates defaults when
        // absent (AOSP ViewGroup.addView → checkLayoutParams →
        // generateDefaultLayoutParams). The old void/null answer broke
        // REAL DEX layout code: blidraughts BridgeActivity.onCreate →
        // CoordinatorLayout.prepareChildren (real DEX) →
        // getResolvedLayoutParams → getLayoutParams().findAnchorView —
        // null receiver NPE → caught by BridgeActivity.onCreate →
        // setContentView(R.layout.no_webview) — the WebView never got its
        // chance even after ROOT-054 passed the version gate.
        // Law: materialize the PARENT-TYPE LayoutParams (AOSP generates
        // the owning ViewGroup's param class), width/height from the
        // inflate semantic model, anchorId = NO_ID. No package checks —
        // every caller sees the same lawful answer.
        //
        // F-NEW-309 precedence: when the inflation generated the parent's
        // OWN LayoutParams subclass for this child (the real DEX
        // (Context, AttributeSet) ctor ran through
        // generate_child_layout_params — solitaire DrawerLayout$g), answer
        // THAT exact object: it carries the XML-resolved gravity the
        // app's own container checks read (AOSP generateLayoutParams law).
        auto* lp_node = get_or_create_node(
            ctx.receiver_id,
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        if (lp_node != nullptr && lp_node->layout_params_object != 0 &&
            heap_->has_object(lp_node->layout_params_object)) {
            std::cerr << "[F-NEW-309/322] getLayoutParams view="
                      << ctx.receiver_id << " -> layout_params_object "
                      << lp_node->layout_params_class
                      << " o" << lp_node->layout_params_object << std::endl;
            return CallResult::handled_object(
                lp_node->layout_params_object, lp_node->layout_params_class);
        }
        std::string parent_cls;
        if (lp_node != nullptr && lp_node->parent_id != 0) {
            const auto* pn = find_node(lp_node->parent_id);
            if (pn != nullptr) parent_cls = pn->class_desc;
        }
        int32_t w = lp_node ? lp_node->width : -1;
        int32_t h = lp_node ? lp_node->height : -1;
        std::string lp_cls = "Landroid/view/ViewGroup$LayoutParams;";
        if (parent_cls.find("CoordinatorLayout") != std::string::npos) {
            lp_cls = "Landroidx/coordinatorlayout/widget/CoordinatorLayout$LayoutParams;";
        } else if (parent_cls.find("LinearLayout") != std::string::npos) {
            lp_cls = "Landroid/widget/LinearLayout$LayoutParams;";
        } else if (parent_cls.find("RelativeLayout") != std::string::npos) {
            lp_cls = "Landroid/widget/RelativeLayout$LayoutParams;";
        } else if (parent_cls.find("FrameLayout") != std::string::npos) {
            lp_cls = "Landroid/widget/FrameLayout$LayoutParams;";
        }
        uint32_t lp_obj = heap_->allocate(lp_cls);
        heap_->set_object_int_field(lp_obj, "width", w);
        heap_->set_object_int_field(lp_obj, "height", h);
        if (lp_cls.find("CoordinatorLayout") != std::string::npos) {
            // MarginLayoutParams + CoordinatorLayout specifics (AOSP
            // defaults: NO_ID anchor, no keyline, zero margins). Seed
            // BOTH field names: androidx DEX declares the private
            // mAnchorId/mKeyline pair (blidraughts classes.dex strings)
            // while the public contract is anchorId — the DEX iget must
            // see NO_ID either way or resolveAnchorView starts a lookup.
            heap_->set_object_int_field(lp_obj, "leftMargin", 0);
            heap_->set_object_int_field(lp_obj, "topMargin", 0);
            heap_->set_object_int_field(lp_obj, "rightMargin", 0);
            heap_->set_object_int_field(lp_obj, "bottomMargin", 0);
            heap_->set_object_int_field(lp_obj, "anchorId", -1);
            heap_->set_object_int_field(lp_obj, "mAnchorId", -1);
            heap_->set_object_int_field(lp_obj, "keyline", -1);
            heap_->set_object_int_field(lp_obj, "mKeyline", -1);
            std::cerr << "[ROOT-055] getLayoutParams view=" << ctx.receiver_id
                      << " -> " << lp_cls << " o" << lp_obj
                      << " (" << w << "x" << h << ")" << std::endl;
        }
        return CallResult::handled_object(lp_obj, lp_cls);
    }
    if (m == "setLayoutParams") {
        // Store-back law: a real app hands back the object it got (or a
        // fresh one) — record width/height onto the node's semantic model
        // so later measure passes see the programmatic change.
        if (ctx.args.size() >= 1) {
            uint32_t p = ctx.arg_as_object(0);
            int32_t pw = 0, ph = 0;
            heap_->get_object_int_field(p, "width", pw);
            heap_->get_object_int_field(p, "height", ph);
            if (auto* n = get_or_create_node(
                    ctx.receiver_id,
                    ctx.receiver_class.empty() ? ctx.class_name
                                               : ctx.receiver_class)) {
                if (pw != 0) n->width = pw;
                if (ph != 0) n->height = ph;
                // ── F-NEW-322 (CONT-51): the AOSP View.mLayoutParams
                // IDENTITY law. AOSP View.java stores ONE mLayoutParams
                // reference: setLayoutParams(params) assigns it and
                // getLayoutParams() returns the SAME object. The runtime
                // previously recorded only the semantic w/h here, so the
                // next getLayoutParams fell through to the ROOT-055
                // by-fiat materialization and handed DEX code a DIFFERENT
                // object — every field the app attached before the set
                // (the RecyclerView LayoutParams.mViewHolder law:
                // solitaire ay$i.c = holder, written in ay$o.a
                // tryGetViewHolderForPositionByDeadline on obj#1802, read
                // back null through the fresh fallback obj#1805 in ay.e
                // getChildViewHolderInt) was silently dropped. Record the
                // EXACT object identity + heap class; getLayoutParams's
                // existing first precedence then answers it (AOSP
                // single-slot law). Overwrite semantics: a later set
                // replaces the slot, exactly as the field assignment does.
                if (p != 0 && heap_->has_object(p)) {
                    std::string lp_cls;
                    heap_->get_object_class(p, lp_cls);
                    n->layout_params_object = p;
                    if (!lp_cls.empty()) n->layout_params_class = lp_cls;
                    std::cerr << "[F-NEW-322] setLayoutParams view="
                              << ctx.receiver_id << " lp_obj=" << p
                              << " class=" << lp_cls
                              << " (" << pw << "x" << ph << ")"
                              << std::endl;
                }
            }
        }
        return CallResult::handled_void();
    }
    // ── CONT-49 T3: hidden View API — makeOptionalFitsSystemWindows ────
    // AOSP ground truth (View.java, API 16+, android-sdk-sources
    // api-16 View.java:5485): the method is ONE line —
    //   setFlags(OPTIONAL_FITS_SYSTEM_WINDOWS, OPTIONAL_FITS_SYSTEM_WINDOWS);
    // ViewGroup's override recurses to children. androidx AppCompat
    // subDecor inflation (AppCompatDelegateImpl.createSubDecor →
    // FitWindowsLinearLayout receiver) calls it on the API>=16 path;
    // the F-NEW-219 reflection probe previously NOT-RESOLVED it →
    // NoSuchMethodException (app-catched, but AOSP-exact = the method
    // EXISTS and succeeds). The runtime's window is headless — the
    // fits-flags surface is semantic-only, so answering void here is the
    // exact observable AOSP behavior.
    if (m == "makeOptionalFitsSystemWindows") {
        static std::atomic<uint32_t> mkopt_n{0};
        if (mkopt_n.fetch_add(1) < 8) {
            std::cerr << "[CONT49-T3] makeOptionalFitsSystemWindows view="
                      << ctx.receiver_id << " (AOSP setFlags law)"
                      << std::endl;
        }
        return CallResult::handled_void();
    }
    // R-NEW-393 (S76): View.getBackground() — themed-widget non-null law.
    // Oracle: AOSP View.java getBackground() returns mBackground; the
    // framework widget constructors (Button/TextView/EditText/ImageView
    // family, View.java View(Context, AttributeSet, defStyleAttr) with
    // Widget.* styles) always resolve a background drawable from the
    // theme — the receiver of getBackground() in that family NEVER sees
    // null on real Android. Our runtime paints those widgets through the
    // state-list/default-face machinery, so the honest law here is:
    // return a fresh Drawable heap object linked to the view (its fields
    // carry the view id so setColorFilter/setState tracking can attach).
    // Bare View receivers stay null unless a background was registered
    // programmatically (bg_color / state-list) — the same answer real
    // Android gives.
    // Real demand (gmdice_8): GameMasterDice.onCreate loops
    // buttons[i].getBackground().setColorFilter(color, MULTIPLY) —
    // getBackground() had NO implementation → null → setColorFilter NPE
    // killed onCreate at the FIRST loop iteration → button_more/resultview
    // fields never assigned → the roll result TextView stayed null
    // (resultview.setText NPE — the S75 "roll invisible" frontier).
    if (m == "getBackground") {
        auto* n = get_or_create_node(ctx.receiver_id,
                                     ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        const std::string& rcls =
            ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class;
        bool themed_widget =
            rcls.find("Button") != std::string::npos ||
            rcls.find("TextView") != std::string::npos ||
            rcls.find("EditText") != std::string::npos ||
            rcls.find("ImageView") != std::string::npos;
        bool has_bg = n != nullptr && (n->bg_color != 0 ||
                                       n->image_resource_id != 0);
        if (themed_widget || has_bg) {
            uint32_t drawable_id = heap_->allocate(
                "Landroid/graphics/drawable/Drawable;");
            std::cerr << "[R393-BG] getBackground view=" << ctx.receiver_id
                      << " class=" << rcls << " -> Drawable o" << drawable_id
                      << std::endl;
            return CallResult::handled_object(
                drawable_id, "Landroid/graphics/drawable/Drawable;");
        }
        return CallResult::handled_null();
    }
    // R-NEW-393 (S76): setTransformationMethod(null) — TextView.java law:
    // sets the transformation method (null = plain text). Render-neutral
    // at our fidelity; acknowledge instead of REC-MISS noise.
    if (m == "setTransformationMethod") {
        return CallResult::handled_void();
    }
    // EXP-060: Listener registration — store the listener object_id on the
    // ViewNode so a later synthetic CLICK event can dispatch through the
    // listener's onClick method. The listener is an OBJECT_REF passed as
    // arg 0.
    if (m == "setOnClickListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        uint32_t listener_id = ctx.arg_as_object(0, 0);
        n->click_listener_id = listener_id;
        // The listener's class descriptor is not always known here (the
        // CallContext only sees receiver_class, not arg types). The
        // dispatcher (dalvik_engine) will look it up from the heap at
        // dispatch time.
        n->click_listener_class.clear();
        n->clickable = true;  // setClickable(true) is implied
        // R-NEW-409 DIAGNOSTIC (S121): record the listener object's REAL
        // heap class at registration — the dispatch-time lookup printed a
        // +1-shifted class for OPMT's board buttons (view 39 read
        // "Lambda7" and the center read "Lambda9" = the dialog lambda),
        // so either the binding or the dispatch lookup is off. This line
        // separates the two.
        std::string lcls_at_reg;
        if (heap_ != nullptr)
            heap_->get_object_class(listener_id, lcls_at_reg);
        std::cerr << "[EXP060-LISTENER] setOnClickListener view_id=" << ctx.receiver_id
                  << " class=" << ctx.class_name
                  << " listener_id=" << listener_id
                  << " listener_class_at_reg=" << lcls_at_reg
                  << std::endl;
        return CallResult::handled_void();
    }
    if (m == "setOnLongClickListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        uint32_t listener_id = ctx.arg_as_object(0, 0);
        n->long_click_listener_id = listener_id;
        n->long_click_listener_class.clear();
        return CallResult::handled_void();
    }
    // S597 (#597, W38-B): Activity.registerForContextMenu(View) — AOSP
    // stores the view in the activity's context-menu registry; the
    // long-press machinery fires onCreateContextMenu for it (no
    // OnLongClickListener required). Stored as a per-node flag (the
    // hit-walk + dispatch_long_click both read it).
    if (m == "registerForContextMenu") {
        auto* n = get_or_create_node(
            ctx.args.empty() ? 0 : ctx.arg_as_object(0, 0),
            ctx.class_name);
        if (n != nullptr) {
            n->context_menu_registered = true;
            std::cerr << "[W38-CONTEXTMENU] registerForContextMenu view="
                      << (ctx.args.empty() ? 0 : ctx.arg_as_object(0, 0))
                      << " caller=" << ctx.receiver_class << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "setOnTouchListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        uint32_t listener_id = ctx.arg_as_object(0, 0);
        n->touch_listener_id = listener_id;
        n->touch_listener_class.clear();
        return CallResult::handled_void();
    }
    if (m == "setOnApplyWindowInsetsListener" ||
        m == "setOnFocusChangeListener" ||
        m == "setOnLayoutChangeListener" ||
        m == "setOnDragListener" ||
        m == "setOnHoverListener" ||
        m == "setOnGenericMotionListener" ||
        m == "setOnContextClickListener" ||
        m == "setOnCapturedPointerListener") {
        // Other listeners — acknowledge but don't store. None are
        // dispatched by the runtime today.
        return CallResult::handled_void();
    }
    // ── S130 MASS BATCH (R-NEW-431/433): listener family storage ────────
    // AOSP View/AdapterView/CompoundButton listener setters store the
    // listener object; dispatch laws below bridge to the real DEX.
    if (m == "setOnScrollChangeListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->scroll_change_listener_id = ctx.arg_as_object(0, 0);
        n->scroll_change_listener_class.clear();
        if (n->scroll_change_listener_id && heap_)
            heap_->get_object_class(n->scroll_change_listener_id,
                                    n->scroll_change_listener_class);
        return CallResult::handled_void();
    }
    if (m == "setOnCheckedChangeListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->checked_listener_id = ctx.arg_as_object(0, 0);
        n->checked_listener_class.clear();
        if (n->checked_listener_id && heap_)
            heap_->get_object_class(n->checked_listener_id,
                                    n->checked_listener_class);
        return CallResult::handled_void();
    }
    if (m == "setOnItemClickListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->item_click_listener_id = ctx.arg_as_object(0, 0);
        n->item_click_listener_class.clear();
        if (n->item_click_listener_id && heap_)
            heap_->get_object_class(n->item_click_listener_id,
                                    n->item_click_listener_class);
        // F-719 diagnostic: the storage is silent elsewhere — without this
        // line a swallowed dispatch (registry shadow claims the call
        // before ViewShadow) is indistinguishable from an app that never
        // registered a listener (n-Puzzle picker: 0 item taps, W13).
        std::cerr << "[F719-STORE] setOnItemClickListener view="
                  << n->view_id << " (" << n->class_desc << ")"
                  << " listener=" << n->item_click_listener_id
                  << " listener_cls=" << n->item_click_listener_class
                  << " vs=" << (const void*)this
                  << std::endl;
        return CallResult::handled_void();
    }
    if (m == "setOnItemLongClickListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->item_long_click_listener_id = ctx.arg_as_object(0, 0);
        n->item_long_click_listener_class.clear();
        if (n->item_long_click_listener_id && heap_)
            heap_->get_object_class(n->item_long_click_listener_id,
                                    n->item_long_click_listener_class);
        return CallResult::handled_void();
    }
    if (m == "setOnItemSelectedListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->item_selected_listener_id = ctx.arg_as_object(0, 0);
        n->item_selected_listener_class.clear();
        if (n->item_selected_listener_id && heap_)
            heap_->get_object_class(n->item_selected_listener_id,
                                    n->item_selected_listener_class);
        // Dispatch frontier: onItemSelected fires on adapter data walks —
        // recorded, not dispatched (documented boundary).
        return CallResult::handled_void();
    }
    if (m == "setOnKeyListener") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->key_listener_id = ctx.arg_as_object(0, 0);
        n->key_listener_class.clear();
        if (n->key_listener_id && heap_)
            heap_->get_object_class(n->key_listener_id, n->key_listener_class);
        return CallResult::handled_void();
    }

    // ── S56 F-085: WebView content model (generic) ──────────────────────
    // AOSP WebView.java: getSettings() returns the per-WebView WebSettings
    // (created in WebView's ctor, one per instance); the load family
    // (loadUrl/loadData/loadDataWithBaseURL/postUrl) delivers a document;
    // setWebViewClient/setWebChromeClient attach callback hosts. This
    // engine has no chromium: the load family stores the document on the
    // view node and the RENDER LAW extracts visible text via a generic
    // HTML→text pass (framework-level, app-agnostic — no markdown
    // special-casing), so the standard text pipeline paints it. Notes
    // v139's read face is MarkdownView extends WebView: without this
    // model every WebView call was a REC-MISS silent no-op and the
    // content face stayed blank (R-NEW-377).
    if (m == "getSettings" || m == "getWebSettings") {
        // AOSP: one WebSettings per WebView, created at construction.
        // Memoize per receiver so repeated getSettings() return the SAME
        // object (identity law — the app may compare or cache it).
        auto& s = view_settings_[ctx.receiver_id];
        if (s == 0) {
            s = heap_->allocate("Landroid/webkit/WebSettings;");
            std::cerr << "[F085-WV] getSettings: webview=o" << ctx.receiver_id
                      << " -> settings=o" << s << std::endl;
        }
        return CallResult::handled_object(s, "Landroid/webkit/WebSettings;");
    }
    if (m == "setWebViewClient" || m == "setWebChromeClient" ||
        m == "setDownloadListener" || m == "setFindListener" ||
        m == "setAccessibilityDelegate" || m == "setPictureListener") {
        // Clients are stored app-side; the content model does not simulate
        // page callbacks (onPageFinished etc.) — no fake lifecycle.
        return CallResult::handled_void();
    }
    if (m == "loadUrl" || m == "loadUrlWithHeaders" || m == "postUrl") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        n->web_url = ctx.arg_as_string(0, std::string());
        n->web_data.clear();
        n->web_mime.clear();
        // ── S101 WEBVIEW-ASSET-RENDER LAW ─────────────────────────────────
        // file:///android_asset/<path> and file:///android_res/<path> URLs
        // ARE local documents: the APK asset tree is the local document
        // store (AOSP AssetManager law). The legacy law recorded the URL
        // alone ("bodies are not fetched") and every WebView-UI corpus app
        // rendered its honest empty placeholder → the L0 blank family
        // (klondike/tri.peaks/blackjack/kingpong/accelerace/counting/memory,
        // fresh S101 census: 7 titles whose ENTIRE UI is a WebView).
        // Read the entry through the canonical ResourceRuntime parser and
        // run the SAME F-085 HTML→visible-text extraction as loadData —
        // one document pipeline, one contract. No content fabrication:
        // a missing asset is recorded, never invented. Network URLs keep
        // the placeholder law (a WebView fetch stack is WEB-001 DESIGNED).
        {
            static const char* kAssetPrefix = "file:///android_asset/";
            static const char* kResPrefix = "file:///android_res/";
            std::string entry;
            if (n->web_url.rfind(kAssetPrefix, 0) == 0)
                entry = "assets/" + n->web_url.substr(strlen(kAssetPrefix));
            else if (n->web_url.rfind(kResPrefix, 0) == 0)
                entry = n->web_url.substr(strlen(kResPrefix));
            if (!entry.empty()) {
                size_t q = entry.find_first_of("?#");
                if (q != std::string::npos) entry.erase(q);
                std::string apk_path_wv;
                if (auto* act = registry_ ? registry_->find_as<ActivityShadow>()
                                          : nullptr)
                    apk_path_wv = act->apk_path();
                if (!apk_path_wv.empty() &&
                    resources::ResourceRuntime::instance().ensure_loaded(apk_path_wv)) {
                    auto bytes = resources::ResourceRuntime::instance()
                                     .apk()
                                     .extract_entry_cached(entry);
                    if (!bytes.empty()) {
                        std::string html(bytes.begin(), bytes.end());
                        n->web_data = html;
                        n->web_mime = "text/html";
                        // S109 WEBVIEW-ENGINE: the document goes to the REAL
                        // execution subsystem (parse → DOM → scripts →
                        // canvas). The HTML→text pass below is only the
                        // fallback when engine construction fails.
                        auto eng = wv_engine(ctx.receiver_id);
                        std::string doc_url = entry;   // "assets/..." — relative-resolution base
                        if (eng->load_document(doc_url, html, apk_path_wv)) {
                            n->text.clear();  // engine owns the surface now
                            std::cerr << "[WV-LOAD] loadUrl → engine ok: view=o"
                                      << ctx.receiver_id << " doc=" << doc_url
                                      << " bytes=" << html.size() << std::endl;
                        } else {
                            n->text = webview_html_to_text(html);
                            std::cerr << "[F085-WV] loadUrl engine FAILED — honest "
                                         "text fallback: webview=o" << ctx.receiver_id
                                      << std::endl;
                        }
                        n->num_lines = 0;
                    } else {
                        std::cerr << "[F085-WV] loadUrl asset MISSING (honest"
                                     " placeholder): webview=o"
                                  << ctx.receiver_id << " entry=" << entry
                                  << std::endl;
                    }
                }
            }
        }
        // ── S133 WEB-001 NETWORK DOCUMENT LAW ─────────────────────────────
        // AOSP WebView.loadUrl loads http(s) documents over the network
        // stack; the honest-placeholder law above held only while this
        // runtime had no fetch path for the TOP-LEVEL document (JS fetch()
        // and java.net already reach the network; asset/res documents load
        // through the engine). The S100 NET-001 client (mininet::http_get —
        // OpenSSL TLS, redirect following, chunked, timeouts) is the
        // EXISTING substrate: reused here as the document fetch. Chain:
        // loadUrl(url) → http_get → status/content-type gate →
        // WebViewEngine::load_document(final_url, body). The FINAL url (post
        // redirects) becomes the document base so relative resource refs
        // resolve against it (RFC 3986 §5). Failures keep the honest
        // placeholder — no content fabrication, network errors recorded.
        {
            const std::string& u = n->web_url;
            bool is_http = u.rfind("http://", 0) == 0 || u.rfind("https://", 0) == 0;
            // data:/about:/javascript: and unknown schemes keep the old law.
            if (is_http) {
                auto t0 = std::chrono::steady_clock::now();
                mininet::HttpResponse hr = mininet::http_get(u, 5, 20000);
                auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::steady_clock::now() - t0).count();
                std::string ctype;
                hr.header("content-type", ctype);
                std::cerr << "[WEB-001] GET " << u << " status=" << hr.status
                          << " redirects=" << hr.redirect_count
                          << " final=\"" << hr.final_url << "\""
                          << " bytes=" << hr.body.size()
                          << " type=" << ctype
                          << " ms=" << ms
                          << (hr.error.empty() ? "" : (" err=" + hr.error))
                          << std::endl;
                bool html_like = ctype.empty() ||
                                 ctype.find("text/html") != std::string::npos ||
                                 ctype.find("application/xhtml") != std::string::npos ||
                                 ctype.find("text/plain") != std::string::npos;
                if (hr.ok() && html_like && !hr.body.empty()) {
                    // The post-redirect URL is the document base (relative
                    // resolution law); the WebView node records it too.
                    if (!hr.final_url.empty()) n->web_url = hr.final_url;
                    std::string apk_path_wv;
                    if (auto* act = registry_ ? registry_->find_as<ActivityShadow>()
                                              : nullptr)
                        apk_path_wv = act->apk_path();
                    auto eng = wv_engine(ctx.receiver_id);
                    if (eng && eng->load_document(n->web_url, hr.body, apk_path_wv)) {
                        n->web_data = hr.body;
                        n->web_mime = "text/html";
                        n->text.clear();
                        n->num_lines = 0;
                        layout_dirty = true;
                        std::cerr << "[WEB-001] loadUrl → engine ok: view=o"
                                  << ctx.receiver_id << " base=" << n->web_url
                                  << " bytes=" << hr.body.size() << std::endl;
                        return CallResult::handled_void();
                    }
                    std::cerr << "[WEB-001] engine FAILED — honest text fallback"
                              << std::endl;
                    n->text = webview_html_to_text(hr.body);
                    n->num_lines = 0;
                    layout_dirty = true;
                    return CallResult::handled_void();
                }
                // Fetch failed or non-HTML payload: keep the honest
                // placeholder (old law) and record WHY.
                std::cerr << "[WEB-001] network document NOT loaded — status="
                          << hr.status << " html_like=" << html_like
                          << " err=" << hr.error << std::endl;
            }
        }
        // Generic render law (unchanged for non-http schemes and failures):
        // the node renders its honest placeholder via the standard path.
        layout_dirty = true;
        std::cerr << "[F085-WV] loadUrl/postUrl: webview=o" << ctx.receiver_id
                  << " url=\"" << n->web_url.substr(0, 80) << "\"" << std::endl;
        return CallResult::handled_void();
    }
    if (m == "loadData" || m == "loadDataWithBaseURL") {
        auto* n = get_or_create_node(ctx.receiver_id, ctx.receiver_class.empty() ? ctx.class_name : ctx.receiver_class);
        // loadData(data, mimeType, encoding) — data at arg 0.
        // loadDataWithBaseURL(baseUrl, data, mimeType, encoding, historyUrl)
        // — data at arg 1.
        bool with_base = (m == "loadDataWithBaseURL");
        std::string base = with_base ? ctx.arg_as_string(0, std::string()) : std::string();
        std::string data = ctx.arg_as_string(with_base ? 1 : 0, std::string());
        std::string mime = ctx.arg_as_string(with_base ? 2 : 1, std::string());
        n->web_url = base;
        n->web_data = data;
        n->web_mime = mime;
        // Render law: extract visible text (generic HTML→text) into the
        // node text so the standard pipeline paints the document body.
        // S109 WEBVIEW-ENGINE: route loadData documents through the real
        // execution subsystem (same law as loadUrl assets).
        {
            std::string doc_url = base.empty() ? "assets/_loaddata_.html" : base;
            auto eng = wv_engine(ctx.receiver_id);
            std::string apk_wv2;
            if (auto* act = registry_ ? registry_->find_as<ActivityShadow>() : nullptr)
                apk_wv2 = act->apk_path();
            if (eng->load_document(doc_url, data, apk_wv2)) {
                n->text.clear();
                std::cerr << "[WV-LOAD] loadData → engine ok: view=o" << ctx.receiver_id
                          << " base=" << doc_url << " bytes=" << data.size() << std::endl;
            } else {
                n->text = webview_html_to_text(data);
            }
        }
        n->num_lines = 0;  // let the layout pass recount
        layout_dirty = true;
        std::cerr << "[F085-WV] loadData: webview=o" << ctx.receiver_id
                  << " mime=" << (mime.empty() ? "text/html" : mime)
                  << " bytes=" << data.size()
                  << " text_chars=" << n->text.size() << std::endl;
        return CallResult::handled_void();
    }
    if (m == "getUrl") {
        const ViewNode* n = find_node(ctx.receiver_id);
        return CallResult::handled_string(n ? n->web_url : std::string());
    }
    if (m == "getTitle") {
        // F-NEW-875 (S39, #599): WebView.getTitle answers ONLY for a real
        // view node (the WebView document title). A receiver with NO node
        // — e.g. an Activity object that reached this catch-all through
        // the C013 superclass walk on an R8-renamed appcompat class
        // (CPU Stats Le/i) — must fall through (not_handled) so the walk
        // CONTINUES to android/app/Activity and ActivityShadow.getTitle
        // answers with the loaded manifest label (AOSP Activity.getTitle
        // → mTitle). The old unconditional answer returned "" for every
        // such receiver and swallowed the Activity title chain.
        const ViewNode* n = find_node(ctx.receiver_id);
        if (n) return CallResult::handled_string(n->web_title);
        return CallResult::not_handled();
    }
    if (m == "canGoBack" || m == "canGoForward") {
        // ── S289 (WebView.java canGoBack/canGoForward): answered from the
        // engine's real back-forward list. Before this the answer was a
        // hardcoded false, so every app's
        // `if (webView.canGoBack()) webView.goBack();` back law was dead.
        auto eng = webview::WebViewRegistry::instance().find(ctx.receiver_id);
        const bool can = eng && (m == "canGoBack" ? eng->can_go_back()
                                                  : eng->can_go_forward());
        std::cerr << "[S289-WV-BACK] " << m << " -> " << (can ? "true" : "false")
                  << " view=o" << ctx.receiver_id << std::endl;
        return CallResult::handled_bool(can);
    }
    if (m == "goBack" || m == "goForward") {
        // ── S289: the traversal itself. goBack()/goForward() re-load the
        // entry WITHOUT pushing a new one; a false return means the list
        // was empty and NOTHING navigated (WebView.java contract).
        auto eng = webview::WebViewRegistry::instance().find(ctx.receiver_id);
        const bool ok = eng && (m == "goBack" ? eng->go_back()
                                              : eng->go_forward());
        if (ok) {
            if (auto* n2 = find_node(ctx.receiver_id)) {
                auto* nn = const_cast<ViewNode*>(n2);
                nn->web_url = "file:///android_asset/" + eng->document_url();
                nn->num_lines = 0;
            }
            layout_dirty = true;
        }
        std::cerr << "[S289-WV-BACK] " << m << " ok=" << (ok ? 1 : 0)
                  << " view=o" << ctx.receiver_id << std::endl;
        return CallResult::handled_void();
    }
    if (m == "clearHistory") {
        auto eng = webview::WebViewRegistry::instance().find(ctx.receiver_id);
        if (eng) eng->clear_history();
        return CallResult::handled_void();
    }
    if (m == "reload" ||
        m == "stopLoading" || m == "onPause" || m == "onResume" ||
        m == "clearCache" || m == "clearFormData" ||
        m == "clearSslPreferences" || m == "freeMemory" ||
        m == "saveState" || m == "restoreState" ||
        m == "addJavascriptInterface" || m == "removeJavascriptInterface" ||
        m == "pageDown" || m == "pageUp" || m == "zoomIn" || m == "zoomOut" ||
        m == "setNetworkAvailable" || m == "findAll" || m == "findNext" ||
        m == "clearView" || m == "destroy") {
        // Navigation/session calls: honest no-ops in a single-document
        // model. saveState returns null (no Bundle) via handled_void —
        // callers that assign the result to a Bundle field keep null,
        // which is the truthful state.
        return CallResult::handled_void();
    }
    if (m == "evaluateJavascript") {
        // ── ADDITIONAL-AUDIT P1-11 (evaluateJavascript routing law) ─────
        // The runtime SHIPS a real WebView/QuickJS execution subsystem
        // (S109 WebViewEngine) — the old "no JS engine" silent drop is
        // WRONG for every WebView that has a loaded document. The script
        // evaluates in the page's global scope (DOM/canvas mutations
        // surface on the next frame render — the walk re-composites the
        // engine surface every frame); the ValueCallback receives the
        // JSON-encoded result via the engine's pending-callback drain
        // (shadow-recorded, DEX-invoked — the Room/Thread split law).
        // An explicit BLOCKED diagnostic (never a silent drop) is emitted
        // when no engine/document exists on this WebView.
        const std::string script = ctx.arg_as_string(0);
        const uint32_t cb_oid =
            ctx.args.size() >= 2 && ctx.args[1].kind == CallContext::Arg::Kind::OBJECT
                ? ctx.args[1].object_id : 0;
        auto eng = webview::WebViewRegistry::instance().find(ctx.receiver_id);
        const bool has_document = [&]{
            const ViewNode* wn = find_node(ctx.receiver_id);
            return wn && (!wn->web_data.empty() || !wn->web_url.empty());
        }();
        if (!eng && !has_document) {
            std::cerr << "[P1-11-WV] evaluateJavascript BLOCKED on view="
                      << ctx.receiver_id
                      << " : no WebViewEngine document loaded"
                      << " (explicit unsupported frontier — script length "
                      << script.size() << ")" << std::endl;
            return CallResult::handled_void();
        }
        if (!eng) eng = webview::WebViewRegistry::instance().create(ctx.receiver_id);
        std::string json_result, err;
        const bool ok =
            eng->evaluate_javascript(script, &json_result, &err);
        if (ok) {
            std::cerr << "[P1-11-WV] evaluateJavascript executed on view="
                      << ctx.receiver_id << " script_len=" << script.size()
                      << " result_len=" << json_result.size() << std::endl;
        } else {
            // WebView contract: a JS exception still invokes the callback
            // — with the literal "null".
            std::cerr << "[P1-11-WV] evaluateJavascript script exception on view="
                      << ctx.receiver_id << " : " << err
                      << " — callback receives null" << std::endl;
            json_result = "null";
        }
        if (cb_oid != 0) {
            record_pending_js_callback(cb_oid, json_result);
            std::cerr << "[P1-11-WV] ValueCallback recorded (oid=" << cb_oid
                      << ") for engine drain" << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "setWebContentsDebuggingEnabled") {
        return CallResult::handled_void();
    }

    if (m == "onMeasure" || m == "onLayout" || m == "onDraw" ||
        m == "onTouchEvent" || m == "onAttachedToWindow" ||
        m == "onDetachedFromWindow") {
        // F-NEW-328 NOTE (CONT-56): the framework LinearLayout.onMeasure
        // SUPER call from a DEX subclass (the appcompat AppBarLayout
        // family) is served by the S109 ROOT-042 bridge law in
        // bridge_to_api (dalvik_engine.cpp), which claims LinearLayout/
        // FrameLayout/... onMeasure BEFORE any shadow dispatch — the
        // investigation proved a ViewShadow-level law here is DEAD CODE
        // for that path. The AOSP-faithful fix lives at the S109 sites
        // (the lp-aware child_spec + the orientation self-size law).
        return CallResult::handled_void();
    }
    if (m == "toString") {
        // EXP-094 (CM-018): Only claim toString for objects that are actually
        // registered View nodes. Previously this returned the literal "View"
        // for ANY dispatch that reached ViewShadow — including the
        // view_parents fallback in bridge_to_api, which tries
        // "Landroid/view/View;" for EVERY unhandled method. That made
        // StringBuilder.toString() return "View", poisoning every string
        // concatenation in the app (Object→toString silent false success).
        const ViewNode* n = (ctx.receiver_id != 0) ? find_node(ctx.receiver_id) : nullptr;
        if (n != nullptr) {
            // Per AOSP View.toString(): "android.view.View{<hex> ...}" debug
            // string. We return the class-desc debug form for registered nodes.
            return CallResult::handled_string(
                (n->class_desc.empty() ? std::string("View") : n->class_desc) +
                "{" + std::to_string(ctx.receiver_id) + "}");
        }
        return CallResult::not_handled();
    }
    if (m == "equals") {
        // M3 FINDING-013 companion (receiver-domain law, EXP-094 CM-018
        // class): identity-equals claimed for ANY receiver that reached
        // ViewShadow. Two STRING CONSTANTS both carry heap id 0 →
        // 0 == 0 → "androidx.lifecycle.p".equals("M1.i") == TRUE →
        // Kotlin Intrinsics.throwNpe's stack-walk never matched its exit
        // condition → aget AIOOBE at trace end → swallowed cascade →
        // dooz white screen. Law: ViewShadow answers equals/hashCode only
        // for receivers that are REAL view nodes (Object.equals is
        // identity everywhere else, handled by the engine's lawful path).
        const ViewNode* n =
            (ctx.receiver_id != 0) ? find_node(ctx.receiver_id) : nullptr;
        if (n == nullptr) return CallResult::not_handled();
        uint32_t other = ctx.arg_as_object(0, 0);
        return CallResult::handled_bool(other == ctx.receiver_id);
    }
    if (m == "hashCode") {
        const ViewNode* n =
            (ctx.receiver_id != 0) ? find_node(ctx.receiver_id) : nullptr;
        if (n == nullptr) return CallResult::not_handled();
        // ── F-M39-906 (M39 follow-up): UNIFIED IDENTITY HASH ────────────
        // OpenJDK View inherits Object.hashCode — ONE identity hash per
        // object for EVERY dispatch layer. This shadow previously answered
        // the RAW receiver id while the bridge arm answers the avalanche
        // mix (oid ^ 0x9E3779B9 …) — two authorities, two values for the
        // same view. A view keyed into one hash container through the
        // shadow path and probed through the bridge path (Compose applier
        // maps, snapshot sets) landed in different buckets → membership
        // misses → "committing a node that was not updated in the current
        // transaction" → dead composition (notepad/cpustats31 Compose
        // faces). Law: the SAME avalanche mix as the bridge hashCode arm —
        // one object, one hash, every layer.
        uint32_t x = ctx.receiver_id ^ 0x9E3779B9u;
        x ^= x >> 16; x *= 0x85EBCA6Bu;
        x ^= x >> 13; x *= 0xC2B2AE35u;
        x ^= x >> 16;
        return CallResult::handled_int(static_cast<int32_t>(x));
    }
    return CallResult::not_handled();
}

// ── S56 F-085: WebSettingsShadow — generic symmetric property bag ───────
// AOSP WebSettings is a set/get property contract. Law: for method "setX"
// store the value under "X"; for "getX" return the stored value (or the
// honest type default when never set). Known-value getters with real
// framework defaults (getUserAgentString) answer their AOSP default.
CallResult WebSettingsShadow::dispatch(const CallContext& ctx) {
    const std::string& m = ctx.method;
    auto& bag = props_[ctx.receiver_id];

    if (m.rfind("set", 0) == 0 && m.size() > 3) {
        std::string prop = m.substr(3);
        Prop p;
        switch (ctx.args.empty() ? CallContext::Arg::Kind::NULL_REF
                                 : ctx.args[0].kind) {
            case CallContext::Arg::Kind::BOOL:
                p.b = ctx.args[0].bool_val; break;
            case CallContext::Arg::Kind::INT:
                p.i = ctx.args[0].int_val; break;
            case CallContext::Arg::Kind::STRING:
                p.s = ctx.args[0].string_val; break;
            case CallContext::Arg::Kind::FLOAT:
                p.i = (int64_t)ctx.args[0].float_val; break;
            case CallContext::Arg::Kind::OBJECT:
                p.i = (int64_t)ctx.args[0].object_id; break;
            default:
                break;
        }
        bag[prop] = p;
        return CallResult::handled_void();
    }
    if (m.rfind("get", 0) == 0 && m.size() > 3) {
        std::string prop = m.substr(3);
        auto it = bag.find(prop);
        Prop p;
        if (it != bag.end()) p = it->second;
        else if (m == "getUserAgentString")
            p.s = "Mozilla/5.0 (Linux; Android " +
                  std::to_string(14) + ") AppleWebKit/537.36";
        // Descriptor decides the return kind: ()Z → bool, ()I/J → int,
        // ()Ljava/lang/String; → string, else void.
        const std::string& d = ctx.descriptor;
        if (d.size() >= 2 && d.compare(d.size() - 2, 2, ")Z") == 0)
            return CallResult::handled_bool(p.b);
        if (d.size() >= 3 && (d.compare(d.size() - 3, 3, ")I;") == 0 ||
                              d.compare(d.size() - 3, 3, ")J;") == 0))
            return CallResult::handled_int(static_cast<int32_t>(p.i));
        if (d.size() >= 4 && d.compare(d.size() - 4, 4, ")I;") == 0)
            return CallResult::handled_int(static_cast<int32_t>(p.i));
        if (d.find(")Ljava/lang/String;") != std::string::npos)
            return CallResult::handled_string(p.s);
        return CallResult::handled_void();
    }
    // LayoutAlgorithm/NightMode enum family (set/get pairs handled above);
    // anything else on WebSettings: honest not-handled → the bridge logs it.
    return CallResult::not_handled();
}

// ── S129 (R-NEW-426, CAP-INPUT-110): TouchDelegate ctor capture ──────────
// AOSP TouchDelegate.java ctor (android-14.0.0_r2):
//   public TouchDelegate(Rect bounds, View delegateView) {
//       mBounds = bounds;
//       mSlop = ViewConfiguration.get(delegateView.getContext())
//               .getScaledTouchSlop();
//       mSlopBounds = new Rect(bounds);
//       mSlopBounds.inset(-mSlop, -mSlop);
//       mDelegateView = delegateView;
//   }
// The bounds are "in local coordinates of the containing view" (ctor doc).
// The shadow records the raw bounds + delegate view on the TouchDelegate
// heap object; mSlopBounds is DERIVED at consultation time from the
// dispatcher's touch-slop config (21 px @420dpi — the same 8dp law as the
// View touch slop), so one config drives both.
CallResult TouchDelegateShadow::dispatch(const CallContext& ctx) {
    const std::string& m = ctx.method;
    if (m != "<init>") return CallResult::not_handled();
    // Arg conventions: the bridge's generic shadow dispatch carries the
    // receiver in ctx.receiver_id and ctx.args are the DECLARED parameters
    // — <init>(Rect, View) → args = [rect, view]. The direct-call form
    // (args[0] = self, as in engine-internal dispatches) is supported too.
    uint32_t self = ctx.has_receiver ? ctx.receiver_id : 0;
    size_t base = 0;
    if (self == 0 && ctx.args.size() >= 3) {
        self = ctx.args[0].object_id;
        base = 1;
    }
    if (self == 0 || ctx.args.size() < base + 2)
        return CallResult::not_handled();
    const uint32_t rect = ctx.args[base].object_id;
    const uint32_t view = ctx.args[base + 1].object_id;
    if (!heap_) return CallResult::handled_void();
    if (rect != 0) {
        int32_t l = 0, t = 0, r = 0, b = 0;
        heap_->get_object_int_field(rect, "left", l);
        heap_->get_object_int_field(rect, "top", t);
        heap_->get_object_int_field(rect, "right", r);
        heap_->get_object_int_field(rect, "bottom", b);
        heap_->set_object_int_field(self, "__bounds_l__", l);
        heap_->set_object_int_field(self, "__bounds_t__", t);
        heap_->set_object_int_field(self, "__bounds_r__", r);
        heap_->set_object_int_field(self, "__bounds_b__", b);
    }
    if (view != 0) {
        heap_->set_object_ref_field(self, "__delegate_view__", view,
                                    "Landroid/view/View;", "", false);
    }
    return CallResult::handled_void();
}


// ─────────────────────────────────────────────────────────────────────────
// S13 header split: the init() bodies relocated out-of-line from
// android_shadows.h (verified instruction-identical). Keeping them in the
// header forced every umbrella consumer to recompile them; out-of-line they
// compile once, here.
// ─────────────────────────────────────────────────────────────────────────
void ArchTaskExecutorShadow::init(HeapAllocator* heap) {
    heap_ = heap;
    if (heap_) {
        instance_id_ = heap_->get_or_create("Landroidx/arch/core/executor/ArchTaskExecutor;");
    }
}

void ThreadShadow::init(HeapAllocator* heap) {
    heap_ = heap;
    if (heap_) {
        // Allocate (or look up) the main Thread singleton up-front.
        // We do NOT cache the ID locally yet because get_or_create
        // is idempotent — every later call to currentThread() will
        // return the same heap object.
        main_thread_id_ = heap_->get_or_create("Ljava/lang/Thread;");
    }
}

void RuntimeShadow::init(HeapAllocator* heap) {
    heap_ = heap;
    // OpenJDK law: the singleton exists once, at class initialization.
    if (heap_) runtime_id_ = heap_->get_or_create("Ljava/lang/Runtime;");
}

void LooperShadow::init(HeapAllocator* heap) {
    heap_ = heap;
    if (heap_) {
        main_looper_id_ = heap_->get_or_create("Landroid/os/Looper;");
        // Also allocate the MessageQueue singleton referenced by getQueue.
        main_queue_id_  = heap_->get_or_create("Landroid/os/MessageQueue;");
    }
}

void HandlerShadow::init(HeapAllocator* heap) {
    heap_ = heap;
    if (heap_) {
        main_handler_id_ = heap_->get_or_create("Landroid/os/Handler;");
    }
}
}} // namespace miniandroid::framework

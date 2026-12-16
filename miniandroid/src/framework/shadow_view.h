// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S14 (Issue #612 android_shadows.h decomposition) — narrow Shadow-cluster
// header, split VERBATIM from android_shadows.h (3326 lines). The umbrella
// remains as the compatibility include; NEW code includes the narrowest
// header it uses. Class definitions are byte-identical to the pre-split file.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_VIEW_H
#define MINIANDROID_FRAMEWORK_SHADOW_VIEW_H

#include "shadow_types.h"
#include "adapter_scrap_bin.h"  // F-S231-A: RecycleBin scrap contract (re-export)
#include "styled_spans.h"  // F-NEW-887 (S44): the styled-span records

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
namespace miniandroid { namespace webview { class WebViewEngine; } }

namespace miniandroid { namespace framework {


// F-NEW-267 (CONT-61): set by the engine while a materialized MotionEvent is
// being dispatched into a DEX touch override — gates the shadow-side
// [TOUCHWIN-SIZE] probe (what the compose pointer-input filter dispatch saw).
extern std::atomic<bool> g_touch_window_active;
// S129 (R-NEW-426, CAP-INPUT-110): TouchDelegate ctor capture.
// AOSP TouchDelegate.java ctor: TouchDelegate(Rect bounds, View delegateView)
// — mBounds = bounds; mSlop = ViewConfiguration touch slop;
// mSlopBounds = mBounds inset(-mSlop, -mSlop); mDelegateView = delegateView.
// The shadow records (bounds, delegate view) on the heap object; the
// View.setTouchDelegate bridge (ViewShadow) copies them onto the owning
// ViewNode and the TouchDispatcher applies the onTouchEvent law
// (View.java L17060-17064: delegate consulted BEFORE the clickable switch).
class TouchDelegateShadow : public Shadow {
public:
    std::string name() const override { return "TouchDelegateShadow"; }
    bool handles_class(const std::string& class_name) const override {
        return class_name == "Landroid/view/TouchDelegate;";
    }
    CallResult dispatch(const CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override {
        return {"<init>"};
    }
};

class ViewShadow : public Shadow {
public:
    // ── F-062: compose saveable-id anchor key ───────────────────────────
    // The APK's own R.id.compose_view_saveable_id_tag value, captured
    // NAME-BASED from the app DEX (execute_sget*) — no hardcoded resource
    // id. Consumed by the getTag decor-anchor law (android_shadows.cpp).
    static void record_compose_saveable_id_key(int32_t k) {
        compose_saveable_id_key_.store(k, std::memory_order_relaxed);
    }
    static int32_t compose_saveable_id_key() {
        return compose_saveable_id_key_.load(std::memory_order_relaxed);
    }

    struct ViewNode {
        // ── ADDITIONAL-AUDIT P1-10 (text-color provenance law) ──────────
        // Provenance of `text_color` (replaces the M3-007b value-based
        // black heuristic):
        //   TEXT_COLOR_STYLE_RESOLVED — set from android:textColor/style
        //   TEXT_COLOR_EXPLICIT_RUNTIME — set by TextView.setTextColor(int)
        //   (AOSP law: an explicit runtime color ALWAYS wins)
        //   0/UNSET — renderer default (near-black), not app state
        static const uint8_t TEXT_COLOR_STYLE_RESOLVED = 1;
        static const uint8_t TEXT_COLOR_EXPLICIT_RUNTIME = 2;
        uint8_t text_color_provenance = 0;
        // ── ADDITIONAL-AUDIT P1-2 (canonical image-setter state) ────────
        // One canonical Drawable/Image state for EVERY programmatic image
        // setter (setImageBitmap/setImageDrawable/setImageIcon/setImageURI
        // join setImageResource). image_uri carries the raw URI/path
        // argument for evidence; the BLOCKED counter is the honest frontier
        // when a setter's argument could not reach the real pipeline.
        uint32_t image_bitmap_object = 0;   // heap oid of a Bitmap arg
        uint32_t image_drawable_object = 0; // heap oid of a Drawable arg
        std::string image_uri;              // setImageURI raw argument
        uint32_t image_blocked_events = 0;  // bounded BLOCKED-evidence count
        // SECONDARY CAMPAIGN V6: bounded count of getContext() calls that
        // answered via the NEVER-NULL activity fallback because the
        // constructor-captured Context was MISSING (observable identity
        // event — silent fallbacks are forbidden by the audit).
        uint32_t fallback_ctx_events = 0;
        uint32_t view_id = 0;
        uint32_t parent_id = 0;
        std::vector<uint32_t> children;
        int32_t android_view_id = 0;     // View.getId() value
        // S28 ViewStub.inflate law: the stub's android:layout resource id,
        // captured at inflation time (0 = not a stub / not declared).
        // ViewStub.inflate() re-inflates THIS layout into the stub's parent
        // (AOSP ViewStub.replaceSelfWithRoot law) — a stub with no stored
        // layout inflates to null exactly like a stub with no android:layout
        // attr throws on real Android.
        uint32_t stub_layout_resid = 0;
        std::string class_desc;
        // F-NEW-309: the inflation-time generated LayoutParams — the
        // parent container's OWN LayoutParams subclass, constructed by its
        // real DEX (Context, AttributeSet) ctor from this child's XML attrs
        // (AOSP ViewGroup.generateLayoutParams law). 0 = not generated
        // (ROOT-055 falls back to the semantic parent-type materialization).
        uint32_t layout_params_object = 0;
        std::string layout_params_class;
        // Layout params (semantic only — no real Measure/Layout pass).
        int width  = -1;  // MATCH_PARENT = -1, WRAP_CONTENT = -2
        int height = -1;
        int x = 0, y = 0;
        // Common properties used by Android code paths.
        std::string text;     // TextView.getText()
        std::string hint;     // TextView.getHint() / EditText hint (EXP-065)
        // A-R5 (S211): View.setContentDescription capture (roadmap §39 AK —
        // before this field `contentDescription` had ZERO hits in the whole
        // runtime: never captured on ViewNode, never exported in view_tree).
        std::string content_desc;
        // F-NEW-887 (S44 re-derivation, #599): the styled-span records
        // captured by TextView.setText when the CharSequence is a STYLED
        // Spanned (Html.fromHtml's answer, or an SSB after setSpan).
        // Byte ranges index this node's `text` (UTF-8). REPLACE semantics:
        // every plain (non-styled) setText clears them — the draw path
        // paints them word-aligned with their own face/weight/color
        // (runtime/execution_engine.cpp) and the theme link ink resolves
        // textColorLink (0x0101009b) -> colorAccent (0x01010435).
        std::vector<text::StyledSpan> styled_spans;
        // EXP-071: Context — set during View creation (constructor receives Context).
        // When getContext() is called on this View, return this object_id.
        // In real Android, Views store the Context passed to their constructor.
        // We store it so getParentActivity() can find the Activity via
        // getView().getContext() instanceof Activity.
        uint32_t context_object_id = 0;  // The Context (Activity) that created this View
        // UC009: AOSP View.mAttachInfo equivalence — set when the tree attaches
        // to the window (dispatchAttachedToWindow), cleared on detach.
        // Compose's AbstractComposeView chain checks View.isAttachedToWindow()
        // during ensureCompositionCreated; without this state the composition
        // bails out and ComposeView keeps children=0 forever.
        bool attached_to_window = false;
        // GP S224 (#583): TRUE when the class EXISTS in the app DEX but its
        // constructor failed/was missing — the node must never be reported
        // as a successfully constructed app view (AOSP InflateException
        // semantics; the XML subtree under it was aborted at inflation).
        bool construction_failed = false;
        // MASTER CAMPAIGN FIX (F8 default-onMeasure law, View.java):
        // TRUE when this node's class chain does NOT override onMeasure up
        // to a framework content class — the AOSP DEFAULT View.onMeasure
        // then applies: setMeasuredDimension(getDefaultSize(...)) where
        // getDefaultSize returns specSize for AT_MOST/EXACTLY (i.e. the
        // parent-available size, NOT the content size). Computed by the DEX
        // engine at constructor time (dex-report-backed override query) and
        // consumed by the measure pass for leaf nodes with no text/image
        // content source. Evidence: org.billthefarmer.scope v140 measured
        // its plain custom Views (Scope/YScale/XScale/Unit) at 0x0/0x1920.
        bool aosp_default_measure = false;
        // MASTER CAMPAIGN FIX (F10 real-DEX onMeasure): TRUE when the DEX
        // chain DOES override onMeasure — the runtime must EXECUTE the
        // app's onMeasure bytecode (via the engine hook) instead of the
        // content model or the default law. Capture fields for the
        // setMeasuredDimension shadow dispatch during that execution:
        bool overrides_on_measure = false;
        // S122 (R-NEW-417): TRUE when the DEX chain overrides onTouchEvent —
        // AOSP View.dispatchTouchEvent delivers to ANY view under the point
        // whose class handles touches itself (game boards, custom controls);
        // the touchable gate must include this, else the whole custom-view
        // game family is tap-dead (klondike GameView evidence).
        bool overrides_touch_event = false;
        // F-NEW-267 (CONT-61): tri-state probe cache for the dispatchTouchEvent
        // override law. -1 = not probed yet (lazy DEX probe through the
        // engine's class-chain walk on first touchable query); 0/1 = answer.
        // AOSP View/ViewGroup law: a view whose class chain OVERRIDES
        // dispatchTouchEvent IS a touch target — the override IS the input
        // entry (compose AndroidComposeView.dispatchTouchEvent runs the whole
        // compose hit-test internally; dooz v23 measured: Lt4; override,
        // size=249). Programmatic views (compose hosts are created from DEX
        // code, not inflation) never crossed the run_custom_view_constructor
        // capture — the lazy probe covers every construction path. mutable:
        // the touchable gate takes the node by const-ref.
        mutable int8_t overrides_dispatch_touch_event = -1;
        // S128 (R-NEW-424, CAP-INPUT-100): TRUE when the DEX chain overrides
        // ViewGroup.onInterceptTouchEvent — AOSP ViewGroup.dispatchTouchEvent
        // asks every ViewGroup along the dispatch chain BEFORE the child gets
        // the event (DOWN: intercept-at-down retargets the gesture to the
        // ViewGroup itself; MOVE: mid-gesture interception CANCELs the child
        // target and retargets the parent — scrolling containers law).
        bool overrides_intercept_touch_event = false;
        // S129 (R-NEW-426, CAP-INPUT-110): TouchDelegate law (AOSP View.java
        // L17060-17064: View.onTouchEvent consults mTouchDelegate BEFORE the
        // clickable switch; TouchDelegate.java ctor: mSlopBounds =
        // mBounds inset by -touchSlop). Fields captured by the
        // TouchDelegateShadow ctor + View.setTouchDelegate bridge:
        // bounds are in the OWNING view's local coordinates (AOSP ctor doc:
        // "Bounds in local coordinates of the containing view"), the
        // dispatcher translates them by the owner's absolute origin.
        int32_t delegate_bounds_left = 0;
        int32_t delegate_bounds_top = 0;
        int32_t delegate_bounds_right = 0;
        int32_t delegate_bounds_bottom = 0;
        uint32_t touch_delegate_view = 0;  // delegate view id (0 = none)
        // S123 (R-NEW-419): TRUE when the DEX chain overrides onSizeChanged —
        // dispatched at the draw site with the node's laid-out pixel size
        // (AOSP View.setFrame law: size change → onSizeChanged BEFORE the
        // first onDraw; custom views build their draw geometry there).
        // last_size_w/h dedup: only re-dispatch when the size actually changed.
        bool overrides_on_size_changed = false;
        int last_size_w = -1, last_size_h = -1;
        int dex_measured_w = 0, dex_measured_h = 0;
        bool dex_measure_valid = false;
        // ── S27-W4 (the layout arm of the R-NEW-438 incomplete-emulation
        // law): set by the canonical measure pass when this node's DEX
        // onMeasure answer was judged an incomplete emulation and the
        // native container law took over (R-NEW-438 arm). The paired DEX
        // onLayout re-dispatch (R-NEW-466/R445) is the SAME unreliable
        // surface for that pass — MEASURED (flip w4_diag4): the real
        // androidx.ConstraintLayout.onLayout calls child.layout(0,0,0,0)
        // for EVERY child EVERY frame and the layout shadow faithfully
        // overwrites the canonical F-148 frames with 0x0, clipping the app
        // content out of the draw walk. dispatch_view_relayout consumes
        // this flag (skip the DEX onLayout when the canonical frame is
        // non-degenerate).
        bool dex_measure_takeover = false;
        // R-NEW-438 (S132): transient — set by the canonical measure law on
        // a 0dp+weight child measured under the AOSP AT_MOST wrap branch
        // (LinearLayout lp.width = WRAP_CONTENT restore-after law). The
        // child's resolve must answer its MEASURED content size, not re-apply
        // the XML 0dp through the lp shortcut (which would collapse the
        // wrap-measured button back to width 0).
        bool measure_weight_wrap = false;
        // F-096 (R-NEW-329 root, real-DEX measure+layout lifecycle law):
        // AOSP View lifecycle dispatches onMeasure/onLayout for EVERY view
        // — including PROGRAMMATICALLY-CREATED ViewGroup subclasses whose
        // DEX chain defines the override (e.g. androidx
        // AndroidComposeView: onMeasure → updateRootConstraints+measureOnly,
        // onLayout → measureAndLayout → root.place(0,0) → the ENTIRE
        // compose placement chain). The F10 hook fires only for
        // inflated-leaf views (overrides_on_measure is captured at the
        // inflate ctor hook), so programmatic compose views never ran
        // their placement → every LayoutNode stayed isPlaced=false → 0
        // canvas ops (the R-NEW-329 frontier). This flag marks the
        // one-time lifecycle dispatch per node (layout passes are
        // idempotent for the static-frame runs this runtime models; later
        // frames reuse the composed result).
        bool f096_lifecycle_done = false;
        // R-NEW-466 (CONT-11 W7, AOSP measure→layout pairing law):
        // View.java measure(): ANY onMeasure dispatch sets
        // PFLAG_LAYOUT_REQUIRED; the following View.layout() then runs
        // onLayout(changed, l,t,r,b) and clears it. The runtime re-measures
        // DEX views EVERY traversal (dispatch_custom_view_measure) but the
        // F-096 law dispatched onLayout ONCE per node — correct for static
        // frames, WRONG for hosts whose content tree changes after the
        // first layout (compose AndroidComposeView.onLayout →
        // measureAndLayout → root.place → markNodeAndSubtreeAsPlaced:
        // children materialized by RECOMPOSITION after the first layout
        // never got isPlaced=true → the draw walk skipped them → 0 canvas
        // ops, the dooz draw frontier). This flag is raised by every DEX
        // onMeasure dispatch and consumed by the layout traversal, which
        // re-dispatches onLayout until the pairing completes.
        bool dex_layout_required = false;
        // EXP-067: Image resource ID — set by ImageView.setImageResource(int)
        // The renderer can look up the drawable path via resource_drawable_paths_.
        int32_t image_resource_id = 0;
        std::string image_drawable_path;  // resolved APK asset path (e.g. "res/abc.webp")
        // G04 §4: SELECTED config density (raw ResTable_config form) of the
        // resolved drawable + its NATURAL pixel dims (probed from the encoded
        // image). BitmapFactory law: displayed/intrinsic size =
        // natural × inTargetDensity/inDensity (DENSITY_NONE → natural).
        uint16_t src_density = 0;         // selected config density of src drawable
        uint16_t bg_drawable_density = 0; // selected config density of bg drawable
        int src_w = 0, src_h = 0;         // natural encoded dims (0 = unknown)
        // EXP-074: Text resource ID — set by TextView.setText(int resid).
        // When non-zero, the renderer resolves it via the ARSC string table.
        int32_t text_resource_id = 0;
        bool clickable = false;
        bool enabled = true;
        int visibility = 0;  // VISIBLE=0, INVISIBLE=4, GONE=8
        // S83-GFX-BASE §19: ImageView scale type (AOSP ScaleType ordinals:
        // matrix 0, fitXY 1, fitStart 2, fitCenter 3, fitEnd 4, center 5,
        // centerCrop 6, centerInside 7). FIT_CENTER = AOSP default.
        int scale_type = 3;
        // ── S55 F-082: ViewAnimator displayed-child model ────────────────
        // AOSP ViewAnimator.java mWhichChild: which child of a
        // ViewAnimator/ViewSwitcher/ViewFlipper is the displayed one.
        // Inflated trees start at 0 (ViewAnimator.initView → showOnly(0);
        // the inflater's G10 FIX-G10-002b law mirrors this by marking
        // children ≥1 GONE). setDisplayedChild/showNext/showPrevious
        // mutate this state and re-apply the showOnly visibility walk.
        int displayed_child = 0;
        // ── S56 F-085: WebView content model ─────────────────────────────
        // AOSP WebView.java stores the loaded document and renders it via
        // chromium. This engine's generic WebView content model: the load
        // family (loadUrl/loadData/loadDataWithBaseURL/postUrl) stores the
        // document verbatim; the render law extracts visible text (generic
        // HTML→text — NO app-specific markdown handling) into `text` so
        // the standard text pipeline paints it. WebView-family nodes only.
        std::string web_url;      // last loadUrl/postUrl target (or baseURL)
        std::string web_data;     // last loadData*/raw document (HTML/URL body)
        std::string web_mime;     // loadData mimeType, empty for loadUrl
        std::string web_title;    // <title> if the document carried one
        // ── G06 §5: view state model (View.java view-flag laws) ─────────
        // pressed: set by the TouchDispatcher per the View.onTouchEvent law
        // (DOWN non-scrolling → setPressed(true); UP → UnsetPressedState
        // posted at PRESSED_STATE_DURATION; CANCEL/move-outside → cleared).
        // Drives state-list background re-resolution at draw time.
        bool pressed = false;
        bool long_clickable = false;     // View.setLongClickable / listener
        bool focusable = false;          // View.setFocusable
        bool focusable_in_touch_mode = false;  // View.setFocusableInTouchMode
        bool focused = false;            // requestFocus result
        bool selected = false;           // View.setSelected
        bool activated = false;          // W20-K (S237-WS9): View.setActivated
        bool hovered = false;            // W20-K (S237-WS9): View.setHovered
        // ── Issue #757 small-API gap family (wave-2/3 nitty sweep) ────────
        // Each field backs one setter that previously fell through to the
        // stub tail (REC-MISS silent no-op). Defaults follow AOSP:
        // setSaveEnabled(true) / setClipChildren(true) are the AOSP
        // constructor defaults; alignment/ime_options stay unset until set.
        bool all_caps = false;           // TextView.setAllCaps (draw-time law)
        bool save_enabled = true;        // View.setSaveEnabled (AOSP default)
        bool clip_children = true;       // ViewGroup.setClipChildren (default)
        int32_t text_alignment = -1;     // View.setTextAlignment (-1 = unset)
        int32_t ime_options = 0;         // EditText.setImeOptions (IME_NULL=0)
        int32_t paint_flags = 0;         // TextView.setPaintFlags (Paint.flags)
        uint32_t hint_text_color = 0;    // TextView.setHintTextColor (0=unset)
        uint32_t link_text_color = 0;    // TextView.setLinkTextColor (0=unset)
        std::string error_text;          // EditText.setError (state store)
        bool error_set = false;          // setError(null) clears → false
        // ── G06 §5: state-list background (StateListDrawable law) ────────
        // When the android:background drawable resolves to a <selector>
        // XML, the items are parsed once and the winning item is re-picked
        // per (pressed, enabled, selected) EVERY frame (DrawableContainer
        // law — the drawable reacts to drawableStateChanged).
        bool bg_state_list = false;
        bool bg_state_list_checked = false;  // lazy selector parse guard
        struct BgStateItem {
            // -1 = wildcard (state not declared on the item), 0/1 = required
            int state_pressed = -1;
            int state_enabled = -1;
            int state_selected = -1;
            // S106 (MG-022): android:state_checked — AOSP StateListDrawable
            // standard state (Checkable families: CheckBox/Switch/MenuItem).
            int state_checked = -1;
            // S127 (R-NEW-423 follow-up — framework ColorStateList files):
            // window_focused/activated participate in the framework
            // selector first-match law (primary_text_light declares
            // state_window_focused="false" and state_activated="true"
            // items); the DEFAULT view state is focused=true,
            // activated=false.
            int state_window_focused = -1;
            int state_activated = -1;
            // C9-18 (CODER 9): the remaining standard View states. Framework
            // selectors (btn_default family) declare state_focused / 
            // state_hovered items BEFORE the fallback item — without these
            // tri-states the focused item parsed as a wildcard and
            // first-match picked the WRONG variant for the default state.
            int state_focused = -1;
            int state_hovered = -1;
            uint32_t color = 0;           // android:color or shape solid
            bool has_color = false;
            // S127: android:color as a REFERENCE (@color/…, the aapt2
            // compiled form in framework ColorStateLists — e.g.
            // primary_text_light's default item = @color/
            // bright_foreground_light); resolved by the caller that owns
            // the ARSC router (resolve_framework_file_color).
            uint32_t color_ref_id = 0;
            std::string drawable_path;    // android:drawable file (may be empty)
            // C9-19 (CODER 9): android:drawable as a COMPILED reference —
            // aapt2 stores @drawable/x as Res_value REFERENCE (data = resid);
            // the raw "@drawable/x" string only survives for string forms.
            // The engine dereferences this id through the ARSC resolver.
            uint32_t drawable_ref_id = 0;
        };
        std::vector<BgStateItem> bg_state_items;
        // CAMPAIGN 013 B1: dialog window item/button routing. When
        // dialog_owner_obj != 0 this ViewNode belongs to a DialogShadow
        // window's decor tree and clicks route to the window's
        // DialogInterface$OnClickListener as onClick(dialog, which) —
        // NOT the standard View$OnClickListener.onClick(view) path.
        // dialog_which: item index (>=0) for list rows, or the AOSP button
        // code BUTTON_POSITIVE(-1)/NEGATIVE(-2)/NEUTRAL(-3) for buttons.
        uint32_t dialog_owner_obj = 0;
        int dialog_which = -100;
        // EXP-060: Listener storage — the heap object_id of the
        // OnClickListener (or 0 if none). When dispatchClick is called
        // the runtime invokes listener.onClick(this_view) via try_recursive_invoke.
        // ── M3 FINDING-011: AOSP View tag law (View.java mTag/mKeyedTags) ──
        // androidx ViewTree* helpers (ViewTreeLifecycleOwner,
        // ViewTreeViewModelStoreOwner, SavedStateHandleSupport) cache their
        // per-view owner objects via View.setTag(R.id.view_tree_*, owner)
        // and retrieve them with View.getTag(R.id.*) — the keyed-tag call is
        // their "is the owner already installed?" dedupe contract. A silent
        // no-op here re-creates the owner on EVERY access (observed: dooz
        // registers SavedStateHandlesProvider twice → its own
        // IllegalArgumentException → 10-exception cascade → white screen).
        // Values preserve heap object identity (androidx check-casts the
        // retrieved tag and invokes methods on it).
        struct TagValue {
            enum Kind { NONE = 0, OBJECT = 1, STRING = 2, INT = 3 } kind = NONE;
            uint32_t object_id = 0;
            std::string object_class;  // runtime class of a tagged object
            std::string string_val;    // STRING-kind payload
            int32_t int_val = 0;       // INT-kind payload
        };
        TagValue default_tag;                        // View.setTag(Object) / getTag()
        std::map<int32_t, TagValue> keyed_tags;      // View.setTag(int, Object) / getTag(int)
        // R-NEW-339: memoized per-view AutofillId heap object —
        // View.getAutofillId() returns the SAME object every call
        // (AOSP: assigned once in the View ctor, API 26+).
        uint32_t autofill_id_obj = 0;
        uint32_t click_listener_id = 0;
        std::string click_listener_class;  // DEX descriptor of the listener class
        uint32_t long_click_listener_id = 0;
        std::string long_click_listener_class;
        uint32_t touch_listener_id = 0;
        std::string touch_listener_class;
        // S130 MASS BATCH — listener family law (AOSP View/AdapterView/
        // CompoundButton listeners; stored object ids + DEX classes).
        uint32_t checked_listener_id = 0;          // CompoundButton.onCheckedChanged
        std::string checked_listener_class;
        uint32_t scroll_change_listener_id = 0;    // View.OnScrollChangeListener
        std::string scroll_change_listener_class;
        uint32_t item_click_listener_id = 0;       // AdapterView.OnItemClickListener
        std::string item_click_listener_class;
        // ── CONT-102 (F-NEW-432): AdapterView adapter identity (setAdapter
        // law). The engine's setAdapter intercept stores the adapter here;
        // getCount() delegates through it and the item-click dispatch
        // reads the same identity.
        uint32_t adapter_id = 0;                   // ListAdapter / SpinnerAdapter
        // ENG-116 (MW-008): a toolbar action view backing one options-menu
        // item — the tap dispatch routes to onOptionsItemSelected via
        // dispatch_options_menu_item (dalvik_engine_invoke.cpp).
        uint32_t menu_item_oid = 0;
        // ── F-NEW-877a/b (S41, #599): the overflow seat. A toolbar child
        // carrying overflow_menu_oid != 0 is the AOSP ActionMenuPresenter
        // overflow affordance (the kebab): its tap OPENS the overflow panel
        // (the click walk routes it to the engine's panel law), and the
        // draw walk paints the standard 3-dot glyph (the framework-res
        // ic_menu_moreoverflow table is the pinned S124 frontier — the
        // kebab geometry law paints it instead).
        uint32_t overflow_menu_oid = 0;
        std::string adapter_class;
        // ── F-NEW-650 (S235-1, #588 Games-g1 lane): AOSP ListView(Context,
        // AttributeSet) android:entries ctor law — the widget builds its
        // adapter INSIDE the constructor (no app setAdapter exists). The
        // inflater records the resolved array here; the engine's attach
        // wave synthesizes the S191-convention ArrayAdapter and runs the
        // ONE row materializer.
        std::vector<std::string> entries_items;
        // ── F-S231-B (#585 §5): GridView column contract — android:
        // numColumns / verticalSpacing / horizontalSpacing / columnWidth /
        // stretchMode. AOSP GridView.java laws: numColumns=-1 (default) =
        // AUTO_FIT (columns derived from columnWidth, 1 when no
        // columnWidth); columnWidth<=0 with AUTO_FIT stays 1 column
        // (vertical stack, the CONT-102 shape). stretchMode:
        //   0 = NO_STRETCH, 1 = STRETCH_COLUMN_WIDTH,
        //   2 = STRETCH_SPACING_WIDTH, 3 = STRETCH_SPACING_UNIFORM.
        // Structured PARTIAL diagnostic: items do NOT span multiple
        // columns on this runtime (GridView items never span in AOSP
        // either — span is GridLayout semantics; recorded so the
        // approximation is visible, not silent).
        int grid_num_columns = 0;      // 0 = unparsed (AOSP default -1/AUTO_FIT)
        int grid_column_width = 0;     // px; 0 = none
        int grid_v_spacing = 0;        // px
        int grid_h_spacing = 0;        // px
        int grid_stretch_mode = 0;     // GridView.STRETCH_*  (0..3)
        // ── LAYOUT-PIPE-001 (#606 D-wave): real GridLayout cells + RTL ──
        // layout_row / layout_column (-1 = UNDEFINED → AOSP auto-placement).
        // Spans default 1 (AOSP LayoutParams DEFAULT_SPAN = 1).
        int grid_row = -1, grid_col = -1;
        int grid_row_span = 1, grid_col_span = 1;
        // GridLayout columnCount / rowCount (-1 = UNDEFINED → the axis
        // derives the count: count = max(defined, maxIndex+span) per the
        // AOSP Axis.getCount law).
        int gl_col_count = -1, gl_row_count = -1;
        // layoutDirection: 0=ltr 1=rtl 2=inherit(default) 3=locale.
        // Resolution walk in measure_layout: inherit → parent's resolved
        // direction; root inherits → LTR (the Jellybean-MR1 compat law:
        // apps without android:supportsRtl stay LTR). locale → LTR on this
        // runtime (no locale service — honest, documented).
        int layout_dir = 2;
        int layout_dir_resolved = 0;
        // Directional-alias markers: the R-NEW-410 LTR normalization
        // (toEndOf→right_of, toStartOf→left_of, alignParentEnd→right,
        // alignParentStart→left, alignEnd→align_right, alignStart→align_left)
        // is now DIRECTIONAL — under a resolved RTL container these edges
        // mirror (AOSP RelativeLayout.LayoutParams.resolveLayoutDirection).
        bool rel_right_of_is_end = false, rel_left_of_is_start = false;
        bool rel_align_parent_right_is_end = false;
        bool rel_align_parent_left_is_start = false;
        bool rel_align_right_is_end = false, rel_align_left_is_start = false;
        uint32_t item_long_click_listener_id = 0;  // OnItemLongClickListener
        std::string item_long_click_listener_class;
        uint32_t item_selected_listener_id = 0;    // OnItemSelectedListener
        std::string item_selected_listener_class;
        uint32_t key_listener_id = 0;              // View.OnKeyListener
        std::string key_listener_class;
        // S18m app-campaign (Mancala #766 lane): TextView.
        // setOnEditorActionListener(OnEditorActionListener) — stored like
        // the other listener families; the --ime-submit stage dispatches
        // onEditorAction(view, IME_ACTION_DONE=6, null) through it.
        uint32_t editor_action_listener_id = 0;    // TextView.OnEditorActionListener
        std::string editor_action_listener_class;
        // S130: View.alpha (View.java mTransformationInfo mAlpha, 0..1 —
        // stored 0..255; renderer consumption is the recorded frontier).
        uint8_t alpha = 255;
        // S130: CompoundButton state (setChecked/toggle/isChecked law).
        bool checked = false;
        // S130 focusability reuses the 1174/1175 ViewNode law fields above.
        // S130: override captures (class_chain_defines_method, ctor law) for
        // computeScroll + onScrollChanged dispatch gates.
        bool overrides_compute_scroll = false;
        bool overrides_on_scroll_changed = false;
        // EXP-095 (CM-019): Layout params captured from
        // addView(view, LayoutHelper.createLinear/createFrame(params)).
        // Per AOSP ViewGroup.LayoutParams / MarginLayoutParams:
        //   lp_width/lp_height: -1 = MATCH_PARENT, -2 = WRAP_CONTENT,
        //                        positive = exact px (density=1 on this runtime).
        //   lp_gravity: AOSP Gravity bits (CENTER_VERTICAL=0x10, CENTER_HORIZONTAL=1,
        //               CENTER=0x11, TOP=0x30, LEFT=3, RIGHT=5, BOTTOM=0x50).
        //   margins in px.
        // Sentinel INT_MIN = "no LayoutParams seen" (fall back to defaults).
        int lp_width = INT_MIN;
        int lp_height = INT_MIN;
        int lp_gravity = 0;
        int lp_margin_left = 0, lp_margin_top = 0;
        int lp_margin_right = 0, lp_margin_bottom = 0;
        // EXP-095: View.setGravity text alignment (TextView).
        int text_gravity = 0;
        // EXP-095: LinearLayout orientation (0=HORIZONTAL, 1=VERTICAL).
        // -1 = unset (default VERTICAL per LinearLayout docs).
        int orientation = -1;
        // EXP-095 (CM-020): Background color from setBackgroundColor(int).
        // 0xFFFFFFFF white is the View default; 0 = unset.
        uint32_t bg_color = 0;
        // S82-GFX F-NEW-158: programmatic setBackgroundResource(resid).
        // AOSP View.java: resid → drawable INFLATED ONCE (mBackground),
        // painted every draw. bg_resource_path = resolved APK path (set at
        // render stage); the old code reused image_resource_id which
        // clobbered ImageView src ids and was never consulted for bg.
        uint32_t bg_resource_id = 0;
        std::string bg_resource_path;
        // EXP-095: ScrollView scrolling container marker (content laid out
        // inside, potentially taller than screen).
        bool is_scroll_container = false;
        // MG-123 (S98): View scroll offsets — View.java mScrollX/mScrollY.
        // scrollTo/scrollBy mutate them; CONTENT (children + onDraw) draws
        // offset by −scroll (applied in the draw walk's child pushes).
        int scroll_x = 0, scroll_y = 0;
        // MG-124..129 (S98): View transformation properties (View.java
        // mTransformationInfo). translationX/Y shift the rendered subtree
        // (live in the draw walk); scaleX/Y/rotation compose about
        // (pivotX,pivotY) — the property STATE + getter/setter law is
        // live here; the axis-aligned walk applies translation, while the
        // scale/rotation MATRIX application is the recorded frontier.
        float translation_x = 0, translation_y = 0;
        // F-NEW-419 (CONT-101 T6): AOSP View elevation Z-state —
        // setElevation records, getElevation answers the SAME value.
        // F-NEW-192 (CONT-123): the full Z-state family — translationZ is
        // the dynamic half (AOSP Z = elevation + translationZ, View.java
        // getZ()); animations (ViewPropertyAnimator, ObjectAnimator of Z)
        // drive translationZ, elevation is the static half.
        float elevation = 0;
        float translation_z = 0;
        float scale_x = 1.0f, scale_y = 1.0f;
        float rotation_deg = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f;
        // F-NEW-359: AOSP lazy-pivot contract (View.java mSetPivotX/Y) —
        // pivot defaults to the view CENTER until setPivotX/Y overrides;
        // without the flag a stored 0 cannot be told apart from unset.
        bool pivot_x_set = false, pivot_y_set = false;
        // EXP-098 (CM-027): RLottie animation frame RGBA buffer (rendered
        // by RLottieDecoder when setAnimation(R.raw.X, w, h) is called on
        // an RLottieImageView subclass). Stored as anim_w*anim_h*4 bytes
        // in scan order (R,G,B,A per pixel). When non-empty the renderer
        // draws these pixels at the view's bounds INSTEAD of the CM-022
        // placeholder.
        std::vector<uint8_t> anim_frame_rgba;
        int anim_w = 0;
        int anim_h = 0;
        int anim_total_frames = 0;  // total frames in the source animation
        int anim_current_frame = 0;  // current frame index for time-based playback
        // EXP-098 (CM-027): When setAnimation(R.raw.X, w, h) is observed
        // on an RLottieImageView, the engine stores the (raw_resid,
        // target_w, target_h) here. The render stage (which has access
        // to ApkParser) then resolves resid → APK path → JSON → rlottie
        // frame → RGBA buffer.
        int32_t anim_raw_resid = 0;
        int anim_target_w = 0;
        int anim_target_h = 0;
        bool anim_decode_attempted = false;  // avoid re-decoding on each frame

        // ===================================================================
        // UNIFIED_007: REAL inflation fields (set by resources::LayoutInflater
        // from AXML attributes; consumed by renderer + touch hit testing).
        // ===================================================================
        int padding_left = 0, padding_top = 0, padding_right = 0, padding_bottom = 0;
        float text_size_px = 0;          // 0 → renderer default
        // F-NEW-417/421 (CONT-101 T5): TextView line state. Defaults are
        // the AOSP TextView constructor constants (mMaxMode=LINES,
        // mMaximum=9999; mEllipsize=null). includeFontPadding already
        // exists below (G47 block) — the F-NEW-417 capture writes THAT
        // field. Consumed by the renderer's wrap/ellipsize draw law
        // (F-NEW-421).
        int max_lines = 9999;
        uint8_t ellipsize_mode = 0;  // 0=none 1=START 2=MIDDLE 3=END 4=MARQUEE
        uint32_t text_color = 0;         // 0 → renderer default (near-black)
        // M3 FIX-M3-005b: setTextColor(ColorStateList) heap object id — the
        // CSL default-color law resolves at draw time (0 = none captured).
        uint32_t text_color_state_object = 0;
        bool text_bold = false;
        bool text_italic = false;
        std::string bg_drawable_path;    // APK entry path of background drawable
        std::string fg_drawable_path;    // M3 F-005 FIX-B: foreground drawable
                                         // (View.setForeground — AOSP View.java
                                         // mForeground) — measured like src and
                                         // drawn over the content each frame.
        std::string src_drawable_path;   // APK entry path of ImageView src
        // F-142b (AOSP ImageView.java onMeasure L1141+ law): XML measure
        // caps — android:maxWidth/maxHeight (px, density-resolved at parse)
        // and android:adjustViewBounds. The wrap-content measure applies
        // them AFTER the density-scaled intrinsic size: min(max_*, desired)
        // with aspect-true rescale of the opposite axis. 0 = no cap.
        int  max_w = 0, max_h = 0;
        bool adjust_view_bounds = false;
        // F-053 (M9): GradientDrawable <shape> law — parsed ONCE at inflate
        // time by the live LayoutInflater from the bg .xml drawable (AOSP
        // GradientDrawable.inflate → GradientState). The render walk draws
        // solid/gradient fill + stroke ring with corner radii. Fields that
        // AOSP parses but no fixture exercises (ring/line kinds, dash) are
        // recorded honestly and reported DETECTED-NOT-EXERCISED.
        bool bg_shape_valid = false;     // bg drawable XML root was <shape>
        int bg_shape_kind = 0;           // GradientDrawable: 0 RECT, 1 OVAL, 2 LINE, 3 RING
        bool bg_shape_has_solid = false;
        uint32_t bg_shape_solid = 0;
        bool bg_shape_has_gradient = false;
        uint32_t bg_shape_grad_start = 0, bg_shape_grad_end = 0;
        int bg_shape_grad_angle = 0;     // degrees, AOSP law: multiple of 45
        float bg_shape_corner_radius = 0.0f;     // px @ device density
        float bg_shape_corner_tl = -1.0f;        // per-corner override (<0 = unset;
        float bg_shape_corner_tr = -1.0f;        //  AOSP GradientState cornerRadii)
        float bg_shape_corner_br = -1.0f;
        float bg_shape_corner_bl = -1.0f;
        bool bg_shape_has_stroke = false;
        float bg_shape_stroke_width = 0.0f;      // px
        uint32_t bg_shape_stroke_color = 0;
        // ── S83-GFX-BASE §14: VectorDrawable (parsed at inflate, painted at
        // draw by the F-053-adjacent vector law). One ViewNode carries the
        // whole vector: viewport + flattened path contours (group transforms
        // pre-applied), per-path fill/stroke state.
        struct VectorPathData {
            std::vector<std::vector<std::pair<float, float>>> contours;
            uint32_t fill_color = 0;       // ARGB
            bool has_fill = false;
            float fill_alpha = 1.0f;
            bool has_stroke = false;
            uint32_t stroke_color = 0;     // ARGB
            float stroke_width = 0.f;
            float stroke_alpha = 1.0f;
            int fill_type = 0;             // 0 winding, 1 even-odd
        };
        struct VectorDrawableData {
            float viewport_w = 0.f, viewport_h = 0.f;
            std::vector<VectorPathData> paths;
        };
        bool bg_vector_valid = false;
        VectorDrawableData bg_vector;
        bool bg_shape_has_dash = false;          // S83-B2 §14: dash strokes RENDER
        float bg_shape_dash_width = 0.0f;        //  (scanline dash law, f053 draw)
        float bg_shape_dash_gap = 0.0f;
        // ── S83-B2 §14: GradientDrawable RING state (AOSP GradientState).
        // innerRadius/thickness are px; ratio forms are "bounds dim / ratio"
        // (developer.android.com GradientDrawable law). <0 = unset.
        float bg_shape_inner_radius = -1.0f;
        float bg_shape_thickness = -1.0f;
        float bg_shape_inner_ratio = -1.0f;      // default 9.0 (AOSP doc law)
        float bg_shape_thick_ratio = -1.0f;      // default 9.0
        // ── S83-B2 §14: LayerDrawable (layer-list XML + code-level) law.
        // Items render bottom→top in DOCUMENT ORDER (AOSP LayerDrawable.draw).
        struct BgLayer {
            int left = 0, top = 0, right = 0, bottom = 0;   // setLayerInset px
            int kind = 0;              // 1 color, 2 shape, 3 bitmap/.9.png, 4 vector, 5 nested xml
            uint32_t color = 0;        // kind 1
            // shape state (kind 2) — GradientState subset
            int shape_kind = 0;
            bool shape_has_solid = false; uint32_t shape_solid = 0;
            bool shape_has_gradient = false; uint32_t shape_gs = 0, shape_ge = 0;
            int shape_ga = 0;
            float shape_radius = 0.0f;
            bool shape_has_stroke = false; float shape_sw = 0.0f; uint32_t shape_sc = 0;
            bool shape_has_dash = false; float shape_dw = 0.0f, shape_dg = 0.0f;
            float shape_inner_r = -1.0f, shape_thick = -1.0f;
            float shape_ir_ratio = -1.0f, shape_tk_ratio = -1.0f;
            // bitmap / nested xml / vector path (kinds 3/4/5)
            std::string path;
            // R-NEW-464 closeout: android:id on the <item> (AOSP
            // LayerDrawable.inflate → mChildren[i].mDrawable.setId(id) —
            // findDrawableByLayerId matches this id; 0 = not set).
            uint32_t layer_id = 0;
        };
        std::vector<BgLayer> bg_layers;         // XML layer-list items (document order)
        bool bg_layers_valid = false;
        // Code-level LayerDrawable children: heap object ids + insets
        // (captured at LayerDrawable.<init>(Drawable[]) / setLayerInset —
        // the same capture law F-NEW-158 established for ColorDrawable).
        struct CodeLayer {
            uint32_t drawable_obj = 0;
            int left = 0, top = 0, right = 0, bottom = 0;
        };
        std::vector<CodeLayer> bg_code_layers;
        bool bg_code_layers_valid = false;
        std::string onClick_handler;     // android:onClick method name (real DEX callback)
        int layout_weight = 0;           // LinearLayout weight
        // ── LAYOUT-GEOMETRY-002 (#713): the TableLayout column law inputs
        // (AOSP TableRow.java:95-99 + TableLayout.java Passes). XML seeded
        // by the inflater (layout_span / layout_column / stretchColumns /
        // shrinkColumns / collapseColumns), code seeded by TableRow
        // .LayoutParams(int column[, int span]) + TableLayout
        // .setColumnStretchable/setColumnShrinkable. Consumed by the
        // renderer's layout_children_table column law.
        int layout_span = 1;             // TableRow cell span (>= 1)
        int layout_column = -1;          // TableRow cell column (-1 = flow)
        bool tl_stretch_all = false;     // stretchColumns="*"
        std::vector<int> tl_stretch;     // stretchColumns spec (column ids)
        std::vector<int> tl_shrink;      // shrinkColumns spec
        std::vector<int> tl_collapse;    // collapseColumns spec
        // G04 §9: container weightSum (raw XML value; valid flag distinguishes
        // "declared 0" from "not declared" — AOSP mWeightSum law).
        float weight_sum = 0.0f;
        bool weight_sum_valid = false;
        int container_gravity = -1;      // android:gravity on container (-1 unset)
        int child_gravity = -1;          // android:layout_gravity on child
        bool gravity_set = false;
        bool bg_from_xml = false;        // background came from XML (color or drawable)
        int measured_left = 0, measured_top = 0;   // final geometry (measure/layout)
        int measured_width = 0, measured_height = 0;
        int measured_right = 0, measured_bottom = 0;
        // ── F-NEW-762 (O1 closure): frame-convention flag. TRUE = the current
        // measured_* frame was written by a DEX View.layout()/setFrame() call
        // (AOSP verbatim: the caller passed PARENT-LOCAL coordinates and
        // View.java setFrame stores l/t/r/b into mLeft/mTop/mRight/mBottom
        // unchanged — LayoutManager layoutDecoratedWithMargins RV-local rows,
        // SlidingUpPanelLayout dimChildToDimen reads, ...). FALSE =
        // engine-side assignment (inflater Task walk, F655/F677 write-backs)
        // which stores ABSOLUTE window coordinates. The F-NEW-409
        // parent-relative getter correction must apply ONLY to the absolute
        // convention: subtracting the parent origin from a DEX-written frame
        // re-introduces the O1 dual-frame seam (RecyclerView children read
        // back −61/−147/−294 decorated edges and a phantom 2128 gap that
        // launched the second fixLayoutStartGap/EndGap fill generation —
        // investigations/O1-double-fill-root-cause-RESOLVED.md).
        bool dex_layout_frame = false;
        // ── F-NEW-448 (CONT-111): AOSP View.mMinWidth/mMinHeight ────────────
        // Seeded by android:minWidth (0x01010150) / android:minHeight
        // (0x01010151) at inflation (XML element attr + style/theme bag via
        // apply_style_item) and by View.setMinimumWidth/Height from DEX.
        // Consumed by getSuggestedMinimumWidth/Height — the AOSP floor every
        // custom ViewGroup measure chain max()es against (appcompat Toolbar
        // onMeasure evidence: toolbar measured 1080x0 because both the
        // content height AND the suggested minimum answered 0).
        // Drawable.getMinimumHeight contribution (intrinsic of a bitmap
        // background) not yet modeled — shape/selector/gradient backgrounds
        // (the corpus case) have intrinsic 0; named residual.
        int32_t min_width = 0, min_height = 0;
        bool laid_out = false;           // geometry computed
        // MASTER-2 FIX-MEASURE-002e (AOSP onLayout replay law): RelativeLayout
        // resolves a child's mLeft/mTop/mRight/mBottom edges DURING measure
        // (applySizeRules + positionChild*) and RelativeLayout.onLayout only
        // REPLAYS the cached edges — the child's measured size is NOT used
        // for anchor-constrained children (a view can measure 1x45 yet be
        // laid out 45x1860 when anchored alignParentTop + alignBottom to a
        // sibling; ground truth: org.billthefarmer.scope v140 YScale).
        int rl_cached_left = 0, rl_cached_top = 0;
        int rl_cached_right = 0, rl_cached_bottom = 0;
        bool rl_edges_valid = false;
        int num_lines = -1;
        // MG-073 (S98): android:ellipsize — AOSP TextUtils.TruncateAt
        // ordinal (0 NONE, 1 START, 2 MIDDLE, 3 END, 4 MARQUEE). Consumed
        // by fonts::layout_text (single source of truth with the measure
        // pass) to truncate the over-wide last line with U+2026.
        int ellipsize = 0;
        float text_size_sp = 0;          // original sp (evidence)
        std::string android_id_name;     // resolved id name ("btn_roll") for evidence
        // FIX-2c: RelativeLayout dependency rules (names resolved against the
        // inflated tree). Captured from layout_below/layout_above/
        // layout_toRightOf/layout_toLeftOf raw values ("@id/name").
        std::string rel_below_name, rel_above_name;
        std::string rel_right_of_name, rel_left_of_name;
        // MASTER-2 FIX-MEASURE-002 (AOSP RelativeLayout measure law): the
        // ALIGN_* edge-alignment family is DISTINCT from the position
        // family (alignLeft aligns EDGES; toLeftOf positions BEFORE the
        // sibling) and alignParentLeft/Right had no representation at all
        // (ground truth: org.billthefarmer.scope v140 res/v9.xml — XScale's
        // layout_alignLeft was silently dropped, Scope/Unit lost
        // alignParentRight/Left, leaving the dependency graph incomplete).
        std::string rel_align_left_name, rel_align_right_name;
        std::string rel_align_top_name, rel_align_bottom_name;
        bool rel_align_parent_left = false, rel_align_parent_right = false;
        // MASTER-2 FIX-MEASURE-002d: explicit RL rule booleans. The legacy
        // gravity-bit encoding (TOP=0x30, BOTTOM=0x50, CENTER_V=0x10,
        // CENTER_IN=0x11) is AMBIGUOUS for RelativeLayout rules — the masks
        // overlap (0x50 & 0x30 = 0x10) so alignParentBottom triggered the
        // alignParentTop check. AOSP RelativeLayout reads RULES, not
        // Gravity; the RL paths consume these booleans only.
        bool rel_align_parent_top = false, rel_align_parent_bottom = false;
        bool rel_center_in_parent = false, rel_center_horizontal = false;
        bool rel_center_vertical = false;
        // F-148 (S72-W4): ConstraintLayout constraint params (AOSP
        // ConstraintLayout.LayoutParams, XML path). cl_*_to holds the
        // anchor target's id NAME ("" = unconstrained; "parent" = the
        // ConstraintLayout itself); cl_*_edge holds the TARGET's anchor
        // edge (1 = LEFT/TOP, 2 = RIGHT/BOTTOM). start/end map onto
        // left/right (LTR). Biases default 0.5.
        std::string cl_left_to, cl_right_to, cl_top_to, cl_bottom_to;
        int cl_left_edge = 0, cl_right_edge = 0;
        int cl_top_edge = 0, cl_bottom_edge = 0;
        float cl_bias_x = 0.5f, cl_bias_y = 0.5f;
        // F-NEW-329: Guideline position family (AOSP Guideline.java):
        // percent/begin/end resolve the guideline's fixed offset inside the
        // parent ConstraintLayout's content box; orientation 0 = HORIZONTAL
        // (fixes Y), 1 = VERTICAL (fixes X). INT_MIN = unset for begin/end,
        // negative percent = unset.
        float cl_guide_percent = -1.0f;
        int cl_guide_begin = INT_MIN, cl_guide_end = INT_MIN;
        int text_style = 0;              // AOSP Typeface bits (bold=1, italic=2)
        // G32: android:fontFamily raw string ("monospace", "sans-serif", ...)
        // resolved to a system face via fonts::TextShaper::resolve_family().
        std::string font_family;
        // G47: AOSP TextView line-spacing state (TextView.java defaults:
        // mSpacingMult=1.0, mSpacingAdd=0, mIncludeFontPadding=true,
        // elegantTextHeight=false).
        float line_spacing_mult = 1.0f;
        float line_spacing_add_px = 0.0f;
        bool include_font_pad = true;
        bool elegant_text_height = false;
    };

    std::string name() const override { return "View"; }
    void init(HeapAllocator* heap) override { heap_ = heap; }

    bool handles_class(const std::string& class_name) const override {
        // EXP-075: Do NOT handle Activity subclasses — let ActivityShadow handle them.
        // This prevents ViewShadow from intercepting setContentView calls on Activities.
        if (class_name.find("Activity;") != std::string::npos) {
            return false;
        }
        // CONT-366 ROOT-C: ContentProvider subclasses are NEVER views —
        // the AOSP provider family carries its own context law
        // (attachInfo(context, provider) sets mContext before onCreate;
        // getContext() serves it). The user-class "might be a View"
        // claim below intercepted provider getContext during the
        // provider-install window (no activity context exists yet) and
        // converted it into a FALSE NULL — the suntimes CalculatorProvider
        // "encountered null context" ISE. Same shape as the Activity
        // exclusion above: one class-shape gate, no per-app names.
        if (class_name.find("Provider;") != std::string::npos) {
            return false;
        }
        // ROOT-053: the WebView availability probe result type (API 26+)
        // is answered by the View family (the runtime ships a WebView).
        if (class_name == "Landroid/webkit/WebViewPackageInfo;") {
            return true;
        }
        // ROOT-057: the WebView provider's cookie manager — ships with the
        // runtime's WebView, served by the same shadow (singleton law).
        if (class_name == "Landroid/webkit/CookieManager;") {
            return true;
        }
        // R-NEW-552 (CONT-41): the WebView provider's service-worker
        // controller — same provider singleton family; Capacitor's
        // Bridge.loadWebView boot chain asks getInstance on every launch.
        if (class_name == "Landroid/webkit/ServiceWorkerController;" ||
            class_name == "Landroid/webkit/ServiceWorkerWebSettings;") {
            return true;
        }
        // Match any class ending in "View;" or "ViewGroup;" or containing
        // well-known View subclasses. Specific dispatch is done by
        // method name.
        // EXP-060: Also match user-defined View subclasses by checking
        // if the class_name is NOT a known non-View framework class.
        // This is a heuristic — if the class isn't one of the known
        // non-View types, we try ViewShadow dispatch and return
        // not_handled if the method isn't a View method.
        // S28 (same wave, same shape): ViewPropertyAnimator is served by
        // ViewShadow's fluent-property arm (animate()/setDuration/…), but
        // its descriptor contains no "View;" substring and the Landroid/
        // catch-all refuses it → nobody claimed the class → every chained
        // call after View.animate() answered STUBBED null and the app NPE'd
        // one link further down (live: anothermonitor pc=1833 setDuration).
        if (class_name == "Landroid/view/ViewPropertyAnimator;") {
            return true;
        }
        // S28: ViewStub is a real View (AOSP ViewStub extends View) but its
        // descriptor ends "ViewStub;" — the "View;" substring test misses
        // it and the Landroid/ catch-all then refuses it, so NO shadow
        // claimed the class and ViewStub.inflate() fell to the typed-default
        // null (live kill: anothermonitor pc=1778 chain). Claim it here so
        // ViewShadow::dispatch's inflate arm can serve the stub law.
        if (class_name == "Landroid/view/ViewStub;") {
            return true;
        }
        if (class_name.find("View;") != std::string::npos ||
            class_name == "Landroid/widget/TextView;" ||
            class_name == "Landroid/widget/EditText;" ||
            class_name == "Landroid/widget/Button;" ||
            class_name == "Landroid/widget/ImageView;" ||
            class_name == "Landroid/view/View;" ||
            class_name == "Landroid/view/ViewGroup;" ||
            class_name == "Landroid/view/TextureView;" ||
            class_name == "Landroid/widget/ScrollView;" ||
            class_name == "Landroid/widget/FrameLayout;" ||
            class_name == "Landroid/widget/LinearLayout;") {
            return true;
        }
        // EXP-060: For user-defined classes (like IntroActivity$4 which
        // extends TextView), we can't check the hierarchy here. But if the
        // class name doesn't match any known non-View framework prefix,
        // it MIGHT be a View subclass. Let dispatch() figure it out by
        // method name. This is slightly broader than ideal but matches
        // how Robolectric handles View subclasses.
        if (class_name.find("Landroid/") == 0 ||
            class_name.find("Ljava/") == 0 ||
            class_name.find("Ldalvik/") == 0 ||  // R-NEW-133 (CONT-137): dalvik.* is core Android runtime — InMemoryDexClassLoader.<init> was claimed by this catch-all (bogus view node) and the real ctor never reached the engine law
            class_name.find("Lkotlin/") == 0 ||
            class_name.find("Lcom/google/") == 0 ||
            class_name.find("Landroidx/") == 0) {
            // Standard framework class — let other shadows handle it.
            return false;
        }
        // User-defined class (e.g. Lorg/telegram/ui/...). Could be a
        // View subclass. Let dispatch() decide based on method name.
        return true;
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"<init>", "setId", "getId", "getParent",
                "addView", "addViewInLayout", "removeView",
                "removeViewInLayout", "removeAllViews",
                // F-NEW-685 (W31): the index-based removal family.
                "removeViewAt", "removeViews", "removeViewsInLayout",
                "getChildAt", "getChildCount",
                "findViewById", "findViewWithTag",
                "setVisibility", "getVisibility",
                // S55 F-082: ViewAnimator displayed-child family
                // (ViewSwitcher/ViewFlipper/ViewAnimator receivers).
                "setDisplayedChild", "getDisplayedChild",
                "showNext", "showPrevious",
                "setEnabled", "isEnabled",
                "setClickable", "isClickable",
                "setText", "getText",
                "setBackgroundColor", "setBackground",
                "setBackgroundResource", "setBackgroundDrawable",
                "setLayoutParams", "getLayoutParams",
                "measure", "layout", "draw",
                "requestLayout", "invalidate",
                // M3 FINDING-011: AOSP View tag law (mTag + mKeyedTags) —
                // the androidx ViewTree* owner-cache backbone.
                "setTag", "getTag",
                // EXP-060: Listener registration + click dispatch.
                "setOnClickListener",
                "setOnLongClickListener",
                "setOnTouchListener"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"onMeasure", "onLayout", "onDraw", "onTouchEvent",
                "onAttachedToWindow", "onDetachedFromWindow"};
    }

    // Allocate a new ViewNode and bind it to a heap object_id.
    // Returns the view_id (= heap object_id).
    uint32_t create_view(const std::string& class_desc);

    // Get-or-create a ViewNode for an existing heap object_id.
    // Useful when the bytecode allocated the View via new-instance and
    // then called <init>.
    ViewNode* get_or_create_node(uint32_t view_id, const std::string& class_desc);

    // Lookup a ViewNode by id (const variant).
    const ViewNode* find_node(uint32_t view_id) const;
    ViewNode* find_node(uint32_t view_id);
    // W20-K (S237-WS4): topmost WebView-family node containing the screen
    // point (browser hit-test law) — used by the env-gated swipe-to-browser
    // drag forward so an HTML5 touch game receives the REAL gesture.
    ViewNode* webview_node_at(int x, int y);

    // EXP-090: Get all nodes for searching by class name
    const std::map<uint32_t, std::unique_ptr<ViewNode>>& all_nodes() const { return nodes_; }

    // ─────────────────────────────────────────────────────────────────────
    // R-NEW-347 (S42) — AOSP addViewInner child-attach pending queue.
    //
    // Oracle: aosp-mirror/platform_frameworks_base, core/java/android/view/
    // ViewGroup.java, addViewInner() (main branch, fetched S42):
    //     AttachInfo ai = mAttachInfo;
    //     if (ai != null &&
    //         (mGroupFlags & FLAG_PREVENT_DISPATCH_ATTACHED_TO_WINDOW) == 0) {
    //         ...
    //         child.dispatchAttachedToWindow(mAttachInfo,
    //                                        (mViewFlags&VISIBILITY_MASK));
    //     ...
    // i.e. adding a child to an ALREADY-ATTACHED parent dispatches the
    // attach to the child IMMEDIATELY at addView time (View
    // .dispatchAttachedToWindow first stores the AttachInfo, then invokes
    // onAttachedToWindow(), then the ViewGroup override recurses into the
    // child's own subtree).
    //
    // Shadows cannot run DEX code, so the ViewShadow only RECORDS the
    // pending attach here; the ENGINE consumes the record right after the
    // addView shadow call returns (bridge_to_api pending-consume law —
    // same shadow-flag/engine-callback split as the Room onCreate /
    // onUpgrade dispatch and ThreadShadow.consume_pending_start) and
    // drives the real onAttachedToWindow() DEX chain via
    // dispatch_attached_subtree_from().
    //
    // Real demand (dooz_23, PRIORITY-1): compose BOM 2026.06.01 creates
    // the AndroidComposeView during the first onMeasure
    // (ensureCompositionCreated → La72;.a pc=112 addView into the
    // already-attached ComposeView) and registers a PENDING composition
    // request via Lt4;.setOnReadyForComposition (field n0). On AOSP the
    // addView-attach fires AndroidComposeView.onAttachedToWindow(), whose
    // bytecode (pc 640-662) READS n0 and invokes it — THE composition
    // start. Without the child-attach dispatch the request is stored and
    // never consumed: content lambda never runs, first frame renders
    // blank (R-NEW-344 core).
    //
    // AOSP addTransientView applies the same law; the engine covers the
    // two addView entry points (addView/addViewInLayout) which is where
    // every framework and app code path adds children.
    // ─────────────────────────────────────────────────────────────────────
    void record_pending_child_attach(uint32_t parent_id, uint32_t child_id) {
        pending_child_attaches_.push_back({parent_id, child_id});
    }
    // FIFO consume — returns false when the queue is empty.
    bool consume_pending_child_attach(uint32_t& parent_id, uint32_t& child_id) {
        if (pending_child_attaches_.empty()) return false;
        auto front = pending_child_attaches_.front();
        parent_id = front.first;
        child_id  = front.second;
        pending_child_attaches_.erase(pending_child_attaches_.begin());
        return true;
    }
    bool has_pending_child_attaches() const {
        return !pending_child_attaches_.empty();
    }

    // ─────────────────────────────────────────────────────────────────────
    // R-NEW-349 (S43): AOSP FIRST-TRAVERSAL ORDERING LAW for
    // setContentView(View) — attach STRICTLY precedes measure.
    //
    // Oracle: AOSP ViewRootImpl.performTraversals — the first traversal
    // runs host.dispatchAttachedToWindow(mAttachInfo, 0) BEFORE
    // performMeasure, so on AOSP no measure pass ever observes an
    // unattached view. Compose relies on that order:
    // AbstractComposeView.onMeasure → ensureCompositionCreated →
    // View.windowRecomposer (WindowRecomposer.android.kt:288) opens with
    // checkPrecondition(isAttachedToWindow); measuring an unattached tree
    // throws ISE "Cannot locate windowRecomposer; View ... is not attached
    // to a window" and killed dooz23 MainActivity.onCreate (S43 baseline
    // evidence, stderr L242810/L242834).
    //
    // The shadow (no interpreter access) only RECORDS the
    // (attach-parent, measure-root) pair; the ENGINE consumes it right
    // after the setContentView shadow call returns — attach wave via
    // dispatch_attached_subtree_from, THEN the eager measure_layout that
    // used to run inline inside the shadow handler (the U007 law).
    // Same shadow-flag/engine-callback split as the R-NEW-347 addView
    // attach consume and the Room onCreate/onUpgrade dispatch.
    // ─────────────────────────────────────────────────────────────────────
    void record_pending_setcontent_attach_measure(uint32_t parent_id,
                                                   uint32_t root_id) {
        pending_setcontent_attach_measure_ = {parent_id, root_id};
    }
    // Consumes the pending record — returns false when none is stored.
    // Second field == 0 marks "no pending setContentView measure".
    bool consume_pending_setcontent_attach_measure(uint32_t& parent_id,
                                                    uint32_t& root_id) {
        if (pending_setcontent_attach_measure_.second == 0) return false;
        parent_id = pending_setcontent_attach_measure_.first;
        root_id   = pending_setcontent_attach_measure_.second;
        pending_setcontent_attach_measure_ = {0, 0};
        return true;
    }

    // ── ADDITIONAL-AUDIT P0-1 (XML attach-before-measure law) ───────────
    // setContentView(int layoutResId) inflates a tree whose custom views
    // may dispatch REAL DEX onMeasure. AOSP: that measure belongs to the
    // FIRST TRAVERSAL, after attach — never inline at inflation (the S43
    // lesson: inline attach raced post-inflate field setup). The shadow
    // records the inflated root; the ENGINE consumes it at frame render:
    // attach wave FIRST, then the canonical measure_layout. One-shot.
    void record_pending_inflate_attach(uint32_t root_id) {
        pending_inflate_attach_ = root_id;
    }
    bool consume_pending_inflate_attach(uint32_t& root_id) {
        if (pending_inflate_attach_ == 0) return false;
        root_id = pending_inflate_attach_;
        pending_inflate_attach_ = 0;
        return true;
    }

    // ── ADDITIONAL-AUDIT P1-11 (evaluateJavascript callback law) ────────
    // The WebViewEngine evaluates the script synchronously in the page's
    // global scope; the ValueCallback (ValueCallback<String>) receives the
    // JSON result. Shadows cannot dispatch DEX — the pair (callback oid,
    // json result) is recorded here and the ENGINE invokes
    // onReceiveValue via try_recursive_invoke at the post-dispatch drain
    // (same split as Room onCreate / Thread.start run()). One-shot.
    void record_pending_js_callback(uint32_t callback_oid,
                                    const std::string& json_result) {
        if (callback_oid == 0) return;
        pending_js_callback_ = {callback_oid, json_result};
    }
    bool consume_pending_js_callback(uint32_t& callback_oid,
                                     std::string& json_result) {
        if (pending_js_callback_.first == 0) return false;
        callback_oid = pending_js_callback_.first;
        json_result  = pending_js_callback_.second;
        pending_js_callback_ = {0, ""};
        return true;
    }

    // ── F-NEW-890 (MC16 / #617): AOSP View.post UNATTACHED-DEFERRAL law ──
    // AOSP View.java (android-4.4.4_r1 .. android-34, byte-stable):
    //   public boolean post(Runnable action) {
    //       final AttachInfo attachInfo = mAttachInfo;
    //       if (attachInfo != null) return attachInfo.mHandler.post(action);
    //       getRunQueue().post(action);   // the per-thread HandlerActionQueue
    //       return true;
    //   }
    // A Runnable posted to a NOT-YET-ATTACHED view never reaches the main
    // MessageQueue directly: it waits in the view's RunQueue and is
    // transferred to the real handler only inside dispatchAttachedToWindow()
    // (`mRunQueue.executeActions(info.mHandler)` — ViewRootImpl.
    // performTraversals), and because executeActions POSTS to the handler,
    // the action executes AFTER the enclosing traversal message completes —
    // attach + measure + layout + draw of that traversal all run first.
    // Observable contract: a runnable posted to a pre-attach view observes
    // the LAID-OUT getWidth()/getHeight(), never 0.
    //
    // Divergence this law repairs (the #617 Minos face, M15 evidence
    // mc15_617_minos/m1_boot/console.log lines 274-280): MainActivity.
    // createGame → FrameLayout.post(MainActivity$3) during onCreate; the
    // R-NEW-359 path enqueued delay=0 and the EXP090 launch drain dequeued
    // it at virtual now=0ms — still inside onCreate, BEFORE the first
    // traversal — so GameMetrics.<init> read container.getWidth()=0 and
    // computed cellSize = floor((0 - 2*wallThickness)/cols) = −1: every
    // cell-wall rect landed at left = wallThickness + (−1)·col ∈ [−6..2],
    // the microscopic mirrored maze (the 82-op census face). Handler order
    // for ATTACHED views (mAttachInfo != null → direct handler.post) is
    // preserved verbatim — only the unattached branch changes.
    void record_pending_unattached_post(uint32_t runnable_id, int64_t delay_ms,
                                        const std::string& cls) {
        pending_unattached_posts_.push_back(
            std::make_tuple(runnable_id, delay_ms, cls));
    }
    // Flush (the executeActions transfer): called by the engine AFTER an
    // attach wave completes; moves FIFO-ordered entries out for
    // HandlerShadow::enqueue with the ORIGINAL delays.
    bool consume_pending_unattached_posts(
        std::vector<std::tuple<uint32_t, int64_t, std::string>>& out) {
        if (pending_unattached_posts_.empty()) return false;
        out = std::move(pending_unattached_posts_);
        pending_unattached_posts_.clear();
        return true;
    }
    bool has_pending_unattached_posts() const {
        return !pending_unattached_posts_.empty();
    }

    // ── F-NEW-895 (MC16b / #617): the view-tween-animation ATTACHMENT
    // registry ─────────────────────────────────────────────────────────
    // AOSP View.startAnimation(Animation) (View.java):
    //     public void startAnimation(Animation animation) {
    //         animation.setStartTime(AnimationUtils.currentAnimationTimeMillis());
    //         setAnimation(animation);   // mCurrentAnimation = animation
    //         invalidateParentCaches();
    //         invalidate(true);          // schedules the traversal that
    //                                     // runs getTransformation per frame
    //     }
    // The FIRST traversal calls Animation.getTransformation(now) →
    // fireAnimationStart (AnimationListener.onAnimationStart); when
    // elapsed >= startOffset + duration the final getTransformation
    // returns false → ViewRootImpl unschedules →
    // fireAnimationEnd (AnimationListener.onAnimationEnd) and
    // mCurrentAnimation clears. Observable contract: a listener attached
    // via Animation.setAnimationListener before startAnimation receives
    // onAnimationStart on the animation's first frame and onAnimationEnd
    // at the frame where startOffset + duration elapses on the frame
    // clock. Minos (de.tcrass.minos, #617's third acceptance gate):
    // MainActivity.createGameView → gameContainer.startAnimation(
    // AnimationUtils.loadAnimation(R.anim.create_maze)) with
    // MainActivity$4 as the listener; the animation NEVER completed
    // (startAnimation fell to the S186I stub, setAnimationListener stored
    // nothing) → the game never left its create-maze-animation state →
    // GameController.handleDrag's getState()==PLAYING gate swallowed
    // every consumed swipe → the repaint gate blocked (M16 evidence:
    // mc16_617_minos/m3_drag_up — swipe DISPATCHED/consumed=true, zero
    // "Dragging to..." logs, faces byte-identical across boot/tap/drag).
    struct ActiveViewAnim {
        uint32_t view_id = 0;    // the ViewNode the animation attached to
        uint32_t anim_oid = 0;   // the Animation heap object
        int64_t start_ms = 0;   // virtual-clock time of startAnimation
    };
    void record_view_animation(uint32_t view_id, uint32_t anim_oid,
                               int64_t start_ms) {
        for (auto& a : active_view_anims_) {
            if (a.view_id == view_id) {  // AOSP: one animation per view
                a.anim_oid = anim_oid;
                a.start_ms = start_ms;
                return;
            }
        }
        active_view_anims_.push_back({view_id, anim_oid, start_ms});
    }
    void clear_view_animation(uint32_t view_id) {
        active_view_anims_.erase(
            std::remove_if(active_view_anims_.begin(),
                           active_view_anims_.end(),
                           [view_id](const ActiveViewAnim& a) {
                               return a.view_id == view_id;
                           }),
            active_view_anims_.end());
    }
    void finish_view_animation(uint32_t anim_oid) {
        active_view_anims_.erase(
            std::remove_if(active_view_anims_.begin(),
                           active_view_anims_.end(),
                           [anim_oid](const ActiveViewAnim& a) {
                               return a.anim_oid == anim_oid;
                           }),
            active_view_anims_.end());
    }
    bool has_view_animations() const { return !active_view_anims_.empty(); }
    const std::vector<ActiveViewAnim>& view_animations() const {
        return active_view_anims_;
    }

private:
    // F-NEW-895: attached (view, animation, start_ms) triples; the
    // engine's frame-entry lifecycle drain (ExecutionEngine::
    // drain_view_animation_lifecycle) reads this registry, then the
    // duration/startOffset/listener state from the Animation heap object.
    std::vector<ActiveViewAnim> active_view_anims_;

private:
    // F-NEW-890: the RunQueue/HandlerActionQueue model — FIFO of
    // (runnable_id, delay_ms, cls), posted order preserved (AOSP
    // HandlerActionQueue.post appends; executeActions replays in order).
    std::vector<std::tuple<uint32_t, int64_t, std::string>>
        pending_unattached_posts_;

    // R-NEW-347 (S42): (parent, child) pairs whose child still needs the
    // AOSP addViewInner attach dispatch. Filled ONLY when the parent node
    // was attached_to_window at addView time; drained by the engine in
    // the same interpreter step (never crosses a frame boundary).
    std::vector<std::pair<uint32_t, uint32_t>> pending_child_attaches_;

    // R-NEW-349 (S43): pending setContentView(View) first-traversal record.
    // (attach_parent, measure_root); second == 0 means "nothing pending".
    // Recorded by ActivityShadow.setContentView, consumed by the engine
    // bridge right after the shadow call returns: attach wave, then the
    // eager measure_layout (AOSP ViewRootImpl.performTraversals ordering).
    std::pair<uint32_t, uint32_t> pending_setcontent_attach_measure_{0, 0};

    // ADDITIONAL-AUDIT P0-1: pending XML-inflation first-traversal root
    // (setContentView(int) law — consumed by the engine at frame render).
    uint32_t pending_inflate_attach_ = 0;
    // ADDITIONAL-AUDIT P1-11: pending evaluateJavascript ValueCallback
    // (callback oid, JSON result) — consumed by the engine post-dispatch.
    std::pair<uint32_t, std::string> pending_js_callback_{0, ""};
    // ADDITIONAL-AUDIT P0-2: window → android.R.id.content node identity
    // (one stable content-parent object per window content root).
    std::unordered_map<uint32_t, uint32_t> window_content_nodes_;

public:
    // Add child to parent (updates both parent's children and child's parent_id).
    bool add_child(uint32_t parent_id, uint32_t child_id);
    bool remove_child(uint32_t parent_id, uint32_t child_id);
    // ── ADDITIONAL-AUDIT P1-9 (setContentView replacement law) ──────────
    // AOSP PhoneWindow.setContentView: a new content view REPLACES the old
    // one — the previous content subtree is detached from the window
    // (mContentParent.removeAllViews()). Objects survive (the app may hold
    // references); the window subtree no longer reaches them.
    void detach_from_parent(uint32_t view_id);
    // ── #676 (S83-CONTENT-CHILD; the AOSP window content-parent shape law)
    // Re-link the content parent (content_id) and the inflated content
    // root the AOSP PhoneWindow.installDecor way: DecorView → content
    // parent → inflated root. No-op without a content root
    // (setContentView never ran); idempotent; one stable object.
    void apply_content_parent_child_law(uint32_t content_id);

    // DFS search for a descendant with the given Android view_id.
    // Returns 0 if not found. W45 / F-NEW-889: the PURE receiver-subtree
    // law (AOSP View.findViewById) — no cross-tree fallback.
    uint32_t find_by_android_id(uint32_t root_id, int32_t android_id) const;
    // W45 / F-NEW-889 (the findViewById one-law): the R-NEW-441b
    // full-node scan as its own NAMED window-level primitive — AOSP
    // DecorView/Activity/Window findViewById walk the whole decor, so
    // window-level lookups fall back to every attached node when the
    // rooted BFS misses. Never called for a plain View receiver (that
    // would violate AOSP receiver-subtree isolation).
    uint32_t find_window_wide_by_android_id(int32_t android_id) const;
    // F-NEW-220 CONTENT-PARENT REUSE LAW: the appcompat subDecor carries
    // its own ContentFrameLayout (action_bar_activity_content) and the
    // delegate's id-swap makes THAT frame android.R.id.content. Returns
    // the FIRST descendant (BFS, root excluded) of root_id whose
    // class_desc contains class_substr — 0 when none. Read-only.
    uint32_t find_first_descendant_by_class(uint32_t root_id,
                                            const std::string& class_substr) const;
    // S83-GFX-BASE: lazily materialized window content root
    // (android.R.id.content law) — synthetic id space shared with dialogs.
    uint32_t next_window_content_id_ = 800100;
    // S83-GFX-BASE: window ViewTreeObserver object (getViewTreeObserver law).
    uint32_t view_tree_observer_id_ = 800200;
    uint64_t observer_listener_events_ = 0;

    // S99: View.animate() per-view cached ViewPropertyAnimator (AOSP
    // View.java law: lazily created, ONE per view, identity preserved).
    std::unordered_map<uint32_t, uint32_t> view_animators_;

    // R-NEW-357 (S44): reverse lookup — the Android resource id VALUE for
    // the view whose android:id NAME matches (BFS from root). Answers 0
    // when no node carries that name. Backs
    // Resources.getIdentifier(name, "id", pkg).
    int32_t find_android_id_by_name(uint32_t root_id,
                                    const std::string& name) const;

    // EXP-060: Lookup a view by class descriptor (substring match).
    // Used to find the startMessagingButton (a TextView) without knowing
    // its Android view_id. Returns the most-recently-created match.
    uint32_t find_by_class_substring(const std::string& substring) const;

    // EXP-100 (UNIFIED_002): ALL matches for a class substring, ascending
    // view_id order. DIAGNOSTIC — used by dispatch_click_by_class to audit
    // candidate enumeration and selection (master request §9).
    std::vector<uint32_t> find_all_by_class_substring(const std::string& substring) const;

    // EXP-095 (CM-019): Store captured layout params on a ViewNode.
    // Called by the engine when addView(view, params) / setLayoutParams
    // is observed with a LayoutParams heap object carrying the fields
    // (width, height, gravity, leftMargin, topMargin, rightMargin,
    // bottomMargin) — produced by LayoutHelper.createLinear/createFrame or
    // by the generic *LayoutParams.<init> bridge (programmatic Android UIs).
    // R-NEW-302: also raises the requestLayout dirty flag (AOSP law —
    // View.setLayoutParams → requestLayout → performTraversals re-measure).
    void set_layout_params(uint32_t view_id, int w, int h, int gravity,
                           int ml, int mt, int mr, int mb,
                           float weight = 0.0f,
                           int span = 1, int column = -1) {
        auto* n = get_or_create_node(view_id, "");
        if (n == nullptr) return;
        n->lp_width = w;
        n->lp_height = h;
        n->lp_gravity = gravity;
        n->lp_margin_left = ml;
        n->lp_margin_top = mt;
        n->lp_margin_right = mr;
        n->lp_margin_bottom = mb;
        // ROOT-064b (weight-scale normalization law): the layout weight
        // consumers (LayoutInflater measure/layout, G04 §9) read the node
        // weight as value/1000.0f — the ×1000 convention the XML inflater
        // itself writes ((int)lround(f*1000)). The programmatic LP sync must
        // use the SAME scale: a raw float store truncated 1.0 → 1 (effective
        // 0.001, ratio-preserving but rounding-lossy) and 0.5 → 0 (the
        // weighted branch never fired at all). Normalize at the writer.
        n->layout_weight = (int)std::lround(weight * 1000.0f);
        // LAYOUT-GEOMETRY-002 (#713): TableRow.LayoutParams column
        // association (AOSP TableRow.java:95-99) — span >= 1, column -1 =
        // UNDEFINED (flow after the previous cell).
        n->layout_span = std::max(1, span);
        n->layout_column = column;
        layout_dirty = true;
    }

    // R-NEW-409 (S121): programmatic RelativeLayout rules — the addRule
    // bridge stores `rl_rule_<N>` fields on the LP heap object; the
    // addView/setLayoutParams capture transfers them here onto the same
    // rel_* booleans the XML attribute path writes (AOSP RelativeLayout
    // reads ONE rule array for both sources — ViewNode mirrors that with
    // a single set of booleans). Rule constants (AOSP RelativeLayout.java):
    //   ALIGN_PARENT_LEFT=9 ALIGN_PARENT_TOP=10 ALIGN_PARENT_RIGHT=11
    //   ALIGN_PARENT_BOTTOM=12 CENTER_IN_PARENT=13 CENTER_HORIZONTAL=14
    //   CENTER_VERTICAL=15
    // Sibling-anchored rules (0-7) need id-name resolution and are not yet
    // mapped here (honest open item; no caller in the corpus required one).
    void set_rel_rule(uint32_t view_id, int rule) {
        auto* n = get_or_create_node(view_id, "");
        if (n == nullptr) return;
        switch (rule) {
            case 9:  n->rel_align_parent_left = true; break;
            case 10: n->rel_align_parent_top = true; break;
            case 11: n->rel_align_parent_right = true; break;
            case 12: n->rel_align_parent_bottom = true; break;
            case 13: n->rel_center_in_parent = true; break;
            case 14: n->rel_center_horizontal = true; break;
            case 15: n->rel_center_vertical = true; break;
            default: break;   // 0-7 sibling anchors: open item (see above)
        }
        layout_dirty = true;
    }

    // R-NEW-302 FIX (AOSP requestLayout law): ViewGroup/view geometry
    // mutations raise this flag; the frame renderer re-runs the real
    // measure/layout pass (LayoutInflater::measure_layout) on the next
    // stage_render_frame and clears it. AOSP: ViewRootImpl.requestLayout()
    // schedules performTraversals (measure+layout+draw) — DEX-driven tree
    // changes (addView/removeView/setLayoutParams) must re-measure before
    // the next frame or every frame after the first reuses stale geometry.
    // ── S130 MASS BATCH: framework→DEX bridges (AOSP callback law) ─────
    // View.onScrollChanged(l, t, oldl, oldt) — View.java scrollTo law.
    std::function<void(uint32_t view_id, int l, int t, int oldl, int oldt)>
        scroll_changed_hook;
    // CompoundButton.onCheckedChanged(buttonView, isChecked).
    std::function<void(uint32_t view_id, bool checked)> checked_hook;
    // AdapterView.OnItemClickListener.onItemClick(parent, view, pos, id)
    // (long_click=true → OnItemLongClick.onItemLongClick(...)Z).
    std::function<void(uint32_t adapter_id, uint32_t view_id, int position,
                       bool long_click)>
        item_click_hook;
    // View key pipeline → dispatchKeyEvent/onKeyDown/onKeyUp/onKey law
    // (returns consumed).
    std::function<bool(uint32_t view_id, int action, int keycode, int repeat,
                       int64_t time_ms)>
        key_hook;
    // THE focused view (AOSP ViewRootImpl: one focused view per window);
    // requestFocus/clearFocus/dpad traversal converge here.
    uint32_t focused_view_id = 0;
    void set_focused_view(uint32_t view_id);
    // -- S289: WebView document pipeline (coder-04, #722 re-derivation
    // on main) ----------------------------------------------
    // One loader serves loadUrl(file:///android_asset/...) and <a href>
    // link navigation, so a link click pushes exactly ONE history entry.
    std::shared_ptr<webview::WebViewEngine> wv_engine(uint32_t view_id);
    void wv_load_asset_document(uint32_t view_id, const std::string& asset_path);
    // S130 (R-NEW-435): ViewPropertyAnimator recorded property commands
    // (animator obj → prop → value) + By-suffix flags; start() settles them.
    std::map<uint32_t, std::map<std::string, float>> vp_anim_props_;
    std::map<uint32_t, std::map<std::string, bool>> vp_anim_by_;

    bool layout_dirty = false;

    // EXP-095: Store TextView.setGravity (text alignment inside the view).
    void set_text_gravity(uint32_t view_id, int gravity) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr) n->text_gravity = gravity;
    }

    // EXT-AOSP-001 (LinearLayout.setGravity): container gravity — AOSP
    // LinearLayout.java@1cdfff55 L1933-1945 stores mGravity and L1284/L1466
    // resolve child placement as `lp.gravity < 0 ? mGravity : lp.gravity`.
    // The live renderer consumes this when a child carries no explicit
    // layout_gravity (lp_gravity == 0 in this runtime).
    void set_container_gravity(uint32_t view_id, int gravity) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr) {
            n->container_gravity = gravity;
            n->gravity_set = true;
        }
    }

    // EXT-AOSP-002 (TextView.setTextSize): AOSP TextView.java@1cdfff55
    // L4720-4722 routes setTextSize(float) to COMPLEX_UNIT_SP and
    // L4752-4762 applies TypedValue.applyDimension → paint.setTextSize.
    // Bridge converts sp → px (scaledDensity) BEFORE calling this.
    void set_text_size_px(uint32_t view_id, float px) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr && px > 0.0f) {
            n->text_size_px = px;
            n->text_size_sp = px;  // density-scaled evidence value
        }
    }

    // EXP-095: Store LinearLayout.setOrientation (0=HORIZONTAL, 1=VERTICAL).
    void set_orientation(uint32_t view_id, int orientation) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr) n->orientation = orientation;
    }

    // EXP-095 (CM-020): Store View.setBackgroundColor(int).
    void set_bg_color(uint32_t view_id, uint32_t argb) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr) n->bg_color = argb;
    }

    // S82-GFX F-NEW-158: programmatic background family.
    // setBackgroundResource(int resid) — store the resid; the render stage
    // resolves it (ARSC select_file) to a state-list / shape / bitmap and
    // paints with the SAME draw laws the XML-inflated backgrounds use.
    // R-NEW-411 (S121): AOSP View.setBackgroundResource(resid) REPLACES
    // mBackground (View.java L20152: setBackgroundDrawable(getDrawable(resid))
    // + requestLayout/invalidate) — the stale-drawable cache must be
    // invalidated when the resid CHANGES, or every later swap on the same
    // view keeps painting the FIRST drawable. Ground truth: OPMT's board
    // (GameActivity.setAllBackgroundResourceValue re-skins all 9 board
    // buttons on every tap: empty/black/white/selected drawables) painted
    // its initial deal forever — the agent's piece selection was applied to
    // the model (bg_resource_id → 0x7f020008 selected-state) but the frames
    // never changed. The resolve-once cache in the render stage
    // (execution_engine.cpp: `if (bg_resource_id != 0 &&
    // bg_resource_path.empty())`) consults bg_resource_path, so clearing it
    // here forces the re-resolution while the per-resid path map keeps
    // repeat lookups cheap.
    void set_bg_resource(uint32_t view_id, uint32_t resid) {
        auto* n = get_or_create_node(view_id, "");
        if (n != nullptr) {
            if (n->bg_resource_id != resid) {
                // AOSP: a different drawable replaces the old one — drop the
                // resolved path cache so the next draw picks the new resid.
                n->bg_resource_path.clear();
                n->bg_drawable_path.clear();
            }
            n->bg_resource_id = resid;
            n->bg_from_xml = false;  // AOSP last-writer law
        }
    }
    // ColorDrawable color capture: obj id → color (AOSP mBackgroundState).
    void record_color_drawable(uint32_t drawable_obj, uint32_t color) {
        color_drawable_colors_[drawable_obj] = color;
    }
    // returns false when the object is not a color-carrying drawable we
    // captured (VectorDrawable/NinePatch/… — honest boundary).
    bool lookup_color_drawable(uint32_t drawable_obj, uint32_t* out) const {
        auto it = color_drawable_colors_.find(drawable_obj);
        if (it == color_drawable_colors_.end() || !out) return false;
        *out = it->second;
        return true;
    }

    // ── S83-B2 §14: code-level LayerDrawable + GradientDrawable capture ──
    // AOSP law: LayerDrawable.<init>(Drawable[]) stores the layer array;
    // setLayerInset(i,l,t,r,b) mutates layer i's insets; View.setBackground
    // parks the object as mBackground (drawn every draw). We mirror the
    // object graph on the shadow side: obj → children(+insets).
    struct GradientState {
        int shape = 0;                    // 0 RECT, 1 OVAL, 2 LINE, 3 RING
        bool has_color = false; uint32_t color = 0;
        float radius = -1.0f;
        bool has_stroke = false; float stroke_w = 0.0f; uint32_t stroke_color = 0;
        float inner_radius = -1.0f, thickness = -1.0f;
        float inner_ratio = -1.0f, thick_ratio = -1.0f;
    };
    void record_gradient_drawable(uint32_t drawable_obj, const GradientState& st) {
        gradient_states_[drawable_obj] = st;
    }
    void mutate_gradient_color(uint32_t drawable_obj, uint32_t color) {
        auto it = gradient_states_.find(drawable_obj);
        if (it != gradient_states_.end()) { it->second.has_color = true; it->second.color = color; }
    }
    bool lookup_gradient_drawable(uint32_t drawable_obj, GradientState* out) const {
        auto it = gradient_states_.find(drawable_obj);
        if (it == gradient_states_.end() || !out) return false;
        *out = it->second;
        return true;
    }
    void record_layer_children(uint32_t layer_obj, const std::vector<uint32_t>& kids) {
        auto& v = layer_children_[layer_obj];
        v.clear();
        for (uint32_t k : kids) v.push_back({k, 0, 0, 0, 0});
    }
    bool record_layer_inset(uint32_t layer_obj, int idx, int l, int t, int r, int b) {
        auto it = layer_children_.find(layer_obj);
        if (it == layer_children_.end() || idx < 0 ||
            idx >= (int)it->second.size()) return false;
        it->second[idx] = {it->second[idx].drawable_obj, l, t, r, b};
        return true;
    }
    const std::vector<ViewNode::CodeLayer>* lookup_layer_children(uint32_t layer_obj) const {
        auto it = layer_children_.find(layer_obj);
        return it == layer_children_.end() ? nullptr : &it->second;
    }

    // S83-B2 §14: materialize a code-level drawable object into the view's
    // background state (AOSP View.mBackground swap law). Resolution order:
    // LayerDrawable children → bg_layers (each child: GradientDrawable state
    // → shape layer, ColorDrawable → color layer; unsupported children skip
    // honestly), then direct GradientDrawable → bg_shape_*, then direct
    // ColorDrawable → bg_color. Returns false for untracked drawables
    // (caller records the honest UNSUPPORTED provenance bit).
    bool apply_code_background(uint32_t view_id, uint32_t drawable_obj) {
        auto* n = get_or_create_node(view_id, "");
        if (n == nullptr) return false;
        n->bg_from_xml = false;   // programmatic write = last-writer law
        auto lit = layer_children_.find(drawable_obj);
        if (lit != layer_children_.end()) {
            n->bg_layers.clear();
            for (const auto& cl : lit->second) {
                ViewNode::BgLayer L;
                if (std::getenv("MINIANDROID_SHAPE_TRACE"))
                    std::cerr << "[S83B2-MAT] child o" << cl.drawable_obj
                              << " grad=" << (gradient_states_.count(cl.drawable_obj) ? 1 : 0)
                              << " color=" << (color_drawable_colors_.count(cl.drawable_obj) ? 1 : 0)
                              << std::endl;
                L.left = cl.left; L.top = cl.top;
                L.right = cl.right; L.bottom = cl.bottom;
                auto git = gradient_states_.find(cl.drawable_obj);
                if (git != gradient_states_.end()) {
                    const auto& st = git->second;
                    L.kind = 2;
                    L.shape_kind = st.shape;
                    L.shape_has_solid = st.has_color;
                    L.shape_solid = st.color;
                    L.shape_radius = st.radius >= 0 ? st.radius : 0.0f;
                    L.shape_has_stroke = st.has_stroke;
                    L.shape_sw = st.stroke_w;
                    L.shape_sc = st.stroke_color;
                    L.shape_inner_r = st.inner_radius;
                    L.shape_thick = st.thickness;
                    L.shape_ir_ratio = st.inner_ratio;
                    L.shape_tk_ratio = st.thick_ratio;
                } else {
                    uint32_t col = 0;
                    if (!lookup_color_drawable(cl.drawable_obj, &col)) continue;
                    L.kind = 1;
                    L.color = col;
                }
                n->bg_layers.push_back(L);
            }
            if (!n->bg_layers.empty()) {
                n->bg_layers_valid = true;
                return true;
            }
            return false;
        }
        auto git = gradient_states_.find(drawable_obj);
        if (git != gradient_states_.end()) {
            const auto& st = git->second;
            n->bg_shape_valid = true;
            n->bg_shape_kind = st.shape;
            n->bg_shape_has_solid = st.has_color;
            n->bg_shape_solid = st.color;
            if (st.radius >= 0) n->bg_shape_corner_radius = st.radius;
            n->bg_shape_has_stroke = st.has_stroke;
            n->bg_shape_stroke_width = st.stroke_w;
            n->bg_shape_stroke_color = st.stroke_color;
            n->bg_shape_inner_radius = st.inner_radius;
            n->bg_shape_thickness = st.thickness;
            n->bg_shape_inner_ratio = st.inner_ratio;
            n->bg_shape_thick_ratio = st.thick_ratio;
            return true;
        }
        uint32_t col = 0;
        if (lookup_color_drawable(drawable_obj, &col)) {
            n->bg_color = col;
            return true;
        }
        return false;
    }

    // EXP-098 (CM-027): Store RLottie animation frame RGBA buffer on the
    // ViewNode. Called by the engine-side setAnimation intercept after
    // rlottie renders the requested frame(s). When the renderer visits
    // this view, it draws anim_frame_rgba at the view's bounds instead of
    // the CM-022 placeholder.
    void set_anim_frame(uint32_t view_id,
                        std::vector<uint8_t> rgba,
                        int w, int h, int total_frames) {
        auto* n = get_or_create_node(view_id, "");
        if (n == nullptr) return;
        n->anim_frame_rgba = std::move(rgba);
        n->anim_w = w;
        n->anim_h = h;
        n->anim_total_frames = total_frames;
        n->anim_current_frame = 0;
    }

    // EXP-098 (CM-027): Mark this view as a pending RLottie animation
    // target. The engine captures (raw_resid, w, h) when
    // RLottieImageView.setAnimation(R.raw.X, w, h) is called; the render
    // stage (with ApkParser access) performs the actual decode.
    void set_anim_pending(uint32_t view_id, int32_t raw_resid,
                          int w, int h) {
        auto* n = get_or_create_node(view_id, "");
        if (n == nullptr) return;
        n->anim_raw_resid = raw_resid;
        n->anim_target_w = w;
        n->anim_target_h = h;
        n->anim_decode_attempted = false;
    }

    // EXP-060: Return ALL view_ids whose class descriptor contains
    // `substring` AND that have a click listener registered.
    // Ordered by view_id descending (most-recently-created first).
    std::vector<uint32_t> find_all_with_click_listener(
        const std::string& class_substring) const;


    // Diagnostics: total node count.
    size_t node_count() const { return nodes_.size(); }

private:
    // WebSettings objects memoized per WebView object id (getSettings law:
    // one settings object per WebView, created at construction in AOSP).
    std::map<uint32_t, uint32_t> view_settings_;
    std::map<uint32_t, std::unique_ptr<ViewNode>> nodes_;
    // S82-GFX F-NEW-158: ColorDrawable object id → captured ARGB color
    // (recorded at ColorDrawable.<init>(I)/setColor(I); read by
    // setBackground(Drawable)/setBackgroundDrawable(Drawable) dispatch).
    std::map<uint32_t, uint32_t> color_drawable_colors_;
    // S83-B2 §14: code-level GradientDrawable states + LayerDrawable children.
    std::map<uint32_t, GradientState> gradient_states_;
    std::map<uint32_t, std::vector<ViewNode::CodeLayer>> layer_children_;
    // F-062: APK-captured compose_view_saveable_id_tag resource id
    // (set once by the interpreter's sget capture; single-threaded).
    static std::atomic<int32_t> compose_saveable_id_key_;
};
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_VIEW_H

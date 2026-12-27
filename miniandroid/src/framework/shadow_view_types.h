// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S31 (Issue #768 BUILD-ARCH): the ViewNode narrow-types header, split
// VERBATIM from shadow_view.h (the S13/S14 validated method — byte-identical
// class body, compatibility re-export kept in shadow_view.h via the
// `using ViewNode = ::miniandroid::framework::ViewNode;` alias, so every
// existing `ViewShadow::ViewNode` spelling keeps resolving unchanged).
// NEW code includes THIS header when it only needs the view-tree data model;
// shadow_view.h remains the include for the ViewShadow dispatch surface.
// The body keeps its original (nested-class) indentation: byte-verbatim law.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_VIEW_TYPES_H
#define MINIANDROID_FRAMEWORK_SHADOW_VIEW_TYPES_H

#include "styled_spans.h"  // text::StyledSpan (the F-NEW-887 span records)

#include <cstdint>
#include <climits>  // INT_MIN (ViewNode geometry sentinels)
#include <cstdio>   // M35: the GEO-WRITE probe (fprintf)
#include <cstdlib>  // M35: the GEO-WRITE probe (getenv/strtoul)
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace miniandroid { namespace framework {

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
        // F-NEW-777 (#757, M32): EXPLICIT-INTENT sticky bit — the walk's
        // clipChildren chain law activates ONLY when the app actually
        // called setClipChildren (the honest-scope gate; see the walk's
        // F-NEW-777 comment for the droidtop evidence: the runtime's
        // adapter-container measured heights are not yet AOSP-faithful,
        // so DEFAULT-ON clipping would amputate real content — e.g. a
        // 189px ListView carrying 8 materialized rows below its bounds,
        // the face the droidtop anchor pins; the M32 anchors_f777 probe
        // MEASURED that amputation: droidtop eb94a551... vs pin
        // 51f4b2e1...; the probe's dooz face d602648e... EQUALS the
        // on-machine pristine binary's face — the f3a1bfa3 pin is
        // env-stale, not a drift).
        bool clip_children_set = false;  // setClipChildren was dispatched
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
        // S597 (#597, W38-B): Activity.registerForContextMenu(View) —
        // AOSP View.performLongClick: a view registered for a context
        // menu is long-pressable EVEN WITH NO OnLongClickListener (the
        // long press routes to showContextMenu → the activity's
        // onCreateContextMenu). The hit-walk claim and the long-press
        // dispatch both honor this flag.
        bool context_menu_registered = false;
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
        // ── S652 (R-NEW-LGEO-TEXTWATCHER): TextView.addTextChangedListener.
        // AOSP TextView keeps an ArrayList<TextWatcher> (mListeners) and
        // fans out in REGISTRATION order around every setText. Stored as a
        // vector, not a single id: apps register several watchers on one
        // field (uNote registers 3 in NoteMain.onCreate).
        std::vector<uint32_t> text_watchers;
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

    // ── M35 (#573): THE 1×1 WRITER PROBE — env-gated geometry watcher ──
    // MINIANDROID_GEO_TRACE=<view_id> instruments every measured_* writer
    // site (framework/bridge/inflater TUs) plus the render-walk observers;
    // =0 traces ALL views. Default-off (one branch when unset): default
    // runs are byte-inert — the MINIANDROID_EXC_CALLERS diagnostic-law
    // shape. Bounded 400 lines/thread. Answers "who writes the ComposeView's
    // collapsed 1x1" (the M34 scoped probe: the wrap_content size-resolution
    // path; evidence run/m34/dooz/fix_census.stderr.log:31563).
    inline long m35_geo_target() {
        static const long t = [] {
            const char* e = std::getenv("MINIANDROID_GEO_TRACE");
            return e ? (long)std::strtoul(e, nullptr, 10) : -1L;
        }();
        return t;
    }
    inline bool m35_geo_match(uint32_t id) {
        const long t = m35_geo_target();
        return t == 0 || (t > 0 && (uint32_t)t == id);
    }
    inline void m35_geo_trace(const ViewNode* n, const char* site) {
        if (n == nullptr || !m35_geo_match(n->view_id)) return;
        static thread_local int budget = 0;
        if (budget >= 400) return;
        ++budget;
        std::fprintf(stderr,
                     "[GEO-WRITE] view=%u class=%s site=%s "
                     "pre=(%d,%d %dx%d) dexv=%d dex=(%dx%d) lp=(%d,%d) "
                     "laid=%d\n",
                     n->view_id, n->class_desc.c_str(), site,
                     n->measured_left, n->measured_top,
                     n->measured_width, n->measured_height,
                     (int)n->dex_measure_valid, n->dex_measured_w,
                     n->dex_measured_h, n->lp_width, n->lp_height,
                     (int)n->laid_out);
    }
    inline void m35_geo_trace_rect(const ViewNode* n, const char* site,
                                    int l, int t, int r, int b) {
        if (n == nullptr || !m35_geo_match(n->view_id)) return;
        static thread_local int budget = 0;
        if (budget >= 400) return;
        ++budget;
        std::fprintf(stderr,
                     "[GEO-WRITE] view=%u class=%s site=%s "
                     "rect=(%d,%d %dx%d) pre=(%d,%d %dx%d) dexv=%d "
                     "dex=(%dx%d) lp=(%d,%d) laid=%d\n",
                     n->view_id, n->class_desc.c_str(), site, l, t,
                     r - l, b - t, n->measured_left, n->measured_top,
                     n->measured_width, n->measured_height,
                     (int)n->dex_measure_valid, n->dex_measured_w,
                     n->dex_measured_h, n->lp_width, n->lp_height,
                     (int)n->laid_out);
    }

}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_VIEW_TYPES_H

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
#include "shadow_view_types.h"  // S31 (#768): ViewNode narrow-types (compat re-export below)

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

    // S31 (#768): ViewNode — the data core — lives in shadow_view_types.h
    // since the types-split; re-exported here so every existing
    // `ViewShadow::ViewNode` spelling (and unqualified ViewNode inside this
    // class) keeps resolving unchanged (the S13/S14 compat-re-export law).
    using ViewNode = ::miniandroid::framework::ViewNode;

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

// touch_dispatcher.cpp — G06 canonical input pipeline implementation.
// Every branch cites its AOSP law anchor (see touch_dispatcher.h header).

#include "touch_dispatcher.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
// S14 G4 (IWYU): direct narrow shadow includes — was transitive via carriers
#include "shadow_threading.h"
#include "shadow_view.h"  // FULL consumer: calls ViewShadow methods (S31 #768 census correction)

namespace miniandroid {
namespace framework {

namespace {
// ── CONT-99 T2 (F-NEW-408): AOSP transformed hit-test law. View.java
// mTransformationInfo + ViewGroup.dispatchTouchEvent: the DOWN point is
// transformed with the child's matrix BEFORE the containment test —
// translation shifts the view's hit rect; scaleX/Y scale it about the
// pivot (lazy center until setPivotX/Y — the F-NEW-359 law). The formula
// is the SAME one the F-NEW-359 draw GeoGuard applies, so what is painted
// is what is tappable (hit == raster). Rotation stays the recorded draw
// frontier: the axis-aligned raster paints an unrotated box, so the hit
// rect must not rotate either (hit never exceeds draw).
struct EffRect { int x, y, w, h; };
inline EffRect eff_rect_of(const ViewNode* n,
                           int bx, int by, int bw, int bh) {
    EffRect r{bx, by, bw, bh};
    if (r.w <= 0 || r.h <= 0) return r;
    const float tx = n->translation_x, ty = n->translation_y;
    const float sx = n->scale_x, sy = n->scale_y;
    if (tx == 0.0f && ty == 0.0f && sx == 1.0f && sy == 1.0f) return r;
    const float px = n->pivot_x_set ? n->pivot_x : r.w / 2.0f;
    const float py = n->pivot_y_set ? n->pivot_y : r.h / 2.0f;
    r.x += (int)std::lround(tx + px * (1.0f - sx));
    r.y += (int)std::lround(ty + py * (1.0f - sy));
    r.w = std::max(0, (int)std::lround(r.w * sx));
    r.h = std::max(0, (int)std::lround(r.h * sy));
    return r;
}
bool node_at(ViewShadow* views, const ViewNode* n, int x, int y) {
    if (!n) return false;
    // F-NEW-373 lever (AOSP MATCH_PARENT law): the appcompat wrapper chain
    // (FitWindowsLinearLayout / ContentFrameLayout / subdecor frames) never
    // runs the engine's layout pass — the render walk draws the app tree by
    // its own absolute boxes — so un-measured wrappers carry the sentinel
    // (-1x-1) box and the containment test rejected the whole subtree at
    // that hop (memory/notes tap-dead, cont70 batch-2 HITPROBE decode).
    // An un-measured wrapper FILLS ITS PARENT (ViewGroup MATCH_PARENT
    // semantics); the root's parent is the window itself.
    int nx = n->x, ny = n->y, nw = n->width, nh = n->height;
    if (nw < 0 || nh < 0) {
        // MATCH_PARENT fill law, recursive: climb to the nearest
        // MATERIALIZED ancestor (the wrapper chain may be several
        // sentinels deep — FitWindows → ContentFrame → DrawerLayout);
        // the climb root fills the window.
        const ViewNode* p =
                (n->parent_id && views) ? views->find_node(n->parent_id)
                                        : nullptr;
        while (p && (p->width < 0 || p->height < 0)) {
            p = (p->parent_id && views) ? views->find_node(p->parent_id)
                                        : nullptr;
        }
        if (p && p->width > 0 && p->height > 0) {
            nx = p->x; ny = p->y; nw = p->width; nh = p->height;
        } else {
            nx = 0; ny = 0;
            nw = (nw < 0) ? 100000 : nw;
            nh = (nh < 0) ? 100000 : nh;
        }
    }
    // F-NEW-638 (W26, opencalc vc53 face): the DEGENERATE-CONTAINER
    // pass-through. A container whose custom onMeasure never runs
    // (com.sothree.slidinguppanel.SlidingUpPanelLayout in OpenCalc)
    // materializes with a 0x0 box while every child holds its real
    // absolute box; the claim walk bounds-checks THE CHILD before
    // descending into its subtree (R-NEW-399), so the 0x0 panel
    // rejected the whole keypad subtree (HITPROBE d=3 id=846 (0,0 0x0)
    // REJECT) and every tap returned target=0. Law: a container WITH
    // CHILDREN and a <=0 box FILLS ITS PARENT for the input walk (the
    // same MATCH_PARENT fill precedent as the sentinel chain above);
    // the deepest-wins recursion still lands on a child's real box.
    // A CHILDLESS 0x0 view keeps rejecting (a truly empty view has no
    // touchable area — the honest AOSP answer).
    if ((nw == 0 || nh == 0) && !n->children.empty()) {
        const ViewNode* p =
                (n->parent_id && views) ? views->find_node(n->parent_id)
                                        : nullptr;
        while (p && (p->width <= 0 || p->height <= 0)) {
            p = (p->parent_id && views) ? views->find_node(p->parent_id)
                                        : nullptr;
        }
        if (p && p->width > 0 && p->height > 0) {
            nx = p->x; ny = p->y; nw = p->width; nh = p->height;
        } else {
            nx = 0; ny = 0;
            nw = 100000;
            nh = 100000;
        }
    }
    // F-NEW-408: the node's own translation + scale-about-pivot move its
    // hit rect with it (AOSP isTransformedTouchPointInView applies the
    // child's matrix before the containment test).
    const EffRect er = eff_rect_of(n, nx, ny, nw, nh);
    return x >= er.x && x < er.x + std::max(1, er.w) && y >= er.y &&
           y < er.y + std::max(1, er.h);
}
constexpr uint32_t kTokenCheckLongPress = HandlerShadow::kFrameworkTokenBase + 1;
constexpr uint32_t kTokenPerformClick   = HandlerShadow::kFrameworkTokenBase + 2;
constexpr uint32_t kTokenUnsetPressed   = HandlerShadow::kFrameworkTokenBase + 3;
}  // namespace

const char* touch_action_name(TouchAction a) {
    switch (a) {
        case TouchAction::DOWN: return "ACTION_DOWN";
        case TouchAction::MOVE: return "ACTION_MOVE";
        case TouchAction::UP: return "ACTION_UP";
        case TouchAction::CANCEL: return "ACTION_CANCEL";
    }
    return "?";
}

// S128 (R-NEW-424, CAP-INPUT-100): run onInterceptTouchEvent along the
// TouchTarget chain — AOSP ViewGroup.dispatchTouchEvent asks EVERY ViewGroup
// in the chain, root-most FIRST (the outermost container decides before its
// descendants). Returns the intercepting view id (0 = nobody intercepted).
// requestDisallowInterceptTouchEvent is a documented boundary (no child-set
// disallow flag API in this runtime yet — recorded in the master worklist).
uint32_t TouchDispatcher::run_intercept_chain(int action, int x, int y,
                                              nlohmann::json* rec) {
    if (!intercept_fn_ || gesture_chain_.size() < 2) return 0;
    for (auto it = gesture_chain_.rbegin(); it != gesture_chain_.rend(); ++it) {
        const auto* n = views_->find_node(*it);
        if (!n || !n->overrides_intercept_touch_event) continue;
        bool intercepted = false;
        const bool dispatched =
            intercept_fn_(*it, action, float(x), float(y), intercepted);
        if (rec) {
            nlohmann::json ask;
            ask["view_id"] = *it;
            ask["dispatched"] = dispatched;
            ask["intercepted"] = intercepted;
            (*rec)["intercept_asked"].push_back(ask);
        }
        if (dispatched && intercepted) return *it;
    }
    return 0;
}

TouchDispatcher::TouchDispatcher(ViewShadow* views, HandlerShadow* handler,
                                 const Config& cfg)
    : views_(views), handler_(handler), cfg_(cfg) {}

// View.java L17044-17047 — touchable = CLICKABLE || LONG_CLICKABLE. The
// explicit `clickable` flag, an android:onClick handler, a registered
// OnClickListener, or a LongClickListener each set the respective AOSP flag
// (setOnLongClickListener → setLongClickable, View.java L5930+).
bool TouchDispatcher::view_touchable(const ViewNode& n) const {
    // S113 law (AOSP WebView.onTouchEvent): a WebView IS a touch target —
    // the browser event pipeline consumes touches inside its bounds.
    if (n.class_desc.find("Landroid/webkit/WebView;") != std::string::npos)
        return true;
    // S122 (R-NEW-417): a DEX-defined view whose class chain OVERRIDES
    // onTouchEvent is a touch target — AOSP View.dispatchTouchEvent walks
    // to the deepest view under the point and runs ITS onTouchEvent; no
    // listener registration is required (klondike GameView board evidence:
    // the custom board view had no listener, so the touchable gate answered
    // false and every board tap resolved target=0).
    if (n.overrides_touch_event) return true;
    // F-NEW-267 (CONT-61): the dispatchTouchEvent override law. AOSP
    // View/ViewGroup: a view whose class chain OVERRIDES dispatchTouchEvent
    // IS a touch target — the override IS the input entry (the framework
    // caller invokes the override; it consumes the whole sequence
    // internally). Compose host evidence (dooz v23): AndroidComposeView
    // (Lt4;) overrides dispatchTouchEvent(MotionEvent)Z and runs the
    // compose hit-test + pointer pipeline internally; the walk previously
    // answered touchable=false for it (the capture only covered inflated
    // custom views) → target=0 → every compose interactive surface
    // tap-dead. Lazy tri-state probe: the dispatcher has no DEX access —
    // the engine-bound probe answers on first query and caches in the
    // node (covers programmatic AND inflated construction paths).
    if (n.overrides_dispatch_touch_event < 0 && dex_override_probe_) {
        n.overrides_dispatch_touch_event =
            dex_override_probe_(n.class_desc, "dispatchTouchEvent") ? 1 : 0;
    }
    if (n.overrides_dispatch_touch_event == 1) return true;
    // F-110e (S62+): a view with an OnTouchListener IS a touch target.
    // AOSP View.dispatchTouchEvent (View.java L16741+): the mOnTouchListener
    // gate runs BEFORE clickability matters — `li.mOnTouchListener != null &&
    // mViewFlags ENABLED && li.mOnTouchListener.onTouch(this, event)` — so a
    // plain (non-clickable) view that called setOnTouchListener receives
    // DOWN. First real hit: anuto GameView (game board) is tap-dead without
    // this arm (target=0 at its own screen coords).
    // S597 (#597, W38-B): a view REGISTERED FOR A CONTEXT MENU is a
    // long-press target — AOSP View.performLongClick → showContextMenu
    // runs with NO OnLongClickListener (Activity.registerForContextMenu
    // only registers the context-menu interest; the hit-walk previously
    // found NO TARGET and the gesture died before any dispatch).
    return n.clickable || n.long_clickable || !n.onClick_handler.empty() ||
           n.click_listener_id != 0 || !n.click_listener_class.empty() ||
           n.long_click_listener_id != 0 || n.touch_listener_id != 0 ||
           n.context_menu_registered;
}

uint32_t TouchDispatcher::schedule(TokenState& slot, const char* label,
                                   int64_t delay_ms) {
    unschedule(slot);  // AOSP re-posts a single callback object per view slot.
    if (!handler_) return 0;
    uint32_t token = 0;
    if (std::string(label) == "CheckForLongPress") token = kTokenCheckLongPress;
    else if (std::string(label) == "PerformClick") token = kTokenPerformClick;
    else token = kTokenUnsetPressed;
    slot.id = token;
    slot.label = label;
    handler_->enqueue_framework(slot.id, delay_ms,
                                std::string("framework:") + label);
    return slot.id;
}

void TouchDispatcher::unschedule(TokenState& slot) {
    if (slot.id != 0 && handler_) handler_->remove_callbacks(slot.id);
    slot.id = 0;
}

void TouchDispatcher::reset_gesture() {
    unschedule(tok_check_long_press_);
    unschedule(tok_perform_click_);
    unschedule(tok_unset_pressed_);
    gesture_target_ = 0;
    gesture_chain_.clear();
    pressed_ = false;
    has_performed_long_press_ = false;
    touch_listener_owns_ = false;  // F-110e
}

// S129 (R-NEW-426, CAP-INPUT-110): the DOWN response law shared by the
// normal target path and the delegate-retarget path. Body = the View.java
// processing that ran inline for every DOWN since G06: disabled law →
// OnTouchListener/onTouchEvent override arm (F-110e/S122) → pressed
// feedback + 500ms long-press arming.
void TouchDispatcher::apply_down_response_(uint32_t target, int x, int y,
                                           nlohmann::json* rec,
                                           bool& consumed) {
    const auto* n = views_->find_node(target);
    if (!n) {
        consumed = false;
        return;
    }
    const bool touchable = view_touchable(*n);

    if (!n->enabled) {
        // DISABLED law (View.java L17049-17057): a disabled touchable
        // view CONSUMES the sequence but does not respond — no press,
        // no long-press scheduling.
        if (rec) {
            (*rec)["consumed"] = touchable;
            (*rec)["disabled_law"] = true;
            (*rec)["law"] = "View.java L17049-17057: disabled view consumes "
                            "without response";
        }
        consumed = touchable;
        return;
    }

    // F-110e (S62+): OnTouchListener DOWN arm. AOSP
    // View.dispatchTouchEvent (View.java L16741-16760): if the
    // listener exists and ENABLED, onTouch(DOWN) runs FIRST; when it
    // returns true the result is consumed and the internal
    // touch-event processing (pressed feedback, long-press arming,
    // PerformClick) is skipped entirely.
    // F-110e (S62+) + S122 (R-NEW-417): OnTouchListener DOWN arm,
    // extended to the view's OWN onTouchEvent override — AOSP
    // View.dispatchTouchEvent: no listener OR listener returning
    // false falls into onTouchEvent(ACTION_DOWN); a custom board
    // view (klondike GameView) handles the gesture there.
    // F-NEW-267 (CONT-61): extended to the dispatchTouchEvent override —
    // the compose host gate (the tri-state was probed during the claim).
    if ((n->touch_listener_id != 0 || n->overrides_touch_event ||
         n->overrides_dispatch_touch_event == 1) &&
        touch_fn_) {
        bool consumed_by_listener = false;
        const bool dispatched = touch_fn_(target, 0 /*ACTION_DOWN*/,
                                          float(x), float(y),
                                          consumed_by_listener);
        if (rec) {
            (*rec)["touch_dispatched"] = dispatched;
            (*rec)["touch_listener_consumed"] = consumed_by_listener;
        }
        if (dispatched && consumed_by_listener) {
            touch_listener_owns_ = true;
            consumed = true;
            return;
        }
    }
    // Enabled + touchable: DOWN shows pressed feedback immediately
    // (non-scrolling-container law, View.java L17119-17125) and arms
    // the 500ms long-press check (checkForLongClick).
    press(target, x, y, rec);
    has_performed_long_press_ = false;
    schedule(tok_check_long_press_, "CheckForLongPress",
             cfg_.long_press_timeout_ms);
    if (rec) (*rec)["long_press_armed_ms"] = cfg_.long_press_timeout_ms;
    consumed = true;
}

// S129 (R-NEW-426, CAP-INPUT-110): consult `owner`'s TouchDelegate for a
// DOWN at (x,y). AOSP TouchDelegate.onTouchEvent DOWN arm:
//   mDelegateTargeted = mBounds.contains(x, y);
//   sendToDelegate = mDelegateTargeted;
//   ... event.setLocation(mDelegateView.getWidth() / 2,
//                         mDelegateView.getHeight() / 2);
//   handled = mDelegateView.dispatchTouchEvent(event);
// mBounds are OWNER-LOCAL (ctor doc) → translated by the owner's absolute
// origin here (the render layout stores absolute node geometry).
bool TouchDispatcher::consult_delegate_down_(uint32_t owner, int x, int y,
                                             uint32_t root_id,
                                             nlohmann::json* rec) {
    const auto* on = views_->find_node(owner);
    if (!on || on->touch_delegate_view == 0) return false;
    const int bl = on->x + on->delegate_bounds_left;
    const int bt = on->y + on->delegate_bounds_top;
    const int br = on->x + on->delegate_bounds_right;
    const int bb = on->y + on->delegate_bounds_bottom;
    // AOSP DOWN arm: EXACT mBounds (no slop on DOWN; the slop bounds
    // gate only the MOVE/UP follow-through).
    if (!(x >= bl && x < br && y >= bt && y < bb)) return false;
    const uint32_t dv = on->touch_delegate_view;
    const auto* dn = views_->find_node(dv);
    if (!dn) return false;

    delegate_ = DelegateState{true, owner, dv, bl, bt, br, bb,
                              cfg_.touch_slop_px};
    // Retarget the gesture to the delegate view (TouchTarget chain: the
    // delegate plus every ancestor up to the dispatch root).
    gesture_target_ = dv;
    gesture_chain_.clear();
    for (uint32_t cur = dv; cur != 0;) {
        gesture_chain_.push_back(cur);
        const auto* cn = views_->find_node(cur);
        if (!cn || cn->parent_id == 0 || cn->view_id == root_id) break;
        cur = cn->parent_id;
    }
    // AOSP: setLocation(w/2, h/2) — the event lands at the delegate's
    // center in the delegate's LOCAL space = origin + center absolute.
    const int cx = dn->x + dn->width / 2;
    const int cy = dn->y + dn->height / 2;
    down_x_ = cx;
    down_y_ = cy;  // PerformClick carries the translated point
    if (rec) {
        (*rec)["delegate_law"] = true;
        (*rec)["delegate_owner_view_id"] = owner;
        (*rec)["delegate_view_id"] = dv;
        (*rec)["delegate_bounds_abs"] = {bl, bt, br, bb};
        (*rec)["event_translated_to"] = {cx, cy};
        (*rec)["target_view_id"] = dv;
        (*rec)["touch_target_chain"] = gesture_chain_;
        (*rec)["target_class"] = dn->class_desc;
    }
    // The delegate's OWN dispatchTouchEvent law follows (disabled gate,
    // listener arm, press + long-press) — the same View.java processing.
    bool consumed = false;
    apply_down_response_(dv, cx, cy, rec, consumed);
    if (rec) (*rec)["consumed"] = consumed;
    return true;
}

// S129 (R-NEW-426, CAP-INPUT-110): the AOSP fallback arm. When NO child
// claims the DOWN, ViewGroup.dispatchTouchEvent falls through to
// dispatchTransformedTouchEvent(child=null) → View.dispatchTouchEvent →
// View.onTouchEvent — where the delegate is consulted (L17060-17064).
// The candidate is the DEEPEST VISIBLE view containing the point
// (touchability NOT required — AOSP isTransformedTouchPointInView gates on
// visibility only); on failure the recursion unwinds through the
// ancestors' onTouchEvent arms, so each ancestor's delegate is consulted
// in turn, deepest first.
bool TouchDispatcher::consult_fallback_delegates_(uint32_t root_id, int x,
                                                  int y, nlohmann::json* rec) {
    uint32_t candidate = 0;
    // CONT-99 T2 (F-NEW-408): the fallback walk threads the SAME ancestor
    // scroll(+)/translation(−) offset the claim walk does (the deepest
    // visible view containing the TRANSFORMED point wins).
    std::function<void(uint32_t, int, int)> walk = [&](uint32_t id, int ax,
                                                       int ay) {
        const auto* n = views_->find_node(id);
        if (!n || n->visibility != 0) return;
        if (node_at(views_, n, x + ax, y + ay)) candidate = id;  // deepest wins
        for (auto cit = n->children.rbegin(); cit != n->children.rend();
             ++cit)
            walk(*cit,
                 ax + n->scroll_x - (int)std::lround(n->translation_x),
                 ay + n->scroll_y - (int)std::lround(n->translation_y));
    };
    walk(root_id, 0, 0);
    for (uint32_t cur = candidate; cur != 0;) {
        if (consult_delegate_down_(cur, x, y, root_id, rec)) {
            if (rec) (*rec)["fallback_delegate_law"] = true;
            return true;
        }
        if (cur == root_id) break;
        const auto* cn = views_->find_node(cur);
        cur = cn ? cn->parent_id : 0;
    }
    return false;
}

void TouchDispatcher::press(uint32_t view_id, int x, int y,
                            nlohmann::json* rec) {
    if (auto* n = views_->find_node(view_id)) {
        if (!n->pressed) {
            n->pressed = true;
            // View.setPressed → drawableStateChanged → the state-list
            // background re-resolves against the new state on the next draw
            // (G06 §5: input → state → render).
            if (rec) (*rec)["state_changes"].push_back("setPressed(true)");
        }
    }
    (void)x; (void)y;
}

void TouchDispatcher::unpress(uint32_t view_id, nlohmann::json* rec) {
    if (auto* n = views_->find_node(view_id)) {
        if (n->pressed) {
            n->pressed = false;
            if (rec) (*rec)["state_changes"].push_back("setPressed(false)");
        }
    }
}

nlohmann::json TouchDispatcher::dispatch(uint32_t root_id,
                                         const TouchEvent& ev) {
    nlohmann::json rec;
    rec["action"] = touch_action_name(ev.action);
    rec["x"] = ev.x;
    rec["y"] = ev.y;
    rec["virtual_ms"] = handler_ ? handler_->virtual_now_ms() : 0;
    rec["state_changes"] = nlohmann::json::array();
    rec["root_id"] = root_id;

    switch (ev.action) {
        case TouchAction::DOWN: {
            // A fresh DOWN starts a new gesture (a stray DOWN without a
            // preceding UP/CANCEL is hostile — reset defensively so no
            // stale callbacks of the old gesture leak into the new one).
            reset_gesture();
            delegate_ = DelegateState{};  // S129: fresh per-gesture state
            down_x_ = ev.x;
            down_y_ = ev.y;

            // Touch-target law: deepest VISIBLE view under the point that is
            // CLICKABLE/LONG_CLICKABLE. Target selection ignores `enabled`
            // (ViewGroup.getTouchTarget → canViewReceivePointerEvents checks
            // visibility only); the response gating is the disabled law.
            // ────────────────────────────────────────────────────────────
            // R-NEW-399 (S79) — AOSP ViewGroup child-dispatch law: children
            // are bounds-checked INDEPENDENTLY of their ancestors. In AOSP,
            // ViewGroup.dispatchTouchEvent iterates the child list and asks
            // isTransformedTouchPointInView(x, y, child) PER CHILD; the
            // parent's own bounds never gate the descent. The previous walk
            // returned (pruned the subtree) whenever an ANCESTOR's node
            // geometry did not contain the point — so any stale/unmeasured
            // ancestor (e.g. a custom-view root inflated as -1x-1, or an
            // inflated-but-shadow-unmeasured RelativeLayout chain) made
            // every descendant tap-dead (target=0) even though the render
            // layout placed the children correctly on screen. Evidence:
            // fishrings board taps at (540,960)/(270,960)/(810,960) →
            // target=0 while the board paints (run/s79_reproofs/fishrings_s10).
            // MINIANDROID_HITPROBE=1 logs every walked node (render-neutral,
            // stderr-only probe) to keep the producer trace inspectable.
            // ────────────────────────────────────────────────────────────
            // S128 (R-NEW-424, CAP-INPUT-102 TouchTarget law): children are
            // iterated in REVERSE draw order (AOSP ViewGroup.dispatchTouchEvent
            // walks `for (int i = childrenCount - 1; i >= 0; i--)`): the
            // TOPMOST-drawn sibling at the point wins — first-in-order used to
            // win overlaps, which hands the gesture to a view painted UNDER
            // its later sibling (z-order inversion).
            uint32_t target = 0;
            const bool hitprobe = getenv("MINIANDROID_HITPROBE") != nullptr;
            // 371-CLOSEOUT: AOSP ViewGroup.dispatchTouchEvent claim law.
            // The previous walk kept OVERWRITING the target with every
            // later-walked hit — the LAST walked (lowest-z) sibling won,
            // inverting z-order. AOSP walks children in reverse draw order
            // and STOPS at the first child whose subtree claims the point
            // (dispatchTransformedTouchEvent true → mFirstTouchTarget =
            // child; break). Evidence (suntimes WelcomeActivity): the
            // ViewPager was default-measured to the full window and the
            // Next/Back buttons are LATER siblings drawn on top — the old
            // walk handed every bottom-bar tap to the ViewPager (target=
            // pager id, 4×) and the wizard never advanced; the AOSP claim
            // law gives the tap to the topmost claiming view (the button).
            // CONT-99 T2 (F-NEW-408): (ax, ay) maps the window event point
            // into the CURRENT subtree's laid-out space: descending through
            // an ancestor ADDS its scroll (AOSP transformMotionEventToLocal
            // applies the parent's scroll offset) and SUBTRACTS its
            // translation (the draw walk shifts the subtree by the
            // ancestor's translation — the point must shift back). Each
            // node's OWN translation/scale are applied inside node_at via
            // eff_rect_of (hit rect moves with the view).
            std::function<uint32_t(uint32_t, int, int, int)> claim =
                [&](uint32_t id, int depth, int ax, int ay) -> uint32_t {
                const auto* n = views_->find_node(id);
                if (!n || n->visibility != 0) return 0;
                const int px = ev.x + ax, py = ev.y + ay;
                for (auto cit = n->children.rbegin();
                     cit != n->children.rend(); ++cit) {
                    const auto* cn = views_->find_node(*cit);
                    if (!cn) continue;
                    if (hitprobe)
                        std::cerr << "[HITPROBE] d=" << (depth + 1)
                                  << " id=" << *cit << " " << cn->class_desc
                                  << " (" << cn->x << "," << cn->y << " "
                                  << cn->width << "x" << cn->height
                                  << ") vis=" << cn->visibility
                                  << " at="
                                  << node_at(views_, cn, px, py)
                                  << (cn->visibility == 0 &&
                                              node_at(views_, cn, px, py)
                                          ? " contains → dispatch"
                                          : " REJECT")
                                  << std::endl;
                    if (cn->visibility != 0) continue;
                    if (!node_at(views_, cn, px, py)) continue;
                    uint32_t t = claim(
                        *cit, depth + 1,
                        ax + n->scroll_x -
                            (int)std::lround(n->translation_x),
                        ay + n->scroll_y -
                            (int)std::lround(n->translation_y));
                    if (t != 0) return t;  // first topmost claimant wins
                }
                const bool at = node_at(views_, n, px, py);
                if (hitprobe)
                    std::cerr << "[HITPROBE] d=" << depth << " id=" << id
                              << " " << n->class_desc << " (" << n->x << ","
                              << n->y << " " << n->width << "x" << n->height
                              << ") at=" << at << " touchable="
                              << view_touchable(*n) << " kids="
                              << n->children.size() << std::endl;
                // No child claimed the DOWN → the node itself is the touch
                // target when its own onTouchEvent would handle it.
                // ── CONT-102 (F-NEW-432 companion): the AdapterView
                // self-target law (AOSP AbsListView.onTouchEvent — a
                // ListView/GridView IS clickable by contract: it claims
                // the DOWN itself and resolves the item by position at
                // UP). Claimable when it carries an item click listener —
                // the materialized rows are plain non-clickable children,
                // so without this arm the whole list is tap-dead
                // (c102d evidence: tap (500,950) target=0).
                if (at && (view_touchable(*n) ||
                           ((n->class_desc.find("ListView;") !=
                                 std::string::npos ||
                             n->class_desc.find("GridView;") !=
                                 std::string::npos ||
                             n->class_desc.find("AbsListView;") !=
                                 std::string::npos ||
                             n->class_desc.find("Spinner;") !=
                                 std::string::npos) &&
                            n->item_click_listener_id != 0)))
                    return id;
                return 0;
            };
            target = claim(root_id, 0, 0, 0);
            gesture_target_ = target;
            // S128 (CAP-INPUT-102): capture the TouchTarget chain — the
            // target plus every ancestor up to the dispatch root. AOSP: each
            // ViewGroup in the chain holds its own mFirstTouchTarget; MOVE/UP
            // dispatch through the chain (and the intercept pass runs along
            // it) instead of re-hit-testing.
            gesture_chain_.clear();
            for (uint32_t cur = target; cur != 0;) {
                gesture_chain_.push_back(cur);
                const auto* cn = views_->find_node(cur);
                if (!cn || cn->parent_id == 0 || cn->view_id == root_id) break;
                cur = cn->parent_id;
            }
            rec["target_view_id"] = target;
            rec["touch_target_chain"] = gesture_chain_;
            if (const auto* tn = views_->find_node(target))
                rec["target_class"] = tn->class_desc;
            if (target == 0) {
                // S129 (R-NEW-426, CAP-INPUT-110): AOSP fallback arm — no
                // child claimed the DOWN, so the deepest visible view (and
                // then its ancestors) runs View.onTouchEvent, where the
                // TouchDelegate is consulted BEFORE the clickable switch
                // (View.java L17060-17064).
                if (consult_fallback_delegates_(root_id, ev.x, ev.y, &rec)) {
                    rec["consumed"] = true;
                    break;
                }
                rec["consumed"] = false;
                rec["law"] = "no touch target — dispatchTouchEvent returns "
                             "false, no listener dispatch";
                break;
            }
            // S128 (CAP-INPUT-100): intercept pass at DOWN. AOSP
            // ViewGroup.dispatchTouchEvent asks onInterceptTouchEvent(DOWN)
            // on the ViewGroups of the chain (root-most first) BEFORE the
            // child is handed the event; a true return retargets the gesture
            // to the intercepting ViewGroup itself (its own onTouchEvent
            // processing follows — pressed/long-press arms below if it is
            // touchable).
            if (const uint32_t interceptor =
                    run_intercept_chain(0 /*ACTION_DOWN*/, ev.x, ev.y, &rec)) {
                gesture_target_ = interceptor;
                gesture_chain_.clear();
                for (uint32_t cur = interceptor; cur != 0;) {
                    gesture_chain_.push_back(cur);
                    const auto* cn = views_->find_node(cur);
                    if (!cn || cn->parent_id == 0 || cn->view_id == root_id)
                        break;
                    cur = cn->parent_id;
                }
                rec["intercepted_at_down"] = true;
                rec["intercept_view_id"] = interceptor;
                rec["target_view_id"] = interceptor;
                rec["touch_target_chain"] = gesture_chain_;
                target = interceptor;
                const auto* tn2 = views_->find_node(target);
                if (tn2) rec["target_class"] = tn2->class_desc;
            }
            // S129 (R-NEW-426, CAP-INPUT-110): the target's OWN delegate —
            // AOSP order: interception already ran above; the target's
            // View.onTouchEvent consults mTouchDelegate BEFORE the
            // clickable switch (View.java L17060-17064).
            if (consult_delegate_down_(target, ev.x, ev.y, root_id, &rec)) {
                rec["consumed"] = true;
                break;
            }
            // S129: the DOWN response law (disabled gate → listener arm →
            // press + long-press) — extracted verbatim into the shared
            // helper so the delegate-retarget path runs the SAME law.
            bool consumed = false;
            apply_down_response_(target, ev.x, ev.y, &rec, consumed);
            rec["consumed"] = consumed;
            break;
        }

        case TouchAction::MOVE: {
            if (gesture_target_ == 0) {
                rec["consumed"] = false;
                break;
            }
            // S128 (CAP-INPUT-100): mid-gesture interception. AOSP
            // ViewGroup.dispatchTouchEvent runs onInterceptTouchEvent(MOVE)
            // along the chain BEFORE handing MOVE to the captured target; a
            // true return sends ACTION_CANCEL to the child and the ViewGroup
            // owns the gesture from that point (scrolling containers law).
            if (const uint32_t interceptor =
                    run_intercept_chain(1 /*ACTION_MOVE*/, ev.x, ev.y, &rec)) {
                if (touch_listener_owns_ && touch_fn_) {
                    bool consumed_by_listener = false;
                    touch_fn_(gesture_target_, 3 /*ACTION_CANCEL*/, ev.x,
                              ev.y, consumed_by_listener);
                    rec["cancel_dispatched_to_listener"] = true;
                }
                unpress(gesture_target_, &rec);
                unschedule(tok_check_long_press_);
                rec["intercepted_mid_gesture"] = true;
                rec["intercept_view_id"] = interceptor;
                rec["cancel_sent_to"] = gesture_target_;
                gesture_target_ = interceptor;
                gesture_chain_.clear();
                for (uint32_t cur = interceptor; cur != 0;) {
                    gesture_chain_.push_back(cur);
                    const auto* cn = views_->find_node(cur);
                    if (!cn || cn->parent_id == 0 || cn->view_id == root_id)
                        break;
                    cur = cn->parent_id;
                }
                rec["touch_target_chain"] = gesture_chain_;
                touch_listener_owns_ = false;
                const auto* in = views_->find_node(interceptor);
                if (in && in->enabled && view_touchable(*in)) {
                    press(interceptor, ev.x, ev.y, &rec);
                    has_performed_long_press_ = false;
                    schedule(tok_check_long_press_, "CheckForLongPress",
                             cfg_.long_press_timeout_ms);
                }
                rec["consumed"] = true;
                rec["law"] = "ViewGroup.dispatchTouchEvent: mid-gesture "
                             "interception CANCELs the child target and "
                             "retargets the ViewGroup";
                break;
            }
            const auto* n = views_->find_node(gesture_target_);
            const bool touchable = n ? view_touchable(*n) : false;
            // ── CONT-102 (F-NEW-432 companion): the AdapterView self-target
            // claim law extends to the UP arm — AbsListView.onTouchEvent
            // owns the whole gesture (DOWN→UP→item click) even though no
            // View.OnClickListener exists on the list itself.
            const bool adapter_self =
                n && n->item_click_listener_id != 0 &&
                (n->class_desc.find("ListView;") != std::string::npos ||
                 n->class_desc.find("GridView;") != std::string::npos ||
                 n->class_desc.find("AbsListView;") != std::string::npos ||
                 n->class_desc.find("Spinner;") != std::string::npos);
            if (!n || !n->enabled || (!touchable && !adapter_self)) {
                rec["consumed"] = touchable;
                break;
            }
            // S129 (R-NEW-426, CAP-INPUT-110): delegate MOVE forwarding —
            // AOSP TouchDelegate.onTouchEvent MOVE arm: sendToDelegate =
            // mDelegateTargeted; hit = mSlopBounds.contains(x, y);
            // hit → setLocation(delegate w/2, h/2); !hit → setLocation(
            // -(slop*2), -(slop*2)) (outside, so pressed tracking clears).
            int fx = ev.x, fy = ev.y;
            if (delegate_.targeted && gesture_target_ == delegate_.delegate) {
                const auto* dn = views_->find_node(delegate_.delegate);
                if (delegate_.in_slop_bounds(ev.x, ev.y) && dn) {
                    fx = dn->x + dn->width / 2;
                    fy = dn->y + dn->height / 2;
                    rec["delegate_move_hit"] = true;
                } else if (dn) {
                    fx = dn->x - 2 * delegate_.slop;
                    fy = dn->y - 2 * delegate_.slop;
                    rec["delegate_move_outside_slop_bounds"] = true;
                }
            }
            // S129 (R-NEW-425, CAP-INPUT-108): MOVE delivery law — AOSP
            // dispatchTransformedTouchEvent delivers EVERY event of the
            // gesture to the captured target's OnTouchListener/onTouchEvent
            // (VelocityTracker.addMovement and GestureDetector.onScroll
            // receive the MOVE stream; S128 only delivered DOWN/UP, which
            // left every drag-driven app path starved of moves).
            if (touch_fn_ &&
                (n->touch_listener_id != 0 || n->overrides_touch_event)) {
                bool consumed_by_listener = false;
                const bool dispatched =
                    touch_fn_(gesture_target_, 2 /*ACTION_MOVE (AOSP code)*/,
                              float(fx), float(fy), consumed_by_listener);
                rec["move_dispatched"] = dispatched;
                rec["move_consumed"] = consumed_by_listener;
            }
            // Lenient move law (View.java L17198-17208): leaving the button
            // bounds beyond touch slop removes the tap + long-press callbacks
            // and clears pressed (AOSP pointInView + mTouchSlop margin).
            // CONT-99 T2 (F-NEW-408): the slop frame is the node's
            // TRANSFORMED rect (eff_rect_of — same law as the DOWN claim),
            // so a translated/scaled target keeps its gesture alive.
            const int slop = cfg_.touch_slop_px;
            const EffRect ger = eff_rect_of(n, n->x, n->y, n->width, n->height);
            const bool inside =
                fx >= ger.x - slop && fx < ger.x + std::max(1, ger.w) + slop &&
                fy >= ger.y - slop && fy < ger.y + std::max(1, ger.h) + slop;
            if (!inside) {
                unschedule(tok_check_long_press_);
                unpress(gesture_target_, &rec);
                rec["moved_outside"] = true;
                rec["law"] = "View.java L17198-17208: MOVE outside touch slop "
                             "cancels press + long-press";
            }
            rec["consumed"] = true;
            break;
        }

        case TouchAction::UP: {
            if (gesture_target_ == 0) {
                rec["consumed"] = false;
                break;
            }
            auto* n = views_->find_node(gesture_target_);
            const bool touchable = n ? view_touchable(*n) : false;
            rec["target_view_id"] = gesture_target_;
            if (delegate_.targeted && gesture_target_ == delegate_.delegate) {
                // S129 (R-NEW-426): UP forwards while mDelegateTargeted —
                // the slop-bounds hit only affects the EVENT LOCATION (our
                // UP law is location-independent: the pressed flag gates
                // the click), so record the arm without altering the law.
                rec["delegate_up_forwarded"] = true;
            }
            // ── CONT-102 (F-NEW-432 companion): the AdapterView self-target
            // law extends to the UP arm — AbsListView.onTouchEvent owns the
            // whole gesture (DOWN→UP→item click) even though no
            // View.OnClickListener exists on the list itself (c102d
            // evidence: tap target=46, UP aborted at the touchable gate).
            const bool adapter_self_up =
                n && n->item_click_listener_id != 0 &&
                (n->class_desc.find("ListView;") != std::string::npos ||
                 n->class_desc.find("GridView;") != std::string::npos ||
                 n->class_desc.find("AbsListView;") != std::string::npos ||
                 n->class_desc.find("Spinner;") != std::string::npos);
            if (!n || (!touchable && !adapter_self_up)) {
                rec["consumed"] = false;
                reset_gesture();
                break;
            }
            if (!n->enabled) {
                // DISABLED law: UP consumes, clears any pressed state,
                // never clicks (View.java L17051-17054).
                unpress(gesture_target_, &rec);
                rec["consumed"] = touchable;
                rec["disabled_law"] = true;
                reset_gesture();
                break;
            }
            // F-110e (S62+): OnTouchListener UP arm — when the listener
            // consumed the DOWN it owns the whole gesture (AOSP law: no
            // internal handling → no PerformClick post).
            if (touch_listener_owns_ && touch_fn_) {
                bool consumed_by_listener = false;
                const bool dispatched =
                    touch_fn_(gesture_target_, 1 /*ACTION_UP*/, ev.x, ev.y,
                              consumed_by_listener);
                rec["touch_dispatched"] = dispatched;
                rec["touch_listener_consumed"] = consumed_by_listener;
                rec["consumed"] = dispatched;
                reset_gesture();
                break;
            }
            const bool was_pressed = n->pressed;
            rec["was_pressed"] = was_pressed;
            if (was_pressed) {
                // View.java L17152-17154: removeLongPressCallback.
                unschedule(tok_check_long_press_);
                // View.java L17140-17143: focus is taken FIRST; focusTaken
                // suppresses the PerformClick post (that is the law by which
                // a focusable-in-touch-mode view (EditText) takes focus on
                // tap without firing onClick).
                bool focus_taken = false;
                if (n->focusable && n->focusable_in_touch_mode && !n->focused) {
                    n->focused = true;
                    focus_taken = true;
                    rec["state_changes"].push_back("requestFocus(true)");
                }
                if (!focus_taken && !has_performed_long_press_) {
                    // View.java L17163-17168: post(PerformClick) — the click
                    // runs on the ONE main queue AFTER pending state updates.
                    schedule(tok_perform_click_, "PerformClick", 0);
                    rec["click_posted"] = true;
                }
                // View.java L17174-17179: UnsetPressedState is posted on
                // every pressed-UP (long-press or not) at
                // PRESSED_STATE_DURATION — pressed clears from the queue.
                schedule(tok_unset_pressed_, "UnsetPressedState",
                         cfg_.pressed_state_duration_ms);
            }
            // A consumed long press suppresses the UP click
            // (mHasPerformedLongPress law — GOLDEN-02 regression anchor).
            if (has_performed_long_press_) rec["up_click_suppressed"] = true;
            rec["consumed"] = true;
            break;
        }

        case TouchAction::CANCEL: {
            // View.java L17172-17184: setPressed(false) + removeTapCallback +
            // removeLongPressCallback + flag reset. The gesture ends; the
            // next DOWN starts clean. S129: TouchDelegate.onTouchEvent
            // CANCEL arm clears mDelegateTargeted.
            delegate_.targeted = false;
            unschedule(tok_check_long_press_);
            unschedule(tok_perform_click_);
            unschedule(tok_unset_pressed_);
            if (gesture_target_ != 0) unpress(gesture_target_, &rec);
            rec["consumed"] = gesture_target_ != 0;
            reset_gesture();
            rec["law"] = "View.java L17172-17184: CANCEL cleanup";
            break;
        }
    }

    trace_.push_back(rec);
    return rec;
}

bool TouchDispatcher::fire_framework_callback(uint32_t token,
                                              nlohmann::json* record) {
    if (token < HandlerShadow::kFrameworkTokenBase) return false;
    nlohmann::json rec;
    rec["virtual_ms"] = handler_ ? handler_->virtual_now_ms() : 0;

    if (token == kTokenCheckLongPress) {
        rec["callback"] = "CheckForLongPress";
        tok_check_long_press_.id = 0;
        const uint32_t t = gesture_target_;
        const auto* n = t ? views_->find_node(t) : nullptr;
        rec["target_view_id"] = t;
        if (n && n->pressed && !has_performed_long_press_ && n->enabled) {
            bool consumed = false;
            bool dispatched =
                long_click_fn_ ? long_click_fn_(t, consumed) : false;
            // View.java CheckForLongPress:
            //   if (performLongClick()) mHasPerformedLongPress = true;
            // → the UP click is suppressed.
            if (dispatched && consumed) {
                has_performed_long_press_ = true;
                rec["long_press_consumed"] = true;
            } else {
                rec["long_press_consumed"] = false;
            }
            rec["dispatched"] = dispatched;
        }
    } else if (token == kTokenPerformClick) {
        rec["callback"] = "PerformClick";
        tok_perform_click_.id = 0;
        const uint32_t t = gesture_target_;
        rec["target_view_id"] = t;
        if (t != 0) {
            const auto* n = views_->find_node(t);
            if (n && n->enabled) {
                // View.performClick → dispatch onClick through real DEX.
                rec["click_dispatched"] = click_fn_ ? click_fn_(t, down_x_, down_y_) : false;
            } else {
                rec["click_dispatched"] = false;
                rec["disabled_law"] = true;
            }
        }
    } else if (token == kTokenUnsetPressed) {
        rec["callback"] = "UnsetPressedState";
        tok_unset_pressed_.id = 0;
        const uint32_t t = gesture_target_;
        rec["target_view_id"] = t;
        if (t != 0) unpress(t, &rec);
    } else {
        // Unknown/stale framework token — hostile-input safe: ignore.
        rec["callback"] = "UNKNOWN_TOKEN";
        rec["token"] = token;
        if (record) *record = rec;
        trace_.push_back(rec);
        return false;
    }
    if (record) *record = rec;
    trace_.push_back(rec);
    return true;
}

}  // namespace framework
}  // namespace miniandroid

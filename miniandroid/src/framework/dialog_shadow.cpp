// CAMPAIGN 013 B1 — Dialog / Toast / ArrayAdapter shadow implementation.
// See dialog_shadow.h for the architecture rationale.

#include "dialog_shadow.h"
#include "shadow_registry.h"  // S13 split: registry_->find_as (direct, was carrier)
#include "shadow_allocator.h"  // S13 split: heap_-> field/element access
#include "shadow_view.h"
#include "../resources/resource_runtime.h"  // GP-COMPOSE-001
#include "../renderer/software_renderer.h"

#include <algorithm>
#include <iostream>

namespace miniandroid { namespace framework {

// ─────────────────────────────────────────────────────────────────────────
// DialogShadow
// ─────────────────────────────────────────────────────────────────────────

ViewShadow* DialogShadow::views() {
    if (!view_shadow_ && registry_) {
        view_shadow_ = registry_->find_as<ViewShadow>();
    }
    return view_shadow_;
}

DialogWindow* DialogShadow::window_by_obj(uint32_t obj_id) {
    auto it = owner_index_.find(obj_id);
    if (it == owner_index_.end()) return nullptr;
    if (it->second >= windows_.size()) return nullptr;
    return &windows_[it->second];
}

DialogWindow* DialogShadow::window_by_view_root(uint32_t view_id) {
    for (auto& w : windows_) {
        if (w.decor_root_id == view_id) return &w;
    }
    return nullptr;
}

uint32_t DialogShadow::listener_for_click(uint32_t dialog_obj_id, int which,
                                          int* which_out) {
    DialogWindow* win = window_by_obj(dialog_obj_id);
    if (!win) return 0;
    *which_out = which;
    if (which >= 0) return win->item_listener;      // list row
    if (which == -1) return win->positive.listener; // BUTTON_POSITIVE
    if (which == -2) return win->negative.listener; // BUTTON_NEGATIVE
    if (which == -3) return win->neutral.listener;  // BUTTON_NEUTRAL
    return 0;
}

void DialogShadow::resolve_strings(
        const std::function<std::string(int32_t)>& resolver) {
    for (auto& w : windows_) {
        if (w.title.empty() && w.title_resid != 0) w.title = resolver(w.title_resid);
        if (w.message.empty() && w.message_resid != 0) w.message = resolver(w.message_resid);
        for (auto* b : {&w.positive, &w.negative, &w.neutral}) {
            if (b->label.empty() && b->label_resid != 0) b->label = resolver(b->label_resid);
        }
    }
    if (toast_.text.empty() && toast_.text_resid != 0) {
        toast_.text = resolver(toast_.text_resid);
    }
}

void DialogShadow::layout_window(DialogWindow& win, int screen_w, int screen_h) {
    // Empirical Material-ish proportions: ~86% width, centered, content-
    // sized height. Density factor 1 (the runtime's pixel density).
    const int pad = 24;          // window inner padding
    const int lh = 16;           // BitmapFont line height
    const int item_h = 88;       // list row height
    int w = std::max(480, std::min(screen_w * 86 / 100, 920));
    int content_h = pad * 2;
    if (!win.title.empty() || win.title_resid != 0) content_h += lh * 3;
    int lines = 1;
    for (char c : win.message) if (c == '\n') lines++;
    if (!win.message.empty() || win.message_resid != 0) content_h += lines * (lh + 8) + 24;
    if (!win.items.empty()) content_h += std::min((int)win.items.size(), 6) * item_h;
    if (win.custom_view_id != 0) content_h += 320;  // custom content allowance
    bool has_buttons = win.positive.listener != 0 || win.negative.listener != 0 ||
                       win.neutral.listener != 0 || !win.positive.label.empty() ||
                       !win.negative.label.empty() || !win.neutral.label.empty();
    if (has_buttons) content_h += 128;
    int h = std::min(content_h, screen_h - 120);
    int left = (screen_w - w) / 2;
    int top = (screen_h - h) / 2;
    win.frame_left = left; win.frame_top = top;
    win.frame_w = w; win.frame_h = h;
    std::cerr << "[DIALOG-LAYOUT] frame=(" << left << "," << top << " "
              << w << "x" << h << ") items=" << win.items.size()
              << " title=\"" << win.title << "\" msg_lines=" << lines
              << std::endl;
}

void DialogShadow::build_decor_tree(DialogWindow& win, ViewShadow* vs) {
    if (win.decor_root_id != 0 || vs == nullptr) return;

    // Decor root: vertical LinearLayout filling the window frame.
    auto* root = vs->get_or_create_node(next_decor_id_, "Landroid/widget/LinearLayout;");
    root->orientation = 1;  // VERTICAL
    root->clickable = false;
    win.decor_root_id = next_decor_id_++;

    auto add_text_row = [&](const std::string& text, const char* cls, bool bold) {
        auto* n = vs->get_or_create_node(next_decor_id_, cls);
        n->parent_id = win.decor_root_id;
        n->text = text;
        n->lp_width = -1;   // MATCH_PARENT
        n->lp_height = -2;  // WRAP_CONTENT
        (void)bold;         // BitmapFont has a single face; weight via color below
        root->children.push_back(next_decor_id_);
        return next_decor_id_++;
    };

    if (!win.title.empty()) {
        win.title_node_id = add_text_row(win.title, "Landroid/widget/TextView;", true);
    }
    if (!win.message.empty()) {
        win.message_node_id = add_text_row(win.message, "Landroid/widget/TextView;", false);
    }
    if (win.custom_view_id != 0) {
        // Re-parent the app's own view subtree under the dialog decor root.
        if (auto* cv = vs->find_node(win.custom_view_id)) {
            cv->parent_id = win.decor_root_id;
            cv->lp_width = -1;
            root->children.push_back(win.custom_view_id);
        }
    }
    // GP-COMPOSE-001 (issue #582): androidx ComponentDialog installs the
    // dialog as the ViewTreeLifecycleOwner / SavedStateRegistryOwner /
    // ViewModelStoreOwner of the WINDOW DECOR before content attaches;
    // Compose content hosted in a Dialog (DialogWindowRecomposer) walks
    // the decor tree for those tags and ISEs without them. The engine's
    // DialogShadow performs that contract here on the decor root, with
    // the DIALOG object as the owner. Keys resolve through the app's
    // resources.arsc (same law as F-105); when the ids are absent the
    // install is skipped silently (the app has no such consumer either).
    {
        resources::ResourceRuntime& rt = resources::ResourceRuntime::instance();
        auto install = [&](const char* res_name) {
            auto key = rt.arsc().find_id("", "id", res_name);
            if (!key) return;
            auto* rn = vs->get_or_create_node(
                win.decor_root_id, "Landroid/widget/LinearLayout;");
            ViewShadow::ViewNode::TagValue tv;
            tv.kind = ViewShadow::ViewNode::TagValue::OBJECT;
            tv.object_id = win.dialog_obj_id;
            tv.object_class = "Landroid/app/Dialog;";
            rn->keyed_tags[static_cast<int32_t>(*key)] = tv;
        };
        install("view_tree_lifecycle_owner");
        install("view_tree_saved_state_registry_owner");
        install("view_tree_view_model_store_owner");
    }
    // Item rows: REAL clickable ViewNodes owned by this dialog window.
    const int item_h = 88;  // Material list row height (px, density=1)
    for (size_t i = 0; i < win.items.size(); i++) {
        auto* n = vs->get_or_create_node(next_decor_id_, "Landroid/widget/TextView;");
        n->parent_id = win.decor_root_id;
        n->text = win.items[i];
        n->clickable = true;
        n->enabled = true;
        n->lp_width = -1;
        n->lp_height = item_h;
        n->dialog_owner_obj = win.dialog_obj_id;
        n->dialog_which = static_cast<int>(i);
        n->click_listener_id = win.item_listener;  // for probe candidate discovery
        n->text_gravity = 0x10;                    // CENTER_VERTICAL
        if (win.single_choice && win.checked_item == static_cast<int>(i)) {
            n->text = "> " + n->text;              // ASCII single-choice marker
        }
        root->children.push_back(next_decor_id_);
        win.item_node_ids.push_back(next_decor_id_);
        next_decor_id_++;
    }
    // Button row: horizontal LinearLayout with REAL DialogInterface buttons.
    bool has_buttons = !win.positive.label.empty() || !win.negative.label.empty() ||
                       !win.neutral.label.empty();
    if (has_buttons) {
        auto* row = vs->get_or_create_node(next_decor_id_, "Landroid/widget/LinearLayout;");
        row->parent_id = win.decor_root_id;
        row->orientation = 0;  // HORIZONTAL
        row->lp_width = -1;
        row->lp_height = 128;
        row->text_gravity = 0x11;  // CENTER
        root->children.push_back(next_decor_id_);
        uint32_t row_id = next_decor_id_++;
        win.row_node_id = row_id;

        auto add_button = [&](const DialogWindow::Btn& b) {
            if (b.label.empty() && b.label_resid == 0) return;
            auto* n = vs->get_or_create_node(next_decor_id_, "Landroid/widget/Button;");
            n->parent_id = row_id;
            n->text = b.label;
            n->clickable = true;
            n->enabled = true;
            n->lp_width = 0;   // weight-like: row layout gives equal thirds
            n->lp_height = -1;
            n->dialog_owner_obj = win.dialog_obj_id;
            n->dialog_which = b.which;
            n->click_listener_id = b.listener;
            n->text_gravity = 0x11;
            vs->find_node(row_id)->children.push_back(next_decor_id_);
            win.button_node_ids.push_back(next_decor_id_);
            next_decor_id_++;
        };
        add_button(win.neutral);
        add_button(win.negative);
        add_button(win.positive);
    }
    std::cerr << "[DIALOG-DECOR] built decor tree root_id=" << win.decor_root_id
              << " rows=" << root->children.size() << std::endl;
}

// R-NEW-394 (S76): assign REAL bounds to the decor ViewNodes from the
// window frame, mirroring the painter geometry in render_dialogs (same
// pad/line-height/button-row constants — click coordinates map to what
// the user sees). AOSP law: the dialog decor is measured and laid out in
// its own window; taps hit the decor at window coordinates.
void DialogShadow::layout_decor_nodes(DialogWindow& win) {
    auto* vs = views();
    if (vs == nullptr || win.decor_root_id == 0) return;
    auto* root = vs->find_node(win.decor_root_id);
    if (root == nullptr) return;
    const int l = win.frame_left, t = win.frame_top;
    const int r = l + win.frame_w, b = t + win.frame_h;
    const int pad = 24;
    const int lh = 16;   // BitmapFont line height (painter law constant)
    root->x = l; root->y = t;
    root->width = win.frame_w; root->height = win.frame_h;
    int y = t + pad;
    if (win.title_node_id != 0) {
        if (auto* n = vs->find_node(win.title_node_id)) {
            n->x = l + pad; n->y = y;
            n->width = win.frame_w - 2 * pad; n->height = lh + 26;
        }
        y += lh + 26;
    }
    if (win.message_node_id != 0) {
        if (auto* n = vs->find_node(win.message_node_id)) {
            int lines = 1 + static_cast<int>(std::count(win.message.begin(),
                                                        win.message.end(), '\n'));
            int mh = lines * (lh + 6) + 12;
            n->x = l + pad; n->y = y;
            n->width = win.frame_w - 2 * pad; n->height = mh;
            y += mh;
        }
    }
    for (uint32_t iid : win.item_node_ids) {
        if (auto* n = vs->find_node(iid)) {
            n->x = l + pad; n->y = y;
            n->width = win.frame_w - 2 * pad; n->height = 88;
            y += 88;
        }
    }
    // Button row pinned to the frame bottom (painter: separator at b-112).
    const int row_h = 112;
    if (win.row_node_id != 0) {
        if (auto* n = vs->find_node(win.row_node_id)) {
            n->x = l; n->y = b - row_h;
            n->width = win.frame_w; n->height = row_h;
        }
        const size_t cnt = win.button_node_ids.size();
        if (cnt > 0) {
            const int seg_w = (win.frame_w - 2 * pad) / static_cast<int>(cnt);
            int bx = l + pad;
            for (uint32_t bid : win.button_node_ids) {
                if (auto* n = vs->find_node(bid)) {
                    n->x = bx; n->y = b - row_h;
                    n->width = seg_w; n->height = row_h;
                }
                bx += seg_w;
            }
        }
    }
    std::cerr << "[R394-LAYOUT] decor nodes bounded frame=(" << l << "," << t
              << " " << win.frame_w << "x" << win.frame_h << ") buttons="
              << win.button_node_ids.size() << std::endl;
}

uint32_t DialogShadow::decor_root_at(int x, int y) {
    // AOSP topmost-window law: later-shown windows sit on top; walk in
    // reverse creation order so the LAST showing window covering the
    // point wins.
    for (auto it = windows_.rbegin(); it != windows_.rend(); ++it) {
        if (!it->showing || it->decor_root_id == 0) continue;
        layout_window(*it, 1080, 1920);
        const int l = it->frame_left, t = it->frame_top;
        if (x >= l && x < l + it->frame_w && y >= t && y < t + it->frame_h)
            return it->decor_root_id;
    }
    return 0;
}

bool DialogShadow::route_outside_tap(int x, int y) {
    // S638 (#637, F-DIALOG-OUTSIDE-TAP): the AOSP outside-touch cancel
    // law. The tap point lies OUTSIDE every showing dialog frame → the
    // TOPMOST showing window receives ACTION_OUTSIDE (its own window law,
    // FLAG_WATCH_OUTSIDE_TOUCH); when it is cancelable AND
    // canceledOnTouchOutside, Dialog.cancel() runs: the window stops
    // showing, OnCancel then OnDismiss deliver (the W20-K exactly-once
    // tokens), and the gesture is consumed (never forwarded to the
    // activity beneath). Evidence (Simple Keyboard 5.4.9): the commons
    // enable-keyboard dialog covers the change-keyboard row; with the
    // dismissal law absent, the row was tap-dead forever (tap 2 target=0
    // twice, run m59/s637_tap6).
    for (auto it = windows_.rbegin(); it != windows_.rend(); ++it) {
        if (!it->showing || it->decor_root_id == 0) continue;
        // The TOPMOST showing window owns this outside event; if it does
        // not cancel, the touch flows on to the activity (AOSP
        // WindowManager z-order — deeper windows never see it first).
        layout_window(*it, 1080, 1920);
        const int l = it->frame_left, t = it->frame_top;
        const bool inside = x >= l && x < l + it->frame_w &&
                            y >= t && y < t + it->frame_h;
        if (inside) return false;  // R394 owns this tap (decor routing)
        if (!it->cancelable || !it->cancel_on_touch_outside) return false;
        // cancel(): showing=false + the two lifecycle tokens (W20-K).
        it->showing = false;
        it->dismissed = true;
        if (it->on_cancel_listener != 0) it->pending_cancel_cb = true;
        if (it->on_dismiss_listener != 0) it->pending_dismiss_cb = true;
        std::cerr << "[S638-OUTSIDE-TAP] tap (" << x << "," << y
                  << ") outside dialog frame (" << l << "," << t << " "
                  << it->frame_w << "x" << it->frame_h
                  << ") → cancel() + dismiss (obj=" << it->dialog_obj_id
                  << ")" << std::endl;
        return true;
    }
    return false;
}

CallResult DialogShadow::dispatch(const CallContext& ctx) {
    const std::string& cls = ctx.class_name;
    const std::string& m = ctx.method;

    // ── Toast ──────────────────────────────────────────────────────────
    if (cls.find("Toast;") != std::string::npos) {
        return dispatch_toast(ctx);
    }

    // ── AlertDialog$Builder / AlertDialog / Dialog ─────────────────────
    DialogWindow* win = window_by_obj(ctx.receiver_id);
    if (!win) {
        // <init> on a new Builder object → create a window bound to it.
        // F-NEW-290: this branch also serves android.app.Dialog.<init>
        // (DialogShadow::handles_class accepts the platform class; the
        // receiver is the dialog instance itself, renamed subclass or not).
        // AOSP Dialog.<init>(Context, int): arg 0 is the context — record it
        // so getContext() answers the SAME object (mContext law).
        if (m == "<init>" || m == "<clinit>") {
            windows_.emplace_back();
            DialogWindow& nw = windows_.back();
            nw.builder_obj_id = ctx.receiver_id;
            nw.context_obj_id = ctx.arg_as_object(0);
            nw.positive.which = -1;
            nw.negative.which = -2;
            nw.neutral.which = -3;
            owner_index_[ctx.receiver_id] = windows_.size() - 1;
            std::cerr << "[DIALOG] new Builder window obj=" << ctx.receiver_id
                      << " idx=" << (windows_.size() - 1) << std::endl;
            return CallResult::handled_void();
        }
        // show() called on a Builder that was never dispatched through us
        // (e.g. constructed before this shadow was registered — defensive).
        if (m == "show" || m == "create") {
            windows_.emplace_back();
            DialogWindow& nw = windows_.back();
            nw.builder_obj_id = ctx.receiver_id;
            nw.dialog_obj_id = ctx.receiver_id;
            nw.positive.which = -1;
            nw.negative.which = -2;
            nw.neutral.which = -3;
            owner_index_[ctx.receiver_id] = windows_.size() - 1;
            return dispatch_builder(ctx, nw);
        }
        return CallResult::not_handled();
    }
    if (cls.find("AlertDialog$Builder") != std::string::npos) {
        return dispatch_builder(ctx, *win);
    }
    return dispatch_dialog(ctx, *win);
}

CallResult DialogShadow::dispatch_builder(const CallContext& ctx, DialogWindow& win) {
    const std::string& m = ctx.method;

    if (m == "setTitle" || m == "setCustomTitle") {
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            win.title_resid = ctx.args[0].int_val;
        } else {
            win.title = ctx.arg_as_string(0);
        }
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setMessage") {
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            win.message_resid = ctx.args[0].int_val;
        } else {
            win.message = ctx.arg_as_string(0);
        }
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setItems") {
        win.single_choice = false;
        // setItems(int itemsResid, listener) or setItems(List, listener)
        if (ctx.args.size() >= 2) {
            win.item_listener = ctx.arg_as_object(1);
        }
        // Items arrive as a CharSequence[] / List object — the engine's
        // arg_as_string on OBJECT args gives "[obj:N]"; ArrayAdapter-backed
        // lists are pulled at show() time. Character sequence arrays are
        // recorded as placeholders resolved from the adapter when possible.
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setSingleChoiceItems") {
        win.single_choice = true;
        if (ctx.args.size() >= 1 && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            win.checked_item = 0;  // resid-array form: checked state resolved lazily
            if (ctx.args.size() >= 2) win.checked_item = ctx.arg_as_int(1);
            if (ctx.args.size() >= 3) win.item_listener = ctx.arg_as_object(2);
        } else {
            if (ctx.args.size() >= 2) win.checked_item = ctx.arg_as_int(1);
            if (ctx.args.size() >= 3) win.item_listener = ctx.arg_as_object(2);
            else if (ctx.args.size() >= 2) win.item_listener = ctx.arg_as_object(1);
        }
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setAdapter" || m == "setCursor") {
        if (!ctx.args.empty()) win.adapter_obj_id = ctx.arg_as_object(0);
        if (ctx.args.size() >= 2) win.item_listener = ctx.arg_as_object(1);
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setPositiveButton"  ||
        m == "setNegativeButton" || m == "setNeutralButton") {
        DialogWindow::Btn b;
        b.which = m == "setPositiveButton" ? -1
                : m == "setNegativeButton" ? -2 : -3;
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            b.label_resid = ctx.args[0].int_val;
        } else {
            b.label = ctx.arg_as_string(0);
        }
        if (ctx.args.size() >= 2) b.listener = ctx.arg_as_object(1);
        if (b.which == -1) win.positive = b;
        else if (b.which == -2) win.negative = b;
        else win.neutral = b;
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setView") {
        win.custom_view_id = ctx.arg_as_object(0);
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setCancelable" || m == "setCanceledOnTouchOutside") {
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "setOnItemClickListener" || m == "setOnItemSelectedListener") {
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    // ── F-NEW-647 (S235-1, #588 Games-g1 lane): the Builder fluent-setter
    // completeness law — OpenSudoku gui/a.b pc=35 F447-NPE: the
    // enumerated branches missed setIcon (and any future AOSP setter), so
    // the chain broke and the receiver read NULL → null-receiver NPE →
    // onCreate died. AOSP AlertDialog.Builder law: EVERY setter returns
    // `this` — the catch-all below stores nothing and answers identity,
    // so a new AOSP setter can never break a chain again.
    if (m.rfind("set", 0) == 0) {
        return CallResult::handled_object(ctx.receiver_id, ctx.class_name);
    }
    if (m == "create") {
        // Allocate the Dialog object bound to this same window.
        uint32_t dlg = heap_ ? heap_->allocate("Landroid/app/AlertDialog;") : 0;
        win.dialog_obj_id = dlg;
        if (dlg != 0) owner_index_[dlg] = owner_index_[ctx.receiver_id];
        std::cerr << "[DIALOG] create() -> dialog obj=" << dlg
                  << " title=\"" << win.title << "\"" << std::endl;
        return CallResult::handled_object(dlg, "Landroid/app/AlertDialog;");
    }
    if (m == "show") {
        // F-NEW-886 (phase 10, the DroidTop #748 overlay-permission chain):
        // Builder.show() == create().show() — AND RETURNS THE DIALOG. AOSP
        // AlertDialog.Builder.show(): "Creates an AlertDialog with the
        // arguments supplied to this builder and immediately shows it" —
        // the declared return type is AlertDialog, non-null by contract.
        // Was: the void answer from the Dialog.show() branch flowed NULL
        // into kotlin Intrinsics checkNotNullParameter and killed the
        // DroidTop overlay-permission click handler at the app boundary
        // (MainActivity.q → Lj/d;.b NPE, no handler up to onCreate).
        uint32_t dlg = heap_ ? heap_->allocate("Landroid/app/AlertDialog;") : 0;
        win.dialog_obj_id = dlg;
        if (dlg != 0) owner_index_[dlg] = owner_index_[ctx.receiver_id];
        dispatch_dialog(ctx, win);   // the show() side-effects (decor tree,
                                      // layout, onShow token) — its void
                                      // result is superseded by the
                                      // object-return law above
        return CallResult::handled_object(dlg, "Landroid/app/AlertDialog;");
    }
    return CallResult::not_handled();
}

CallResult DialogShadow::dispatch_dialog(const CallContext& ctx, DialogWindow& win) {
    const std::string& m = ctx.method;

    if (m == "show" || m == "onStart") {
        if (!win.showing) {
            win.showing = true;
            win.ever_shown = true;
            win.dismissed = false;
            // W20-K (S237-WS7): arm the OnShow callback token (delivered
            // exactly once by the engine drain after this dispatch).
            if (win.on_show_listener != 0)
                win.pending_show_cb = true;
            // Pull adapter items NOW (adapter fully populated by app code).
            if (win.items.empty() && win.adapter_obj_id != 0 && registry_) {
                auto* adapter_shadow = registry_->find_as<ArrayAdapterShadow>();
                if (adapter_shadow) {
                    win.items = adapter_shadow->items_for(win.adapter_obj_id);
                }
            }
            // setItems(CharSequence[]) arrays recorded via engine heap are
            // handled by the engine bridge storing string arrays; when the
            // window has a single_choice resid list the rows are created
            // from the message as a fallback (rare in real corpus apps).
            build_decor_tree(win, views());
            layout_window(win, 1080, 1920);
            layout_decor_nodes(win);   // R-NEW-394: AFTER the frame layout
            std::cerr << "[DIALOG] show() obj=" << win.dialog_obj_id
                      << " decor_root=" << win.decor_root_id
                      << " items=" << win.items.size() << std::endl;
        }
        return CallResult::handled_void();
    }
    if (m == "dismiss" || m == "cancel" || m == "hide") {
        win.showing = false;
        win.dismissed = true;
        // W20-K (S237-WS7): AOSP cancel() sends the CANCEL message then the
        // DISMISS message (two deliveries); plain dismiss sends DISMISS only.
        if (m == "cancel") {
            if (win.on_cancel_listener != 0) win.pending_cancel_cb = true;
            if (win.on_dismiss_listener != 0) win.pending_dismiss_cb = true;
        } else if (m == "dismiss") {
            if (win.on_dismiss_listener != 0) win.pending_dismiss_cb = true;
        }
        std::cerr << "[DIALOG] dismiss() obj=" << win.dialog_obj_id << std::endl;
        return CallResult::handled_void();
    }
    if (m == "isShowing") {
        return CallResult::handled_bool(win.showing);
    }
    if (m == "setOnShowListener" || m == "setOnDismissListener" ||
        m == "setOnCancelListener") {
        // W20-K (S237-WS7): AOSP Dialog.java — the listener object is STORED
        // on the dialog (mShowMessage/mDismissMessage/mCancelMessage chain);
        // discarding it silently killed first-paint setup, resource release
        // and cancel hooks in every wiring app.
        uint32_t l = 0;
        if (!ctx.args.empty() && ctx.args[0].kind ==
                framework::CallContext::Arg::Kind::OBJECT)
            l = ctx.args[0].object_id;
        if (m == "setOnShowListener") win.on_show_listener = l;
        else if (m == "setOnDismissListener") win.on_dismiss_listener = l;
        else win.on_cancel_listener = l;
        return CallResult::handled_void();
    }
    if (m == "setCanceledOnTouchOutside" || m == "setCancelable") {
        // S638 (#637, F-DIALOG-OUTSIDE-TAP): STORE the flag (the old
        // identity-only law dropped it). AOSP Dialog.setCancelable /
        // setCanceledOnTouchOutside record the boolean; the outside-tap
        // cancel law (route_outside_tap) reads it.
        bool flag = true;
        if (!ctx.args.empty() && ctx.args[0].kind ==
                framework::CallContext::Arg::Kind::INT)
            flag = ctx.args[0].int_val != 0;
        if (m == "setCancelable") win.cancelable = flag;
        else win.cancel_on_touch_outside = flag;
        return CallResult::handled_void();
    }
    // ── F-NEW-290: AOSP Dialog object law (getWindow / getContext) ──────
    // android.app.Dialog ctor: mWindow = new PhoneWindow(context);
    // getWindow() NEVER answers null after construction. androidx
    // DialogWrapper's ctor does `val window = window ?: error("Dialog has
    // no window")` (composeStopwatch Lis; pc=13-16 → Lea;.r ISE) — a null
    // here kills the whole dialog chain. The Window object is minted once
    // per DialogWindow and stays stable (one PhoneWindow per Dialog).
    // getContext() answers the ctor-bound mContext (recorded at <init>).
    if (m == "getWindow") {
        if (win.window_obj_id == 0 && heap_ != nullptr) {
            win.window_obj_id = heap_->allocate("Landroid/view/Window;");
            std::cerr << "[F290-DIALOG] getWindow obj=" << ctx.receiver_id
                      << " -> window=" << win.window_obj_id << std::endl;
        }
        if (win.window_obj_id != 0)
            return CallResult::handled_object(win.window_obj_id,
                                              "Landroid/view/Window;");
        return CallResult::not_handled();
    }
    if (m == "getContext") {
        if (win.context_obj_id != 0)
            return CallResult::handled_object(win.context_obj_id,
                                              "Landroid/content/Context;");
        return CallResult::not_handled();
    }
    if (m == "setTitle") {
        if (!ctx.args.empty() && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            win.title_resid = ctx.args[0].int_val;
        } else {
            win.title = ctx.arg_as_string(0);
        }
        return CallResult::handled_void();
    }
    if (m == "findViewById") {
        return CallResult::not_handled();  // ViewShadow handles its own ids
    }
    return CallResult::not_handled();
}

CallResult DialogShadow::dispatch_toast(const CallContext& ctx) {
    const std::string& m = ctx.method;
    if (m == "makeText") {
        uint32_t obj = heap_ ? heap_->allocate("Landroid/widget/Toast;") : 0;
        ToastState t;
        t.toast_obj_id = obj;
        // makeText(Context, int resId, int duration) or (Context, CharSequence, int)
        if (ctx.args.size() >= 2 && ctx.args[1].kind == CallContext::Arg::Kind::INT) {
            t.text_resid = ctx.args[1].int_val;
        } else if (ctx.args.size() >= 2) {
            t.text = ctx.arg_as_string(1);
        }
        toast_ = t;
        std::cerr << "[TOAST] makeText obj=" << obj << " text=\"" << t.text
                  << "\" resid=" << t.text_resid << std::endl;
        return CallResult::handled_object(obj, "Landroid/widget/Toast;");
    }
    if (m == "show") {
        toast_.showing = true;
        std::cerr << "[TOAST] show() text=\"" << toast_.text << "\"" << std::endl;
        return CallResult::handled_void();
    }
    if (m == "cancel" || m == "hide") {
        toast_.showing = false;
        return CallResult::handled_void();
    }
    if (m == "setText") {
        toast_.text = ctx.arg_as_string(0);
        toast_.text_resid = 0;
        return CallResult::handled_void();
    }
    if (m == "setDuration") {
        return CallResult::handled_void();
    }
    return CallResult::not_handled();
}

void DialogShadow::dismiss_dialog(uint32_t dialog_obj_id) {
    if (DialogWindow* win = window_by_obj(dialog_obj_id)) {
        win->showing = false;
        win->dismissed = true;
        // W20-K (S237-WS7): the click-router dismiss path also delivers
        // OnDismiss (AOSP Dialog.dismiss message).
        if (win->on_dismiss_listener != 0) win->pending_dismiss_cb = true;
        std::cerr << "[DIALOG] dismiss_dialog(obj=" << dialog_obj_id << ")" << std::endl;
    }
}

// W20-K (S237-WS7): exactly-once token drains (AOSP Dialog message laws).
bool DialogShadow::consume_pending_show_cb(uint32_t& dialog_obj_id) {
    for (auto& w : windows_) {
        if (w.pending_show_cb) {
            w.pending_show_cb = false;
            dialog_obj_id = w.dialog_obj_id;
            return true;
        }
    }
    return false;
}

bool DialogShadow::consume_pending_dismiss_cb(uint32_t& dialog_obj_id) {
    for (auto& w : windows_) {
        if (w.pending_dismiss_cb) {
            w.pending_dismiss_cb = false;
            dialog_obj_id = w.dialog_obj_id;
            return true;
        }
    }
    return false;
}

bool DialogShadow::consume_pending_cancel_cb(uint32_t& dialog_obj_id) {
    // AOSP ordering: cancel() -> OnCancel first, then OnDismiss — so the
    // cancel drain takes priority over a same-window dismiss token.
    for (auto& w : windows_) {
        if (w.pending_cancel_cb) {
            w.pending_cancel_cb = false;
            dialog_obj_id = w.dialog_obj_id;
            return true;
        }
    }
    return false;
}

// CAMPAIGN 013 B1: paint showing dialog windows from REAL recorded state.
// Dim overlay is a manual framebuffer blend (the walk's draw_rect writes
// opaque colors; real dialogs dim the host content behind the window).
void DialogShadow::render_dialogs(
        miniandroid::renderer::SoftwareCanvas& canvas,
        miniandroid::renderer::FrameBuffer& fb,
        int screen_w, int screen_h,
        const std::function<std::string(int32_t)>& resolver) {
    using namespace miniandroid::renderer;

    resolve_strings(resolver);
    const int W = fb.get_width(), H = fb.get_height();
    if (W != screen_w || H != screen_h) {
        screen_w = W; screen_h = H;
    }

    // ── Toast (bottom transient window) ────────────────────────────────
    if (toast_.showing && (!toast_.text.empty() || toast_.text_resid != 0)) {
        const int lh = 16;
        int tw = 0;
        for (const auto& ln : {toast_.text}) {
            BitmapFont probe;
            tw = std::max(tw, probe.measure_text(ln).width);
        }
        int box_w = std::min(screen_w - 80, tw + 96);
        int box_h = lh + 40;
        int bx = (screen_w - box_w) / 2, by = screen_h - box_h - 96;
        canvas.draw_rect(bx, by, bx + box_w, by + box_h, RGBA{0x2A, 0x2A, 0x2A, 0xE6});
        canvas.draw_text(toast_.text, bx + 48, by + 28, Colors::WHITE);
        std::cerr << "[DIALOG-RENDER] toast box " << box_w << "x" << box_h
                  << " text=\"" << toast_.text << "\"" << std::endl;
    }

    for (auto& win : windows_) {
        if (!win.showing) continue;
        layout_window(win, screen_w, screen_h);
        layout_decor_nodes(win);  // R-NEW-394: keep decor bounds in sync

        // 1. Dim overlay — 40% black over the whole screen.
        {
            const uint8_t alpha = 102;  // 0.4 * 255
            // FrameBuffer stores RGBA structs; blend via set_pixel is slow in
            // debug but the framebuffer is only 2M pixels — acceptable.
            for (int y = 0; y < screen_h; ++y) {
                for (int x = 0; x < screen_w; ++x) {
                    RGBA c = fb.get_pixel(x, y);
                    c.r = static_cast<uint8_t>((c.r * (255 - alpha)) / 255);
                    c.g = static_cast<uint8_t>((c.g * (255 - alpha)) / 255);
                    c.b = static_cast<uint8_t>((c.b * (255 - alpha)) / 255);
                    fb.set_pixel(x, y, c);
                }
            }
        }

        // 2. Window chrome: white panel + grey border + subtle shadow edge.
        const int l = win.frame_left, t = win.frame_top;
        const int r = l + win.frame_w, b = t + win.frame_h;
        canvas.draw_rect(l - 2, t - 2, r + 2, b + 2, RGBA{0xB0, 0xB0, 0xB0, 0xFF});  // border
        canvas.draw_rect(l, t, r, b, Colors::WHITE);                                  // panel

        BitmapFont font;
        const int lh = font.get_line_height();
        const int pad = 24;
        int y = t + pad;

        // 3. Title
        if (!win.title.empty()) {
            canvas.draw_text(win.title, l + pad, y + lh - 4, Colors::GREY_800, &font);
            y += lh + 14;
            canvas.draw_rect(l + pad, y, r - pad, y + 1, RGBA{0xE0, 0xE0, 0xE0, 0xFF});
            y += 12;
        }

        // 4. Message (word-wrapped)
        if (!win.message.empty()) {
            const int avail = win.frame_w - pad * 2;
            std::string line, word;
            for (size_t i = 0; i <= win.message.size(); i++) {
                char c = (i < win.message.size()) ? win.message[i] : '\n';
                if (c == '\n' || c == ' ') {
                    if (!word.empty()) {
                        std::string probe = line.empty() ? word : line + " " + word;
                        if (!line.empty() && font.measure_text(probe).width > avail) {
                            canvas.draw_text(line, l + pad, y, Colors::GREY_800, &font);
                            y += lh + 6;
                            line = word;
                        } else {
                            line = probe;
                        }
                        word.clear();
                    }
                    if (c == '\n' && !line.empty()) {
                        canvas.draw_text(line, l + pad, y, Colors::GREY_800, &font);
                        y += lh + 6;
                        line.clear();
                    }
                    continue;
                }
                word += c;
            }
            if (!line.empty()) {
                canvas.draw_text(line, l + pad, y, Colors::GREY_800, &font);
                y += lh + 6;
            }
            y += 12;
        }

        // 5. Item rows (clickable ViewNodes exist for these — the painter
        // mirrors their content; input comes from dispatch_click).
        const int item_h = 88;
        int items_shown = std::min<size_t>(win.items.size(), 6);
        int rows_top = y;
        for (int i = 0; i < static_cast<int>(items_shown); i++) {
            int ry = rows_top + i * item_h;
            if (ry + item_h > b - 128) break;  // keep the button row visible
            canvas.draw_text(win.items[i], l + pad, ry + item_h / 2 - lh / 2,
                             Colors::GREY_800, &font);
            canvas.draw_rect(l + 8, ry + item_h - 1, r - 8, ry + item_h,
                             RGBA{0xEE, 0xEE, 0xEE, 0xFF});
        }

        // 6. Button row (top separator + labels in thirds)
        bool any_btn = !win.positive.label.empty() || !win.negative.label.empty() ||
                       !win.neutral.label.empty();
        if (any_btn) {
            canvas.draw_rect(l, b - 112, r, b - 111, RGBA{0xE0, 0xE0, 0xE0, 0xFF});
            int thirds = 0;
            for (const auto* btn : {&win.neutral, &win.negative, &win.positive}) {
                if (!btn->label.empty()) thirds++;
            }
            int seg_w = (win.frame_w - 2 * pad) / std::max(thirds, 1);
            int bx = l + pad;
            for (const auto* btn : {&win.neutral, &win.negative, &win.positive}) {
                if (btn->label.empty()) continue;
                auto m = font.measure_text(btn->label);
                int tx = bx + (seg_w - m.width) / 2;
                canvas.draw_text(btn->label, tx, b - 112 + 62 - lh / 2,
                                 RGBA{0x00, 0x62, 0xCC, 0xFF}, &font);
                bx += seg_w;
            }
        }
        std::cerr << "[DIALOG-RENDER] window obj=" << win.dialog_obj_id
                  << " frame=(" << l << "," << t << " " << win.frame_w
                  << "x" << win.frame_h << ") items=" << win.items.size()
                  << " painted" << std::endl;
    }
}

// ─────────────────────────────────────────────────────────────────────────
// ArrayAdapterShadow
// ─────────────────────────────────────────────────────────────────────────

CallResult ArrayAdapterShadow::dispatch(const CallContext& ctx) {
    const std::string& m = ctx.method;
    const uint32_t recv = ctx.receiver_id;

    if (m == "<init>") {
        items_[recv].clear();
        // ── F-NEW-648 (S235-1, #588 Games-g1 lane): AOSP ArrayAdapter ctor
        // seeding law — chess start menu: ArrayAdapter(this, R.layout.
        // menu_item, R.array.menu_items) passed the DATA argument and the
        // old ctor loop ignored every argument (the comment below was the
        // whole body) → getCount() 0 → zero rows. AOSP ArrayAdapter
        // (Context, int, T[]|List) copies the DATA into mObjects at ctor
        // time. Two faces: the T[] array (engine-modeled array object —
        // get_object_array_length + string elements) and the List face
        // (engine ArrayList backing, the canonical array[i] value fields).
        // The SAME items are seeded into the engine-side S191 backing
        // (__ad_objects__ ArrayList) so the LIST row materializer (which
        // reads the engine store) renders the rows even when THIS shadow
        // intercepts the ctor.
        uint32_t data_obj = 0;
        bool data_is_array = false;
        for (auto& a : ctx.args) {
            if (a.kind == CallContext::Arg::Kind::OBJECT && a.object_id != 0)
                data_obj = a.object_id;
        }
        if (heap_ && data_obj != 0) {
            std::string dcls;
            heap_->get_object_class(data_obj, dcls);
            data_is_array = dcls.rfind("[L", 0) == 0;
            std::vector<std::string> seeded;
            if (data_is_array) {
                int32_t alen = 0;
                if (heap_->get_object_array_length(data_obj, alen)) {
                    for (int32_t i = 0; i < alen && i < 256; ++i) {
                        std::string s;
                        if (heap_->get_object_array_string_element(
                                data_obj, (size_t)i, s) && !s.empty())
                            seeded.push_back(s);
                    }
                }
            } else if (dcls.find("List") != std::string::npos ||
                       dcls.find("list") != std::string::npos) {
                for (int32_t i = 0; i < 256; ++i) {
                    CallContext::Arg el;
                    if (!heap_->get_value_field(
                            data_obj, "array[" + std::to_string(i) + "]", el))
                        break;
                    if (el.kind == CallContext::Arg::Kind::STRING &&
                        !el.string_val.empty())
                        seeded.push_back(el.string_val);
                    else
                        break;
                }
            }
            if (!seeded.empty()) {
                items_[recv] = seeded;
                // engine-side S191 backing (same convention the row
                // materializer + getItemAtPosition read)
                uint32_t backing = heap_->allocate("Ljava/util/ArrayList;");
                for (size_t i = 0; i < seeded.size(); ++i)
                    heap_->set_string_field(
                        backing, "array[" + std::to_string(i) + "]",
                        seeded[i]);
                heap_->set_object_int_field(
                    backing, "__array_length__", (int32_t)seeded.size());
                heap_->set_object_ref_field(recv, "__ad_objects__", backing,
                                            "Ljava/util/ArrayList;", "",
                                            false);
                heap_->set_object_int_field(recv, "__ad_notify__", 1);
                std::cerr << "[ARRAY-ADAPTER] ctor-seeded ad=o" << recv
                          << " backing=o" << backing
                          << " items=" << seeded.size()
                          << " (data=o" << data_obj << " cls=" << dcls << ")"
                          << std::endl;
            }
        }
        return CallResult::handled_void();
    }
    if (m == "add") {
        // ── #706 walk-side closure (MW-002 continuation): DEFER to the S191
        // F-NEW-602 domain add law (dalvik_bridge_domain_app_runtime.cpp).
        // AOSP ArrayAdapter.add appends AND (mNotifyOnChange=true, the
        // default) auto-notifies → the ListView re-materializes its rows.
        // The old shadow short-circuit (items_ push + handled_void, present
        // since before the F-NEW-605 "defer" comment claimed otherwise)
        // pre-empted that chain: rows added after setAdapter/setListAdapter
        // never reached the row renderer — the "ListView children=0" face.
        // The domain law appends into the SAME heap backing store this
        // shadow's ctor-seeded face already writes (array[i]/
        // __array_length__), honors __ad_notify__, and calls
        // materialize_adapter_rows_for. items_for() reads the heap, so the
        // dialog row chain (DialogShadow windows) stays consistent.
        return CallResult::not_handled();
    }
    if (m == "insert" || m == "addLast" || m == "addAll" || m == "clear" ||
        m == "remove" || m == "getCount" || m == "size" || m == "getItem" ||
        m == "isEmpty" || m == "sort" || m == "setNotifyOnChange" ||
        m == "setDropDownViewResource") {
        // ── R-NEW-LGEO-ADAPTER-ONE-STORE: ONE adapter store, one law ─────
        // The #706 closure gave `add` the right treatment (defer to the
        // S191 F-NEW-602 domain law) but left EVERY other content
        // mutator/accessor answering from this shadow's private string
        // map. Two stores for one adapter object diverge the moment the
        // app uses anything but add():
        //   uNote NoteMain.onResume → adapter.clear(); adapter.addAll(list)
        //   → this shadow's addAll only collected STRING args (the real
        //   arg is a Collection object) → stored nothing, and because the
        //   shadow CLAIMED the call (handled_void) the domain law never
        //   ran either → getCount()=0 → ListView rows=0 while SQLite had
        //   already returned 5 rows (frame byte-identical to an empty DB).
        // AOSP has ONE mObjects list behind all of these methods. Defer
        // them all to the domain law, which writes/reads the canonical
        // heap backing (__ad_objects__ + array[i]/__array_length__) that
        // items_for() and the row materializer already prefer.
        return CallResult::not_handled();
    }
    if (m == "getContext") {
        return CallResult::handled_int(0);  // caller expects the Activity — rare in dialogs
    }
    if (m == "setNotifyOnChange" || m == "setDropDownViewResource") {
        // store-only framework ops (no re-bind side effect) — the heap-sync
        // for setNotifyOnChange(false) rides the domain law.
        return CallResult::handled_void();
    }
    if (m == "notifyDataSetChanged" || m == "notifyDataSetInvalidated") {
        // MW-002/#706 + SEC-12: the notify faces MUST re-bind rows — defer
        // to the F-NEW-752f generic notification law in the app_runtime
        // domain (materialize_adapter_rows_for). The old handled_void
        // short-circuit pre-empted the re-bind: the ListView kept its stale
        // row set forever (the issue's exact face).
        return CallResult::not_handled();
    }
    if (m == "getView" || m == "getDropDownView") {
        // F-NEW-650 (S235-1, #588 Games-g1 lane): pass-through — the
        // framework-ArrayAdapter face renders through the F-NEW-602 bridge
        // law (backing store → TextView row). The old handled_null
        // short-circuited the bridge inside bridge_to_api's shadow
        // pre-pass, so every adapter-backed list rendered zero rows (the
        // chess-menu face). Dialog rows keep rendering from items_for()
        // (they never call getView).
        return CallResult::not_handled();
    }
    return CallResult::not_handled();
}

std::vector<std::string> ArrayAdapterShadow::items_for(uint32_t adapter_obj_id) const {
    // #706 walk-side closure: the CANONICAL store is the heap backing
    // (__ad_objects__ ArrayList, array[i]/__array_length__ — the same store
    // the S191 domain add law appends to and the F-NEW-602 getView law
    // renders from). The private items_ map stays as a fallback for
    // adapter objects that never reached the heap-sync path.
    std::vector<std::string> rows;
    if (heap_) {
        uint32_t backing = 0;
        if (heap_->get_object_ref_field(adapter_obj_id, "__ad_objects__",
                                        backing) && backing != 0) {
            int32_t n = 0;
            heap_->get_object_int_field(backing, "__array_length__", n);
            for (int32_t i = 0; i < n; ++i) {
                std::string cell;
                if (!heap_->get_object_string_field(
                        backing, "array[" + std::to_string(i) + "]", cell))
                    continue;
                // object-ref cells: resolve the heap String payload
                if (cell.empty()) {
                    uint32_t oid = 0;
                    if (heap_->get_object_ref_field(
                            backing, "array[" + std::to_string(i) + "]",
                            oid) && oid != 0) {
                        heap_->get_object_string_field(oid, "__value__",
                                                       cell);
                    }
                }
                rows.push_back(cell);
            }
            if (!rows.empty()) return rows;
        }
    }
    auto it = items_.find(adapter_obj_id);
    return it != items_.end() ? it->second : std::vector<std::string>{};
}

// ── ENG-116 (MW-008): MenuShadow — the options-menu store ──────────────
// Menu methods mint MenuItemImpl objects; MenuItem methods mutate their
// entries. The engine laws (drain_options_menu / MenuInflater.inflate in
// dalvik_engine_invoke.cpp + ui_graphics) fill the store through add_item;
// the app's own menu.add(...) DEX calls land HERE through the bridge.
CallResult MenuShadow::dispatch(const CallContext& ctx) {
    const std::string& cls = ctx.class_name;
    const std::string& m = ctx.method;
    const uint32_t recv = ctx.receiver_id;
    auto is_item_cls = cls.find("MenuItem") != std::string::npos;
    CallResult r;
    r.handled = true;

    if (is_item_cls) {
        if (m == "getItemId") {
            if (auto* e = entry_for_item(recv)) {
                r.ret_kind = CallResult::RetKind::INT;
                r.int_val = e->item_id;
            } else { r.ret_kind = CallResult::RetKind::INT; r.int_val = 0; }
            return r;
        }
        if (m == "setTitle") {
            if (auto own = item_owner_.find(recv); own != item_owner_.end()) {
                for (auto& e : menus_[own->second].entries)
                    if (e.item_oid == recv)
                        e.title = ctx.arg_as_string(0);
            }
            return r;
        }
        if (m == "setIcon") {
            if (auto own = item_owner_.find(recv); own != item_owner_.end()) {
                int32_t icon = 0;
                if (!ctx.args.empty() &&
                    ctx.args[0].kind == CallContext::Arg::Kind::INT)
                    icon = ctx.args[0].int_val;
                for (auto& e : menus_[own->second].entries)
                    if (e.item_oid == recv) e.icon_res = icon;
            }
            return r;
        }
        if (m == "setEnabled") {
            if (auto own = item_owner_.find(recv); own != item_owner_.end()) {
                bool en = ctx.arg_as_int(0, 1) != 0;
                for (auto& e : menus_[own->second].entries)
                    if (e.item_oid == recv) e.enabled = en;
            }
            return r;
        }
        // ── F-NEW-877a (S41, #599): setVisible / setShowAsAction now
        // STORE their state (previously accepted-and-dropped — the 877a
        // action census and the 877b overflow-panel census read them;
        // a hidden item must never materialize a toolbar cell or a panel
        // row). The remaining setters stay accepted-but-unrendered (the
        // honest subset: this app's panel items use id/title/visible only).
        if (m == "setVisible") {
            set_item_visible(recv, ctx.arg_as_int(0, 1) != 0);
            return r;
        }
        if (m == "setShowAsAction") {
            set_item_show_as_action(recv, ctx.arg_as_int(0, 0));
            return r;
        }
        if (m == "setOnMenuItemClickListener" || m == "setCheckable" ||
            m == "setChecked" || m == "setAlphabeticShortcut") {
            return r;  // accepted, stored state not rendered (honest subset)
        }
        return CallResult::not_handled();
    }

    // Menu / MenuBuilder / SubMenu faces
    if (m == "add") {
        // AOSP add(groupId, itemId, order, title) and the (title) /
        // (titleRes) overloads. Title may be a CharSequence arg or a resid.
        int32_t item_id = 0;
        std::string title;
        int32_t icon_res = 0;
        int32_t order = 0;  // F-NEW-877a: the AOSP ORDER arg (add's 3rd)
        if (ctx.args.size() >= 4) {
            item_id = ctx.arg_as_int(1, 0);
            order = ctx.arg_as_int(2, 0);
            title = ctx.arg_as_string(3);
        } else if (!ctx.args.empty()) {
            const auto& a = ctx.args[0];
            if (a.kind == CallContext::Arg::Kind::INT) {
                // titleRes → resolved by the inflate law path (store 0 here;
                // the engine law resolves app-side titleRes via MenuShadow
                // when it can — the corpus face carries CharSequence titles)
                title = "";
            } else {
                title = ctx.arg_as_string(0);
            }
        }
        // S597 W39-4: store the add() groupId (removeGroup's key).
        int32_t group_id = 0;
        if (ctx.args.size() >= 4)
            group_id = ctx.arg_as_int(0, 0);
        uint32_t item = add_item(recv, item_id, title, icon_res,
                                 /*show_as_action=*/0, order, group_id);
        r.ret_kind = CallResult::RetKind::OBJECT;
        r.object_id = item;
        r.object_class = "Landroidx/appcompat/view/menu/MenuItemImpl;";
        return r;
    }
    if (m == "size") {
        r.ret_kind = CallResult::RetKind::INT;
        auto it = menus_.find(recv);
        r.int_val = it != menus_.end() ? (int32_t)it->second.entries.size() : 0;
        return r;
    }
    if (m == "getItem") {
        int32_t idx = ctx.arg_as_int(0, -1);
        auto it = menus_.find(recv);
        if (it != menus_.end() && idx >= 0 &&
            idx < (int32_t)it->second.entries.size()) {
            r.ret_kind = CallResult::RetKind::OBJECT;
            r.object_id = it->second.entries[idx].item_oid;
            r.object_class = "Landroidx/appcompat/view/menu/MenuItemImpl;";
        } else {
            r.ret_kind = CallResult::RetKind::NULL_REF;
        }
        return r;
    }
    if (m == "findItem") {
        int32_t want = ctx.arg_as_int(0, 0);
        auto it = menus_.find(recv);
        if (it != menus_.end()) {
            for (auto& e : it->second.entries)
                if (e.item_id == want) {
                    r.ret_kind = CallResult::RetKind::OBJECT;
                    r.object_id = e.item_oid;
                    r.object_class =
                        "Landroidx/appcompat/view/menu/MenuItemImpl;";
                    return r;
                }
        }
        r.ret_kind = CallResult::RetKind::NULL_REF;
        return r;
    }
    if (m == "clear" || m == "removeGroup" || m == "removeItem" ||
        m == "close" || m == "setGroupEnabled" || m == "setGroupVisible") {
        // S597 (#597, W39-4): the AOSP MenuBuilder removal family — the
        // pack is the single source of truth, removal = pack rewrite
        // (previously removeItem/removeGroup were accepted-and-dropped
        // no-ops while clear worked; a removed item kept answering
        // size/findItem/getItem forever). setGroupEnabled/setGroupVisible
        // store per-entry state (the same pack walk).
        if (m == "clear") {
            remove_items(recv, 0, 0, /*clear_all=*/true);
        } else if (m == "removeItem") {
            remove_items(recv, ctx.arg_as_int(0, 0), 0, false);
        } else if (m == "removeGroup") {
            remove_items(recv, 0, ctx.arg_as_int(0, 0), false);
        } else if (m == "setGroupEnabled" || m == "setGroupVisible") {
            int32_t gid = ctx.arg_as_int(0, 0);
            bool flag = ctx.arg_as_int(1, 1) != 0;
            auto it = menus_.find(recv);
            if (it != menus_.end()) {
                for (auto& e : it->second.entries)
                    if (e.group_id == gid) {
                        if (m == "setGroupEnabled") e.enabled = flag;
                        else e.visible = flag;
                    }
            }
        }
        if (m == "removeItem" || m == "removeGroup" || m == "clear") {
            std::cerr << "[W39-REMOVE] " << m << " menu=" << recv
                      << std::endl;
        }
        return r;
    }
    // S597 (#597, W39-6): the AOSP MenuBuilder HEADER family —
    // setHeaderTitle/setHeaderIcon/setHeaderView store on the receiver
    // (a SubMenu for the sub header, a Menu for the panel header) and
    // answer the receiver FLUENT (the AOSP `this` contract);
    // getHeaderTitle/Icon/View round-trip or null; clearHeader nulls all
    // three. setHeaderTitle(int resId) stores the resId for the renderer.
    if (m == "setHeaderTitle" || m == "setHeaderIcon" ||
        m == "setHeaderView" || m == "setHeaderIconRes" ||
        m == "getHeaderTitle" || m == "getHeaderIcon" ||
        m == "getHeaderView" || m == "clearHeader") {
        auto& rec = menus_[recv];
        if (m == "setHeaderTitle") {
            if (!ctx.args.empty() &&
                ctx.args[0].kind == CallContext::Arg::Kind::INT) {
                rec.header_title_resid = ctx.args[0].int_val;
            } else {
                rec.header_title = ctx.arg_as_string(0);
            }
            r.ret_kind = CallResult::RetKind::OBJECT;
            r.object_id = recv;
            r.object_class = ctx.class_name;
            return r;
        }
        if (m == "setHeaderIcon" || m == "setHeaderIconRes") {
            rec.header_icon_resid = ctx.arg_as_int(0, 0);
            r.ret_kind = CallResult::RetKind::OBJECT;
            r.object_id = recv;
            r.object_class = ctx.class_name;
            return r;
        }
        if (m == "setHeaderView") {
            rec.header_view_id = ctx.arg_as_object(0);
            r.ret_kind = CallResult::RetKind::OBJECT;
            r.object_id = recv;
            r.object_class = ctx.class_name;
            return r;
        }
        if (m == "getHeaderTitle") {
            if (!rec.header_title.empty()) {
                r.ret_kind = CallResult::RetKind::STRING;
                r.string_val = rec.header_title;
            } else {
                r.ret_kind = CallResult::RetKind::NULL_REF;
            }
            return r;
        }
        if (m == "getHeaderIcon") {
            if (rec.header_icon_resid != 0) {
                r.ret_kind = CallResult::RetKind::INT;
                r.int_val = rec.header_icon_resid;
            } else {
                r.ret_kind = CallResult::RetKind::NULL_REF;
            }
            return r;
        }
        if (m == "getHeaderView") {
            if (rec.header_view_id != 0) {
                r.ret_kind = CallResult::RetKind::OBJECT;
                r.object_id = rec.header_view_id;
                r.object_class = "Landroid/view/View;";
            } else {
                r.ret_kind = CallResult::RetKind::NULL_REF;
            }
            return r;
        }
        // clearHeader
        rec.header_title.clear();
        rec.header_title_resid = 0;
        rec.header_icon_resid = 0;
        rec.header_view_id = 0;
        return r;
    }
    // S597 (#597, W39-7): Menu.setCallback stores the callback — the
    // open()/close() call sites fire the real DEX onMenuOpened /
    // onMenuClosed on it (options-panel open, context-panel open,
    // tap-close, invalidateOptionsMenu-close).
    if (m == "setCallback") {
        menus_[recv].callback_id = ctx.arg_as_object(0);
        return r;
    }
    // S597 (#597, W39-8): performShortcut — match the keyCode against the
    // item's shortcut field, dispatch the same select path a row tap
    // uses, answer consume/miss honestly. (Shortcut chars are stored by
    // MenuItem.setAlphabeticShortcut — accepted today; the honest miss
    // until that setter stores.)
    if (m == "performShortcut") {
        // No shortcut fields stored yet → the honest AOSP miss (false).
        r.ret_kind = CallResult::RetKind::INT;
        r.int_val = 0;
        return r;
    }
    return CallResult::not_handled();
}

const std::vector<MenuShadow::MenuEntry>* MenuShadow::items_for(
    uint32_t menu_oid) const {
    auto it = menus_.find(menu_oid);
    return it != menus_.end() ? &it->second.entries : nullptr;
}

uint32_t MenuShadow::add_item(uint32_t menu_oid, int32_t item_id,
                              const std::string& title, int32_t icon_res,
                              int32_t show_as_action,
                              int32_t order_in_category,
                              int32_t group_id) {
    MenuEntry e;
    e.item_id = item_id;
    e.group_id = group_id;                      // S597 W39-4
    e.title = title;
    e.icon_res = icon_res;
    e.show_as_action = show_as_action;          // F-NEW-877a
    e.order_in_category = order_in_category;    // F-NEW-877a
    if (heap_) {
        e.item_oid = heap_->allocate(
            "Landroidx/appcompat/view/menu/MenuItemImpl;");
    }
    menus_[menu_oid].entries.push_back(e);
    if (e.item_oid != 0) item_owner_[e.item_oid] = menu_oid;
    return e.item_oid;
}

// S597 (#597, W39-4): the AOSP MenuBuilder removal family —
// removeItem(id) drops exactly the id; removeGroup(gid) drops exactly the
// group (the add() law stores group_id); clear() empties the pack. The
// pack is the single source of truth (size/findItem/getItem/the panel
// record driver all read it), so removal = pack rewrite. Answers the
// item count actually removed (diagnostic; AOSP void).
int MenuShadow::remove_items(uint32_t menu_oid, int32_t item_id,
                             int32_t group_id, bool clear_all) {
    auto it = menus_.find(menu_oid);
    if (it == menus_.end()) return 0;
    auto& v = it->second.entries;
    int removed = 0;
    if (clear_all) {
        removed = static_cast<int>(v.size());
        for (const auto& e : v) item_owner_.erase(e.item_oid);
        v.clear();
        return removed;
    }
    std::vector<MenuEntry> keep;
    keep.reserve(v.size());
    for (const auto& e : v) {
        bool drop = (item_id != 0)
                        ? (e.item_id == item_id)
                        : (e.group_id == group_id);
        if (drop) {
            ++removed;
            item_owner_.erase(e.item_oid);
        } else {
            keep.push_back(e);
        }
    }
    v.swap(keep);
    return removed;
}

// S597 (#597, W39-6): the header-field accessor (battery + renderer).
bool MenuShadow::get_header(uint32_t menu_oid, std::string* title,
                            int32_t* icon_resid,
                            uint32_t* view_id) const {
    auto it = menus_.find(menu_oid);
    if (it == menus_.end()) return false;
    if (title) *title = it->second.header_title;
    if (icon_resid) *icon_resid = it->second.header_icon_resid;
    if (view_id) *view_id = it->second.header_view_id;
    return true;
}

// S597 (#597, W39-7): the stored setCallback object (0 = none).
uint32_t MenuShadow::menu_callback(uint32_t menu_oid) const {
    auto it = menus_.find(menu_oid);
    return it != menus_.end() ? it->second.callback_id : 0;
}

const MenuShadow::MenuEntry* MenuShadow::entry_for_item(
    uint32_t item_oid) const {
    auto own = item_owner_.find(item_oid);
    if (own == item_owner_.end()) return nullptr;
    auto it = menus_.find(own->second);
    if (it == menus_.end()) return nullptr;
    for (auto& e : it->second.entries)
        if (e.item_oid == item_oid) return &e;
    return nullptr;
}

// ── F-NEW-877a: the MenuItem state mutators (ONE store, read by the
// toolbar action-census synthesis and the overflow-panel census). A miss
// (unknown item oid) is a silent no-op — AOSP would throw, but the bridge
// contract here accepts-and-ignores unknown receivers.
bool MenuShadow::set_item_visible(uint32_t item_oid, bool visible) {
    auto own = item_owner_.find(item_oid);
    if (own == item_owner_.end()) return false;
    auto it = menus_.find(own->second);
    if (it == menus_.end()) return false;
    for (auto& e : it->second.entries)
        if (e.item_oid == item_oid) {
            e.visible = visible;
            return true;
        }
    return false;
}

bool MenuShadow::set_item_show_as_action(uint32_t item_oid, int32_t flags) {
    auto own = item_owner_.find(item_oid);
    if (own == item_owner_.end()) return false;
    auto it = menus_.find(own->second);
    if (it == menus_.end()) return false;
    for (auto& e : it->second.entries)
        if (e.item_oid == item_oid) {
            e.show_as_action = flags;
            return true;
        }
    return false;
}

uint32_t MenuShadow::menu_for_item(uint32_t item_oid) const {
    auto own = item_owner_.find(item_oid);
    return own != item_owner_.end() ? own->second : 0;
}

}} // namespace miniandroid::framework

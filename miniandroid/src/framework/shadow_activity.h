// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S14 (Issue #612 android_shadows.h decomposition) — narrow Shadow-cluster
// header, split VERBATIM from android_shadows.h (3326 lines). The umbrella
// remains as the compatibility include; NEW code includes the narrowest
// header it uses. Class definitions are byte-identical to the pre-split file.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_ACTIVITY_H
#define MINIANDROID_FRAMEWORK_SHADOW_ACTIVITY_H

#include "shadow_types.h"
#include "adapter_scrap_bin.h"  // F-S231-A: RecycleBin scrap contract (re-export)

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
namespace miniandroid { namespace framework {


// ─────────────────────────────────────────────────────────────────────────
// IntentShadow — Intent creation, component resolution, startActivity.
//
// Tracks:
//   * The pending Intent set by the most recent startActivity call.
//   * The resolved target Activity class (component class).
//   * Intent extras (key/value map, type-erased).
//
// The ApplicationRuntime reads pending_intent() after each Activity
// callback returns and, if set, transitions to the target Activity by
// invoking its onCreate.
// ─────────────────────────────────────────────────────────────────────────
class IntentShadow : public Shadow {
public:
    struct PendingIntent {
        std::string action;            // Intent.getAction()
        std::string component_class;   // setComponent(...).getClassName()
        std::string component_package; // R-NEW-283 (CONT-122): setClassName(pkg,cls)/setComponent(CN) package half
        std::string package_name;      // setPackage(...)
        // S107 ROOT-015: Intent(String, Uri) data law — the parsed Uri is
        // intent DATA (AOSP Intent.setData), never the activity component.
        uint32_t data_uri_object = 0;
        std::string data_uri_class;
        std::map<std::string, std::string> extras_string;
        std::map<std::string, int32_t>  extras_int;
        std::map<std::string, bool>     extras_bool;
        int flags = 0;
        uint32_t intent_object_id = 0; // G08: heap object of this Intent
        // CODER7 ORDERED-BCAST law: intent categories (AOSP Intent
        // addCategory/hasCategory/getCategories; the broadcast-dispatch
        // category match reads these — IntentFilter.matchCategories).
        std::vector<std::string> categories;
        // CODER7 WAVE-3: the MIME type (setType/setDataAndType) and the
        // parsed data-URI dimensions (scheme/host/path) the
        // IntentFilter.matchData dispatch and resolution laws read.
        std::string type;
        std::string data_scheme;
        std::string data_host;
        std::string data_path;
        // CODER7 WAVE-11 (AOSP Intent.setIdentifier/getIdentifier, API 29):
        // the opaque identity string — filterEquals INCLUDES it (the W9
        // filterEquals law named it; the setter/getter were absent).
        std::string identifier;
    };

    std::string name() const override { return "Intent"; }
    void init(HeapAllocator* heap) override { heap_ = heap; }

    bool handles_class(const std::string& class_name) const override {
        return class_name == "Landroid/content/Intent;";
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"<init>", "setAction", "getAction", "setClass",
                "setClassName", "setComponent", "getComponent",
                "putExtra", "getStringExtra", "getIntExtra",
                "getBooleanExtra", "hasExtra", "setFlags", "addFlags",
                "getFlags", "setPackage", "setType", "setData",
                "setDataAndType", "getType", "getDataString",
                "filterEquals", "fillIn", "normalizeMimeType",
                // CODER7 WAVE-11: the normalize family (AOSP
                // setDataAndNormalize/setTypeAndNormalize/
                // setDataAndTypeAndNormalize — setData/... then
                // normalizeMimeType) + the API-29 identifier pair.
                "setDataAndNormalize", "setTypeAndNormalize",
                "setDataAndTypeAndNormalize", "setIdentifier",
                "getIdentifier",
                // CODER7 WAVE-12: the task-restart factory statics (AOSP
                // Intent.makeMainActivity / makeRestartActivityTask —
                // the launcher/notifications frontier).
                "makeMainActivity", "makeRestartActivityTask"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"createChooser", "parseUri", "toUri"};
    }

    // Record a startActivity(Intent) call. The ApplicationRuntime will
    // read this on the next drain point.
    void set_pending(std::shared_ptr<PendingIntent> intent) {
        // CODER7 WAVE-3: startActivities queues; a queued launch drains
        // before a later single pending (the queue holds the earlier
        // intents — FIFO across both slots).
        if (!pending_queue_.empty()) {
            pending_queue_.push_back(std::move(intent));
            return;
        }
        pending_ = std::move(intent);
    }
    // CODER7 WAVE-3: Context.startActivities(Intent[]) — every intent
    // becomes a pending launch in order (AOSP startActivities: the array
    // is launched as a sequence).
    void enqueue_pending(std::shared_ptr<PendingIntent> intent) {
        if (pending_ != nullptr) {
            pending_queue_.push_back(std::move(pending_));
        }
        pending_queue_.push_back(std::move(intent));
    }
    std::shared_ptr<PendingIntent> take_pending() {
        if (!pending_queue_.empty()) {
            auto p = std::move(pending_queue_.front());
            pending_queue_.erase(pending_queue_.begin());
            return p;
        }
        auto p = std::move(pending_); pending_.reset(); return p;
    }
    bool has_pending() const {
        return pending_ != nullptr || !pending_queue_.empty();
    }

    // ── CODER7 WAVE-7: cross-package ACTIVITY LAUNCH consults ───────────
    // The ENGINE owns the WAVE-5 store index (C7PackageIndex); the shadow
    // layer has no engine access, so startActivity consults it through
    // these callbacks — ONE component table, zero duplication (S185
    // VEND/DON'T-REWRITE). Both are set at engine wiring when a package
    // store is configured; UNSET (null) ⇒ byte-identical pre-W7 shadow
    // behavior (own-manifest resolution only, no launch gate).
    //
    // resolver: AOSP PackageManager.resolveIntent across ALL installed
    // packages (the W3 match law) — "" = no cross-package candidate.
    // gate: AOSP ActivityManagerService.checkComponentPermission +
    // Instrumentation.checkStartActivityResult — "" = allowed; else the
    // error contract "ACTIVITY_NOT_FOUND:..." or "SECURITY_EXCEPTION:..."
    // (the shadow maps the prefix to the synchronous exception).
    std::function<std::string(
        const std::string& action, const std::vector<std::string>& cats,
        const std::string& mime, const std::string& scheme,
        const std::string& host, const std::string& path, bool default_only)>
        c7_xpkg_activity_resolver_;
    std::function<std::string(const std::string& dotted_cls)>
        c7_activity_gate_;
    void set_c7_xpkg_activity_resolver(
        decltype(c7_xpkg_activity_resolver_) f) {
        c7_xpkg_activity_resolver_ = std::move(f);
    }
    void set_c7_activity_gate(decltype(c7_activity_gate_) f) {
        c7_activity_gate_ = std::move(f);
    }

    // S123 ACTION-RESOLVE law: manifest intent-filter action → activity
    // map (AOSP PackageManager.queryIntentActivities resolution). The
    // runtime registers every <activity> <intent-filter> <action> pair at
    // manifest-resolve time; startActivity on a component-less Intent with
    // an action string resolves its target activity from this map.
    void register_action_target(const std::string& action,
                                const std::string& activity_class) {
        action_targets_[action] = activity_class;
    }
    // ── CODER7 WAVE-3: the CATEGORY_DEFAULT resolution law (AOSP
    // Activity.resolveActivity with MATCH_DEFAULT_ONLY — the startActivity
    // implicit-resolution path) ──────────────────────────────────────────
    // Per-filter records (actions + categories) registered at manifest
    // resolve time; resolve_activity_target answers only filters that
    // declare android.intent.category.DEFAULT, falling back LAX (loudly
    // reported) to the action-only registry when NO filter does — legacy
    // corpus shapes keep launching while the strict law is observable.
    struct ActivityFilterEntry {
        std::string activity;
        std::vector<std::string> actions;
        std::vector<std::string> categories;
    };
    void register_activity_filter(const std::string& activity,
                                  const std::vector<std::string>& actions,
                                  const std::vector<std::string>& categories) {
        ActivityFilterEntry e;
        e.activity = activity;
        e.actions = actions;
        e.categories = categories;
        activity_filters_.push_back(std::move(e));
        for (const auto& a : actions)
            action_targets_[a] = activity;  // S123 registry preserved
    }
    std::string resolve_action_target(const std::string& action) const {
        auto it = action_targets_.find(action);
        return it != action_targets_.end() ? it->second : std::string();
    }
    std::string resolve_activity_target(
        const std::string& action,
        const std::vector<std::string>& intent_categories,
        bool* lax_used) const {
        if (lax_used) *lax_used = false;
        auto categories_satisfied = [&](const ActivityFilterEntry& f) {
            for (const auto& ic : intent_categories) {
                bool has = false;
                for (const auto& fc : f.categories)
                    if (fc == ic) { has = true; break; }
                if (!has) return false;
            }
            return true;
        };
        // Strict pass: the matching filter must declare CATEGORY_DEFAULT.
        for (const auto& f : activity_filters_) {
            bool has_action = false;
            for (const auto& a : f.actions)
                if (a == action) { has_action = true; break; }
            if (!has_action) continue;
            if (!categories_satisfied(f)) continue;
            bool dflt = false;
            for (const auto& fc : f.categories)
                if (fc == "android.intent.category.DEFAULT") {
                    dflt = true;
                    break;
                }
            if (dflt) return f.activity;
        }
        // Lax fallback: no DEFAULT-declaring filter for this action — the
        // S123 action registry answer (documented corpus-compat shape).
        std::string lax = resolve_action_target(action);
        if (!lax.empty() && lax_used) *lax_used = true;
        return lax;
    }

    // EXP-051: Public so ActivityShadow.startActivity can mark an
    // existing Intent heap object as pending. The Intent must already
    // have been created (the bytecode allocates it via new-instance +
    // <init> before calling startActivity).
    std::shared_ptr<PendingIntent> get_or_create_intent(uint32_t object_id);

private:
    std::shared_ptr<PendingIntent> pending_;
    // CODER7 WAVE-3: startActivities launch queue (FIFO ahead of pending_).
    std::vector<std::shared_ptr<PendingIntent>> pending_queue_;
    std::map<uint32_t, std::shared_ptr<PendingIntent>> intents_;
    std::map<std::string, std::string> action_targets_;  // S123 ACTION-RESOLVE
    std::vector<ActivityFilterEntry> activity_filters_;  // WAVE-3 DEFAULT law
};

// ─────────────────────────────────────────────────────────────────────────
// ActivityShadow — current Activity, lifecycle, view root.
//
// Tracks:
//   * current_activity_id  — heap object_id of the active Activity.
//   * current_activity_class — class descriptor (e.g. "Lorg/telegram/ui/LaunchActivity;").
//   * content_view_id     — heap object_id of the View set by setContentView.
//
// Lifecycle state machine (deterministic, single-threaded):
//   CREATED → STARTED → RESUMED → (PAUSED → STOPPED → DESTROYED)
//
// Lifecycle method invocations on the Activity heap object are NOT
// dispatched by this shadow — the engine's recursive invoke path
// handles those (it can find the Activity's onCreate in DEX bytecode).
// This shadow only tracks state.
// ─────────────────────────────────────────────────────────────────────────
class ActivityShadow : public Shadow {
public:
    enum class LifecycleState {
        NONE, CREATED, STARTED, RESUMED, PAUSED, STOPPED, DESTROYED
    };

    std::string name() const override { return "Activity"; }
    void init(HeapAllocator* heap) override { heap_ = heap; }

    bool handles_class(const std::string& class_name) const override {
        // EXP-087 Phase 3 (B2 FIX): Also handle Activity subclasses whose
        // names don't contain "Activity" (e.g. GameMasterDice extends
        // ListActivity, StopWatch extends Activity). We handle any class
        // that could have inherited setContentView/getIntent/etc.
        return class_name == "Landroid/app/Activity;" ||
               class_name == "Landroid/app/ListActivity;" ||
               class_name.find("/Activity;") != std::string::npos ||
               class_name.find("LaunchActivity") != std::string::npos ||
               class_name.find("LoginActivity")  != std::string::npos ||
               class_name.find("Activity;") != std::string::npos ||
               // EXP-087: Also match known Activity subclass patterns
               class_name.find("/GameMasterDice;") != std::string::npos ||
               class_name.find("/StopWatch;") != std::string::npos ||
               class_name.find("/Notes;") != std::string::npos ||
               class_name.find("/NoteMain;") != std::string::npos ||
               class_name.find("/MainActivity;") != std::string::npos ||
               class_name.find("/AndroidLauncher;") != std::string::npos;
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"setContentView", "getContentView", "findViewById",
                "getIntent", "setIntent", "finish", "getApplicationContext",
                "getFragmentManager", "getWindow", "getWindowManager",
                "getResources", "getPackageManager", "getPackageName",
                "getClassLoader", "getFilesDir", "getCacheDir",
                "getSharedPreferences", "startActivity", "startActivityForResult",
                "getCallingActivity", "getCallingPackage",
                // CODER7 WAVE-11: AOSP Activity.moveTaskToBack(boolean) —
                // the containing task moves to the BACK of the activity
                // stack (never finishes the activity).
                "moveTaskToBack",
                // GP-582 (S220, TheXTech reproducer): AOSP Activity.isTaskRoot —
                // true iff no other activity lives beneath this one in the
                // task. TheXTech Launcher.onCreate early-exits (finish()
                // BEFORE super.onCreate) when it answers false.
                "isTaskRoot"};
    }
    std::vector<std::string> stubbed_methods() const override {
        // W45-7 re-land: registerForContextMenu moved to the HANDLED set
        // (the context-menu registration law); findViewById is handled by
        // the W45-1/F-NEW-889 one-law.
        return {"runOnUiThread", "overridePendingTransition",
                "findViewById"};
    }

    void set_current_activity(uint32_t id, const std::string& cls) {
        current_activity_id_ = id;
        current_activity_class_ = cls;
        // ENG-116 (MW-008): AOSP onCreateOptionsMenu fires per ACTIVITY
        // INSTANCE — a scene-switch launch (CPU Stats' config/about faces)
        // must re-arm the drain, or only the first toolbar ever gets its
        // action rows.
        options_menu_drained_ = false;
        state_ = LifecycleState::CREATED;
    }
    // ── R-NEW-341 (S40): application identity law ──────────────────────
    // AOSP: ActivityThread binds ONE Application object per process;
    // getApplicationContext() and getApplication() must serve THAT object
    // (Hilt/DI type-check it: instanceof Application → Lxb0;.d() unwrap).
    // The engine's bind_manifest_application publishes the bound heap
    // object id + class here so the shadow dispatch path and the engine's
    // P0.7 path never disagree on identity.
    void set_application_heap_identity(uint32_t id, const std::string& cls) {
        application_heap_id_ = id;
        application_heap_class_ = cls;
    }
    uint32_t application_heap_id() const { return application_heap_id_; }
    // UNIFIED_011.3 FRAME-2 (§23): record ONLY the activity's heap object id
    // (no lifecycle-state side effects). Used by execute_apk_with_activity so
    // post-launch probes (click-test android:onClick dispatch) can invoke
    // handlers with the REAL activity instance as `this`.
    void set_activity_heap_id(uint32_t id) { current_activity_id_ = id; }
    // ── F-NEW-875 (S39, #599): the AOSP Activity.mTitle model ──────────
    // ActivityThread.performLaunchActivity loads the title through
    // ActivityInfo.loadLabel (the component label, else the application
    // label) BEFORE attach; Activity.setTitle(CharSequence) overwrites
    // it afterwards. Stored per activity OBJECT (keyed by heap oid) —
    // the app's bytecodes never iget the framework field directly (only
    // the getTitle()/setTitle() methods), so a shadow-side store cannot
    // drift from the interpreter's field view.
    void set_activity_title(uint32_t activity_obj_id, const std::string& t) {
        if (activity_obj_id != 0) activity_titles_[activity_obj_id] = t;
    }
    std::string activity_title(uint32_t activity_obj_id) const {
        auto it = activity_titles_.find(activity_obj_id);
        return it == activity_titles_.end() ? std::string() : it->second;
    }
    // ENG-116 (MW-008): once-per-activity options-menu drain flag
    bool options_menu_drained() const { return options_menu_drained_; }
    void set_options_menu_drained() { options_menu_drained_ = true; }
    uint32_t current_activity_id() const { return current_activity_id_; }
    const std::string& current_activity_class() const { return current_activity_class_; }
    LifecycleState state() const { return state_; }
    void set_state(LifecycleState s) { state_ = s; }

    void set_content_view(uint32_t view_id) { content_view_id_ = view_id; }
    uint32_t content_view_id() const { return content_view_id_; }

    // ── S27-W3 (the content-view attachment law, appcompat family) ──────
    // The U007 res-inflate APP root (the layout inflated by
    // setContentView(res)), recorded SEPARATELY from content_view_id_:
    // the appcompat F165 path re-points content_view_id_ at the SUBDECOR
    // root when the decoration chain assembles, which silently erased the
    // app root's identity and left it outside the window tree (flip
    // baseline: census ContentFrameLayout children=0, verdict
    // DEFAULT_BACKGROUND_ONLY). The F165 mContentParent adoption consumes
    // this — AOSP contentParent.addView(appLayout).
    void set_u007_inflate_root(uint32_t root_id) { u007_inflate_root_ = root_id; }
    uint32_t u007_inflate_root() const { return u007_inflate_root_; }

    // ── G08: Activity stack + result + launch-intent identity ──────────
    // TransactionExecutor law: a launched activity pushes onto the task
    // stack; finish() pops and RESTORES the previous entry (restart law).
    struct ActivityRecord {
        uint32_t obj_id = 0;            // heap object of the Activity
        std::string cls;                // DEX descriptor
        uint32_t content_view_id = 0;   // its window content root
        LifecycleState state = LifecycleState::CREATED;
        // G08: >= 0 when THIS record's activity launched the current one
        // for a result — delivered to it on pop as onActivityResult.
        int launched_for_request = -1;
        // CODER7 WAVE-3: the caller identity of THIS record's activity
        // (who launched IT for a result) — restored as the current caller
        // on pop so the revived activity answers getCallingActivity for
        // its OWN launch (AOSP ActivityThread activity record).
        std::string launched_by_cls;
    };
    void push_activity_record(const ActivityRecord& r) {
        stack_.push_back(r);
    }

    // ── F-058 (R-NEW-279): Application.ActivityLifecycleCallbacks registry ──
    // AOSP law (Application.java, android-14): mActivityLifecycleCallbacks is
    // a CopyOnWriteArrayList<Application.ActivityLifecycleCallbacks>.
    // registerActivityLifecycleCallbacks APPENDS (duplicates allowed — AOSP
    // never dedupes); unregisterActivityLifecycleCallbacks removes BY
    // IDENTITY (first equal object). Activity.registerActivityLifecycle
    // Callbacks (Activity.java L1627) DELEGATES to the application — the
    // registry is process-wide (one per application), so storing it on the
    // ActivityShadow (the process-wide activity hub) preserves the AOSP
    // visibility: every activity's lifecycle event fans out to every
    // registered observer.
    // Dispatch order law: registration order, per event:
    //   onActivityPreCreated → onCreate → onActivityCreated →
    //   onActivityPostCreated  (and the Started/Resumed pairs likewise).
    // The observer method names are FRAMEWORK-INTERFACE names
    // (android/app/Application$ActivityLifecycleCallbacks) — R8 cannot
    // rename them on implementations (verified in dooz 1.0.18 DEX:
    // androidx/lifecycle/v.onActivityPreCreated keeps its name), so
    // name-based dispatch is the general law, not a heuristic.
    struct LifecycleCallbackEntry {
        uint32_t oid = 0;     // heap object of the observer
        std::string cls;      // runtime class descriptor of the observer
    };
    void register_lifecycle_callback(uint32_t oid, std::string cls) {
        // CopyOnWriteArrayList.add semantics: append unconditionally.
        lifecycle_callbacks_.push_back({oid, std::move(cls)});
    }
    bool unregister_lifecycle_callback(uint32_t oid) {
        // AOSP remove: first identity match (ArrayList.indexOf equality).
        for (auto it = lifecycle_callbacks_.begin();
             it != lifecycle_callbacks_.end(); ++it) {
            if (it->oid == oid) {
                lifecycle_callbacks_.erase(it);
                return true;
            }
        }
        return false;
    }
    const std::vector<LifecycleCallbackEntry>& lifecycle_callbacks() const {
        return lifecycle_callbacks_;
    }
    size_t lifecycle_callback_count() const { return lifecycle_callbacks_.size(); }

    // Pop the top record: the popped entry IS the previous activity —
    // restore it as current (the current activity, which is NOT in the
    // stack, is being destroyed by the finish cascade). Returns false when
    // the stack is empty (plain finish of the root — nothing to restore).
    bool pop_activity_record(ActivityRecord* out_popped) {
        if (stack_.empty()) return false;
        ActivityRecord top = stack_.back();
        stack_.pop_back();
        current_activity_id_ = top.obj_id;
        current_activity_class_ = top.cls;
        content_view_id_ = top.content_view_id;
        state_ = top.state;
        // CODER7 WAVE-3: the revived activity answers getCallingActivity
        // for its OWN launch (its caller identity rides its record).
        current_caller_cls_ = top.launched_by_cls;
        if (out_popped) *out_popped = top;
        return true;
    }
    size_t stack_depth() const { return stack_.size(); }

    // ── CODER7 WAVE-3: task-stack search for the launch-flag laws ──────
    // Topmost record matching cls (CLEAR_TOP scans from the top), or -1.
    int find_record_index_by_cls(const std::string& cls) const {
        for (int i = (int)stack_.size() - 1; i >= 0; --i)
            if (stack_[i].cls == cls) return i;
        return -1;
    }
    // Pop and return EVERY record above idx (the CLEAR_TOP close set);
    // the record at idx stays.
    std::vector<ActivityRecord> take_records_above(int idx) {
        std::vector<ActivityRecord> out;
        if (idx < 0 || idx >= (int)stack_.size()) return out;
        out.assign(stack_.begin() + idx + 1, stack_.end());
        stack_.resize(idx + 1);
        return out;
    }
    // Pop and return the record at idx (the CLEAR_TOP target for the
    // standard-mode destroy-and-recreate law).
    ActivityRecord take_record_at(int idx) {
        ActivityRecord r = stack_[idx];
        stack_.erase(stack_.begin() + idx);
        return r;
    }
    const ActivityRecord* record_at(int idx) const {
        return idx >= 0 && idx < (int)stack_.size() ? &stack_[idx] : nullptr;
    }

    // startActivityForResult(Intent, requestCode): the request code rides
    // with the pending launch; onActivityResult(request, result, data) is
    // delivered to the CALLER on pop (before its onStart — the
    // onActivityResult-before-onResume law).
    void set_pending_launch_request_code(int rc) { pending_request_code_ = rc; }
    int take_pending_launch_request_code() {
        int rc = pending_request_code_;
        pending_request_code_ = -1;
        return rc;
    }
    // ── CODER7 WAVE-3: the caller-identity law (AOSP
    // Activity.getCallingActivity / getCallingPackage) ────────────────────
    // startActivityForResult captures the CURRENT activity as the caller;
    // the launched activity answers it (null for plain startActivity
    // launches and for activities launched without a caller).
    void set_pending_launch_caller(std::string cls) {
        pending_launch_caller_ = std::move(cls);
    }
    std::string take_pending_launch_caller() {
        auto c = pending_launch_caller_;
        pending_launch_caller_.clear();
        return c;
    }
    const std::string& current_caller_cls() const { return current_caller_cls_; }
    void set_current_caller_cls(std::string cls) {
        current_caller_cls_ = std::move(cls);
    }
    // The running package (the ComponentName package half of the caller).
    void set_runtime_package(const std::string& p) { runtime_package_ = p; }
    const std::string& runtime_package() const { return runtime_package_; }
    // ── CODER7 WAVE-3: the per-activity mFinished law ───────────────────
    // AOSP Activity.mFinished: once finish() was requested on an activity
    // the flag stays true through its teardown (onDestroy still observes
    // isFinishing()==true). Tracked per heap object — the old process-wide
    // pending_finish_ reset answered false there.
    void mark_finished(uint32_t oid) { finished_by_oid_[oid] = true; }
    bool is_finished(uint32_t oid) const {
        auto it = finished_by_oid_.find(oid);
        return it != finished_by_oid_.end() && it->second;
    }
    // Activity.setResult(resultCode, data) — recorded on the CURRENT record.
    void set_result(int result_code, uint32_t data_intent_id) {
        has_result_ = true;
        result_code_ = result_code;
        result_data_intent_id_ = data_intent_id;
    }
    bool take_result(int* result_code, uint32_t* data_intent_id) {
        // W20-K (S237-WS8, AOSP Activity.java @android-14 L953): mResultCode
        // is a DEFAULT (RESULT_CANCELED), not an "unset" sentinel. finish()
        // delivers (RESULT_CANCELED, null Intent) even when the child never
        // called setResult. The one-shot law is preserved (slot cleared).
        if (result_code)
            *result_code = has_result_ ? result_code_ : 0;
        if (data_intent_id)
            *data_intent_id = has_result_ ? result_data_intent_id_ : 0;
        has_result_ = false;
        return true;
    }
    // Evidence-only accessor: delivery no longer depends on has_result().
    bool has_result() const { return has_result_; }
    // The Intent the current activity was LAUNCHED with — getIntent()
    // returns it so extras propagate through the real pipeline.
    void set_launch_intent_id(uint32_t id) { launch_intent_id_ = id; }
    uint32_t launch_intent_id() const { return launch_intent_id_; }

    // ── F-BG-22-LAUNCH-INTENT-1 (ANDROID-RUNTIME-06) ────────────────────
    // The CALLER-SPECIFIED launch Intent. AOSP `am start -a ACTION -n
    // pkg/.Comp --ei k v` builds an Intent in the shell and
    // ActivityThread.handleLaunchActivity hands THAT intent to the
    // component; the component's onCreate reads getIntent().getAction()/
    // getIntExtra(...). Before this law the launcher activity's getIntent()
    // could only ever answer the synthetic ACTION_MAIN intent, so a
    // component whose entry contract is an ACTION (Better Alarm's
    // HandleSetAlarm / SET_ALARM) could not be exercised at all.
    // Empty spec = the pre-existing launcher dispatch, byte-identical.
    struct LaunchSpec {
        std::string action;
        std::string component_class;    // dotted fqcn
        std::string component_package;  // setPackage/ComponentName package half
        std::vector<std::string> categories;
        std::map<std::string, std::string> extras_string;
        std::map<std::string, int64_t> extras_long;
        std::map<std::string, int32_t> extras_int;
        std::map<std::string, bool> extras_bool;
        bool active() const {
            return !action.empty() || !component_class.empty() ||
                   !categories.empty() || !extras_int.empty() ||
                   !extras_long.empty() || !extras_string.empty() ||
                   !extras_bool.empty();
        }
    };
    void set_launch_spec(LaunchSpec spec) {
        launch_spec_ = std::move(spec);
        launch_spec_applied_ = false;
    }
    const LaunchSpec& launch_spec() const { return launch_spec_; }
    // One-shot: the spec is applied to the synthetic launch Intent exactly
    // once, so a later getIntent() cannot re-apply it over app mutations
    // (AOSP: the app owns mIntent after launch — setIntent() must win).
    bool take_launch_spec_apply() {
        if (!launch_spec_.active() || launch_spec_applied_) return false;
        launch_spec_applied_ = true;
        return true;
    }

    // G07: Activity.finish() law (Activity.java finish → ActivityThread.
    // handleDestroyActivity): finish() does NOT destroy synchronously — it
    // REQUESTS destruction; the runtime performs the PAUSED → STOPPED →
    // DESTROYED cascade at the next frame boundary. The shadow records the
    // request; the ExecutionEngine consumes it (take_pending_finish).
    // F-NEW-174 (S87): the FINISHER's identity is captured — the shadow is
    // a process-wide singleton, so a finish() from a NON-current activity
    // (the classic SplashActivity.finish() after startActivity(Main)) must
    // not be applied to the CURRENT top. AOSP: an already-STOPPED finisher
    // gets onDestroy directly; the resumed top is untouched.
    void request_finish() { pending_finish_ = true; }
    void request_finish(uint32_t oid, const std::string& cls) {
        pending_finish_ = true;
        pending_finish_obj_id_ = oid;
        pending_finish_cls_ = cls;
        finished_by_oid_[oid] = true;  // CODER7 WAVE-3: mFinished persists
    }
    // ── CODER7 WAVE-9: the finishAffinity law (AOSP Activity.finishAffinity:
    // "Finish this activity as well as all activities immediately below it
    // in the current task that have the same affinity"). The engine's
    // affinity proxy is the OWNING PACKAGE (AOSP: an activity's affinity
    // defaults to its manifest package). Every same-package record in the
    // stack is marked finished (mFinished persists per record); the
    // teardown cascade reuses the pending-finish path. Returns the count.
    int request_finish_affinity(uint32_t oid, const std::string& cls) {
        // Canonical form: descriptor "Lc7/laws/Main;" and dotted
        // "c7.laws.Main" both reduce to the owning package "c7.laws"
        // (AOSP: the affinity default = the manifest package).
        auto c7_pkg_of = [](const std::string& desc) -> std::string {
            std::string s = desc;
            if (!s.empty() && s[0] == 'L') s = s.substr(1);
            if (!s.empty() && s.back() == ';') s.pop_back();
            for (auto& c : s)
                if (c == '/') c = '.';
            size_t dot = s.rfind('.');
            if (dot != std::string::npos) return s.substr(0, dot);
            return s;
        };
        const std::string want = c7_pkg_of(cls);
        int marked = 0;
        for (auto& r : stack_) {
            if (c7_pkg_of(r.cls) == want) {
                finished_by_oid_[r.obj_id] = true;
                marked++;
            }
        }
        request_finish(oid, cls);  // cascade starts at the finisher
        return marked;
    }
    bool pending_finish() const { return pending_finish_; }
    bool take_pending_finish() {
        bool p = pending_finish_;
        pending_finish_ = false;
        if (!p) {
            pending_finish_obj_id_ = 0;
            pending_finish_cls_.clear();
        }
        return p;
    }
    uint32_t pending_finisher_obj_id() const { return pending_finish_obj_id_; }
    const std::string& pending_finisher_cls() const { return pending_finish_cls_; }
    // G08: erase a specific (beneath, already dead) record from the task
    // stack by heap id — the finisher-beneath law removes its record
    // WITHOUT restoring anything (the resumed top stays on top).
    bool erase_record_by_obj_id(uint32_t oid) {
        for (auto it = stack_.begin(); it != stack_.end(); ++it) {
            if (it->obj_id == oid) {
                stack_.erase(it);
                return true;
            }
        }
        return false;
    }

    // EXP-087 Phase 3 (B2 FIX): Set the APK path so setContentView(int)
    // can find the layout_cache.json next to the APK.
    void set_apk_path(const std::string& path) { apk_path_ = path; }
    // S101: read access for sibling shadows (WebView asset-render law).
    const std::string& apk_path() const { return apk_path_; }

    // UNIFIED_007: real inflation evidence
    const std::string& last_inflate_stats() const { return last_inflate_stats_; }

    // ── SECONDARY CAMPAIGN V2 (legacy-default-screen honesty law) ──────
    // Outcome of the LAST setContentView(int) inflation attempt:
    //   false = no attempt yet, OR the attempt produced a real root.
    //   true  = the attempt ran and produced NO root (inflate failure).
    // The engine's frame-truth census consumes this to classify the frame
    // RESOURCE_INFLATION_FAILED instead of silently keeping the legacy
    // default screen (a failed real APK inflation is RENDER BLOCKED,
    // never a synthetic success).
    bool last_inflate_failed() const { return last_inflate_failed_; }
    void set_last_inflate_failed(bool v) { last_inflate_failed_ = v; }

    // ── W46-1 (the savedstate wave, S11): the last onSaveInstanceState
    // Bundle the cascade handed the app. AOSP
    // ActivityThread.handleRelaunchActivity hands the SAME Bundle back to
    // the recreated activity's onCreate/onRestoreInstanceState — the
    // round-trip law. The save side lands with the finish cascade; the
    // recreate wiring records which class it saved for.
    void set_saved_state_bundle(uint32_t bundle_id,
                                const std::string& cls) {
        saved_state_bundle_id_ = bundle_id;
        saved_state_for_cls_ = cls;
    }
    uint32_t saved_state_bundle_id() const {
        return saved_state_bundle_id_;
    }
    const std::string& saved_state_for_cls() const {
        return saved_state_for_cls_;
    }

private:
    bool last_inflate_failed_ = false;
    uint32_t current_activity_id_ = 0;
    std::string current_activity_class_;
    bool options_menu_drained_ = false;  // ENG-116
    // ── W45-7/8 (the context-menu registration state; re-landed on main
    // after the 17th recycle — the original landed on the w28-coder4 lane,
    // #597 comment 7656514390): AOSP Activity keeps the per-activity
    // registerForContextMenu(view) set; unregister removes (the AOSP
    // clear); openContextMenu consults it (an unregistered view answers
    // false — the menu never shows).
    std::vector<uint32_t> context_menu_views_;
    // ── W46-1 (the savedstate wave, S11): see the accessor above.
    uint32_t saved_state_bundle_id_ = 0;
    std::string saved_state_for_cls_;
    // R-NEW-341: the process-wide Application identity (AOSP: exactly one
    // Application object per process, bound by ActivityThread).
    uint32_t application_heap_id_ = 0;
    std::string application_heap_class_;
    // S110 ROOT-047: per-activity base context (AOSP ContextWrapper.mBase
    // identity law — attachBaseContext binds it BEFORE onCreate, so
    // getBaseContext() inside onCreate is NEVER null). Keyed by the
    // activity/receiver object id.
    std::map<uint32_t, uint32_t> base_contexts_;
    std::map<uint32_t, std::string> base_context_classes_;
    // F-NEW-875 (S39): per-activity title (AOSP Activity.mTitle — loaded
    // by ActivityThread at launch, overwritten by setTitle). Keyed by the
    // activity object id.
    std::map<uint32_t, std::string> activity_titles_;
    // F-NEW-197: createConfigurationContext law — derived context id →
    // the override Configuration heap object (bounded evidence record).
    std::map<uint32_t, uint32_t> config_overrides_;
  public:
    // F-NEW-197 CONFIG-CONTEXT dual-view recorder: both dispatch layers
    // (ActivityShadow::dispatch + try_shadow_dispatch) register derived
    // contexts here so the S110 base-context law serves the full chain
    // (getBaseContext/getResources on AOSP createConfigurationContext
    // results — non-NULL always).
    void record_config_context(uint32_t derived_id, uint32_t base_id,
                               uint32_t override_config_id) {
        if (derived_id == 0) return;
        base_contexts_[derived_id] = base_id;
        base_context_classes_[derived_id] = "Landroid/content/Context;";
        if (override_config_id != 0)
            config_overrides_[derived_id] = override_config_id;
    }
    uint32_t content_view_id_ = 0;
    // S27-W3: the U007 res-inflate app root (see the accessor above).
    uint32_t u007_inflate_root_ = 0;
    // F-LISTACTIVITY (AOSP ListActivity.getListView law): cached
    // android.R.id.list view id (AOSP ListActivity mList handle) + the
    // pending setListAdapter adapter identity drained by the engine.
    // AOSP ListActivity resolves its managed ListView through
    // findViewById(android.R.id.list) and caches it in mList; getListView()
    // returns that handle. The inflated ListView node carries
    // android_view_id == android.R.id.list (0x0102000A), so the shadow
    // resolves it from the ViewShadow tree on first call.
    uint32_t list_activity_list_id_ = 0;
    uint32_t list_activity_pending_adapter_ = 0;
    uint32_t list_activity_list_id() const { return list_activity_list_id_; }
    uint32_t take_list_activity_adapter() {
        uint32_t a = list_activity_pending_adapter_;
        list_activity_pending_adapter_ = 0;
        return a;
    }
    // F-058 (R-NEW-279): Application.ActivityLifecycleCallbacks registry
    // (CopyOnWriteArrayList semantics — see public accessors above).
    std::vector<LifecycleCallbackEntry> lifecycle_callbacks_;
    // EXP-074: Layout resource ID from setContentView(int layoutResId).
    int32_t layout_resource_id_ = 0;
    LifecycleState state_ = LifecycleState::NONE;
    bool pending_finish_ = false;   // G07: finish() requested, not yet applied
    // CODER7 WAVE-3: caller identity + per-activity mFinished state.
    std::string current_caller_cls_;       // the current activity's caller
    std::string pending_launch_caller_;    // captured at startActivityForResult
    std::string runtime_package_;          // the running package
    std::map<uint32_t, bool> finished_by_oid_;  // per-activity mFinished
    // F-NEW-174 (S87): identity of the activity that called finish() —
    // 0/empty when the legacy path (unknown receiver) requested it.
    uint32_t pending_finish_obj_id_ = 0;
    std::string pending_finish_cls_;
    // G08: task stack (bottom..top; the ROOT activity is stack_[0] once a
    // second activity pushes — the current activity is NOT in the stack).
    std::vector<ActivityRecord> stack_;
    int pending_request_code_ = -1;
    bool has_result_ = false;
    int result_code_ = 0;
    uint32_t result_data_intent_id_ = 0;
    uint32_t launch_intent_id_ = 0;
    // F-BG-22-LAUNCH-INTENT-1: caller-specified launch Intent spec.
    LaunchSpec launch_spec_;
    bool launch_spec_applied_ = false;
    // EXP-087 Phase 3 (B2 FIX): APK path for layout_cache.json lookup
    std::string apk_path_;
    // UNIFIED_007: JSON stats from last real inflation
    std::string last_inflate_stats_;
    std::vector<std::string> warnings_;
};

// ─────────────────────────────────────────────────────────────────────────
// ViewShadow — minimal View/ViewGroup hierarchy (semantic, no rendering).
//
// Each View heap object is tracked by:
//   * view_id           — the object_id (== heap object_id)
//   * parent_id         — 0 if root, else the parent ViewGroup's view_id
//   * children           — list of child view_ids (empty for leaf Views)
//   * view_id_android    — the Android `R.id.*` int set by setId() or XML
//   * class_desc         — View subclass class descriptor
//
// Operations supported:
//   * View.<init>(Context)   — allocate a fresh View heap object
//   * View.setId(int)        — record the Android view id
//   * View.getId()           — return the recorded id
//   * ViewGroup(View).addView(View) — parent->children.push_back(child)
//   * ViewGroup(View).removeView(View)
//   * View.getParent()       — return parent_id (or null)
//   * View.getChildAt(int)   — return children[i] or null
//   * View.getChildCount()   — return children.size()
//   * Activity.setContentView(View) — set the content_view on ActivityShadow
//   * Activity.findViewById(int)   — BFS the hierarchy for a view with
//                                       matching view_id_android
// ─────────────────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────────────────
// G11 FIX-G11-002 — LayoutInflaterShadow (AOSP LayoutInflater law).
//
// Real Android: LayoutInflater.from(context) returns the shared inflater;
// inflate(resid, root[, attachToRoot]) parses the layout XML and, when a
// root is supplied with attachToRoot (the 2-arg overload defaults
// attachToRoot to root != null), attaches the inflated tree INTO the root
// and returns the root. App View constructors rely on this to build their
// child hierarchy (CalculatorDisplay.<init> → inflate(R.layout.display, this)).
// Without this shadow the call silently bridged to nothing and the
// constructor-built subtree vanished.
//
// Dispatch:
//   * static LayoutInflater.from(Context) — singleton heap object
//   * inflate(int)                       — inflate, return new root
//   * inflate(int, View)                 — attach INTO root, return root
//   * inflate(int, View, boolean)        — attach per attachToRoot flag
// ─────────────────────────────────────────────────────────────────────────
class LayoutInflaterShadow : public Shadow {
public:
    std::string name() const override { return "LayoutInflater"; }
    bool handles_class(const std::string& cls) const override {
        return cls == "Landroid/view/LayoutInflater;";
    }
    CallResult dispatch(const CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override {
        return {"from", "inflate"};
    }
};
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_ACTIVITY_H

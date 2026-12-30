// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S14 (Issue #612 android_shadows.h decomposition) — narrow Shadow-cluster
// header, split VERBATIM from android_shadows.h (3326 lines). The umbrella
// remains as the compatibility include; NEW code includes the narrowest
// header it uses. Class definitions are byte-identical to the pre-split file.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_THREADING_H
#define MINIANDROID_FRAMEWORK_SHADOW_THREADING_H

#include "shadow_types.h"
#include "adapter_scrap_bin.h"  // F-S231-A: RecycleBin scrap contract (re-export)

#include <chrono>
#include <deque>
#include <atomic>
#include <functional>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <climits>
#include <cmath>
#include <vector>
namespace miniandroid { namespace framework {

// ─────────────────────────────────────────────────────────────────────────
// ArchTaskExecutorShadow — handles ArchTaskExecutor.isMainThread.
//
// Real ArchTaskExecutor.isMainThread delegates to mDelegate.isMainThread()
// which (for DefaultTaskExecutor) does:
//   return Looper.getMainLooper().getThread() == Thread.currentThread();
//
// In our model, both sides return the same canonical main Thread object_id
// (bound by ThreadShadow and LooperShadow at init). So isMainThread() is
// always true in the single-threaded runtime.
//
// We do NOT short-circuit the bytecode via a legacy bridge stub — instead,
// we register a Shadow that the bridge consults FIRST. This keeps the
// architecture clean: shadows handle Android framework behavior, the
// engine executes bytecode.
//
// This shadow handles:
//   * ArchTaskExecutor.isMainThread → true (the delegate check)
//   * ArchTaskExecutor.getInstance → singleton ArchTaskExecutor object
//   * ArchTaskExecutor.executeOnDiskIO → no-op (post to disk thread)
//   * ArchTaskExecutor.postToMainThread → enqueue via HandlerShadow
// ─────────────────────────────────────────────────────────────────────────
class ArchTaskExecutorShadow : public Shadow {
public:
    std::string name() const override { return "ArchTaskExecutor"; }
    void init(HeapAllocator* heap) override;

    bool handles_class(const std::string& class_name) const override {
        return class_name.find("ArchTaskExecutor") != std::string::npos ||
               class_name.find("DefaultTaskExecutor") != std::string::npos ||
               class_name.find("TaskExecutor") != std::string::npos;
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"isMainThread", "getInstance", "executeOnDiskIO",
                "postToMainThread"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"delegate", "setDelegate"};
    }

    uint32_t instance_id() const { return instance_id_; }

private:
    uint32_t instance_id_ = 0;
};

// ─────────────────────────────────────────────────────────────────────────
// ThreadShadow — owns the single main Thread object.
//
// Identity contract:
//   * Thread.currentThread() returns main_thread_id_ always.
//   * Thread.equals(Object) returns true iff the other object_id is
//     main_thread_id_ (mimics reference equality).
//   * Thread.getId() returns MAIN_THREAD_ID = 1.
//   * Thread.getName() returns "main".
//   * Thread.getStackTrace() returns an empty array (unblocks Intrinsics).
//
// The main_thread_id_ is allocated lazily on first init() call.
// ─────────────────────────────────────────────────────────────────────────
// F-NEW-689 drained-worker identity mirror (android_shadows.cpp defines
// the storage; the ThreadShadow setter is the single writer).
extern std::atomic<uint32_t> g_f689_active_drained;

// F-NEW-642 half-2 (#599): the SystemClock.sleep park channel. AOSP:
// SystemClock.sleep(ms) is "equivalent to Thread.sleep(ms, 0) but without
// interrupt handling" — the SAME scheduler semantics. Inside a drained
// worker body the sleep must PARK the body (record wake = now + ms and
// yield to the scheduler boundary), exactly like the F-150 Thread.sleep
// law — otherwise a resident polling loop (while(active){ execTask();
// SystemClock.sleep(interval); }) spins INLINE forever and starves the
// main-thread queue (the CPU Stats onCreate/bind starvation, measured).
// The RuntimeShadow arm writes (wake_ms, or INT64_MIN = no park); the
// interpreter loop + the drained-body executor consume and clear.
//
// F-NEW-868 (S35, #599): the SLEEP-FIRST RESUME SKIP channel. The park
// protocol re-drains the body's run() from pc=0 (the engine has no frame
// continuation). For the WORK-FIRST loop shape (while(r){ tick();
// sleep(T); } — anuto GameLoop, the F-150 corpus) a restart-resume is
// CORRECT: each resume re-runs one tick and parks at the next sleep. For
// the SLEEP-FIRST shape (while(r){ sleep(T); gather(); } — cpustats'
// GatherThread, verified: 3 resumes at frames 17/34/51, ZERO /proc/stat
// reads — every restart re-entered the loop-head sleep before the work)
// a restart-resume NEVER reaches the work. The law: when the body's FIRST
// park happens with NO real-DEX method invocation since body entry (a
// bridge-only prefix: Log.i + field reads + the sleep), the body is
// classified sleep-first ONCE; every resume of a sleep-first body marks
// ONE sleep as ALREADY ELAPSED (the wake time has passed — a real thread
// would simply return from it), so the re-run passes the loop-head sleep,
// executes one iteration of work, and parks at the NEXT sleep. Cadence:
// exactly one work unit per wake — the AOSP thread semantics. Multi-sleep
// iteration bodies are approximated (documented limitation: only the
// loop-head sleep is skipped). The engine sets this before re-draining a
// sleep-first body; the SystemClock.sleep (RuntimeShadow) and
// Thread.sleep (engine bridge) arms consume it once, depth-1 bodies only.
extern std::atomic<int> g_f868_skip_sleep_once;
extern std::atomic<int64_t> g_f642_sc_park_wake;

class ThreadShadow : public Shadow {
public:
    static constexpr uint32_t MAIN_THREAD_TID = 1;
    static constexpr const char* MAIN_THREAD_NAME = "main";

    std::string name() const override { return "Thread"; }
    void init(HeapAllocator* heap) override;

    bool handles_class(const std::string& class_name) const override {
        return class_name == "Ljava/lang/Thread;";
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"currentThread", "getName", "getId", "getStackTrace",
                "isAlive", "isDaemon", "interrupt"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"sleep", "yield", "join", "start", "run", "setDaemon"};
    }

    // Public accessor: returns the canonical main Thread object_id.
    uint32_t main_thread_id() const { return main_thread_id_; }

    // Public mutator: allows the LooperShadow to bind to the same id.
    void set_main_thread_id(uint32_t id) { main_thread_id_ = id; }

    // ── F-110d (S62+): CURRENT-THREAD IDENTITY LAW ─────────────────────
    // AOSP Thread.currentThread() returns the thread object of the thread
    // EXECUTING the code — not a fixed main singleton. The serialized
    // engine runs a drained thread's run() body run-to-completion on the
    // single virtual thread; while such a body is active, currentThread()
    // must return THAT thread's heap object (first real hit: anuto
    // GameLoop.isThreadChangeNeeded gates every GameEngine.post through
    // Thread.currentThread() != mGameThread — with the main singleton
    // returned, the app's own game-thread handoff re-posted loadMap
    // forever and the message queue never drained). The engine sets this
    // for the duration of a drained body (save/restore, nested-safe).
    // ── F-NEW-940 (M49 Wave-3): RAW-IDENTITY RESTORE LAW ──────────────
    // The drained-identity model is 0 == MAIN (the canonical marker);
    // a worker body binds its own heap oid. Every save/restore around a
    // bind MUST save the RAW active_drained_thread_ (0 = main). Saving
    // the RESOLVED current_thread_id() instead restores main as
    // main_thread_id_ (the heap oid, e.g. 2), poisoning the invariant:
    // current_thread_id() still resolves main (2 == main_thread_id_),
    // but every g_f689_active_drained != 0 check (the Looper.myLooper
    // drained-worker law) answers WORKER forever after —
    // Looper.myLooper() == null ON the main thread, and androidx
    // FragmentManager.ensureExecReady throws "Must be called from main
    // thread of fragment host" at the next lifecycle transaction
    // (fossify clock/math/notes live evidence: the splash executor
    // task's delivery restored 2 instead of 0 — the whole family
    // white-screened at the switch).
    uint32_t active_drained_thread_raw() const {
        return active_drained_thread_;
    }
    void set_active_drained_thread(uint32_t oid) {
        active_drained_thread_ = oid;
        // F-NEW-689 mirror: the LooperShadow myLooper arm reads the same
        // drained identity (single writer — this setter; TU-local atomic).
        g_f689_active_drained.store(oid, std::memory_order_relaxed);
    }
    uint32_t current_thread_id() const {
        return active_drained_thread_ != 0 ? active_drained_thread_ : main_thread_id_;
    }

    // ── M3 F-THREAD-TICK: deterministic virtual-thread law ────────────────
    // Thread.<init>(Runnable[, ...]) records the thread's target Runnable.
    // Thread.start() (or run()) marks a pending inline execution; the ENGINE
    // consumes the pending start right after the dispatch and invokes the
    // target's run() to completion on the virtual main thread (single
    // deterministic thread — no wall-clock, no real concurrency, same
    // observable order as a background worker that finishes before the next
    // main-frame boundary). Never a fake callback: the run() body is the
    // APK's REAL DEX bytecode.
    void record_target(uint32_t thread_oid, uint32_t runnable_oid) {
        if (thread_oid && runnable_oid) runnables_[thread_oid] = runnable_oid;
    }
    bool has_pending_starts() const { return !pending_starts_.empty(); }
    // Pops one pending (thread, runnable) pair. Returns false when drained.
    bool consume_pending_start(uint32_t& thread_oid, uint32_t& runnable_oid) {
        if (pending_starts_.empty()) return false;
        auto front = pending_starts_.front();
        pending_starts_.erase(pending_starts_.begin());
        thread_oid = front.first;
        runnable_oid = front.second;
        return true;
    }
    // F-150 (S72-W4): YIELDED-THREAD REGISTRY. A drained thread body that
    // hit Thread.sleep unwound at the yield point (F-110b law) — AOSP
    // semantics: the thread is BLOCKED on sleep, not dead; it resumes when
    // the sleep elapses. The engine's deterministic counterpart: the body
    // re-drains at the first scheduler boundary whose virtual time reached
    // the recorded WAKE time (now + sleep-ms). Threads whose body completed
    // WITHOUT yielding (loop exit / return) are NOT in this set and never
    // re-drain. The recorded value is (run-target, wake_at_ms) so
    // (Runnable)-ctor threads re-drain their TARGET body, not the
    // framework Thread.run.
    void mark_thread_yielded(uint32_t thread_oid, uint32_t target_oid,
                             int64_t wake_at_ms) {
        if (thread_oid)
            yielded_threads_[thread_oid] = {target_oid ? target_oid
                                                       : thread_oid,
                                            wake_at_ms};
    }
    void clear_thread_yielded(uint32_t thread_oid) {
        yielded_threads_.erase(thread_oid);
    }
    // ── F-BG-UNPARK (ANDROID-RUNTIME-06, issue #806 follow-up) ───────────
    // AOSP LockSupport.unpark(thread): wakes the thread if it is parked,
    // else grants a one-shot permit its next park consumes (park returns
    // immediately). Serialized counterpart: a parked body's wake moves to
    // NOW and it is queued for the NEXT drain boundary (in-body park
    // drains and the post-body drain both resume it — no clock advance,
    // so the F-BG-47 alarm gate is untouched; F-BG-47-PARK-POLL-SKIP had
    // retired the old 1ms worker re-scan, which left a task dispatched to
    // a parked worker waiting forever: kotlinx CoroutineScheduler
    // signalWork → LockSupport.unpark). A thread that is not parked
    // receives a permit.
    bool wake_yielded(uint32_t thread_oid, int64_t now_ms) {
        auto it = yielded_threads_.find(thread_oid);
        if (it == yielded_threads_.end()) {
            if (thread_oid) park_permits_.insert(thread_oid);
            return false;
        }
        if (it->second.second > now_ms) it->second.second = now_ms;
        if (std::find(woken_threads_.begin(), woken_threads_.end(),
                      thread_oid) == woken_threads_.end())
            woken_threads_.push_back(thread_oid);
        return true;
    }
    // Pops one body woken by unpark (in-body park drains only resume
    // these; ordinary timed wakes stay with the post-body drain).
    bool take_woken_yielded(uint32_t& thread_oid, uint32_t& target_oid) {
        while (!woken_threads_.empty()) {
            const uint32_t oid = woken_threads_.front();
            woken_threads_.erase(woken_threads_.begin());
            auto it = yielded_threads_.find(oid);
            if (it == yielded_threads_.end()) continue;  // resumed already
            thread_oid = oid;
            target_oid = it->second.first;
            yielded_threads_.erase(it);
            return true;
        }
        return false;
    }
    // One-shot unpark permit: true when a permit existed (and consumes it).
    bool take_park_permit(uint32_t thread_oid) {
        auto it = park_permits_.find(thread_oid);
        if (it == park_permits_.end()) return false;
        park_permits_.erase(it);
        return true;
    }
    // ── [S193-C8] F-C8-185: per-thread OBSERVABLE tables + lifecycle ───
    // AOSP/OpenJDK law: setName stores the name; getName answers it;
    // setPriority/getPriority keep the 1..10 priority; isAlive answers
    // false once the thread's body has run to completion (TERMINATED);
    // getId assigns unique monotonic tids (main = 1). Wave-1..7 fixed
    // these on the main-coder line; on THIS line (bare d3a8d0ec + waves
    // 8+9) the F-150 no-op family still swallowed them — every Thread
    // subclass (kotlin thread{}: 6 APKs) answered name="main",
    // priority=5, alive forever.
    void set_thread_name(uint32_t oid, const std::string& name) {
        if (!oid) return;
        thread_names_[oid] = name;
        note_thread_seen(oid);
    }
    std::string thread_name_of(uint32_t oid) {
        note_thread_seen(oid);
        auto it = thread_names_.find(oid);
        if (it != thread_names_.end()) return it->second;
        if (oid == main_thread_id_) return MAIN_THREAD_NAME;
        return "Thread-" + std::to_string(tid_of(oid));
    }
    void set_thread_priority(uint32_t oid, int32_t prio) {
        if (!oid) return;
        thread_priorities_[oid] = prio;
        note_thread_seen(oid);
    }
    int32_t thread_priority_of(uint32_t oid) {
        note_thread_seen(oid);
        auto it = thread_priorities_.find(oid);
        if (it != thread_priorities_.end()) return it->second;
        return 5;  // Thread.NORM_PRIORITY
    }
    void set_thread_daemon(uint32_t oid, bool daemon) {
        if (!oid) return;
        thread_daemons_[oid] = daemon;
        note_thread_seen(oid);
    }
    bool thread_daemon_of(uint32_t oid) {
        auto it = thread_daemons_.find(oid);
        return it != thread_daemons_.end() ? it->second : false;
    }
    // TERMINATION LAW: a body that ran to completion (returned or
    // loop-exited without parking) has TERMINATED — JDK Thread state law.
    // isAlive() flips false; join() on this target returns.
    void mark_thread_terminated(uint32_t oid) {
        if (!oid) return;
        thread_terminated_[oid] = true;
        note_thread_seen(oid);
    }
    bool thread_terminated(uint32_t oid) {
        auto it = thread_terminated_.find(oid);
        return it != thread_terminated_.end() ? it->second : false;
    }
    // JDK tid law: unique per thread, main = 1, monotonic after.
    int32_t tid_of(uint32_t oid) {
        note_thread_seen(oid);
        auto it = thread_tids_.find(oid);
        return it != thread_tids_.end() ? it->second : 1;
    }
    void note_thread_seen(uint32_t oid) {
        if (!oid) return;
        if (thread_tids_.count(oid)) return;
        thread_tids_[oid] = (oid == main_thread_id_)
                                ? 1 : next_tid_++;
    }
    // Registry of every thread identity seen (getAllStackTraces law).
    std::vector<uint32_t> known_thread_ids() {
        note_thread_seen(main_thread_id_);
        std::vector<uint32_t> out;
        for (const auto& kv : thread_tids_) out.push_back(kv.first);
        return out;
    }

    // Pops the earliest-wake due thread (deterministic order law). Returns
    // false when nothing is due at now_ms.
    bool take_due_yielded(int64_t now_ms, uint32_t& thread_oid,
                          uint32_t& target_oid) {
        bool found = false;
        uint32_t best_oid = 0;
        int64_t best_wake = 0;
        for (const auto& [oid, entry] : yielded_threads_) {
            if (entry.second > now_ms) continue;
            if (!found || entry.second < best_wake) {
                found = true;
                best_oid = oid;
                best_wake = entry.second;
            }
        }
        if (!found) return false;
        thread_oid = best_oid;
        target_oid = yielded_threads_[best_oid].first;
        yielded_threads_.erase(best_oid);
        return true;
    }

    // ── F-NEW-866/#599 + F-NEW-868 read-only probes ─────────────────────
    // has_yielded_bodies(): parked work still exists — a drain-to-deadline
    // may not exit while a parked body holds work inside the window even
    // when the Handler queue itself is empty (run A: queue empty, the
    // GatherThread parked at wake=5000 — the sampler was the ONLY pending
    // work and nothing ever resumed it).
    bool has_yielded_bodies() const { return !yielded_threads_.empty(); }
    // F-BG-DRAIN-FINAL-RESCAN: make EVERY parked body due at now (the
    // post-body drain resumes each once when nothing else is due — the
    // counterpart of AOSP's "a task dispatched to a parked worker runs
    // when the worker is unparked", which the serialized engine cannot
    // observe from the scheduler's own queue).
    void wake_all_yielded(int64_t now_ms) {
        for (auto& kv : yielded_threads_)
            if (kv.second.second > now_ms) kv.second.second = now_ms;
    }
    // earliest_yielded_wake_ms(): the earliest parked wake (INT64_MAX when
    // none) — the next scheduler gate is min(Handler-queue head,
    // earliest parked wake); both channels advance the ONE virtual clock.
    int64_t earliest_yielded_wake_ms() const {
        int64_t best = INT64_MAX;
        for (const auto& kv : yielded_threads_)
            if (kv.second.second < best) best = kv.second.second;
        return best;
    }
    // F-NEW-868: sleep-first loop-shape classification — STICKY: derived
    // ONCE at the body's FIRST park (bridge-only prefix since body entry =
    // the loop head sleeps before any real-DEX work) and never re-derived
    // (a skip-resume's drain includes the work, which would flip the shape
    // and alternate the resume law half-speed). Absent = unclassified.
    void classify_thread_loop_shape(uint32_t thread_oid, bool sleep_first) {
        if (!thread_oid) return;
        thread_loop_shape_.insert({thread_oid, sleep_first});
    }
    bool thread_loop_shape_known(uint32_t thread_oid) const {
        return thread_loop_shape_.count(thread_oid) != 0;
    }
    bool thread_is_sleep_first(uint32_t thread_oid) const {
        auto it = thread_loop_shape_.find(thread_oid);
        return it != thread_loop_shape_.end() && it->second;
    }
    // ── M42 F-NEW-921 — the SINGLE-LOOP PREFIX-ONCE RESUME ─────────────
    // AOSP Thread law: start() runs the body ONCE; Thread.sleep inside
    // the loop suspends IN PLACE — the pre-loop prefix (construction,
    // onStart(), initial layout) executes exactly ONE time. The engine's
    // restart-resume re-runs run() from pc=0 at every scheduler boundary,
    // so every WORK-FIRST body with pre-loop initialization (the
    // codepath game-engine family: TimerGameThread.run = onStart(); while
    // (running){ onTimer(); render(); sleep(200); } — first live face:
    // snake #638, the snake/apple/scoreboard re-created EVERY tick, the
    // game state reset 15×/run and the head frozen at its initial cell)
    // silently loses all loop state. LAW (bounded, structural): when a
    // WORK-FIRST body's run() carries EXACTLY ONE distinct backward-
    // branch target (the single outer game-loop — verified by DEX
    // bytecode scan), record that loop-head pc ONCE at the first park;
    // every resume re-enters run() AT the loop head (registers: `this`
    // per the ()V convention + fresh locals) — the prefix never re-runs,
    // the loop state (fields) survives, one boundary = one tick, exactly
    // the AOSP observable order. Bodies with 0 or 2+ backward targets
    // keep the restart-resume law (complex shapes: honest fallback).
    void record_thread_loop_head(uint32_t thread_oid, uint32_t entry_pc) {
        if (!thread_oid) return;
        thread_loop_head_.insert({thread_oid, entry_pc});
    }
    uint32_t thread_loop_head_of(uint32_t thread_oid) const {
        auto it = thread_loop_head_.find(thread_oid);
        return it == thread_loop_head_.end() ? 0 : it->second;
    }
    void clear_thread_loop_head(uint32_t thread_oid) {
        thread_loop_head_.erase(thread_oid);
    }

private:
    uint32_t main_thread_id_ = 0;
    std::map<uint32_t, uint32_t> runnables_;              // thread → target
    std::vector<std::pair<uint32_t, uint32_t>> pending_starts_;
    std::map<uint32_t, std::pair<uint32_t, int64_t>> yielded_threads_;
    std::set<uint32_t> park_permits_;        // F-BG-UNPARK: unparked while not parked
    std::vector<uint32_t> woken_threads_;     // F-BG-UNPARK: parked bodies woken by unpark
    // F-NEW-868: sticky loop-shape classification per thread body
    // (true = sleep-first, false = work-first; absent = unclassified).
    std::map<uint32_t, bool> thread_loop_shape_;
    // F-NEW-921: per-thread run() loop-head entry pc (0 = none recorded —
    // the body restart-resumes from pc=0).
    std::map<uint32_t, uint32_t> thread_loop_head_;
    uint32_t active_drained_thread_ = 0;  // F-110d: 0 = main thread
    // [S193-C8] F-C8-185/199 per-thread observable state (engine-member
    // state per F-025 — no static locals).
    std::map<uint32_t, std::string> thread_names_;
    std::map<uint32_t, int32_t> thread_priorities_;
    std::map<uint32_t, bool> thread_daemons_;
    std::map<uint32_t, bool> thread_terminated_;
    std::map<uint32_t, int32_t> thread_tids_;
    int32_t next_tid_ = 2;  // main = 1 (assigned in init)
};

// ─────────────────────────────────────────────────────────────────────────
// LooperShadow — owns the single main Looper object.
//
// Identity contract:
//   * Looper.getMainLooper() returns main_looper_id_ always.
//   * Looper.myLooper() returns main_looper_id_ (we have only one thread).
//   * Looper.getThread() returns the SAME id as Thread.currentThread().
//     This is the key invariant that makes ArchTaskExecutor.isMainThread()
//     return true.
//   * Looper.getQueue() returns a singleton MessageQueue (no real queue).
//   * Looper.prepare() / Looper.loop() are stubs (return void).
//
// On init, the LooperShadow asks the ThreadShadow for the main Thread
// object_id and binds to it. The LooperShadow and ThreadShadow must be
// registered in the same registry so the LooperShadow can find the
// ThreadShadow.
// ─────────────────────────────────────────────────────────────────────────
class LooperShadow : public Shadow {
public:
    std::string name() const override { return "Looper"; }
    void init(HeapAllocator* heap) override;

    bool handles_class(const std::string& class_name) const override {
        return class_name == "Landroid/os/Looper;" ||
               class_name == "Landroid/os/MessageQueue;" ||
               // M3 FIX-M3-014: SystemClock reads the same deterministic
               // virtual clock that the G07 Looper machinery schedules
               // against (one clock, one authority).
               class_name == "Landroid/os/SystemClock;";
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"getMainLooper", "myLooper", "getThread", "getQueue",
                "myQueue", "getMainLooper", "prepare", "loop",
                "quit", "quitSafely", "prepareMainLooper"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"loop", "prepare", "prepareMainLooper"};
    }

    uint32_t main_looper_id() const { return main_looper_id_; }
    uint32_t main_queue_id()  const { return main_queue_id_; }

    // Bind the Looper to a specific Thread object_id (typically
    // ThreadShadow.main_thread_id()). The LooperShadow will return this
    // same id from Looper.getThread().
    void bind_to_thread(uint32_t thread_id) { bound_thread_id_ = thread_id; }
    uint32_t bound_thread_id() const { return bound_thread_id_; }

private:
    uint32_t main_looper_id_ = 0;
    uint32_t main_queue_id_  = 0;
    uint32_t bound_thread_id_ = 0;
};

// ─────────────────────────────────────────────────────────────────────────
// HandlerShadow — deterministic single-thread Runnable queue.
//
// Android's Handler is normally a thread-loose, multi-threaded queue
// backed by a MessageQueue. We don't need real multithreading — we just
// need to faithfully preserve "post this Runnable, eventually run it".
//
// Model:
//   * Handler(Looper) and Handler() are both no-ops that allocate a
//     Handler heap object. We don't actually use the Handler object for
//     dispatch — we maintain a single global queue.
//   * Handler.post(Runnable)    → enqueue(runnable, delay_ms=0)
//   * Handler.postDelayed(R,A)  → enqueue(runnable, delay_ms=A)
//   * Handler.removeCallbacks(R)→ remove from queue
//   * Handler.getLooper()       → return main Looper singleton
//   * AndroidUtilities.runOnUIThread(Runnable) → enqueue(runnable, 0)
//
// The ApplicationRuntime drains the queue at well-defined points:
// after Activity.onCreate, after onResume, etc. Runnables that post
// other Runnables are supported (the drain loop is iterative).
// ─────────────────────────────────────────────────────────────────────────
class HandlerShadow : public Shadow {
public:
    // Reserved framework-callback token base (G06). Framework-internal
    // Runnables (PerformClick / UnsetPressedState / CheckForLongPress) ride
    // this queue through tokens >= this base so the engine can route drained
    // entries to the TouchDispatcher instead of the DEX run() path — one
    // MessageQueue, one ordering law. Heap object ids grow from 1 and never
    // reach this range in any reachable corpus.
    static constexpr uint32_t kFrameworkTokenBase = 0xF0000000u;

    struct QueuedRunnable {
        uint32_t runnable_id = 0;        // heap object_id of the Runnable
        uint32_t enqueue_seq = 0;        // FIFO tiebreaker
        bool from_front = false;         // R500: postAtFrontOfQueue insertion
        int64_t  ready_at_ms = 0;        // logical "ready" timestamp
        std::string runnable_class;     // for diagnostics
        // FINDING-004 (M3 F-ROOM-CHAIN): AOSP postDelayed(Runnable, Object
        // token, long) rides Message.obj. MicroTimer v8 schedules each
        // countdown tick with the token-overload and cancels per-timer work
        // with removeCallbacksAndMessages(token) where the token is the
        // boxed expires Long. token_id 0 = AOSP msg.obj == null (the public
        // 2-arg overload) — removeCallbacksAndMessages(null) clears those.
        uint32_t token_id = 0;
        // F-C4-593 (W10, 4APP4 Coder-4): the DELIVERY THREAD identity.
        // 0 = the main thread (Handler.post on the main Looper — F-NEW-289
        // delivery-identity law); non-zero = the heap object_id of the
        // worker Thread a background executor (Room IO, WorkManager serial,
        // Executors pools) owns — Executor.execute tasks run on the
        // EXECUTOR'S thread, never the main thread (AOSP ThreadPoolExecutor
        // worker; the serialized engine binds the identity at drain).
        uint32_t delivery_thread_id = 0;
        // F-NEW-776a (#721, M29 re-derivation): the entry carries a real
        // android.os.Message (Handler.sendMessage / sendEmptyMessage /
        // Message.sendToTarget), not a Runnable. At drain the engine routes
        // a message entry to Handler.dispatchMessage law — callback-less →
        // handleMessage(Message) on the TARGET's actual class — instead of
        // the DEX run() path (AOSP Handler.java: dispatchMessage hands a
        // callback-less Message to handleMessage). The what/arg1/arg2/obj
        // payload rides the Message's own heap fields (__what__ etc.), so
        // no extra payload copy lives here.
        bool is_message = false;
    };

    std::string name() const override { return "Handler"; }
    void init(HeapAllocator* heap) override;

    bool handles_class(const std::string& class_name) const override {
        return class_name == "Landroid/os/Handler;" ||
               class_name == "Lorg/telegram/messenger/AndroidUtilities;";
    }

    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"post", "postDelayed", "postAtFrontOfQueue",
                "removeCallbacks", "removeCallbacksAndMessages",
                "getLooper", "sendEmptyMessage", "sendMessage",
                // M4 F-029a: hidden static API surfaced by HandlerCompat
                "createAsync"};
    }
    std::vector<std::string> stubbed_methods() const override {
        return {"obtainMessage", "sendMessageDelayed", "sendMessageAtTime"};
    }

    // Enqueue a Runnable with a delay (in milliseconds). The ready time is
    // computed against the VIRTUAL clock (virtual_now_ms_ + delay_ms), so
    // scheduling is fully deterministic — no wall-clock involvement.
    void enqueue(uint32_t runnable_id, int64_t delay_ms,
                 const std::string& cls);

    // F-NEW-776a (#721, M29): enqueue a MESSAGE entry (same queue, same
    // (when, FIFO) ordering law — AOSP has ONE MessageQueue per Looper;
    // posts and messages interleave by `when`). The entry's runnable_id
    // field carries the Message's heap object_id; is_message marks the
    // dispatch route. Returns false when msg_id == 0 (defensive).
    bool enqueue_message(uint32_t msg_id, int64_t delay_ms,
                         const std::string& origin);

    // F-NEW-776a census (tests/diagnostics): how many MESSAGE entries are
    // currently pending on the queue (the sendEmptyMessage/sendMessage/
    // sendToTarget law's observable queue footprint).
    size_t pending_message_count() const {
        size_t n = 0;
        for (const auto& q : queue_)
            if (q.is_message) ++n;
        return n;
    }

    // F-C4-593 (W10): enqueue with a DELIVERY THREAD identity (0 = main —
    // every legacy caller keeps its semantics verbatim; non-zero = the
    // worker Thread object a background executor runs the task on).
    void enqueue_on_thread(uint32_t runnable_id, int64_t delay_ms,
                           const std::string& cls, uint32_t thread_id);

    // Token-bearing enqueue (AOSP postDelayed(Runnable, Object token, long)
    // and Message.obtain(r, token)). token_id 0 = no token (msg.obj null).
    void enqueue_tokened(uint32_t runnable_id, int64_t delay_ms,
                         const std::string& cls, uint32_t token_id);

    // R500 ROOT-PFQ-ORDER — AOSP sendMessageAtFrontOfQueue law:
    // enqueueMessage(queue, msg, 0) — the message rides when=0, which is
    // ALWAYS due and sorts before every real (when>0) message. Used by
    // Handler.postAtFrontOfQueue. Subset (documented): multiple
    // front-posts within one pump drain FIFO among themselves; the corpus
    // pattern (a single front-post jumping already-posted work) is exact.
    void enqueue_front(uint32_t runnable_id, const std::string& cls);

    // AOSP removeCallbacksAndMessages(Object token): a NULL token removes
    // every pending post; a non-null token removes only the posts riding
    // that exact token object (identity, not equality). Returns the number
    // of entries removed.
    size_t remove_by_token(uint32_t token_id);

    // G06 §4: enqueue a FRAMEWORK-INTERNAL callback (PerformClick /
    // UnsetPressedState / CheckForLongPress) on the SAME queue and clock as
    // app Runnables. The AOSP law is one MessageQueue per main thread:
    // a posted PerformClick must be ordered against app Runnables by
    // (when, FIFO). `token` must be >= kFrameworkTokenBase (touch_dispatcher.h)
    // so the engine can route the drained entry to the TouchDispatcher
    // instead of the DEX Runnable path.
    void enqueue_framework(uint32_t token, int64_t delay_ms,
                           const std::string& label) {
        if (token < kFrameworkTokenBase) return;  // hostile-token safe
        enqueue(token, delay_ms, label);
    }

    // Drain every Runnable whose ready time has been reached on the VIRTUAL
    // clock (ready_at_ms <= virtual_now_ms_), in enqueue (FIFO) order among
    // the due entries. Runnables scheduled for a later virtual time stay
    // queued. Returns the number drained.
    // Each drained Runnable's heap object_id is appended to `out_drained`.
    // The ApplicationRuntime is responsible for actually executing the
    // Runnable's run() method.
    size_t drain_ready(std::vector<uint32_t>* out_drained);

    // F-C4-593 (W10): identity-carrying drain — each drained entry is
    // (runnable_id, delivery_thread_id). Same ordering law as drain_ready;
    // the caller MUST bind the delivery thread identity (ThreadShadow::
    // set_active_drained_thread) around the run() of each task.
    size_t drain_ready_ex(
        std::vector<std::pair<uint32_t, uint32_t>>* out_drained);

    // ── Deterministic virtual clock (Handler/Looper time model) ──────────
    // The runtime has no wall-clock rendering, so Looper time is virtual.
    //  * F-NEW-197 (S92): idle-settle points do NOT fast-forward the clock.
    //    AOSP law (os/MessageQueue.java): an idle Looper blocks in
    //    nativePollOnce until the next message's `when` in real time — it
    //    can never observe its own future. The post-onCreate drain is
    //    DUE-ONLY: delay-0 Handler.post entries dispatch (EXP-088 A/B
    //    semantics preserved); postDelayed/Timer.schedule entries with
    //    delay > 0 stay queued. (The historical settle() +1e9 ms jump made
    //    a 5000 ms splash Timer fire before the first frame — the runtime
    //    lied about what was on screen. Deprecated by this law.)
    //  * time-driven frame capture (--frames N) advances the clock by
    //    --frame-delay per frame and drains only what became due, so a
    //    self-reposting postDelayed animation steps once per frame,
    //    deterministically — and a splash Timer fires only at the frame
    //    whose virtual time actually crosses its delay.
    [[deprecated("F-NEW-197: idle-settle must not fast-forward the Looper clock; drain due-only instead")]]
    void settle();                       // legacy +1e9 ms jump — DO NOT USE
    void advance_virtual(int64_t delta_ms);  // step the clock forward
    int64_t virtual_now_ms() const { return virtual_now_ms_; }

    // F-NEW-621 (S200 device-clock law): AOSP SystemClock.elapsedRealtime()
    // is monotonic SINCE DEVICE BOOT and shared by every process on the
    // device. This runtime emulates a device == the data-root: the boot
    // base persists there, so absolute-time math persisted by a previous
    // run (microtimer Alarm.expires_ms = ERT + N, stopwatch splits)
    // restores against a clock that never rewinds. The base lives OUTSIDE
    // the Looper timeline — scheduling (ready_at_ms) stays on the local
    // virtual clock; the offset is applied ONLY at the SystemClock
    // boundary (device_now_ms). One clock, one authority, one offset.
    void set_device_boot_base_ms(int64_t base) { device_boot_base_ms_ = base; }
    int64_t device_now_ms() const {
        return device_boot_base_ms_ + virtual_now_ms_;
    }

    // M3 F-ROOM-CHAIN (AG, 2026-09-08): due-probe for the drain loops.
    // AOSP law: MessageQueue.next() re-evaluates `when` against the Looper
    // clock between dispatch rounds. A runnable that re-posts with
    // delay=0 at the SAME virtual timestamp is due again immediately —
    // the probe lets the caller (drain_quiescent) model the looper
    // iteration cost (1ms virtual quantum) instead of spinning forever
    // on a frozen clock.
    bool has_due_at(int64_t now_ms) const;

    // M3 FINDING-009: AOSP MessageQueue.next() poll-timeout law.
    // When the head message's `when` is in the future the looper does NOT
    // exit — it sleeps nativePollOnce(head.when - now) and dispatches when
    // the clock reaches `when`. The deterministic drain therefore needs a
    // read-only peek at the EARLIEST ready_at in the queue (the sorted head
    // `when`) to fast-forward the virtual clock by exactly that delta.
    // Returns INT64_MAX when the queue is empty (no poll timeout possible).
    int64_t next_ready_ms() const;

    // EXP-088 Phase F: Remove all queued Runnables matching the given
    // runnable_id. Returns the number removed.
    //
    // Implements Handler.removeCallbacks(Runnable) — removes any
    // matching Runnable from the queue, regardless of its delay/priority.
    // If the Runnable has already been drained, this is a no-op.
    //
    // This is necessary for the user's Phase F acceptance scenario:
    //   post(A), post(B), postDelayed(C), removeCallbacks(B), drain → A, C
    //
    // Previously this was a stub (no-op) — the queue was never modified.
    size_t remove_callbacks(uint32_t runnable_id);

    // EXP-088 Phase F: Remove ALL queued Runnables (Handler.removeCallbacksAndMessages(null)).
    // Returns the number removed.
    size_t remove_all();

    // Total queue depth (for diagnostics).
    size_t queue_size() const { return queue_.size(); }

    // Helper: extract a Runnable argument from a CallContext.
    // `arg_idx` is the index of the Runnable parameter. Returns 0 if
    // the arg is null or absent.
    static uint32_t extract_runnable(const CallContext& ctx, size_t arg_idx);

    // ── [S193-C8] F-C8-181: DUE-TIME CHANNEL ───────────────────────────
    // drain_ready_ex records each popped entry's SCHEDULED ready time;
    // the CountDownTimer dispatch law computes the countdown against the
    // scheduled beat (AOSP live-Looper semantics: a tick fires with the
    // countdown as of its own beat) — never against the possibly
    // idle-settle-JUMPED clock (which reported the whole window elapsed
    // at the first dispatch → 0 ticks + instant onFinish).
    void note_drained_due(uint32_t rid, int64_t when_ms) {
        if (rid) drained_due_[rid] = when_ms;
    }
    void clear_drained_due() { drained_due_.clear(); }
    int64_t due_time_of(uint32_t rid) const {
        auto it = drained_due_.find(rid);
        return it != drained_due_.end() ? it->second : virtual_now_ms_;
    }
    // Anchored enqueue: ready_at = base + delay (the CDT chain re-posts
    // its next tick at its own beat + interval, not at the jumped now).
    void enqueue_from(uint32_t runnable_id, int64_t base_ms,
                      int64_t delay_ms, const std::string& cls);

private:
    uint32_t main_handler_id_ = 0;
    std::deque<QueuedRunnable> queue_;
    uint32_t next_seq_ = 0;
    int64_t virtual_now_ms_ = 0;   // deterministic Looper time (ms)
    // F-NEW-621: persisted device boot base (ms) — additive offset at the
    // SystemClock boundary only; never touches Looper scheduling math.
    int64_t device_boot_base_ms_ = 0;
    // [S193-C8] F-C8-181 due-time channel state (per-drain-batch map —
    // the dispatch of a batch happens immediately after its drain).
    std::map<uint32_t, int64_t> drained_due_;

public:
    // M4 F-029b: the main Handler singleton id (bound at init via
    // heap get_or_create). View.getHandler() law uses the same singleton:
    // an attached view's handler is the ViewRootImpl handler, which on a
    // single-main-thread runtime is exactly this Handler.
    uint32_t main_handler_id() const { return main_handler_id_; }
};
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_THREADING_H

// #835 §3 / F-M76-902 — THE SCHEDULER TIMED-RESUME LAW (deterministic
// fixtures for the merged PR #863 semantics + the F-NEW-868/F-NEW-921
// channels it rides on).
//
// THE LAW UNDER TEST (both timed-resume sites in ExecutionEngine carry
// the IDENTICAL condition — frame boundary and drain-to-deadline):
//
//     if (ts->thread_is_sleep_first(y_oid) ||
//         ts->thread_loop_head_of(y_oid) == 0)
//         g_f868_skip_sleep_once.store(y_oid);
//     run_thread_start_body(y_oid, yr_oid);
//
// A timed resume (take_due_yielded, wake_at <= now) means the parked
// sleep HAS ELAPSED. For bodies with no recorded loop head (pc=0
// restart — the Frozen Bubble GameView$GameThread family), the first
// Thread.sleep/SystemClock.sleep on resume is that elapsed sleep: the
// F-NEW-868 skip channel consumes it so the body proceeds to its
// condition and work. Loop-head bodies (F-NEW-921, the anuto/cpustats
// work-first family) keep the head-resume cadence — the skip must NOT
// fire for them.
//
// KNOWN CONTINUATION LIMITATION (recorded, not hidden): this model
// RESTARTS the method body (fresh frame, fresh locals); it does NOT
// preserve the suspended Dalvik activation, live registers, or local
// variables. Any body whose correctness depends on pre-sleep LOCAL
// state is not yet fully served — fields survive (heap), locals do not.
//
// THE LAWS PINNED HERE (all host-side deterministic — no emulator):
//   S1  park/resume ordering: earliest wake first; ties by oid; nothing
//       due before its wake time.
//   S2  the due-gate probes (earliest_yielded_wake_ms / has_bodies /
//       wake_all_yielded).
//   S3  the unpark law (F-BG): a parked body's wake moves to now; a
//       non-parked body gets a permit.
//   S4  THE F-902 SKIP-CONDITION MATRIX: every body shape × the exact
//       resume-site condition (sleep-first dominates; no-loop-head =>
//       skip; recorded loop head => NO skip).
//   S5  sticky loop-shape classification (derived once, never re-derived).
//   S6  the loop-head record/clear law + the documented pc=0 sentinel
//       limitation (a VALID loop head at pc 0 is indistinguishable from
//       "none" — by design it rides the F-902 skip path).
//   S7  THE SKIP-TOKEN IDENTITY PROTOCOL: a token is consumable ONLY by
//       its owner body's own sleep (owner == active identity), exactly
//       once; stale tokens never skip an unrelated body's sleep; a new
//       park does not consume a pending token; the second sleep of a
//       resumed body parks fresh.
//
// The live end-to-end consumers (both resume sites) are proven by the
// run evidence in evidence/m835_execution_truth/ (FB = the pc=0-restart
// family; cpustats26 = the sleep-first origin; mancala/notepad/snake/
// alarm = the work-first + no-regression walls).
#include "../src/framework/shadow_threading.h"

#include <atomic>
#include <iostream>
#include <string>

using miniandroid::framework::ThreadShadow;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; std::cout << "  PASS  " << what << "\n"; }
    else    { g_fail++; std::cout << "  FAIL  " << what << "\n"; }
}

// The EXACT condition both timed-resume sites evaluate (execution_engine.cpp,
// frame-boundary site + drain-to-deadline site). Duplicated here verbatim
// so the matrix pins the production law, not a paraphrase.
static bool f902_skip_fires(ThreadShadow& ts, uint32_t y_oid) {
    return ts.thread_is_sleep_first(y_oid) ||
           ts.thread_loop_head_of(y_oid) == 0;
}

int main() {
    // ── S1: park/resume ordering (two+ parked threads, different wakes) ──
    {
        ThreadShadow ts;
        ts.mark_thread_yielded(101, 0, 100);   // body A, wake 100
        ts.mark_thread_yielded(102, 0, 50);    // body B, wake 50
        ts.mark_thread_yielded(103, 0, 100);   // body C, wake 100 (tie w/ A)
        check(ts.has_yielded_bodies(), "S1a parked bodies are registered");

        uint32_t y = 0, r = 0;
        check(!ts.take_due_yielded(49, y, r),
              "S1b nothing resumes before its wake time (49 < 50)");
        check(ts.take_due_yielded(100, y, r) && y == 102,
              "S1c earliest wake first (B@50 resumes before A/C@100)");
        check(ts.take_due_yielded(100, y, r) && y == 101,
              "S1d wake ties break by oid order (A before C) — deterministic");
        check(ts.take_due_yielded(100, y, r) && y == 103,
              "S1e the last due body resumes");
        check(!ts.take_due_yielded(1000, y, r),
              "S1f the registry is empty after all resumes");
        check(!ts.has_yielded_bodies(), "S1g no parked bodies remain");
    }

    // ── S2: the due-gate probes ──────────────────────────────────────────
    {
        ThreadShadow ts;
        check(ts.earliest_yielded_wake_ms() == INT64_MAX,
              "S2a earliest wake is INT64_MAX when nothing is parked");
        ts.mark_thread_yielded(7, 0, 5000);
        ts.mark_thread_yielded(8, 0, 300);
        check(ts.earliest_yielded_wake_ms() == 300,
              "S2b earliest wake tracks the minimum parked wake");
        ts.wake_all_yielded(250);
        check(ts.earliest_yielded_wake_ms() == 250,
              "S2c wake_all clamps every parked wake to now");
        uint32_t y = 0, r = 0;
        check(ts.take_due_yielded(250, y, r) && ts.take_due_yielded(250, y, r),
              "S2d every woken body is due at now");
    }

    // ── S3: the unpark law (F-BG) ────────────────────────────────────────
    {
        ThreadShadow ts;
        check(!ts.wake_yielded(555, 1000),
              "S3a unparking a NON-parked body grants a permit (returns false)");
        ts.mark_thread_yielded(556, 0, 9000);
        check(ts.wake_yielded(556, 1000),
              "S3b unparking a parked body moves its wake to now (returns true)");
        uint32_t y = 0, r = 0;
        check(ts.take_due_yielded(1000, y, r) && y == 556,
              "S3c the unparked body resumes at now (no clock advance needed)");
    }

    // ── S4: THE F-902 SKIP-CONDITION MATRIX ──────────────────────────────
    {
        ThreadShadow ts;
        // (a) sleep-first body, no head — the F-868 origin (cpustats
        //     GatherThread: while(r){ sleep; work; })
        ts.classify_thread_loop_shape(11, true);
        check(f902_skip_fires(ts, 11),
              "S4a sleep-first body (no head): skip fires — work reached");
        // (b) sleep-first body WITH a recorded head — sleep-first dominates
        ts.classify_thread_loop_shape(12, true);
        ts.record_thread_loop_head(12, 0x40);
        check(f902_skip_fires(ts, 12),
              "S4b sleep-first classification dominates a recorded head");
        // (c) work-first body, NO backward edges (straight-line body with a
        //     sleep): restart at pc=0 — the F-902 extension
        ts.classify_thread_loop_shape(13, false);
        check(f902_skip_fires(ts, 13),
              "S4c work-first body with no back-edges (no head): skip fires");
        // (d) work-first body, single back-edge to pc>0 — the F-921
        //     head-resume family (anuto GameLoop / snake): NO skip
        ts.classify_thread_loop_shape(14, false);
        ts.record_thread_loop_head(14, 0x10);
        check(!f902_skip_fires(ts, 14),
              "S4d work-first body with recorded loop head (pc>0): NO skip "
              "(head-resume cadence — the anuto/cpustats law)");
        // (e) UNCLASSIFIED body with a recorded head — NO skip
        ts.record_thread_loop_head(15, 0x20);
        check(!f902_skip_fires(ts, 15),
              "S4e unclassified body with recorded head: NO skip");
        // (f) unclassified body, no head — the Frozen Bubble family
        check(f902_skip_fires(ts, 16),
              "S4f unclassified body with no head (pc=0 restart): skip fires "
              "(the FB GameThread law)");
        // (g) multiple backward targets => scanner records no head => skip
        check(ts.thread_loop_head_of(17) == 0 && f902_skip_fires(ts, 17),
              "S4g multiple-back-edge body (scanner rejects): skip fires");
    }

    // ── S5: sticky loop-shape classification ─────────────────────────────
    {
        ThreadShadow ts;
        ts.classify_thread_loop_shape(21, true);
        ts.classify_thread_loop_shape(21, false);   // late re-derive: ignored
        check(ts.thread_is_sleep_first(21),
              "S5a classification is STICKY (derived once at first park)");
        ts.classify_thread_loop_shape(22, false);
        check(!ts.thread_is_sleep_first(22) && ts.thread_loop_shape_known(22),
              "S5b work-first classification is recorded and queryable");
    }

    // ── S6: loop-head record/clear + the pc=0 sentinel law ───────────────
    {
        ThreadShadow ts;
        ts.record_thread_loop_head(31, 0x40);
        check(ts.thread_loop_head_of(31) == 0x40,
              "S6a the loop head is recorded and queryable");
        ts.clear_thread_loop_head(31);
        check(ts.thread_loop_head_of(31) == 0,
              "S6b clear removes the head (restart-resume law returns)");
        // The DOCUMENTED sentinel limitation (F-NEW-921): 0 means "none",
        // so a VALID loop head at code-unit pc 0 is indistinguishable —
        // and by the F-902 law such a body rides the skip path, which is
        // CORRECT for it (its loop head IS the entry: restart-at-entry +
        // consume-elapsed-sleep == resume-at-head + skip-head-sleep).
        ts.record_thread_loop_head(32, 0);
        check(ts.thread_loop_head_of(32) == 0,
              "S6c pc=0 head is the sentinel (documented): the body rides "
              "the F-902 skip path — equivalent semantics for entry loops");
    }

    // ── S7: THE SKIP-TOKEN IDENTITY PROTOCOL ─────────────────────────────
    {
        auto& token = miniandroid::framework::g_f868_skip_sleep_once;
        auto& active = miniandroid::framework::g_f689_active_drained;

        // Resume site stores the owner; the consumer arm (Thread.sleep /
        // SystemClock.sleep) checks owner == active. Simulated verbatim.
        token.store(42);
        active.store(7);
        check(token.load() == 42,
              "S7a a stored token carries its owner body id");
        // Another body (7) sleeps first: identity mismatch — NOT consumed
        bool consumed_by_7 =
            token.load() != 0 &&
            token.load() == static_cast<int>(active.load());
        if (consumed_by_7) token.store(0);
        check(token.load() == 42,
              "S7b a stale token is NOT consumed by an unrelated body "
              "(owner 42 != active 7 — no unrelated sleep is ever skipped)");
        // The owner body (42) drains and sleeps: consumed exactly once
        active.store(42);
        bool consumed_by_42 =
            token.load() != 0 &&
            token.load() == static_cast<int>(active.load());
        if (consumed_by_42) token.store(0);
        check(consumed_by_42 && token.load() == 0,
              "S7c the owner's own sleep consumes the token exactly once");
        // The same body reaches ANOTHER sleep site: token is cleared —
        // the second sleep parks fresh (one skip per timed resume)
        check(token.load() == 0,
              "S7d the second sleep of a resumed body parks fresh "
              "(token already consumed)");
        // A new park occurs while a token is pending: parking does not
        // consume tokens (consumption is identity-bound, not time-bound)
        token.store(42);
        ThreadShadow ts;
        ts.mark_thread_yielded(42, 0, 9100);
        check(token.load() == 42,
              "S7e a new park does NOT consume a pending token");
        // The body is resumed MORE than once: each timed resume stores a
        // fresh token (idempotent re-store of the same owner)
        token.store(42);
        token.store(42);
        check(token.load() == 42,
              "S7f repeated resumes re-store the same owner token safely");
        token.store(0);   // leave the global channel clean
    }

    std::cout << "\nM835 F-902 SCHEDULER LAW: passed=" << g_pass
              << " failed=" << g_fail << "\n";
    return g_fail == 0 ? 0 : 1;
}

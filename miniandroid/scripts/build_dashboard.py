#!/usr/bin/env python3
"""build_dashboard.py — S16 Gate 3 (§3.5): workflow performance tracking.

Appends measured build workflows to a JSONL ledger (one line per
measurement) and prints the per-workflow trend table (absolute time AND
percentage change across sessions — TU count is reported but never used
as the sole performance metric, per the standing law).

Ledger: evidence/runtime_waves/s16/build_perf_ledger.jsonl (gitignored;
promote deliberately). Fields: workflow, session, graph, tus, wall_s,
peak_rss_kb, n_reps, method, note.
"""
import argparse
import json
import os
import statistics

MA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LEDGER = os.path.join(MA, "evidence", "s16", "build_perf_ledger.jsonl")

SEED = [
    # session, workflow, graph, tus, wall_s(median), peak_kb(median), reps, method
    ("S15", "clean_build", "698546ee", 97, 410.6, 1469476, 3, "make clean; make -j2 all; isolated RUSAGE per invocation"),
    ("S15", "clean_build", "35deb279", 97, 397.9, 1489324, 3, "same"),
    ("S15", "noop_build", "698546ee", 0, 1.04, 34652, 3, "make -j2 all after up-to-date state"),
    ("S15", "noop_build", "35deb279", 0, 1.04, 34408, 3, "same"),
    ("S15", "shared_header_edit(android_shadows.h)", "698546ee", 29, 284.4, 1468672, 3, "touch + make -j2; objects from -o lines"),
    ("S15", "shared_header_edit(android_shadows.h)", "35deb279", 2, 19.8, 666700, 3, "same"),
    ("S15", "json.hpp_touch", "698546ee", 89, 389.4, None, 1, "touch + make -j2"),
    ("S15", "json.hpp_touch", "35deb279", 43, 337.3, None, 1, "same"),
    ("S15", "flag_change(O2->O1)", "35deb279", 89, 270.3, None, 1, "Makefile edit + make -j2 (G3 stamp invalidation)"),
    ("S15", "libs_only_change", "35deb279", 0, 1.34, None, 1, "LIBS += -lrt; 0 compiles + 1 relink"),
    ("S16", "noop_build", "s16@00b44c8e", 0, 1.09, None, 1, "make -j2 all"),
    ("S16", "shared_header_edit(android_shadows.h)", "s16@71ade772", 2, None, None, 1, "touch + make -j2 (2 objects: android_shadows+shadow_registry — reproduced)"),
    ("S16", "header_edit(res_config.h)", "s16@pre-767(71ade772)", 35, None, None, 1, "touch + make -j2"),
    ("S16", "header_edit(res_config.h)", "s16@00b44c8e", 22, None, None, 1, "touch + make -j2 (after #767)"),
    ("S16", "header_edit(arsc_parser.h)", "s16@pre-767(71ade772)", 33, None, None, 1, "touch + make -j2"),
    ("S16", "header_edit(arsc_parser.h)", "s16@00b44c8e", 19, None, None, 1, "touch + make -j2 (after #767)"),
    ("S16", "header_edit(res_id.h)", "s16@pre-767(71ade772)", 34, None, None, 1, "touch + make -j2"),
    ("S16", "header_edit(res_id.h)", "s16@00b44c8e", 23, None, None, 1, "touch + make -j2 (after #767)"),
    ("S16", "header_edit(res_value.h)", "s16@00b44c8e", 33, None, None, 1, "touch + make -j2 (NEW header after #767)"),
]


def seed():
    os.makedirs(os.path.dirname(LEDGER), exist_ok=True)
    if os.path.exists(LEDGER):
        print("ledger exists — seeding skipped (never overwrite)")
        return
    with open(LEDGER, "a") as f:
        for row in SEED:
            s, w, g, tus, wall, peak, reps, method = row
            f.write(json.dumps({"session": s, "workflow": w, "graph": g,
                                "tus": tus, "wall_s_median": wall,
                                "peak_rss_kb_median": peak, "n_reps": reps,
                                "method": method}) + "\n")
    print(f"seeded {len(SEED)} rows -> {LEDGER}")


def show():
    if not os.path.exists(LEDGER):
        print("no ledger; run --seed first")
        return
    rows = [json.loads(l) for l in open(LEDGER)]
    by_wf = {}
    for r in rows:
        by_wf.setdefault(r["workflow"], []).append(r)
    print(f"{'workflow':44s} {'session:graph':26s} {'TUs':>4s} {'wall_s':>8s} {'peak_MB':>8s}")
    print("-" * 96)
    for wf in sorted(by_wf):
        entries = by_wf[wf]
        # trend: first vs last entry with wall data
        with_wall = [e for e in entries if e.get("wall_s_median")]
        for e in entries:
            wall = f"{e['wall_s_median']:.1f}" if e.get("wall_s_median") else "—"
            peak = (f"{e['peak_rss_kb_median']/1024:.2f}" if e.get("peak_rss_kb_median") else "—")
            print(f"{wf:44s} {e['session']+':'+e['graph'][:14]:26s} "
                  f"{e.get('tus', 0):>4} {wall:>8s} {peak:>8s}")
        if len(with_wall) >= 2:
            a, b = with_wall[0]["wall_s_median"], with_wall[-1]["wall_s_median"]
            print(f"  -> Δ wall ({with_wall[0]['session']} → {with_wall[-1]['session']}): "
                  f"{b - a:+.1f} s ({(b - a) / a * 100:+.1f}%)")


def add(workflow, graph, tus, wall_s, peak_kb=None, reps=1, method="", session="S16"):
    os.makedirs(os.path.dirname(LEDGER), exist_ok=True)
    with open(LEDGER, "a") as f:
        f.write(json.dumps({"session": session, "workflow": workflow, "graph": graph,
                            "tus": tus, "wall_s_median": wall_s,
                            "peak_rss_kb_median": peak_kb, "n_reps": reps,
                            "method": method}) + "\n")
    print("appended")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", action="store_true")
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--add", nargs=8,
                    metavar=("workflow", "graph", "tus", "wall_s", "peak_kb", "reps", "method", "session"))
    a = ap.parse_args()
    if a.seed:
        seed()
    if a.add:
        w, g, t, ws, pk, rp, me, se = a.add
        add(w, g, int(t), float(ws), float(pk) if pk != "-" else None,
            int(rp), me, se)
    if a.show or not (a.seed or a.add):
        show()

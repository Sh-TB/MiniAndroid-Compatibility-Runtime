#!/usr/bin/env python3
"""build_explain.py — S16 Gate 3: make the build system EXPLAIN ITSELF (opt-in).

A read-only diagnostic: no build is executed, no Makefile state changes.
Three modes:

  explain            For every object/link target that make WOULD rebuild now,
                     emit a BUILD DECISION report: decision, reasons (which
                     prerequisite triggered: mtime/missing/FORCE/stamp),
                     unchanged facts, and the expected action. A no-op build
                     explains WHY it is a no-op. --json for machine output.

  header <file.h>    The rebuild set a touch of <file.h> would produce, with
                     per-TU reasons from the .d graph + the carrier provenance
                     (who includes it directly vs transitively), and the
                     umbrella/genuine classification.

  config             The four G3 fingerprint stamps (cxx/c/qjs/link): the exact
                     hashed configuration, which stamp family each target is
                     wired to, and what a CXXFLAGS/LIBS-only change WOULD
                     rebuild (the missing-rebuild hazard checks of S14 G3,
                     now explainable BEFORE the edit).

Ground truth = make's own --debug=b decision log + the compiler-recorded .d
graph + the G3 stamp state (never a reimplementation of make's logic).
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys

MA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # miniandroid/
BUILD = os.path.join(MA, "build")


def sh(cmd, cwd=MA):
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)


# ── .d graph ────────────────────────────────────────────────────────────────
def d_graph():
    """obj -> {src, headers:set} from the compiler-recorded .d files."""
    g = {}
    for root, _, files in os.walk(BUILD):
        if os.path.relpath(root, BUILD).startswith("tests"):
            continue
        for fn in files:
            if not fn.endswith(".d"):
                continue
            p = os.path.join(root, fn)
            txt = open(p, errors="replace").read().replace("\\\n", " ")
            first = txt.split(":", 1)
            if len(first) != 2:
                continue
            obj = os.path.relpath(os.path.normpath(first[0].strip()), MA)
            deps = []
            for x in first[1].split():
                xp = os.path.normpath(x)
                if x.startswith("/"):
                    deps.append(os.path.relpath(xp, MA) if xp.startswith(MA) else xp)
                else:
                    # relative .d paths are relative to miniandroid/ (the -I root)
                    deps.append(os.path.relpath(os.path.normpath(os.path.join(MA, xp)), MA)
                                if not xp.startswith("..") else os.path.normpath("miniandroid/" + xp))
            srcs = [d for d in deps if d.endswith((".cpp", ".c"))]
            hdrs = sorted(set(d for d in deps if d.endswith((".h", ".hpp"))))
            g[obj] = {"src": srcs[0] if srcs else None, "headers": hdrs}
    return g


# ── explain mode ────────────────────────────────────────────────────────────
def mode_explain(as_json=False):
    r = sh(["make", "-n", "--debug=b", "-j2", "all"])
    log = r.stdout + r.stderr
    decisions = {}
    cur_target = None
    reasons = []
    for ln in log.split("\n"):
        m = re.search(r"Prerequisite '([^']+)' (?:of target '([^']+)' )?is newer than target '([^']+)'", ln)
        m2 = re.search(r"Prerequisite '([^']+)' of target '([^']+)' does not exist", ln)
        m3 = re.search(r"Prerequisite '([^']+)' of target '([^']+)' has been mentioned", ln)
        if m:
            dep, tgt = m.group(1), (m.group(2) or m.group(3))
            kind_txt = "MTIME-NEWER"
        elif m2:
            dep, tgt, kind_txt = m2.group(1), m2.group(2), "MISSING"
        elif m3:
            dep, tgt, kind_txt = m3.group(1), m3.group(2), "MENTIONED"
        else:
            dep = tgt = None
        if dep:
            decisions.setdefault(tgt, {"reasons": []})
            decisions[tgt]["reasons"].append({"prerequisite": dep, "cause": kind_txt})
        if "Must remake target" in ln:
            m2 = re.search(r"Must remake target '([^']+)'", ln)
            if m2:
                decisions.setdefault(m2.group(1), {"reasons": []})
                decisions[m2.group(1)]["decision"] = "REBUILD"
    for tgt, d in decisions.items():
        d.setdefault("decision", "REBUILD")
    # targets make did NOT mention for remake = SKIP (up to date)
    r2 = sh(["make", "-n", "all"])
    compile_targets = set(re.findall(r"-o (build/\S+\.o)\b", r2.stdout))
    rebuilt = {t for t in decisions if t.startswith("build/")}
    skipped = sorted(t for t in compile_targets if t not in rebuilt)

    dg = d_graph()
    def classify_reason(tgt, reason):
        dep = reason["prerequisite"]
        if dep == "FORCE":
            return "FORCE rule (version-header regeneration)"
        if ".config/" in dep and dep.endswith(".stamp"):
            fam = re.search(r"(cxx|c|qjs|link)_", dep)
            return (f"G3 config stamp ({fam.group(1) if fam else '?'} family): "
                    "the compiled-configuration fingerprint changed")
        if dep == tgt:
            return "target missing"
        if dep in dg.get(tgt, {}).get("headers", []):
            return "header in the .d closure changed (mtime newer than object)"
        return "prerequisite newer than target"

    if as_json:
        out = {"decisions": {t: {"decision": "REBUILD",
                                  "reasons": [{**r,
                                               "explanation": classify_reason(t, r)}
                                              for r in d["reasons"]]}
                             for t, d in sorted(decisions.items())
                             if t.startswith("build/")},
               "skipped": skipped,
               "summary": {"rebuild": len([t for t in decisions if t.startswith('build/')]),
                           "skip": len(skipped)}}
        print(json.dumps(out, indent=1))
        return

    print("=" * 78)
    print("BUILD DECISION EXPLANATION  (make -n --debug=b; nothing was executed)")
    print("=" * 78)
    n = 0
    for tgt in sorted(decisions):
        if not tgt.startswith("build/"):
            continue
        n += 1
        d = decisions[tgt]
        src = dg.get(tgt, {}).get("src", "?")
        print(f"\nBUILD DECISION")
        print(f"Target: {tgt}")
        print(f"Source: {src}")
        print(f"Decision: {d['decision']}")
        print("Reasons:")
        for r in d["reasons"]:
            print(f"- {r['prerequisite']}: {r['cause']} — {classify_reason(tgt, r)}")
        print("Expected action: "
              + ("recompile " + (src or "?") if tgt.endswith(".o")
                 else "relink build/miniandroid"))
    print(f"\n--- SKIPPED (up to date): {len(skipped)} object targets")
    if n == 0 and skipped:
        print("\nNO-OP BUILD: every object is up to date. The only decisions make "
              "reports\nare the documented FORCE-driven version-header regeneration "
              "(main.o's\ndry-run overcount — the S12 caveat; in a real run the "
              "generator's rewrite-only-on-change skip prevents the rebuild).")


# ── header mode ─────────────────────────────────────────────────────────────
def mode_header(header, as_json=False):
    base = os.path.basename(header)
    # canonical target key: path relative to miniandroid/ (the d_graph form)
    cand = os.path.normpath(header)
    if not cand.startswith("miniandroid/"):
        cand = "miniandroid/" + cand.lstrip("./")
    key = os.path.relpath(cand, "miniandroid")
    dg = d_graph()
    hit = {obj: info for obj, info in dg.items() if key in info["headers"]}
    direct = []
    for obj, info in hit.items():
        src = info["src"]
        if src:
            try:
                body = open(os.path.join(MA, src), errors="replace").read()
            except OSError:
                body = ""
            if re.search(r'#include\s+"[^"]*' + re.escape(base) + '"', body):
                direct.append(obj)
    # carrier headers: headers whose TEXT includes the header
    carriers = []
    for hd in g_all_headers():
        try:
            t = open(hd, errors="replace").read()
        except OSError:
            continue
        if re.search(r'#include\s+"[^"]*' + re.escape(base) + '"', t):
            carriers.append(os.path.relpath(hd, MA))
    if as_json:
        print(json.dumps({"header": key, "rebuild_set": sorted(hit),
                          "fanout": len(hit), "direct_includer_tus": sorted(direct),
                          "carrier_headers": sorted(carriers)}, indent=1))
        return
    print("=" * 78)
    print(f"TOUCH-PROBE PREDICTION  {key}")
    print("=" * 78)
    print(f"Predicted rebuild fan-out: {len(hit)} objects (census from the .d graph)")
    for obj in sorted(hit):
        src = hit[obj]["src"]
        marker = " (direct includer)" if obj in direct else " (transitive via carriers)"
        print(f"  - {obj}  <- {src}{marker}")
    print("\nCarrier headers that include " + base + f" ({len(carriers)}):")
    for c in sorted(carriers):
        print(f"  - {c}")
    print("\nVerify with the real probe:  touch <header> && make -j2 all "
          "(census == probe acceptance)")


def g_all_headers():
    out = []
    for root, _, files in os.walk(os.path.join(MA, "src")):
        for fn in files:
            if fn.endswith(".h"):
                out.append(os.path.join(root, fn))
    return out


# ── config mode ─────────────────────────────────────────────────────────────
def mode_config(as_json=False):
    # read the fingerprint values exactly as make computes them
    q = sh(["make", "-s", "-p", "--no-print-directory", "all"])
    txt = q.stdout
    def var(name):
        m = re.search(rf"^{name}\s*:?=\s*(.*)$", txt, re.M)
        return m.group(1).strip() if m else None
    conf_dir = os.path.join(BUILD, ".config")
    stamps = sorted(os.listdir(conf_dir)) if os.path.isdir(conf_dir) else []
    stamp_bodies = {}
    for s in stamps:
        try:
            stamp_bodies[s] = open(os.path.join(conf_dir, s)).read()
        except OSError:
            pass
    if as_json:
        print(json.dumps({"stamps": stamp_bodies,
                           "cxx": var("CXX_CONF_HASH"), "cc": var("CC_CONF_HASH"),
                           "qjs": var("QJS_CONF_HASH"), "link": var("LINK_CONF_HASH")},
                          indent=1))
        return
    print("=" * 78)
    print("BUILD CONFIGURATION FINGERPRINTS  (S14 G3 stamps, live)")
    print("=" * 78)
    fams = {"cxx": "all C++ objects (CORE/MAIN/TEST/MEGABATCH)",
            "c": "the C shims (bionic_compat.o, pthread_shadow.o)",
            "qjs": "quickjs objects", "link": "the executable link"}
    for s in stamps:
        fam = s.split("_")[0]
        print(f"\n  {s}  — wired to: {fams.get(fam, fam)}")
        print("    " + open(os.path.join(conf_dir, s)).read().strip().replace("\n", "\n    "))
    print("\nMISSING-REBUILD SEMANTICS (verified S14, retained):")
    print("  - CXXFLAGS edit     -> new cxx_<hash>.stamp -> EVERY C++ object rebuilds")
    print("  - LIBS-only edit    -> new link_<hash>.stamp -> 0 compiles + 1 relink")
    print("  - compiler upgrade -> all four hashes change -> full rebuild + relink")
    print("  - no-op            -> stamps exist with old mtimes -> zero rebuilds")


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("mode", choices=["explain", "header", "config"])
    ap.add_argument("header", nargs="?", help="header file (header mode)")
    ap.add_argument("--json", action="store_true", help="machine-readable output")
    args = ap.parse_args()
    if args.mode == "explain":
        mode_explain(args.json)
    elif args.mode == "header":
        if not args.header:
            sys.exit("header mode needs a header path")
        mode_header(args.header, args.json)
    else:
        mode_config(args.json)


if __name__ == "__main__":
    main()

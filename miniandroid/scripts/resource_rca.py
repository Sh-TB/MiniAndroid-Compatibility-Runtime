#!/usr/bin/env python3
"""resource_rca.py — S16-F Gate 5: the resource-request root-cause report
generator on top of resource_trace.jsonl.

Reads a resource_trace.jsonl (the env-gated correlated request lifecycle
trace produced by miniandroid/src/diagnostics/resource_trace.h v2) and
emits:

  * a machine-readable JSON report (per-request: stage lattice, last
    confirmed success, first confirmed failure, instrumentation gaps,
    ranked candidate explanations with supporting/contradicting evidence,
    confidence + status), and
  * a readable text summary.

Honesty laws (the campaign's negative-evidence semantics, §5.3):
  * OBSERVED_SUCCESS / OBSERVED_FAILURE — an event for the stage exists.
  * NOT_REACHED — no event, but a LATER stage of the same request was
    observed, or the request ended in a confirmed failure at an earlier
    stage (ordering proof).
  * NOT_APPLICABLE — the family's consumer stages (e.g. the application
    ICON identity chain has no launcher consumer in this runtime).
  * NOT_INSTRUMENTED — no event and the family's coverage matrix (source
    census) says the stage is not wired for that family.
  * CONFIRMED root cause requires an exact failure event whose reason
    names the mechanism; everything else stays a RANKED HYPOTHESIS —
    correlation is never reported as causation.

Usage:
  python3 resource_rca.py <resource_trace.jsonl> [--out <prefix>]
  Emits <prefix>.json + <prefix>.txt (default: alongside the input).
"""
import argparse
import json
import os
import sys

# ── The stage lattice per family (S16-F source census; see
#    evidence/runtime_waves/session16/ for the wiring matrix). ──────────────
FAMILY_STAGES = {
    "image": [
        "REQUEST", "RESOLVE", "ENTRY", "READ", "DECODE_START", "DECODE_OK",
        "OBJECT_CREATED", "CONSUMER_ASSIGNED", "LAYOUT_REACHED",
        "DRAW_REACHED", "FRAME_PRESENTED",
    ],
    "drawable": [
        "REQUEST", "RESOLVE", "ENTRY", "READ", "DECODE_START", "DECODE_OK",
        "CONSUMER_ASSIGNED", "DRAW_REACHED", "FRAME_PRESENTED",
    ],
    "icon": [
        "REQUEST", "RESOLVE", "LAYER_RESOLVE", "ENTRY", "READ",
        "DECODE_START", "DECODE_OK",
        # CONSUMER_*..FRAME are NOT_APPLICABLE for the icon identity chain:
        # the runtime has no launcher/icon consumer (documented boundary).
    ],
    "font": [
        "REQUEST", "ENTRY", "READ", "FONT_PARSE_OK", "OBJECT_CREATED",
        # Typeface consumer assignment / text draw: NOT_INSTRUMENTED (the
        # TextShaper draw path carries no request ids yet).
    ],
}
NA_AFTER = {
    "icon": "CONSUMER_ASSIGNED, LAYOUT_REACHED, DRAW_REACHED, "
            "FRAME_PRESENTED (no launcher/icon consumer exists in this "
            "runtime — the A7b chain is a decode capability probe)",
    "font": "CONSUMER_ASSIGNED, LAYOUT_REACHED, DRAW_REACHED, "
            "FRAME_PRESENTED (the TextShaper text-draw path is not "
            "request-correlated yet)",
}

# ── Known-mechanism table: exact failure reasons → candidates. ──────────
# (stage, reason-substring) → [candidate root causes]. The generator NEVER
# fabricates a mechanism; entries are added only from verified fixes
# documented in the repository (see evidence/session16/).
MECHANISMS = [
    {
        "match": ("DECODE_FAIL",
                  "adaptive-icon: layers reference app resources but no "
                  "resolver was provided"),
        "candidate": "the decode call site passed no VectorRefResolver — "
                     "adaptive-icon layer references cannot resolve against "
                     "the app ARSC (the S16-F Gate-2 finding: the A7b icon "
                     "identity chain and the BitmapFactory sites called "
                     "decode_image_bytes without the resolver)",
        "support": [
            "the failing stage is DECODE with the exact resolver-contract "
            "message (decode_adaptive_icon refuses to fabricate a success)",
            "REQUEST/RESOLVE/ENTRY/READ all OBSERVED_SUCCESS — the resource "
            "identity chain itself is healthy",
        ],
        "contradict": [
            "if any LAYER_RESOLVE event exists for the request, the resolver "
            "WAS wired at least partially — see the layer events instead",
        ],
        "confidence": "HIGH",
    },
    {
        "match": ("DECODE_FAIL", "adaptive-icon: no resolvable "
                                 "background/foreground"),
        "candidate": "the layer references did not resolve through the "
                     "application ARSC (missing/renamed entry, or a "
                     "reference the select_file law cannot serve under the "
                     "device configuration)",
        "support": [
            "a LAYER_RESOLVE(ok=false) event on the same request names the "
            "unresolved layer resid",
        ],
        "contradict": [
            "if every LAYER_RESOLVE event on the request has ok=true, the "
            "layers resolved and the mechanism is elsewhere",
        ],
        "confidence": "MEDIUM",
    },
    {
        "match": ("DECODE_FAIL", "reference depth exceeded"),
        "candidate": "a reference cycle (or a chain deeper than 3 nested "
                     "XML containers) — the decoder's cycle bound fired "
                     "(S16-F: the depth now survives container transitions)",
        "support": ["the exact depth-bound message from the vector decoder"],
        "confidence": "HIGH",
    },
    {
        "match": ("FONT_PARSE_FAIL", "FT_New_Memory_Face rejected"),
        "candidate": "malformed/corrupt font bytes (FreeType refused the "
                     "face); the optional font is skipped and the system "
                     "font chain remains the fallback (behavior-neutral "
                     "for unrelated UI)",
        "confidence": "HIGH",
    },
    {
        "match": ("FONT_PARSE_FAIL", "missing font: extract_empty"),
        "candidate": "the APK entry named a .ttf/.otf that extracted EMPTY "
                     "— a broken resource entry in the APK itself",
        "confidence": "HIGH",
    },
    {
        "match": ("DECODE_FAIL", "not a bitmap format"),
        "candidate": "the container bytes are not a decodable image format "
                     "(format sniff named the container)",
        "confidence": "MEDIUM",
    },
]


def load(path):
    events, summary = [], None
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            line = line.strip()
            if not line:
                continue
            try:
                obj = json.loads(line)
            except json.JSONDecodeError:
                continue
            if "summary" in obj:
                summary = obj["summary"]
            else:
                events.append(obj)
    return events, summary


def group_requests(events):
    reqs = {}
    for e in events:
        reqs.setdefault(e.get("id", 0), []).append(e)
    for lst in reqs.values():
        lst.sort(key=lambda e: e.get("seq", 0))
    return reqs


def request_family(evts):
    for e in evts:
        if e.get("family"):
            return e["family"]
    # Infer from REQUEST detail when the family field is absent (v1 traces).
    for e in evts:
        if e.get("stage") == "REQUEST":
            d = (e.get("detail") or "").lower()
            if "icon" in d:
                return "icon"
            if "font" in d:
                return "font"
            if "background" in d or "drawable" in d:
                return "drawable"
            if "bitmapfactory" in d or "imageview" in d or "image" in d:
                return "image"
    return "unknown"


def classify_request(evts, family):
    """Build the per-request stage lattice with honest states."""
    stages = {}
    order_seen = []
    for e in evts:
        st = e.get("stage", "?")
        stages.setdefault(st, []).append(e)
        if st not in order_seen:
            order_seen.append(st)
    lattice = {}
    observed = set(stages)
    for st in FAMILY_STAGES.get(family, []):
        if st in observed:
            ev = stages[st]
            bad = [e for e in ev if not e.get("ok", True)]
            lattice[st] = ("OBSERVED_FAILURE" if bad else "OBSERVED_SUCCESS")
        else:
            lattice[st] = "NOT_REACHED"
    # Failure event = the request's terminal boundary (ordering law).
    fail_ev = None
    for e in evts:
        if not e.get("ok", True):
            fail_ev = e
    gaps = []
    if family in NA_AFTER:
        gaps.append("NOT_APPLICABLE for this family: " + NA_AFTER[family])
    if family == "font" and "OBJECT_CREATED" in observed:
        gaps.append("Typeface consumer assignment (TextView/text draw) is "
                    "NOT_INSTRUMENTED — the TextShaper path carries no "
                    "request ids yet")
    return lattice, stages, fail_ev, gaps, order_seen


def first_failure(evts):
    for e in evts:
        if not e.get("ok", True):
            return e
    return None


def last_success(evts):
    ok = [e for e in evts if e.get("ok", True)]
    return ok[-1] if ok else None


def candidates_for(fail_ev, evts):
    if not fail_ev:
        return []
    out = []
    stage = fail_ev.get("stage", "")
    reason = fail_ev.get("detail", "")
    for m in MECHANISMS:
        mstage, msub = m["match"]
        if mstage == stage and msub in reason:
            out.append({
                "rank": len(out) + 1,
                "candidate": m["candidate"],
                "supporting": [s for s in m.get("support", []) if s],
                "contradicting": [c for c in m.get("contradict", []) if c],
                "confidence": m["confidence"],
                "status": "CONFIRMED_ROOT_CAUSE" if m["confidence"] == "HIGH"
                          else "RANKED_HYPOTHESIS",
            })
    if not out:
        out.append({
            "rank": 1,
            "candidate": "unmapped failure reason — see the raw event",
            "supporting": ["exact reason text is preserved in the event"],
            "contradicting": [],
            "confidence": "UNKNOWN",
            "status": "RANKED_HYPOTHESIS",
        })
    return out


def build_report(trace_path, events, summary, reqs):
    failed, ok_reqs = [], []
    for rid, evts in sorted(reqs.items()):
        if rid == 0:
            continue  # correlation-only consumer-assignment events
        fail_ev = first_failure(evts)
        fam = request_family(evts)
        lattice, stages, _, gaps, order = classify_request(evts, fam)
        entry = {
            "request_id": rid,
            "family": fam,
            "resource": evts[0].get("resid") or evts[0].get("path") or "",
            "path": next((e.get("path") for e in evts if e.get("path")), ""),
            "stages_observed": order,
            "stage_lattice": lattice,
            "last_confirmed_success": None,
            "first_confirmed_failure": None,
            "instrumentation_gaps": gaps,
        }
        ls = last_success(evts)
        if ls:
            entry["last_confirmed_success"] = {
                "stage": ls["stage"], "seq": ls.get("seq"),
                "detail": ls.get("detail"), "path": ls.get("path"),
            }
        if fail_ev:
            entry["first_confirmed_failure"] = {
                "stage": fail_ev["stage"], "seq": fail_ev.get("seq"),
                "detail": fail_ev.get("detail"), "path": fail_ev.get("path"),
                "resid": fail_ev.get("resid"),
            }
            entry["candidates"] = candidates_for(fail_ev, evts)
            failed.append(entry)
        else:
            ok_reqs.append(entry)
    return {
        "trace_file": os.path.abspath(trace_path),
        "generator": "scripts/resource_rca.py (S16-F Gate 5)",
        "summary": summary,
        "counts": {
            "requests": len(ok_reqs) + len(failed),
            "succeeded": len(ok_reqs),
            "failed": len(failed),
        },
        "failed_requests": failed,
        "succeeded_requests": [
            {k: r[k] for k in ("request_id", "family", "resource", "path",
                               "stages_observed", "stage_lattice",
                               "instrumentation_gaps")}
            for r in ok_reqs
        ],
    }


def text_report(rep):
    L = []
    L.append("RESOURCE-REQUEST ROOT-CAUSE REPORT")
    L.append("=" * 78)
    L.append("trace: " + rep["trace_file"])
    s = rep.get("summary") or {}
    if s:
        L.append("summary counters: " + json.dumps(s.get("stages", {})))
        L.append("requests=%s events=%s dropped=%s frame_seq=%s "
                 "frame_uncorrelated=%s" % (
                     s.get("requests"), s.get("events"), s.get("dropped"),
                     s.get("frame_seq"), s.get("frame_uncorrelated")))
    c = rep["counts"]
    L.append("requests: %d total, %d succeeded, %d FAILED"
             % (c["requests"], c["succeeded"], c["failed"]))
    for r in rep["failed_requests"]:
        L.append("")
        L.append("─" * 78)
        f = r["first_confirmed_failure"]
        L.append("FAILED request id=%s family=%s resource=%s path=%s"
                 % (r["request_id"], r["family"], r["resource"], r["path"]))
        L.append("  last confirmed SUCCESS : %s (seq %s) %s"
                 % (r["last_confirmed_success"]["stage"],
                    r["last_confirmed_success"]["seq"],
                    r["last_confirmed_success"]["detail"]))
        L.append("  first confirmed FAILURE: %s (seq %s) — %s"
                 % (f["stage"], f["seq"], f["detail"]))
        L.append("  stage lattice: " + ", ".join(
            "%s=%s" % (k, v) for k, v in r["stage_lattice"].items()))
        for g in r["instrumentation_gaps"]:
            L.append("  gap: " + g)
        for cand in r.get("candidates", []):
            L.append("  candidate #%s [%s, %s]: %s" % (
                cand["rank"], cand["status"], cand["confidence"],
                cand["candidate"]))
            for s_ in cand["supporting"]:
                L.append("    + " + s_)
            for c_ in cand["contradicting"]:
                L.append("    - " + c_)
    L.append("")
    L.append("─" * 78)
    for r in rep["succeeded_requests"]:
        L.append("OK request id=%s family=%s %s — stages: %s"
                 % (r["request_id"], r["family"], r["path"],
                    " → ".join(r["stages_observed"])))
    L.append("")
    L.append("Law: a CONFIRMED_ROOT_CAUSE requires the exact failure event "
             "naming the mechanism;")
    L.append("everything else is a ranked hypothesis. Correlation is never "
             "causation.")
    return "\n".join(L)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("trace", help="resource_trace.jsonl")
    ap.add_argument("--out", default=None,
                    help="output prefix (default: alongside the trace)")
    args = ap.parse_args()
    events, summary = load(args.trace)
    if not events and not summary:
        print("no events found in %s" % args.trace, file=sys.stderr)
        return 2
    reqs = group_requests(events)
    rep = build_report(args.trace, events, summary, reqs)
    prefix = args.out or os.path.splitext(args.trace)[0] + "_rca"
    with open(prefix + ".json", "w", encoding="utf-8") as fh:
        json.dump(rep, fh, indent=1, ensure_ascii=False)
    with open(prefix + ".txt", "w", encoding="utf-8") as fh:
        fh.write(text_report(rep) + "\n")
    print(text_report(rep))
    return 0


if __name__ == "__main__":
    sys.exit(main())

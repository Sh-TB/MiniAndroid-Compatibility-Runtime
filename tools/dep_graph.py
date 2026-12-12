#!/usr/bin/env python3
"""dep_graph.py — the #707 dependency-graph instrument.

MISSION 14 re-derivation (2026-12-13) of the wave-5 tracker tool that was
published as machine-reproducible in #707 comment 7610991346 but never
landed on main (the tracker session's sandbox recycled before the push).
Published interface preserved verbatim:

    python3 tools/dep_graph.py --in a.json

Reads the issue_intel.py inventory (the --offline rows form or a fresh
fetch dump) and extracts the textual dependency edges from issue bodies
and comments:

  edge kinds: parent_is · duplicate_of · blocked_by · blocks ·
              related · supersedes

Reported anomalies (the published findings):
  * edges referencing NON-EXISTENT issue numbers (dropped)
  * cycles (e.g. the historical #39 <-> #722)
  * stale blocks — blocked-by edges whose target issue is CLOSED

Output JSON schema (dep_graph.v1):
  { edges: [{from, kind, to, source}], dropped: [...],
    cycles: [[..]], stale_blocks: [...] }
"""
import argparse
import json
import re
import sys

KIND_PATTERNS = [
    ("parent_is",    re.compile(r"#(\d+)\s+is the parent of (?:this|issue)", re.I)),
    ("parent_is",    re.compile(r"this issue is (?:a )?child of #(\d+)", re.I)),
    ("parent_is",    re.compile(r"parent issue:? #(\d+)", re.I)),
    ("duplicate_of", re.compile(r"duplicat(?:e|es|ed|ing)?\s+(?:of|as)?\s*#(\d+)", re.I)),
    ("blocked_by",   re.compile(r"blocked by #(\d+)", re.I)),
    ("blocks",       re.compile(r"blocks? #(\d+)", re.I)),
    ("supersedes",   re.compile(r"supersed(?:e|es) #(\d+)", re.I)),
    ("related",      re.compile(r"relates? to #(\d+)", re.I)),
]


def extract_edges(issues):
    edges = []
    for it in issues:
        if "pull_request" in it:
            continue
        src = it["number"]
        texts = [(it.get("body") or "", "body")]
        for c in it.get("_comments", []):
            texts.append((c.get("body") or "", f"comment {c['id']}"))
        for text, where in texts:
            for kind, pat in KIND_PATTERNS:
                for m in pat.finditer(text):
                    edges.append({"from": src, "kind": kind,
                                  "to": int(m.group(1)), "source": where})
    # dedupe
    seen, uniq = set(), []
    for e in edges:
        key = (e["from"], e["kind"], e["to"])
        if key not in seen:
            seen.add(key)
            uniq.append(e)
    return uniq


def find_cycles(edges):
    """Simple DFS cycle enumeration over directed edges (from → to)."""
    graph = {}
    for e in edges:
        graph.setdefault(e["from"], set()).add(e["to"])
    cycles, done = [], set()
    for start in graph:
        if start in done:
            continue
        stack, path, on_path = [(start, iter(graph.get(start, ())))], [], set()

        def walk(node):
            if node in on_path:
                i = path.index(node)
                cyc = path[i:] + [node]
                key = frozenset(cyc[:-1])
                if key not in done:
                    done.add(key)
                    cycles.append(cyc)
                return
            if node not in graph or node in done:
                return
            on_path.add(node)
            path.append(node)
            for nxt in sorted(graph[node]):
                walk(nxt)
            path.pop()
            on_path.discard(node)

        walk(start)
        done.add(start)
    return cycles


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="infile", required=True)
    ap.add_argument("--out", default="dep_graph_out.json")
    args = ap.parse_args()

    data = json.load(open(args.infile))
    issues = data.get("rows") if isinstance(data, dict) else data
    if issues is None:
        issues = data

    closed = {it["number"] for it in issues
              if it.get("state") == "closed"}
    numbers = {it["number"] for it in issues}

    edges = extract_edges(issues)
    dropped = [e for e in edges if e["to"] not in numbers]
    live = [e for e in edges if e["to"] in numbers]
    cycles = find_cycles(live)
    stale_blocks = [e for e in live
                    if e["kind"] in ("blocked_by",) and e["to"] in closed]

    report = {
        "schema": "dep_graph.v1",
        "edges": live,
        "dropped_nonexistent_target": dropped,
        "cycles": cycles,
        "stale_blocks": stale_blocks,
    }
    with open(args.out, "w") as f:
        json.dump(report, f, indent=1)
    kinds = {}
    for e in live:
        kinds[e["kind"]] = kinds.get(e["kind"], 0) + 1
    print(f"dep_graph: {len(live)} edges "
          + " ".join(f"{k}={v}" for k, v in sorted(kinds.items())))
    print(f"  dropped (nonexistent target): {len(dropped)}")
    print(f"  cycles: {len(cycles)} "
          + ("; ".join("<->".join(str(n) for n in c[:2]) for c in cycles)
             if cycles else ""))
    print(f"  stale blocks (target closed): {len(stale_blocks)}")
    print(f"  → {args.out}")


if __name__ == "__main__":
    main()

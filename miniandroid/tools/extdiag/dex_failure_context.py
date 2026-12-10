#!/usr/bin/env python3
"""dex_failure_context.py — S17 Release 1: the unified source-level failure
correlation workflow (external-tool orchestration, NOT reimplementation).

Given a real APK and a runtime failure event (class descriptor, method,
DEX PC — the fields the runtime's ExecutionFailureTrace already records),
this workflow orchestrates the EXTERNAL tools to answer, with evidence:

  1. WHICH file failed           → APK identity (SHA-256) + DEX file
  2. WHICH class and method      → DEX descriptor (cross-validated by
                                    androguard against the DEX itself)
  3. WHICH instruction failed    → the smali at the exact DEX PC
                                    (baksmali --code-offsets)
  4. WHICH source line           → the DEX debug-info .line for that PC
                                    (decoded by baksmali, NOT by us)
  5. WHERE to read code          → the JADX-decompiled method (clearly
                                    labeled RECONSTRUCTED, never confused
                                    with the original source line)

Every source-location claim carries an accuracy classification:
  EXACT          — the DEX debug info maps the failure PC to this line
  RECONSTRUCTED  — derived (e.g. decompiler output position)
  APPROXIMATE    — nearest-mapping only (PC between line entries)
  UNAVAILABLE    — no debug info for that method/PC (never guessed)

Inputs:
  --apk PATH                     the APK the runtime failed on
  --class Ldesc;                 failing class (DEX descriptor)
  --method NAME                  failing method name
  --pc N                         failing DEX PC (decimal, method-relative)
  --failure-jsonl PATH           OR read the failure event from the
                                 runtime's execution_failure_trace.jsonl
  --event-index N                which JSONL event to correlate (default:
                                 the first app-boundary failure)
  --out DIR                      artifact directory (default: alongside)

Outputs (all artifacts preserved for reproducibility):
  <out>/failure_context.json     machine-readable unified report
  <out>/failure_context.txt      readable report
  <out>/smali/...                baksmali disassembly (intermediate)
  <out>/jadx/...                 jadx decompilation (intermediate)
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ext_tools  # noqa: E402

ACCURACY_EXACT = "EXACT"
ACCURACY_RECONSTRUCTED = "RECONSTRUCTED"
ACCURACY_APPROXIMATE = "APPROXIMATE"
ACCURACY_UNAVAILABLE = "UNAVAILABLE"


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


# ── 1. Locate the defining DEX (multidex-aware) ──────────────────────────
def find_defining_dex(apk_path, class_desc):
    """Return the APK-internal DEX entry that DEFINES class_desc.

    Uses androguard (the external tool) — never a hand-rolled DEX walk.
    """
    import importlib
    ag = importlib.import_module("androguard.core.dex")
    z = zipfile.ZipFile(apk_path)
    dexes = sorted(n for n in z.namelist()
                   if re.fullmatch(r"classes\d*\.dex", n))
    for name in dexes:
        d = ag.DEX(z.read(name))
        for c in d.get_classes():
            if c.get_name() == class_desc:
                return name, c
    return None, None


# ── 2. baksmali: the PC-anchored smali window ────────────────────────────
SMALI_METHOD_RE = re.compile(r"^\.method\s+(?:.*?\s+)?(\S+?)\(")


def smali_path_for_class(out_dir, class_desc):
    rel = class_desc[1:-1] + ".smali"  # strip L...; -> path
    return os.path.join(out_dir, rel)


def parse_method_smali(smali_file, method_name, want_descriptor=None):
    """Parse one method out of a baksmali --code-offsets disassembly.

    Returns a dict: {source_file, registers, ins: [{pc, line, text}...]}
    PC = code-unit offset from the method start (the same PC the DEX
    engine reports); line = the DEX debug-info line in force at that
    instruction (None when the method carries no .line info).
    """
    source_file = None
    lines = open(smali_file, encoding="utf-8", errors="replace").read()\
        .splitlines()
    # locate the method block
    start = end = None
    method_hdr = None
    for i, ln in enumerate(lines):
        t = ln.strip()
        if t.startswith(".source "):
            m = re.match(r'\.source\s+"(.*)"', t)
            if m:
                source_file = m.group(1)
        if t.startswith(".method "):
            m = SMALI_METHOD_RE.match(t)
            if m and m.group(1) == method_name:
                # a supplied descriptor (already parenthesized, e.g.
                # "(Lx/y/Z;)V") must match the header text exactly
                if want_descriptor and want_descriptor not in t:
                    continue
                start = i
                method_hdr = t
                break
    if start is None:
        return None
    for j in range(start + 1, len(lines)):
        if lines[j].strip().startswith(".end method"):
            end = j
            break
    ins = []
    pc = None
    line = None
    registers = None
    for ln in lines[start:end]:
        t = ln.strip()
        m = re.match(r"#@([0-9a-fA-F]+)\s*$", t)
        if m:
            pc = int(m.group(1), 16)
            continue
        m = re.match(r"\.line\s+(\d+)", t)
        if m:
            line = int(m.group(1))
            continue
        m = re.match(r"\.registers\s+(\d+)", t)
        if m:
            registers = int(m.group(1))
            continue
        if t.startswith(".") or t.startswith("#") or not t:
            continue  # directives/comments/blank
        # an instruction line (possibly a label like :goto_0 / catch marker)
        if t.startswith(":") or t.startswith("."):
            continue
        ins.append({"pc": pc, "line": line, "text": t})
    return {"source_file": source_file, "registers": registers,
            "header": method_hdr, "ins": ins}


def failure_window(parsed, pc, before=6, after=6):
    """The instruction window around the failure PC + the anchor claim."""
    ins = parsed["ins"]
    anchor_idx = None
    for i, e in enumerate(ins):
        if e["pc"] == pc:
            anchor_idx = i
            break
    pc_exact = anchor_idx is not None
    if anchor_idx is None:
        # PC between instruction starts (mid-instruction or unknown):
        # the nearest instruction with pc < failure pc — APPROXIMATE.
        cand = [i for i, e in enumerate(ins) if e["pc"] is not None
                and e["pc"] < pc]
        anchor_idx = cand[-1] if cand else (len(ins) - 1)
    lo = max(0, anchor_idx - before)
    hi = min(len(ins), anchor_idx + after + 1)
    window = ins[lo:hi]
    anchor = ins[anchor_idx]
    line_claim = None
    if anchor["line"] is not None:
        line_claim = {
            "line": anchor["line"],
            "accuracy": ACCURACY_EXACT if pc_exact else ACCURACY_APPROXIMATE,
            "mechanism": "DEX debug_info_item .line (decoded by baksmali) "
                         "covering the failing instruction",
        }
    else:
        line_claim = {
            "line": None, "accuracy": ACCURACY_UNAVAILABLE,
            "mechanism": "the method carries no .line directives "
                         "(debug info stripped or never emitted)",
        }
    # R8's placeholder .source value is NOT a real file name — reporting it
    # as an exact source file would be fabrication by another name.
    sf = parsed.get("source_file")
    sf_is_placeholder = sf in (None, "", "SourceFile")
    source_claim = {
        "source_file": None if sf_is_placeholder else sf,
        "raw_source_directive": sf,
        "accuracy": (ACCURACY_UNAVAILABLE if sf_is_placeholder
                     else ACCURACY_EXACT),
        "mechanism": ("baksmali .source directive carries only the R8 "
                      "placeholder 'SourceFile' (minified build — real "
                      "file name not retained)"
                      if sf_is_placeholder else
                      "baksmali .source directive (DEX debug info)"),
    }
    last_success = (ins[anchor_idx - 1] if anchor_idx > 0 else None)
    return {
        "window": window, "anchor": anchor,
        "anchor_is_exact_pc": pc_exact,
        "line_claim": line_claim, "source_claim": source_claim,
        "last_success_instruction": last_success,
    }


# ── 3. jadx: the readable decompiled context ─────────────────────────────
def jadx_decompile(apk, class_desc, out_dir, timeout=600):
    dotted = class_desc[1:-1].replace("/", ".")  # Lx/y/Z; -> x.y.Z
    argv = [ext_tools.JADX_BIN, "--add-debug-lines", "--no-res",
            "--single-class", dotted, "-d", out_dir, apk]
    ev = ext_tools.run_tool("jadx", argv, timeout=timeout)
    return ev


def extract_decompiled_method(jadx_out, class_desc, method_name,
                             claimed_line=None):
    """Pull the decompiled method text (RECONSTRUCTED context, bounded).

    jadx saves INNER classes inside the PARENT class file (verified live:
    --single-class androidx.core.app.NotificationCompat$BigTextStyle emits
    sources/androidx/core/app/NotificationCompat.java containing the inner
    class), so both the exact path and the parent path are tried.

    With a claimed DEX-debug line, prefer the overload whose excerpt carries
    the matching `/* NNN *​/` debug-line comment (jadx --add-debug-lines) —
    this correlates the decompiled method with the SAME original line the
    smali .line claim identified (three-way correlation: PC → .line →
    decompiled statement).
    """
    dotted = class_desc[1:-1].replace("/", ".")
    candidates = [
        os.path.join(jadx_out, "sources",
                     dotted.replace(".", "/") + ".java"),
        os.path.join(jadx_out, "sources",
                     dotted.split("$")[0].replace(".", "/") + ".java"),
    ]
    java_path = next((p for p in candidates if os.path.exists(p)), None)
    if java_path is None:
        return None, None
    text = open(java_path, encoding="utf-8", errors="replace").read()
    lines = text.splitlines()
    hits = [i for i, l in enumerate(lines)
            if re.search(rf"\b{re.escape(method_name)}\s*\(", l)]
    if not hits:
        return None, java_path

    def excerpt_for(hit):
        lo = hit
        while lo > 0 and not lines[lo].rstrip().endswith("{"):
            lo -= 1
        depth = 0
        hi = lo
        for j in range(lo, min(len(lines), lo + 400)):
            depth += lines[j].count("{") - lines[j].count("}")
            if depth <= 0 and j > lo:
                hi = j
                break
        return lines[max(0, lo - 2):min(len(lines), hi + 3)]

    excerpts = [(hit, excerpt_for(hit)) for hit in hits]
    chosen = excerpts[0][1]
    if claimed_line is not None:
        marker = f"/* {claimed_line} */"
        for _hit, ex in excerpts:
            if any(marker in l for l in ex):
                chosen = ex
                break
    return chosen, java_path


# ── 4. The unified correlation ──────────────────────────────────────────
def correlate(apk, class_desc, method, pc, out_dir, failure_event=None,
              workdir=None):
    os.makedirs(out_dir, exist_ok=True)
    report = {
        "apk": {
            "path": os.path.abspath(apk),
            "sha256": sha256_file(apk),
        },
        "failure_event": failure_event,
        "runtime_claims": {
            "class_descriptor": class_desc,
            "method": method,
            "dex_pc": pc,
            "stage": "METHOD_EXECUTION" if failure_event is None else
                     failure_event.get("kind", "METHOD_EXECUTION"),
        },
        "external_tools": {},
        "unavailable_capabilities": [],
    }

    # tool inventory at report time (the honest state, whatever it is)
    states = ext_tools.probe_all()
    report["external_tools"]["inventory"] = {
        k: {"state": v["state"], "version": v.get("version"),
            "path": v.get("path"), "detail": v.get("detail")}
        for k, v in states.items()
    }
    report["missing_tools"] = ext_tools.missing_report(states)

    # (a) DEX location — which classes.dex defines the class (androguard)
    dex_name = cls = None
    try:
        dex_name, cls = find_defining_dex(apk, class_desc)
    except Exception as e:
        report["unavailable_capabilities"].append({
            "capability": "DEX-method cross-validation (androguard)",
            "reason": f"tool failed: {e}",
        })
    if dex_name is None:
        report["dex"] = {
            "defining_dex": None,
            "accuracy": ACCURACY_UNAVAILABLE,
            "detail": "class not found in any APK DEX (framework/shadow "
                      "class — the failure is in the runtime's own bridge, "
                      "not app DEX code)",
        }
    else:
        report["dex"] = {
            "defining_dex": dex_name,
            "accuracy": ACCURACY_EXACT,
            "detail": "defining entry located by androguard class scan",
        }

    # (b) baksmali: disassemble the defining DEX with PC offsets
    parsed = None
    if dex_name:
        z = zipfile.ZipFile(apk)
        dex_tmp = os.path.join(out_dir, "_extracted")
        os.makedirs(dex_tmp, exist_ok=True)
        dex_path = os.path.join(dex_tmp, dex_name)
        if not os.path.exists(dex_path):
            open(dex_path, "wb").write(z.read(dex_name))
        smali_dir = os.path.join(out_dir, "smali")
        ev, _ = ext_tools.baksmali_run(dex_path, smali_dir)
        report["external_tools"]["baksmali"] = {
            "command": ev["command"], "rc": ev["rc"],
            "status": ev["status"], "version": ev["version"],
            "wall_s": ev["wall_s"],
        }
        if ev["status"] != "OK":
            report["unavailable_capabilities"].append({
                "capability": "PC-anchored smali window + .line mapping",
                "reason": f"baksmali invocation {ev['status']} "
                          f"(rc={ev['rc']})",
            })
        else:
            sf = smali_path_for_class(smali_dir, class_desc)
            if os.path.exists(sf):
                parsed = parse_method_smali(sf, method,
                                            want_descriptor=(
                        failure_event or {}).get("method_descriptor"))
                if parsed is None:
                    report["unavailable_capabilities"].append({
                        "capability": "smali for the failing method",
                        "reason": f"method {method} not found in "
                                  f"{class_desc} smali",
                    })

    if parsed:
        win = failure_window(parsed, pc)
        report["smali"] = {
            "method_header": parsed["header"],
            "registers": parsed["registers"],
            "source_file": parsed["source_file"],
            "instruction_count": len(parsed["ins"]),
            "failure_pc_hex": hex(pc),
            "anchor_is_exact_pc": win["anchor_is_exact_pc"],
            "anchor_instruction": win["anchor"],
            "last_success_instruction": win["last_success_instruction"],
            "window": win["window"],
            "line_claim": win["line_claim"],
            "source_claim": win["source_claim"],
            "tool": "baksmali (Google smali fork) --code-offsets",
        }

    # (c) jadx: the readable decompiled method (RECONSTRUCTED context)
    jadx_dir = os.path.join(out_dir, "jadx")
    ev = jadx_decompile(apk, class_desc, jadx_dir)
    report["external_tools"]["jadx"] = {
        "command": ev["command"], "rc": ev["rc"], "status": ev["status"],
        "version": ev["version"], "wall_s": ev["wall_s"],
    }
    if ev["status"] == "OK":
        claimed = None
        sm = report.get("smali")
        if sm and sm.get("line_claim") and sm["line_claim"].get("line"):
            claimed = sm["line_claim"]["line"]
        excerpt, java_path = extract_decompiled_method(
            jadx_dir, class_desc, method, claimed_line=claimed)
        report["decompiled"] = {
            "tool": "JADX", "output_file": java_path,
            "accuracy": ACCURACY_RECONSTRUCTED,
            "correlated_source_line": claimed,
            "method_excerpt": excerpt,
            "note": "Decompiled code position is NOT the original source "
                    "line; original lines (when debug info exists) appear "
                    "in the smali .line claim above and as /* NNN */ "
                    "comments in the excerpt (jadx --add-debug-lines).",
        }
    else:
        report["unavailable_capabilities"].append({
            "capability": "readable decompiled Java context",
            "reason": f"jadx invocation {ev['status']} (rc={ev['rc']})",
        })

    return report


# ── 5. The readable report ───────────────────────────────────────────────
def render_text(report):
    r = report
    L = []
    L.append("MINIANDROID SOURCE-LEVEL FAILURE CONTEXT (S17)")
    L.append("=" * 60)
    L.append(f"APK        : {r['apk']['path']}")
    L.append(f"APK SHA-256: {r['apk']['sha256']}")
    ev = r.get("failure_event")
    if ev:
        L.append(f"Failure    : {ev.get('kind')} {ev.get('exception_class')}")
        L.append(f"Message    : {ev.get('message','')[:120]}")
        L.append(f"Call chain : " + " <- ".join(
            f"{f['method']}@pc{f['caller_pc']}"
            for f in (ev.get('call_stack') or [])[:4]))
    L.append("-" * 60)
    L.append(f"FAILING CLASS  : {r['runtime_claims']['class_descriptor']}")
    L.append(f"FAILING METHOD : {r['runtime_claims']['method']}")
    L.append(f"DEX PC         : {r['runtime_claims']['dex_pc']} "
             f"(0x{r['runtime_claims']['dex_pc']:x})")
    d = r.get("dex", {})
    L.append(f"DEFINING DEX   : {d.get('defining_dex')} "
             f"[{d.get('accuracy')}]")
    L.append("-" * 60)
    s = r.get("smali")
    if s:
        L.append(f"SMALI AT THE FAILURE PC (baksmali --code-offsets, "
                 f"exact PC match: {s['anchor_is_exact_pc']}):")
        for e in s["window"]:
            mark = " <-- FAILURE PC" if (
                e is s["anchor_instruction"]) else (
                " <-- last success"
                if e is s.get("last_success_instruction") else "")
            ln = f" line {e['line']}" if e.get("line") is not None else ""
            pcs = f"@{e['pc']:#06x}" if e.get("pc") is not None else "@?"
            L.append(f"    {pcs}{ln:9s} {e['text']}{mark}")
        L.append("")
        lc = s["line_claim"]
        if lc["line"] is not None:
            L.append(f"SOURCE LINE : {lc['line']}  "
                     f"[{lc['accuracy']}] — {lc['mechanism']}")
        else:
            L.append(f"SOURCE LINE : UNAVAILABLE — {lc['mechanism']}")
        sc = s["source_claim"]
        L.append(f"SOURCE FILE : {sc['source_file']}  "
                 f"[{sc['accuracy']}]")
    else:
        L.append("SMALI WINDOW : UNAVAILABLE (see unavailable_capabilities)")
    L.append("-" * 60)
    dec = r.get("decompiled")
    if dec:
        L.append(f"DECOMPILED METHOD (JADX — {dec['accuracy']}, "
                 f"NOT original source):")
        for l in (dec.get("method_excerpt") or [])[:40]:
            L.append(f"    {l}")
    L.append("-" * 60)
    if r.get("missing_tools"):
        L.append("MISSING EXTERNAL TOOLS (actionable):")
        for m in r["missing_tools"]:
            L.append(f"  - {m['official_name']} [{m['status']}]: "
                     f"{m['why_needed']}")
            L.append(f"    Install: {m['installation_instruction']}")
            L.append(f"    Official: {m['official_download_or_docs']}")
            L.append(f"    Auto-install supported: "
                     f"{m['automatic_installation_supported']}")
    L.append("")
    L.append("Tool evidence recorded in failure_context.json.")
    return "\n".join(L) + "\n"


def load_failure_event(jsonl_path, event_index=None):
    events = []
    with open(jsonl_path, encoding="utf-8") as f:
        for ln in f:
            ln = ln.strip()
            if not ln:
                continue
            try:
                obj = json.loads(ln)
            except json.JSONDecodeError:
                continue
            if "summary" in obj and "kind" not in obj:
                continue
            events.append(obj)
    if event_index is not None:
        return events[event_index]
    # default: the first app-boundary-uncaught PROPAGATE, else first event
    for e in events:
        if (e.get("kind") == "PROPAGATE" and
                e.get("origin_tag") == "app-boundary-uncaught"):
            return e
    return events[0] if events else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apk", required=True)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--event", nargs=3, metavar=("CLASS", "METHOD", "PC"),
                   help="Lcls; method pc (decimal)")
    g.add_argument("--failure-jsonl")
    ap.add_argument("--event-index", type=int, default=None)
    ap.add_argument("--out", default=None)
    args = ap.parse_args()

    if args.event:
        cls, method, pc = args.event
        pc = int(pc, 0)
        ev = None
    else:
        ev = load_failure_event(args.failure_jsonl, args.event_index)
        if ev is None:
            print("no failure events in", args.failure_jsonl,
                  file=sys.stderr)
            sys.exit(2)
        cls, method, pc = ev["class"], ev["method"], ev["pc"]

    out = args.out or os.path.join(
        os.path.dirname(os.path.abspath(args.apk)),
        "failure_context_out")
    report = correlate(args.apk, cls, method, pc, out,
                       failure_event=ev)
    with open(os.path.join(out, "failure_context.json"), "w") as f:
        json.dump(report, f, indent=1)
    with open(os.path.join(out, "failure_context.txt"), "w") as f:
        f.write(render_text(report))
    print(render_text(report))
    print(f"[artifacts] {out}")


if __name__ == "__main__":
    main()

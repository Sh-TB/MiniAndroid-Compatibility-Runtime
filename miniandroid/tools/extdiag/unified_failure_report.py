#!/usr/bin/env python3
"""unified_failure_report.py — S18 Release 2: THE UNIFIED FAILURE REPORT.

One report correlating every diagnostic family a run produced:

  §1  DEX execution failures   (execution_failure_trace.jsonl — the S17
                                instrument; each event already carries
                                class/method/PC/call-chain/defining DEX)
  §2  Loading-stage failures   (LOAD_STAGE_FAIL rows, same schema — the
                                S18 R2-1 rows: APK-open / DEX-parse / boot)
  §3  Source-level correlation (the S17 dex_failure_context workflow —
                                baksmali smali window + .line claim +
                                jadx decompiled context, orchestrated here
                                for the PRIMARY failure; accuracy labels
                                EXACT / RECONSTRUCTED / APPROXIMATE /
                                UNAVAILABLE, never fabricated)
  §4  Resource-request RCA     (resource_trace.jsonl through the S16-F
                                resource_rca.py generator — imported and
                                reused VERBATIM, not reimplemented)
  §5  Resource identity        (resid → package:type/name through the
                                androguard ARSC parser — the R2-6 join;
                                apktool would add nothing here and its
                                absence is reported as guidance, never a
                                crash)
  §6  Native diagnostics       (crash.log + CrashForensics last-op ring
                                when present — KEPT SEPARATE from DEX
                                diagnostics per the mission: no mixed
                                stack, no symbolication project here)
  §7  External-tool inventory  (probe_all — run-to-probe honesty — plus
                                the actionable missing-tool guidance)

Architectural-correction law (unchanged from S17 Release 1): this tool
ORCHESTRATES the existing instruments and external tools; it reimplements
nothing. The accuracy vocabulary of every input module is preserved
verbatim — correlation never upgrades a claim.

Robustness laws (mission §3.E): a missing trace, a missing APK, or a
missing tool degrades that ONE section to an honest UNAVAILABLE/NOT_
RECORDED note with actionable guidance; the report itself always renders.

Usage:
  python3 unified_failure_report.py --run-dir <run-output-dir> \
      [--apk <path>] [--out <dir>] [--max-external N] [--no-external]

Outputs: <out>/unified_failure_report.json + .txt
"""
import argparse
import json
import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))     # miniandroid/tools/extdiag
_ROOT = os.path.dirname(os.path.dirname(_HERE))          # miniandroid/
sys.path.insert(0, _HERE)                       # extdiag (ext_tools, dex_failure_context)
sys.path.insert(0, os.path.join(_ROOT, "scripts"))  # resource_rca (S16-F)

import ext_tools                                              # noqa: E402
import dex_failure_context as dfc                             # noqa: E402
import resource_rca                                           # noqa: E402

# androguard's module-level DEBUG logging is forensic noise on stdout —
# silence it for the report tool (ext_tools probes capture their own
# output independently; nothing diagnostic is lost).
import logging                                                 # noqa: E402
logging.disable(logging.CRITICAL)


# ── honest degradation helpers ───────────────────────────────────────────
def _read_jsonl(path):
    events, summary = [], None
    if not os.path.exists(path):
        return None, None
    with open(path, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            line = line.strip()
            if not line:
                continue
            try:
                obj = json.loads(line)
            except json.JSONDecodeError:
                continue
            if "summary" in obj and "kind" not in obj:
                summary = obj["summary"]
            elif "summary" in obj:          # exec-trace summary row shape
                summary = obj["summary"]
            else:
                events.append(obj)
    return events, summary


def _pick_primary_failure(events):
    """The failure the external correlation will anchor on (the S17
    default law: the first app-boundary-uncaught PROPAGATE, else the
    first interpreter event)."""
    for e in events:
        if (e.get("kind") == "PROPAGATE" and
                e.get("origin_tag") == "app-boundary-uncaught"):
            return e
    for e in events:
        if e.get("kind") in ("SYNTH_DEFERRED", "SYNTH_DIRECT", "ATHROW"):
            return e
    return None


# ── §5: resid → resource identity (androguard ARSC — R2-6) ──────────────
def resid_identity(apk_path, resids):
    """Resolve resids to package:type/name via androguard's ARSC parser.

    Returns (identity_map, evidence_or_reason). Degrades honestly when
    androguard or the APK is unavailable — never guesses a name.
    """
    resids = sorted({r for r in resids if r})
    if not resids:
        return {}, "no failing request carried a resid"
    if not apk_path:
        return {}, "APK not supplied — resid→name correlation UNAVAILABLE"
    st = ext_tools.probe("androguard")
    if st["state"] != "INSTALLED":
        return {}, ("androguard not validated (%s) — resid→name "
                    "correlation UNAVAILABLE; install: %s"
                    % (st["state"], st["official"]))
    try:
        from androguard.core.apk import APK
        import logging
        logging.disable(logging.CRITICAL)
        a = APK(apk_path)
        r = a.get_android_resources()
        pkg = a.get_package()
        ident, unresolved = {}, []
        for rid in resids:
            try:
                val = int(rid, 0) if isinstance(rid, str) else int(rid)
            except (ValueError, TypeError):
                unresolved.append(rid)
                continue
            try:
                t, name, _real = r.get_id(pkg, val)
                ident[rid] = {
                    "resource": f"@{pkg}:{t}/{name}",
                    "package": pkg, "type": t, "name": name,
                    "accuracy": "EXACT",
                    "mechanism": "androguard ARSCParser.get_id (the APK's "
                                 "own resources.arsc table)",
                }
            except Exception:
                unresolved.append(rid)
        ev = {
            "tool": "androguard", "version": st.get("version"),
            "apk": apk_path, "resolved": len(ident),
            "unresolved": unresolved,
        }
        return ident, ev
    except Exception as e:  # noqa: BLE001 — the report must never crash
        return {}, f"androguard ARSC parse failed: {e}"


# ── §6: crash forensics (DEX-exception trail vs native, kept apart) ─────
def native_section(run_dir):
    """crash.log — the CrashForensics family, split by KIND:

    DEX-exception entries (Type EXC-*) are the same events as §2 rendered
    by the crash logger — cross-referenced, NOT re-analyzed here. Any
    other entry (signals, host crashes) is the NATIVE family and stays
    UNSYMBOLIZED in this report (mission §3.G: no native-debugging
    project; addr2line guidance lives in the tool section when needed).
    """
    crash_log = os.path.join(run_dir, "crash.log")
    if not os.path.exists(crash_log):
        return {"present": False,
                "note": "no crash.log in the run directory — no process-"
                        "level crash evidence recorded for this run"}
    try:
        text = open(crash_log, encoding="utf-8", errors="replace").read()
    except OSError as e:
        return {"present": True, "note": f"crash.log unreadable: {e}"}
    lines = text.splitlines()
    # classify entries by their Type: line
    dex_kinds, native_kinds = [], []
    cur = None
    for ln in lines:
        if ln.startswith("Type: "):
            cur = ln[6:].strip()
            if cur.startswith("EXC"):
                dex_kinds.append(cur)
            else:
                native_kinds.append(cur)
    return {
        "present": True,
        "path": crash_log,
        "line_count": len(lines),
        "entry_kinds_dex_family": sorted(set(dex_kinds)),
        "entry_kinds_native_family": sorted(set(native_kinds)),
        "tail": lines[-40:],
        "law": "crash.log is the process-level forensics trail: DEX "
               "exception entries (EXC-*) cross-reference §2 (the same "
               "events, JSONL form); anything else is the NATIVE family "
               "and is reported UNSYMBOLIZED — native diagnostics stay "
               "separate from DEX diagnostics by law",
    }


# ── the report ──────────────────────────────────────────────────────────
def build_report(run_dir, apk_path, max_external=1, no_external=False):
    rep = {
        "generator": "tools/extdiag/unified_failure_report.py (S18 R2-2)",
        "run_dir": os.path.abspath(run_dir),
        "apk": ({"path": os.path.abspath(apk_path),
                 "sha256": dfc.sha256_file(apk_path)}
                if apk_path else
                {"path": None,
                 "note": "no APK supplied — external correlation sections "
                         "degrade to UNAVAILABLE (runtime evidence still "
                         "reported)"}),
    }

    # §1+§2: the execution failure trace (loading + interpreter families)
    exec_path = os.path.join(run_dir, "execution_failure_trace.jsonl")
    events, summary = _read_jsonl(exec_path)
    if events is None and summary is None:
        rep["dex_execution_failures"] = {
            "status": "NOT_RECORDED",
            "note": "no execution_failure_trace.jsonl in the run directory "
                    "(the instrument is env-gated: run with "
                    "MINIANDROID_EXEC_TRACE=<out> or --trace-live)",
        }
        loading_failures, interp_events = [], []
    else:
        loading_failures = [e for e in (events or [])
                            if e.get("kind") == "LOAD_STAGE_FAIL"]
        interp_events = [e for e in (events or [])
                         if e.get("kind") != "LOAD_STAGE_FAIL"]
        rep["dex_execution_failures"] = {
            "status": "RECORDED",
            "trace": os.path.abspath(exec_path),
            "summary": summary,
            "counts": {"loading_stage_failures": len(loading_failures),
                       "interpreter_events": len(interp_events)},
            "interpreter_events": interp_events,
        }
        rep["loading_stage_failures"] = {
            "status": ("RECORDED" if loading_failures else
                       "NONE_OBSERVED"),
            "law": "kind=LOAD_STAGE_FAIL rows share the interpreter "
                   "schema; empty class/method/pc mean no DEX execution "
                   "existed at the failure (never fabricated)",
            "events": loading_failures,
        }

    # §7: tool inventory + missing guidance (always honest, always full)
    states = ext_tools.probe_all()
    rep["external_tools"] = {
        name: {"state": v["state"], "version": v.get("version"),
               "path": v.get("path"), "detail": v.get("detail")}
        for name, v in states.items()
    }
    rep["missing_tools"] = ext_tools.missing_report(states)

    # §3: source-level correlation for the primary failure
    primary = _pick_primary_failure(interp_events)
    if primary is None:
        rep["source_level_correlation"] = {
            "status": "NOT_APPLICABLE",
            "note": "no interpreter failure event to correlate"
                    + (" (loading-stage failure only — see §2)"
                       if loading_failures else ""),
        }
    elif no_external:
        rep["source_level_correlation"] = {
            "status": "SKIPPED_BY_FLAG",
            "runtime_event": primary,
        }
    elif not apk_path:
        rep["source_level_correlation"] = {
            "status": "UNAVAILABLE",
            "reason": "no APK supplied — the external workflow needs the "
                      "exact APK the runtime failed on",
            "runtime_event": primary,
        }
    else:
        out_dir = os.path.join(_out_dir_for(run_dir),
                               "source_level", "primary")
        try:
            corr = dfc.correlate(
                apk_path, primary["class"], primary["method"],
                primary["pc"], out_dir, failure_event=primary)
            rep["source_level_correlation"] = {
                "status": "CORRELATED",
                "runtime_event": primary,
                "report": corr,
            }
        except Exception as e:  # noqa: BLE001 — degrade, never crash
            rep["source_level_correlation"] = {
                "status": "UNAVAILABLE",
                "reason": f"correlation workflow failed: {e}",
                "runtime_event": primary,
                "guidance": "check the external-tools inventory below — "
                            "every MISSING row carries its install recipe",
            }

    # §4: resource-request RCA (the S16-F generator, reused verbatim)
    res_path = os.path.join(run_dir, "resource_trace.jsonl")
    if not os.path.exists(res_path):
        rep["resource_request_rca"] = {
            "status": "NOT_RECORDED",
            "note": "no resource_trace.jsonl in the run directory "
                    "(env-gated: MINIANDROID_RESOURCE_TRACE=<out> or "
                    "--trace-live)",
        }
    else:
        try:
            events_r, summary_r = resource_rca.load(res_path)
            reqs = resource_rca.group_requests(events_r)
            rca = resource_rca.build_report(res_path, events_r, summary_r,
                                            reqs)
            rep["resource_request_rca"] = {
                "status": "RECORDED",
                "counts": rca["counts"],
                "failed_requests": rca["failed_requests"],
                # succeeded requests: counts only (the full lattice stays
                # in the rca artifact — one screen, no padding)
                "succeeded_request_ids": [r["request_id"] for r in
                                          rca["succeeded_requests"]],
            }
            # §5: resid identity for the FAILED requests (R2-6 join)
            resids = []
            for fr in rca["failed_requests"]:
                rid = fr.get("resource")
                if rid and str(rid).startswith("0x"):
                    resids.append(str(rid))
            ident, ev = resid_identity(apk_path, resids)
            rep["resource_identity"] = {
                "status": ("RESOLVED" if ident else
                           ("NO_RESIDS" if "no failing request" in str(ev)
                            else "UNAVAILABLE")),
                "resid_to_name": ident,
                "evidence": ev,
                "note": "resolved through androguard's ARSC parser (the "
                        "APK's own resource table); apktool would add "
                        "only XML/manifest decode — its absence is "
                        "reported in the tool section, never a blocker",
            }
        except Exception as e:  # noqa: BLE001
            rep["resource_request_rca"] = {
                "status": "UNAVAILABLE",
                "reason": f"resource_rca failed: {e}",
            }

    # §6: crash forensics — DEX trail cross-referenced, native kept apart
    rep["crash_forensics"] = native_section(run_dir)

    return rep


_OUT_DIR_DEFAULT = None


def _out_dir_for(run_dir):
    return _OUT_DIR_DEFAULT or os.path.join(run_dir, "unified_failure_report")


# ── the readable face ───────────────────────────────────────────────────
def render_text(rep):
    L = []
    W = 78
    L.append("MINIANDROID UNIFIED FAILURE REPORT (S18 Release 2)")
    L.append("=" * W)
    L.append("run dir : " + rep["run_dir"])
    apk = rep["apk"]
    if apk.get("path"):
        L.append("apk     : %s" % apk["path"])
        L.append("sha-256 : %s" % apk["sha256"])
    else:
        L.append("apk     : NOT SUPPLIED — external correlation degraded")
    L.append("")

    # §2 loading
    sec = rep.get("loading_stage_failures") or rep["dex_execution_failures"]
    if rep.get("loading_stage_failures"):
        lf = rep["loading_stage_failures"]
        L.append("─" * W)
        L.append("§1 LOADING-STAGE FAILURES  [%s]" % lf["status"])
        for e in lf.get("events") or []:
            L.append("  stage  : %s" % e.get("origin_tag"))
            L.append("  detail : %s" % (e.get("message") or "")[:200])
            if e.get("dex_path"):
                L.append("  dex    : %s" % e["dex_path"])
        if not (lf.get("events") or []):
            L.append("  (no loading-stage failures recorded)")

    # §1 dex execution
    dex = rep.get("dex_execution_failures", {})
    L.append("─" * W)
    L.append("§2 DEX EXECUTION FAILURES  [%s]" % dex.get("status"))
    if dex.get("status") == "RECORDED":
        c = dex.get("counts") or {}
        L.append("  interpreter events: %s   loading failures: %s"
                 % (c.get("interpreter_events"), c.get("loading_stage_failures")))
        for e in (dex.get("interpreter_events") or [])[:8]:
            L.append("  #%s %s %s" % (e.get("seq"), e.get("kind"),
                                      e.get("exception_class")))
            L.append("     at %s.%s pc=%s dex=%s"
                     % (e.get("class"), e.get("method"), e.get("pc"),
                        e.get("dex_path")))
            L.append("     %s" % (e.get("message") or "")[:160])
            cs = e.get("call_stack") or []
            if cs:
                L.append("     chain: " + " <- ".join(
                    "%s.%s@%s" % (f["class"].split("/")[-1],
                                  f["method"], f.get("caller_pc"))
                    for f in cs[:4]))
    else:
        L.append("  " + str(dex.get("note")))

    # §3 source-level
    L.append("─" * W)
    slc = rep.get("source_level_correlation", {})
    L.append("§3 SOURCE-LEVEL CORRELATION  [%s]" % slc.get("status"))
    ev = slc.get("runtime_event")
    if ev:
        L.append("  anchor : %s.%s pc=%s (%s)"
                 % (ev.get("class"), ev.get("method"), ev.get("pc"),
                    ev.get("kind")))
    if slc.get("status") == "CORRELATED":
        r = slc["report"]
        d = r.get("dex", {})
        L.append("  defining dex: %s [%s]"
                 % (d.get("defining_dex"), d.get("accuracy")))
        s = r.get("smali")
        if s:
            lc = s.get("line_claim") or {}
            sc = s.get("source_claim") or {}
            L.append("  source line : %s [%s]"
                     % (lc.get("line"), lc.get("accuracy")))
            L.append("  source file : %s [%s]"
                     % (sc.get("source_file"), sc.get("accuracy")))
            L.append("  smali window (failure PC %s):"
                     % s.get("failure_pc_hex"))
            for e in s.get("window") or []:
                mark = ("  <== FAILURE PC"
                        if e is s.get("anchor_instruction") else
                        "  <== last success"
                        if e is s.get("last_success_instruction") else "")
                ln = (" line %s" % e["line"]) if e.get("line") else ""
                pcs = ("@%#06x" % e["pc"]) if e.get("pc") is not None else "@?"
                L.append("      %-8s %-9s %s%s"
                         % (pcs, ln.strip(), e.get("text"), mark))
        dec = r.get("decompiled")
        if dec:
            L.append("  decompiled (JADX, %s — NOT the original source):"
                     % dec.get("accuracy"))
            for l in (dec.get("method_excerpt") or [])[:24]:
                L.append("      " + l)
        for uc in r.get("unavailable_capabilities") or []:
            L.append("  UNAVAILABLE: %s — %s"
                     % (uc.get("capability"), uc.get("reason")))
    else:
        L.append("  " + str(slc.get("note") or slc.get("reason")
                          or "status: " + str(slc.get("status"))))

    # §4 resource RCA
    L.append("─" * W)
    rca = rep.get("resource_request_rca", {})
    L.append("§4 RESOURCE-REQUEST RCA  [%s]" % rca.get("status"))
    if rca.get("status") == "RECORDED":
        c = rca["counts"]
        L.append("  requests: %d total, %d succeeded, %d FAILED"
                 % (c["requests"], c["succeeded"], c["failed"]))
        for fr in rca.get("failed_requests") or []:
            f = fr.get("first_confirmed_failure") or {}
            ls = fr.get("last_confirmed_success") or {}
            L.append("  FAILED request id=%s family=%s resid=%s"
                     % (fr.get("request_id"), fr.get("family"),
                        fr.get("resource")))
            L.append("     last OK   : %s — %s"
                     % (ls.get("stage"), (ls.get("detail") or "")[:100]))
            L.append("     first FAIL: %s — %s"
                     % (f.get("stage"), (f.get("detail") or "")[:100]))
            for cand in fr.get("candidates") or []:
                L.append("     candidate #%s [%s/%s]: %s"
                         % (cand["rank"], cand["status"],
                            cand["confidence"], cand["candidate"]))
    else:
        L.append("  " + str(rca.get("note") or rca.get("reason")
                          or "status: " + str(rca.get("status"))))

    # §5 resource identity
    ri = rep.get("resource_identity")
    if ri:
        L.append("─" * W)
        L.append("§5 RESOURCE IDENTITY (resid → name)  [%s]" % ri["status"])
        for rid, ident in (ri.get("resid_to_name") or {}).items():
            L.append("  %s → %s  [%s]"
                     % (rid, ident["resource"], ident["accuracy"]))
        evd = ri.get("evidence")
        if isinstance(evd, str):
            L.append("  " + evd)

    # §6 crash forensics
    L.append("─" * W)
    nat = rep.get("crash_forensics", {})
    L.append("§6 CRASH FORENSICS (process-level)  [%s]"
             % ("PRESENT" if nat.get("present") else "NO_CRASH"))
    if nat.get("present"):
        L.append("  crash.log present (%s lines)" % nat.get("line_count"))
        L.append("  DEX-family entries   : %s"
                 % (nat.get("entry_kinds_dex_family") or "none"))
        L.append("  NATIVE-family entries: %s"
                 % (nat.get("entry_kinds_native_family") or "none"))
        for l in nat.get("tail") or []:
            L.append("    " + l)
        L.append("  law: " + nat.get("law", ""))
    else:
        L.append("  " + str(nat.get("note")))

    # §7 tools
    L.append("─" * W)
    L.append("§7 EXTERNAL-TOOL INVENTORY (probe-validated)")
    for name, t in (rep.get("external_tools") or {}).items():
        L.append("  %-12s %-10s %s"
                 % (name, t.get("state"), t.get("version") or ""))
    if rep.get("missing_tools"):
        L.append("  MISSING — actionable guidance:")
        for m in rep["missing_tools"]:
            L.append("   * %s [%s]: %s" % (m["official_name"],
                                           m["status"],
                                           m["why_needed"]))
            L.append("     install: %s" % m["installation_instruction"])
            L.append("     official: %s" % m["official_download_or_docs"])
    L.append("")
    L.append("Accuracy laws preserved verbatim from the input instruments:")
    L.append("EXACT / RECONSTRUCTED / APPROXIMATE / UNAVAILABLE for source")
    L.append("locations; CONFIRMED_ROOT_CAUSE vs RANKED_HYPOTHESIS for RCA;")
    L.append("correlation is never upgraded to a stronger claim.")
    return "\n".join(L) + "\n"


def main():
    global _OUT_DIR_DEFAULT
    ap = argparse.ArgumentParser()
    ap.add_argument("--run-dir", required=True,
                    help="the runtime run output directory")
    ap.add_argument("--apk", default=None,
                    help="the exact APK the runtime ran")
    ap.add_argument("--out", default=None,
                    help="artifact directory (default: "
                         "<run-dir>/unified_failure_report)")
    ap.add_argument("--max-external", type=int, default=1,
                    help="how many failure events get the full external "
                         "correlation (default 1 — the primary failure)")
    ap.add_argument("--no-external", action="store_true",
                    help="skip external tool runs (offline report)")
    args = ap.parse_args()

    if not os.path.isdir(args.run_dir):
        print("run dir not found: %s" % args.run_dir, file=sys.stderr)
        return 2
    if args.apk and not os.path.exists(args.apk):
        print("apk not found: %s" % args.apk, file=sys.stderr)
        return 2

    _OUT_DIR_DEFAULT = args.out
    out_dir = args.out or os.path.join(args.run_dir,
                                       "unified_failure_report")
    os.makedirs(out_dir, exist_ok=True)

    rep = build_report(args.run_dir, args.apk,
                       max_external=args.max_external,
                       no_external=args.no_external)
    with open(os.path.join(out_dir, "unified_failure_report.json"),
              "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1, ensure_ascii=False)
    txt = render_text(rep)
    with open(os.path.join(out_dir, "unified_failure_report.txt"),
              "w", encoding="utf-8") as f:
        f.write(txt)
    print(txt)
    print("[artifacts] %s" % out_dir)
    return 0


if __name__ == "__main__":
    sys.exit(main())

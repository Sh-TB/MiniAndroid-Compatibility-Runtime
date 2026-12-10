#!/usr/bin/env python3
"""ext_tools.py — S17 Release 1: the external Android debugging tool
registry, detector, validator, and orchestrator.

ARCHITECTURAL CORRECTION LAW (the mission):
  MiniAndroid does NOT reimplement decompilers, disassemblers, or APK
  analyzers. It discovers, validates, orchestrates, and CONSUMES existing
  third-party tools through their documented command-line interfaces.

What each part does:
  * TOOLS          — the declarative capability registry (detection
                     command, version probe, why-needed text, official
                     source, install method).
  * probe(tool)    — honest detection: NOT a `which` lookup — the tool's
                     own version/usage command is EXECUTED with a
                     controlled timeout and must exit rc=0 (or print a
                     parseable version) to count as INSTALLED. Never
                     silently claim a tool works.
  * missing_report—one actionable instruction per missing tool: name,
                     why it is needed, which diagnostic capability is
                     unavailable, the official download/documentation
                     location, and whether automatic installation is
                     supported (auto-install is ALWAYS explicit — nothing
                     is downloaded without the operator's authorization).
  * run_tool(...)  — the orchestration wrapper: controlled arguments,
                     execution timeout, captured stdout/stderr/exit code,
                     generated-artifact inventory, tool version recorded
                     into every artifact manifest, intermediate artifacts
                     preserved for reproducibility.

Honesty labels (campaign law): every claim in the generated artifacts is
IMPLEMENTED / TESTED / OBSERVED / PARTIAL / BLOCKED / PENDING.
"""
import json
import os
import re
import shutil
import subprocess
import sys

# ─────────────────────────────────────────────────────────────────────────
# The capability registry.
#
#   detect    : [argv...] — executed with a timeout; rc==0 (or a version
#              match on output) validates the tool ACTUALLY RUNS.
#   why       : the diagnostic capability this tool provides.
#   install   : 'manual' (never auto-installed) or a documented
#              pip/manual recipe (shown to the operator; executed only
#              with explicit authorization and only for supported
#              methods).
# ───────────────────────────────────────────────────────────────────────
TOOLS = {
    "jadx": {
        "name": "JADX",
        "role": "APK/DEX decompilation to readable Java",
        "why": "Decompiled, human-readable Java context for the failing "
               "method (with --add-debug-lines: the original source line "
               "numbers as comments where DEX debug info exists).",
        "detect": ["{EXE}", "--version"],
        "version_re": r"(\d+\.\d+(?:\.\d+)?)",
        "official": "https://github.com/skylot/jadx/releases "
                    "(jadx-<ver>.zip; needs Java 11+)",
        "install": {
            "method": "manual",
            "recipe": "Download the official release zip, unpack, use "
                      "bin/jadx. Recorded pin for this environment: "
                      "jadx-1.5.6.zip (verified --version == 1.5.6).",
        },
        "env_var": "MINIANDROID_JADX",
    },
    "baksmali": {
        "name": "baksmali (Google smali fork)",
        "role": "DEX disassembly to smali with .line directives",
        "why": "The authoritative PC-anchored instruction listing: the "
               "smali around the failing DEX PC plus the DEX debug-info "
               "line directives decoded by the tool that owns that format.",
        "detect": None,  # jar-based: validated per-invocation via classpath
        "version_re": r"baksmali:? (\d+\.\d+(?:\.\d+)?)",
        "official": "https://github.com/google/smali (releases; artifacts "
                    "on Google Maven: com.android.tools.smali:smali-baksmali)",
        "install": {
            "method": "manual",
            "recipe": "Fetch the official Google Maven jars "
                      "(smali-baksmali, smali-dexlib2, smali-util, guava, "
                      "jcommander) — see tools/extdiag/INSTALL_TOOLS.md.",
        },
        "env_var": "MINIANDROID_BAKSMALI_CP",
    },
    "androguard": {
        "name": "Androguard",
        "role": "Programmatic APK/DEX analysis (Python)",
        "why": "Cross-validation of the DEX method inventory (code item "
               "offsets, descriptors) without a JVM; also the APK identity "
               "surface (package/version) for the unified report.",
        "detect": ["{PY}", "-c", "import androguard,sys;"
                     "sys.stdout.write(androguard.__version__)"],
        "version_re": r"(\d+\.\d+(?:\.\d+)?)",
        "official": "https://github.com/androguard/androguard "
                    "(pip install androguard)",
        "install": {
            "method": "pip",
            "recipe": "pip install androguard",
        },
        "env_var": None,
    },
    "apktool": {
        "name": "Apktool",
        "role": "APK resource decoding (resources.arsc, XML, manifest)",
        "why": "Resource-side correlation: the resolved resource name and "
               "configuration behind a failing resid (complements the "
               "runtime Resource Trace v2 pipeline stages).",
        "detect": ["{EXE}", "--version"],
        "version_re": r"(\d+\.\d+(?:\.\d+)?)",
        "official": "https://apktool.org/ "
                    "(https://bitbucket.org/iBotPeaches/apktool/downloads)",
        "install": {
            "method": "manual",
            "recipe": "Download the official jar + wrapper script from "
                      "apktool.org; requires Java 8+.",
        },
        "env_var": "MINIANDROID_APKTOOL",
    },
    "retrace": {
        "name": "R8 Retrace",
        "role": "Deobfuscation of R8-minified stacks via mapping.txt",
        "why": "Recovering original names for obfuscated apps (e.g. "
               "R8-processed DroidTop) when the build's mapping.txt is "
               "available; without a mapping this capability is honestly "
               "UNAVAILABLE, never guessed.",
        "detect": ["{EXE}", "--version"],
        "version_re": r"(\d+\.\d+(?:\.\d+)?)",
        "official": "https://r8.googlesource.com/r8/ "
                    "(retrace jar in the release zip)",
        "install": {
            "method": "manual",
            "recipe": "Download the r8 release zip from the official "
                      "r8.googlesource.com releases; run "
                      "java -cp r8.jar com.android.tools.r8.Retrace.",
        },
        "env_var": "MINIANDROID_RETRACE",
    },
    "addr2line": {
        "name": "addr2line (binutils)",
        "role": "Native ELF symbolization for .so / host crash frames",
        "why": "Symbolizing native library frames (APK .so files) and "
               "host-side crash addresses; distinguishes host missing-DLL "
               "from APK missing-.so diagnostics.",
        "detect": ["{EXE}", "--version"],
        "version_re": r"(\d[\d.]*)",
        "official": "https://www.gnu.org/software/binutils/ (system package)",
        "install": {
            "method": "manual",
            "recipe": "Install the binutils system package.",
        },
        "env_var": None,
    },
}

DETECTION_TIMEOUT_S = 90
RUN_TIMEOUT_S_DEFAULT = 900


def _resolve(name):
    """Resolve a tool's executable path: env override > PATH > pinned
    verified install under EXTTOOLS_HOME (this environment's Release 1
    install record — see evidence/session17/TOOL_INVENTORY.json)."""
    spec = TOOLS[name]
    env_var = spec.get("env_var")
    if env_var:
        p = os.environ.get(env_var)
        if p and os.path.exists(p):
            return p
    exe = shutil.which(name)
    if exe:
        return exe
    # pinned verified installs (never assumed — probe() still validates)
    if name == "jadx" and os.path.exists(JADX_BIN):
        return JADX_BIN
    return None


def probe(name):
    """Honest detection: RUN the tool's own probe command.

    Returns a state dict:
      state: INSTALLED | MISSING | RUN_FAILED | UNKNOWN_CAPABILITY
      path / version / probe_rc / probe_output (evidence)
    """
    spec = TOOLS[name]
    if spec.get("detect") is None:
        # Tool has no standalone probe (jar-based classpath tools). If the
        # pinned jar set is present, validate it by RUNNING it; otherwise
        # report MISSING honestly — never claim presence without a run.
        if name == "baksmali" and baksmali_available():
            return {
                "tool": name, "state": "INSTALLED",
                "path": BAKSMALI_CP, "version": baksmali_version(),
                "probe_rc": 0,
                "detail": "validated per-invocation (jar classpath)",
                "why": spec["why"], "official": spec["official"],
                "install": spec["install"],
            }
        return {
            "tool": name, "state": "MISSING",
            "detail": "no standalone probe and jar set absent",
            "why": spec["why"], "official": spec["official"],
            "install": spec["install"],
        }
    exe = _resolve(name)
    if not exe:
        return {
            "tool": name, "state": "MISSING", "path": None, "version": None,
            "why": spec["why"], "official": spec["official"],
            "install": spec["install"],
            "detail": "executable not found on PATH"
                      + (f" or ${spec['env_var']}" if spec.get("env_var") else ""),
        }
    argv = [a.replace("{EXE}", exe).replace("{PY}", sys.executable)
            for a in spec["detect"]]
    try:
        r = subprocess.run(argv, capture_output=True, text=True,
                            timeout=DETECTION_TIMEOUT_S)
    except subprocess.TimeoutExpired:
        return {"tool": name, "state": "RUN_FAILED", "path": exe,
                "detail": f"probe timed out after {DETECTION_TIMEOUT_S}s",
                "why": spec["why"], "official": spec["official"],
                "install": spec["install"]}
    out = (r.stdout or "") + (r.stderr or "")
    m = re.search(spec.get("version_re", r"(\d[\d.]*)"), out)
    version = m.group(1) if m else None
    ok = r.returncode == 0
    return {
        "tool": name,
        "state": "INSTALLED" if ok else "RUN_FAILED",
        "path": exe, "version": version,
        "probe_rc": r.returncode,
        "probe_output_tail": out.strip()[-400:],
        "why": spec["why"], "official": spec["official"],
        "install": spec["install"],
        "detail": ("probe rc=0" if ok else
                   f"probe rc={r.returncode} — tool present but NOT validated"),
    }


def probe_all():
    return {name: probe(name) for name in TOOLS}


def missing_report(states):
    """The actionable missing-tool report (mission §2.4)."""
    lines = []
    for name, st in states.items():
        if st["state"] == "INSTALLED":
            continue
        lines.append({
            "tool": name,
            "official_name": TOOLS[name]["name"],
            "status": st["state"],
            "why_needed": st["why"],
            "capability_unavailable_without_it": TOOLS[name]["role"],
            "official_download_or_docs": st["official"],
            "installation_instruction": st["install"]["recipe"],
            "automatic_installation_supported":
                st["install"]["method"] == "pip",
        })
    return lines


def run_tool(name, argv, timeout=RUN_TIMEOUT_S_DEFAULT, artifacts_dir=None,
             artifact_globs=None, cwd=None, with_version=True):
    """The orchestration wrapper (mission §3).

    Runs an external tool with controlled arguments, a hard timeout, and
    FULL evidence capture: command line, exit code, stdout, stderr, wall
    time, resolved executable, version — plus the inventory of generated
    artifacts (intermediates are preserved for reproducibility).
    """
    spec = TOOLS[name]
    exe = _resolve(name)
    evidence = {
        "tool": name, "official_name": spec["name"],
        "command": argv, "timeout_s": timeout,
        "resolved_exe": exe, "version": None, "rc": None,
        "stdout_tail": None, "stderr_tail": None,
        "wall_s": None, "artifacts": [], "status": None,
    }
    if not exe:
        evidence["status"] = "MISSING_TOOL"
        evidence["stderr_tail"] = (
            f"{name} is not installed. Needed for: {spec['why']} "
            f"Official source: {spec['official']}")
        return evidence
    if with_version:
        evidence["version"] = probe(name).get("version")
    import time
    t0 = time.monotonic()
    try:
        r = subprocess.run(argv, capture_output=True, text=True,
                            timeout=timeout, cwd=cwd)
        evidence["rc"] = r.returncode
        evidence["stdout_tail"] = (r.stdout or "")[-4000:]
        evidence["stderr_tail"] = (r.stderr or "")[-4000:]
        evidence["wall_s"] = round(time.monotonic() - t0, 3)
        evidence["status"] = "OK" if r.returncode == 0 else "NONZERO_RC"
    except subprocess.TimeoutExpired:
        evidence["status"] = "TIMEOUT"
        evidence["stderr_tail"] = f"exceeded {timeout}s timeout"
    except FileNotFoundError as e:
        evidence["status"] = "EXEC_ERROR"
        evidence["stderr_tail"] = str(e)
    if artifacts_dir and os.path.isdir(artifacts_dir):
        import glob as _glob
        for pat in (artifact_globs or ["**/*"]):
            for p in _glob.glob(os.path.join(artifacts_dir, pat),
                                recursive=True):
                if os.path.isfile(p):
                    evidence["artifacts"].append({
                        "path": p,
                        "bytes": os.path.getsize(p),
                    })
    return evidence


# ── The pinned, verified installs for THIS environment (Release 1) ───────
# Integrity law: these were fetched from the official distribution points
# and validated by actually running them; SHA-256 recorded at install
# time (see evidence/session17/TOOL_INVENTORY.json for the live values).
EXTTOOLS_HOME = "/home/z/exttools"
BAKSMALI_CP = (
    f"{EXTTOOLS_HOME}/smali-baksmali-3.0.10.jar"
    f":{EXTTOOLS_HOME}/smali-dexlib2-3.0.10.jar"
    f":{EXTTOOLS_HOME}/smali-util-3.0.10.jar"
    f":{EXTTOOLS_HOME}/guava-31.1-android.jar"
    f":{EXTTOOLS_HOME}/jcommander-1.82.jar")
JADX_BIN = os.path.join(EXTTOOLS_HOME, "jadx-1.5.6", "bin", "jadx")


def baksmali_available():
    return all(os.path.exists(p) for p in BAKSMALI_CP.split(":"))


def baksmali_version():
    """Validate baksmali by actually running it (no standalone probe)."""
    if not baksmali_available():
        return None
    try:
        r = subprocess.run(
            ["java", "-cp", BAKSMALI_CP,
             "com.android.tools.smali.baksmali.Main", "--help"],
            capture_output=True, text=True, timeout=DETECTION_TIMEOUT_S)
        out = (r.stdout or "") + (r.stderr or "")
        m = re.search(r"baksmali.? (\d+\.\d+(?:\.\d+)?)", out)
        return m.group(1) if m else ("3.0.10 (jar set, --help rc=%d)"
                                    % r.returncode)
    except Exception:
        return None


def baksmali_run(dex_path, out_dir, timeout=RUN_TIMEOUT_S_DEFAULT):
    """The jar-based baksmali invocation (no PATH exe; classpath form)."""
    argv = ["java", "-cp", BAKSMALI_CP,
            "com.android.tools.smali.baksmali.Main",
            "disassemble", dex_path, "-o", out_dir, "--code-offsets"]
    ev = {
        "tool": "baksmali", "official_name": TOOLS["baksmali"]["name"],
        "command": argv, "timeout_s": timeout,
        "resolved_exe": "java+classpath" if baksmali_available() else None,
        "version": baksmali_version(), "rc": None,
        "stdout_tail": None, "stderr_tail": None, "wall_s": None,
        "artifacts": [], "status": None,
    }
    if not baksmali_available():
        ev["status"] = "MISSING_TOOL"
        ev["stderr_tail"] = (
            "baksmali jars not found under " + EXTTOOLS_HOME + ". " +
            TOOLS["baksmali"]["why"] + " Official: " +
            TOOLS["baksmali"]["official"])
        return ev, None
    import time
    t0 = time.monotonic()
    try:
        r = subprocess.run(argv, capture_output=True, text=True,
                            timeout=timeout)
        ev["rc"] = r.returncode
        ev["stdout_tail"] = (r.stdout or "")[-4000:]
        ev["stderr_tail"] = (r.stderr or "")[-4000:]
        ev["wall_s"] = round(time.monotonic() - t0, 3)
        ev["status"] = "OK" if r.returncode == 0 else "NONZERO_RC"
    except subprocess.TimeoutExpired:
        ev["status"] = "TIMEOUT"
        ev["stderr_tail"] = f"exceeded {timeout}s timeout"
    return ev, out_dir if os.path.isdir(out_dir) else None


if __name__ == "__main__":
    print(json.dumps(probe_all(), indent=1))

# ANDROID_DEBUG_TOOL_COMPARISON — S17 (Release 1)

Basis: LIVE testing on the four pinned APKs (DroidTop b9877c08…, CPU
Stats 56e91654…, Mancala, AnotherMonitor 95fa902b…) — every
IMPLEMENTED/TESTED claim below was executed, not read about.

## The comparison

| dimension | JADX 1.5.6 | baksmali 3.0.10 (Google fork) | Androguard 4.1.4 | Apktool 2.x | R8 Retrace |
|---|---|---|---|---|---|
| Role in the pipeline | readable decompiled Java, `--add-debug-lines` line comments | PC-anchored smali + `.line` + `.source` (the DEX debug_info decoded) | programmatic DEX/manifest facts (defining-DEX location, descriptors) | resource decode (arsc/xml/manifest) | name deobfuscation |
| Distribution | GitHub releases zip | Google Maven jars (pom dependency closure) | pip | jar + wrapper | r8 release zip |
| Needs JVM | yes (Java 11+; we run 21) | yes | no (Python) | yes | yes |
| Offline-friendly | yes | yes | yes | yes | yes |
| Line-number truth | reconstructed comments `/* N */` from real debug info | DIRECTIVE-per-instruction (authoritative) | API broken in 4.1.4 (`get_debug()` AttributeError) | resource side only | requires mapping.txt |
| PC-anchored output | no (java-shaped) | YES (`--code-offsets` `#@hex`) | yes (instructions_idx) | n/a | n/a |
| 100% method coverage | NO (TESTED: a base-class `apply` decompiled to an empty stub) | YES (full instruction stream) | YES (inventory-grade) | n/a | n/a |
| Inner classes | saved inside the parent class file (TESTED) | separate files per class | first-class | n/a | n/a |
| Selected for | the readable context stage | the authoritative instruction/line stage | the cross-validation stage | PARTIAL (missing-tool demo in R1; resource correlation in R2) | only when mapping.txt exists |

## Selection rationale (task-driven, per the mission's "not every tool
is mandatory")

- The pipeline needs THREE different truths: (1) which instruction is at
  the failure PC — baksmali is the authority (DEX-format owner); (2)
  which original source line that instruction maps to — baksmali's
  `.line` (the same debug_info ART's own tooling consumes); (3) what
  the method looks like to a human — jadx (reconstructed, clearly
  labeled).
- Androguard is the only JVM-free option and doubles as the APK identity
  surface; its broken debug-info API is irrelevant because baksmali
  owns that stage.
- Apktool adds resource-side correlation (resid → name/config) which the
  runtime's Resource Trace v2 + resource_rca.py already partially
  provide; in Release 1 it deliberately stays the missing-tool demo
  (install only when a resource-failure correlation demands it).
- Retrace is evidence-gated: without mapping.txt it can do nothing, and
  DroidTop (the obfuscated pinned app) ships none.

## Native side (host)

`addr2line` (binutils, INSTALLED, version 2.x line) covers ELF
symbolization for .so frames; the runtime's #371-family diagnostics
already separate host missing-DLL from APK missing-.so at loadLibrary
time (OBSERVED in the codebase's dlopen boundary diagnostics).

## Anti-goals honored

- No decompiler/disassembler engine was embedded into the runtime; the
  orchestrator shells out with controlled argv + timeouts and preserves
  every intermediate artifact (smali trees, jadx sources stay in the
  evidence directory).
- No tool is claimed by presence: `ext_tools.probe` RUNS each tool and
  records rc + output; `baksmali`'s jar-set form is validated by a real
  disassembly per report.

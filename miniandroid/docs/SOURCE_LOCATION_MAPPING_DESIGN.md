# SOURCE_LOCATION_MAPPING_DESIGN — S17 (Release 1 shipped)

## 1. The pipeline (as BUILT — every stage is an external tool or an
existing runtime surface; zero native DEX-debug decoding)

```
runtime event (class, method, descriptor, DEX PC)
        │  execution_failure_trace.jsonl   [runtime, S17]
        ▼
defining DEX  ← androguard class scan (multidex-aware)   [EXACT]
        ▼
baksmali disassemble <dex> --code-offsets
        ├─ #@<hex> marker per instruction  → PC-anchored window ±6
        ├─ .line NNN directives             → PC → original source line
        └─ .source "File.java"              → original file name
        ▼
jadx --single-class <dotted> --add-debug-lines
        └─ /* NNN */ line comments in the decompiled method
           (chosen by the SAME line the smali claim produced —
            three-way correlation PC → .line → statement)
```

## 2. Accuracy classification (the mission's law — IMPLEMENTED)

| claim | source of truth | classification rules |
|---|---|---|
| source line | baksmali `.line` covering the failing instruction | **EXACT** when the runtime PC is an instruction start and a `.line` is in force; **APPROXIMATE** when the PC falls between instruction starts (nearest preceding anchor); **UNAVAILABLE** when the method carries no `.line` (DroidTop/R8) |
| source file | baksmali `.source` | **EXACT** when a real name; **UNAVAILABLE** when absent or R8's placeholder `SourceFile` (the placeholder law — a literal reading is never presented as a file identity) |
| decompiled statement | jadx output | always **RECONSTRUCTED** — the decompiled POSITION is never the original line; the original line rides in the `/* NNN */` comments |
| deobfuscated name (obfuscated apps) | R8 Retrace + mapping.txt | **UNAVAILABLE** without the mapping (never guessed; DroidTop evidence) |

Never-invent rule (mission §4): every claim carries its classification
in `failure_context.json`; `render_text` prints the mechanism next to
each claim.

## 3. Verified live cases (OBSERVED)

- AnotherMonitor, `NotificationCompat$BigTextStyle.apply`, pc=23:
  PC 0x17 = `invoke-virtual … bigText(…)` EXACT instruction-boundary
  match; `.line 2125` → line 2125 [EXACT]; `.source
  "NotificationCompat.java"` [EXACT]; jadx `/* 2125 */` statement
  contains the failing `.bigText(this.mBigText)` chain. The runtime's
  own NPE message names the same method the smali shows — the PC claim,
  the smali, and the message triangulate.
- DroidTop, `j/d.b`, pc=11: PC 0xb = `throw p0` EXACT; no `.line` →
  line UNAVAILABLE (correct); `.source "SourceFile"` → placeholder
  downgraded to UNAVAILABLE; jadx shows the reconstructed null-check
  helper body.

## 4. Multidex, obfuscation, Kotlin (mission §C requirements)

- Multidex: the androguard scan finds the DEFINING entry among all
  `classes*.dex` (EXACT); the runtime event's `dex_path` is currently
  the single DexReport path — for multidex apps the report's defining
  DEX comes from the scan (correct), and the runtime-side event does
  not yet carry the per-method DEX index (gap G-3, Release 2).
- Obfuscation: names are reported as they exist in the DEX (R8 names
  for DroidTop); retrace is offered but honestly UNAVAILABLE without
  mapping.txt. jadx's built-in deobfuscator is not trusted for
  identity claims (it renames for readability — that would violate the
  never-invent law); its output is only the RECONSTRUCTED context.
- Kotlin: source metadata beyond the DEX debug_info (Kotlin @Metadata)
  is not decoded in Release 1; the `.source` file names still carry
  real .kt names where the build kept them (TESTED on Mancala/CPU
  Stats' .line-rich DEXes: 306k/239k directives — those apps map
  cleanly; a 4-app validation matrix is the R2 item).

## 5. Why no native debug_info decoder (the architectural decision)

The DEX `debug_info_item` state machine (DBG_* opcodes, line/address
registers) is exactly the machinery baksmali already decodes and unit
tests against the whole ecosystem. Writing a second one inside
MiniAndroid would (a) duplicate a mature tool, (b) add runtime
attack-surface (hostile-DEX parsing) that currently lives safely
outside the process, and (c) violate the mission's core principle. The
ONLY piece that must live in the runtime is what the runtime alone
knows: the failing frame identity + PC + stack — which is precisely and
only what ExecutionFailureTrace records.

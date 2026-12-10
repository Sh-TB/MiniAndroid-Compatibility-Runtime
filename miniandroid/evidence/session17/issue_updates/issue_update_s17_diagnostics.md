## [S17 RELEASE 1] External-tool diagnostics — execution-failure trace + source-level correlation (evidence-backed)

**IMPLEMENTATION:** Architectural correction honored: the runtime now
DISCOVERS, VALIDATES, and ORCHESTRATES existing external tools (JADX
1.5.6, Google's smali-baksmali 3.0.10, Androguard 4.1.4 — official
releases, SHA-256-pinned in-repo) instead of reimplementing any of
them. New runtime surface is minimal by design:
`execution_failure_trace.h` (env-gated JSONL, the resource_trace.h v2
reliability laws) hooked at 4 exception sites in the live split TUs +
the dormant monolith mirror, recording failing frame identity, DEX PC,
exception type+message, handler outcome, DEX path, and a 12-frame
call-stack snapshot — failure-family only.

**TESTED (real pinned APKs, all evidence in-repo
`miniandroid/evidence/session17/`):**
- AnotherMonitor (debug info present): NPE at
  `NotificationCompat$BigTextStyle.apply` pc=23 — EXACT
  instruction-boundary match in baksmali `--code-offsets` smali;
  source line **2125 [EXACT]** via `.line`; `NotificationCompat.java
  [EXACT]` via `.source`; jadx `/* 2125 */` statement contains the
  failing `.bigText(...)` call (three-way PC → .line → statement
  correlation); last-success @0x15 vs first-failure @0x17; 5-frame
  call chain.
- DroidTop (R8-minified, stripped): `j/d.b` athrow pc=11 — EXACT PC
  match (`throw p0`); line/file UNAVAILABLE (honest fallback, the R8
  `.source "SourceFile"` placeholder downgraded, never fabricated);
  RECONSTRUCTED jadx context only.
- Reproducibility: 3/3 runs byte-identical
  (`df2a6c9a89bc38dc1ffcc2b7ebf679d11c39c180237895bb8e6b442d028d2f32`).
- NORMAL-mode overhead: **+0.18%** (noise band; 3× each arm).
- Tool honesty: every INSTALLED claim is probe-rc=0-verified (never
  presence); apktool + retrace MISSING with actionable install
  instructions (the live missing-tool demo).
- Regression: 76-test battery unchanged (the four known #769
  signatures, zero new failures — log in-repo).

**PRE-EXISTING DEFECT FOUND (not fixed, out of session scope):**
`MINIANDROID_GFX_PROVENANCE=1` (set by `--trace-live`) flushes to a
literal file named `1` in the CWD when a run fails before finalize
(reproduced via a mis-pathed run; the same class was fixed in the new
exec trace by binding the output path at begin). One-line R2 hygiene
item — see `docs/S17_ROADMAP_AND_GAPS.md` F-1.

**RELEASE 2 SCOPE (committed, not open-ended):** APK-open/DEX-parse
failure rows in the same schema; the unified report generator (runtime
evidence + external analysis + resource RCA); StackFrame.source_file
population; multidex identity on the event; 4-APK source-location
matrix; apktool resource correlation.

**EVIDENCE_STATUS:** all artifacts local in the s17 branch +
`evidence/session17/recovery/s17-recovery.bundle` (remote publication
BLOCKED: no credential in this sandbox; restore procedure verified this
session from the S16 bundle). This comment posts when a token is
provisioned — see `evidence/session17/PUBLICATION_STATUS.md`.

**Repo refs:** branch `s17` @ `667df82d` (base: `b8039c21` =
origin/main `698546ee` + the validated S16 chain).

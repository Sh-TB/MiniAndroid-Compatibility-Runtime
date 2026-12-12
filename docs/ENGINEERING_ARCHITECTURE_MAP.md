# ENGINEERING ARCHITECTURE MAP — which implementation actually executes

> Purpose: not a filename list — a dispatch map. How verified: interpreter-level receipt logging
> (law-received counters), caller_pc traces, and byte-stable face hashes as described per entry.
> Sources: TWOAPP-1..9 commit messages, #754 audit comments, MAINLINE_INTEGRATION_LEDGER.md.

## 1. Translation units: active vs dormant duplicates

| Area | ACTIVE (executes) | DORMANT (do not edit expecting effect) | How verified |
|---|---|---|---|
| Renderer | `software_renderer.cpp` | `view_renderer.cpp` | #754 GLES source-read audit (2026-12-03) |
| EXP071 reader-ctor law | invoke-layer readLine copy | reader-ctor + invoke-direct early-intercept copies (3 copies exist, only invoke-layer runs) | TWOAPP-4 lazy live-command resolution receipts |
| bridge_to_api | dual implementations exist — the invoke-layer path precedes both bridges | — | TWOAPP-4 architecture finding |
| View animation execution | NONE wired (until F7 seams) — pure math lives in `anim_exec_law.h` | — | T9-M02 investigation: startAnimation has no law, no per-frame transform, no elapsed branch |
| DeviceMetrics | `res_config override_device_screen()` + `MINIANDROID_SCREEN` env; two hardcoded arms (opcodes, engine_tail) read `device_config` | S222 materialize arm's 1080x1920 literal is bypassed when override set | T9-M03 13/13 + 720x1280 frame-size receipt |

**#770 governance — the monolith fallback is KNOWN-BROKEN (freeze-and-document, decided 2026-12-12):**
`make DALVIK_SPLIT=0` does NOT compile: 1011 pre-existing errors since >=S22 (first:
`DalvikType::FLOAT` at `dalvik_engine.cpp:34953`; full evidence: issue #770 comment
7632069323 and the preserved `build_logs/s22_mono_build.log`, identical signature on
canonical main). It is not a buildable fallback — no gate, CI or release path consumes
the monolith build. The split/monolith sync law is **source mirror only**: lanes keep
mirroring law text into the dormant `dalvik_engine.cpp` (anchor-asserted), but compile
parity is NOT guaranteed and the monolith build must not be cited as a gate, a
fallback, or a recovery path. Repair campaigns against the 1011 errors are
explicitly deprioritized (#770 standing instruction).

**Split-TU constraint:** the monolithic engine TU exceeds the COFF limit on Windows —
`build_windows.sh` must use the split TU set (`DALVIK_SPLIT_PARTS`, Makefile:137). Splitter
corruption pattern seen once: a stray de-static edit at interpreter.cpp:190 (TWOAPP-8, restored).

**Header cascade law (W23-A):** dalvik_engine.h = 28-line public shell + dalvik_engine_types.h
(stable surface) + dalvik_engine_impl.h (private). Engine-family TUs + 45 test files include the
impl/types headers. Editing the public shell must stay a 0-TU rebuild event (probe: 343s → 1.04s).

## 2. Dispatch layers (order matters)

For an INVOKE on a shadow class, the call flows: interpreter → **invoke-layer law check** (first)
→ invoke-direct early-intercept → bridge_to_api (dual impl) → shadow registry → vtable dispatch.
Laws placed at the wrong layer are silently dead (EXP071 case: 2 of 3 copies never executed).
Any new law MUST log a receipt at its entry to prove its layer runs (law-received counter).

## 3. Object model & reference types

- Heap objects: `__pb_owner__` / `__pb_stdin__` stamps (Process), `__stream_owner__`-style stamps
  for io streams; Writer-wrapper ownership propagates to the underlying stream (F-NEW-752c).
- STRING_REF vs OBJECT_REF: indexed List.add gate MUST reject STRING_REF at int-index position or
  a raw 0 lands in the list (F-NEW-815 root cause, jdk.cpp:910).
- Comparator identity: String.CASE_INSENSITIVE_ORDER synthesized as a heap Comparator marker with
  static_key identity cache (F-NEW-752i) — do NOT create fresh marker objects per sget.

## 4. Framework resource lookup

- Canonical ARSC law (F-655) is the single authority; Context.getString forwards verbatim to
  Resources ONLY for F-136-owned receivers (F-NEW-752h); fresh-receiver pattern routes into ARSC.
- android.R.color: half-a resolved 194 authoritative IDs into the active table via framework
  R$color field parse; half-b (ARGB value routing) PENDING.
- findViewById: plain-Activity path (S83) was appcompat-gated; F-NEW-752g added the invoke-layer
  arm + ActivityShadow.find_by_android_id (MainActivity extends plain Activity — the appcompat
  gate made the whole arm dead for such apps).

## 5. Virtual filesystem / procfs

- Deterministic virtual procfs: /proc/stat, meminfo, loadavg, uptime, ps — pure functions of a
  sealed per-tick snapshot (F-NEW-752b); per-PID /proc/<pid>/stat with advancing counters
  (F-NEW-802/816, CS-SPY-9 model). meminfo law: single authority `meminfo_law.h`
  (F-NEW-814) — formulas verbatim from the f752 law; do not add second synthetic sources.
- Shell exec: ProcessBuilder.start() mints Process + seals snapshot name; su-context law answers
  id -u=0 / uid=0(root) / which su=/system/bin/su (TWOAPP-7 correction).

## 6. Activity/View/adapter lifecycle

- Launch → ActivityShadow ctor → findViewById arms → setAdapter → notify chain (F-NEW-752f generic
  BaseAdapter notification law w/ memoized is_subclass_of) → materialize_adapter_rows_for (AOSP
  RecycleBin scrap/rebind) → getView receipts → rows.
- HandlerThread law (F-NEW-750): serialized-counter counterpart = main Looper; wakes sampler
  threads (DroidTop Lb/U0;.c — ticks 14×/12 frames).
- Adapter count semantics: count>0 requires data; DroidTop count=0 is honest (su grant gate), not a
  notify bug — notify chain is armed.

## 7. Build system

- Production: `cd miniandroid && make -j2` (documented fast path, byte-identical binary).
- ccache optional layer (BP-05 patch, opt-in). -j2 is safe; 99%-full-disk once faked a slowdown.
- Test battery: 50 binaries ≈ 5.4GB — run in split batches + delete after use (disk limit 10G).
- Windows: build_windows.sh split-TU SRCS; win_shims (#undef ERROR guards); mingw debs preserved
  under `tools/mdebs/` (extracted tree `tools/mingw-root/` is gitignored, 144MB, on disk only).

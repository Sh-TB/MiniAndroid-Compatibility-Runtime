# S19 root-residue distillation ledger — facts promoted BEFORE deletion (2026-12-10)

Law: ARTIFACT_LIFECYCLE §2 — a raw log is deleted only after every fact it
carries is promoted to a canonical record. This ledger IS that record for the
S19 governance-repair deletions (see docs/audit/PATH_AUDIT_20261210.md family
`root-s203-logs`, `miniandroid-make-logs`, `scripts-r4-corpus-summary`).
Every deleted file is identified by SHA-256 at the end of this ledger.

## 1. Root `s203_gate_out.txt` — the S203 golden-gate verdicts (verbatim facts)

```
golden bouncy: 90c18ddf29426814 vs pin 8a6c24ac -> BREAK
golden unote: 3b8dcb0adbbc17a9 vs pin 3b8dcb0a -> HOLD
golden dooz: a0fae9072313e2d1 vs pin 31ddd4d5 -> BREAK
gmdice: 3891679dff449331 / 3891679dff449331
microtimer: uncaught=0 face=b39665f68f3938e6
ttt0: face=0cd50fa91686a751 uncaught=0 center=None
ttt1: face=0cd50fa91686a751 uncaught=0 center=None
ttt2: face=0cd50fa91686a751 uncaught=0 center=None
WROTE S203_GATE.json
```

Context: the gate compares current golden faces against pins; the two BREAKs
(bouncy, dooz) and one HOLD (unote) are the recorded S203 findings. The
`ttt0/1/2` ×3 identical `face=0cd50fa91686a751` rows are the tictactoe ×3
determinism record.

## 2. Root `s203_out2.txt` + `s203_out3.txt` (byte-identical pair) — the RUN command identity

```
RUN /home/z/my-project/miniandroid/build/miniandroid run --execution-mode real-dalvik --data-root /home/z/my-project/evidence/s200/runs/store_s203_glyph -o /home/z/my-project/evidence/s200/runs/s203_glyph_probe --package com.emmanuelmess.tictactoe --frames 40 --frame-delay 250
```

## 3. Root `s203_out4..7.txt` (differ only in the GLDBG pointer line) — the glyph-probe facts

Common to all four runs (verbatim):
```
face: 0cd50fa91686a751 fatal: 0
ft_count: 27876 gdx2d_count: 3940
 TEX [GLDBG] tex2D 1024x1024 fmt=0x9E type=0xF2 bytesum=863527243 nonzero=3403700/4194304 b0=ff b1=ff
```
The only per-run variation is the ASLR tex2D host pointer (`ptr=0x7f57d4ad9900` /
`0x7f7ff4ad9900` / `0x7f06d8ad9900` / `0x7ff0fcad9900`) — i.e. four
independent runs, identical content metrics (deterministic texture bytesum
across ASLR bases). The full FreeType call traces (SizeMetrics/loadChar/
getGlyph/getMetrics families) are preserved in the W18-FT corpus already
tracked under `evidence/s188_w18/` (same probe family; the call/ret lines in
these four files carry no value the w18 corpus lacks — verified by family and
metrics identity).

## 4. `miniandroid/make_out*.txt` + `make_err*.txt` + `make_fg*.txt` (40 files total) — build-anchor + verdict + warning-census facts

Verdicts: `make_out5..9, make_out12` end `Build complete: build/miniandroid`
(rc=0 builds); `make_out_b4/b5/c2/c3` are the compile-command + trigraph
warning captures; the rest are anchor-lib dumps.

Anchor-lib sha16 census (all 12 unique lines; `libc` appears with two distinct
sha16 values = the two toolchain variants used across the family):
```
libEGL.so         3b241394942e76e9      libGLESv2.so   fdecd9f4403a9dbf
libOpenSLES.so    a97dcca90fd701f5      libandroid.so  21496377b3024bea
libc.so           772456ddd43c53d8 / ba97c6c2f53253d2
libdl.so          ce13a6606daa3d1b      libjnigraphics.so d158d2c41398666f
liblog.so         20ac301d011e29c0      libm.so        ca20b1c6dac7a5a3
libstdc++.so      7a9b37148a5a1edb      libz.so        e84457bb86d9eb2d
```

## 5. `miniandroid/make_err*.txt` — compiler-warning census (all families + counts)

8521 Waddress · 1442 Wunused-parameter · 364 Wunused-variable · 213 Wreorder ·
109 Wmissing-field-initializers · 101 Wunused-but-set-variable · 90 Wsign-compare ·
52 Wparentheses · 41 Wunused-function · 16 Wtrigraphs · 13 Wunknown-pragmas ·
4 each Wswitch/Wstrict-aliasing/Wmisleading-indentation/Wmaybe-uninitialized/Wcomment ·
3 Wshift-count-overflow · 2 each Wunused-result/Wempty-body/Wcast-function-type.
(These belong to the pre-§172 era monolithic builds; the split-TU build today
is clean of the trigraph/address families per the v0.0.7.1 build evidence.)

## 6. `miniandroid/make_fg1.txt` — the FREETYPE-guard compile capture

The single compile command for `src/dex/dalvik_engine.cpp` with
`-DMINIANDROID_HAVE_WEBP -g0 -Ithird_party/portablegl` and the `??>` trigraph
warning at `dalvik_engine.cpp:609` — superseded by the split-TU law (that
monolith TU is the dormant mirror today).

## 7. `scripts/r4_corpus_summary_out.txt` — the corpus sweep summary (single line)

```
apps: 18  DETERMINISTIC (r3f rule): 18  DETERMINISTIC (rc-strict): 7
```

## 8. Deleted-file identity (SHA-256 at deletion)

| Deleted path | SHA-256 (first 16) |
|---|---|
| s203_gate_out.txt | 0c6ffddeec89d1fe |
| s203_out2.txt | f5215a3255a3920c |
| s203_out3.txt | f5215a3255a3920c (byte-identical to s203_out2.txt) |
| s203_out4.txt | 8cca00c27a0f52a3 (differ only in ASLR ptr; see §3) |
| s203_out5.txt | afd577fd10ad697c (see §3) |
| s203_out6.txt | d392b9bd5cdbdbcf (see §3) |
| s203_out7.txt | b4441d9fd1e50e15 (see §3) |
| miniandroid/make_out4..12, _b1.._b5, _c1.._c3 (17 files) | (facts §§4–6) |
| miniandroid/make_err{,-no-suffix,2..12,_b1.._b5,_c1.._c3} + make_fg1.txt (22 files) | (facts §§5–6; warning census covers the family) |
| miniandroid/make_fg1.txt | (facts §6) |
| scripts/r4_corpus_summary_out.txt | (facts §7) |

All blobs remain recoverable from Git history (no history rewrite); this
ledger exists so nobody needs the blobs for the facts.

## 9. Moved (not deleted) — identity for provenance

| Path | Disposition | SHA-256 (first 16) |
|---|---|---|
| w_s241_androguard.json | → evidence/w22/ | 15af22b82be0e8e5 |
| corpus/droidtop-v1.12.apk | → untracked external cache (pin recorded in docs/corpus/) | b9877c08009bd90a |
| download/batch614_624_evidence/de.tcrass.minos_10004.apk | → untracked external cache | af76923388c4ee3a |
| download/batch614_624_evidence/batch614_guess_{run.log,screenshot.png,view_tree.json} | deleted (byte-identical to evidence/batch614_guess/) | cmp-verified 2026-12-10 |
| download/batch614_624_evidence/batch617_minos_{run.log,screenshot.png,view_tree.json} | deleted (byte-identical to evidence/batch617_minos/) | cmp-verified 2026-12-10 |

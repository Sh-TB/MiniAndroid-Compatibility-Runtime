# S16 Gates 4+5 — Resource coverage matrix + the first correlated request lifecycle

Date: 2026-12-10 · Tree: s16 (post-Gate-3). Method: source inspection of the
actual call sites (comment-stripped census) + real-APK traced runs.
Labels: OBSERVED (source), TESTED (executed), NOT_INSTRUMENTED (verified gap).

## Gate 4 — the resource coverage matrix (§4.3)

Legend per stage: state ∈ {OBSERVED_SUCCESS, OBSERVED_FAILURE, NOT_REACHED,
NOT_INSTRUMENTED, N/A}. "Existing" = the pre-S16 markers/instruments found
at the site (source inspection).

| Family | Entry point | ID/name resolution | Config/variant | APK entry | Read | Parse/decode | Object | Consumer | Layout | Render | Existing instrumentation | After S16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Layout XML | Resources.getLayout → LayoutInflate | ARSC (A7 markers) | ARSC match | ApkParser entry | extract | AxmlParser | LayoutInflater | View tree | ✓ (EXP061/62 markers) | ✓ (EXP092) | partial stderr markers | REQUEST/RESOLVE/ENTRY/READ (icon chain); XML parse NOT_INSTRUMENTED |
| Bitmap/image | BitmapFactory.decode* | ARSC/resolve | density law (C9-1) | ApkParser entry | extract | decode_image_bytes | BitmapStore/heap obj | ImageView/setImage | ✓ | ✓ | [BITMAP-FACTORY] stderr; GfxProvenance | **FULL: REQUEST→DECODE_OK/FAIL→CONSUMER (correlated, JSONL)** |
| XML Drawable (vector/adaptive) | getDrawable | ARSC | select_file | entry | extract | vector_decode/adaptive | Drawable | View background | ✓ | ✓ | [A7b] stderr only | RESOLVE/ENTRY/READ/DECODE_FAIL (failure boundary; success path NOT_INSTRUMENTED) |
| Fonts/Typeface | Typeface.create | ARSC (font-family) | config | entry | read | FreeType | Typeface obj | TextView | ✓ | ✓ | NONE | NOT_INSTRUMENTED (font_family.cpp: 0 trace sites) |
| Strings | getString | ARSC | config | — | — | pool | String obj | UI | ✓ | ✓ | [STR] markers | PARTIAL (values, not correlated) |
| Dimensions/colors | getDimension/getColor | ARSC | config | — | — | decode word | value | UI | ✓ | ✓ | [RES] markers | PARTIAL |
| Styles/themes | theme_engine bag_value | ARSC | config | entry | read | bag walk | TypedArray | View | ✓ | ✓ | theme markers | PARTIAL |
| Animations | animator shadow | ARSC | config | entry | read | inflate | Animator | View | ✓ | ✓ | [T9-M01] | PARTIAL |
| Raw/assets | Assets.open | — | — | entry | read | — | stream | app | — | — | FileIoTrace (asset subsystem) | PARTIAL (FileIoTrace wired in the dex/engine paths) |
| Framework res | android.R.* | framework ARSC | config | fw apk | read | same | value | UI | ✓ | ✓ | [F10] markers | PARTIAL |
| Frame submission | draw pass | — | — | — | — | software renderer | fb | ViewRoot | — | ✓ | [EXP092-COPY] px stats | FRAME stage NOT_INSTRUMENTED |

**Audit conclusion (§4.2)**: the runtime HAS the pipeline (every family's
stages exist as code) and has scattered per-site stderr markers
([A7b]/[BITMAP-FACTORY]/[RES]/[STR]/EXP*), GfxProvenance, FileIoTrace, and
the TraceEngine api_trace.json — but NO request-correlated lifecycle. The
S16 instrument (below) adds the correlation for the bitmap/image family
(the §4.4 first pipeline) end-to-end: request → resolve → entry → read →
decode → consumer.

## Gate 5 — the first complete pipeline: request → decode → consumer (§4.4)

**Instrument**: `src/diagnostics/resource_trace.h` — env-gated
(MINIANDROID_RESOURCE_TRACE, auto-enabled by --trace-live), bounded (4000
events), zero-cost when unset, JSONL to <output>/resource_trace.jsonl.
Wired at: the A7b identity chain (execution_engine.cpp), both
BitmapFactory decode sites (bitmap_shadow.cpp), incl. the density-law
sampling path.

**Real-APK results (TESTED, all screenshots byte-identical to the S15
references — behavior-neutral instrumentation):**

1. CPU Stats (#599) SUCCESS chain, two correlated requests:
   - id=1: REQUEST(0x7f0800cd) → RESOLVE(res/M2.png) → ENTRY(3896 B) →
     READ → DECODE_START → DECODE_OK(96x96 rgba)
   - id=2: REQUEST(res/B2.png, app drawable) → DECODE_START →
     DECODE_OK(90x96 palette→rgba → heap obj=636) → CONSUMER(Bitmap heap
     object allocated — ready for ImageView/Drawable)
2. DroidTop (#748) FAILURE chain (the §5.1 first-failure analysis,
   machine-readable): id=1: REQUEST(0x7f060000) → RESOLVE(res/E4.xml) →
   ENTRY(548 B) → READ → DECODE_START → **DECODE_FAIL("adaptive-icon:
   layers reference app resources but no resolver was provided")** — last
   confirmed success = READ; first confirmed failure = DECODE; root-cause
   candidate = the adaptive-icon layer resolver (HIGH confidence — the
   exact reason is carried in the event).
3. Mancala (#766): same adaptive-icon DECODE_FAIL boundary (res/BW.xml).

**Negative-evidence semantics (§5.3)**: stages not emitted for a request are
NOT_REACHED when a later stage of the same request was OBSERVED (proof by
ordering), else NOT_INSTRUMENTED for that family (see the matrix). The
FRAME/presentation stage remains NOT_INSTRUMENTED (the renderer's
[EXP092-COPY] pixel stats exist but are not correlated to request ids).

## What is NOT done (honest)

- The font pipeline (§4.5), drawable/theme lifecycle (§4.6), and the frame
  stage are documented NOT_INSTRUMENTED — the natural next wiring targets.
- Perfetto/Tracy evaluation (§8): NOT STARTED this session.
- The §5.2 ranked-hypothesis generator: the DECODE_FAIL events carry the
  reason + boundary (the hard part); a report generator on top is future
  work.

# M57-CONTINUATION — the P1 real-execution wave: #553 route laws (F-NEW-960/961/961b/960c/962), the S91 fish-rings play protocol REPRODUCED, gmdice/ballbreak/snake interaction PROVEN, the corpus re-established (43 APKs, 28 re-fetched SHA-pinned)

Session: 2026-12-24 (M57c continuation). Base: origin/main `e1186118`
(M57 wave-1). Binary at the wave's laws: SHA-256
`20f4f2684b6092a6…` (v0.0.7.1, commit `e1186118` + the five laws below).
All runs `--width 1080 --height 1920` (the #787 harness law).

## A. Corpus recovery (P0/P1 — the sandbox-recycle rebuild)

The recycle preserved 14 corpus APKs; **28 exact versioned APKs were
re-fetched (F-Droid repo paths + the uhabits v1.8.9 GitHub release asset)
and SHA-256-verified against the evidence pins BEFORE any run** — every pin
that exists in the evidence tree MATCHED (fetch log
`run/m57c/fetch_log.txt`, pins `run/m57c/pins_verified.json`). Corpus now
**43 APKs** (the 42-census + com.emmanuelmess.tictactoe_3 + bouncy_43 +
mindustry_1116). New pins recorded this session:

| APK | SHA-256 (head) | source |
|---|---|---|
| com.emmanuelmess.tictactoe_3 | `760fe5acf7b39435` | F-Droid (vc3) |
| io.github.ebraminio.bouncy_1 | `a509db2afda544f6` | F-Droid (vc1) |
| io.anuke.mindustry_1116 | `fca4c9d9d2218eb6` | F-Droid (v160.8) |
| com.dozingcatsoftware.bouncy_43 | `ffda0d9cb0b1b2aa` | F-Droid — **the canonical #553 pin** (registry titles[85] `ffda0d9c…`) |

## B. The #553 five-target route: four generic laws root-caused from ONE target (mindustry), each AOSP/arc-proven

The #553 Mindustry lane (io.anuke.mindustry_1116, 74 MB, the arc/libGDX
fork) peeled FOUR engine layers, each a real law:

### F-NEW-960 — the shader/program INFO-LOG String laws (gl_surface_shadow.cpp)
ROOT CAUSE (live, first-frame death): `GLES20.glGetShaderInfoLog` had NO
arm in `dispatch_gles20_static` → the S186I typed-default stub answered
NULL → arc's `Shader.loadShader` (arc-core/arc/graphics/gl/Shader.java:223)
calls `Gl.getShaderInfoLog` UNCONDITIONALLY and invokes `.isEmpty()` on the
answer (libGDX proper guards the null; arc does NOT) → the f141
null-receiver NPE at `loadShader pc=29` → `AndroidLauncher.onCreate`
APP-BOUNDARY unwind (invoke_pc=214).
LAW (AOSP): the info log answers as a Java String, NEVER null — "" when
the engine-tracked object compiled/linked, a diagnostic naming the handle
when the family gate rejected the source, "" for untracked handles.

### F-NEW-961/961b — the ARC_SPRITEBATCH + FLAT_TEXTURE_QUAD families (gles20_bridge.{h,cpp})
ROOT CAUSE: arc's default sprite vertex declares the attribs in ARC ORDER
(a_texCoord0 BEFORE a_color) + one extra `u_viewportInverse` **vec2**
vertex uniform; the positional matcher + the "any other uniform type"
reject both fired → COMPILE_STATUS=0 → arc's own honest
IllegalArgumentException. LoadRenderer's screen pass is a clip-space
PASSTHROUGH (gl_Position = a_position, ZERO mat4s) — no family matched.
LAW: both declared interfaces are positively-identified families — the SB
C pair binds a_position/a_color/a_texCoord0 **BY NAME**
(`pgl_sb_attrib_location`: order-blind), so arc's order + the C-pair-noop
vec2 are inside the contract; the FLAT quad is the SB pair with identity
projection. FamilySig gains `n_vert_vec2` (0 for every pre-961 family —
their contracts unchanged); the pair reconciliation at link accepts
{ARC_SPRITEBATCH|FLAT_TEXTURE_QUAD vertex, SPRITEBATCH fragment} (the same
law shape as the F-BGLSL-1 BOUNCY_* reconciliation).

### F-NEW-960c — the FBO family routed to PGL (gles20_bridge.cpp + gl_surface_shadow.cpp)
ROOT CAUSE (live): `glGenFramebuffers/glBindFramebuffer/glFramebufferTexture2D/
glCheckFramebufferStatus` had NO arms — the check answered int-0 → arc's
`GLFrameBuffer.build` threw `IllegalStateException "Frame buffer couldn't
be constructed: unknown error 0"` → the post-shader LoadRenderer death.
LAW: the family routes to PGL's real software FBO object model
(portablegl.h 14515+: gen/bind/attach/status with real completeness
tracking); the enum slots already translate (pgl_const_map: 0x8D40→16,
0x8CD5→37, 0x8CE0→22); `glGenFramebuffers` joins the F-NEW-506
OUT-PARAM WRITE-BACK family (the generated id must reach the Java holder).

### F-NEW-962 — the CHAR[] append overload (dalvik_engine.cpp + dalvik_bridge_domain_android_core.cpp)
ROOT CAUSE (live, F639C-B probe `[F639C-B] oid=5462 cls=[C … seq24="[C@5462"`):
OpenJDK has TWO three-int-arg append overloads — `append(CharSequence s,
int start, int end)` (bounds on the sequence length) vs `append(char[] str,
int offset, int LEN)` (slice [offset, offset+len), bounds on the ARRAY
LENGTH). The F-NEW-639 arm implemented ONLY the CharSequence law; a char[]
arg fell through `stringify_arg` (NO [C path — the identity print
"[C@5462", 7 chars) and the bounds check threw a FALSE
`StringIndexOutOfBoundsException "start 0, end 153, length 7"` — arc's
`Fi.readString` (`read(char[256]) → append(buffer, 0, n)`) died at its
first >7-byte file (vfxshaders/screenspace.vert, 153 B).
LAW: for a [C arg the append is the char ELEMENTS [offset, offset+len);
OOB throws IndexOutOfBoundsException (the array overload's own family).

**Mindustry verdict after the four laws** (run/m57c/games/mindustry/f962):
PARTIAL, 17 frames, 0 errors — the load renderer now constructs its FBO,
compiles+links the default+flat shader pairs, and reads its shader files;
the recorded NEXT frontier is the gaussian-blur post-process family
(`SampleOffsets[5]/SampleWeights[5]` ARRAY uniforms — honestly rejected
by the family gate: the SB C pair cannot render a multi-tap blur; a real
blur C-shader is the capability gap). This is a capability boundary, not
an engine bug — recorded as the #553 Mindustry frontier.

## C. The gameplay/interaction matrix (P1 §3.1) — the S91 protocol REPRODUCED

Run form: base (frames 16) vs tap (same form + `--tap x,y@F`), 2-3 reps,
frame-level band diff + face hashes (run/m57c/games/, harness
`scripts/m57c_game_harness.py`, frame diff `scripts/m57c_framediff.py`).

| Target | APK SHA-16 | Base verdict | Interaction | State change | Evidence |
|---|---|---|---|---|---|
| gmdice_8 | `1621eda11b5dbc0c` | REAL_APP_CONTENT `31e7256a` | tap "1d20" (363,1848)@8 | **YES** — persistent face change at the tap frame (0.47% band diff, result region + button bar), stable after | frames 7→8 CHANGE, cross-run diffs frames 8-15 |
| fish.rings_6 | `c8a9cb7cadaaced3` | REAL_APP_CONTENT `a341e3ad` | **the S91 protocol** tap 184,184@30/40/50 | **YES** — 3 taps → 3 DISTINCT STABLE board states: `b8e05df9` (board painted) → `06db73a1` (ring rotation) → `3aa0cfd2` (ring rotation); CLICK dispatched to the app's own `GameActivity$1` listener | run/m57c/games/fishrings6/s91_protocol (61 frames) |
| ballbreak_10 | M42 pin `5eb62d4d` | REAL_APP_CONTENT `5eb62d4d` | tap (540,1750)@8 | **YES** — ball LAUNCHED: continuous post-tap frame divergence (0.22%→1.4% per-frame, growing cross-run delta 3.2%→3.5%) | frames 8-23 evolving |
| snake_1 | local fixture (M42 pin) | REAL_APP_CONTENT `300b540f` | tap (540,1500)@8 → SnakeGamePanel.onTouchEvent CONSUMED | **YES** — trajectory diverges from the no-tap control (cross-run diff 0.06%→0.12%→0.18% stable) | UI-EVENT TOUCH consumed=true |
| bouncy_43 (#553 pin) | `ffda0d9cb0b1b2aa` | REAL_APP_CONTENT menu (Select Table + 5 buttons) | click sweep: 21/21 dispatched — the app's OWN `doStartGame`/`doEndGame`/`showHighScore`/`doQuit`/… XML onClick handlers all fire; doStartGame materializes the game hierarchy (ScoreView "Touch to start" + GLFieldView 1080x1773 + GameState queries) | handlers DISPATCHED; pixel state change 0 — the visual game is the GLSurfaceView surface family (the same #553 GL lane as mindustry) | click_test_report.json probed=21 dispatched=21 |
| tictactoe_5 (itsfrz, Compose) | `2a057a9a` | PARTIAL `d55056a8` | tap (540,960)@8 | NO — the Compose post-tap recomposition does not settle (the recorded #573 frontier) | unchanged face |
| tictactoe_3 (emmanuelmess, libGDX — #553 route) | `760fe5acf7b39435` | **CRASH before first frame** | — | BLOCKED: deterministic `munmap_chunk(): invalid pointer` abort (rc=134 ×2) — heap corruption surfacing in `CallStack::pop_frame()`'s free during the libGDX FreeType glyph loop (BufferUtils/copyJni family). The S83-era O/X-placement GIF (docs/evidence/canonical/com.emmanuelmess.tictactoe.gif) is a demonstrated-then-lost capability — the corruption regression is the recorded blocker | gdb bt in the session log; run/m57c/games/tictactoe_libgdx/ |
| mindustry_1116 (#553) | `fca4c9d9d2218eb6` | PARTIAL (17 frames, 0 errors) | — | BLOCKED at the gaussian-blur shader family (see §B) | run/m57c/games/mindustry/f962 |
| mancala_12 | M42 pin `488a1463` | REAL_APP_CONTENT | tap (540,800) — no touchable target | BLOCKED: the game's start control is the ActionBar overflow menu (ActionMenuView measures 0x0 — the recorded ActionBar-measure family; the SAME family blocks diceroller_1's roll) | CLICKABLE probe: 1 unmeasured `Lk/x` |
| a2048_18 | M49 pin `45ce1051` | REAL_APP_CONTENT | — | BLOCKED: swipe-only game — the runtime's gesture surface has tap/long-press/type/ime-submit but NO fling/swipe (the gesture-capability gap) | — |
| chess_336 | `93eb5ccb` | REAL_APP_CONTENT menu `a1a5c2af` | tap a menu Button | toolbar-region highlight only (0.083%, rows y=18-96) — the PlayActivity navigation frontier is unchanged | chess336 frames |
| tri.peaks_4 / slot_5 | pins hold | REAL_APP_CONTENT | tap dispatched to the WebView (F117 target=17) | NO pixel change — the WebView JS touch pipeline family (the games are HTML/JS inside WebView) | F117 lines |
| asteroids_100242 | `ca4575b2` | DEFAULT_BACKGROUND_ONLY `d602648e` | — | BLOCKED: kotlin.reflect.jvm.internal.ReflectionFactoryImpl CNFE (the recorded #787 cluster, unchanged) | base.log |
| blockblast_83 | `093e41cc` | DEFAULT_BACKGROUND_ONLY `b5a7a35d` | — | BLOCKED: Flutter getFlutterShellArgs NoSuchMethod (the F7 family, unchanged) | base.log |
| dooz_24 | `7ed504cf` | needs the 200s gates budget (the 30s harness budget hit the F084 wall — a PARAMETER artifact, not a regression; the M57 gates form is the protocol) | tap 540,960@6 dispatched+consumed (the M57 record) | the post-tap recomposition loop remains the recorded #573 frontier | SESSION_STATE §1 |

## D. Battery + gates

- NEW battery member #114 `m57c_gl_append_law_test` (15/15): the F-960
  info-log String laws (untracked → "", rejected → non-empty diagnostic),
  the F-961/961b families (arc vertex + u_viewportInverse vec2 compiles;
  FLAT 0-mat4 vertex compiles; the flat pair LINKS; the gaussian
  array-uniform fragment stays HONESTLY rejected), the F-960c FBO family
  (gen/bind/attach-upload/status COMPLETE 0x8CD5 + the default-FB answer),
  the F-962 char[] append (153-char slice; offset+50 slice).
- The FULL battery: `run/m57c/battery_tests.txt` (the 113-member M57 list
  + member #114) — the fresh run log `run/m57c/battery/`.

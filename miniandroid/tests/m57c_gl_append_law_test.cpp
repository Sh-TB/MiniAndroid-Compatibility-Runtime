// m57c_gl_append_law_test.cpp — battery member #114: the M57-continuation laws.
//
// PART A — F-NEW-960 (the shader/program INFO-LOG String laws, #553 Mindustry):
//   ROOT CAUSE: GLES20.glGetShaderInfoLog/glGetProgramInfoLog had NO arm in
//   dispatch_gles20_static → the S186I typed-default stub answered NULL;
//   arc's Shader.loadShader (arc/graphics/gl/Shader.java:223) calls
//   Gl.getShaderInfoLog UNCONDITIONALLY and invokes .isEmpty() on the
//   answer (libGDX proper guards the null; arc does NOT) → the f141
//   null-receiver NPE at loadShader pc=29 unwound
//   mindustry AndroidLauncher.onCreate at the LoadRenderer shader.
//   LAW (AOSP): the info log answers as a Java String — NEVER null (""
//   when the tracked object compiled/linked; a diagnostic naming the
//   handle when the family gate rejected the source).
//
// PART B — F-NEW-961/961b (the ARC_SPRITEBATCH + FLAT_TEXTURE_QUAD shader
//   families, #553 Mindustry): arc's default sprite shader declares the
//   attribs in ARC ORDER (a_texCoord0 before a_color) plus one extra vec2
//   vertex uniform (u_viewportInverse); LoadRenderer's screen pass is a
//   clip-space passthrough with ZERO mat4s. LAW: both declared interfaces
//   are positively identified families (the SB C pair binds by NAME —
//   order-blind); the compile status answers GL_TRUE for them and
//   GL_FALSE for an unverifiable source (the gaussian-blur array-uniform
//   family stays honestly rejected).
//
// PART C — F-NEW-960c (the FBO family): glGenFramebuffers/glBindFramebuffer/
//   glFramebufferTexture2D/glCheckFramebufferStatus had NO arms — the check
//   answered int-0 → arc GLFrameBuffer.build threw IllegalStateException
//   "Frame buffer couldn't be constructed: unknown error 0". LAW: the family
//   routes to PGL's real software FBO object model; a gen'd+attached FBO
//   answers GL_FRAMEBUFFER_COMPLETE (0x8CD5).
//
// PART D — F-NEW-962 (the CHAR[] append overload): OpenJDK
//   StringBuilder.append(char[] str, int offset, int LEN) is a DIFFERENT
//   overload from append(CharSequence, int start, int end) — the slice is
//   [offset, offset+len) with bounds on the ARRAY LENGTH. The F-NEW-639 arm
//   applied CharSequence semantics to a char[] arg: stringify_arg has no
//   [C path (the "[C@oid" identity print, 7 chars) and the bounds check
//   threw a FALSE StringIndexOutOfBoundsException — arc's Fi.readString
//   read(char[256]) → append(buffer, 0, n) accumulate died at its first
//   >7-byte file (mindustry vfxshaders/screenspace.vert, 153 B, live
//   "[0,153) of len=7"). LAW: for a [C arg the append is the char ELEMENTS
//   [offset, offset+len); OOB throws IndexOutOfBoundsException (the array
//   overload's own exception family).
//
// Pre-fix expectation: A1/A2, B1/B2/B4, C1, D1 FAIL.
// Post-fix expectation: ALL PASS.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/gl_surface_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "../src/gles/gles20_bridge.h"
#include "../src/gles/pgl_backend.h"

#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::gles::GLES20Bridge;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

// ── PART A/B/C driver: the GLSurfaceViewShadow dispatch (the surface the
// engine routes GLES20 statics through).
static miniandroid::framework::ShadowRegistry g_registry;
static miniandroid::framework::DalvikHeapAdapter* g_adapter = nullptr;

static miniandroid::framework::CallResult gl_dispatch(
    DalvikExecutionEngine& e, const std::string& method,
    const std::vector<int32_t>& ints) {
    miniandroid::framework::CallContext ctx;
    ctx.class_name = "Landroid/opengl/GLES20;";
    ctx.method = method;
    ctx.descriptor = "()Ljava/lang/String;";
    for (auto v : ints) {
        miniandroid::framework::CallContext::Arg a;
        a.kind = miniandroid::framework::CallContext::Arg::Kind::INT;
        a.int_val = v;
        ctx.args.push_back(a);
    }
    auto* gl = g_registry.find_as<miniandroid::framework::GLSurfaceViewShadow>();
    if (!gl) return {};
    return gl->dispatch(ctx);
}

static int bridge_gl(const std::string& method,
                     const std::vector<uint64_t>& iargs,
                     const std::vector<float>& fargs,
                     const std::vector<const void*>& pargs,
                     int32_t* int_ret, float* float_ret) {
    std::string trace;
    std::vector<const void*> pv = pargs;
    return GLES20Bridge::instance().dispatch(
        method,
        iargs.empty() ? nullptr : iargs.data(), (int)iargs.size(),
        fargs.empty() ? nullptr : fargs.data(), (int)fargs.size(),
        pv.empty() ? nullptr : pv.data(), (int)pv.size(),
        0, int_ret, float_ret, trace) ? 1 : 0;
}

static const char* kArcDefaultVert =
    "attribute vec4 a_position;\n"
    "attribute vec2 a_texCoord0;\n"
    "attribute vec4 a_color;\n"
    "uniform mat4 u_projTrans;\n"
    "uniform vec2 u_viewportInverse;\n"
    "varying vec4 v_color;\n"
    "varying vec2 v_texCoords;\n"
    "void main(){\n"
    "    gl_Position = u_projTrans * a_position;\n"
    "    v_texCoords = a_texCoord0;\n"
    "    v_color = a_color;\n"
    "}\n";

static const char* kArcFlatVert =
    "attribute vec4 a_position;\n"
    "attribute vec2 a_texCoord0;\n"
    "varying vec2 v_texCoords;\n"
    "void main(){\n"
    "    v_texCoords = a_texCoord0;\n"
    "    gl_Position = a_position;\n"
    "}\n";

static const char* kArcFlatFrag =
    "varying vec2 v_texCoords;\n"
    "uniform sampler2D u_texture0;\n"
    "void main(){\n"
    "    gl_FragColor = texture2D(u_texture0, v_texCoords);\n"
    "}\n";

static const char* kGaussianFrag =
    "#define LENGTH 5\n"
    "varying vec2 v_texCoords;\n"
    "uniform sampler2D u_texture0;\n"
    "uniform vec2 SampleOffsets[LENGTH];\n"
    "uniform float SampleWeights[LENGTH];\n"
    "void main(){\n"
    "    vec4 sum = vec4(0.0);\n"
    "    for (int i = 0; i < LENGTH; i++)\n"
    "        sum += texture2D(u_texture0, v_texCoords + SampleOffsets[i]) "
    "* SampleWeights[i];\n"
    "    gl_FragColor = sum;\n"
    "}\n";

int main() {
    std::cout << "== m57c_gl_append_law_test — F-NEW-960/961/961b/960c/962 "
                 "(#553 route) ==\n";

    // ── PGL context (the C-shader mapping + FBO object model need a live
    // context — the same init law as gp583_gles_law_test) ────────────────
    std::string perr;
    miniandroid::gles::PGLBackend::instance().init(64, 64, perr);
    record("C0 PGL context init",
           miniandroid::gles::PGLBackend::instance().ok(), perr);

    // ── PART A — F-NEW-960: the info-log String laws ─────────────────────
    {
        DalvikExecutionEngine engine;
        static miniandroid::framework::DalvikHeapAdapter adapter(
            &engine.get_heap_public(), &engine);
        g_adapter = &adapter;
        g_registry.set_heap(g_adapter);
        g_registry.register_shadow<miniandroid::framework::GLSurfaceViewShadow>();
        engine.set_shadow_registry(&g_registry);

        // A1: glGetShaderInfoLog on an UNTRACKED handle → "" (never null)
        auto r1 = gl_dispatch(engine, "glGetShaderInfoLog", {777});
        record("A1 glGetShaderInfoLog untracked -> non-null String",
               r1.handled && r1.ret_kind ==
                                 miniandroid::framework::CallResult::RetKind::STRING &&
                   r1.string_val.empty(),
               "handled=" + std::to_string(r1.handled) +
                   " ret=" + std::to_string((int)r1.ret_kind) + " s=\"" +
                   r1.string_val.substr(0, 24) + "\"");
        // A2: glGetProgramInfoLog on an UNTRACKED handle → "" (never null)
        auto r2 = gl_dispatch(engine, "glGetProgramInfoLog", {888});
        record("A2 glGetProgramInfoLog untracked -> non-null String",
               r2.handled && r2.ret_kind ==
                                 miniandroid::framework::CallResult::RetKind::STRING &&
                   r2.string_val.empty(),
               "s=\"" + r2.string_val.substr(0, 24) + "\"");
    }

    // ── PART B — F-NEW-961/961b: the arc/flat shader families ───────────
    {
        // B1: the arc default vertex source compiles (ARC_SPRITEBATCH)
        int32_t sh1 = 0;
        bridge_gl("glCreateShader", {0x8B31u /*GL_VERTEX_SHADER*/}, {}, {},
                  &sh1, nullptr);
        record("B1a glCreateShader mints a handle", sh1 != 0,
               "handle=" + std::to_string(sh1));
        std::vector<const void*> srcp{kArcDefaultVert};
        bridge_gl("glShaderSource", {(uint64_t)sh1}, {}, srcp, nullptr,
                  nullptr);
        bridge_gl("glCompileShader", {(uint64_t)sh1}, {}, {}, nullptr,
                  nullptr);
        // The bridge's own status query: COMPILE_STATUS 0x8B81
        int32_t comp1 = -1;
        GLES20Bridge::instance().shader_query((uint32_t)sh1, 0x8B81u, &comp1);
        record("B1b ARC_SPRITEBATCH vertex (arc order + u_viewportInverse "
               "vec2) compiles",
               comp1 == 1, "COMPILE_STATUS=" + std::to_string(comp1));

        // A3 (family-aware log): the REJECTED gaussian fragment carries a
        // diagnostic naming the handle (never null, never empty)
        int32_t sh2 = 0;
        bridge_gl("glCreateShader", {0x8B30u /*GL_FRAGMENT_SHADER*/}, {}, {},
                  &sh2, nullptr);
        std::vector<const void*> gp{kGaussianFrag};
        bridge_gl("glShaderSource", {(uint64_t)sh2}, {}, gp, nullptr, nullptr);
        bridge_gl("glCompileShader", {(uint64_t)sh2}, {}, {}, nullptr, nullptr);
        int32_t comp2 = -1;
        GLES20Bridge::instance().shader_query((uint32_t)sh2, 0x8B81u, &comp2);
        record("B2 gaussian array-uniform fragment stays HONESTLY rejected",
               comp2 == 0, "COMPILE_STATUS=" + std::to_string(comp2));

        // B3: the FLAT clip-space passthrough vertex compiles (0 mat4s)
        int32_t sh3 = 0;
        bridge_gl("glCreateShader", {0x8B31u}, {}, {}, &sh3, nullptr);
        std::vector<const void*> fp{kArcFlatVert};
        bridge_gl("glShaderSource", {(uint64_t)sh3}, {}, fp, nullptr, nullptr);
        bridge_gl("glCompileShader", {(uint64_t)sh3}, {}, {}, nullptr, nullptr);
        int32_t comp3 = -1;
        GLES20Bridge::instance().shader_query((uint32_t)sh3, 0x8B81u, &comp3);
        record("B3 FLAT_TEXTURE_QUAD vertex (gl_Position = a_position, 0 "
               "mat4s) compiles",
               comp3 == 1, "COMPILE_STATUS=" + std::to_string(comp3));

        // B4: the flat pair LINKS (FLAT vertex + SPRITEBATCH-shaped
        // fragment reconciles)
        int32_t prog = 0;
        bridge_gl("glCreateProgram", {}, {}, {}, &prog, nullptr);
        bridge_gl("glAttachShader", {(uint64_t)prog, (uint64_t)sh3}, {}, {},
                  nullptr, nullptr);
        int32_t sh4 = 0;
        bridge_gl("glCreateShader", {0x8B30u}, {}, {}, &sh4, nullptr);
        std::vector<const void*> ff{kArcFlatFrag};
        bridge_gl("glShaderSource", {(uint64_t)sh4}, {}, ff, nullptr, nullptr);
        bridge_gl("glCompileShader", {(uint64_t)sh4}, {}, {}, nullptr,
                  nullptr);
        bridge_gl("glAttachShader", {(uint64_t)prog, (uint64_t)sh4}, {}, {},
                  nullptr, nullptr);
        bridge_gl("glLinkProgram", {(uint64_t)prog}, {}, {}, nullptr, nullptr);
        int32_t linked = -1;
        GLES20Bridge::instance().program_query((uint32_t)prog, 0x8B82u,
                                               &linked);
        record("B4 FLAT pair links (vertex+fragment reconciliation)",
               linked == 1, "LINK_STATUS=" + std::to_string(linked));

        // A3: the REJECTED shader's info log via the shadow law
        {
            static miniandroid::framework::DalvikHeapAdapter adapter2(
                nullptr, nullptr);
            g_registry.set_heap(&adapter2);
            miniandroid::framework::CallContext ctx;
            ctx.class_name = "Landroid/opengl/GLES20;";
            ctx.method = "glGetShaderInfoLog";
            ctx.descriptor = "()Ljava/lang/String;";
            {
                miniandroid::framework::CallContext::Arg a;
                a.kind = miniandroid::framework::CallContext::Arg::Kind::INT;
                a.int_val = sh2;
                ctx.args.push_back(a);
            }
            auto* gl =
                g_registry.find_as<miniandroid::framework::GLSurfaceViewShadow>();
            auto r = gl ? gl->dispatch(ctx) : miniandroid::framework::CallResult{};
            record("A3 rejected shader's info log = non-empty diagnostic",
                   r.handled &&
                       r.ret_kind ==
                           miniandroid::framework::CallResult::RetKind::STRING &&
                       !r.string_val.empty(),
                   "s=\"" + r.string_val.substr(0, 48) + "\"");
        }
    }

    // ── PART C — F-NEW-960c: the FBO family ──────────────────────────────
    {
        // C1: gen → bind → attach (a real 2D texture) → status COMPLETE
        uint32_t tex = 0;
        bridge_gl("glGenTextures", {1}, {}, {(const void*)&tex}, nullptr,
                  nullptr);
        record("C1a glGenTextures writes a real id", tex != 0,
               "tex=" + std::to_string(tex));
        // C1a2: real storage — a 2x2 RGBA upload (a texture WITHOUT
        // storage makes the FBO INCOMPLETE_ATTACHMENT, which is the
        // correct GL answer; the law must be tested against a REAL
        // attachable texture).
        static const unsigned char kTex2x2[16] = {
            0xff, 0, 0, 0xff, 0, 0xff, 0, 0xff,
            0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
        bridge_gl("glBindTexture", {0x0DE1u, (uint64_t)tex}, {}, {},
                  nullptr, nullptr);
        bridge_gl("glTexImage2D",
                  {0x0DE1u, 0, 0x1908u /*GL_RGBA*/, 2, 2, 0,
                   0x1908u /*GL_RGBA*/, 0x1401u /*GL_UNSIGNED_BYTE*/},
                  {}, {(const void*)kTex2x2}, nullptr, nullptr);
        uint32_t fbo = 0;
        bridge_gl("glGenFramebuffers", {1}, {}, {(const void*)&fbo}, nullptr,
                  nullptr);
        record("C1b glGenFramebuffers writes a real id", fbo != 0,
               "fbo=" + std::to_string(fbo));
        bridge_gl("glBindFramebuffer", {0x8D40u, (uint64_t)fbo}, {}, {},
                  nullptr, nullptr);
        bridge_gl("glFramebufferTexture2D",
                  {0x8D40u, 0x8CE0u, 0x0DE1u, (uint64_t)tex, 0}, {}, {},
                  nullptr, nullptr);
        int32_t status = 0;
        bridge_gl("glCheckFramebufferStatus", {0x8D40u}, {}, {}, &status,
                  nullptr);
        record("C1c attached FBO answers GL_FRAMEBUFFER_COMPLETE (0x8CD5)",
               status == 0x8CD5,
               "status=0x" + ([&] {
                   char b[16];
                   snprintf(b, sizeof b, "%x", status);
                   return std::string(b);
               })());
        // C1d: the DEFAULT framebuffer (0) is complete too
        bridge_gl("glBindFramebuffer", {0x8D40u, 0}, {}, {}, nullptr, nullptr);
        int32_t status0 = 0;
        bridge_gl("glCheckFramebufferStatus", {0x8D40u}, {}, {}, &status0,
                  nullptr);
        record("C1d default framebuffer answers COMPLETE",
               status0 == 0x8CD5, "status=0x" + std::to_string(status0));
    }

    // ── PART D — F-NEW-962: the char[] append overload ───────────────────
    {
        DalvikExecutionEngine engine;
        static miniandroid::framework::DalvikHeapAdapter adapter3(
            &engine.get_heap_public(), &engine);
        g_adapter = &adapter3;
        g_registry.set_heap(g_adapter);
        engine.set_shadow_registry(&g_registry);
        auto& heap = engine.get_heap_public();

        // a StringBuilder + a char[256] carrying 153 'x' chars
        uint32_t sb = heap.allocate("Ljava/lang/StringBuilder;", 0, 0);
        heap.set_object_field(sb, "sb_value",
                              DalvikValue::make_string("", 0));
        uint32_t carr = heap.allocate("[C", 0, 0);
        heap.set_object_field(carr, "__new_array_length__",
                              DalvikValue::make_int(256));
        std::string content(153, 'x');
        content[0] = '\n';
        for (int i = 0; i < 153; ++i)
            heap.set_object_field(carr, "array[" + std::to_string(i) + "]",
                                  DalvikValue::make_char(content[i]));

        // D1: append(char[256], offset=0, len=153) → the 153-char slice
        // (the pre-fix path threw "start 0, end 153, length 7").
        std::vector<DalvikValue> args;
        args.push_back(DalvikValue::make_object(sb, "Ljava/lang/StringBuilder;"));
        args.push_back(DalvikValue::make_object(carr, "[C"));
        {
            DalvikValue o = DalvikValue::make_int(0);
            o.type = DalvikType::INT32;
            args.push_back(o);
            DalvikValue l = DalvikValue::make_int(153);
            l.type = DalvikType::INT32;
            args.push_back(l);
        }
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        bool called = engine.bridge_to_api(
            "Ljava/lang/StringBuilder;", "append", args, out, st, 0);
        std::string got;
        auto sv = heap.get_object_field(sb, "sb_value");
        if (sv.has_value() && sv->type == DalvikType::STRING_REF)
            got = sv->string_val;
        record("D1 append(char[], 0, 153) accumulates the 153-char slice",
               called && got.size() == 153,
               "called=" + std::to_string(called) +
                   " sb_len=" + std::to_string(got.size()));

        // D2: append(char[], offset=100, len=50) → the [100,150) slice
        std::vector<DalvikValue> args2;
        args2.push_back(DalvikValue::make_object(sb, "Ljava/lang/StringBuilder;"));
        args2.push_back(DalvikValue::make_object(carr, "[C"));
        {
            DalvikValue o = DalvikValue::make_int(100);
            o.type = DalvikType::INT32;
            args2.push_back(o);
            DalvikValue l = DalvikValue::make_int(50);
            l.type = DalvikType::INT32;
            args2.push_back(l);
        }
        bool called2 = engine.bridge_to_api(
            "Ljava/lang/StringBuilder;", "append", args2, out, st, 0);
        std::string got2;
        auto sv2 = heap.get_object_field(sb, "sb_value");
        if (sv2.has_value() && sv2->type == DalvikType::STRING_REF)
            got2 = sv2->string_val;
        record("D2 append(char[], 100, 50) appends elements [100,150)",
               called2 && got2.size() == 203,
               "sb_len=" + std::to_string(got2.size()));
    }

    std::cout << (g_fail ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED")
              << " (" << g_pass << " pass, " << g_fail << " fail)\n";
    return g_fail ? 1 : 0;
}

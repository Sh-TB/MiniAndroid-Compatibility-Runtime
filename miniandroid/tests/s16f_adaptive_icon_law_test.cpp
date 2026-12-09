// s16f_adaptive_icon_law_test.cpp — S16-F Gate 2 regression fence.
//
// The adaptive-icon resolution law (L-S95-ADAPTIVE-1 + the S16-F fix):
// <adaptive-icon> layer references are APP resources and MUST resolve
// against the application's own ARSC/resource context — at the icon
// identity chain AND at BitmapFactory decodeResource — while every
// failure stays NAMED (never a fake success, never a silent drop).
//
// Drives the REAL engine objects (ApkParser + ArscParser +
// ResourceRuntime + vector_decode + BitmapShadow::decode_and_register +
// TextShaper) against a REAL APK carrying an adaptive icon (default:
// the git-tracked corpus DroidTop v1.12 — the exact real-world case the
// S16 campaign traced: res/E4.xml, bg=@0x7f010002, fg=@0x7f020001).
//
// Laws:
//   AI0  no resolver  → the HONEST named boundary (the pre-fix failure
//                       mode is a deliberate, preserved contract).
//   AI1  ARSC-backed resolver at vector_decode level → composite decodes.
//   AI2  THE FIX: BitmapShadow slot + decode_and_register on the adaptive
//       XML → a real Bitmap heap object (pre-fix: decode FAILED → 0).
//   AI3  unresolvable layer → NAMED failure, never success.
//   AI4  self-referencing resolver → the depth bound (cycle) error.
//   FT1  valid font bytes → a Typeface face object registers (idx >= 0).
//   FT2  missing font (empty bytes) → -1, named, no throw.
//   FT3  malformed font (garbage bytes) → -1, named, no throw.
//   FT4  a second valid face under a different entry path registers.
//
// Exit 0 iff ALL laws hold.
// Usage: s16f_adaptive_icon_law_test [apk-with-adaptive-icon]
//        (default: ../corpus/droidtop-v1.12.apk relative to miniandroid/)

#include "../src/apk/apk_parser.h"
#include "../src/fonts/text_shaper.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/bitmap_shadow.h"
#include "../src/framework/shadow_allocator.h"
#include "../src/renderer/software_renderer.h"
#include "../src/renderer/vector_decode.h"
#include "../src/resources/arsc_parser.h"
#include "../src/resources/resource_runtime.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace miniandroid;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& detail = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, detail.c_str()); }
    else { ++g_fail; std::printf("FAIL %s %s\n", name, detail.c_str()); }
}

// Minimal test heap: sequential ids, has_object honored.
struct TestHeap : framework::HeapAllocator {
    uint32_t next = 1;
    uint32_t allocate(const std::string&) override { return next++; }
    uint32_t get_singleton(const std::string&) override { return 0; }
    uint32_t get_or_create(const std::string& d) override { return allocate(d); }
    bool has_object(uint32_t id) override { return id != 0 && id < next; }
};

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // crash forensics: unbuffered
    const std::string apk = argc > 1 ? argv[1] : "../corpus/droidtop-v1.12.apk";
    {
        apk::ApkParser probe;
        if (probe.extract_entry(apk, "res/E4.xml").empty()) {
            std::printf("usage: %s [apk-with-adaptive-icon (res/E4.xml)]\n"
                        "       default fixture missing: %s\n",
                        argv[0], apk.c_str());
            return 2;
        }
    }
    auto& rt = resources::ResourceRuntime::instance();
    check("AI0a fixture loads (ResourceRuntime)", rt.ensure_loaded(apk),
          apk);
    auto entries = apk::ApkParser().list_entries(apk);
    std::vector<std::string> names;
    for (const auto& e : entries) names.push_back(e.name);

    // The ARSC-backed resolver — exactly the engine's image_ref_resolver
    // law (colors/values first, then the density-law file selection).
    renderer::VectorRefResolver arsc_resolver =
        [&rt, &names, &apk](uint32_t resid, renderer::VectorImageRef* out) -> bool {
            auto val = rt.arsc().resolve_value(resid);
            if (val && (val->is_color() || val->is_int())) {
                out->resolved = true; out->is_color = true; out->argb = val->data;
                return true;
            }
            auto sel = rt.arsc().select_file(resid, names,
                                             resources::device_config());
            if (!sel) return false;
            out->resolved = true; out->is_color = false; out->path = sel->path;
            out->bytes = apk::ApkParser().extract_entry(apk, sel->path);
            return !out->bytes.empty();
        };

    const std::vector<uint8_t> e4 = [] (const std::string& a) {
        return apk::ApkParser().extract_entry(a, "res/E4.xml");
    }(apk);
    check("AI0b adaptive icon entry present", !e4.empty(),
          "res/E4.xml bytes=" + std::to_string(e4.size()));

    // ── AI0: the honest no-resolver boundary (the pre-fix contract) ────
    {
        renderer::DecodedImage img;
        const bool ok = renderer::decode_vector_drawable(e4, 160, &img, nullptr);
        check("AI0 no-resolver named failure",
              !ok && img.error.find("no resolver was provided") !=
                         std::string::npos,
              img.error);
    }

    // ── AI1: ARSC-backed resolver at the vector_decode level ──────────
    {
        renderer::DecodedImage img;
        const bool ok = renderer::decode_vector_drawable(e4, 160, &img,
                                                         &arsc_resolver);
        check("AI1 adaptive decodes with ARSC resolver",
              ok && img.ok && img.width > 0 && img.height > 0 &&
                  img.rgba.size() == (size_t)img.width * img.height * 4,
              ok ? (std::to_string(img.width) + "x" + std::to_string(img.height) +
                    " " + img.color_type_name)
                 : img.error);
        // The composite must not be uniformly transparent (layers drew).
        long opaque = 0;
        for (size_t i = 3; i < img.rgba.size(); i += 4)
            if (img.rgba[i] > 8) opaque++;
        check("AI1b layers painted pixels", opaque > 0,
              "opaque_samples=" + std::to_string(opaque));
    }

    // ── AI2: THE FIX — the BitmapShadow vector-resolver slot ─────────
    {
        framework::BitmapShadow::set_vector_ref_resolver(
            [&arsc_resolver](uint32_t resid,
                             framework::BitmapShadow::VectorRefOut& out) -> bool {
                renderer::VectorImageRef ref;
                if (!arsc_resolver(resid, &ref) || !ref.resolved) return false;
                out.resolved = true;
                out.is_color = ref.is_color;
                out.argb = ref.argb;
                out.path = ref.path;
                out.bytes = std::move(ref.bytes);
                return true;
            });
        TestHeap heap;
        const uint32_t obj =
            framework::BitmapShadow::decode_and_register(e4, "res/E4.xml", &heap);
        check("AI2 decode_and_register returns a Bitmap obj (THE FIX)", obj != 0,
              obj ? ("obj=" + std::to_string(obj)) : "decode FAILED (pre-fix behavior)");
        if (obj != 0) {
            framework::StoredBitmap sb;
            const bool got = framework::BitmapStore::instance()
                                .get_pixels_copy(obj, sb);
            check("AI2b pixels stored in BitmapStore",
                  got && sb.has_pixels && sb.width > 0 && sb.height > 0,
                  got ? (std::to_string(sb.width) + "x" + std::to_string(sb.height))
                      : "no pixels");
        }
        // Honest neutrality: with the slot CLEARED, the same decode must
        // return 0 (null) with the named boundary — no global swallowing.
        framework::BitmapShadow::set_vector_ref_resolver(nullptr);
        const uint32_t obj2 =
            framework::BitmapShadow::decode_and_register(e4, "res/E4.xml", &heap);
        check("AI2c slot cleared → honest null (no exception swallow)", obj2 == 0,
              obj2 ? "unexpected success" : "null as AOSP contract");
        // Re-register for any later caller.
        framework::BitmapShadow::set_vector_ref_resolver(
            [&arsc_resolver](uint32_t resid,
                             framework::BitmapShadow::VectorRefOut& out) -> bool {
                renderer::VectorImageRef ref;
                if (!arsc_resolver(resid, &ref) || !ref.resolved) return false;
                out.resolved = true;
                out.is_color = ref.is_color;
                out.argb = ref.argb;
                out.path = ref.path;
                out.bytes = std::move(ref.bytes);
                return true;
            });
    }

    // ── AI3: unresolvable layer → NAMED failure, never success ────────
    {
        renderer::VectorRefResolver fail_resolver =
            [](uint32_t, renderer::VectorImageRef*) -> bool { return false; };
        renderer::DecodedImage img;
        const bool ok = renderer::decode_vector_drawable(e4, 160, &img,
                                                         &fail_resolver);
        check("AI3 unresolvable layers → named failure",
              !ok && (img.error.find("no resolvable background/foreground") !=
                          std::string::npos ||
                      img.error.find("UNRESOLVED") != std::string::npos),
              img.error);
    }

    // ── AI4: self-referencing resolver → the depth bound (cycle) ─────
    {
        renderer::VectorRefResolver cycle_resolver =
            [&e4](uint32_t, renderer::VectorImageRef* out) -> bool {
                out->resolved = true;
                out->is_color = false;
                out->path = "res/E4.xml";
                out->bytes = e4;   // every layer reference answers the icon
                return true;
            };
        renderer::DecodedImage img;
        const bool ok = renderer::decode_vector_drawable(e4, 160, &img,
                                                          &cycle_resolver);
        check("AI4 reference cycle → depth bound error",
              !ok && img.error.find("depth exceeded") != std::string::npos,
              img.error);
    }

    // ── The font lifecycle matrix (S16-F Gate 4B) ────────────────────
    {
        // FT1: a real TTF (git-tracked fixture).
        std::FILE* f = std::fopen(
            "tests/fixtures/c9_resources/assets/fonts/c9_font.ttf", "rb");
        std::vector<uint8_t> valid;
        if (f) {
            std::fseek(f, 0, SEEK_END);
            long sz = std::ftell(f);
            std::fseek(f, 0, SEEK_SET);
            valid.resize((size_t)sz);
            if (std::fread(valid.data(), 1, (size_t)sz, f) != (size_t)sz)
                valid.clear();
            std::fclose(f);
        }
        check("FT0 valid font fixture present", !valid.empty(),
              "bytes=" + std::to_string(valid.size()));
        if (!valid.empty()) {
            const int idx = fonts::TextShaper::instance()
                                .register_app_font_memory(valid, "res/c9_font.ttf",
                                                          false);
            check("FT1 valid font registers a face", idx >= 0,
                  idx >= 0 ? ("idx=" + std::to_string(idx)) : "rejected");
        }
        // FT2: missing font (empty bytes).
        const int miss = fonts::TextShaper::instance().register_app_font_memory(
            {}, "res/missing.ttf", false);
        check("FT2 missing font → named -1", miss == -1, "no crash");
        // FT3: malformed font (garbage bytes with a .ttf name).
        const std::vector<uint8_t> garbage(1024, 0x5A);
        const int bad = fonts::TextShaper::instance().register_app_font_memory(
            garbage, "res/garbage.ttf", false);
        check("FT3 malformed font → named -1", bad == -1, "no crash");
        // FT4: a second valid face under a different entry path (asset-form).
        if (!valid.empty()) {
            const int idx2 = fonts::TextShaper::instance()
                                .register_app_font_memory(valid,
                                                          "assets/fonts/copy.ttf",
                                                          true);
            check("FT4 second face registers (asset-form path)", idx2 >= 0,
                  idx2 >= 0 ? ("idx=" + std::to_string(idx2)) : "rejected");
        }
    }

    std::printf("s16f_adaptive_icon_law_test: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

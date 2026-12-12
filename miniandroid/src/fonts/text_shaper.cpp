/*
 * UNIFIED_007 — TextShaper implementation.
 * FriBidi → HarfBuzz → FreeType → framebuffer alpha blit.
 * See text_shaper.h for the design contract.
 */

#include "text_shaper.h"

#include <climits>

#include "../diagnostics/file_io_trace.h"  // #371 PHASE B6 (ST-10): font-consumer provenance

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include <freetype/tttables.h>
#include <harfbuzz/hb.h>
#include <harfbuzz/hb-ft.h>
#include <fribidi/fribidi.h>

#include <cmath>
#include <cstdlib>
#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <cstring>
#include <cstdio>
#include <functional>
#include <algorithm>

namespace miniandroid {
namespace fonts {

// ---------------------------------------------------------------------------
// UTF-8 → UTF-32 (permissive but correct for well-formed input)
// ---------------------------------------------------------------------------
static std::u32string utf8_to_u32(const std::string& s) {
    std::u32string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        uint32_t cp = (unsigned char)s[i];
        int extra = (cp < 0x80) ? 0 : (cp < 0xE0 ? 1 : (cp < 0xF0 ? 2 : 3));
        if (cp >= 0x80) {
            if (cp < 0xE0)      cp &= 0x1F;
            else if (cp < 0xF0) cp &= 0x0F;
            else                cp &= 0x07;
        }
        bool bad = false;
        for (int k = 0; k < extra; ++k) {
            if (i + 1 >= s.size() || ((unsigned char)s[i + 1] & 0xC0) != 0x80) {
                bad = true; break;
            }
            cp = (cp << 6) | ((unsigned char)s[++i] & 0x3F);
        }
        if (bad) { ++i; continue; }
        out.push_back(cp);
        ++i;
    }
    return out;
}

TextShaper& TextShaper::instance() {
    static TextShaper inst;
    return inst;
}

TextShaper::TextShaper() {
    if (FT_Init_FreeType(reinterpret_cast<FT_Library*>(&ft_lib_))) {
        std::fprintf(stderr, "[TEXTSHAPER] FT_Init_FreeType FAILED\n");
        return;
    }
    available_ = true;
    // FONT-PIPE-002 (#605): every base face resolves through the ordered
    // candidate search (load_face_first). A genuine miss is REPORTED —
    // the optional faces are then backed by the regular face WITH THE
    // HONEST aliased flag (consumers see ALIASED, not LOADED), so a real
    // shaping bug can no longer hide behind a silently substituted face.
    if (!load_face_first(kFaceRegular)) available_ = false;
    if (!load_face_first(kFaceBold)) {
        faces_[kFaceBold].ft_face = faces_[kFaceRegular].ft_face;
        faces_[kFaceBold].path = font_paths_[kFaceRegular];
        faces_[kFaceBold].units_per_em = faces_[kFaceRegular].units_per_em;
        faces_[kFaceBold].aliased = true;
    }
    if (!load_face_first(kFaceFallback)) {
        faces_[kFaceFallback].ft_face = faces_[kFaceRegular].ft_face;
        faces_[kFaceFallback].path = font_paths_[kFaceRegular];
        faces_[kFaceFallback].units_per_em = faces_[kFaceRegular].units_per_em;
        faces_[kFaceFallback].aliased = true;
    }
    // G32: AOSP system monospace family (fonts.xml law: monospace ->
    // DroidSansMono.ttf). The file ships inside MiniAndroid's virtual
    // system image (runtime/data/fonts/, Apache-2.0, SHA-256 pinned in
    // runtime/data/fonts/NOTICE.md). Resolve against the same candidate
    // dirs the runtime is run from; a missing file is a loud error, never
    // a silent substitution with a proportional face.
    {
        const char* env_dir = std::getenv("MINIANDROID_FONT_DIR");
        // GOLDEN-03 §16 determinism law: resolve relative to the EXECUTABLE
        // first — the rendered output must not depend on the invoker's cwd.
        // (/proc/self/exe; fallback keeps the legacy cwd-relative candidates
        // so manual runs from the source tree keep working.)
        auto exe_relative = [](const char* rel) -> std::string {
            char buf[4096];
#if defined(_WIN32)
            // Windows: the same §16 law resolves via the module path of the
            // running executable (GetModuleFileNameA), never the cwd.
            DWORD n = ::GetModuleFileNameA(nullptr, buf, sizeof(buf) - 1);
            if (n <= 0 || n >= sizeof(buf)) return "";
            buf[n] = '\0';
#else
            ssize_t n = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
            if (n <= 0) return "";
            buf[n] = '\0';
#endif
            std::string dir = buf;
            size_t slash = dir.find_last_of("/\\");
            if (slash == std::string::npos) return "";
            return dir.substr(0, slash) + "/" + rel;
        };
        const char* kCandidates[] = {
            "runtime/data/fonts/DroidSansMono.ttf",
            "../runtime/data/fonts/DroidSansMono.ttf",
            "data/fonts/DroidSansMono.ttf",
            "miniandroid/runtime/data/fonts/DroidSansMono.ttf",
        };
        std::string resolved;
        if (env_dir && *env_dir) {
            std::string c = std::string(env_dir) + "/DroidSansMono.ttf";
            std::FILE* fp = std::fopen(c.c_str(), "rb");
            if (fp) { std::fclose(fp); resolved = c; }
        }
        if (resolved.empty()) {
            // exe-relative candidates FIRST (§16 determinism)
            for (const char* rel : { "runtime/data/fonts/DroidSansMono.ttf",
                                     "../runtime/data/fonts/DroidSansMono.ttf" }) {
                std::string c = exe_relative(rel);
                if (!c.empty()) {
                    std::FILE* fp = std::fopen(c.c_str(), "rb");
                    if (fp) { std::fclose(fp); resolved = c; break; }
                }
            }
        }
        if (resolved.empty()) {
            for (const char* c : kCandidates) {
                std::FILE* fp = std::fopen(c, "rb");
                if (fp) { std::fclose(fp); resolved = c; break; }
            }
        }
        if (!resolved.empty()) {
            font_paths_[kFaceMonospace] = resolved;
            if (!load_face(kFaceMonospace, resolved.c_str())) {
                // load_face already printed the failure.
                faces_[kFaceMonospace].ft_face = faces_[kFaceRegular].ft_face;
                faces_[kFaceMonospace].path = font_paths_[kFaceRegular];
                faces_[kFaceMonospace].units_per_em = faces_[kFaceRegular].units_per_em;
                faces_[kFaceMonospace].aliased = true;
            }
        } else {
            std::fprintf(stderr,
                "[TEXTSHAPER] SYSTEM FONT MISSING: DroidSansMono.ttf not found "
                "(searched MINIANDROID_FONT_DIR, runtime/data/fonts/, "
                "../runtime/data/fonts/, data/fonts/, "
                "miniandroid/runtime/data/fonts/) — family 'monospace' will "
                "resolve to the default sans face and REPORT it\n");
            // No face — resolve_family() reports loudly when requested.
            faces_[kFaceMonospace].ft_face = nullptr;
        }
    }
    // Emoji face (optional): NotoColorEmoji is a CBDT bitmap font with fixed
    // strikes. Pick the closest strike to typical UI text sizes.
    if (load_face_first(kFaceEmoji)) {
        FT_Face ef = reinterpret_cast<FT_Face>(faces_[kFaceEmoji].ft_face);
        if (ef->num_fixed_sizes > 0) {
            int best = 0, bestd = 1 << 30;
            for (int i = 0; i < ef->num_fixed_sizes; ++i) {
                // FT_Bitmap_Size.size is 26.6 fixed point → convert to px.
                int sz = ef->available_sizes[i].size >> 6;
                int d = std::abs(sz - 64);
                if (d < bestd) { bestd = d; best = i; }
            }
            FT_Select_Size(ef, best);
            emoji_strike_px_ = ef->available_sizes[best].size >> 6;
            emoji_available_ = true;
        }
    }
    if (available_) {
        // F-NEW-422 (CONT-101 T5): the script-fallback arm participates only
        // when the fallback face is a REAL face (FreeSerif present), not the
        // regular-face alias the ctor installs when the file is missing.
        fallback_available_ = faces_[kFaceFallback].ft_face != nullptr &&
            faces_[kFaceFallback].path != faces_[kFaceRegular].path;
        // R-NEW-398/MG-051 (S98) REAL-BUG FIX: the CJK fallback ROUTING was
        // wired (shape(): remaining .notdef clusters → kFaceCJK lookup) but
        // the FACE WAS NEVER LOADED — cjk_available_ could never become
        // true, so every CJK ideograph stayed .notdef (silent draw-skip
        // class, the exact F-153 symptom R-NEW-398 was filed for). Load it
        // with the other base faces; missing file = loud diagnostic below.
        if (!faces_[kFaceCJK].ft_face &&
            load_face_first(kFaceCJK)) {
            cjk_available_ = true;
        }
        std::fprintf(stderr,
            "[TEXTSHAPER] READY primary=%s bold=%s fallback=%s emoji=%s(strike=%d) monospace=%s cjk=%s\n",
            faces_[kFaceRegular].path.c_str(),
            faces_[kFaceBold].path.c_str(),
            faces_[kFaceFallback].path.c_str(),
            emoji_available_ ? faces_[kFaceEmoji].path.c_str() : "none",
            emoji_strike_px_,
            faces_[kFaceMonospace].ft_face
                ? faces_[kFaceMonospace].path.c_str() : "MISSING",
            cjk_available_ ? faces_[kFaceCJK].path.c_str() : "none");
    }
}

TextShaper::~TextShaper() {
    for (auto& kv : hb_fonts_) {
        if (kv.second) hb_font_destroy(reinterpret_cast<hb_font_t*>(kv.second));
    }
    // Collect unique faces and destroy each once.
    FT_Face r = reinterpret_cast<FT_Face>(faces_[kFaceRegular].ft_face);
    FT_Face b = reinterpret_cast<FT_Face>(faces_[kFaceBold].ft_face);
    FT_Face f = reinterpret_cast<FT_Face>(faces_[kFaceFallback].ft_face);
    FT_Face e = reinterpret_cast<FT_Face>(faces_[kFaceEmoji].ft_face);
    FT_Face m = reinterpret_cast<FT_Face>(faces_[kFaceMonospace].ft_face);
    FT_Face k = reinterpret_cast<FT_Face>(faces_[kFaceCJK].ft_face);
    if (k && k != r && k != b && k != f && k != e && k != m) FT_Done_Face(k);
    // FONT-PIPE-002 (#605) leak fix: the app-registered faces were never
    // freed either — release every distinct FT_Face they hold.
    for (const Face& af : app_faces_) {
        FT_Face a = reinterpret_cast<FT_Face>(af.ft_face);
        if (a && a != r && a != b && a != f && a != e && a != m && a != k)
            FT_Done_Face(a);
    }
    if (m && m != r && m != b && m != f && m != e) FT_Done_Face(m);
    if (e && e != r && e != b && e != f) FT_Done_Face(e);
    if (f && f != r && f != b) FT_Done_Face(f);
    if (b && b != r) FT_Done_Face(b);
    if (r) FT_Done_Face(r);
    if (ft_lib_) FT_Done_FreeType(reinterpret_cast<FT_Library>(ft_lib_));
}

bool TextShaper::load_face(int idx, const char* path) {
    FT_Face face = nullptr;
    if (FT_New_Face(reinterpret_cast<FT_Library>(ft_lib_), path, 0, &face)) {
        std::fprintf(stderr, "[TEXTSHAPER] FT_New_Face FAILED path=%s\n", path);
        // ST-10 (#371): font-consumer provenance row — failed load is loud.
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "FONT-FACE", path ? path : "<null>", false, "FT_New_Face failed",
            "TextShaper");
        return false;
    }
    faces_[idx].ft_face = face;
    faces_[idx].units_per_em = face->units_per_EM;
    faces_[idx].path = path;
    // ST-10 (#371): font-consumer provenance row — the REAL shaper backing
    // (font file → FreeType face) enters the same evidence model as file/sqlite
    // provenance (AOSP: TextPaint glyph runs resolve through the font stack).
    {
        std::string family = face->family_name ? face->family_name : "?";
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "FONT-FACE", path ? path : "<null>", true,
            "family=" + family + " upem=" +
                std::to_string(face->units_per_EM),
            "TextShaper");
    }
    return true;
}


// ---------------------------------------------------------------------------
// FONT-PIPE-002 (#605) — portable font resolution. Per-face ordered
// candidate tables: the canonical Debian path FIRST (reproducibility),
// then the other common distro layouts (Fedora TTF/, Arch flat, Noto's
// real Debian directory truetype/noto/ for the emoji face — the old
// single pinned path /usr/share/fonts/truetype/emoji/ never existed on
// Debian, so the color-emoji face could not load on this host at all).
// A genuine miss is REPORTED (loud stderr + FileIoTrace row) and never
// silently aliased; the constructor's optional-face aliases carry the
// honest Face::aliased flag instead.
// ---------------------------------------------------------------------------
namespace {
struct FaceCandidateTable {
    int idx;
    const char* name;
    const char* const* paths;
    size_t count;
};
const char* const kCandRegular[] = {
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",      // Debian/Ubuntu
    "/usr/share/fonts/TTF/dejavu/DejaVuSans.ttf",           // Fedora layout
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",               // flat layout
};
const char* const kCandBold[] = {
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/TTF/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
};
const char* const kCandFallback[] = {
    "/usr/share/fonts/truetype/freefont/FreeSerif.ttf",     // Debian/Ubuntu
    "/usr/share/fonts/TTF/freefont/FreeSerif.ttf",          // Fedora layout
    "/usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf", // Noto fallback
};
const char* const kCandEmoji[] = {
    "/usr/share/fonts/truetype/noto/NotoColorEmoji.ttf",    // Debian REAL dir
    "/usr/share/fonts/truetype/emoji/NotoColorEmoji.ttf",   // legacy pinned
    "/usr/share/fonts/noto/NotoColorEmoji.ttf",             // flat layout
};
const char* const kCandCJK[] = {
    "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",         // Debian/Ubuntu
    "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",    // Arch layout
};
const FaceCandidateTable kFaceTables[] = {
    {0, "regular",  kCandRegular,  3},
    {1, "bold",     kCandBold,     3},
    {2, "fallback", kCandFallback, 3},
    {3, "emoji",    kCandEmoji,    3},
    {5, "cjk",      kCandCJK,      4},
};
}  // namespace

bool TextShaper::load_face_first(int idx) {
    const FaceCandidateTable* t = nullptr;
    for (const auto& tab : kFaceTables)
        if (tab.idx == idx) { t = &tab; break; }
    if (!t) return false;  // monospace keeps its own exe-relative search
    size_t tried = 0;
    for (size_t i = 0; i < t->count; ++i) {
        const char* c = t->paths[i];
        std::FILE* fp = std::fopen(c, "rb");
        if (!fp) continue;                    // absent candidate: silent probe
        std::fclose(fp);
        ++tried;                              // exists on disk: really tried
        if (load_face(idx, c)) {
            font_paths_[idx] = c;             // record the winner
            return true;
        }
        // present but rejected by FreeType (corrupt/unparsed): try next
    }
    std::fprintf(stderr,
        "[TEXTSHAPER] %s face not found (searched %zu candidate paths) — "
        "REPORTED, never silently aliased\n", t->name, tried);
    miniandroid::diagnostics::FileIoTrace::instance().record(
        "FONT-FACE", t->name, false,
        "FONT-PIPE-002: all " + std::to_string(tried) +
            " candidates failed", "TextShaper");
    return false;
}

// ---------------------------------------------------------------------------
// FONT-PIPE-002 (#605) — the font-load verification API. The consumer-
// visible answer to "did this font REALLY load and render?"
// ---------------------------------------------------------------------------
TextShaper::FaceInfo TextShaper::face_info(int idx) const {
    FaceInfo fi;
    fi.index = idx;
    if (idx >= 0 && idx < kBaseFaceCount) {
        const Face& f = faces_[idx];
        if (!f.ft_face) { fi.state = FaceState::MISSING; return fi; }
        fi.state = f.aliased ? FaceState::ALIASED : FaceState::LOADED;
        fi.units_per_em = f.units_per_em;
        fi.path = f.path;
        fi.glyph_count =
            reinterpret_cast<FT_Face>(f.ft_face)->num_glyphs;
    } else if (idx >= kBaseFaceCount &&
               idx - kBaseFaceCount < (int)app_faces_.size()) {
        const Face& f = app_faces_[idx - kBaseFaceCount];
        if (!f.ft_face) { fi.state = FaceState::MISSING; return fi; }
        fi.state = FaceState::LOADED;         // app faces are never aliased
        fi.units_per_em = f.units_per_em;
        fi.path = f.path;
        fi.glyph_count =
            reinterpret_cast<FT_Face>(f.ft_face)->num_glyphs;
    }
    return fi;
}

int TextShaper::loaded_face_count() const {
    int n = 0;
    for (int i = 0; i < kBaseFaceCount; ++i)
        if (faces_[i].ft_face && !faces_[i].aliased) ++n;
    return n;
}

uint32_t TextShaper::loaded_face_mask() const {
    uint32_t m = 0;
    for (int i = 0; i < kBaseFaceCount; ++i)
        if (faces_[i].ft_face && !faces_[i].aliased) m |= (1u << i);
    return m;
}

std::string TextShaper::font_diagnostic_report() const {
    static const char* kNames[6] = {
        "regular", "bold", "fallback", "emoji", "monospace", "cjk" };
    std::string out = "FONT_DIAGNOSTIC v1 (FONT-PIPE-002)\n";
    for (int i = 0; i < kBaseFaceCount; ++i) {
        FaceInfo fi = face_info(i);
        const char* st = fi.state == FaceState::LOADED ? "LOADED"
                       : fi.state == FaceState::ALIASED ? "ALIASED"
                       : "MISSING";
        out += std::string("  face=") + kNames[i] + " state=" + st +
               " glyphs=" + std::to_string(fi.glyph_count) +
               " path=" + (fi.path.empty() ? "<none>" : fi.path) + "\n";
    }
    out += "FONT_DIAGNOSTIC SUMMARY loaded_faces=" +
           std::to_string(loaded_face_count()) + "/6 available=" +
           (available_ ? "1" : "0") + "\n";
    return out;
}

TextShaper::RenderProof TextShaper::verify_text_renders(
    int idx, const std::string& utf8, float size_px) const {
    RenderProof p;
    // The probe runs on a FRESH FT_Face loaded from the same backing data
    // so the shaper's cached hb_ft fonts (which reference the shared
    // faces' current size) can never be disturbed by a size change.
    FT_Face ft = nullptr;
    std::shared_ptr<std::vector<uint8_t>> keep_bytes;
    if (idx >= 0 && idx < kBaseFaceCount) {
        const Face& f = faces_[idx];
        if (f.aliased || !f.ft_face) {
            // aliased faces have no real file of their own: prove the
            // ALIAS SOURCE (the regular face's file) — that is the truth.
            const Face& src = faces_[kFaceRegular];
            if (src.ft_face &&
                FT_New_Face(reinterpret_cast<FT_Library>(ft_lib_),
                            src.path.c_str(), 0, &ft)) {
                p.detail = "probe face open failed"; return p;
            }
        } else if (f.ft_face) {
            if (!f.path.empty()) {           // file path: relative OR absolute
                if (FT_New_Face(reinterpret_cast<FT_Library>(ft_lib_),
                                f.path.c_str(), 0, &ft)) {
                    p.detail = "probe face open failed"; return p;
                }
            } else if (f.bytes) {              // memory-backed base face
                keep_bytes = f.bytes;
                if (FT_New_Memory_Face(
                        reinterpret_cast<FT_Library>(ft_lib_),
                        f.bytes->data(), (FT_Long)f.bytes->size(), 0,
                        &ft)) {
                    p.detail = "probe memory face failed"; return p;
                }
            } else { p.detail = "no backing data"; return p; }
        }
    } else if (idx >= kBaseFaceCount &&
               idx - kBaseFaceCount < (int)app_faces_.size()) {
        const Face& f = app_faces_[idx - kBaseFaceCount];
        if (f.bytes) {
            keep_bytes = f.bytes;
            if (FT_New_Memory_Face(reinterpret_cast<FT_Library>(ft_lib_),
                                   f.bytes->data(),
                                   (FT_Long)f.bytes->size(), 0, &ft)) {
                p.detail = "probe memory face failed"; return p;
            }
        } else if (!f.path.empty()) {
            if (FT_New_Face(reinterpret_cast<FT_Library>(ft_lib_),
                            f.path.c_str(), 0, &ft)) {
                p.detail = "probe face open failed"; return p;
            }
        } else { p.detail = "no backing data"; return p; }
    } else { p.detail = "unknown face index"; return p; }
    if (!ft) { p.detail = "no probe face"; return p; }

    // Size: fixed-strike fonts (CBDT color emoji) select a strike;
    // outline fonts set the nominal pixel size.
    if (ft->num_fixed_sizes > 0) {
        int best = 0, bestd = 1 << 30;
        for (int i = 0; i < ft->num_fixed_sizes; ++i) {
            int sz = ft->available_sizes[i].size >> 6;
            int d = std::abs(sz - (int)std::lround(size_px));
            if (d < bestd) { bestd = d; best = i; }
        }
        FT_Select_Size(ft, best);
    } else if (FT_Set_Char_Size(ft, 0,
                                (FT_F26Dot6)std::lround(size_px * 64.0f),
                                72, 72)) {
        p.detail = "set size failed";
        FT_Done_Face(ft);
        return p;
    }

    std::u32string u32 = utf8_to_u32(utf8);
    for (uint32_t cp : u32) {
        FT_UInt g = FT_Get_Char_Index(ft, cp);
        if (!g) { ++p.notdef_count; continue; }
        ++p.glyph_count;
        if (FT_Load_Glyph(ft, g, FT_LOAD_RENDER)) continue;
        const FT_Bitmap& bm = ft->glyph->bitmap;
        if (bm.pixel_mode == FT_PIXEL_MODE_GRAY) {
            for (unsigned r = 0; r < bm.rows; ++r)
                for (unsigned c2 = 0; c2 < bm.width; ++c2)
                    if (bm.buffer[r * bm.pitch + c2] > 8) ++p.ink_pixels;
        } else if (bm.pixel_mode == FT_PIXEL_MODE_BGRA) {
            for (unsigned r = 0; r < bm.rows; ++r)
                for (unsigned c2 = 0; c2 < bm.width; ++c2)
                    if (bm.buffer[r * bm.pitch + c2 * 4 + 3] > 8)
                        ++p.ink_pixels;
        } else {
            for (unsigned r = 0; r < bm.rows; ++r)
                for (unsigned c2 = 0; c2 < bm.pitch; ++c2)
                    if (bm.buffer[r * bm.pitch + c2]) ++p.ink_pixels;
        }
    }
    FT_Done_Face(ft);
    p.ok = p.glyph_count > 0 && p.ink_pixels > 0;
    p.detail = "glyphs=" + std::to_string(p.glyph_count) +
               " ink=" + std::to_string(p.ink_pixels) +
               " notdef=" + std::to_string(p.notdef_count);
    return p;
}

uint64_t TextShaper::hash_string(const std::string& s, float size_px, bool bold) const {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](uint8_t byte) {
        h ^= byte; h *= 1099511628211ull;
    };
    for (char c : s) mix((uint8_t)c);
    mix(0xFF);
    uint32_t sz = (uint32_t)std::lround(size_px * 4.0f);
    for (int k = 0; k < 4; ++k) mix((uint8_t)(sz >> (8 * k)));
    mix(bold ? 1 : 0);
    return h;
}

// ---------------------------------------------------------------------------
// shape(): bidi + shaping + metrics (glyph rasters NOT generated here)
// ---------------------------------------------------------------------------
const ShapedText& TextShaper::shape(const std::string& utf8, float size_px,
                                    bool bold, int face_idx) {
    std::lock_guard<std::mutex> lock(mtx_);
    int rf = resolve_face(bold, face_idx);
    // Cache key covers the resolved face so app-face and system results
    // never alias.
    uint64_t key = hash_string(utf8, size_px, bold) ^ ((uint64_t)(uint32_t)rf << 32);
    auto it = shape_cache_.find(key);
    if (it != shape_cache_.end()) return it->second;

    // AUDIT-M11 (2026-11-23): the shape cache grew WITHOUT eviction — an
    // app emitting unique strings per frame (clocks, counters) grew it
    // forever. Bounded law: at the cap the cache clears wholesale
    // (re-shaping is cheap; unbounded growth is not). All emplace paths
    // in this function sit below this fence.
    constexpr size_t kShapeCacheCap = 4096;
    if (shape_cache_.size() >= kShapeCacheCap) shape_cache_.clear();

    ShapedText result;
    // FONT-PIPE-002 follow-up (#605): the guard keys on the RESOLVED face,
    // not on available_ (the SYSTEM-chain health flag). AOSP law: an app's
    // own face (createFromAsset / @font-face) must render even when the
    // system font tree is broken — a broken system tree degrades system
    // text to empty runs, it must never take app fonts down with it.
    bool face_ok = false;
    if (rf >= 0 && rf < kBaseFaceCount)
        face_ok = faces_[rf].ft_face != nullptr;
    else if (rf >= kBaseFaceCount &&
             rf - kBaseFaceCount < (int)app_faces_.size())
        face_ok = app_faces_[rf - kBaseFaceCount].ft_face != nullptr;
    if (!face_ok || utf8.empty()) {
        auto res = shape_cache_.emplace(key, std::move(result));
        return res.first->second;
    }

    face_idx = rf;
    FT_Face face = nullptr;
    if (face_idx >= 0 && face_idx < kBaseFaceCount)
        face = reinterpret_cast<FT_Face>(faces_[face_idx].ft_face);
    else if (face_idx >= kBaseFaceCount &&
             face_idx < kBaseFaceCount + (int)app_faces_.size())
        face = reinterpret_cast<FT_Face>(
            app_faces_[face_idx - kBaseFaceCount].ft_face);
    if (!face) face = reinterpret_cast<FT_Face>(faces_[kFaceRegular].ft_face);

    // Fixed pixel size — size_px is exactly the em size in px (26.6 fixed).
    // S114 hardening law (FreeType FT_Set_Pixel_Sizes contract): the size
    // must be > 0 — a CSS `font-size:0` (image-replacement idiom) or an
    // un-evaluated length used to reach FT as 0, the error was ignored and
    // the zero-scale hb_font crashed hb_shape (accelerace SIGSEGV).
    float sz = std::max(1.0f, size_px);
    if (FT_Set_Pixel_Sizes(face, 0, (FT_UInt)std::lround(sz)) != 0) {
        auto res = shape_cache_.emplace(key, std::move(result));
        return res.first->second;
    }

    // Font metrics at this size.
    result.ascent  = (float)(face->size->metrics.ascender  >> 6);
    result.descent = (float)(-(face->size->metrics.descender >> 6));
    if (result.ascent <= 0)  result.ascent  = size_px * 0.9f;
    if (result.descent <= 0) result.descent = size_px * 0.25f;

    // hb_font for this face+size.
    uint32_t sz26 = (uint32_t)std::lround(size_px * 64.0f);
    uint64_t hfkey = ((uint64_t)face_idx << 48) ^ sz26;
    hb_font_t* hb_font = nullptr;
    auto hfit = hb_fonts_.find(hfkey);
    if (hfit != hb_fonts_.end()) {
        hb_font = reinterpret_cast<hb_font_t*>(hfit->second);
    } else {
        hb_font = hb_ft_font_create(face, nullptr);
        hb_fonts_[hfkey] = hb_font;
    }
    if (!hb_font) {
        std::fprintf(stderr, "[TEXTSHAPER] hb_ft_font_create FAILED size=%.1f\n", size_px);
        auto res = shape_cache_.emplace(key, std::move(result));
        return res.first->second;
    }
    // NOTE: hb_ft_font_create adopts the face's current scale — no explicit
    // hb_ft_font_set_scale call (API removed in newer HarfBuzz).

    // UTF-8 → UTF-32.
    std::u32string u32 = utf8_to_u32(utf8);
    std::vector<FriBidiChar> src(u32.begin(), u32.end());

    // FriBidi: first-strong base direction.
    FriBidiParType base = FRIBIDI_PAR_LTR;
    for (FriBidiChar ch : src) {
        FriBidiCharType t = fribidi_get_bidi_type(ch);
        if (t == FRIBIDI_TYPE_R || t == FRIBIDI_TYPE_AL) { base = FRIBIDI_PAR_RTL; break; }
        if (t == FRIBIDI_TYPE_L) break;
    }
    result.rtl_base = (base == FRIBIDI_PAR_RTL);

    // Visual reorder (handles embedded opposite-direction segments).
    std::vector<FriBidiChar> vis(src.size() + 1);
    FriBidiLevel lvl = fribidi_log2vis(src.data(), (FriBidiStrIndex)src.size(),
                                       &base, vis.data(), nullptr, nullptr, nullptr);
    if (lvl < 0) {
        // Reorder failed — use logical order as-is (degraded but functional).
        vis.assign(src.begin(), src.end());
    }

    // HarfBuzz shaping of the VISUAL sequence.
    // MG-085 (S98) REAL-BUG FIX: the buffer was fed vis.size() = N+1 —
    // the vector is sized src.size()+1 but log2vis fills only src.size()
    // entries, so a PHANTOM U+0000 cluster rode at the end of EVERY
    // shaped string (extra .notdef glyph + garbage advance in every
    // TextView width, and emoji fallback occasionally attaching to the
    // NUL cluster instead of the emoji cluster). Law: shape EXACTLY the
    // visual sequence — hb_buffer_add_utf32 takes src.size().
    hb_buffer_t* buf = hb_buffer_create();
    hb_buffer_add_utf32(buf, vis.data(), (int)src.size(), 0, -1);
    hb_buffer_guess_segment_properties(buf);
    if (getenv("TS_DEBUG"))
        std::fprintf(stderr, "[TS] shape len=%d size=%.2f face=%d hb=%p text='%.24s'\n",
                     (int)src.size(), sz, face_idx, (void*)hb_font, utf8.c_str());
    hb_shape(hb_font, buf, nullptr, 0);

    unsigned gn = 0;
    hb_glyph_info_t* gi = hb_buffer_get_glyph_infos(buf, &gn);
    hb_glyph_position_t* gp = hb_buffer_get_glyph_positions(buf, nullptr);

    result.glyphs.reserve(gn);
    for (unsigned k = 0; k < gn; ++k) {
        ShapedGlyph g;
        g.glyph_id  = gi[k].codepoint;
        g.cluster   = gi[k].cluster;
        g.x_advance = (float)(gp[k].x_advance >> 6);
        g.x_offset  = (float)(gp[k].x_offset >> 6);
        g.y_offset  = (float)(gp[k].y_offset >> 6);
        if (g.glyph_id == 0) result.notdef_count++;
        result.glyphs.push_back(g);
        result.width += g.x_advance;
    }
    hb_buffer_destroy(buf);

    // ------------------------------------------------------------------
    // Emoji fallback (Android font-chain behavior): for every primary
    // .notdef, try NotoColorEmoji at the same cluster. Advances come from
    // the emoji shaping scaled to the requested size.
    // MG-083 (S98): the guard was `notdef_count > 0` — but DejaVu maps
    // U+1F600 to a bogus non-notdef glyph (gid 5857), so a string with
    // ONLY emoji-presentation chars never entered this block and rendered
    // the stray glyph. The emoji-presentation claim (below) is
    // independent of .notdef: run whenever the emoji face is available.
    // ------------------------------------------------------------------
    if (emoji_available_ && emoji_strike_px_ > 0) {
        FT_Face eface = reinterpret_cast<FT_Face>(faces_[kFaceEmoji].ft_face);
        uint32_t esz26 = (uint32_t)emoji_strike_px_ * 64;
        uint64_t ehkey = ((uint64_t)kFaceEmoji << 48) ^ esz26;
        hb_font_t* ehb = nullptr;
        auto eit = hb_fonts_.find(ehkey);
        if (eit != hb_fonts_.end()) ehb = reinterpret_cast<hb_font_t*>(eit->second);
        else { ehb = hb_ft_font_create(eface, nullptr); hb_fonts_[ehkey] = ehb; }
        if (ehb) {
            hb_buffer_t* ebuf = hb_buffer_create();
            // MG-085 (S98): same phantom-NUL law as the primary buffer —
            // shape exactly src.size() visual units.
            hb_buffer_add_utf32(ebuf, vis.data(), (int)src.size(), 0, -1);
            hb_buffer_guess_segment_properties(ebuf);
            hb_shape(ehb, ebuf, nullptr, 0);
            unsigned en = 0;
            hb_glyph_info_t* egi = hb_buffer_get_glyph_infos(ebuf, &en);
            hb_glyph_position_t* egp = hb_buffer_get_glyph_positions(ebuf, nullptr);
            float scale = size_px / (float)emoji_strike_px_;
            std::unordered_map<uint32_t, uint32_t> cluster_to_emoji_gid;
            std::unordered_map<uint32_t, float> cluster_to_emoji_adv;
            for (unsigned k = 0; k < en; ++k) {
                if (egi[k].codepoint != 0) {
                    cluster_to_emoji_gid[egi[k].cluster] = egi[k].codepoint;
                    cluster_to_emoji_adv[egi[k].cluster] = (float)(egp[k].x_advance >> 6) * scale;
                }
            }
            hb_buffer_destroy(ebuf);
            // MG-083 (S98) AOSP emoji-presentation law: a codepoint with
            // Default_Emoji_Presentation renders from the emoji face EVEN
            // when the primary face maps it to a (bogus/blank) glyph —
            // fonts.xml puts NotoColorEmoji in the chain ahead of the
            // sans fallback for these. Without this arm DejaVu's stray
            // U+1F600 mapping swallowed the emoji slot (regression caught
            // by the s98 battery T11/T12).
            auto is_emoji_presentation = [](uint32_t cp) -> bool {
                return (cp >= 0x1F000 && cp <= 0x1FAFF) ||
                       (cp >= 0x2600 && cp <= 0x27BF) ||
                       (cp >= 0x1F1E6 && cp <= 0x1F1FF) ||
                       cp == 0xFE0F || cp == 0x200D;
            };
            for (auto& g : result.glyphs) {
                bool claim = g.glyph_id == 0 ||
                    (g.cluster < vis.size() &&
                     is_emoji_presentation(vis[g.cluster]));
                if (claim) {
                    auto fit = cluster_to_emoji_gid.find(g.cluster);
                    if (fit != cluster_to_emoji_gid.end()) {
                        g.use_emoji = true;
                        g.emoji_gid = fit->second;
                        g.emoji_scale = scale;
                        auto ait = cluster_to_emoji_adv.find(g.cluster);
                        if (ait != cluster_to_emoji_adv.end()) {
                            if (g.glyph_id == 0) {
                                result.width += ait->second - g.x_advance;
                            } else {
                                result.width += ait->second - g.x_advance;
                            }
                            g.x_advance = ait->second;
                        }
                        if (g.glyph_id == 0) result.notdef_count--;
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------------
    // R-NEW-398 (S78, F-153): CJK ideograph fallback — the AOSP fonts.xml
    // fallback-chain law. DejaVu/FreeSerif carry no (full) CJK coverage, so
    // every CJK cluster previously stayed .notdef (tofu or, at the dialog
    // painter, 0 painted pixels). For every remaining .notdef cluster, look
    // the ORIGINAL codepoint up in the CJK fallback face (WenQuanYi Zen
    // Hei): CJK ideographs are single-codepoint — no complex shaping — so
    // a direct charmap lookup + advance swap is the exact AOSP behavior.
    // Consumer: snake game-over dialog labels 重新开始/退出 (F-153), and
    // every future CJK-capable consumer (consumer-independent, S78 §6).
    // ------------------------------------------------------------------
    if (result.notdef_count > 0 && cjk_available_) {
        FT_Face cface = reinterpret_cast<FT_Face>(faces_[kFaceCJK].ft_face);
        if (FT_Set_Pixel_Sizes(cface, 0, (FT_UInt)std::lround(size_px)) == 0) {
            for (auto& g : result.glyphs) {
                if (g.glyph_id != 0 || g.use_emoji) continue;
                if (g.cluster >= vis.size()) continue;
                FT_UInt cg = FT_Get_Char_Index(cface, vis[g.cluster]);
                if (!cg) continue;
                if (FT_Load_Glyph(cface, cg, FT_LOAD_DEFAULT)) continue;
                float cadv = (float)(cface->glyph->advance.x >> 6);
                result.width += cadv - g.x_advance;
                g.x_advance = cadv;
                g.use_cjk = true;
                g.cjk_gid = (uint32_t)cg;
                result.notdef_count--;
            }
        }
    }

    // ------------------------------------------------------------------
    // F-NEW-422 (CONT-101 T5): GENERAL SCRIPT FALLBACK — the AOSP
    // fonts.xml chain tail. ROOT CAUSE (c99tx PRE probe): the only script
    // fallbacks were emoji + CJK; Arabic (and every other script covered
    // by FreeSerif — Hebrew, extended Cyrillic/Greek/…) stayed .notdef →
    // blank/tofu text for the whole RTL corpus family (DroidSansMono
    // carries ZERO Arabic glyphs; FreeSerif carries the joined forms).
    // For every remaining .notdef cluster, re-shape the VISUAL sequence
    // with the fallback face's hb_font: clusters that yield real glyphs
    // are claimed (Arabic init/medi/fina joining comes from the
    // fallback's GSUB — NOT a plain charmap swap). Same claim pattern as
    // the emoji arm above.
    // ------------------------------------------------------------------
    if (result.notdef_count > 0 && fallback_available_) {
        FT_Face fface = reinterpret_cast<FT_Face>(
            faces_[kFaceFallback].ft_face);
        if (FT_Set_Pixel_Sizes(fface, 0,
                               (FT_UInt)std::lround(sz)) == 0) {
            uint32_t fsz26 = (uint32_t)std::lround(size_px * 64.0f);
            uint64_t fhkey = ((uint64_t)kFaceFallback << 48) ^ fsz26;
            hb_font_t* fhb = nullptr;
            auto fit = hb_fonts_.find(fhkey);
            if (fit != hb_fonts_.end())
                fhb = reinterpret_cast<hb_font_t*>(fit->second);
            else {
                fhb = hb_ft_font_create(fface, nullptr);
                hb_fonts_[fhkey] = fhb;
            }
            if (fhb) {
                hb_buffer_t* fbuf = hb_buffer_create();
                // MG-085 law: shape EXACTLY src.size() visual units.
                hb_buffer_add_utf32(fbuf, vis.data(), (int)src.size(), 0, -1);
                hb_buffer_guess_segment_properties(fbuf);
                hb_shape(fhb, fbuf, nullptr, 0);
                unsigned fn = 0;
                hb_glyph_info_t* fgi =
                    hb_buffer_get_glyph_infos(fbuf, &fn);
                hb_glyph_position_t* fgp =
                    hb_buffer_get_glyph_positions(fbuf, nullptr);
                std::unordered_map<uint32_t, uint32_t> cluster_to_fg;
                std::unordered_map<uint32_t, float> cluster_to_fadv;
                for (unsigned k = 0; k < fn; ++k) {
                    if (fgi[k].codepoint != 0) {
                        cluster_to_fg[fgi[k].cluster] = fgi[k].codepoint;
                        cluster_to_fadv[fgi[k].cluster] =
                            (float)(fgp[k].x_advance >> 6);
                    }
                }
                hb_buffer_destroy(fbuf);
                for (auto& g : result.glyphs) {
                    if (g.glyph_id != 0 || g.use_emoji || g.use_cjk) continue;
                    auto git = cluster_to_fg.find(g.cluster);
                    if (git == cluster_to_fg.end()) continue;
                    auto ait = cluster_to_fadv.find(g.cluster);
                    float fadv = ait != cluster_to_fadv.end()
                                     ? ait->second : g.x_advance;
                    result.width += fadv - g.x_advance;
                    g.x_advance = fadv;
                    g.use_fallback = true;
                    g.fallback_gid = git->second;
                    result.notdef_count--;
                }
            }
        }
    }

    auto res = shape_cache_.emplace(key, std::move(result));
    return res.first->second;
}

float TextShaper::line_height(float size_px, bool bold) const {
    (void)bold;
    // G36 law (was: size*1.2 ad-hoc): Android Paint.getFontMetricsInt(null)
    // returns descent - ascent (TextView.getLineHeight uses this value).
    float a, d, lh;
    metrics(size_px, bold, FACE_SYSTEM, &a, &d, &lh);
    return lh;
}

int TextShaper::resolve_face(bool bold, int face_idx) const {
    if (face_idx == FACE_APP) {
        int idx = bold ? app_bold_idx_ : app_regular_idx_;
        if (idx < 0) idx = (app_regular_idx_ >= 0) ? app_regular_idx_ : app_bold_idx_;
        if (idx >= 0) {
            // §7 structured diagnostics: one-shot FONT_RESOLUTION evidence.
            if (!font_resolved_logged_) {
                font_resolved_logged_ = true;
                const auto& f = app_faces_[idx - kBaseFaceCount];
                std::fprintf(stderr,
                             "FONT_RESOLUTION source=APK_ASSETS face_id=%d bold=%d path=%s\n",
                             idx, bold ? 1 : 0, f.path.c_str());
            }
            return idx;
        }
        // No app face registered (or registration failed): fall back to the
        // system family — same behavior as Android's default font chain.
        // §7: silent fallback is FORBIDDEN — emit the resolution line.
        if (!font_resolved_logged_) {
            font_resolved_logged_ = true;
            std::fprintf(stderr,
                         "FONT_RESOLUTION source=SYSTEM_FALLBACK bold=%d "
                         "reason=no_app_face_registered\n", bold ? 1 : 0);
        }
        return bold ? kFaceBold : kFaceRegular;
    }
    if (face_idx == FACE_SYSTEM) {
        if (!font_resolved_logged_) {
            font_resolved_logged_ = true;
            std::fprintf(stderr,
                         "FONT_RESOLUTION source=SYSTEM bold=%d (app did not "
                         "request an app face)\n", bold ? 1 : 0);
        }
        return bold ? kFaceBold : kFaceRegular;
    }
    if (face_idx >= 0 && face_idx < kBaseFaceCount + (int)app_faces_.size())
        return face_idx;
    return bold ? kFaceBold : kFaceRegular;
}

// ---------------------------------------------------------------------------
// G32 — system font family resolution (AOSP fonts.xml law).
// fonts.xml@android-14.0.0_r50 L253-257:
//     <family name="monospace"> -> DroidSansMono.ttf
//     <alias name="sans-serif-monospace" to="monospace" />
//     <alias name="monaco" to="monospace" />
// plus the classic families: sans-serif (default), serif.
// ---------------------------------------------------------------------------
int TextShaper::resolve_family(const std::string& family, bool bold) const {
    // lowercase compare (Android family names are case-insensitive).
    std::string f;
    f.reserve(family.size());
    for (char c : family) f += (char)std::tolower((unsigned char)c);

    if (f == "monospace" || f == "sans-serif-monospace" || f == "monaco") {
        if (faces_[kFaceMonospace].ft_face) {
            static std::once_flag once;
            std::call_once(once, [] {
                std::fprintf(stderr,
                    "FONT_RESOLUTION source=SYSTEM family=monospace "
                    "font=DroidSansMono.ttf (AOSP fonts.xml law)\n");
            });
            return kFaceMonospace;
        }
        std::fprintf(stderr,
            "FONT_RESOLUTION family=monospace FAILED: DroidSansMono.ttf not "
            "loaded — falling back to default sans (REPORTED)\n");
        return bold ? kFaceBold : kFaceRegular;
    }
    if (f == "serif") return kFaceFallback;
    if (f == "serif-monospace" || f == "courier" || f == "courier new") {
        // AOSP maps serif-monospace to CutiveMono; the system image here has
        // no Cutive Mono — FreeSerif is the closest serif face. REPORTED.
        static std::once_flag once2;
        std::call_once(once2, [] {
            std::fprintf(stderr,
                "FONT_RESOLUTION family=serif-monospace -> FreeSerif "
                "(CutiveMono not shipped in this system image)\n");
        });
        return kFaceFallback;
    }
    if (f.empty() || f == "sans-serif" || f == "sans" || f == "sans-serif-light"
        || f == "sans-serif-thin" || f == "sans-serif-condensed"
        || f == "sans-serif-medium" || f == "sans-serif-black"
        || f == "sans-serif-condensed-light" || f == "default")
        return bold ? kFaceBold : kFaceRegular;
    // Unknown family: Android would match against fonts.xml families and
    // fall back to the default sans — we do the same, LOUDLY.
    std::fprintf(stderr,
        "FONT_RESOLUTION family='%s' unknown -> default sans (REPORTED)\n",
        family.c_str());
    return bold ? kFaceBold : kFaceRegular;
}

bool TextShaper::has_family(const std::string& family) const {
    std::string f;
    f.reserve(family.size());
    for (char c : family) f += (char)std::tolower((unsigned char)c);
    if (f == "monospace" || f == "sans-serif-monospace" || f == "monaco")
        return faces_[kFaceMonospace].ft_face != nullptr;
    if (f == "serif" || f == "serif-monospace") return true;
    return true;  // sans/default always available
}

// ---------------------------------------------------------------------------
// G36 — Android Paint.FontMetrics law.
//   ascent/descent: the single-spaced line box — FreeType's scaled
//     size metrics (which read hhea, honoring OS/2 USE_TYPO_METRICS exactly
//     like the AOSP/hb chain does for fonts without that flag).
//   top/bottom: the maximum extents used by TextView's includeFontPadding:
//     OS/2 usWinAscent/usWinDescent when available (that is what "top is
//     the maximum distance above the baseline" means in Paint.FontMetrics),
//     clamped to be at least as far out as ascent/descent.
//   leading: bottom - descent + top - ascent (Paint.FontMetrics.leading).
// ---------------------------------------------------------------------------
FontMetrics TextShaper::font_metrics(float size_px, bool bold, int face_idx) const {
    FontMetrics out;
    int rf = resolve_face(bold, face_idx);
    FT_Face face = nullptr;
    if (rf >= 0 && rf < kBaseFaceCount)
        face = reinterpret_cast<FT_Face>(faces_[rf].ft_face);
    else if (rf >= kBaseFaceCount && rf < kBaseFaceCount + (int)app_faces_.size())
        face = reinterpret_cast<FT_Face>(app_faces_[rf - kBaseFaceCount].ft_face);

    float a = size_px * 0.9f, d = size_px * 0.25f;  // degenerate fallback
    if (face && FT_Set_Pixel_Sizes(face, 0, (FT_UInt)std::lround(size_px)) == 0) {
        // Paint JNI law (android-14 Paint.cpp): ascent/descent ints are
        // CEILed in magnitude from the float metrics (getFontMetricsInt);
        // FreeType's 26.6 size metrics are already grid-fit, but >> 6
        // floors the descent — use ceil to match Android's box exactly.
        a = (float)std::ceil(face->size->metrics.ascender / 64.0);
        d = (float)std::ceil(-face->size->metrics.descender / 64.0);
    }
    // OS/2 win extents (rounded like the size metrics: px = units*size/upem).
    // FT_Get_Sfnt_Table returns a pointer INTO the face — cheap, no cache
    // (the extents depend on the requested size, so caching would be wrong).
    float top = a, bottom = d;
    if (face && rf >= 0 && rf < kBaseFaceCount) {
        TT_OS2* os2 = static_cast<TT_OS2*>(
            FT_Get_Sfnt_Table(face, ft_sfnt_os2));
        if (os2 && os2->version != 0xFFFF && face->units_per_EM > 0) {
            float s = std::lround(size_px) / (float)face->units_per_EM;
            top = std::ceil(os2->usWinAscent * s);
            bottom = std::ceil(os2->usWinDescent * s);
        }
    }
    // top/bottom are the MAXIMUM extents: never tighter than ascent/descent.
    if (top < a) top = a;
    if (bottom < d) bottom = d;
    out.ascent = -a;
    out.descent = d;
    out.top = -top;
    out.bottom = bottom;
    out.leading = (bottom - d) + (a - top);
    return out;
}

// ---------------------------------------------------------------------------
// G47 — AOSP StaticLayout line-box law (StaticLayout.java out(),
// android-14.0.0_r50):
//     if (firstLine && includePad) above = top;
//     if (lastLine && includePad) below = bottom;
//     extra = (below - above) * (spacingmult - 1) + spacingadd
//             for every non-last line (needMultiply && !lastLine);
//     v += (below + extra) - above;
// ---------------------------------------------------------------------------
std::vector<float> staticlayout_line_boxes(int line_count,
                                           const FontMetrics& fm,
                                           float spacing_mult, float spacing_add,
                                           bool include_pad) {
    std::vector<float> boxes;
    if (line_count <= 0) return boxes;
    boxes.reserve((size_t)line_count);
    for (int k = 0; k < line_count; ++k) {
        bool first = (k == 0);
        bool last = (k == line_count - 1);
        float above = fm.ascent;
        float below = fm.descent;
        if (include_pad && first) above = fm.top;
        if (include_pad && last) below = fm.bottom;
        float extra = 0.0f;
        if (spacing_mult != 1.0f || spacing_add != 0.0f) {
            if (!last)  // (addLastLineLineSpacing || !lastLine) — default false
                extra = (below - above) * (spacing_mult - 1.0f) + spacing_add;
        }
        boxes.push_back((below + extra) - above);
    }
    return boxes;
}

void TextShaper::metrics(float size_px, bool bold, int face_idx,
                         float* ascent, float* descent, float* line_height) const {
    int rf = resolve_face(bold, face_idx);
    FT_Face face = nullptr;
    if (rf >= 0 && rf < kBaseFaceCount)
        face = reinterpret_cast<FT_Face>(faces_[rf].ft_face);
    else if (rf >= kBaseFaceCount && rf < kBaseFaceCount + (int)app_faces_.size())
        face = reinterpret_cast<FT_Face>(app_faces_[rf - kBaseFaceCount].ft_face);
    float a = size_px * 0.9f, d = size_px * 0.25f;
    if (face) {
        // Read vertical metrics at this pixel size (setting the size is
        // side-effect-tolerant: shaping/drawing set it again).
        if (!FT_Set_Pixel_Sizes(face, 0, (FT_UInt)std::lround(size_px))) {
            float fa = (float)(face->size->metrics.ascender  >> 6);
            float fd = (float)(-(face->size->metrics.descender >> 6));
            if (fa > 0) a = fa;
            if (fd > 0) d = fd;
        }
    }
    if (ascent) *ascent = a;
    if (descent) *descent = d;
    // G36 law (was: +max(1, 5% of size) ad-hoc leading): the Android
    // single-line box is exactly descent - ascent (Paint.getFontMetricsInt).
    // a/d here are magnitudes (a>0 above baseline, d>0 below).
    if (line_height) *line_height = a + d;
}

int TextShaper::register_app_font_memory(const std::vector<uint8_t>& bytes,
                                         const std::string& debug_name, bool is_bold) {
    // FONT-PIPE-002 follow-up (#605): app fonts load from APK bytes
    // INDEPENDENTLY of the system chain (AOSP createFromAsset law) — the
    // guard keys on the FreeType library, not on the system-tree health.
    if (!ft_lib_ || bytes.empty()) return -1;
    // S114 lifetime law (FT_New_Memory_Face contract): the face does NOT
    // copy the buffer — it keeps the raw pointer. The kept copy must be the
    // SAME allocation the face reads; copying AFTER FT_New_Memory_Face left
    // the face on the caller's dead local vector (the @font-face registration
    // passed a fetch_asset local — the RedditMono VF shaped garbage and
    // hb_shape SIGSEGV'd on its first call).
    auto keep = std::make_shared<std::vector<uint8_t>>(bytes);
    FT_Face face = nullptr;
    if (FT_New_Memory_Face(reinterpret_cast<FT_Library>(ft_lib_),
                           keep->data(), (FT_Long)keep->size(), 0, &face)) {
        std::fprintf(stderr, "[TEXTSHAPER] register_app_font: FT_New_Memory_Face FAILED %s\n",
                     debug_name.c_str());
        return -1;
    }
    Face f;
    f.ft_face = face;
    f.units_per_em = face->units_per_EM;
    f.path = debug_name;
    f.bytes = keep;   // the exact buffer the face points at — outlives the face
    app_faces_.push_back(std::move(f));
    int idx = kBaseFaceCount + (int)app_faces_.size() - 1;
    if (is_bold) {
        if (app_bold_idx_ < 0) app_bold_idx_ = idx;
    } else {
        if (app_regular_idx_ < 0) app_regular_idx_ = idx;
    }
    std::fprintf(stderr, "[TEXTSHAPER] app font registered idx=%d bold=%d source=%s\n",
                 idx, is_bold ? 1 : 0, debug_name.c_str());
    return idx;
}

int TextShaper::app_face_index_for_name(const std::string& name) const {
    if (name.empty()) return -1;
    // Exact entry-name match first (the registration scan keyed faces by
    // the APK entry: "assets/fonts/x.ttf", "res/UJ.ttf").
    for (size_t i = 0; i < app_faces_.size(); i++) {
        if (app_faces_[i].path == name)
            return kBaseFaceCount + (int)i;
    }
    // Suffix match ("fonts/x.ttf" against "assets/fonts/x.ttf").
    for (size_t i = 0; i < app_faces_.size(); i++) {
        const std::string& p = app_faces_[i].path;
        if (p.size() > name.size() &&
            p.compare(p.size() - name.size(), name.size(), name) == 0 &&
            p[p.size() - name.size() - 1] == '/')
            return kBaseFaceCount + (int)i;
    }
    return -1;
}

int TextShaper::register_app_font(const std::string& font_path, bool is_bold) {
    if (!available_) return -1;
    std::FILE* fp = std::fopen(font_path.c_str(), "rb");
    if (!fp) {
        std::fprintf(stderr, "[TEXTSHAPER] register_app_font: cannot open %s\n",
                     font_path.c_str());
        return -1;
    }
    std::vector<uint8_t> bytes;
    std::fseek(fp, 0, SEEK_END);
    long sz = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (sz <= 0) { std::fclose(fp); return -1; }
    bytes.resize((size_t)sz);
    if (std::fread(bytes.data(), 1, (size_t)sz, fp) != (size_t)sz) {
        std::fclose(fp); return -1;
    }
    std::fclose(fp);
    return register_app_font_memory(bytes, font_path, is_bold);
}

// ---------------------------------------------------------------------------
// glyph raster cache: (face, size, gid) → 8-bit coverage bitmap
// ---------------------------------------------------------------------------
static uint64_t raster_key(int face_idx, float size_px, uint32_t gid) {
    uint32_t szq = (uint32_t)std::lround(size_px * 4.0f);
    return ((uint64_t)(uint32_t)face_idx << 56)
         ^ ((uint64_t)(szq & 0xFFFFFF) << 24)
         ^ (uint64_t)(gid & 0xFFFFFF);
}

static bool raster_glyph(FT_Face face, uint32_t gid, float size_px,
                         RasterPub* out, bool want_color = false) {
    if (want_color) {
        // CBDT/CBLC color bitmap path (NotoColorEmoji). The face is already
        // FT_Select_Size'd to the chosen strike; do NOT call Set_Pixel_Sizes.
        if (FT_Load_Glyph(face, gid, FT_LOAD_COLOR)) return false;
        FT_GlyphSlot g = face->glyph;
        FT_Bitmap& bm = g->bitmap;
        if (bm.pixel_mode != FT_PIXEL_MODE_BGRA) {
            // No color bitmap at this gid — signal caller to try grayscale.
            return false;
        }
        out->color = true;
        out->w = (int)bm.width;
        out->h = (int)bm.rows;
        out->left = g->bitmap_left;
        out->top = g->bitmap_top;
        out->bgra.assign((size_t)bm.width * bm.rows * 4, 0);
        for (unsigned ry = 0; ry < bm.rows; ++ry) {
            memcpy(&out->bgra[(size_t)ry * bm.width * 4],
                   bm.buffer + (size_t)ry * bm.pitch,
                   (size_t)bm.width * 4);
        }
        return true;
    }
    if (FT_Set_Pixel_Sizes(face, 0, (FT_UInt)std::lround(size_px))) return false;
    if (FT_Load_Glyph(face, gid, FT_LOAD_DEFAULT)) return false;
    if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL)) return false;
    FT_GlyphSlot g = face->glyph;
    FT_Bitmap& bm = g->bitmap;
    out->w = (int)bm.width;
    out->h = (int)bm.rows;
    out->left = g->bitmap_left;
    out->top = g->bitmap_top;
    out->color = false;
    out->alpha.assign((size_t)out->w * out->h, 0);
    if (bm.buffer) {
        for (int ry = 0; ry < out->h; ++ry) {
            for (int rx = 0; rx < out->w; ++rx) {
                uint8_t a;
                if (bm.pixel_mode == FT_PIXEL_MODE_GRAY) {
                    a = bm.buffer[(size_t)ry * bm.pitch + rx];
                } else if (bm.pixel_mode == FT_PIXEL_MODE_MONO) {
                    const uint8_t* row = bm.buffer + (size_t)ry * bm.pitch;
                    a = ((row[rx >> 3] >> (7 - (rx & 7))) & 1) ? 255 : 0;
                } else {
                    a = bm.buffer[(size_t)ry * bm.pitch + rx];
                }
                out->alpha[(size_t)ry * out->w + rx] = a;
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// draw(): shape + raster + alpha-blend blit
// ---------------------------------------------------------------------------
void TextShaper::draw(renderer::FrameBuffer& fb, const std::string& utf8,
                      float x, float y_baseline, float size_px,
                      const renderer::RGBA& color, bool bold, int face_idx) {
    draw(fb, utf8, x, y_baseline, size_px, color, bold, face_idx,
         INT_MIN, INT_MIN, INT_MAX, INT_MAX);
}

// F-NEW-877c: the clipped variant — every glyph-pixel write passes the
// box test (the F-NEW-421 L1 law, second site). clip = INT_MIN..INT_MAX
// means unclipped (the legacy draw above).
void TextShaper::draw(renderer::FrameBuffer& fb, const std::string& utf8,
                      float x, float y_baseline, float size_px,
                      const renderer::RGBA& color, bool bold, int face_idx,
                      int cl_l, int cl_t, int cl_r, int cl_b) {
    const ShapedText& st = shape(utf8, size_px, bold, face_idx);
    if (getenv("MINIANDROID_S109_BITMAP")) {
        std::fprintf(stderr, "[S109-SHAPE] draw '%s' glyphs=%zu avail=%d at (%f,%f) size=%f color=(%d,%d,%d,%d)\n",
                     utf8.substr(0, 24).c_str(), st.glyphs.size(), (int)available_,
                     (double)x, (double)y_baseline, (double)size_px,
                     color.r, color.g, color.b, color.a);
    }
    if (!available_ || st.glyphs.empty()) return;

    face_idx = resolve_face(bold, face_idx);
    FT_Face face = nullptr;
    if (face_idx >= 0 && face_idx < kBaseFaceCount)
        face = reinterpret_cast<FT_Face>(faces_[face_idx].ft_face);
    else if (face_idx >= kBaseFaceCount &&
             face_idx < kBaseFaceCount + (int)app_faces_.size())
        face = reinterpret_cast<FT_Face>(
            app_faces_[face_idx - kBaseFaceCount].ft_face);
    if (!face) face = reinterpret_cast<FT_Face>(faces_[kFaceRegular].ft_face);
    FT_Face eface = reinterpret_cast<FT_Face>(faces_[kFaceEmoji].ft_face);

    std::lock_guard<std::mutex> lock(mtx_);
    float pen_x = x;
    for (const auto& g : st.glyphs) {
        if (g.use_emoji && emoji_available_ && eface) {
            // ----- color emoji (CBDT) path -----
            uint64_t rk = raster_key(kFaceEmoji, (float)emoji_strike_px_, g.emoji_gid);
            auto rit = rasters_.find(rk);
            if (rit == rasters_.end()) {
                RasterPub pub;
                if (raster_glyph(eface, g.emoji_gid, (float)emoji_strike_px_, &pub,
                                 /*want_color=*/true)) {
                    rit = rasters_.emplace(rk, std::move(pub)).first;
                }
            }
            if (rit != rasters_.end()) {
                const auto& r = rit->second;
                // Scale strike bitmap down to requested size (nearest).
                int dw = std::max(1, (int)std::lround(r.w * g.emoji_scale));
                int dh = std::max(1, (int)std::lround(r.h * g.emoji_scale));
                int gx = (int)std::lround(pen_x + g.x_offset);
                int gy = (int)std::lround(y_baseline - g.y_offset)
                       - (int)std::lround(r.top * g.emoji_scale) - dh / 4;
                for (int dy = 0; dy < dh; ++dy) {
                    int sy = (dy * r.h) / dh;
                    for (int dx = 0; dx < dw; ++dx) {
                        // F-NEW-877c: the child-bounds clip.
                        if (gx + dx < cl_l || gx + dx >= cl_r ||
                            gy + dy < cl_t || gy + dy >= cl_b)
                            continue;
                        int sx = (dx * r.w) / dw;
                        const uint8_t* p = &r.bgra[(sy * r.w + sx) * 4];
                        // FreeType CBDT: premultiplied BGRA.
                        uint8_t a = p[3];
                        if (!a) continue;
                        uint8_t b = std::min(255, (int)p[0] * 255 / a);
                        uint8_t gr = std::min(255, (int)p[1] * 255 / a);
                        uint8_t rr = std::min(255, (int)p[2] * 255 / a);
                        fb.set_pixel(gx + dx, gy + dy,
                                     renderer::RGBA{rr, gr, b, a});
                    }
                }
            }
            pen_x += g.x_advance;
            continue;
        }
        // ----- grayscale path (with R-NEW-398 CJK fallback) -----
        FT_Face use_face = face;
        int use_face_idx = face_idx;
        uint32_t use_gid = g.glyph_id;
        if (g.use_cjk && cjk_available_) {
            use_face = reinterpret_cast<FT_Face>(faces_[kFaceCJK].ft_face);
            use_face_idx = kFaceCJK;
            use_gid = g.cjk_gid;
        }
        // F-NEW-422: general script fallback (Arabic/Hebrew/… via FreeSerif).
        if (g.use_fallback && fallback_available_) {
            use_face = reinterpret_cast<FT_Face>(
                faces_[kFaceFallback].ft_face);
            use_face_idx = kFaceFallback;
            use_gid = g.fallback_gid;
        }
        uint64_t rk = raster_key(use_face_idx, size_px, use_gid);
        auto rit = rasters_.find(rk);
        if (rit == rasters_.end()) {
            RasterPub pub;
            if (raster_glyph(use_face, use_gid, size_px, &pub)) {
                rit = rasters_.emplace(rk, std::move(pub)).first;
            }
        }
        if (rit != rasters_.end()) {
            const auto& r = rit->second;
            if (getenv("MINIANDROID_S109_BITMAP") && r.h > 0) {
                std::fprintf(stderr, "[S109-GLYPH] gid=%u raster %dx%d at (%d,%d)\n",
                             (unsigned)use_gid, r.w, r.h,
                             (int)(pen_x + g.x_offset) + r.left,
                             (int)std::lround(y_baseline - g.y_offset) - r.top);
            }
            if (r.color) {
                // Color raster reached via grayscale key — blit as color.
                int gx = (int)std::lround(pen_x + g.x_offset);
                int gy = (int)std::lround(y_baseline - g.y_offset) - r.top;
                for (int ry = 0; ry < r.h; ++ry) {
                    for (int rx = 0; rx < r.w; ++rx) {
                        // F-NEW-877c: the child-bounds clip.
                        if (gx + rx < cl_l || gx + rx >= cl_r ||
                            gy + ry < cl_t || gy + ry >= cl_b)
                            continue;
                        const uint8_t* p = &r.bgra[(ry * r.w + rx) * 4];
                        uint8_t a = p[3];
                        if (!a) continue;
                        uint8_t b = std::min(255, (int)p[0] * 255 / a);
                        uint8_t gr = std::min(255, (int)p[1] * 255 / a);
                        uint8_t rr = std::min(255, (int)p[2] * 255 / a);
                        fb.set_pixel(gx + rx, gy + ry, renderer::RGBA{rr, gr, b, a});
                    }
                }
            } else {
                int gx = (int)std::lround(pen_x + g.x_offset) + r.left;
                int gy = (int)std::lround(y_baseline - g.y_offset) - r.top;
                for (int ry = 0; ry < r.h; ++ry) {
                    for (int rx = 0; rx < r.w; ++rx) {
                        // F-NEW-877c: the child-bounds clip.
                        if (gx + rx < cl_l || gx + rx >= cl_r ||
                            gy + ry < cl_t || gy + ry >= cl_b)
                            continue;
                        uint8_t a = r.alpha[(size_t)ry * r.w + rx];
                        if (!a) continue;
                        renderer::RGBA px = color;
                        px.a = (uint8_t)((px.a * a) / 255);
                        fb.set_pixel(gx + rx, gy + ry, px);
                    }
                }
            }
        }
        pen_x += g.x_advance;
    }
}

}  // namespace fonts
}  // namespace miniandroid

namespace miniandroid {
namespace fonts {

// ---------------------------------------------------------------------------
// layout_text — word-wrapped block layout from REAL shaped advances.
// Greedy wrap on spaces (Android TextView/StaticLayout simplified): explicit
// '\n' always breaks; a word wider than max_width gets its own line (no
// mid-word break — same as a TextView without breakWords). Trailing spaces
// are trimmed for measurement. max_lines > 0 caps the number of lines.
// ---------------------------------------------------------------------------
TextLayout layout_text(const std::string& utf8, float size_px, bool bold,
                       float max_width_px, int max_lines, int face_idx,
                       float spacing_mult, float spacing_add_px,
                       bool include_pad, bool elegant_height,
                       int ellipsize) {
    TextLayout out;
    auto& sh = TextShaper::instance();
    // G36/G47: Android Paint.FontMetrics + StaticLayout line-box law.
    FontMetrics fm = sh.font_metrics(size_px, bold, face_idx);
    if (elegant_height) {
        // G36: Paint.setElegantTextHeight — the font's own hhea box becomes
        // the font-padding extents (no win-clamped maximum).
        fm.top = fm.ascent;
        fm.bottom = fm.descent;
        fm.leading = 0.0f;
    }
    out.ascent = -fm.ascent;      // store as POSITIVE magnitude (draw law)
    out.descent = fm.descent;
    out.line_height = fm.descent - fm.ascent;
    if (utf8.empty()) {
        // Keep the law-computed single-line box even for empty text so
        // callers measuring a blank TextView match Android's line height.
        out.line_above.push_back(-fm.top);
        out.line_boxes.push_back(fm.bottom - fm.top);
        return out;
    }

    auto line_width = [&](const std::string& s) -> float {
        if (s.empty()) return 0.0f;
        return sh.shape(s, size_px, bold, face_idx).width;
    };

    size_t i = 0;
    bool capped = false;
    bool dropped = false;  // MG-073: text exists beyond the drawn block
    // MG-073 (S98): AOSP singleLine / maxLines=1 law (TextView.java
    // setSingleLine → mSingleLine, Layout: NO word wrap on a single-line
    // TextView — the text stays ONE line; overflow is handled by the
    // ellipsize policy (or clipped). Word-wrapping a max_lines==1 block
    // silently DROPPED every word past the first overflow — the T6
    // regression this fixes.
    if (max_lines == 1) {
        size_t j = utf8.find('\n', i);
        std::string seg = (j == std::string::npos) ? utf8.substr(i)
                                                   : utf8.substr(i, j - i);
        // Trailing spaces trimmed for measurement (same wrap law).
        while (!seg.empty() && seg.back() == ' ') seg.pop_back();
        out.lines.push_back({seg, line_width(seg)});
        // F-NEW-887 (S44): the single-line source anchor — the kept
        // segment's range in the ORIGINAL input (the dropped tail beyond
        // the explicit '\n' is excluded; the ellipsis policy below may
        // still rewrite the text — the word-align draw then verifies and
        // degrades each word honestly).
        out.lines.back().src_start = i;
        out.lines.back().src_end = i + seg.size();
        if (j != std::string::npos) dropped = true;
        capped = j != std::string::npos;
    }
    while (i <= utf8.size() && !capped && max_lines != 1) {
        // Find next explicit break.
        size_t j = utf8.find('\n', i);
        std::string seg = (j == std::string::npos) ? utf8.substr(i)
                                                   : utf8.substr(i, j - i);
        // Greedy word wrap within seg.
        std::string line, word;
        // F-NEW-887 (S44): the source-anchor tracking — word_src_* is the
        // current word's byte range in utf8, line_src_* the accumulating
        // line's. Pure metadata: never affects a decision, the wrap law,
        // or any width.
        size_t word_src_start = i, word_src_end = i;
        size_t line_src_start = i, line_src_end = i;
        auto flush_word = [&]() {
            if (word.empty()) return;
            std::string probe = line.empty() ? word : (line + ' ' + word);
            if (max_width_px > 0 && !line.empty() &&
                line_width(probe) > max_width_px) {
                out.lines.push_back({line, line_width(line)});
                out.lines.back().src_start = line_src_start;
                out.lines.back().src_end = line_src_end;
                if (max_lines > 0 && (int)out.lines.size() >= max_lines) {
                    line.clear(); word.clear(); capped = true; dropped = true;
                    return;
                }
                line = word;
                line_src_start = word_src_start;
                line_src_end = word_src_end;
            } else {
                if (line.empty()) line_src_start = word_src_start;
                line = probe;
                line_src_end = word_src_end;
            }
            word.clear();
        };
        for (size_t k = 0; k < seg.size(); ++k) {
            const char c = seg[k];
            if (c == ' ') {
                flush_word();
            } else {
                if (word.empty()) word_src_start = i + k;
                word += c;
                word_src_end = i + k + 1;
            }
            if (capped) break;
        }
        if (capped) break;
        flush_word();
        // S106 (MG-074) FIX: when flush_word() hit the max_lines cap it
        // clears `line` and sets capped — the unconditional trailing push
        // then emitted an EXTRA EMPTY line (lines.size() == max_lines + 1),
        // violating the AOSP StaticLayout law lines.size() <= maxLines.
        // Push only when the cap was NOT reached in this segment.
        if (!capped) {
            out.lines.push_back({line, line_width(line)});
            out.lines.back().src_start = line_src_start;
            out.lines.back().src_end = line_src_end;
        }
        if (max_lines > 0 && (int)out.lines.size() >= max_lines) {
            // MG-073: max_lines hit at a segment boundary. Text is dropped
            // only when more segments (explicit '\n' parts) remain.
            if (j != std::string::npos) dropped = true;
            break;
        }
        if (j == std::string::npos) break;
        i = j + 1;
    }
    // ------------------------------------------------------------------
    // MG-073 (S98): AOSP TextView ellipsize law — TextUtils.ellipsize
    // (TextUtils.java L1600+, TextView L1400+ draw path). When the layout
    // DROPS text (max_lines cap or remaining segments) or the LAST drawn
    // line is wider than the content box, the over-wide last line is
    // truncated with the U+2026 ellipsis so the drawn string fits INSIDE
    // the available width:
    //   END    (3): [prefix…]   — keep the head (the TextView default UI)
    //   START  (1): […suffix]   — keep the tail
    //   MIDDLE (2): [pre…post]  — keep both halves
    // The kept span shrinks one UTF-8 code point at a time until
    // measure(kept + ellipsis) fits (AOSP binary-searches the same
    // invariant against mLayout). MARQUEE (4) is NOT a static truncation —
    // it needs the animator; recorded as the honest future family.
    // ------------------------------------------------------------------
    if (ellipsize >= 1 && ellipsize <= 3 && max_width_px > 0 &&
        !out.lines.empty()) {
        const std::string ELL = "\xE2\x80\xA6";  // U+2026 UTF-8
        float ell_w = line_width(ELL);
        std::string last = out.lines.back().text;
        float last_w = out.lines.back().width;
        bool over = dropped || last_w > max_width_px;
        if (over && ell_w <= max_width_px) {
            auto drop_head_cp = [](std::string& s) {
                size_t k = 1;
                while (k < s.size() && (s[k] & 0xC0) == 0x80) ++k;
                s.erase(0, k);
            };
            auto drop_tail_cp = [](std::string& s) {
                while (!s.empty() && (s.back() & 0xC0) == 0x80) s.pop_back();
                if (!s.empty()) s.pop_back();
            };
            if (ellipsize == 3) {          // END: keep head
                while (!last.empty() &&
                       line_width(last + ELL) > max_width_px)
                    drop_tail_cp(last);
                out.lines.back().text = last + ELL;
            } else if (ellipsize == 1) {   // START: keep tail
                while (!last.empty() &&
                       line_width(ELL + last) > max_width_px)
                    drop_head_cp(last);
                out.lines.back().text = ELL + last;
            } else {                       // MIDDLE: keep both halves
                // AOSP TextUtils.ellipsize MIDDLE law: the result keeps a
                // head AND a tail slice around the ellipsis. Start from a
                // codepoint-mid split (NOT head=whole), then shrink the
                // WIDER side until the composite fits.
                std::string head = last, tail;
                size_t mid = 0;
                while (mid < head.size()) {
                    size_t k = 1;
                    while (mid + k < head.size() && (head[mid + k] & 0xC0) == 0x80) ++k;
                    mid += k;
                    if (mid >= head.size() / 2) { ++mid; break; }
                }
                if (mid < head.size()) {
                    tail = head.substr(mid);
                    head.resize(mid);
                    while (!tail.empty() && (tail.back() & 0xC0) == 0x80) tail.pop_back();
                }
                while (line_width(head + ELL + tail) > max_width_px &&
                       (!head.empty() || !tail.empty())) {
                    if (head.size() >= tail.size()) drop_tail_cp(head);
                    else drop_head_cp(tail);
                }
                out.lines.back().text = head + ELL + tail;
            }
            out.lines.back().width = line_width(out.lines.back().text);
        }
    }
    for (const auto& l : out.lines)
        out.max_line_width = std::max(out.max_line_width, l.width);
    // G47: per-line boxes + baselines per the StaticLayout out() law —
    // identical-metric lines, spacingmult/spacingadd from the TextView attrs,
    // includeFontPadding default true (first line above=fm.top, last
    // below=fm.bottom).
    out.line_boxes = staticlayout_line_boxes((int)out.lines.size(), fm,
                                             spacing_mult, spacing_add_px,
                                             include_pad);
    out.line_above.reserve(out.lines.size());
    for (int k = 0; k < (int)out.lines.size(); ++k) {
        bool first = (k == 0);
        bool last = (k == (int)out.lines.size() - 1);
        float above = fm.ascent;
        if (include_pad && first) above = fm.top;
        // (last-line bottom adjustments affect only the box, not the baseline)
        out.line_above.push_back(-above);
    }
    return out;
}

}  // namespace fonts
}  // namespace miniandroid

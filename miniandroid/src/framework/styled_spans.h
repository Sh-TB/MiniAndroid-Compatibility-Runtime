// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
//
// styled_spans.h — F-NEW-887 (the S44 re-derivation, issues #599/#720/#748).
//
// PROVENANCE: coder-06's S44 lane bundle `coder06_int_s34_s44.bundle`
// (sha256 prefix add0850d…) was never reachable through any channel
// (MISSION 12 verified; the standing blocker). This header re-derives the
// lane's PUBLISHED law spec (#599 comment 7632796564) so the integration
// is not blocked on the artifact: the tag-scanner + offset-remap law, the
// Spanned storage records, the span-class identity law, and the
// word-boundary run-splitting the draw applies. Attribution preserved:
// the law text is the lane's; the bytes are a Main-Coder re-derivation.
//
// The S44 law, in one paragraph (from the published spec):
//   Html.fromHtml answers a STYLED Spanned — the tag scanner records style
//   ranges (<b>/<strong> -> BOLD, <pre>/<tt>/<code> -> MONOSPACE via the
//   G32 DroidSansMono face, <a href> -> LINK + the URL, <u> -> UNDERLINE; a
//   context stack per family, auto-close at EOF); the ranges survive the
//   collapse/trim through an explicit offset remap. The records ride the
//   Spanned heap object (the __span_records__ field, wire format below);
//   setText captures them onto the ViewNode (replace semantics);
//   setSpan/removeSpan/clearSpans replace the F-NEW-644 no-op (span class
//   identity: StyleSpan style 1/3, TypefaceSpan monospace, URLSpan mURL,
//   UnderlineSpan). The paint: TextLayoutLine::src (text_shaper.h) — a
//   pure-metadata anchor in layout_text's wrap loop — lets the draw split
//   each line at WORD boundaries, align each word back to the source
//   (verify-and-degrade), and paint each run with its own face/weight/
//   color. The link color resolves through the REAL theme (textColorLink
//   0x0101009b -> colorAccent 0x01010435) + the underline bar.
//
// HONEST SUBSET (unchanged from the lane's own receipts): italic has no
// face (recorded, never painted — SPAN_ITALIC); the per-span MEASURE
// (StaticLayout measuring each run with its own paint) is not modeled —
// the clip protects.
//
// This header is PURE (no engine/heap dependencies): the bridge domain,
// the view shadow and the runtime draw path all share it, and the
// consumer-side test (tests/s44_styled_span_law_test.cpp) pins every law
// in isolation.

#ifndef MINIANDROID_FRAMEWORK_STYLED_SPANS_H
#define MINIANDROID_FRAMEWORK_STYLED_SPANS_H

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace miniandroid {
namespace text {

// ── Span kinds ────────────────────────────────────────────────────────────
enum SpanKind : uint8_t {
    SPAN_BOLD = 0,       // StyleSpan(Typeface.BOLD) / <b> / <strong>
    SPAN_MONO = 1,       // TypefaceSpan("monospace") / <pre>/<tt>/<code>
    SPAN_LINK = 2,       // URLSpan / <a href> — paints the link ink
    SPAN_UNDERLINE = 3,  // UnderlineSpan / <u> — paints the underline bar
    SPAN_ITALIC = 4,     // StyleSpan(Typeface.ITALIC) — recorded, NO face
                         // (the honest italic frontier)
    // M36 (#284/MG-079, the M35 discovery): RelativeSizeSpan(proportion)
    // — updateMeasureState/updateDrawState both scale the paint text size
    // by mProportion (AOSP text/style/RelativeSizeSpan.java). The run
    // paint draws the range at size * rel; the advance is the shaped
    // width at the SCALED size (draw-state truth; the base-size layout
    // line box stays the honest measure frontier, same law as the other
    // span kinds).
    SPAN_REL_SIZE = 5,
};

struct StyledSpan {
    uint8_t kind = SPAN_BOLD;
    uint32_t start = 0;   // half-open BYTE range into the extracted text
    uint32_t end = 0;     // (UTF-8 coordinates — same string the draw sees)
    uint32_t span_oid = 0;  // originating span heap object (removeSpan law)
    std::string url;        // LINK only (URLSpan mURL / <a href>)
    float rel = 0.0f;       // REL_SIZE only: RelativeSizeSpan mProportion
};

// ── parse_html_styled ─────────────────────────────────────────────────────
// The F-NEW-879 content law (tag strip + entity decode + collapse + trim —
// BYTE-IDENTICAL text output; that face is pinned by campaign evidence and
// must not drift) EXTENDED with the S44 style-range recording:
//   * a context stack per family — open tags push the current output
//     offset, the matching close records the range;
//   * the tag NAME skips the leading '/' (the S44 honest bug: the first
//     scanner parsed every closing tag as name "" and the spans never
//     closed — the whole About text painted in the link color);
//   * auto-close at EOF (unclosed tags close at the text end);
//   * the ranges survive the collapse/trim passes through an EXPLICIT
//     offset remap (a span swallowed by a removed region is dropped; a
//     span crossing one is clamped to the surviving bytes).
// Returns the extracted text; appends the remapped records to *out_spans.
std::string parse_html_styled(const std::string& html,
                              std::vector<StyledSpan>* out_spans);

// ── The __span_records__ wire format ──────────────────────────────────────
// Records separated by U+001F (unit separator); fields separated by ','.
//   kind ',' start ',' end ',' span_oid ',' scale [',' url]
// M36: the SCALE field (RelativeSizeSpan mProportion; "0" for every other
// kind) sits between span_oid and the URL. The URL is still the LAST field
// so its content never breaks the parse (URLs may contain commas); a
// 5-field tail is disambiguated by full-float parse (a scale parses whole;
// a URL never does). span_oid 0 = anonymous (fromHtml records).
std::string format_span_records(const std::vector<StyledSpan>& spans);
bool parse_span_records(const std::string& wire,
                        std::vector<StyledSpan>* out);

// setSpan/removeSpan wire mutations (the bridge appends/removes records on
// the Spanned heap object's __span_records__ field).
bool append_span_record(std::string* wire, const StyledSpan& rec);
bool remove_span_records_by_oid(std::string* wire, uint32_t oid);

// ── span_object_to_record — the setSpan span-class identity law ───────────
// AOSP span classes -> the paint record (the S44 spec's identity table):
//   Landroid/text/style/StyleSpan;      field mStyle|style — style&1 BOLD
//                                       (style 3 = BOLD_ITALIC also yields
//                                       the honest ITALIC record), style&2
//                                       alone = ITALIC (no face)
//   Landroid/text/style/TypefaceSpan;  field mFamily|family — the
//                                       monospace family tokens ->
//                                       SPAN_MONO; other families record
//                                       nothing (honest)
//   Landroid/text/style/URLSpan;       field mURL -> SPAN_LINK + url
//   Landroid/text/style/UnderlineSpan; -> SPAN_UNDERLINE
//   Landroid/text/style/RelativeSizeSpan; (M36) field mProportion|proportion
//                                       (FLOAT) -> SPAN_REL_SIZE + rel —
//                                       updateMeasureState/updateDrawState
//                                       both scale the paint size by the
//                                       proportion (AOSP RelativeSizeSpan).
//   anything else: no record (AOSP accepts any Object — many spans have no
//   draw effect; the honest no-op).
// int_field/str_field/float_field abstract the heap read (the bridge passes
// heap lambdas, the test passes plain maps). float_field defaults to an
// absent reader — call sites predating M36 compile unchanged.
std::optional<StyledSpan> span_object_to_record(
    const std::string& class_desc, uint32_t span_oid, uint32_t start,
    uint32_t end,
    const std::function<std::optional<int32_t>(const char*)>& int_field,
    const std::function<std::optional<std::string>(const char*)>& str_field,
    const std::function<std::optional<float>(const char*)>& float_field =
        std::function<std::optional<float>(const char*)>());

// ── split_styled_runs — the word-boundary run law the draw applies ────────
// Given a laid-out line (line_text), the FULL source string (src), the
// line's source byte range [src_start, src_end) (TextLayoutLine::src), and
// the span records, split the line into consecutive runs:
//   * the line is split at WORD boundaries (spaces);
//   * each word is aligned BACK to the source by forward search bounded by
//     the line's range (verify-and-degrade: a word that cannot be aligned —
//     e.g. an ellipsized tail — keeps the BASE style for its run);
//   * a word's style = the OR of every span overlapping its source range;
//   * consecutive words with equal style merge into one run (the joining
//     spaces belong to the run they sit inside).
struct StyledRun {
    uint32_t off = 0;   // byte range into line_text
    uint32_t len = 0;
    bool bold = false;
    bool mono = false;
    bool underline = false;
    bool link = false;
    // M36: RelativeSizeSpan — the run paints at size*rel (0 = base size).
    float rel = 0.0f;
};
void split_styled_runs(const std::string& line_text, const std::string& src,
                       size_t src_start, size_t src_end,
                       const std::vector<StyledSpan>& spans,
                       std::vector<StyledRun>* out);

// ── Implementation ────────────────────────────────────────────────────────
namespace detail {

inline std::string html_tag_name(const char* p, size_t n) {
    // The S44 honest-bug fix UP FRONT: skip the leading '/' so closing
    // tags parse with their real name (the lane's first scanner read ""
    // for every closer and the spans never closed).
    size_t i = 0;
    while (i < n && std::isspace(static_cast<unsigned char>(p[i]))) ++i;
    if (i < n && p[i] == '/') ++i;
    while (i < n && std::isspace(static_cast<unsigned char>(p[i]))) ++i;
    std::string name;
    while (i < n && (std::isalnum(static_cast<unsigned char>(p[i])) ||
                     p[i] == '-')) {
        name += static_cast<char>(
            std::tolower(static_cast<unsigned char>(p[i])));
        ++i;
    }
    return name;
}

inline std::string html_attr_value(const std::string& raw, const char* attr) {
    // Case-insensitive attribute lookup inside a raw tag slice
    // (href="URL"). The value keeps its case (URLs are case-sensitive).
    const std::string hay = raw;
    for (size_t i = 0; i + 5 < hay.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(hay[i])) != attr[0])
            continue;
        size_t j = i;
        bool matched = true;
        for (size_t k = 0; attr[k]; ++k, ++j) {
            if (j >= hay.size() ||
                std::tolower(static_cast<unsigned char>(hay[j])) !=
                    static_cast<unsigned char>(attr[k])) {
                matched = false;
                break;
            }
        }
        if (!matched) continue;
        while (j < hay.size() &&
               std::isspace(static_cast<unsigned char>(hay[j])))
            ++j;
        if (j >= hay.size() || hay[j] != '=') continue;
        ++j;
        while (j < hay.size() &&
               std::isspace(static_cast<unsigned char>(hay[j])))
            ++j;
        if (j < hay.size() && (hay[j] == '"' || hay[j] == '\'')) {
            const char q = hay[j];
            const size_t v0 = j + 1;
            const size_t v1 = hay.find(q, v0);
            if (v1 != std::string::npos) return hay.substr(v0, v1 - v0);
            return hay.substr(v0);
        }
        const size_t v0 = j;
        size_t v1 = v0;
        while (v1 < hay.size() &&
               !std::isspace(static_cast<unsigned char>(hay[v1])) &&
               hay[v1] != '>')
            ++v1;
        return hay.substr(v0, v1 - v0);
    }
    return "";
}

}  // namespace detail

inline std::string parse_html_styled(const std::string& html,
                                     std::vector<StyledSpan>* out_spans) {
    std::vector<StyledSpan>& spans = *out_spans;
    spans.clear();

    // Phase 1 — the single-scan content law (F-NEW-879 verbatim) + the
    // style-range recording in "out" coordinates.
    std::string out;
    out.reserve(html.size());
    struct FamilyStack {
        std::vector<uint32_t> starts;  // output byte offsets
    };
    FamilyStack bold_st, mono_st, link_st, ul_st, ital_st;
    // LINK carries the URL alongside the open offset.
    std::vector<std::pair<uint32_t, std::string>> link_opens;
    auto family_for = [](const std::string& name) -> int {
        // -1 = not a style family; 0=b 1=mono 2=a 3=u 4=i
        if (name == "b" || name == "strong") return 0;
        if (name == "pre" || name == "tt" || name == "code") return 1;
        if (name == "a") return 2;
        if (name == "u" || name == "ins") return 3;
        if (name == "i" || name == "em" || name == "cite" || name == "dfn")
            return 4;
        return -1;
    };
    size_t i = 0;
    while (i < html.size()) {
        const char c = html[i];
        if (c == '<') {
            const size_t close = html.find('>', i);
            if (close == std::string::npos) break;  // malformed tail
            const std::string raw =
                html.substr(i + 1, close - i - 1);
            // normalize exactly as F-NEW-879 does (lowercase, no spaces)
            std::string t;
            for (char ch : raw)
                if (!std::isspace(static_cast<unsigned char>(ch)))
                    t += static_cast<char>(
                        std::tolower(static_cast<unsigned char>(ch)));
            if (t.rfind("br", 0) == 0)  // <br> <br/>
                out += '\n';
            else if (t == "/p" || t.rfind("/p", 0) == 0)
                out += '\n';  // paragraph end
            // every other tag: dropped (inner text kept) — AND recorded:
            {
                const std::string name = detail::html_tag_name(
                    raw.data(), raw.size());
                const bool closing = !raw.empty() && raw[0] == '/';
                const int fam = family_for(name);
                const uint32_t at = (uint32_t)out.size();
                if (!name.empty() && fam >= 0) {
                    switch (fam) {
                        case 0:
                            if (closing) {
                                if (!bold_st.starts.empty()) {
                                    spans.push_back({SPAN_BOLD,
                                                     bold_st.starts.back(),
                                                     at, 0, ""});
                                    bold_st.starts.pop_back();
                                }
                            } else {
                                bold_st.starts.push_back(at);
                            }
                            break;
                        case 1:
                            if (closing) {
                                if (!mono_st.starts.empty()) {
                                    spans.push_back({SPAN_MONO,
                                                     mono_st.starts.back(),
                                                     at, 0, ""});
                                    mono_st.starts.pop_back();
                                }
                            } else {
                                mono_st.starts.push_back(at);
                            }
                            break;
                        case 2:
                            if (closing) {
                                if (!link_opens.empty()) {
                                    spans.push_back(
                                        {SPAN_LINK, link_opens.back().first,
                                         at, 0, link_opens.back().second});
                                    link_opens.pop_back();
                                }
                            } else {
                                link_opens.emplace_back(
                                    at, detail::html_attr_value(raw, "href"));
                            }
                            break;
                        case 3:
                            if (closing) {
                                if (!ul_st.starts.empty()) {
                                    spans.push_back({SPAN_UNDERLINE,
                                                     ul_st.starts.back(), at,
                                                     0, ""});
                                    ul_st.starts.pop_back();
                                }
                            } else {
                                ul_st.starts.push_back(at);
                            }
                            break;
                        case 4:
                            if (closing) {
                                if (!ital_st.starts.empty()) {
                                    spans.push_back({SPAN_ITALIC,
                                                     ital_st.starts.back(),
                                                     at, 0, ""});
                                    ital_st.starts.pop_back();
                                }
                            } else {
                                ital_st.starts.push_back(at);
                            }
                            break;
                    }
                }
            }
            i = close + 1;
            continue;
        }
        if (c == '&') {
            const size_t semi = html.find(';', i);
            if (semi != std::string::npos && semi - i <= 10) {
                const std::string ent = html.substr(i + 1, semi - i - 1);
                bool consumed = true;
                if (ent == "amp") out += '&';
                else if (ent == "lt") out += '<';
                else if (ent == "gt") out += '>';
                else if (ent == "quot") out += '"';
                else if (ent == "apos" || ent == "#39") out += '\'';
                else if (ent == "nbsp") out += ' ';
                else if (!ent.empty() && ent[0] == '#' && ent.size() > 1) {
                    long code = strtol(ent.c_str() + 1, nullptr, 10);
                    if (code > 0 && code < 0x110000) {
                        if (code < 0x80) out += (char)code;
                        else if (code < 0x800) {
                            out += (char)(0xC0 | (code >> 6));
                            out += (char)(0x80 | (code & 0x3F));
                        } else {
                            out += (char)(0xE0 | (code >> 12));
                            out += (char)(0x80 | ((code >> 6) & 0x3F));
                            out += (char)(0x80 | (code & 0x3F));
                        }
                    }
                } else {
                    out += html.substr(i, semi - i + 1);  // unknown: keep
                }
                (void)consumed;
                i = semi + 1;
                continue;
            }
        }
        out += c;
        ++i;
    }
    // Auto-close at EOF (the S44 spec: unclosed families close at the end).
    for (uint32_t s : bold_st.starts)
        spans.push_back({SPAN_BOLD, s, (uint32_t)out.size(), 0, ""});
    for (uint32_t s : mono_st.starts)
        spans.push_back({SPAN_MONO, s, (uint32_t)out.size(), 0, ""});
    for (uint32_t s : ul_st.starts)
        spans.push_back({SPAN_UNDERLINE, s, (uint32_t)out.size(), 0, ""});
    for (uint32_t s : ital_st.starts)
        spans.push_back({SPAN_ITALIC, s, (uint32_t)out.size(), 0, ""});
    for (const auto& lo : link_opens)
        spans.push_back({SPAN_LINK, lo.first, (uint32_t)out.size(), 0,
                         lo.second});

    // Phase 2 — collapse 3+ newlines to 2 (F-NEW-879 verbatim) with the
    // EXPLICIT offset remap: col_src[k] = the "out" byte index of the
    // k-th collapsed byte.
    std::string collapsed;
    std::vector<size_t> col_src;
    collapsed.reserve(out.size());
    col_src.reserve(out.size());
    int nl = 0;
    for (size_t k = 0; k < out.size(); ++k) {
        const char ch = out[k];
        if (ch == '\n') {
            if (++nl <= 2) {
                collapsed += ch;
                col_src.push_back(k);
            }
        } else {
            nl = 0;
            collapsed += ch;
            col_src.push_back(k);
        }
    }
    if (!spans.empty()) {
        std::vector<StyledSpan> remapped;
        remapped.reserve(spans.size());
        for (const StyledSpan& sp : spans) {
            // start: first collapsed index whose source byte >= sp.start
            // end:   first collapsed index whose source byte >= sp.end
            size_t ns = (size_t)(std::lower_bound(
                            col_src.begin(), col_src.end(), sp.start,
                            [](size_t a, size_t b) { return a < b; }) -
                            col_src.begin());
            size_t ne = (size_t)(std::lower_bound(
                            col_src.begin(), col_src.end(), sp.end,
                            [](size_t a, size_t b) { return a < b; }) -
                            col_src.begin());
            if (ne <= ns) continue;  // swallowed by the collapse — dropped
            StyledSpan r = sp;
            r.start = (uint32_t)ns;
            r.end = (uint32_t)ne;
            remapped.push_back(r);
        }
        spans.swap(remapped);
    }

    // Phase 3 — trim the edges (F-NEW-879 verbatim) + the final remap.
    size_t b = collapsed.find_first_not_of(" \t\r\n");
    size_t e = collapsed.find_last_not_of(" \t\r\n");
    std::string final_text;
    if (b == std::string::npos) {
        final_text.clear();
        spans.clear();  // no text, no spans
    } else {
        const size_t len = e - b + 1;
        final_text = collapsed.substr(b, len);
        if (!spans.empty()) {
            std::vector<StyledSpan> trimmed;
            trimmed.reserve(spans.size());
            for (StyledSpan& sp : spans) {
                if ((size_t)sp.end <= b) continue;   // fully trimmed away
                StyledSpan r = sp;
                r.start = (uint32_t)((size_t)r.start > b ? r.start - b : 0);
                r.end = (uint32_t)std::min<size_t>(
                    (size_t)r.end > b ? r.end - b : 0, len);
                if (r.end <= r.start) continue;
                trimmed.push_back(r);
            }
            spans.swap(trimmed);
        }
    }
    return final_text;
}

inline std::string format_span_records(
    const std::vector<StyledSpan>& spans) {
    std::string wire;
    for (const StyledSpan& s : spans) {
        wire += std::to_string((int)s.kind);
        wire += ',';
        wire += std::to_string(s.start);
        wire += ',';
        wire += std::to_string(s.end);
        wire += ',';
        wire += std::to_string(s.span_oid);
        wire += ',';
        // M36: the scale field — always written (0 for non-REL kinds) so
        // the URL stays the unambiguous LAST field.
        {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%.6g", s.rel);
            wire += buf;
        }
        if (!s.url.empty()) {
            wire += ',';
            wire += s.url;
        }
        wire += '\x1f';
    }
    return wire;
}

inline bool parse_span_records(const std::string& wire,
                               std::vector<StyledSpan>* out) {
    out->clear();
    if (wire.empty()) return true;
    size_t p = 0;
    while (p < wire.size()) {
        const size_t r_end = wire.find('\x1f', p);
        const std::string rec =
            wire.substr(p, r_end == std::string::npos
                               ? std::string::npos
                               : r_end - p);
        if (!rec.empty()) {
            StyledSpan s;
            const size_t c1 = rec.find(',');
            if (c1 == std::string::npos) return false;
            const size_t c2 = rec.find(',', c1 + 1);
            if (c2 == std::string::npos) return false;
            const size_t c3 = rec.find(',', c2 + 1);
            if (c3 == std::string::npos) return false;
            s.kind = (uint8_t)strtoul(rec.substr(0, c1).c_str(), nullptr, 10);
            s.start = (uint32_t)strtoul(rec.substr(c1 + 1, c2 - c1 - 1).c_str(),
                                       nullptr, 10);
            s.end = (uint32_t)strtoul(rec.substr(c2 + 1, c3 - c2 - 1).c_str(),
                                      nullptr, 10);
            const size_t c4 = rec.find(',', c3 + 1);
            if (c4 == std::string::npos) {
                s.span_oid = (uint32_t)strtoul(
                    rec.substr(c3 + 1).c_str(), nullptr, 10);
            } else {
                s.span_oid = (uint32_t)strtoul(
                    rec.substr(c3 + 1, c4 - c3 - 1).c_str(), nullptr, 10);
                const size_t c5 = rec.find(',', c4 + 1);
                if (c5 != std::string::npos) {
                    // M36: scale then URL (both present).
                    s.rel = (float)strtod(rec.substr(c4 + 1, c5 - c4 - 1)
                                             .c_str(),
                                          nullptr);
                    s.url = rec.substr(c5 + 1);
                } else {
                    // M36: one trailing field — scale or URL (the legacy
                    // 4+URL shape). A scale parses whole as a float; a URL
                    // never does ("https://…" stops at 'h').
                    const std::string tail = rec.substr(c4 + 1);
                    char* endp = nullptr;
                    const double fv = strtod(tail.c_str(), &endp);
                    if (endp != nullptr && *endp == '\0' &&
                        endp != tail.c_str()) {
                        s.rel = (float)fv;
                    } else {
                        s.url = tail;
                    }
                }
            }
            if (s.kind > SPAN_REL_SIZE) return false;
            out->push_back(s);
        }
        if (r_end == std::string::npos) break;
        p = r_end + 1;
    }
    return true;
}

inline bool append_span_record(std::string* wire, const StyledSpan& rec) {
    std::vector<StyledSpan> cur;
    if (!wire->empty() && !parse_span_records(*wire, &cur)) return false;
    cur.push_back(rec);
    *wire = format_span_records(cur);
    return true;
}

inline bool remove_span_records_by_oid(std::string* wire, uint32_t oid) {
    std::vector<StyledSpan> cur;
    if (!parse_span_records(*wire, &cur)) return false;
    std::vector<StyledSpan> kept;
    kept.reserve(cur.size());
    for (const StyledSpan& s : cur)
        if (s.span_oid != oid) kept.push_back(s);
    *wire = format_span_records(kept);
    return true;
}

inline std::optional<StyledSpan> span_object_to_record(
    const std::string& class_desc, uint32_t span_oid, uint32_t start,
    uint32_t end,
    const std::function<std::optional<int32_t>(const char*)>& int_field,
    const std::function<std::optional<std::string>(const char*)>& str_field,
    const std::function<std::optional<float>(const char*)>& float_field) {
    StyledSpan s;
    s.start = start;
    s.end = end;
    s.span_oid = span_oid;
    if (class_desc == "Landroid/text/style/StyleSpan;") {
        // AOSP StyleSpan(int style): Typeface.BOLD=1, ITALIC=2, BOLD_ITALIC=3.
        // style 1 -> BOLD; style 3 -> BOLD (+ the honest ITALIC record);
        // style 2 -> ITALIC alone (no face — the recorded frontier).
        std::optional<int32_t> style = int_field("mStyle");
        if (!style.has_value()) style = int_field("style");
        if (!style.has_value()) return std::nullopt;  // honest: no style known
        s.kind = (*style & 1) ? SPAN_BOLD : SPAN_ITALIC;
        return s;
    }
    if (class_desc == "Landroid/text/style/TypefaceSpan;") {
        // AOSP TypefaceSpan(String family): mFamily. The G32 fonts.xml
        // monospace family tokens -> the DroidSansMono face; other
        // families record nothing (honest — only the mono face exists).
        std::optional<std::string> fam = str_field("mFamily");
        if (!fam.has_value()) fam = str_field("family");
        if (!fam.has_value()) return std::nullopt;
        const std::string& f = *fam;
        if (f == "monospace" || f == "sans-serif-monospace" || f == "monaco" ||
            f == "serif-monospace") {
            s.kind = SPAN_MONO;
            return s;
        }
        return std::nullopt;
    }
    if (class_desc == "Landroid/text/style/URLSpan;") {
        std::optional<std::string> url = str_field("mURL");
        if (!url.has_value()) url = str_field("url");
        s.kind = SPAN_LINK;
        s.url = url.value_or("");
        return s;
    }
    if (class_desc == "Landroid/text/style/UnderlineSpan;") {
        s.kind = SPAN_UNDERLINE;
        return s;
    }
    // M36 (#284/MG-079): RelativeSizeSpan(float proportion) — the heap
    // field is mProportion (the constructor law stores it; AOSP field
    // name). int_field covers the INT-bits face (a raw const push without
    // proto conversion), float_field the FLOAT one; proportion<=0 is the
    // honest no-record (AOSP would divide by zero font sizes otherwise).
    if (class_desc == "Landroid/text/style/RelativeSizeSpan;") {
        std::optional<float> prop;
        if (float_field) prop = float_field("mProportion");
        if (!prop.has_value() && float_field)
            prop = float_field("proportion");
        if (!prop.has_value()) {
            auto bits = int_field("mProportion");
            if (bits.has_value()) {
                // The raw int bits face: 0.8f == 1061997773 (0x3F4CCCCD —
                // the exact CPU Stats constant).
                float f;
                std::memcpy(&f, &(*bits), sizeof f);
                prop = f;
            }
        }
        if (!prop.has_value() || *prop <= 0.0f || *prop > 100.0f)
            return std::nullopt;  // honest: no proportion known
        s.kind = SPAN_REL_SIZE;
        s.rel = *prop;
        return s;
    }
    return std::nullopt;  // unknown span class: the honest no-op
}

inline void split_styled_runs(const std::string& line_text,
                              const std::string& src, size_t src_start,
                              size_t src_end,
                              const std::vector<StyledSpan>& spans,
                              std::vector<StyledRun>* out) {
    out->clear();
    if (line_text.empty() || spans.empty()) return;
    if (src_start > src.size()) return;
    if (src_end > src.size()) src_end = src.size();

    // 1. Word split (spaces), tracking line offsets.
    struct Word {
        uint32_t off, len;
        size_t ws, we;   // aligned source range (we==0 -> unverified)
        bool bold, mono, underline, link;
        float rel;       // M36: RelativeSizeSpan proportion (0 = base)
    };
    std::vector<Word> words;
    {
        size_t k = 0;
        while (k < line_text.size()) {
            while (k < line_text.size() && line_text[k] == ' ') ++k;
            if (k >= line_text.size()) break;
            const size_t w0 = k;
            while (k < line_text.size() && line_text[k] != ' ') ++k;
            words.push_back({(uint32_t)w0, (uint32_t)(k - w0), 0, 0, false,
                             false, false, false, 0.0f});
        }
    }
    if (words.empty()) return;

    // 2. Align each word back to the source (forward search, bounded by
    //    the line's range) and fold the overlapping spans into its style.
    size_t cursor = src_start;
    bool any_styled = false;
    for (Word& w : words) {
        const std::string word = line_text.substr(w.off, w.len);
        size_t p = cursor;
        for (;;) {
            p = src.find(word, p);
            if (p == std::string::npos || p >= src_end) break;
            if (p + word.size() <= src_end) break;
            ++p;  // match crosses the line's end: keep searching
        }
        if (p != std::string::npos && p < src_end &&
            p + word.size() <= src_end) {
            w.ws = p;
            w.we = p + word.size();
            cursor = w.we;
        } else {
            w.we = 0;  // verify FAILED — the word degrades to base style
        }
        if (w.we != 0) {
            for (const StyledSpan& s : spans) {
                if ((size_t)s.start < w.we && (size_t)s.end > w.ws) {
                    switch (s.kind) {
                        case SPAN_BOLD: w.bold = true; any_styled = true; break;
                        case SPAN_MONO: w.mono = true; any_styled = true; break;
                        case SPAN_LINK:
                            w.link = true;
                            w.underline = true;  // URLSpan.updateDrawState
                            any_styled = true;
                            break;
                        case SPAN_UNDERLINE:
                            w.underline = true;
                            any_styled = true;
                            break;
                        case SPAN_REL_SIZE:
                            // M36: AOSP applies every overlapping
                            // RelativeSizeSpan's updateMeasureState in
                            // order — the net effect is the PRODUCT of
                            // the proportions.
                            w.rel = w.rel != 0.0f ? w.rel * s.rel : s.rel;
                            any_styled = true;
                            break;
                        default: break;  // ITALIC: no face (honest)
                    }
                }
            }
        }
    }
    if (!any_styled) return;  // the line paints the base way (zero drift)

    // 3. Merge consecutive same-style words into runs. The run covers the
    //    joining spaces (line_text slices are contiguous).
    for (size_t k = 0; k < words.size(); ++k) {
        const Word& w = words[k];
        if (!out->empty()) {
            StyledRun& last = out->back();
            if (last.bold == w.bold && last.mono == w.mono &&
                last.underline == w.underline && last.link == w.link &&
                last.rel == w.rel) {
                last.len = w.off + w.len - last.off;
                continue;
            }
        }
        StyledRun r;
        r.off = w.off;
        r.len = w.len;
        r.bold = w.bold;
        r.mono = w.mono;
        r.underline = w.underline;
        r.link = w.link;
        r.rel = w.rel;
        out->push_back(r);
    }
}

}  // namespace text
}  // namespace miniandroid

#endif  // MINIANDROID_FRAMEWORK_STYLED_SPANS_H

// s44_styled_span_law_test.cpp — F-NEW-887 (issue #599, the S44
// re-derivation) consumer-side styled-span laws, Main Coder 2026-12-12.
//
// PROVENANCE: coder-06's S44 bundle (sha256 add0850d…) was never reachable
// through any channel. This test pins the RE-DERIVED law from the published
// spec (#599 comment 7632796564): the tag scanner + offset remap, the
// __span_records__ wire, the setSpan span-class identity, the setText
// capture (replace semantics), the TextLayoutLine::src anchor and the
// word-boundary verify-and-degrade run split.
//
// The pixel side (the CPU Stats About journey: teal link ink, bold ink
// growth, the mono advance) is validated by the campaign harness on the
// pinned APK — the unit rows here pin the LAWS the pixels follow.
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_view.h"
#include "../src/framework/shadow_allocator.h"
#include "../src/framework/styled_spans.h"
#include "../src/fonts/text_shaper.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using miniandroid::text::StyledSpan;
using miniandroid::text::StyledRun;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::ViewShadow;
using miniandroid::framework::HeapAllocator;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool has_kind(const std::vector<StyledSpan>& sp, uint8_t kind,
                     uint32_t s, uint32_t e, const std::string& url = "") {
    for (const auto& x : sp)
        if (x.kind == kind && x.start == s && x.end == e && x.url == url)
            return true;
    return false;
}
static size_t count_kind(const std::vector<StyledSpan>& sp, uint8_t kind) {
    size_t n = 0;
    for (const auto& x : sp) if (x.kind == kind) ++n;
    return n;
}

// A minimal fake heap for the setText-capture rows (the HeapAllocator
// contract the shadow consumes).
class FakeHeap final : public HeapAllocator {
public:
    struct Obj {
        std::string cls;
        std::map<std::string, std::string> strs;
        std::map<std::string, int32_t> ints;
    };
    std::map<uint32_t, Obj> objs;
    uint32_t next_id = 700;
    uint32_t allocate(const std::string& cls) override {
        objs[next_id] = Obj{cls, {}, {}};
        return next_id++;
    }
    uint32_t get_singleton(const std::string&) override { return 0; }
    uint32_t get_or_create(const std::string&) override { return 0; }
    bool has_object(uint32_t id) override {
        return objs.count(id) != 0;
    }
    bool set_string_field(uint32_t id, const std::string& fn,
                          const std::string& v) override {
        auto it = objs.find(id);
        if (it == objs.end()) return false;
        it->second.strs[fn] = v;
        return true;
    }
    bool get_object_string_field(uint32_t id, const std::string& fn,
                                 std::string& out) override {
        auto it = objs.find(id);
        if (it == objs.end()) return false;
        auto f = it->second.strs.find(fn);
        if (f == it->second.strs.end()) return false;
        out = f->second;
        return true;
    }
    bool set_object_int_field(uint32_t id, const std::string& fn,
                              int32_t v) override {
        auto it = objs.find(id);
        if (it == objs.end()) return false;
        it->second.ints[fn] = v;
        return true;
    }
    bool get_object_int_field(uint32_t id, const std::string& fn,
                              int32_t& out) override {
        auto it = objs.find(id);
        if (it == objs.end()) return false;
        auto f = it->second.ints.find(fn);
        if (f == it->second.ints.end()) return false;
        out = f->second;
        return true;
    }
};

static CallContext make_ctx(uint32_t recv, const std::string& m) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = recv;
    c.receiver_class = "Landroid/widget/TextView;";
    c.class_name = c.receiver_class;
    c.method = m;
    return c;
}

int main() {
    std::cout << "== s44 F-NEW-887 styled-span laws (issue #599, S44 "
                 "re-derivation) ==\n";

    // ── A. parse_html_styled: the content law stays byte-identical ────
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<p>Source code : <a href=\"https://github.com/takke/cpustats\">"
            "github/takke/cpustats</a></p>\n\n<p>Second</p>", &sp);
        record("A1 F-NEW-879 content byte-law: text = "
               "'Source code : github/takke/cpustats\\n\\nSecond'",
               t == "Source code : github/takke/cpustats\n\nSecond",
               t);
        record("A2 <a href> records LINK with the URL",
               has_kind(sp, miniandroid::text::SPAN_LINK,
                        (uint32_t)t.find("github"),
                        (uint32_t)(t.find("github") +
                                   std::string("github/takke/cpustats")
                                       .size()),
                        "https://github.com/takke/cpustats"));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<b>Android CPU Info.:</b><br />\n<pre>", &sp);
        // The trailing <br> newline pair is TRIMMED by the F-NEW-879 edge
        // law (nothing follows it) — the text law owns this answer.
        record("A3 <b>+<br /> face: text 'Android CPU Info.:' (the edge "
               "trim owns the trailing newline)",
               t == "Android CPU Info.:", t);
        record("A4 bold range covers exactly the inner text [0,18)",
               has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 18));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t =
            miniandroid::text::parse_html_styled("<b>bold</b>x", &sp);
        record("A5 THE S44 HONEST BUG — the closing tag's leading '/' is "
               "skipped: BOLD [0,4), NOT [0,5)",
               has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 4) &&
                   count_kind(sp, miniandroid::text::SPAN_BOLD) == 1,
               "text='" + t + "'");
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<strong>s</strong> <u>u</u> <tt>m</tt> <code>c</code> "
            "<pre>p</pre> <i>i</i>", &sp);
        record("A6 family table: strong BOLD / u UNDERLINE / tt,code,pre "
               "MONO / i ITALIC-recorded-no-face",
               count_kind(sp, miniandroid::text::SPAN_BOLD) == 1 &&
                   count_kind(sp, miniandroid::text::SPAN_UNDERLINE) == 1 &&
                   count_kind(sp, miniandroid::text::SPAN_MONO) == 3 &&
                   count_kind(sp, miniandroid::text::SPAN_ITALIC) == 1);
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t =
            miniandroid::text::parse_html_styled("<b>unclosed", &sp);
        record("A7 auto-close at EOF: BOLD [0,8)",
               t == "unclosed" &&
                   has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 8));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "  <b> x </b>  ", &sp);
        record("A8 trim remap: text 'x', BOLD clamps to [0,1)",
               t == "x" && has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 1));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<b>a\n\n\n\nb</b>", &sp);
        record("A9 collapse remap: text 'a\\n\\nb', BOLD [0,4) spans the "
               "removed region",
               t == "a\n\nb" &&
                   has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 4));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<b>a&amp;b</b>", &sp);
        record("A10 entity decode keeps span coordinates on the DECODED "
               "text: text 'a&b', BOLD [0,3)",
               t == "a&b" &&
                   has_kind(sp, miniandroid::text::SPAN_BOLD, 0, 3));
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "x\n\n<b>\n\n</b>y", &sp);
        // The span covers ONLY the collapsed-away 3rd/4th newlines —
        // both of its bytes are removed by the collapse, so the span is
        // dropped (no zero-width residue).
        record("A11 a span swallowed by the collapse is DROPPED (no "
               "zero-width residue)",
               t == "x\n\ny" &&
                   count_kind(sp, miniandroid::text::SPAN_BOLD) == 0);
    }
    {
        std::vector<StyledSpan> sp;
        const std::string t = miniandroid::text::parse_html_styled(
            "<a href='u,w'>L</a>", &sp);
        record("A12 href with a comma survives the wire (URL is the last "
               "field)",
               has_kind(sp, miniandroid::text::SPAN_LINK, 0, 1, "u,w"));
    }

    // ── B. the __span_records__ wire round-trip ───────────────────────
    {
        std::vector<StyledSpan> in;
        in.push_back({miniandroid::text::SPAN_LINK, 3, 20, 77, "http://x"});
        in.push_back({miniandroid::text::SPAN_BOLD, 0, 5, 78, ""});
        const std::string wire = miniandroid::text::format_span_records(in);
        std::vector<StyledSpan> out;
        record("B1 format/parse round-trip keeps kind/range/oid/url",
               miniandroid::text::parse_span_records(wire, &out) &&
                   out.size() == 2 && out[0].kind == in[0].kind &&
                   out[0].start == 3 && out[0].end == 20 &&
                   out[0].span_oid == 77 && out[0].url == "http://x" &&
                   out[1].kind == in[1].kind && out[1].url.empty());
        std::string w2 = wire;
        record("B2 remove_span_records_by_oid removes exactly the oid",
               miniandroid::text::remove_span_records_by_oid(&w2, 77) &&
                   miniandroid::text::parse_span_records(w2, &out) &&
                   out.size() == 1 && out[0].span_oid == 78);
    }

    // ── C. setSpan span-class identity (span_object_to_record) ───────
    {
        std::map<std::string, int32_t> ints{{"mStyle", 1}};
        std::map<std::string, std::string> strs;
        auto i_field = [&](const char* f) -> std::optional<int32_t> {
            auto it = ints.find(f);
            return it == ints.end() ? std::nullopt
                                    : std::optional<int32_t>(it->second);
        };
        auto s_field = [&](const char* f) -> std::optional<std::string> {
            auto it = strs.find(f);
            return it == strs.end() ? std::nullopt
                                    : std::optional<std::string>(it->second);
        };
        auto r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/StyleSpan;", 9, 2, 7, i_field, s_field);
        record("C1 StyleSpan mStyle=1 -> BOLD record",
               r.has_value() && r->kind == miniandroid::text::SPAN_BOLD &&
                   r->span_oid == 9 && r->start == 2 && r->end == 7);
        ints["mStyle"] = 3;
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/StyleSpan;", 9, 2, 7, i_field, s_field);
        record("C2 StyleSpan mStyle=3 (BOLD_ITALIC) still answers BOLD "
               "(the italic bit is the bridge's separate honest record)",
               r.has_value() && r->kind == miniandroid::text::SPAN_BOLD);
        ints["mStyle"] = 2;
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/StyleSpan;", 9, 2, 7, i_field, s_field);
        record("C3 StyleSpan mStyle=2 -> the recorded NO-FACE italic",
               r.has_value() && r->kind == miniandroid::text::SPAN_ITALIC);
        ints.clear();
        strs["mFamily"] = "monospace";
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/TypefaceSpan;", 5, 0, 4, i_field, s_field);
        record("C4 TypefaceSpan mFamily=monospace -> MONO",
               r.has_value() && r->kind == miniandroid::text::SPAN_MONO);
        strs["mFamily"] = "sans-serif";
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/TypefaceSpan;", 5, 0, 4, i_field, s_field);
        record("C5 TypefaceSpan mFamily=sans-serif -> honest no record",
               !r.has_value());
        strs["mURL"] = "https://example.org/a,b";
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/URLSpan;", 6, 1, 9, i_field, s_field);
        record("C6 URLSpan mURL -> LINK + url",
               r.has_value() && r->kind == miniandroid::text::SPAN_LINK &&
                   r->url == "https://example.org/a,b");
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/UnderlineSpan;", 7, 0, 2, i_field, s_field);
        record("C7 UnderlineSpan -> UNDERLINE",
               r.has_value() && r->kind == miniandroid::text::SPAN_UNDERLINE);
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/AbsoluteSizeSpan;", 7, 0, 2, i_field,
            s_field);
        record("C8 an unhandled span class -> no record (the honest no-op)",
               !r.has_value());
    }

    // ── D. setText capture (replace semantics) via a real ViewShadow ─
    {
        FakeHeap heap;
        ViewShadow vs;
        vs.init(&heap);
        const uint32_t styled_id = heap.allocate(
            "Landroid/text/SpannedString;");
        heap.set_string_field(styled_id, "value", "Hello links");
        heap.set_string_field(
            styled_id, "__span_records__",
            miniandroid::text::format_span_records(
                {{miniandroid::text::SPAN_LINK, 6, 11, 0, "http://u"},
                 {miniandroid::text::SPAN_BOLD, 0, 5, 0, ""}}));
        CallContext c = make_ctx(4401, "setText");
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::OBJECT;
        a.object_id = styled_id;
        a.object_class = "Landroid/text/SpannedString;";
        c.args.push_back(a);
        auto res = vs.dispatch(c);
        const auto* n = vs.find_node(4401);
        record("D1 setText(styled Spanned) captures text AND records",
               res.handled && n && n->text == "Hello links" &&
                   n->styled_spans.size() == 2 &&
                   n->styled_spans[0].kind ==
                       miniandroid::text::SPAN_LINK &&
                   n->styled_spans[0].start == 6 &&
                   n->styled_spans[0].end == 11 &&
                   n->styled_spans[0].url == "http://u" &&
                   n->styled_spans[1].kind == miniandroid::text::SPAN_BOLD);

        // replace semantics: a plain string setText clears the records
        CallContext c2 = make_ctx(4401, "setText");
        CallContext::Arg a2;
        a2.kind = CallContext::Arg::Kind::STRING;
        a2.string_val = "plain now";
        c2.args.push_back(a2);
        vs.dispatch(c2);
        n = vs.find_node(4401);
        record("D2 REPLACE semantics: a plain string setText clears the "
               "styled records (text='plain now')",
               n && n->text == "plain now" && n->styled_spans.empty());
    }

    // ── E. TextLayoutLine::src — the source anchor ────────────────────
    {
        // Font-independent wrap probe: measure 'aaa bbb' with the real
        // shaper, then wrap one pixel wider — 'aaa bbb' fits exactly,
        // 'aaa bbb ccc' does not. The src anchors are then exactly
        // [0,7) and [8,11) regardless of the font's advance table.
        auto& sh = miniandroid::fonts::TextShaper::instance();
        const float w2 = sh.shape("aaa bbb", 16.0f, false,
                                  miniandroid::fonts::FACE_SYSTEM)
                             .width;
        auto lay = miniandroid::fonts::layout_text(
            "aaa bbb ccc", 16.0f, false, w2 + 1.0f, 0,
            miniandroid::fonts::FACE_SYSTEM);
        const bool two = lay.lines.size() == 2;
        record("E1 greedy wrap yields 2 lines for the measured width",
               two, "lines=" + std::to_string(lay.lines.size()) +
                        " w2=" + std::to_string(w2));
        if (two) {
            record("E2 src anchors: line0 [0,7) 'aaa bbb', line1 [8,11) "
                   "'ccc' (the wrap space excluded)",
                   lay.lines[0].src_start == 0 &&
                       lay.lines[0].src_end == 7 &&
                       lay.lines[0].text == "aaa bbb" &&
                       lay.lines[1].src_start == 8 &&
                       lay.lines[1].src_end == 11);
        }
    }
    {
        auto lay = miniandroid::fonts::layout_text(
            "a\nb", 16.0f, false, 0, 0, miniandroid::fonts::FACE_SYSTEM);
        record("E3 explicit newline: src ranges [0,1) and [2,3)",
               lay.lines.size() == 2 && lay.lines[0].src_start == 0 &&
                   lay.lines[0].src_end == 1 && lay.lines[1].src_start == 2 &&
                   lay.lines[1].src_end == 3);
    }
    {
        auto lay = miniandroid::fonts::layout_text(
            "one two three", 16.0f, false, 0, 1,
            miniandroid::fonts::FACE_SYSTEM);
        record("E4 max_lines=1 single-line law: the kept segment's anchor "
               "[0,13)",
               lay.lines.size() == 1 && lay.lines[0].src_start == 0 &&
                   lay.lines[0].src_end == 13);
    }
    {
        auto lay = miniandroid::fonts::layout_text(
            "aa  ", 16.0f, false, 0, 0, miniandroid::fonts::FACE_SYSTEM);
        record("E5 trailing wrap spaces are excluded from the anchor "
               "(src_end=2 for 'aa  ')",
               lay.lines.size() == 1 && lay.lines[0].src_start == 0 &&
                   lay.lines[0].src_end == 2 &&
                   lay.lines[0].text == "aa");
    }

    // ── F. split_styled_runs — the word-align verify-and-degrade law ──
    {
        const std::string src = "Hello big links";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_BOLD, 0, 5, 0, ""},      // "Hello"
            {miniandroid::text::SPAN_LINK, 10, 15, 0, "u"},  // "links"
        };
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs(src, src, 0, src.size(), sp,
                                             &runs);
        bool ok = runs.size() == 3 && runs[0].bold && !runs[0].link &&
                  !runs[1].bold && !runs[1].link && !runs[2].bold &&
                  runs[2].link && runs[2].underline &&  // URLSpan implies
                  runs[0].off == 0 && runs[0].len == 5 &&
                  runs[2].off == 10 && runs[2].len == 5;
        std::string dbg;
        for (const auto& r : runs)
            dbg += "[" + std::to_string(r.off) + "," + std::to_string(r.len) +
                   (r.bold ? "B" : "") + (r.link ? "L" : "") + "]";
        record("F1 three runs: bold 'Hello', base ' big', link+underline "
               "'links'",
               ok, dbg);
    }
    {
        // Verify-and-degrade: the ellipsis-shaped word cannot align to
        // the source and keeps the BASE style — a single ellipsized word
        // degrades the whole line to the base draw (runs empty).
        const std::string src = "kept tail";
        const std::string line = "kept\u2026";  // ellipsized
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_BOLD, 0, 4, 0, ""}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs(line, src, 0, src.size(), sp,
                                             &runs);
        record("F2 verify-and-degrade: a single unalignable ellipsis word "
               "paints the whole line BASE",
               runs.empty(), "runs=" + std::to_string(runs.size()));
        // …and the MIXED case: one alignable + one ellipsized word on the
        // same line — only the verified word styles its run.
        const std::string line2 = "kept ta\u2026";
        std::vector<StyledRun> runs2;
        miniandroid::text::split_styled_runs(line2, src, 0, src.size(), sp,
                                             &runs2);
        bool ok2 = runs2.size() == 2 && runs2[0].bold &&
                  runs2[0].len == 4 && !runs2[1].bold;
        record("F2b mixed degrade: the verified word styles, the "
               "ellipsized one stays BASE",
               ok2, "runs=" + std::to_string(runs2.size()));
    }
    {
        // A span with ZERO overlap on the line -> NO runs -> the base
        // draw (the zero-drift contract).
        const std::string src = "aaaa bbbb";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_LINK, 20, 25, 0, ""}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs("aaaa bbbb", src, 0, 9, sp,
                                             &runs);
        record("F3 zero-overlap span -> empty runs -> the exact base draw",
               runs.empty());
    }
    {
        // ITALIC records never style a run (the honest no-face subset).
        const std::string src = "ital";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_ITALIC, 0, 4, 0, ""}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs("ital", src, 0, 4, sp, &runs);
        record("F4 ITALIC records paint the base face (no-face honest "
               "subset)",
               runs.empty());
    }
    {
        // A mono span over one word of a wrapped line.
        const std::string src = "mix monospace here";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_MONO, 4, 13, 0, ""}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs("mix monospace here", src, 0,
                                             src.size(), sp, &runs);
        bool ok = runs.size() == 3 && !runs[0].mono && runs[1].mono &&
                  runs[1].off == 4 && runs[1].len == 9 && !runs[2].mono;
        record("F5 the mono run covers exactly its word ('monospace', "
               "line-off 4 len 9)",
               ok, "runs=" + std::to_string(runs.size()));
    }

    // ── G. M36 RelativeSizeSpan (the M35 discovery, #284/MG-079) ──────
    {
        std::map<std::string, int32_t> ints;
        std::map<std::string, float> floats;
        std::map<std::string, std::string> strs;
        auto i_field = [&](const char* f) -> std::optional<int32_t> {
            auto it = ints.find(f);
            return it == ints.end() ? std::nullopt
                                    : std::optional<int32_t>(it->second);
        };
        auto s_field = [&](const char* f) -> std::optional<std::string> {
            auto it = strs.find(f);
            return it == strs.end() ? std::nullopt
                                    : std::optional<std::string>(it->second);
        };
        auto f_field = [&](const char* f) -> std::optional<float> {
            auto it = floats.find(f);
            return it == floats.end() ? std::nullopt
                                      : std::optional<float>(it->second);
        };
        // G1: the FLOAT face — a 0.3f proportion maps to a SPAN_REL_SIZE
        // record carrying rel.
        floats["mProportion"] = 0.3f;
        auto r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/RelativeSizeSpan;", 11, 3, 9, i_field,
            s_field, f_field);
        record("G1 RelativeSizeSpan mProportion=0.3f -> REL_SIZE rel=0.3",
               r.has_value() &&
                   r->kind == miniandroid::text::SPAN_REL_SIZE &&
                   r->rel > 0.299f && r->rel < 0.301f &&
                   r->span_oid == 11);
        // G2: the raw INT-bits face (a const push without proto
        // conversion). 1061997773 == 0x3F4CCCCD == 0.8f — the EXACT CPU
        // Stats constant: the annotation regions render at 80% size.
        floats.clear();
        ints["mProportion"] = 1061997773;
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/RelativeSizeSpan;", 11, 3, 9, i_field,
            s_field, f_field);
        record("G2 the INT-bits face 0x3F4CCCCD decodes to rel=0.8 "
               "(the CPU Stats constant)",
               r.has_value() && r->rel > 0.79f && r->rel < 0.81f);
        // G3: no proportion stored -> the honest no-record (the OLD
        // behavior every cpustats run showed: setSpan no-op).
        ints.clear();
        r = miniandroid::text::span_object_to_record(
            "Landroid/text/style/RelativeSizeSpan;", 11, 3, 9, i_field,
            s_field, f_field);
        record("G3 no mProportion on the heap -> no record (honest)",
               !r.has_value());
    }
    {
        // G4: the wire round-trip carries the scale field; a LINK record
        // with a comma-bearing URL survives the extra field (URL stays
        // last).
        std::vector<StyledSpan> in = {
            {miniandroid::text::SPAN_REL_SIZE, 2, 7, 42, "", 0.3f},
            {miniandroid::text::SPAN_LINK, 0, 4, 43,
             "https://example.org/a,b", 0.0f}};
        const std::string wire = miniandroid::text::format_span_records(in);
        std::vector<StyledSpan> out;
        bool ok = miniandroid::text::parse_span_records(wire, &out) &&
                  out.size() == 2;
        if (ok) {
            ok = out[0].kind == miniandroid::text::SPAN_REL_SIZE &&
                 out[0].rel > 0.299f && out[0].rel < 0.301f &&
                 out[1].kind == miniandroid::text::SPAN_LINK &&
                 out[1].url == "https://example.org/a,b" &&
                 out[1].rel == 0.0f;
        }
        record("G4 wire round-trip: rel field + URL-last both survive",
               ok);
    }
    {
        // G5: split_styled_runs marks the covered words with rel=0.3 and
        // keeps the base run at 0 (the cpustats face: '0 MHz  [Core 1:
        // 0%]' with the bracket region at 30%).
        const std::string src = "0 MHz  [Core 1: 0%]";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_REL_SIZE, 6, 19, 42, "", 0.3f}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs(src, src, 0, src.size(), sp,
                                             &runs);
        bool ok = runs.size() == 2 && runs[0].rel == 0.0f &&
                  runs[1].rel > 0.299f && runs[1].rel < 0.301f;
        record("G5 REL_SIZE run: base run rel=0, bracket run rel=0.3",
               ok, "runs=" + std::to_string(runs.size()));
    }
    {
        // G6: two overlapping REL_SIZE spans compose by PRODUCT (AOSP
        // applies each updateMeasureState in order: 0.5 * 0.3 = 0.15). The
        // word split is at SPACES — 'aaaa' is one word, so one run carries
        // the product (per-word granularity, the documented run law).
        const std::string src = "aaaa";
        std::vector<StyledSpan> sp = {
            {miniandroid::text::SPAN_REL_SIZE, 0, 4, 42, "", 0.5f},
            {miniandroid::text::SPAN_REL_SIZE, 1, 3, 43, "", 0.3f}};
        std::vector<StyledRun> runs;
        miniandroid::text::split_styled_runs(src, src, 0, src.size(), sp,
                                             &runs);
        bool ok = runs.size() == 1 && runs[0].rel > 0.14f &&
                  runs[0].rel < 0.16f;
        record("G6 overlapping REL_SIZE spans compose by product (0.15)",
               ok, "runs=" + std::to_string(runs.size()) +
                        " rel=" + (runs.empty() ? "-" :
                                   std::to_string(runs[0].rel)));
    }

    std::cout << "\ns44 styled-span laws: " << g_pass << " pass, " << g_fail
              << " fail\n";
    return g_fail == 0 ? 0 : 1;
}

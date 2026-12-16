// w47_webview_hit_stacking_law_test — pointer hit-test ordering laws.
//
// Ground truth (issue #39, eu.quelltext.memory v7 original APK, real-dalvik):
// every card is `a.card{position:relative;transform:scaleX(-1)}` holding a
// replaced `<img>` (paper texture, `position:absolute;z-index:-1`) and a
// `.content` span (`position:absolute;left:50%;top:50%`, line-height = card
// height, so it spills 50% of the card height past its parent).
//
// Before S264 a tap in the spill zone of the card ABOVE resolved to that
// foreign span: replaced `<img>` boxes were not hit candidates at all, and
// the candidate list is built as "flow boxes, then every positioned box in
// one global z-sorted sweep", so a descendant of an early card was listed
// after a later card's own box. Chromium returns the later card's `<img>` for
// the same point (verified with document.elementFromPoint on the same
// document at 1080x1920).
//
// LAWS:
//  1. a laid-out replaced `<img>`/`<svg>` paints a box, so it is a hit
//     candidate (CSS hit-testing targets replaced elements by their box);
//  2. hit candidates are ordered by their containing block (nearest
//     positioned ancestor) before depth/list position, so a descendant that
//     overflows its parent can never outrank a later sibling's own box.
//
// Each probe records the dispatch chain in `window.seq` so the FIRST element
// is the hit target (an ancestor's handler would otherwise overwrite it).

#include "../src/webview/webview_engine.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::webview::WebViewEngine;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static void layout_once(WebViewEngine& e, int w = 360, int h = 640) {
    std::vector<uint8_t> buf(size_t(w) * h * 4);
    e.render(buf.data(), w, h);
}

static std::string eval(WebViewEngine& e, const std::string& js) {
    std::string out, err;
    e.evaluate_javascript(js, &out, &err);
    if (out.size() >= 2 && out.front() == '"' && out.back() == '"')
        return out.substr(1, out.size() - 2);
    return out;
}

int main() {
    std::cout << "== w47_webview_hit_stacking — hit-test ordering laws ==\n";

    // r1 — a replaced <img> is a hit target (its own box, not the parent)
    {
        WebViewEngine e(1);
        e.load_document(
            "assets/img_hit.html",
            "<html><body style=\"margin:0\">"
            "<div id=\"p\" onclick=\"window.seq=(window.seq||'')+'p'\""
            " style=\"position:absolute;left:0;top:0;width:200px;height:200px\">"
            "<img id=\"m\" src=\"\" onclick=\"window.seq=(window.seq||'')+'m'\""
            " style=\"position:absolute;left:0;top:0;width:80px;height:80px\">"
            "</div></body></html>",
            "");
        layout_once(e);
        e.pointer_event(40, 40, "click");
        const std::string seq = eval(e, "String(window.seq||'')");
        record("r1_img_is_hit_target", seq == "mp", "seq=" + seq);
    }

    // r2 — a spilling absolutely-positioned descendant of an EARLIER element
    //      must not steal the tap from a LATER element's own box
    //      (the memory-game card/content geometry)
    {
        WebViewEngine e(2);
        e.load_document(
            "assets/spill.html",
            "<html><body style=\"margin:0\">"
            "<a id=\"c0\" onclick=\"window.seq=(window.seq||'')+'0'\""
            " style=\"position:relative;display:block;width:100px;height:100px\">"
            "<span id=\"p0\" onclick=\"window.seq=(window.seq||'')+'s'\""
            " style=\"position:absolute;left:0;top:50%;width:40px;height:100px\">"
            "0</span>"
            "<img id=\"m0\" src=\"\""
            " style=\"position:absolute;left:0;top:0;width:100px;height:100px;"
            "z-index:-1\">"
            "</a>"
            "<a id=\"c1\" onclick=\"window.seq=(window.seq||'')+'1'\""
            " style=\"position:relative;display:block;width:100px;height:100px\">"
            "<img id=\"m1\" src=\"\" onclick=\"window.seq=(window.seq||'')+'i'\""
            " style=\"position:absolute;left:0;top:0;width:100px;height:100px;"
            "z-index:-1\">"
            "</a></body></html>",
            "");
        layout_once(e);
        // (20,140) is inside c1's box and inside p0's spill (50..150 of c0)
        e.pointer_event(20, 140, "click");
        const std::string seq = eval(e, "String(window.seq||'')");
        record("r2_foreign_spill_does_not_steal", seq == "i1", "seq=" + seq);
    }

    // r3 — inside the SAME containing block the deepest painted node still
    //      wins (the S114 leaf-targeting rule is not weakened)
    {
        WebViewEngine e(3);
        e.load_document(
            "assets/leaf.html",
            "<html><body style=\"margin:0\">"
            "<a id=\"c0\" onclick=\"window.seq=(window.seq||'')+'0'\""
            " style=\"position:relative;display:block;width:100px;height:100px\">"
            "<span id=\"p0\" onclick=\"window.seq=(window.seq||'')+'s'\""
            " style=\"position:absolute;left:10px;top:10px;width:40px;height:40px;"
            "background:#333\">0</span>"
            "</a></body></html>",
            "");
        layout_once(e);
        e.pointer_event(20, 20, "click");
        const std::string seq = eval(e, "String(window.seq||'')");
        record("r3_same_context_leaf_wins", seq == "s0", "seq=" + seq);
    }

    // r4 — an element that paints nothing still never captures the tap
    //      (S114 transparency law regression)
    {
        WebViewEngine e(4);
        e.load_document(
            "assets/transparent.html",
            "<html><body style=\"margin:0\">"
            "<div id=\"under\" onclick=\"window.seq=(window.seq||'')+'u'\""
            " style=\"position:absolute;left:0;top:0;width:200px;height:200px;"
            "background:#0a0\"></div>"
            "<div id=\"wrap\" onclick=\"window.seq=(window.seq||'')+'w'\""
            " style=\"position:absolute;left:0;top:0;width:200px;height:200px\">"
            "</div></body></html>",
            "");
        layout_once(e);
        e.pointer_event(50, 50, "click");
        const std::string seq = eval(e, "String(window.seq||'')");
        record("r4_transparent_overlay_ignored", seq == "u", "seq=" + seq);
    }

    std::cout << "\nw47: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

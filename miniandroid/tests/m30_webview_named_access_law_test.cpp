// m30_webview_named_access_law_test — HTML named access on the Window object.
//
// SOURCE FIRST: WHATWG HTML 7.3.4 "named access on the Window object" —
// the Window object supports named properties: the value of the id content
// attribute for all HTML elements, plus the value of the name content
// attribute for embed/form/iframe/img/object elements. A bare identifier
// that misses every real global binding resolves through this fallback
// (which is why `table` — the <div id="table"> — works in browsers).
//
// THE DEFECT (M30, reproduced live on c977d27e+S264+S289 before this law):
// eu.quelltext.memory's preload.js reads the bare identifier `table`; the
// engine answered ReferenceError and the whole game-start chain
// (loadAndStartTheGame → startPreload → dealer.prepare → game.start)
// died before a single card was dealt — the live journey log:
//   [WV-ERROR] listener click: ReferenceError: 'table' is not defined
//   [WV-ERROR] stack:     at startPreload (js/preload.js:4)
//
// LAWS:
//  L1  an id'd element is reachable as a bare global (window.table → the
//      element; the .id round-trips)
//  L2  named access is the FALLBACK: an existing global binding (var) with
//      the same name SHADOWS the element (spec order)
//  L3  the name content attribute of img/form/iframe/embed/object elements
//      is also exposed (window.<name>)
//  L4  elements without id/name are NOT exposed (a random name misses)
//  L5  duplicate names (spec: an HTMLCollection) are a documented boundary:
//      the name stays unbound (never silently binds ONE element)
//  L6  identity: window.<id> IS document.getElementById(<id>) (the same
//      JS object, not a twin)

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
    std::cout << "== m30_webview_named_access — window named-access laws ==\n";

    // L1 + L5: one document carrying a unique id, a duplicate id, and a
    // no-id element.
    {
        WebViewEngine e(1);
        e.load_document(
            "assets/named.html",
            "<html><body>"
            "<div id=\"table\"><span>board</span></div>"
            "<p id=\"dup\">first</p><p id=\"dup\">second</p>"
            "<p>no id here</p>"
            "</body></html>",
            "");
        layout_once(e);
        // L1 — the unique id is a global.
        const std::string l1 = eval(
            e, "typeof table !== 'undefined' && table.id === 'table'"
               " ? 'ok' : 'MISS'");
        record("L1_id_is_bare_global", l1 == "ok", "window.table=" + l1);
        // L5 — duplicate ids stay unbound (collection boundary).
        const std::string l5 = eval(e, "typeof dup === 'undefined' ? 'ok' : 'BOUND'");
        record("L5_duplicate_stays_unbound", l5 == "ok", "typeof dup -> " + l5);
    }

    // L2 — a real global binding shadows the element of the same name.
    {
        WebViewEngine e(2);
        e.load_document(
            "assets/shadow.html",
            "<html><body><div id=\"score\">element</div></body></html>",
            "");
        std::string out, err;
        // declare a var BEFORE the element binding would be consulted —
        // the engine binds named access at load; a later var declaration
        // must win the lookup anyway (spec: real properties first).
        e.evaluate_javascript("var score = 41;", &out, &err);
        const std::string l2 = eval(e, "score === 41 ? 'ok' : String(score)");
        record("L2_var_shadows_element", l2 == "ok", "score=" + l2);
    }

    // L3 — the name attribute of an img is exposed.
    {
        WebViewEngine e(3);
        e.load_document(
            "assets/namedimg.html",
            "<html><body><img name=\"hero\" src=\"\" width=\"10\" height=\"10\">"
            "</body></html>",
            "");
        layout_once(e);
        const std::string l3 = eval(
            e, "typeof hero !== 'undefined' && hero.tagName === 'IMG'"
               " ? 'ok' : 'MISS'");
        record("L3_img_name_exposed", l3 == "ok", "window.hero=" + l3);
    }

    // L4 — nothing else leaks: a random name must miss.
    {
        WebViewEngine e(4);
        e.load_document(
            "assets/leak.html",
            "<html><body><div id=\"real\">x</div></body></html>",
            "");
        const std::string l4 =
            eval(e, "typeof nothere123 === 'undefined' ? 'ok' : 'BOUND'");
        record("L4_unnamed_stays_missing", l4 == "ok", "typeof nothere123 -> " + l4);
    }

    // L6 — identity: window.<id> IS document.getElementById(<id>).
    {
        WebViewEngine e(5);
        e.load_document(
            "assets/identity.html",
            "<html><body><div id=\"table\">t</div></body></html>",
            "");
        const std::string l6 = eval(
            e, "document.getElementById('table') === window.table"
               " ? 'ok' : 'TWIN'");
        record("L6_identity_with_getElementById", l6 == "ok", l6);
    }

    // L7 — document.head is the first <head> child of <html> (or null).
    // Live pre-fix demo (M30 probe3, the S264+S289 tree without S290b):
    //   [WV-ERROR] listener click: TypeError: cannot read property
    //   'appendChild' of undefined — at scaleAllCardsOnTheTable (card.js:147)
    //   (document.head was undefined; the card-scaling stylesheet could
    //   never be injected and every card rendered 0x0).
    {
        WebViewEngine e(6);
        e.load_document(
            "assets/head.html",
            "<html><head><title>t</title></head><body><div id=\"x\">x</div></body></html>",
            "");
        layout_once(e, 360, 640);   // CSSOM View: client box follows the
                                    // LAST rendered viewport
        const std::string l7 = eval(
            e, "document.head && document.head.tagName === 'HEAD'"
               " ? 'ok' : 'MISS'");
        record("L7_document_head", l7 == "ok", "document.head=" + l7);
        // L8 — documentElement.clientHeight is the VIEWPORT height
        // (CSSOM View 4.1 root-element law; fitOnScreen's Math.max source).
        std::string out, err;
        e.evaluate_javascript(
            "window.r1 = document.documentElement.clientHeight;"
            "window.r2 = document.body.clientWidth;", &out, &err);
        const std::string l8 = eval(
            e, "window.r1 === 640 && window.r2 === 360 ? 'ok'"
               " : (window.r1 + 'x' + window.r2)");
        record("L8_root_client_is_viewport", l8 == "ok",
               "documentElement.clientHeight x body.clientWidth (want 640x360) -> " + l8);
        // L9 — a laid-out element's client box is its layout box.
        const std::string l9 = eval(
            e, "var d = document.getElementById('x');"
               "d.clientWidth > 0 && d.clientHeight > 0 ? 'ok' : 'ZERO'");
        record("L9_element_client_is_layout", l9 == "ok", l9);
    }

    // L10 — a <style> element's innerHTML is a STYLESHEET (CSSOM law):
    // writing rules re-matches the document; rewriting the sheet REPLACES
    // its rules (no accumulation). Live pre-fix demo (M30 probe4): the
    // memory game's card-scaling sheet was parsed as a garbage HTML
    // fragment, .card{width/height} never matched, Table.height() = 0 at
    // all 11 binary-search probes and fitOnScreen converged to 1919px.
    {
        WebViewEngine e(7);
        e.load_document(
            "assets/dynstyle.html",
            "<html><head></head><body>"
            "<div id=\"t\" class=\"card\">c</div>"
            "</body></html>",
            "");
        layout_once(e, 200, 400);
        std::string out, err;
        e.evaluate_javascript(
            "var sh = document.createElement('style');"
            "sh.id = 'sheet';"
            "document.head.appendChild(sh);"
            "sh.innerHTML = '.card { width: 120px; height: 90px }';",
            &out, &err);
        const std::string before = eval(
            e, "var r = document.getElementById('t').getBoundingClientRect();"
               "Math.round(r.width) + 'x' + Math.round(r.height)");
        // rewrite REPLACES: the new sheet must not stack with the old
        e.evaluate_javascript(
            "sh.innerHTML = '.card { width: 60px; height: 30px }';", &out, &err);
        const std::string after = eval(
            e, "var r2 = document.getElementById('t').getBoundingClientRect();"
               "Math.round(r2.width) + 'x' + Math.round(r2.height)");
        const bool ok = before == "120x90" && after == "60x30";
        record("L10_style_innerHTML_is_stylesheet", ok,
               "first=" + before + " (want 120x90) rewrite=" + after + " (want 60x30)");
    }

    // L11 — W21b cascade reset: classList.remove() UN-APPLIES the rule's
    // properties (the .hidden → display:none law). Live pre-fix demo (M30
    // probe5, the real game): Table.show() removed .hidden but the table
    // stayed display:none; fitOnScreen read height 0 at all 11 probes and
    // converged to 1919px cards.
    {
        WebViewEngine e(8);
        e.load_document(
            "assets/hideshow.html",
            "<html><head><style>"
            ".hidden { display: none }"
            ".box { background-color: #00a000 }"
            "</style></head><body>"
            "<div id=\"d\" class=\"box hidden\">x</div>"
            "</body></html>",
            "");
        layout_once(e, 200, 400);
        const std::string hidden_h = eval(
            e, "var r = document.getElementById('d').getBoundingClientRect();"
               "Math.round(r.height)");
        eval(e, "document.getElementById('d').classList.remove('hidden');");
        const std::string shown_h = eval(
            e, "var r2 = document.getElementById('d').getBoundingClientRect();"
               "Math.round(r2.height)");
        // the .box background must SURVIVE the re-cascade (still matched)
        const std::string bg = eval(
            e, "getComputedStyle(document.getElementById('d'))['background-color']");
        record("L11_class_remove_unapplies",
               hidden_h == "0" && shown_h != "0" && bg == "#00a000",
               "hidden=" + hidden_h + " shown=" + shown_h + " bg=" + bg);
    }

    // L12 — JS-authored inline styles SURVIVE the W21b reset (S114 law).
    {
        WebViewEngine e(9);
        e.load_document(
            "assets/inlinekeep.html",
            "<html><head><style>.t { color: blue }</style></head><body>"
            "<div id=\"d\" class=\"t\">x</div></body></html>",
            "");
        layout_once(e, 200, 400);
        // direct style assignment (the game's own form — content.style.left;
        // style.setProperty is a known proxy defect, out of this law's scope)
        eval(e, "var d = document.getElementById('d');"
                "d.style.color = 'red';"
                "d.classList.remove('t');");   // triggers the W21b re-cascade
        eval(e, "var rr = d.getBoundingClientRect(); window.l12h = Math.round(rr.height);");
        const std::string col = eval(
            e, "getComputedStyle(document.getElementById('d')).color");
        record("L12_inline_survives_reset",
               col == "red", "color=" + col +
               " (rule-blue must not return, inline-red must stay)");
    }

    std::cout << "\nm30_named_access: " << g_pass << " passed, " << g_fail
              << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

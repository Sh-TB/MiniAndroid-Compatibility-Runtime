// m31_style_setproperty_law_test — S291: the CSSOM setProperty family on the
// style object (the M30 KNOWN BOUNDARY, now a law).
//
// Ground truth (M30 #722 live journey, eu.quelltext.memory v1.7 on main
// 3f1acec8): `style.setProperty(...)` threw "TypeError: not a function" —
// the style object's exotic define_own_property handler intercepts EVERY
// property define on the instance, and QuickJS semantics say the handler's
// FALSE is a REFUSAL, not a fall-through to the ordinary-property path —
// so the per-instance JS_SetPropertyStr("setProperty", fn) registration in
// el_get_style was silently DROPPED and the method never existed. Direct
// assignment (`el.style.width = '…'`) worked because it goes through the
// same exotic handler's CSS-key arm, which is why the corpus survived.
//
// THE LAW (CSSOM CSSStyleDeclaration): setProperty(name, value[, priority])
// sets a declaration (same S114 inline-wins storage as direct assignment),
// getPropertyValue(name) returns the value or "", removeProperty(name)
// removes the declaration. The C-defined methods live on the class
// PROTOTYPE (a plain object — instance defines stay exotic/CSS-only).
//
// Rows r1/r2/r3/r5/r6/r8 FAIL on the pristine tree (pre-fix demonstration);
// r4 (direct assignment, S114) and r7 (isolation) are the controls.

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

static std::string eval(WebViewEngine& e, const std::string& js) {
    std::string out, err;
    e.evaluate_javascript(js, &out, &err);
    if (!err.empty()) return "JSERR:" + err;
    if (out.size() >= 2 && out.front() == '"' && out.back() == '"')
        return out.substr(1, out.size() - 2);
    return out;
}

static void layout_once(WebViewEngine& e, int w = 360, int h = 640) {
    std::vector<uint8_t> buf(size_t(w) * h * 4);
    e.render(buf.data(), w, h);
}

int main() {
    std::cout << "== m31_style_setproperty — the CSSOM setProperty family ==\n";

    const char* doc =
        "<html><body style=\"margin:0\">"
        "<div id=\"a\" style=\"width:60px;height:30px\"></div>"
        "<div id=\"b\" style=\"width:60px;height:30px\"></div>"
        "</body></html>";

    // r1 — THE BOUNDARY ITSELF: setProperty exists and a call stores the
    //      declaration (read back through direct property access).
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string t = eval(e, "typeof document.getElementById('a').style.setProperty");
        const std::string w = eval(e,
            "(function(){var s=document.getElementById('a').style;"
            "try{s.setProperty('width','120px')}catch(e){return 'THREW:'+e.message}"
            "return s.width})()");
        record("r1_setProperty_stores", t == "function" && w == "120px",
               "typeof=" + t + " width=" + w);
    }

    // r2 — getPropertyValue returns the stored value, "" when absent.
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var s=document.getElementById('a').style;"
            "s.setProperty('color','rgb(255,0,0)');"
            "return s.getPropertyValue('color')+'|'+s.getPropertyValue('nosuch')})()");
        record("r2_getPropertyValue", got == "rgb(255,0,0)|", "got=" + got);
    }

    // r3 — removeProperty erases the declaration (also inline_keys, so a
    //      later cascade re-match does not resurrect it). Property-path read
    //      of an absent key answers undefined (the map-backed S114
    //      approximation); getPropertyValue answers "" per the CSSOM.
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var s=document.getElementById('a').style;"
            "s.setProperty('height','90px');s.removeProperty('height');"
            "return s.getPropertyValue('height')+'|'+(s.height===undefined?'u':'v')})()");
        record("r3_removeProperty", got == "|u", "got=" + got);
    }

    // r4 — CONTROL (S114 law, must hold both trees): direct assignment
    //      still stores and reads back.
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var s=document.getElementById('a').style;"
            "s.height='44px';return s.height})()");
        record("r4_direct_assignment_control", got == "44px", "got=" + got);
    }

    // r5 — cssText read reflects setProperty-written declarations, and a
    //      cssText SET replaces every declaration (the CSSOM replace law —
    //      pre-S291 the READ answered undefined: the "cssText" literal
    //      never matched css_key's kebab output "css-text").
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var s=document.getElementById('b').style;"
            "s.setProperty('color','red');"
            "var rd=s.cssText.indexOf('color:red')>=0;"
            "s.cssText='margin:7px;padding:2px';"
            "return rd+'|'+s.cssText+'|'+s.width})()");
        // After the cssText SET, the attribute-derived width is GONE (the
        // replace law) — the map-backed read answers undefined.
        record("r5_cssText_read_set", got == "true|margin:7px;padding:2px;|undefined",
               "got=" + got);
    }

    // r6 — LAYOUT INTEGRATION: a setProperty width change is real geometry
    //      (the S290b clientWidth read after a render).
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        layout_once(e);
        const std::string got = eval(e,
            "(function(){var d=document.getElementById('a');"
            "d.style.setProperty('width','150px');"
            "return String(d.clientWidth)})()");
        record("r6_layout_reflects", got == "150", "got=" + got);
    }

    // r7 — ISOLATION: one element's setProperty never leaks to a sibling
    //      (b keeps its attribute-derived width:60px).
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var a=document.getElementById('a'),b=document.getElementById('b');"
            "a.style.setProperty('width','200px');"
            "return b.style.width+'|'+b.clientWidth})()");
        record("r7_sibling_isolation", got == "60px|60", "got=" + got);
    }

    // r8 — ROBUSTNESS: an attempted instance write of the method name is
    //      refused (the exotic define stays CSS-only) and the prototype
    //      method remains callable afterwards.
    {
        WebViewEngine e(1);
        e.load_document("assets/s291.html", doc, "");
        const std::string got = eval(e,
            "(function(){var s=document.getElementById('a').style;"
            "try{s.setProperty='nope'}catch(e){}"
            "try{s.setProperty('margin','1px');return s.margin}catch(e){return 'THREW'}})()");
        record("r8_shadow_refused", got == "1px", "got=" + got);
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "HAS FAILURES")
              << " — " << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}

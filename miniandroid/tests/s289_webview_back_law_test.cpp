// s289_webview_back_law_test — S289 WebView back-forward list + BACK law.
//
// SOURCE FIRST:
//  * WebView.java canGoBack()/canGoForward()/goBack()/goForward()/
//    clearHistory() — the back-forward list: a loadUrl that changes the
//    document pushes the CURRENT document and drops the forward list;
//    goBack() pops one entry and re-loads it.
//  * WebView/AwContents key handling: the WebView consumes KEYCODE_BACK only
//    when the list has an entry, and it consumes the WHOLE press (DOWN
//    navigates one entry, the matching UP is consumed without navigating).
//  * Activity.java: an unconsumed BACK reaches onKeyUp → onBackPressed()
//    (the S288 law this battery re-verifies at the seam).
//
// Rows:
//   L1  fresh engine                    -> can_go_back false
//   L2  load A then B                   -> can_go_back true, url=B
//   L3  go_back                         -> true, url=A, list empty
//   L4  go_back with an empty list      -> false, url unchanged (no nav)
//   L5  A→B→C: back→B (exactly one entry), back→A, back→false
//   L6  reload the SAME url             -> no new entry (no infinite list)
//   L7  A→B, back, go_forward           -> B again, can_go_back true
//   L8  clear_history                   -> both directions empty
//   L9  webview_back_consumes matrix    -> DOWN needs history, UP needs the
//                                          DOWN decision, non-BACK never
//   L10 one physical press = one nav    -> depth decreases by exactly 1
//   L11 resolve_link_target matrix      -> local targets resolve, external /
//                                          fragment / js targets do not
#include "../src/framework/key_event_shadow.h"
#include "../src/webview/webview_engine.h"

#include <iostream>
#include <string>
#include <vector>

using miniandroid::framework::KeyEventModel;
using miniandroid::webview::WebViewEngine;
using miniandroid::webview::resolve_link_target;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& what, bool ok,
                   const std::string& detail = "") {
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (ok) ++g_pass; else ++g_fail;
}

static const char* kDocA = "<html><body><a href=\"b.html\">B</a>A</body></html>";
static const char* kDocB = "<html><body><a href=\"c.html\">C</a>B</body></html>";
static const char* kDocC = "<html><body>C</body></html>";

int main() {
    std::cout << "== s289 WebView back-forward list + BACK law ==\n";

    // L1 — a fresh engine has no history.
    {
        WebViewEngine e(1);
        e.load_document("assets/a.html", kDocA, "");
        record("L1_fresh_engine_no_history", !e.can_go_back() &&
                                                 !e.can_go_forward(),
               "can_back=" + std::string(e.can_go_back() ? "1" : "0"));
    }

    // L2 — a document change pushes the previous document.
    {
        WebViewEngine e(2);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        record("L2_load_pushes_previous",
               e.can_go_back() && e.document_url() == "assets/b.html",
               "url=" + e.document_url());
    }

    // L3 — goBack restores the previous document and empties the list.
    {
        WebViewEngine e(3);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        const bool nav = e.go_back();
        record("L3_go_back_restores",
               nav && e.document_url() == "assets/a.html" && !e.can_go_back(),
               "nav=" + std::string(nav ? "1" : "0") + " url=" + e.document_url());
    }

    // L4 — goBack with an empty list must NOT navigate.
    {
        WebViewEngine e(4);
        e.load_document("assets/a.html", kDocA, "");
        const bool nav = e.go_back();
        record("L4_go_back_empty_refused",
               !nav && e.document_url() == "assets/a.html",
               "nav=" + std::string(nav ? "1" : "0") + " url=" + e.document_url());
    }

    // L5 — A→B→C: each BACK moves exactly one entry.
    {
        WebViewEngine e(5);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        e.load_document("assets/c.html", kDocC, "");
        const bool b1 = e.go_back();
        const std::string after1 = e.document_url();
        const bool b2 = e.go_back();
        const std::string after2 = e.document_url();
        const bool b3 = e.go_back();
        record("L5_three_entry_walk",
               b1 && after1 == "assets/b.html" && b2 &&
                   after2 == "assets/a.html" && !b3 &&
                   e.document_url() == "assets/a.html",
               "seq=" + after1 + " -> " + after2 +
                   " third=" + std::string(b3 ? "nav" : "refused"));
    }

    // L6 — reloading the same url is not a new entry.
    {
        WebViewEngine e(6);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/a.html", kDocA, "");
        record("L6_same_url_no_entry", !e.can_go_back(),
               "can_back=" + std::string(e.can_go_back() ? "1" : "0"));
    }

    // L7 — goForward after a back.
    {
        WebViewEngine e(7);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        e.go_back();
        const bool fwd_ok = e.can_go_forward();
        const bool nav = e.go_forward();
        record("L7_forward_after_back",
               fwd_ok && nav && e.document_url() == "assets/b.html" &&
                   e.can_go_back() && !e.can_go_forward(),
               "url=" + e.document_url());
    }

    // L8 — clearHistory empties both directions.
    {
        WebViewEngine e(8);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        e.go_back();
        e.clear_history();
        record("L8_clear_history",
               !e.can_go_back() && !e.can_go_forward(), "cleared");
    }

    // L9 — the consumption matrix (KeyEventModel::webview_back_consumes).
    {
        const int BACK = KeyEventModel::kKeycodeBack;
        const int DPAD = KeyEventModel::kKeycodeDpadUp;
        const int DOWN = KeyEventModel::kActionDown;
        const int UP = KeyEventModel::kActionUp;
        struct Row { const char* name; int kc, act; bool can, down, want; };
        const Row rows[] = {
            {"L9a BACK DOWN + history", BACK, DOWN, true, false, true},
            {"L9b BACK DOWN no history", BACK, DOWN, false, false, false},
            {"L9c BACK UP after nav", BACK, UP, false, true, true},
            {"L9d BACK UP after no nav", BACK, UP, false, false, false},
            {"L9e DPAD_UP DOWN never", DPAD, DOWN, true, false, false},
            {"L9f DPAD_UP UP never", DPAD, UP, true, true, false},
        };
        int ok = 0;
        for (const auto& r : rows)
            if (KeyEventModel::webview_back_consumes(r.kc, r.act, r.can,
                                                     r.down) == r.want)
                ++ok;
        record("L9_consumption_matrix", ok == 6,
               std::to_string(ok) + "/6 rows");
    }

    // L10 — one press navigates exactly one entry (no double navigation).
    {
        WebViewEngine e(10);
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        e.load_document("assets/c.html", kDocC, "");
        e.go_back();                       // the DOWN edge of ONE press
        // The UP edge of the same press is consumed without navigating.
        const bool up_consumes =
            KeyEventModel::webview_back_consumes(KeyEventModel::kKeycodeBack,
                                                 KeyEventModel::kActionUp,
                                                 e.can_go_back(), true);
        record("L10_one_press_one_navigation",
               up_consumes && e.document_url() == "assets/b.html" &&
                   e.can_go_back(),
               "url=" + e.document_url() + " (a.html still on the list)");
    }

    // L11 — link target resolution.
    {
        struct Row { const char* base; const char* href; const char* want; };
        const Row rows[] = {
            {"assets/html/index.html", "edge.html", "assets/html/edge.html"},
            {"assets/html/index.html", "./sub/z.html", "assets/html/sub/z.html"},
            {"assets/html/index.html", "../x/y.html", "assets/x/y.html"},
            {"assets/html/index.html", "file:///android_asset/a/b.html", "a/b.html"},
            {"assets/html/index.html", "#main", ""},
            {"assets/html/index.html", "javascript:void(0)", ""},
            {"assets/html/index.html", "https://example.org/x", ""},
            {"assets/html/index.html", "mailto:a@b.c", ""},
        };
        int ok = 0;
        std::string bad;
        for (const auto& r : rows) {
            const std::string got = resolve_link_target(r.base, r.href);
            if (got == r.want) { ++ok; continue; }
            bad += std::string("\n    ") + r.href + " -> \"" + got +
                   "\" (want \"" + r.want + "\")";
        }
        record("L11_link_target_resolution", ok == 8,
               std::to_string(ok) + "/8 rows" + bad);
    }

    // L12 — location.reload() posts a reload of the CURRENT document and
    // does NOT grow the history (HTML §7.3.2: reload keeps the list).
    {
        WebViewEngine e(12);
        std::vector<std::string> navs;
        e.set_navigate_hook([&](const std::string& u) { navs.push_back(u); });
        e.load_document("assets/a.html", kDocA, "");
        e.load_document("assets/b.html", kDocB, "");
        const bool before = e.can_go_back();
        std::string out, err;
        e.evaluate_javascript("location.reload()", &out, &err);
        e.tick(16.0);
        record("L12_location_reload_posts_navigation",
               navs.size() == 1 && navs[0] == "assets/b.html" && before &&
                   e.can_go_back(),
               "navs=" + std::to_string(navs.size()) +
                   (navs.empty() ? std::string() : " target=" + navs[0]));
    }

    std::cout << "\n== s289: " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}

# [MAIN-CODER][#722 + #39] Memory Game / eu.quelltext.memory — M30 landing re-verified on M31, close payload (PUBLICATION_PENDING)

> Target: issues #722, #39. Status: PUBLICATION_PENDING. Publish + close when Issues:write token exists.

---

[MAIN-CODER][2026-12-17] M31 audit verdict: **#722 (coder-B Memory Game title-ownership) and #39 (the eu.quelltext.memory compatibility report) are DONE on public main — close both.**

**The landing commit is on remote main: `3f1acec8` "m30 — #722/#39 THE WEBVIEW WAVE" (2026-12-16 17:19 UTC)**, carrying:
- S264 the hit-stacking law (coder-B's stranded contribution, recovered with attribution from the #722 artifact, patch sha256 10811ee3…): candidates rank by the nearest positioned ancestor's (z-index, document order) — the containing block — then depth, then list position; laid-out replaced elements (img/svg) are hit candidates. Pre-fix red demo on pristine c977d27e (w47 2/4), post-fix 4/4.
- S289 the WebView navigation laws (coder-04's stranded contributions 595246ef/02b1449d, recovered with attribution): the back-forward list, canGoBack/goBack, resolve_link_target (RFC 3986), link navigation at the frame boundary, location.reload, webview_back_consumes. Test s289_webview_back_law_test 12/12.
- S290a-e the M30 live-journey laws: window named access (WHATWG 7.3.4), document.head + clientWidth/clientHeight (CSSOM View 4.1), style-element innerHTML IS a stylesheet (CSSOM), the W21b cascade RESET law (classList.remove un-applies), the parse-diagnostic fixes.
- The COMPLETE GAME journey verified live on main: menu → dealer → fitted board → 3 pairs matched by real taps → game-over → confetti → menu return; gameplay frames byte-identical across runs.
- M30's own gates: battery-seq 101/101, check-source-parity 92/92, 7-anchor zero-drift matrix byte-identical.

**M31 independent re-verification (this session, fresh clone @ 3f1acec8):** the m31 session re-ran the 7-anchor zero-drift matrix on the pristine 3f1acec8 binary — cpustats d200915c2b7642ce / mancala 488a1463c834801c / anothermonitor e66aa63422752170 / droidtop 51f4b2e12c950565 / slot 282235370e4ef0f3 / tri.peaks 27143fe3e803470a — 6/7 exact matches to the M28-M30 recorded faces (dooz shows the documented continuous-draw timeout-race face under this machine's load, deterministic 3/3 on both binaries compared).

**The M30 KNOWN BOUNDARY is now CLOSED too:** `style.setProperty(...)` (the style-object proxy masking the C-defined method) — fixed and law-tested this session as S291 (commit m31, tests/m31_style_setproperty_law_test.cpp 8/8, pre-fix red demo 7/8 on pristine 3f1acec8), together with three more latent defects the new test surfaced (cssText read answered undefined for every app since the css_key camel→kebab mismatch; cssText-set; the bogus-key pollution on method-name writes) and the S291 forced-reflow layout-invalidation law. The next-wave boundary named by M30 is gone.

Nothing remains actionable on #722/#39 — close both with this receipt.

## Publication record (M33 session, token returned)
- Published to #722: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/722#issuecomment-7814360329 (comment 7814360329, 2026-12-17T17:18:39Z)
- Published to #39: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/39#issuecomment-7814361529 (comment 7814361529, 2026-12-17T17:18:41Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed

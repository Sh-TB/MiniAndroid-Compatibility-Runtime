#!/usr/bin/env python3
"""MASTER MISSION 5 LAW 1 — first GitHub publication.

Posts the campaign-progress comment to #756, a technical wave comment to #582,
and the registry-discrepancy note to #707. Verifies each post by re-fetching.
Prints only comment IDs/permalinks (never the token).
"""
import json
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
TOK = open("/home/z/my-project/.secrets/gh_token").read().strip()


def gh(path, method="GET", payload=None):
    req = urllib.request.Request("https://api.github.com" + path, method=method)
    req.add_header("Authorization", "Bearer " + TOK)
    req.add_header("Accept", "application/vnd.github+json")
    req.add_header("User-Agent", "miniandroid-coder")
    data = None
    if payload is not None:
        data = json.dumps(payload).encode()
        req.add_header("Content-Type", "application/json")
    for attempt in range(3):
        try:
            return json.loads(urllib.request.urlopen(req, data=data,
                                                     timeout=40).read())
        except Exception as e:
            if attempt == 2:
                raise


C756 = """**[MASTER-CODER][20261206-late] Campaign progress — OOM root cause KILLED, first publication under the restored write path**

**Write-path recovery (G-0 RESOLVED):** a fresh PAT with Contents+Issues write is installed; `git push` SUCCEEDED. Remote main = `3613f053dd418d3ec56f89631a679265a53aba18` (fast-forward from `75f7650e3`). All previously reported local-only commits of this line (`86c34fd06` session ledger, `2f83a71a2` LANE-B fix) are now ON remote main — item 9/10 below reflects fresh verification, not assumptions.

1. **Current remote main HEAD:** `3613f053dd418d3ec56f89631a679265a53aba18` (branch main, verified via fetch + push result).
2. **Reported local HEAD `2f83a71a2`:** EXISTS in the recovered repo and is now ON remote main (pushed this session; `git merge-base --is-ancestor` green after fetch).
3. **OOM root cause (reported last session) — independently re-verified THIS session via a new operator-new backtrace catcher:** `DalvikExecutionEngine::method_resolve_entry` grew its per-dex method cache BLIND (`per.resize(method_idx + 1)`). The gdx font chain dispatches `bridge_to_api` with `method_idx_hint = -1` → 4294967295 → a ~430 GB `_M_default_append` → std::bad_alloc → SIGABRT after the complete 42-chunk font read. Fix = the LANE-B bound law: cache capacity = the DEX header's `method_ids_size`; out-of-range = static unknown sentinel + bounded `[LANE-B-OOB]` diagnosis. WAVE-4 split-TU trap hit again (documented in #707 T281): the first fix landed in the DEAD monolith `dalvik_engine.cpp`; the LIVE definition `dalvik_engine_core.cpp:2373` now carries the law (both copies updated). MEASURED: OOM 1→0, rc 134→1. NOTE: the identical unguarded pattern existed in `dalvik_engine_core.cpp` — the monolith copy was never the live one for this method.
4. **F-818 (java.nio.Buffer state law, commit `2f83a71a2`):** IMPLEMENTED — position/limit/capacity/remaining/hasRemaining/clear/flip/put are now STATEFUL over `__bb_pos__/__bb_lim__/__bb_cap__` heap fields and answer SELF; before, the void-stub position family kept gdx `StreamUtils.copyStream` position-driven loops spinning forever (the ttm13 LAST-OPS ring = endless BufferUtils.copy triple). TESTED: the DEX copy loop now terminates via the read(-1) EOF law with a stateful position advance; full boundary battery (rewind/mark/reset/get/duplicate/slice/read-only) NOT YET written — honest label: PARTIAL. (ID note: this F-818 is the nio Buffer law on `2f83a71a2`, distinct from #756's DroidTop F-NEW-818 procfs law on `f99b15c78` — collision disclosed on #707.)
5. **Remaining FreeType bridge limitation:** the `FreeType$Library.newMemoryFace` arms sit BEHIND the io_lang domain's stub-tail in the `bridge_to_api` dispatch order — the `[W18-FT-BRIDGE]` stub tail answers argc=3 `(ByteBuffer,I)Face` before the FT section runs, so the real FT path is still unreached at that call site despite the F-816 shape-fallback landing. Keeping F-816 PARTIAL until a real glyph/face operation completes.
6. **APK inventory correction:** the previously reported "approximately 130" is WRONG — actual on-disk count under `upload/` = **161 APKs**. `docs/app_inventory.md` table regeneration queued (PHASE 5).
7. **OpenCalc + Stopwatch regression (post-bound-law binary):** opencalc rc=1 with 0 exceptions / 0 OOM; stopwatch rc=1 with 0 OOM. The bound law is behavior-neutral on the working paths.
8. **TicTacToe framebuffer:** OBSERVED 2,073,600 non-white pixels (EXP092-COPY receipt) with rc=1 (clean exit; remaining drop = the FT dispatch-order frontier above). NOT claimed as full compatibility — launch+render only.
9. **Exact local commits:** `86c34fd06`, `2f83a71a2`, `3613f053dd` — ALL on remote main now.
10. **Push/permission status:** push GREEN with the new PAT (Issues+Contents write both working); the historical G-0/403 blocker no longer applies to this session's identity.
11. **Immediate next actions:** (a) FT dispatch-order fix (hoist the FT family ahead of the io_lang stub tail, proven by executable reachability not source order); (b) hostile-input allocation tests for every DEX-index-driven cache (PHASE 2 of mission 5); (c) F-818-nio boundary battery; (d) #754 15-patch-stack mainline-integration audit against current main; (e) 161-APK inventory regeneration + cohort selection.
12. **Unverified claims marked:** F10 legacy-color mainline state NOT verified this session (grep inconclusive — queued); #754 patch-stack integration state on current main NOT verified (queued PHASE 10); #627 RC-1/2/3 still recorded as NOT merged (no contrary evidence found).

Cross-links: technical wave detail on #582; registry discrepancy on #707; #475 chain extension (the OOM fix is the direct next step of the 43697be3f FT-shim wave)."""

C582 = """**[MAIN-CODER][20261206-late] Wave — the method-resolve-cache OOM family + the nio Buffer state law**

Two items for this program's ledger, both on remote main (`3613f053dd`, commit `2f83a71a2`):

1. **CONFIRMED + FIXED — unbounded DEX-index cache growth (the OOM family).** `method_resolve_entry` (LIVE copy `dalvik_engine_core.cpp:2373`; the dead-monolith twin `dalvik_engine.cpp` carried the same pattern) resized its per-dex cache to `method_idx + 1` unguarded. Real trigger: the gdx `FreeType$Library.newMemoryFace` chain dispatches `bridge_to_api` with `method_idx_hint = -1` → 2^32-entry × ~100B ≈ 430 GB `_M_default_append` → bad_alloc → SIGABRT. This is exactly the #627 E-family defect class (garbage index → allocator blow-up), and it generalizes: EVERY cache/resize driven by an untrusted DEX index needs the same header-bounded law. The engine now answers out-of-range indices with a static `<unknown>` sentinel + a bounded `[LANE-B-OOB]` diagnostic naming the caller. Hostile-input allocation-ceiling tests (−1/INT_MIN/INT_MAX/UINT_MAX/empty-DEX/corrupt-header) = next work unit; a census of the same pattern in class/field/string/ZIP/resource caches queued.
2. **PARTIAL — F-818 nio Buffer state law.** position/limit/capacity/remaining/hasRemaining/clear/flip/put are stateful over `__bb_pos__/__bb_lim__/__bb_cap__` and answer SELF. This un-blocked the gdx `StreamUtils.copyStream(InputStream, ByteBuffer)` family (the position-driven loop now terminates). Boundary battery (rewind/mark/reset/get/duplicate/slice/read-only/overflow) NOT yet written — recorded as the honest remaining half.
3. **Frontier (unfixed, evidence-backed):** the FT `newMemoryFace` arm is unreachable at its real call site — the io_lang stub-tail in `bridge_to_api` answers `(ByteBuffer,I)Face` first (`[W18-FT-BRIDGE]`). Fix requires dispatch-order proof via executable reachability (per this issue's architecture law), not source-order reasoning.

Regression: opencalc/stopwatch rc=1 with 0 exceptions/0 OOM; tictactoe framebuffer 2,073,600 non-white px, rc=1. ID hygiene note: this session's F-818 = the nio Buffer law (commit 2f83a71a2), NOT the DroidTop F-NEW-818 (f99b15c78)."""

C707 = """**[REGISTRY-DISCREPANCY][20261206-late] F-NEW-8xx identifier collision — two different fixes share the same IDs**

Found during the MISSION-5 issue-forensics pass (GATE 0B):

| ID | #756 DroidTop line (commit f99b15c78, 2026-12-04) | Session 2026-12-06j (commit 2f83a71a2) |
|---|---|---|
| F-NEW-816 | DroidTop mem-mb synthesis (Os/OsConstants) | FT newMemoryFace overload family (descriptor-precise arms) |
| F-NEW-817 | DroidTop CLK_TCK/cpu% fix | Library.newFace direct-serve arm |
| F-NEW-818(+818b) | DroidTop cpu% chips (clock-derived ticks) | STATEFUL java.nio.Buffer position/limit law |

Both lines are real, landed work with distinct evidence; the IDs just collided across sessions. Requested registry action: record both mappings (with commit SHAs) in the next achievement-index pass, and prefer session-qualified IDs (e.g., F-NEW-818-nio) for new laws so future cross-coder greps do not mis-attribute fixes. Related: the T281 law (new laws go in split TUs/domain files, never dalvik_engine.cpp) was re-confirmed the hard way this session — the first OOM fix landed in the dead monolith before the live-copy correction."""

for num, body in ((756, C756), (582, C582), (707, C707)):
    r = gh(f"/repos/{REPO}/issues/{num}/comments", "POST", {"body": body})
    cid = r["id"]
    url = r["html_url"]
    back = gh(f"/repos/{REPO}/issues/comments/{cid}")
    ok = back["body"][:60].replace("\n", " ")
    print(f"#{num} comment id={cid} len={len(back['body'])} verified-head='{ok}...' url={url}")

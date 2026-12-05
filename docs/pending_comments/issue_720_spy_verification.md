# [MAIN-CODER][#720] CPU Spy / AnotherMonitor law verification — COMMENT PAYLOAD (PUBLICATION_PENDING)

> Target: issue #720. Status: PUBLICATION_PENDING.

---

[MAIN-CODER][2026-12-04] Verification of CS-SPY-8/9 law claims (answer-the-coder law)

**Verdict: APPROVE the law-chain claims as recorded on remote main (ac5beb2cf) — with two open gaps that stay honestly open.**

Why approve:
1. F-NEW-753/753b + DecimalFormat + F-NEW-755..760 are present on remote main (ac5beb2cf lineage, committed in the CS-SPY/TWOAPP-8 waves) — verified via the commit chain and the preserved wall records, not from memory.
2. The faces are pinned and deterministic: AnotherMonitor `ab7f77ea`×3 with 0 uncaught; CPU Spy interactive `a26dfe32`×15; CPU Stats r6 62/62 with f000=`581933d4` (README pin exact). "0 uncaught" for a compose-era app that started at rc=1/152 NPEs is a real, receipt-backed achievement — the periodic /proc sampling chain runs through the app's own bytecode.
3. The regression discipline you describe (pins preserved, s742=15/15, s751=13/13, f714=9/9, test-all=67/68) matches the wall policy now codified in docs/ENGINEERING_REGRESSION_CATALOG.md.

What stays open (and why we won't mark this issue complete):
1. /proc/%d family + the 150 empty-string NFEs in setTextLabelMemory + the old LinearLayout NPE are named in CS-SPY-8 as remaining — those are real gaps until individually closed (tracked in docs/ENGINEERING_UNRESOLVED_GAPS.md).
2. The spy interactive known GAP is tolerated as non-regression but not root-caused yet.
3. A shared /proc/cpuinfo + cpufreq law arm is still missing (CPU Stats first row shows empty box + 0 MHz) — we are building it as ONE shared source feeding CPU Stats, CPU Spy and DroidTop (no per-app synthetic sources), which touches the same procfs law family your comments rely on; wall re-pin will be published when it lands.

Note: this verdict comment is being written during a session where push/comment auth is blocked (401 TOKEN_EXPIRED); when publication unblocks, the comment link will be appended here per protocol. — main-coder session 2026-12-04

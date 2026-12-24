# M57 SESSION STATE — 2026-12-24 (wave-1 landed: the dooz recovery)

## Delivered this session (ALL PUSHED to origin/main)

| Wave | Commit | Content | Verification |
|---|---|---|---|
| M57 wave-1 | `fe3a6312` | **F-NEW-957** (the copy-ctor TOARRAY law: `new ArrayList(c)` runs the APP's own `toArray()` for DEX-defined collections — the F947 arm had copied kotlin ArrayDeque's raw CAPACITY as the element count) + **F-NEW-958** (the vsync-tick halt gate: the keepalive tick fired in the same interpreter epilogue as a `return`; the nested pump's F-084 tail CLEARed `halted_`; the loop fell past the return into R8 dead code — the fabricated pv0.b NPE) + **F-NEW-959** (RingtoneManager.getRingtone NEVER null + Ringtone.getTitle non-null — clock_3's alarm-alert NPE family) + battery member #113 `m57_arraydeque_ringtone_law_test` (9/9) + the M57 RECV-WATCH instruction-boundary probe (env-gated) | **dooz_23 AND dooz_24 RECOVERED** DEFAULT_BACKGROUND_ONLY→REAL_APP_CONTENT, face `a0fae9072313e2d1` (the #573 anchor pin RESTORED; 121 colors / 11.18% nonbg == the M49 census record; 3+3 cold runs byte-identical); clock_3 rc 1→0 NPE 1→0 pin-neutral; gates: dooz24 MATCH-PIN, 12 other anchors byte-identical, zero new drift; battery FULL FRESH 112/113 (the 1 = the pre-existing m49w4 flake) |

Publications (read-back byte-verified): #573 comment `8035260899`,
#783 comment `8035261325`, #787 comment `8035261722`.

## Key results

1. **dooz_24** (#573): REAL_APP_CONTENT, face `a0fae9072313e2d1` — the
   anchor pin RESTORED. The recorded "Flow-cancellation family" was a
   mis-attributed terminal (the AbortFlow chain is handled correctly by
   `Llo;.B`'s exact-type handler).
2. **dooz_23** (#573/#787): REAL_APP_CONTENT, same true face. The gates
   script's dooz23 pin (`d602648e`) is STALE (it recorded the white face)
   — re-baseline candidate.
3. **clock_3** (#783): rc 1→0 SUCCESS, the alarm-alert ringtone NPE 1→0,
   face `c77b1d5630a99384` unchanged.
4. **Dooz interaction (L5 first datum)**: `--tap 540,960@6` — touch
   DISPATCHED+CONSUMED by the Compose host, "New game" content drawn; the
   post-tap recomposition does NOT settle (the F084 budget halts) — the
   recomposition-loop family is the recorded next Dooz frontier.

## The next frontiers (ordered, with next reproduction)

1. **dooz post-tap recomposition loop** (#573): after a consumed tap the
   recomposition never quiesces (rebate chain >120s, wall-clock halts).
   Repro: `./miniandroid/build/miniandroid run apk_cache/io.github.yamin8000.dooz_24.apk
   --width 1080 --height 1920 --frames 16 --max-seconds 25 -o <dir> --tap 540,960@6`.
2. **retromusic media-AIOOBE** (#787): refined to the okio/Wire decode —
   `Lokio/ByteString;.i pc=2` (`getByte(2)` on a length-2 ByteString) from
   the `support/v4/media/a;.e` sparse-switch `List<ByteString>` codec; the
   under-length points at the okio buffer/parse chain (the producer). Also
   NEW: MusicService.onCreate/h/G/E/A NPEs + `m5/j;.onCreate` ISE +
   NavHostFragment.onAttach ISE. Probe: `MINIANDROID_METHOD_TRACE=Lokio/Buffer;`.
3. **kotlin-reflect CNFE cluster** (#787 rows): asteroids_revenge,
   composeStopwatch, libretorrent (+ memory_34's appcompat theme chain).
4. **blockblast native loading** (#787 row, unchanged).

## Reproducibility

- Repo: /home/z/my-project/MiniAndroid-Compatibility-Runtime (build:
  `cd miniandroid && make -j2 all`; the wave-1 binary SHA-16
  `6cd7475fc7245b81` pre-F959; current HEAD `fe3a6312`).
- Battery: `bash /home/z/my-project/scripts/m57_battery.sh` (113 members;
  fresh .rc in run/m57/battery; list: run/m57/battery_tests.txt — the m56
  list + member #113).
- Gates: `bash /home/z/my-project/scripts/m56_gates_final.sh` (the dooz23
  pin is STALE-white; expect DRIFT to `a0fae9072313e2d1` = the true face).
- APKs: /home/z/my-project/apk_cache == apk_corpus (same hashes).
- Evidence: miniandroid/evidence/m57/F957_958_959_DOOZ_RECOVERY.md; run
  artifacts run/m57/{f957,f958,f959,gates_f958.log,battery/,media/}.
- The M57 probes (env-gated, evidence-only): MINIANDROID_RECV_WATCH /
  MINIANDROID_RECV_WATCH_REG (the instruction-boundary register watch —
  the tool that pinned the F-958 flip).
- Battery-cache law (unchanged): the fresh 112-member run this session
  re-established the full baseline on `fe3a6312`'s laws; F-957/F-958/F-959
  are proven unreachable in every other member (zero rows in all logs).

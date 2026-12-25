#!/usr/bin/env bash
# cont83_build_anchors.sh — build the F-NEW-387 first-party anchor set.
#
# Each anchor is a REAL ELF64 shared object carrying the ANDROID soname so
# an app lib's DT_NEEDED (libm.so/liblog.so/…) matches by SONAME when the
# runtime pre-loads it RTLD_GLOBAL (native_dep.cpp). The anchor's own
# dependency chain pulls the REAL host library, so the app's undefined
# symbols resolve against genuine implementations — never a stub:
#   libm.so       → -lm            (glibc libm: layout-free C math surface)
#   libdl.so      → -ldl           (glibc dl: dlopen/dlsym contracts)
#   libstdc++.so  → anchor against -lstdc++ (CONT-113 F-NEW-460: an empty
#                    anchor SATISFIED the Android DT_NEEDED by SONAME and
#                    thereby BLOCKED glibc's real libstdc++.so.6 — every
#                    Itanium-ABI symbol the NDK C++ libs need
#                    (__cxa_pure_virtual, operator new, ...) died with
#                    "undefined symbol". The anchor must carry the real
#                    host C++ ABI in its dependency chain, exactly like
#                    the libm/libc anchors carry -lm/-lc; layout-free
#                    Itanium-ABI symbols are SysV-stable, the same ABI
#                    caveat as the C anchors).
#   liblog.so     → first-party implementation of the core liblog surface
#                    (__android_log_print/write/vprint/buf_print) writing
#                    bounded [LOG] rows to stderr — a real compatibility
#                    implementation, not a fake success.
#   libc.so       → empty anchor against -lc (glibc). ABI caveat recorded:
#                    layout-free C symbols are SysV-stable; bionic struct
#                    layouts (pthread/FILE) remain the named risk.
#
# M61 (#612 section 2 — anchor output-aware dependency tracking): the
# Makefile now drives this script from PER-ANCHOR file rules, so an
# unchanged anchor NEVER relinks. Invocation contract:
#   --out DIR       output directory. Default: miniandroid/build/anchor_libs
#                   (the loader resolution documented in native_dep.cpp
#                   anchor_dir(): $MINIANDROID_ANCHOR_DIR, else
#                   <binary_dir>/anchor_libs — i.e. anchors live BESIDE the
#                   runtime binary, which for the production tree IS
#                   build/). The Makefile passes $(BUILDDIR)/anchor_libs so
#                   every build profile is self-contained and a DEV=1 tree
#                   can no longer overwrite the production anchor set.
#   --only LIST     comma-separated anchor FILE names to build; every other
#                   anchor is left untouched (a Make per-output rule says
#                   exactly which file is stale). Default: all eleven.
#   --print-facts   after building, walk the output directory and print the
#                   soname+sha16 evidence rows (the old unconditional
#                   footer). The Makefile's per-anchor rules instead assert
#                   their OWN soname on every rebuild (cheap, exact), so
#                   the full walk is no longer repeated on every build.
#
# Parallel safety: every invocation compiles through its OWN mktemp dir —
# the old fixed /tmp/cont83_anchors/ was a race between concurrent
# `make -j` anchor recipes. The temp dir is removed on exit.
set -euo pipefail
# Repo root derived from THIS script's location (fresh-container law: no
# container-specific absolute paths — the T17-era `cd /home/z/fresh-repo`
# broke every container that didn't mount that exact path).
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# A relative --out is resolved against the CALLER's directory (the Makefile
# passes $(BUILDDIR)/anchor_libs from miniandroid/), never against the repo
# root; capture the caller's pwd before the cd below.
CALLER_PWD="$PWD"
cd "$REPO_ROOT"

OUT=""
ONLY=""
PRINT_FACTS=0
while [ $# -gt 0 ]; do
    case "$1" in
        --out) OUT="$2"; shift 2 ;;
        --only) ONLY="$2"; shift 2 ;;
        --print-facts) PRINT_FACTS=1; shift ;;
        *) echo "cont83_build_anchors.sh: unknown argument: $1" \
           "(usage: --out DIR --only a.so,b.so --print-facts)" >&2; exit 2 ;;
    esac
done
if [ -z "$OUT" ]; then
    # Default: the production location (repo-root relative, as before M61).
    OUT=miniandroid/build/anchor_libs
elif case "$OUT" in /*) false ;; *) true ;; esac; then
    OUT="$CALLER_PWD/$OUT"
fi
mkdir -p "$OUT"
TMP="$(mktemp -d /tmp/cont83_anchors.XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

# want <filename> — is this anchor in the --only selection? (empty = all)
want() {
    [ -z "$ONLY" ] && return 0
    case ",$ONLY," in (*",$1,"*) return 0 ;; (*) return 1 ;; esac
}

# assert_soname <output.so> <expected soname> — hard gate on every rebuild
# (the old script only PRINTED sonames at the end; a wrong SONAME now fails
# the build instead of shipping a silent mismatch).
assert_soname() {
    local got
    got="$(readelf -d "$1" | sed -n 's/.*SONAME.*\[\(.*\)\].*/\1/p')"
    if [ "$got" != "$2" ]; then
        echo "cont83_build_anchors.sh: $1 carries SONAME '$got' (expected '$2')" >&2
        exit 1
    fi
}

# ── liblog first-party implementation ───────────────────────────────────
# (source: scripts/cont83_log_shim.c — tracked file, Make prerequisite)
if want liblog.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,liblog.so \
        -o "$OUT/liblog.so" scripts/cont83_log_shim.c
    assert_soname "$OUT/liblog.so" liblog.so
fi

# ── host-library anchors (soname + real dependency chain) ───────────────
# (payload: scripts/cont83_anchor_empty.c — tracked file, Make prerequisite)
if want libm.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libm.so -Wl,--no-as-needed -lm \
        -o "$OUT/libm.so" scripts/cont83_anchor_empty.c
    assert_soname "$OUT/libm.so" libm.so
fi
if want libdl.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libdl.so -Wl,--no-as-needed -ldl \
        -o "$OUT/libdl.so" scripts/cont83_anchor_empty.c
    assert_soname "$OUT/libdl.so" libdl.so
fi
if want libstdc++.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libstdc++.so -Wl,--no-as-needed -lstdc++ \
        -o "$OUT/libstdc++.so" scripts/cont83_anchor_empty.c
    assert_soname "$OUT/libstdc++.so" libstdc++.so
fi

# ── libc anchor WITH the bionic-stdio shim family (T22, F-NEW-564) ──────
# ROOT LAW (measured, scripts/t22_stdio_probe.c + LD_DEBUG=bindings): a
# dlopen'd app lib resolves symbols through its LOCAL scope FIRST — and the
# pre-loaded anchor libc.so puts REAL glibc in that scope, so the app lib's
# stdio binds glibc while its __sF binds the exe's global-scope fake array
# (glibc has no __sF). glibc fflush on an 88-byte-stride fake FILE =
# the libtmessages SIGSEGV at fflush+0x97 (T19 attribution).
# THE ONE-POINT FIX: the anchor itself exports the bionic-stdio surface
# (__sF + redirect-if-fake shim family, same first-party source as the
# exe's bionic_compat.c) — the app lib's whole stdio family then binds ONE
# module (dep scope) and never mixes layouts. exe-side callers keep the
# exe's own shim (each world self-consistent; no FILE* crosses worlds).
# S188-W8 F-NEW-585: the bionic pthread-attr shadow ships in the anchor
# libc.so too — libflutter's DT_NEEDED puts the anchor FIRST in its
# dependency scope, ahead of the exe (live W8 evidence: the exe's
# rdynamic shadow never won the binding; the anchor did).
if want libc.so; then
    cp miniandroid/src/jni/bionic_compat.c "$TMP/bionic_compat.c"
    cp miniandroid/src/jni/pthread_shadow.c "$TMP/pthread_shadow.c"
    gcc -shared -fPIC -O2 -Wl,-soname,libc.so -Wl,--no-as-needed -lc \
        -o "$OUT/libc.so" "$TMP/bionic_compat.c" "$TMP/pthread_shadow.c"
    assert_soname "$OUT/libc.so" libc.so
fi

# ── T18 anchor set, restored to the tracked build (fresh-container law) ─
# The T18-era built anchors stayed LOCAL (ZERO-APK spirit) and their build
# was never wired into this script — every fresh container re-lost them
# (the exact F-NEW-387 failure class: soname-carrying shells are REQUIRED
# DT_NEEDED match targets; without them libtmessages dlopen dies with
# "libjnigraphics.so: cannot open shared object file" before JNI_OnLoad).
# Design: empty shells with Android sonames — the app lib's undefined
# gl*/egl*/AndroidBitmap_*/ANativeWindow_*/ symbols resolve through
# the GLOBAL scope to the exe's -rdynamic first-party implementations
# (212-symbol surface, [JNIG-ANCHOR] law). libz passthrough links -lz.
# libOpenSLES: first-party SPEC surface (T22) — the SL_IID_* interface
# GUIDs + slCreateEngine with the honest SL_RESULT_FEATURE_UNSUPPORTED
# verdict (T18's "spec GUIDs + FEATURE_UNSUPPORTED" design, reconstructed
# from the tracked spec text — source scripts/cont83_sles_anchor.c).
if want libOpenSLES.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libOpenSLES.so \
        -o "$OUT/libOpenSLES.so" scripts/cont83_sles_anchor.c
    assert_soname "$OUT/libOpenSLES.so" libOpenSLES.so
fi
# libjnigraphics: first-party 3-func AndroidBitmap surface (T22) — reaches
# the exe's BitmapStore through the __ma_bitmap_query C-ABI helper
# (jobject=0x500000000|heap_id marshaling law).
if want libjnigraphics.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libjnigraphics.so \
        -o "$OUT/libjnigraphics.so" scripts/cont83_jnig_anchor.c -ldl
    assert_soname "$OUT/libjnigraphics.so" libjnigraphics.so
fi
# libEGL: full first-party EGL surface (S188-W2) — the 20 egl* symbols
# libflutter.so needs; token state machine + exe-side PGL hooks via the
# __ma_egl_* C-ABI helpers. The old single-symbol anchor (T22) died every
# Flutter-family dlopen with "undefined symbol: eglGetCurrentDisplay".
if want libEGL.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libEGL.so \
        -o "$OUT/libEGL.so" scripts/cont83_egl_anchor.c -ldl
    assert_soname "$OUT/libEGL.so" libEGL.so
fi
# libGLESv2: the 15 GLES2 symbols libflutter.so needs that the exe's
# PortableGL surface does NOT export (S188-W2). ONLY those 15 — a symbol
# exported by BOTH would bind the app to this anchor instead of the exe's
# real PortableGL implementation (resolution-order law, see the anchor).
if want libGLESv2.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libGLESv2.so \
        -o "$OUT/libGLESv2.so" scripts/cont83_glesv2_anchor.c -ldl
    assert_soname "$OUT/libGLESv2.so" libGLESv2.so
fi
# libandroid: honest first-party surface (T22) — ANativeWindow identity
# tokens + no-buffer window ops + NULL-asset AAsset family.
if want libandroid.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libandroid.so \
        -o "$OUT/libandroid.so" scripts/cont83_android_anchor.c
    assert_soname "$OUT/libandroid.so" libandroid.so
fi
if want libz.so; then
    gcc -shared -fPIC -O2 -Wl,-soname,libz.so -Wl,--no-as-needed -lz \
        -o "$OUT/libz.so" scripts/cont83_anchor_empty.c
    assert_soname "$OUT/libz.so" libz.so
fi

# Evidence walk (explicit — the old unconditional footer printed on EVERY
# build; the per-anchor rules now assert their own SONAME on rebuild, so
# the full soname+sha16 listing is requested when evidence is wanted).
if [ "$PRINT_FACTS" -eq 1 ]; then
    for f in "$OUT"/*.so; do
        printf '%s soname=%s sha16=%s\n' "$f" \
          "$(readelf -d "$f" | sed 's/.*\[\(.*\)\]/\1/')" \
          "$(sha256sum "$f" | cut -c1-16)"
    done
fi

# MiniAndroid Runtime v0.1 - Simple Makefile
# For systems without CMake

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -O2 -MMD -MP
# AUD-09 (cross-coder audit 2026-11-20): a failed recipe must not leave a
# partial/corrupt target artifact behind — behavior demonstrated on a failed
# rule before enabling (evidence/audit/RAW_LOGS/, MASTER_AUDIT.md).
.DELETE_ON_ERROR:
# Repo-root discovery (R11/R23: builds must work outside one developer's VM).
REPO_ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
# EXP-097 §7: rlottie headers + rlottie static lib for Lottie rendering.
RLOTTIE_DIR ?= $(REPO_ROOT)/tools/rlottie
# Optional codecs (AOSP-style codec availability): WebP/Lottie are compile-time
# optional so the runtime also builds where those libs are not ported yet.
MINIANDROID_HAVE_WEBP ?= 1
MINIANDROID_HAVE_LOTTIE ?= 0
# GP583-BUILD-001 fix: the BASE include assignment must come BEFORE every
# optional `INCLUDES +=` block. The old order appended the Lottie include
# first and then REPLACED INCLUDES wholesale on the next line, so a custom
# RLOTTIE_DIR build enabled the feature and linked librlottie.a yet could
# not find rlottie_capi.h (make -pn showed the expanded INCLUDES without
# the Lottie path). Base first, appends after — the += blocks now survive.
INCLUDES = -Isrc -Isrc/webview -Isrc/apk -Isrc/dex -Isrc/runtime -Isrc/api -Isrc/graphics -Isrc/diagnostics -Isrc/resources -Isrc/renderer -Isrc/framework -Isrc/storage -Isrc/fonts -Isrc/gles -Isrc/jni -Isrc/audio -Ithird_party/portablegl -I/usr/include/freetype2 -Ithird_party/nlohmann_json/include
ifeq ($(MINIANDROID_HAVE_WEBP),1)
CXXFLAGS += -DMINIANDROID_HAVE_WEBP
endif
ifeq ($(MINIANDROID_HAVE_LOTTIE),1)
INCLUDES += -I$(RLOTTIE_DIR)/inc
CXXFLAGS += -DMINIANDROID_HAVE_LOTTIE
endif

# W23-P120 FASTPROFILE (opt-in): `make FASTPROFILE=1 all` compiles the same
# -O2 code with -g1 (line tables, no var-tracking/var-location DWARF).
# Measured: heaviest TU 23.0 s vs 31.7 s at -g; .text sections BYTE-IDENTICAL
# (sha 3b32cee0e3086459 both — debug-info-only change, zero codegen impact).
# Full-build -j2: 317.05 s vs 386.35 s at -g. The engine-family rules below
# already append explicit -g0, which keeps winning over -g1.
ifeq ($(FASTPROFILE),1)
CXXFLAGS := $(subst -g , -g1 ,$(CXXFLAGS))
endif

# M65 (#612) OPTSIZE (opt-in): `make OPTSIZE=1` compiles with -Os instead of
# -O2. Measured on the build host (2026-12-27, clean `make -j2 all`,
# evidence/i790/m65/): build 406.7s -> 312.1s (-23.3%); production exe
# 48.2MB -> 32.7MB (-32.1%). HONEST COST: codegen changes (NOT
# byte-identical to -O2), and the runtime is measurably slower on an
# interpreter/render workload (asteroids 150-frame pump, 3 interleaved runs
# each: median 26.05s -> 27.78s, +6.6%). Gates at adoption: CORE battery
# 4/4 + LAW spots 4/4 PASS on the -Os tree; deterministic t9 output
# byte-identical between -O2 and -Os builds. NOT the default: the
# production profile keeps -O2 (runtime execution is the product).
# Combine with FASTPROFILE=1 (-g1) for the measured stacked profile:
# 305.7s (-24.9%) / 15.3MB exe.
OPTSIZE ?= 0
ifeq ($(OPTSIZE),1)
CXXFLAGS := $(subst -O2 ,-Os ,$(CXXFLAGS))
endif

# M62 EXPERIMENTAL OPT-IN (#612 sec.4C): `make SPLITDWARF=1` compiles the
# same -O2 code with -gsplit-dwarf — debug sections move into .dwo files
# BESIDE the objects instead of embedding in every linked binary. A/B
# measurements in evidence/i790/m62/logs/splitdwarf_*. The per-TU -g0
# targets append -g0 AFTER this (last flag wins — those TUs emit no debug
# at all, unchanged). NOT the default: the default profile keeps full
# embedded debug; this is the measured candidate for battery-disk
# reduction (122 binaries each embedding the core debug closure today).
ifeq ($(SPLITDWARF),1)
# -gsplit-dwarf is a MODE, not a level: without -g it produces NO debug
# info at all (measured: empty .dwo files, zero .debug sections — the
# first attempt replaced -g instead of extending it). Keep the -g and ADD
# the mode.
CXXFLAGS := $(subst -g ,-g -gsplit-dwarf ,$(CXXFLAGS))
endif

# BP-05 (#754 Artifact #30, opt-in ccache layer): documentation + ccache-info
# target ONLY — no default target, flag, or path below changes unless the
# operator explicitly sets CXX/CCACHE_* on the make command line.
# Measured on the build host (clean FULL build, -j2, FASTPROFILE=1):
#   no-cache clean   347 s
#   ccache cold      373 s   (+7.5% — cache-write overhead on first fill)
#   ccache warm       18 s   (FULL rebuild from a warm cache = 19.3x speedup)
#   re-measurement   345 s / 366 s / 17.9 s (deltas reproduce; cache ~20 MiB)
# Honest scope: incremental single-TU edits gain NOTHING — the -MMD -MP
# dependency files already gate them. ccache pays only when WHOLE objects are
# recompiled with unchanged content: branch switches, clean builds, CI.
# Opt-in (make exports command-line variables to recipe environments, so
# ccache sees CCACHE_BASEDIR/CCACHE_NOHASHDIR; BASEDIR makes different
# worktrees of the same tree share one cache):
#   make -j2 FASTPROFILE=1 CXX='ccache g++' CCACHE_BASEDIR=$$(pwd) CCACHE_NOHASHDIR=1
# Cache sizing hint (once per host):  ccache -M 2G
.PHONY: ccache-info
ccache-info:
	@echo 'BP-05 opt-in ccache layer (#754 Artifact #30) — make ccache-info prints this:'
	@echo '  measured (clean full build, -j2, FASTPROFILE=1):'
	@echo '    no-cache clean 347s | ccache cold 373s (+7.5%) | ccache warm 18s (19.3x)'
	@echo '    re-measurement: 345s / 366s / 17.9s; cache ~20MiB'
	@echo '  honest scope: incremental single-TU edits gain NOTHING (-MMD -MP already'
	@echo '  gates them); ccache pays only when whole objects recompile unchanged'
	@echo '  content: branch switches, clean builds, CI.'
	@echo '  opt-in:  make -j2 FASTPROFILE=1 CXX='\''ccache g++'\'' CCACHE_BASEDIR=$$(pwd) CCACHE_NOHASHDIR=1'
	@echo '  sizing:  ccache -M 2G   (once per host)'
	@echo '  pure opt-in: nothing changes for any default target or invocation.'

# W23-P2 negative result (BUG-5, kept as a documented dead end): wave-7
# inline-budget params were probed at 7-13 % per-TU savings on the heavy
# TUs, but full-build A/B falsified them — with the rules active the CPU
# total and the BINARY were byte-identical (2bcdcfb8 == 2bcdcfb8). The
# probe deltas were OS page-cache order bias (baseline always ran first,
# params second). Do NOT re-adopt without alternating-order repetitions.

# ===== ISSUE-612 WAVE-2: fast developer feedback (P0) =====
# DEV=1 swaps the optimization profile of EVERY translation unit to
# -O0 -g0 (parse/sema iteration speed). Without DEV the production
# profile (-O2 -g) is byte-identical to the pre-WAVE-2 build.
# Measured on this host (evidence/issue612_audit/tu_cost_*.json):
#   dex/dalvik_engine.cpp     -O2: 216.2s (peak ~2.9GB) | -O0: 35.8s
#   runtime/execution_engine  -O2: ~100s+               | -O0: 10.7s
#   framework/android_shadows -O2: ~90s+                 | -O0:  5.9s
# PCH probe (-include prebuilt pch of json.hpp + engine header): 36.4s —
# NO benefit (frontend cost is the TU's own 94K lines) → rejected.
# DEV=1 is for the L0/L1 component loop; L3/L4 (real-APK / regression)
# always rebuild with the production profile.
ifeq ($(DEV),1)
CXXFLAGS := $(filter-out -O2 -g,$(CXXFLAGS)) -O0 -g0
# DEV artifacts live in build_dev/ — the BUILDDIR override below is applied
# AFTER the base `BUILDDIR = build` assignment (assignment order matters).
endif
# EXP-097 §5/§6: image codec libraries.
# libwebp — Google reference WebP decoder (used by AOSP Skia / BitmapFactory)
# libjpeg — IJG reference JPEG decoder (Android uses libjpeg-turbo, drop-in API)
# rlottie  — Samsung reference Lottie renderer (Telegram uses it directly)
LIBS = -lz -ljpeg -lstdc++ -lm -lpthread -lsqlite3 -lssl -lcrypto -lmpg123 -lsndfile  # S100 NET-001: TLS through OpenSSL (BoringSSL lineage)  # M3 F-ROOM-CHAIN: real SQLite backend
# W15 (#627 D-04/H-02): std::filesystem lives in libstdc++fs on GCC < 9
# (Debian 10 / g++-8). Version-conditional — newest libstdc++ may not
# ship the archive, so never add it unconditionally.
# M61 (#612 section 7): ONE shell expansion fetches BOTH compiler
# identities (was: g++ started twice — the GCC_MAJOR -dumpversion query
# here plus the CXX_VERSION -dumpfullversion query further down — and a
# `test` shell for the <9 comparison). GCC_MAJOR is now Make-string
# derived from the full version: `$(word 1,$(subst ., ,14.2.0))` = 14;
# the filter-based comparison keeps the exact old semantics (empty/
# unparseable version -> no -lstdc++fs, exactly like the failed `test`).
TOOLCHAIN_VERSIONS := $(shell _v1=$$($(CXX) -dumpfullversion 2>/dev/null || $(CXX) -dumpversion 2>/dev/null); _v2=$$(gcc -dumpfullversion 2>/dev/null || gcc -dumpversion 2>/dev/null); printf '%s %s' "$$_v1" "$$_v2")
CXX_VERSION := $(word 1,$(TOOLCHAIN_VERSIONS))
CC_VERSION := $(word 2,$(TOOLCHAIN_VERSIONS))
GCC_MAJOR := $(word 1,$(subst ., ,$(CXX_VERSION)))
ifneq ($(filter 1 2 3 4 5 6 7 8,$(GCC_MAJOR)),)
LIBS += -lstdc++fs
endif
ifeq ($(MINIANDROID_HAVE_WEBP),1)
LIBS += -lwebp -lwebpdemux
endif
ifeq ($(MINIANDROID_HAVE_LOTTIE),1)
LIBS += $(RLOTTIE_DIR)/build/src/librlottie.a
endif
# UNIFIED_007: font pipeline + PNG drawable decode
FONTS_LIBS = -lfreetype -lharfbuzz -lfribidi -lpng

# Directories
SRCDIR = src
BUILDDIR = build
TESTDIR = tests
# ISSUE-612 WAVE-2: DEV=1 builds use a SEPARATE object tree (build_dev/) so a
# -O0 dev build never silently replaces production -O2 objects of unchanged
# sources — make tracks timestamps, not flags; a mixed-profile build/ tree
# would ship -O0 objects into the production binary. (Placed BELOW the base
# assignment so the override wins.)
ifeq ($(DEV),1)
BUILDDIR := build_dev
endif

# AUD-47 (#627 E-05 verification profile, opt-in): `make UBSAN=1 <target>`
# rebuilds with -fsanitize=undefined -fno-sanitize-recover=all so ANY
# undefined behavior — incl. the const/high16 signed-shift family W22-A
# fixed at both execution paths — aborts with a nonzero exit instead of
# silently recovering. -O1 keeps the sanitizer's flow sensitivity while
# cutting compile cost vs -O2. Artifacts live in build_ubsan/ (same
# override pattern as DEV=1: a sanitizer tree never mixes objects into the
# production build tree).
ifeq ($(UBSAN),1)
CXXFLAGS := $(filter-out -O2 -g,$(CXXFLAGS)) -O1 -g1 -fsanitize=undefined -fno-sanitize-recover=all
BUILDDIR := build_ubsan
endif

# GP583-BUILD-002: ONE shared source manifest consumed by BOTH build
# graphs. The old duplicated list drifted (CMake carried 12 TUs while the
# Makefile linked 74) so two build commands produced materially different
# runtime capability. core_sources.manifest is the single source of truth:
# the Makefile and miniandroid/CMakeLists.txt both read it, and
# `make check-source-parity` asserts the Makefile expansion equals the
# manifest (run in the test battery).
# W15 (#627 D-01/H-02): \# is the documented GNU make literal-hash
# escape — an unescaped # inside $(shell ) is parsed as a comment
# start by GNU Make < 4.3 (Ubuntu 20.04 ships 4.2.1) and breaks the
# manifest load. Verified identical behavior on 4.4.
CORE_SOURCES := $(shell grep -v '^\#' core_sources.manifest)

# ISSUE-612 WAVE-4: the 94K-line dalvik_engine.cpp monolith is split into 5
# verbatim-range TUs (core/invoke/opcodes/bridge/tail — cuts at verified
# brace-depth-2 boundaries; see scripts/w4_split.py + checkpoint comments).
# DALVIK_SPLIT=1 (default) builds the split TUs; DALVIK_SPLIT=0 restores the
# original monolithic fallback (file kept in the repo, one-command switch).
#
# *** #770 GOVERNANCE DECISION (2026-12-12, freeze-and-document):          ***
# *** DALVIK_SPLIT=0 is KNOWN-BROKEN. The monolith does NOT compile: 1011  ***
# *** pre-existing errors since >=S22 (first error: DalvikType::FLOAT at   ***
# *** dalvik_engine.cpp:34953; evidence: #770 comment 7632069323 + the      ***
# *** preserved build_logs/s22_mono_build.log — identical signature on      ***
# *** canonical main). It is NOT a buildable fallback: no gate, CI or        ***
# *** release path consumes the monolith build, and compile parity is NOT   ***
# *** guaranteed. The split/monolith SYNC law is reclassified as SOURCE     ***
# *** MIRROR ONLY: lanes keep mirroring their laws into the dormant         ***
# *** monolith at source level (anchor-asserted, unchanged), but nobody may ***
# *** cite the monolith build as a gate, a fallback or a recovery path.    ***
#
# A split-mode stamp forces the affected objects to rebuild on a flip (make
# tracks timestamps, not manifest/flag changes).
DALVIK_SPLIT ?= 1
# WAVE-5: opcode range decomposed 3-way (interpreter / field ops / invoke+framework)
DALVIK_SPLIT_PARTS = dex/dalvik_engine_core.cpp dex/dalvik_engine_invoke.cpp \
	dex/dalvik_interpreter.cpp dex/dalvik_opcodes.cpp \
	dex/dalvik_opcodes_invoke.cpp dex/dalvik_bridge.cpp dex/dalvik_engine_tail.cpp \
	dex/dalvik_bridge_domain_jdk.cpp \
	dex/dalvik_bridge_domain_android_core.cpp \
	dex/dalvik_bridge_domain_ui_graphics.cpp \
	dex/dalvik_bridge_domain_app_runtime.cpp \
	dex/dalvik_bridge_domain_app_runtime_p1.cpp \
	dex/dalvik_bridge_domain_app_runtime_p2.cpp \
	dex/dalvik_bridge_domain_app_runtime_p3.cpp \
	dex/dalvik_bridge_domain_app_runtime_p4.cpp \
	dex/dalvik_bridge_domain_io_lang.cpp
ifeq ($(DALVIK_SPLIT),0)
CORE_SOURCES := $(filter-out $(addprefix $(SRCDIR)/,$(DALVIK_SPLIT_PARTS)),$(CORE_SOURCES))
CORE_SOURCES += $(SRCDIR)/dex/dalvik_engine.cpp
endif
DALVIK_SPLIT_STAMP = $(BUILDDIR)/dalvik_split_$(DALVIK_SPLIT).stamp
$(DALVIK_SPLIT_STAMP):
	@mkdir -p $(BUILDDIR)
	@rm -f $(BUILDDIR)/dalvik_split_*.stamp
	@touch $@
# Per-lane views of the manifest are kept for documentation purposes only;
# the canonical list is the manifest. (The old hand-maintained duplicates
# were removed — they were the drift surface BUILD-002 documents.)
QUICKJS_DIR = third_party/quickjs
QUICKJS_SOURCES = $(QUICKJS_DIR)/quickjs.c $(QUICKJS_DIR)/libregexp.c $(QUICKJS_DIR)/libunicode.c $(QUICKJS_DIR)/cutils.c $(QUICKJS_DIR)/libbf.c
QUICKJS_OBJECTS = $(patsubst $(QUICKJS_DIR)/%.c,$(BUILDDIR)/quickjs/%.o,$(QUICKJS_SOURCES))
# M61 (#612 section 4.1): -MMD -MP emits per-object C depfiles so a
# QuickJS header-only change rebuilds exactly its genuine consumers
# (previously the QJS stamp tracked compiler+flags but NOT header
# contents — a quickjs.h edit left the five objects stale). The flag
# is part of QUICKJS_CFLAGS, hence part of the QJS config hash: the
# objects rebuild once per tree under the new stamp, then track.
QUICKJS_CFLAGS = -O2 -std=gnu11 -D_GNU_SOURCE -DCONFIG_VERSION=\"2024-01-13\" -DCONFIG_BIGNUM -w -MMD -MP -I$(QUICKJS_DIR)

CORE_OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(BUILDDIR)/%.o,$(CORE_SOURCES))

# ISSUE-612 WAVE-3 PILOT: DALVIK_MODULAR=1 moves the DalvikValue serialization
# family (to_string/to_json — the smallest independent family, zero file-local
# state) out of the 94K-line monolith into dex/dalvik_value_glue.cpp.
#   make DALVIK_MODULAR=1      → modular definitions (engine copies compiled out)
#   make                       → original monolithic build (fallback, unchanged)
# The glue TU is in core_sources.manifest (shared with CMakeLists.txt) and
# compiles EMPTY in monolithic mode (#ifdef pair in both files) so exactly one
# definition exists in every mode — no ODR duplication, one-command switch.
# The mode stamp below forces dalvik_engine.o/dalvik_value_glue.o to rebuild
# when the mode flips (make tracks timestamps, not flag changes).
DALVIK_MODULAR ?= 0
ifeq ($(DALVIK_MODULAR),1)
CXXFLAGS += -DMINIANDROID_DALVIK_MODULAR
endif
DALVIK_MODE_STAMP = $(BUILDDIR)/dalvik_mode_$(DALVIK_MODULAR).stamp
$(DALVIK_MODE_STAMP):
	@mkdir -p $(BUILDDIR)
	@rm -f $(BUILDDIR)/dalvik_mode_*.stamp
	@touch $@
$(BUILDDIR)/dex/dalvik_engine.o $(BUILDDIR)/dex/dalvik_value_glue.o \
$(BUILDDIR)/dex/dalvik_engine_core.o $(BUILDDIR)/dex/dalvik_engine_invoke.o \
$(BUILDDIR)/dex/dalvik_interpreter.o $(BUILDDIR)/dex/dalvik_opcodes.o \
$(BUILDDIR)/dex/dalvik_opcodes_invoke.o $(BUILDDIR)/dex/dalvik_bridge.o \
$(BUILDDIR)/dex/dalvik_engine_tail.o: $(DALVIK_MODE_STAMP) $(DALVIK_SPLIT_STAMP)
# S-2 native execution thunk (System V x86_64 dynamic call)
THUNK_OBJECT = $(BUILDDIR)/jni/native_thunk.o

# Main executable
MAIN_SOURCE = $(SRCDIR)/main.cpp

# W24 EXP-A: measured per-TU optimization tiering (opt-in: FASTPROFILE=1
# W24TIERS=1). Probes (ABBA x2, w24_probeA_o1.sh / w24_probeB_o1small.sh):
# the five bridge domains compile -37..-44 % faster at -O1; the cold
# small-TU tail -18..-23 %. Adopted ONLY for cold-path TUs: the interpreter
# keeps its wave-7 contract, the renderer/audio/touch hot paths stay -O2,
# and every adopted tier is verified by the 49-test battery + 5-APK
# screenshot gate before shipping. -O1 is appended LAST, so it overrides -O2.
# The dev-so path compiles the split parts as PIC under build_dev_so/objects/
# (flat layout, not $(BUILDDIR)) — the gate must exercise the SAME candidate
# codegen, so the tier-1 domains get their PIC aliases here too. LITERAL path:
# DEV_SO_DIR is defined further down (line ~702), AFTER this block, so a
# $(DEV_SO_DIR) reference here would expand empty at parse time. The
# interpreter/bridge/opcodes PIC parts are deliberately absent (wave-10
# contracts untouched).
ifeq ($(FASTPROFILE)$(W24TIERS),11)
W24_TIER1_PIC := \
  build_dev_so/objects/dalvik_bridge_domain_jdk.o \
  build_dev_so/objects/dalvik_bridge_domain_android_core.o \
  build_dev_so/objects/dalvik_bridge_domain_ui_graphics.o \
  build_dev_so/objects/dalvik_bridge_domain_app_runtime.o \
  build_dev_so/objects/dalvik_bridge_domain_io_lang.o
W24_TIER1_COLD := \
  $(BUILDDIR)/dex/dalvik_bridge_domain_jdk.o \
  $(BUILDDIR)/dex/dalvik_bridge_domain_android_core.o \
  $(BUILDDIR)/dex/dalvik_bridge_domain_ui_graphics.o \
  $(BUILDDIR)/dex/dalvik_bridge_domain_app_runtime.o \
  $(BUILDDIR)/dex/dalvik_bridge_domain_io_lang.o \
  $(BUILDDIR)/runtime/application_runtime.o \
  $(BUILDDIR)/webview/webview_engine.o
W24_TIER2_COLD := \
  $(BUILDDIR)/diagnostics/trace_engine.o \
  $(BUILDDIR)/resources/resource_parser.o \
  $(BUILDDIR)/dex/trace_exporter.o \
  $(BUILDDIR)/jni/dlopen_exec.o \
  $(BUILDDIR)/diagnostics/install_inspection.o \
  $(BUILDDIR)/storage/sqlite_shadow.o \
  $(BUILDDIR)/dex/dex_interpreter_batch.o \
  $(BUILDDIR)/framework/gl_surface_shadow.o \
  $(BUILDDIR)/framework/bitmap_shadow.o \
  $(BUILDDIR)/framework/vector_raster.o \
  $(BUILDDIR)/resources/resource_runtime.o \
  $(BUILDDIR)/framework/task_stack_builder_shadow.o \
  $(BUILDDIR)/webview/html_dom.o \
  $(BUILDDIR)/resources/arsc_parser.o \
  $(BUILDDIR)/framework/shadow_registry.o \
  $(BUILDDIR)/jni/native_dep.o \
  $(BUILDDIR)/framework/dialog_shadow.o \
  $(BUILDDIR)/runtime/route_law.o \
  $(BUILDDIR)/apk/manifest_reader.o \
  $(BUILDDIR)/api/shared_prefs.o \
  $(BUILDDIR)/diagnostics/trace_overlay.o \
  $(BUILDDIR)/dex/dex_parser.o \
  $(BUILDDIR)/storage/file_sandbox.o \
  $(BUILDDIR)/apk/apk_parser.o \
  $(BUILDDIR)/framework/pending_intent_shadow.o \
  $(BUILDDIR)/storage/data_root.o \
  $(BUILDDIR)/framework/lifecycle_controller.o \
  $(BUILDDIR)/resources/s132_svg_reader.o \
  $(BUILDDIR)/dex/class_resolver.o \
  $(BUILDDIR)/api/http_client.o \
  $(BUILDDIR)/api/application_context.o \
  $(BUILDDIR)/framework/surface_view_shadow.o \
  $(BUILDDIR)/framework/locks_shadow.o \
  $(BUILDDIR)/framework/atomic_shadow.o \
  $(BUILDDIR)/resources/axml_parser.o \
  $(BUILDDIR)/framework/executor_shadow.o \
  $(BUILDDIR)/framework/kotlin_shadow.o \
  $(BUILDDIR)/framework/locale_insets_shadow.o \
  $(BUILDDIR)/framework/clipboard_shadow.o \
  $(BUILDDIR)/resources/font_family.o \
  $(BUILDDIR)/jni/ma_native_bridge.o \
  $(BUILDDIR)/resources/res_config.o \
  $(BUILDDIR)/framework/key_event_shadow.o \
  $(BUILDDIR)/resources/string_pool.o \
  $(BUILDDIR)/dex/mutf8.o \
  $(BUILDDIR)/resources/res_id.o \
  $(BUILDDIR)/diagnostics/crash_forensics.o \
  $(BUILDDIR)/resources/plurals.o
$(W24_TIER1_COLD) $(W24_TIER2_COLD) $(W24_TIER1_PIC): CXXFLAGS += -O1
# Explicit PIC recipes for the tier-1 domains: the generic dev pattern rule
# hardcodes -O0 AFTER $(CXXFLAGS), which would override the tier -O1. The
# explicit rule keeps the candidate codegen authoritative on the dev-so path
# (gate parity). Only active with W24TIERS=1; without it the wave-10 -O0
# default applies unchanged.
$(W24_TIER1_PIC): build_dev_so/objects/%.o: $(SRCDIR)/dex/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -O2,$(CXXFLAGS)) -O1 -g0 -fPIC $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<
endif
MAIN_OBJECT = $(BUILDDIR)/main.o
EXECUTABLE = $(BUILDDIR)/miniandroid

# ISSUE-607 item 8 (W22): ONE generated version/commit header (VERSION + git
# HEAD). Generated into the build dir (never the source tree); both build
# systems consume it so README/runtime/release identity cannot drift.
VERSION_FILE = VERSION
GENERATED_DIR = $(BUILDDIR)/generated
VERSION_HEADER = $(GENERATED_DIR)/miniandroid_version.h
INCLUDES += -I$(GENERATED_DIR)

# Test executable
TEST_SOURCE = $(TESTDIR)/simple_test.cpp
TEST_OBJECT = $(BUILDDIR)/test.o
TEST_EXECUTABLE = $(BUILDDIR)/miniandroid_test

# nlohmann/json (header-only, download if needed)
JSON_DIR = third_party/nlohmann_json
JSON_INCLUDE = -I$(JSON_DIR)/include

# ===== S14 G3: build-configuration fingerprint stamps (#612, #754) =====
# DEFECT (S13 matrix scenario 10, PENDING): make tracks mtimes, not command
# lines - editing CXXFLAGS left stale -O2 objects in the tree (silent
# mixed-profile binaries) unless `make clean` was forced. An environment
# override is equally ineffective (plain `=` assignments in this file win).
# LAW: an object is valid iff (a) its source/header closure is unchanged
# (the .d graph) AND (b) the compile configuration that produced it is
# unchanged. Mechanism (the DALVIK_MODE_STAMP pattern): the effective
# config - compiler identity+version, expanded flags, include contract -
# is hashed into a stamp FILENAME; a config change materializes a NEW
# stamp (newest mtime) which invalidates exactly the objects compiled
# under that config family, nothing else. C, C++, quickjs and link
# configurations are fingerprinted SEPARATELY. Stamps are content-bearing
# (cat one to see what built the tree) and written atomically (tmp+mv).
# Per-rule literal suffixes (CONT-37 -g0, WAVE-7 params, tier -O1) are
# frozen contracts layered on the variable config; they cannot change
# through variables, so the base-config fingerprint covers them.
# M61 (#612 section 7): the FIVE configuration hashes in ONE shell
# expansion (was: five separate printf|sha256sum|cut pipelines = 15 process
# launches per Make process, on every invocation including no-ops). The
# hash INPUT BYTES are identical to the previous separate pipelines — the
# inner arguments are double-quoted exactly as before, so the escaped
# quotes in QUICKJS_CFLAGS collapse the same way — and the C++, C, QuickJS,
# link and anchor identities remain SEPARATE hashes (stamp filenames are
# byte-identical on this tree; verified no object rebuilds from this
# change). Version identities come from the single TOOLCHAIN_VERSIONS
# expansion near the top of the file.
CONF_HASHES := $(shell _h() { printf '%s' "$$1" | sha256sum | cut -c1-16; }; printf '%s %s %s %s %s' \
	"$$(_h "cxx=$(CXX)|v=$(CXX_VERSION)|flags=$(CXXFLAGS)|inc=$(INCLUDES)|$(JSON_INCLUDE)")" \
	"$$(_h "cc=gcc|v=$(CC_VERSION)|flags=-O2 -fPIC -MMD -MP")" \
	"$$(_h "cc=gcc|v=$(CC_VERSION)|flags=$(QUICKJS_CFLAGS)")" \
	"$$(_h "ld=$(CXX)|v=$(CXX_VERSION)|$(CXXFLAGS)|-rdynamic|libs=$(LIBS) $(FONTS_LIBS)")" \
	"$$(_h "cc=gcc|v=$(CC_VERSION)|flags=-shared -fPIC -O2")")
CXX_CONF_HASH := $(word 1,$(CONF_HASHES))
CC_CONF_HASH := $(word 2,$(CONF_HASHES))
QJS_CONF_HASH := $(word 3,$(CONF_HASHES))
LINK_CONF_HASH := $(word 4,$(CONF_HASHES))
# M61 (#612 section 2): the anchor toolchain identity - gcc version + the
# fixed anchor flags - is part of the anchor outputs' validity contract,
# exactly like the C/C++/QuickJS/link stamps above.
ANCHOR_CONF_HASH := $(word 5,$(CONF_HASHES))
CONF_DIR = $(BUILDDIR)/.config
CXX_CONF_STAMP = $(CONF_DIR)/cxx_$(CXX_CONF_HASH).stamp
CC_CONF_STAMP = $(CONF_DIR)/c_$(CC_CONF_HASH).stamp
QJS_CONF_STAMP = $(CONF_DIR)/qjs_$(QJS_CONF_HASH).stamp
LINK_CONF_STAMP = $(CONF_DIR)/link_$(LINK_CONF_HASH).stamp
ANCHOR_CC_STAMP = $(CONF_DIR)/anchor_$(ANCHOR_CONF_HASH).stamp

$(CXX_CONF_STAMP):
	@mkdir -p $(CONF_DIR)
	@rm -f $(CONF_DIR)/cxx_*.stamp
	@printf 'cxx=%s\nversion=%s\nflags=%s\nincludes=%s %s\n' '$(CXX)' '$(CXX_VERSION)' '$(CXXFLAGS)' '$(INCLUDES)' '$(JSON_INCLUDE)' > $@.tmp.$$PPID
	@mv $@.tmp.$$PPID $@
$(CC_CONF_STAMP):
	@mkdir -p $(CONF_DIR)
	@rm -f $(CONF_DIR)/c_*.stamp
	@printf 'cc=gcc\nversion=%s\nflags=-O2 -fPIC\n' '$(CC_VERSION)' > $@.tmp.$$PPID
	@mv $@.tmp.$$PPID $@
$(QJS_CONF_STAMP):
	@mkdir -p $(CONF_DIR)
	@rm -f $(CONF_DIR)/qjs_*.stamp
	@printf 'cc=gcc\nversion=%s\nflags=%s\n' '$(CC_VERSION)' '$(QUICKJS_CFLAGS)' > $@.tmp.$$PPID
	@mv $@.tmp.$$PPID $@
$(LINK_CONF_STAMP):
	@mkdir -p $(CONF_DIR)
	@rm -f $(CONF_DIR)/link_*.stamp
	@printf 'ld=%s\nversion=%s\nflags=%s\nlibs=%s %s\n' '$(CXX)' '$(CXX_VERSION)' '$(CXXFLAGS)' '$(LIBS)' '$(FONTS_LIBS)' > $@.tmp.$$PPID
	@mv $@.tmp.$$PPID $@
# M61: the anchor stamp writes through a UNIQUE tmp name - parallel
# `make -j` may create several config stamps at once and a fixed `$@.tmp`
# is a write race between them. M62 closed the latent race this comment
# recorded: ALL config stamps now write through $@.tmp.$$PPID.
$(ANCHOR_CC_STAMP):
	@mkdir -p $(CONF_DIR)
	@rm -f $(CONF_DIR)/anchor_*.stamp
	@printf 'cc=gcc\nversion=%s\nflags=-shared -fPIC -O2\n' '$(CC_VERSION)' > $@.tmp.$$PPID
	@mv $@.tmp.$$PPID $@

# Wire every command that embeds a config to that config's stamp. Core,
# main and test objects carry the C++ stamp; the two C shims and quickjs
# carry the C stamp; the executable carries the link stamp (a LIBS-only
# change relinks WITHOUT recompiling). Test executables ALSO carry the
# link stamp (audit #26): a LIBS/FONTS_LIBS-only change touches no object,
# so without it the main executable re-linked but every test binary was
# silently kept stale (their one-command compile+link never re-ran).
$(CORE_OBJECTS): $(CXX_CONF_STAMP)
$(MAIN_OBJECT): $(CXX_CONF_STAMP)
$(TEST_OBJECT): $(CXX_CONF_STAMP)
$(BUILDDIR)/jni/bionic_compat.o $(BUILDDIR)/jni/pthread_shadow.o: $(CC_CONF_STAMP)
$(QUICKJS_OBJECTS): $(QJS_CONF_STAMP)
$(EXECUTABLE): $(LINK_CONF_STAMP)
# (S16 G3: NORMAL prerequisite — a LIBS-only change materializes a NEW stamp
# with the newest mtime, which re-links the executable without recompiling.
# The recipe names its inputs explicitly (never $^) so the stamp file can
# never leak into the linker command line.)

# F-NEW-387 anchor set (CONT-113): the Android-soname ELF anchors
# (libm.so/liblog.so/libc.so/libdl.so/libstdc++.so under build/anchor_libs)
# are a REQUIRED build artifact of the native loader, not an optional
# extra — a fresh container that rebuilds only the binary loses them and
# every libGDX-family APK dies with "dlopen failed: ... invalid ELF
# header" (the host libm.so is a GNU ld script, not an ELF). `all` builds
# them so the anchor set can never go stale/missing again.
# M61 (#612 section 2 - anchor output-aware dependency tracking): `anchors`
# used to be PHONY with no file prerequisites, so ALL ELEVEN GCC
# shared-library links ran on EVERY `make all`, including a no-change
# build. Each anchor is now a FILE target produced by its own rule: it
# relinks only when (a) its own C sources, (b) the generator script, or
# (c) the anchor toolchain stamp (compiler identity + effective flags)
# change. A warm no-op `make all` runs ZERO anchor GCC commands. Missing
# individual outputs and interrupted partial sets regenerate per-file.
#
# Output location: $(BUILDDIR)/anchor_libs - the loader's OWN resolution
# (native_dep.cpp anchor_dir(): $MINIANDROID_ANCHOR_DIR, else
# <binary_dir>/anchor_libs, i.e. anchors live BESIDE the runtime binary).
# The old script hardcoded build/anchor_libs for every profile, so a DEV=1
# build overwrote the production anchor set while the DEV binary itself
# looked in build_dev/anchor_libs (which nothing ever populated).
# Production output is byte-identical to before (build/anchor_libs); DEV
# trees are now self-contained and can never clobber production anchors.
.PHONY: all clean test test-core test-hostile test-law test-all run-battery battery-seq check-source-parity run help version megabatch run-megabatch anchors anchor-facts laws130

# Explicit default goal: rule order must not silently demote `all`.
.DEFAULT_GOAL := all

ANCHOR_LIBS = $(BUILDDIR)/anchor_libs
ANCHOR_DIR = $(BUILDDIR)/anchor_libs
ANCHOR_SCRIPT = ../scripts/cont83_build_anchors.sh
ANCHOR_LOG_SRC = ../scripts/cont83_log_shim.c
ANCHOR_EMPTY_SRC = ../scripts/cont83_anchor_empty.c
ANCHOR_LIBC_SRCS = src/jni/bionic_compat.c src/jni/pthread_shadow.c
ANCHOR_SLES_SRC = ../scripts/cont83_sles_anchor.c
ANCHOR_JNIG_SRC = ../scripts/cont83_jnig_anchor.c
ANCHOR_EGL_SRC = ../scripts/cont83_egl_anchor.c
ANCHOR_GLESV2_SRC = ../scripts/cont83_glesv2_anchor.c
ANCHOR_ANDROID_SRC = ../scripts/cont83_android_anchor.c
# The Make-side manifest of every generated anchor (F-NEW-387 contract):
# `make anchors` fails if any output is missing, so a partial/interrupted
# set is always detected and regenerated.
ANCHOR_OUTPUTS = $(addprefix $(ANCHOR_DIR)/,liblog.so libm.so libdl.so \
		libstdc++.so libc.so libOpenSLES.so libjnigraphics.so libEGL.so \
		libGLESv2.so libandroid.so libz.so)

anchors: $(ANCHOR_OUTPUTS)

# Evidence walk (explicit): the old script printed soname+sha16 for all
# outputs on EVERY build; the per-anchor rules now assert their own SONAME
# on rebuild, so the full listing is an opt-in evidence target.
anchor-facts:
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --print-facts

all: $(EXECUTABLE) anchors

# Per-anchor file rules. Prerequisites: the anchor's own C sources, the
# generator script (a script change invalidates every output it can
# build), and the anchor toolchain stamp. The script builds EXACTLY the
# named output (--only) through its own mktemp workspace, so parallel
# `make -j` anchor recipes never share temp files.
$(ANCHOR_DIR)/liblog.so: $(ANCHOR_LOG_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only liblog.so
$(ANCHOR_DIR)/libm.so: $(ANCHOR_EMPTY_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libm.so
$(ANCHOR_DIR)/libdl.so: $(ANCHOR_EMPTY_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libdl.so
$(ANCHOR_DIR)/libstdc++.so: $(ANCHOR_EMPTY_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libstdc++.so
# libc.so carries the copied bionic C shims - a change to either shim
# invalidates exactly this output.
$(ANCHOR_DIR)/libc.so: $(ANCHOR_LIBC_SRCS) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libc.so
$(ANCHOR_DIR)/libOpenSLES.so: $(ANCHOR_SLES_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libOpenSLES.so
$(ANCHOR_DIR)/libjnigraphics.so: $(ANCHOR_JNIG_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libjnigraphics.so
$(ANCHOR_DIR)/libEGL.so: $(ANCHOR_EGL_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libEGL.so
$(ANCHOR_DIR)/libGLESv2.so: $(ANCHOR_GLESV2_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libGLESv2.so
$(ANCHOR_DIR)/libandroid.so: $(ANCHOR_ANDROID_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libandroid.so
$(ANCHOR_DIR)/libz.so: $(ANCHOR_EMPTY_SRC) $(ANCHOR_SCRIPT) $(ANCHOR_CC_STAMP)
	@mkdir -p $(ANCHOR_DIR)
	@bash $(ANCHOR_SCRIPT) --out $(ANCHOR_DIR) --only libz.so

$(EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(MAIN_OBJECT) $(BUILDDIR)/jni/bionic_compat.o $(BUILDDIR)/jni/pthread_shadow.o
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -rdynamic -o $@ $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(MAIN_OBJECT) $(BUILDDIR)/jni/bionic_compat.o $(BUILDDIR)/jni/pthread_shadow.o $(LIBS) $(FONTS_LIBS)
	@echo "Build complete: $(EXECUTABLE)"

$(THUNK_OBJECT): $(SRCDIR)/jni/native_thunk.S
	@mkdir -p $(dir $@)
	gcc -c -o $@ $<

# M65 F-65-1 (#612): per-TU debug contracts must survive a command-line
# CXXFLAGS override. GNU make gives command-line variables precedence over
# ALL makefile assignments - INCLUDING target-specific `CXXFLAGS +=` appends -
# so the previous `$(eval $(BUILDDIR)/$(tu).o: CXXFLAGS += -g0)` binding was
# silently NULLIFIED by any `make CXXFLAGS=...` invocation (measured: a
# command-line CXXFLAGS identical to the production string still dropped
# -g0 from all 14 M62_G0_TUs - objects grew, the exe grew 48.2MB -> 81.7MB,
# and the config-stamp fingerprint could not see it: the stamp hashes the
# global $(CXXFLAGS), which was byte-identical). The fix moves the per-TU
# -g0 into the RECIPE of the generic pattern rule, expanded at recipe time
# from the pattern stem $* - immune to command-line CXXFLAGS/BUILDDIR and
# binding-independent. Same last-flag-wins contract as the older literal
# per-TU rules below (which were always immune).
M62_G0_STEMS = $(strip $(M62_G0_TUS))

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(if $(filter $*,$(M62_G0_STEMS)),-g0 )$(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# ISSUE-607 item 8 (W22): generate the authoritative version/commit header
# before compiling anything that consumes it. Forced (FORCE prerequisite) so a
# moved HEAD regenerates it; the script rewrites only on change (incremental).
# M61 (#612 section 9): the forced check keeps its exact contract but the
# common nothing-changed path is now ONE shell test (git rev-parse + two
# sha256sum + cat, ~8ms) against the .id record of the last generation;
# the Python generator (measured 0.030s per invocation: interpreter
# startup + git + write-if-changed) runs only when the VERSION content,
# the git HEAD, the generator script, or the header itself actually
# changed. The .id line records "<version> <head> <script_sha16>
# <header_sha16>" — a hand-edited header fails the sha comparison and is
# regenerated (the old write-if-changed self-healing, preserved); a HEAD
# change always re-runs the generator, so a stale commit identity can
# never ship.
.PHONY: version-header
version-header: $(VERSION_HEADER)
$(VERSION_HEADER): $(VERSION_FILE) scripts/generate_version_header.py FORCE
	@mkdir -p $(GENERATED_DIR)
	@_id="$$(cat $(VERSION_FILE) 2>/dev/null) $$(git rev-parse HEAD 2>/dev/null || echo unknown) $$(sha256sum scripts/generate_version_header.py 2>/dev/null | cut -c1-16) $$(sha256sum $@ 2>/dev/null | cut -c1-16)"; 	if [ -f "$@.id" ] && [ "$$(cat $@.id)" = "$$_id" ]; then exit 0; fi; 	python3 scripts/generate_version_header.py --version-file $(VERSION_FILE) --out $@ && 	printf '%s\n' "$$_id" > "$@.id"
FORCE:
$(MAIN_OBJECT): $(VERSION_HEADER)

# CONT-37 (F-NEW-298): dalvik_engine.cpp has grown past the -g debug-info
# cc1plus peak on the 4 GB build host (repeated OOM kills at -O2 -g; the
# -O2 -g0 compile of the same TU fits). Same optimization level (-O2),
# only the debug sections are dropped for THIS translation unit — the
# generated code is unchanged vs -O2. Recorded in evidence/cont37.
$(BUILDDIR)/dex/dalvik_engine.o: $(SRCDIR)/dex/dalvik_engine.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# ISSUE-612 WAVE-4/WAVE-5 + P0 SPLIT: the split part TUs inherit the same
# CONT-37 contract (-O2 unchanged, debug sections dropped for these heavy
# TUs only). P0 SPLIT adds the five bridge domain TUs to the same contract.
$(BUILDDIR)/dex/%.o: $(SRCDIR)/dex/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# P0 SPLIT: the old dalvik_bridge.o rule needed -Og (2,124 MB peak / 38.9 s)
# because bridge_to_api was ONE 55K-line TU that OOMed at -O2 (~3,030 MB).
# The split decomposes it into five domain TUs (8-15K lines each) which
# compile at the standard -O2 -g0 part contract; the coordinator (748
# lines) compiles trivially. The -Og override is gone — the -O2 -g0 rule
# above now covers dalvik_bridge.o too.

# WAVE-7 (ISSUE-612): dalvik_interpreter.cpp's fetch_decode_execute is ONE
# 5,436-line function; -O2 GIMPLE growth on it costs 35.9 s / 1,118 MB
# (w6 profile). Inline-budget params measured 21.3 s / 1,070 MB with -O2
# retained (w6 flag experiment). Adopted only after runtime proof: 3-APK
# screenshot hashes + batteries (wave-7 evidence/wave7).
$(BUILDDIR)/dex/dalvik_interpreter.o: $(SRCDIR)/dex/dalvik_interpreter.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) --param inline-unit-growth=15 --param large-function-growth=120 -c -o $@ $<

# CONT-39 (F-NEW-301): android_shadows.cpp hit the SAME cc1plus -g peak
# (OOM kill at ~936 MB RSS during this wave's build — dmesg recorded).
# Same precedent, same contract: -O2 unchanged, debug sections dropped
# for THIS translation unit only.
$(BUILDDIR)/framework/android_shadows.o: $(SRCDIR)/framework/android_shadows.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<


# M61 (#612 sec.11/12): the four MEASURED heavy generic-rule TUs join the
# CONT-37 -g0 contract (same optimization level, debug sections dropped for
# THESE TUs only; .text byte-equality proven per TU — see
# evidence/i790/m61). Their objects carried 20.4/14.4/9.9/9.0 MB of debug
# sections (99:1..139:1 debug:text) into every static link — the
# production executable was 112.2 MB of which 98.5 MB was debug info.
$(BUILDDIR)/runtime/execution_engine.o: $(SRCDIR)/runtime/execution_engine.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<
$(BUILDDIR)/runtime/application_runtime.o: $(SRCDIR)/runtime/application_runtime.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<
$(BUILDDIR)/webview/webview_engine.o: $(SRCDIR)/webview/webview_engine.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# M62 (#612 sec.4): the FOURTEEN next-tier heavy generic-rule TUs join the
# same -g0 contract. Re-profiled on the current tree: every generic-rule
# object >5MB (the M61 audit list — layout_inflater, trace_engine,
# install_inspection, canvas_shadow, resource_parser, shadow_registry,
# dlopen_exec, resource_runtime — plus the next measured tier
# manifest_reader, software_renderer, bitmap_shadow, dialog_shadow,
# gl_surface_shadow, arsc_parser). Same gate as M61 Phase D: per-TU
# .text/.rodata/.data/.eh_frame BYTE-EQUALITY proven for all fourteen
# (evidence/i790/m62/g0_gate_results.json — identical code sections =
# identical codegen); -O2 unchanged, debug sections dropped for THESE TUs
# only. Delivered via target-specific CXXFLAGS (the -g0 stays a frozen
# literal contract OUTSIDE the config-stamp system, exactly like M61's
# per-rule suffixes; the generic rule/recipe is unchanged). The two test
# TUs >5MB (s652/s239 objects) are deliberately NOT touched: a test
# object's debug lands in exactly ONE binary (its own), not in every
# battery member — the battery-wide lever is the core closure, and test
# debuggability stays intact.
M62_G0_TUS = resources/layout_inflater diagnostics/trace_engine 	diagnostics/install_inspection framework/canvas_shadow 	resources/resource_parser framework/shadow_registry 	jni/dlopen_exec resources/resource_runtime 	apk/manifest_reader renderer/software_renderer 	framework/bitmap_shadow framework/dialog_shadow 	framework/gl_surface_shadow resources/arsc_parser
# M65 F-65-1: the per-TU -g0 contract now rides the generic pattern rule's
# recipe (see above) - the old $(eval) target-specific append was silently
# dropped whenever CXXFLAGS came from the make command line.

$(BUILDDIR)/jni/bionic_compat.o: $(SRCDIR)/jni/bionic_compat.c
	@mkdir -p $(dir $@)
	gcc -O2 -fPIC -MMD -MP -c -o $@ $<

# S188-W8 F-NEW-585: bionic pthread-attr shadow family — the exe exports
# the attr-family symbols (-rdynamic) so bionic-compiled libraries
# (libflutter etc.) get correct 56-byte-attr semantics without stack
# corruption; hot-path lock/unlock pass straight through (RTLD_NEXT).
$(BUILDDIR)/jni/pthread_shadow.o: $(SRCDIR)/jni/pthread_shadow.c
	@mkdir -p $(dir $@)
	gcc -O2 -fPIC -MMD -MP -c -o $@ $<

$(BUILDDIR)/quickjs/%.o: $(QUICKJS_DIR)/%.c
	@mkdir -p $(dir $@)
	gcc $(QUICKJS_CFLAGS) -I$(QUICKJS_DIR) -c -o $@ $<

$(BUILDDIR)/main.o: $(MAIN_SOURCE)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -g0 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# Tests
# ===== ISSUE-612 WAVE-2: independent module build targets (Phase 3) =====
# `make module MODULE=resources` builds every MANIFEST source of ONE module.
# The manifest (core_sources.manifest) is the single source of truth —
# dormant/unclassified sources (e.g. resources/real_layout.cpp, which does
# not compile against the current headers and is not linked into the runtime)
# are NOT built by module targets, mirroring the main build's manifest rule.
MODULE ?= resources
MODULE_SOURCES = $(filter $(SRCDIR)/$(MODULE)/%.cpp,$(CORE_SOURCES))
MODULE_OBJECTS = $(MODULE_SOURCES:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)

.PHONY: module list-modules
module: $(MODULE_OBJECTS)
	@echo "[module $(MODULE)] $(words $(MODULE_OBJECTS)) objects up to date (CXXFLAGS: $(CXXFLAGS))"
list-modules:
	@ls $(SRCDIR)

# ===== ISSUE-612 WAVE-2: L0/L1 component tests (Phase 4/5) =====
# Each component test links the SMALLEST object closure that provides the
# component under test — production objects, never duplicated test code.
# A one-line change inside that component rebuilds only its own object
# (measured per-TU in evidence/issue612_audit) and relinks a tiny binary.
MUTF8_TEST_EXEC = $(BUILDDIR)/i612_mutf8_component_test

.PHONY: mutf8_component
mutf8_component: $(MUTF8_TEST_EXEC)
	./$(MUTF8_TEST_EXEC)

$(MUTF8_TEST_EXEC): $(BUILDDIR)/dex/mutf8.o tests/i612_mutf8_component_test.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ tests/i612_mutf8_component_test.cpp $(BUILDDIR)/dex/mutf8.o $(LIBS)
# S130 law tests (pure models, deterministic). Full CORE closure so the
# battery gate can always rebuild them reproducibly.
LAWS130_SOURCE = $(TESTDIR)/s130_laws_test.cpp
LAWS130_EXECUTABLE = $(BUILDDIR)/s130_laws_test

laws130: $(LAWS130_EXECUTABLE)
	./$(LAWS130_EXECUTABLE)

$(LAWS130_EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LAWS130_SOURCE)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(LAWS130_SOURCE) $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LIBS) $(FONTS_LIBS)

# A-R5 (S220): the R25 declared!=runtime receiver dispatch matrix probe
# (roadmap section 5 C3's demanded deliverable) + the A-R4 mwr opcode probe —
# both linked per the LAWS130 pattern (+ THUNK_OBJECT, the S215 receipt's
# link correction: miniandroid_native_thunk lives in the thunk object).
# r25_dispatch_matrix_test ALSO joins the required-law battery below.
MWR_PROBE_SOURCE = $(TESTDIR)/mwr_opcode_probe_test.cpp
MWR_PROBE_EXECUTABLE = $(BUILDDIR)/mwr_opcode_probe
mwr_opcode_probe: $(MWR_PROBE_EXECUTABLE)
	./$(MWR_PROBE_EXECUTABLE)

$(MWR_PROBE_EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(MWR_PROBE_SOURCE)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(MWR_PROBE_SOURCE) $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LIBS) $(FONTS_LIBS)

R25_SOURCE = $(TESTDIR)/r25_dispatch_matrix_test.cpp
R25_EXECUTABLE = $(BUILDDIR)/r25_dispatch_matrix
r25_matrix: $(R25_EXECUTABLE)
	./$(R25_EXECUTABLE)

$(R25_EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(R25_SOURCE)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(R25_SOURCE) $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LIBS) $(FONTS_LIBS)

# A-R6 (S226 main): the Kotlin well-known-types family probe (roadmap §8 F1)
# — the A-R6 census rows (Unit identity · Pair/Triple product semantics ·
# interface default-body dispatch · Intrinsics null-safety contract) gated
# as hard asserts after the fix wave. Same LAWS130 + THUNK_OBJECT pattern.
KOTLIN_SOURCE = $(TESTDIR)/kotlin_family_probe_test.cpp
KOTLIN_EXECUTABLE = $(BUILDDIR)/kotlin_family_probe
kotlin_family: $(KOTLIN_EXECUTABLE)
	./$(KOTLIN_EXECUTABLE) --expect

$(KOTLIN_EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(KOTLIN_SOURCE)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(KOTLIN_SOURCE) $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LIBS) $(FONTS_LIBS)

# GP583-TEST-001: the default `test` target ran ONLY simple_test while the
# tests/ directory carries the real regression battery (law tests, hostile-
# resource suites, the GP-582 engine boundary probe, opcode probes). A green
# `make test` therefore coexisted with dozens of unexecuted law tests. ONE
# pattern rule builds every tests/*.cpp against the full core closure; the
# battery targets below give every REQUIRED suite one automatic entry point
# with a timeout, an exit status and a machine-readable summary.
#
# Classification (GP583-TEST-001 remediation ledger):
#   required-core        : simple_test, s130_laws_test, gp582_engine_probe_test
#   required-hostile     : g04_hostile, g06g08_hostile, resource_hostile
#   required-law         : lifecycle, input_pipeline, linear_layout, g10_layout,
#                          g11_ctor, m3_arsc_style, mutf8_string_pool,
#                          resource_core, resource_config_selection, s98_prefs,
#                          s98_scroll_transform, s98_text, s106_* (6),
#                          c013_arsc_probe, encoded_value_law, gp583_gles_law,
#                          r25_dispatch_matrix (A-R5 ART dispatch law),
#                          gp583_img004_bounds (inJustDecodeBounds law)
#   manual diagnostic    : dbg_test, exp088_*, exp092, font_pipeline_probe,
#                          probe_arsc_layout, mwr_opcode_probe (run by hand /
#                          dedicated waves; not in test-all)
#   fixture-argument probe: m3_arsc_style_law_test, s106_drawables_law_test,
#                          c013_arsc_probe — these take a resources.arsc /
#                          APK fixture path as argv (exit 2 = usage); they
#                          run inside their dedicated waves with fixtures,
#                          NOT from the zero-arg battery.
TEST_CORE = simple_test s130_laws_test gp582_engine_probe_test \
            w15_dalvik_lit_from16_law_test
TEST_HOSTILE = g04_hostile_test g06g08_hostile_test resource_hostile_test m3_laneb_index_bound_law_test
TEST_LAW = f_bg_alarm_law_test lifecycle_law_test input_pipeline_law_test linear_layout_law_test \
	t280_rectf_choreo_law_test \
	s260_oi04_animation_family_contract_test \
	s261_array_adapter_store_test \
	s652_arrayadapter_addall_store_law_test \
	s653_adapter_item_id_law_test \
	s654_file_touri_law_test \
	s597_menu_subsystem_law_test \
	s637_ime_byteplane_law_test \
	s262_menu_subsystem_test \
	t283_tablelayout_law_test \
	g10_layout_law_test g11_ctor_law_test \
	mutf8_string_pool_test resource_core_law_test resource_config_selection_test \
	s98_prefs_law_test s98_scroll_transform_law_test s98_text_law_test \
	s106_cia_law_test s106_gif_law_test \
	s106_layout_net_law_test s106_text2_law_test \
	encoded_value_law_test gp583_gles_law_test c9_bitmap_density_law_test \
	r25_dispatch_matrix_test gp583_img004_bounds_law_test \
	gp_dex003_fuzz_law_test \
	s225m_wave_law_test s231_view_resource_law_test \
	s234_w26_engine_laws_test s235_lane_laws_test s236_port_laws_test s237_append_bounded_law_test s238_achievements_audit_test s239_wave_stack_audit_test s240_generic_law_battery_test s241_compare_law_battery_test s243_font_pipeline_law_test s244_app_font_discovery_law_test s245_font_final_matrix_test s246_layout_closure_law_test s247_grid_rtl_law_test \
	s248_sqlite_cursor_contract_test s249_adapter_position_contract_test s250_dialog_lifecycle_contract_test s251_activity_result_contract_test s252_view_state_flags_contract_test s263_small_api_gaps_test s264_f822_consumer_ink_laws_test \
	s83_content_parent_child_law_test \
	s646_boolean_arg_law_test \
	s647_cpustats_runtime_law_test \
	s64_method_resolve_fixture_law_test \
	s762_two_writers_law_test \
	s878_keyset_dual_store_law_test \
	s35_tracker_report_honesty_test \
	s36_layer_list_decode_test \
	s37_cpufreq_dynamic_law_test \
	s38_image_pipeline_law_test \
	s42_default_measure_content_law_test \
	c10_constructor_execution_law_test \
	s39_activity_title_law_test \
	s40_toolbar_layout_law_test \
	s_c10_hardware_pm_law_test \
	s41_options_menu_law_test \
	s44_styled_span_law_test \
	w45_findview_law_test \
	n62_activity_context_test \
	n63_savedstate_family_test \
	s271_rect_intersect_law_test \
	w23_nano_family_test \
	s254_version_identity_law_test s17_focus_laws_test \
	s18_dimension_rounding_laws_test s18_weightsum_laws_test \
	s18_text_layout_laws_test s18_sql_shadow_laws_test \
	s18_renderer_surface_laws_test \
	s18_gravity_direction_laws_test s18_linear_extras_laws_test \
	s18_constraint_law_test s19_grid_scroll_laws_test s25_laws_test \
	s27_audit_laws_test s255_viewgroup_remove_law_test \
	s20_stage_lifecycle_law_test \
	s20_report_honesty_law_test \
	s20_viewsize_family_law_test \
	f590_primitive_array_law_test \
	m26_resource_lifecycle_law_test \
	m27_multidex_ordering_law_test \
	m835_ingress_truth_law_test \
	m835_dex_truth_law_test \
	m835_f902_scheduler_law_test \
	m28_array_type_law_test \
	m28_757_audit_test \
	m29_f776_handler_point_law_test \
	m29_canvas_alpha_law_test \
	m67_canvas_roundrect_overload_law_test \
	w47_webview_hit_stacking_law_test \
	s289_webview_back_law_test \
	m30_webview_named_access_law_test \
	m31_style_setproperty_law_test \
	m32_757_clip_children_law_test \
	s27p0_eventbus_drain_law_test \
	t9_anim_state_test t9_device_screen_test t9_list_indexed_add_test \
	t9_meminfo_law_test t9_anim_exec_test \
	m43_f921_prefix_once_law_test \
	m46_service_lifecycle_law_test \
	m47_decimalformat_law_test \
	m48_proc_table_law_test \
	m49_geometry_family_law_test \
	m49_wave3_lifecycle_law_test 	m49_wave4_fragment_pipeline_law_test \
	fbg2241_bridge_laws_test fbg0607_context_isolation_test \
	mirror_port_laws_test bg_followup_laws_test corpus_tail_laws_test \
	sublist_view_law_test intent_extras_law_test
TEST_BATTERY = $(TEST_CORE) $(TEST_HOSTILE) $(TEST_LAW)

# M62 (#612/#790, P0): PERSISTENT PER-TEST OBJECTS. The old one-step rule
# (further below) passed tests/%.cpp directly to the final link command, so
# ANY Runtime object change that staled a test executable also RECOMPILED
# its unchanged test translation unit (across a 122-member battery this
# multiplied real compile work after every Runtime edit; before/after
# measurements in evidence/i790/m62). The TU now compiles ONCE into
# $(BUILDDIR)/tests/obj/<name>.o with its own .d (from -MMD -MP in
# CXXFLAGS) and the C++ config stamp; the executable links from that object
# plus the exact existing Runtime/QuickJS/thunk closure and the link stamp.
#   test source edit          -> 1 test-object compile + 1 link (that test)
#   test-private header edit  -> 1 test-object compile + 1 link (that test)
#   Runtime object edit       -> affected binaries RELINK, 0 test-TU compiles
#   flags change (CXX stamp)  -> test objects recompile (compile config)
#   LIBS change (link stamp)  -> relink only, 0 recompiles
# The test object stays FIRST on the link line, matching the old rule's
# object order ($< was the test TU). CMake needs no change: its per-target
# compilation already isolates test TUs. (Defined HERE - before the first
# consumer rule - because GNU Make expands prerequisites at parse time.)
TEST_OBJECT_DIR = $(BUILDDIR)/tests/obj
$(TEST_OBJECT_DIR)/%.o: $(TESTDIR)/%.cpp $(CXX_CONF_STAMP) | $(VERSION_HEADER)
	@mkdir -p $(TEST_OBJECT_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<
# GNU Make classifies pattern-built files that appear only as prerequisites
# of other pattern rules as INTERMEDIATE and DELETES them after the link —
# exactly what would defeat the persistent-object contract (observed in
# `make -n`: the link is followed by `rm build/tests/obj/<name>.o`; a
# PATTERN .SECONDARY did NOT suppress it on GNU Make 4.4.1, the EXPLICIT
# enumeration does — verified both ways in the M62 evidence). Enumerated
# over every tests/*.cpp so ad-hoc non-battery tests keep their objects
# too. Unlike .PRECIOUS, .SECONDARY does NOT weaken .DELETE_ON_ERROR (a
# failed compile still removes the partial object).
.SECONDARY: $(patsubst $(TESTDIR)/%.cpp,$(TEST_OBJECT_DIR)/%.o,$(wildcard $(TESTDIR)/*.cpp))

# S225-M wave law test links pthread_shadow.o (the interposition object the
# real binary links) so the POSIX-error-semantics laws (findings 6+7) run
# against the SHADOW registry, not raw glibc.
# M62: uses the persistent test object like every other battery member
# (only the LINK closure differs: + pthread_shadow.o, + LINK_CONF_STAMP).
$(BUILDDIR)/tests/s225m_wave_law_test: $(TEST_OBJECT_DIR)/s225m_wave_law_test.o \
		$(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) \
		$(BUILDDIR)/jni/pthread_shadow.o $(LINK_CONF_STAMP)
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(TEST_OBJECT_DIR)/s225m_wave_law_test.o \
		$(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) \
		$(BUILDDIR)/jni/pthread_shadow.o $(LIBS) $(FONTS_LIBS)

# AUD-47 (#627 E-05) standalone shift-law probes — deliberately NOT battery
# members (TEST_* groups untouched, the battery stays 49). The fixed-form
# probe must run CLEAN under `make UBSAN=1` (exit 0, 7/7 rows); the old-form
# probe contains the pre-W22-A signed shift and must ABORT with a nonzero
# exit — the machine reproduction of the hub's "UBSan -fsanitize=shift →
# exit 1" evidence. Explicit rules so the generic %-pattern rule (which
# pulls the whole core lib) does not apply.
$(BUILDDIR)/tests/w22_e05_ubshift_probe: $(TESTDIR)/w22_e05_ubshift_probe.cpp
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) -o $@ $<
$(BUILDDIR)/tests/w22_e05_ubshift_probe_oldform: $(TESTDIR)/w22_e05_ubshift_probe_oldform.cpp
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) -o $@ $<

# S27-AUDIT-2 fuzz battery — the three raw-buffer parser surfaces under
# ASan+UBSan. Standalone (not a battery member): the sanitizer runtime
# must not leak into the pinned production test groups.
.PHONY: test-audit2-fuzz
test-audit2-fuzz: $(BUILDDIR)/tests/s27_audit2_fuzz_test
	$(BUILDDIR)/tests/s27_audit2_fuzz_test
$(BUILDDIR)/tests/s27_audit2_fuzz_test: $(TESTDIR)/s27_audit2_fuzz_test.cpp \
		$(BUILDDIR)/resources/axml_parser.o \
		$(BUILDDIR)/resources/arsc_parser.o \
		$(BUILDDIR)/resources/res_config.o \
		$(BUILDDIR)/resources/res_id.o \
		$(BUILDDIR)/resources/string_pool.o \
		$(BUILDDIR)/dex/dex_parser.o \
		$(BUILDDIR)/dex/mutf8.o
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined \
		-fno-omit-frame-pointer -o $@ $< \
		$(filter-out $<,$^) $(LIBS)

# One-shot E-05 verification: build both probes under UBSAN=1, then the
# fixed-form probe MUST exit 0 (7/7 bit-exact) and the old-form probe MUST
# exit nonzero (UB abort). Any other outcome fails the target.
ubsan-e05: $(BUILDDIR)/tests/w22_e05_ubshift_probe $(BUILDDIR)/tests/w22_e05_ubshift_probe_oldform
	@set -e; \
	./$(BUILDDIR)/tests/w22_e05_ubshift_probe; \
	rc_fixed=$$?; \
	rc_old=0; \
	./$(BUILDDIR)/tests/w22_e05_ubshift_probe_oldform > $(BUILDDIR)/tests/w22_e05_oldform.log 2>&1 \
		|| rc_old=$$?; \
	echo "fixed-form rc=$$rc_fixed (must be 0), old-form rc=$$rc_old (must be nonzero)"; \
	cat $(BUILDDIR)/tests/w22_e05_oldform.log; \
	test $$rc_fixed -eq 0 && test $$rc_old -ne 0
TEST_TIMEOUT = 300

# Audit #26: the ordinary test link carries LINK_CONF_STAMP like the
# EXECUTABLE (a LIBS/FONTS_LIBS-only change must re-link test binaries
# too). The recipe names its inputs explicitly (never $^) so the stamp
# file can never leak into the linker command line.
# M62 (P0): the executable now links the PERSISTENT TEST OBJECT, not the
# test source — a Runtime-object change relinks affected binaries with
# ZERO test-TU recompiles; a test-source/private-header change compiles
# exactly that test object and relinks exactly that test.
$(BUILDDIR)/tests/%: $(TEST_OBJECT_DIR)/%.o $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LINK_CONF_STAMP)
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $(TEST_OBJECT_DIR)/$*.o \
		$(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LIBS) $(FONTS_LIBS)

# Run one battery with per-test timeout + PASS/FAIL lines + exit status.
# Usage: make run-battery TESTS="a b c"
define RUN_BATTERY
failed=0; total=0; \
for t in $(1); do \
	exe="$(BUILDDIR)/tests/$$t"; \
	total=$$((total+1)); \
	if MINIANDROID_VERSION_HEADER="$(BUILDDIR)/generated/miniandroid_version.h" timeout $(TEST_TIMEOUT) ./"$$exe" > "$(BUILDDIR)/tests/$$t.log" 2>&1; then \
		echo "[PASS] $$t"; \
	else \
		rc=$$?; echo "[FAIL] $$t (rc=$$rc) — log: $(BUILDDIR)/tests/$$t.log"; failed=$$((failed+1)); \
	fi; \
done; \
echo "BATTERY SUMMARY: total=$$total passed=$$((total-failed)) failed=$$failed"; \
test $$failed -eq 0
endef

# WAVE3 (TR-770-6, #769) — the space law: N parallel test builds (each
# ~110 MB) fill this container class's 9.9G overlay and links die
# mid-session. battery-seq builds, runs, and DELETES one binary at a time
# over the full TEST_LAW list — the sequential battery path for this
# container class (the all-green 75/75 run path).
# W23-1 (mc2, PART 5): the deterministic-nano probe alias —
# the exact command from the #573 W23 next-session queue.
w23_nano_family: $(BUILDDIR)/tests/w23_nano_family_test
	$(BUILDDIR)/tests/w23_nano_family_test

battery-seq:
	@failed=0; total=0; \
	for t in $(TEST_LAW); do \
		total=$$((total+1)); \
		if $(MAKE) --no-print-directory build/tests/$$t > /dev/null 2>&1; then \
			if timeout $(TEST_TIMEOUT) ./build/tests/$$t > build/tests/$$t.log 2>&1; then \
				echo "[PASS] $$t"; \
				rm -f build/tests/$$t build/tests/$$t.log; \
			else \
				rc=$$?; echo "[FAIL] $$t (rc=$$rc) — log: build/tests/$$t.log (kept)"; failed=$$((failed+1)); \
				rm -f build/tests/$$t; \
			fi; \
		else \
			echo "[BUILD-FAIL] $$t"; failed=$$((failed+1)); \
		fi; \
	done; \
	echo "BATTERY-SEQ SUMMARY: total=$$total passed=$$((total-failed)) failed=$$failed"; \
	test $$failed -eq 0

run-battery:
	@$(call RUN_BATTERY,$(TESTS))

test-core: $(addprefix $(BUILDDIR)/tests/,$(TEST_CORE))
	@$(call RUN_BATTERY,$(TEST_CORE))

test-hostile: $(addprefix $(BUILDDIR)/tests/,$(TEST_HOSTILE))
	@$(call RUN_BATTERY,$(TEST_HOSTILE))

test-law: $(addprefix $(BUILDDIR)/tests/,$(TEST_LAW))
	@$(call RUN_BATTERY,$(TEST_LAW))

# ONE main-runtime test-all entry point (GP583-TEST-001 wave-B requirement):
# source-parity + core + hostile + law, every suite with timeout + status.
test-all: check-source-parity $(addprefix $(BUILDDIR)/tests/,$(TEST_BATTERY))
	@$(call RUN_BATTERY,$(TEST_BATTERY))

# GP583-BUILD-002 companion: the manifest is the single source of truth, so
# parity = (a) every manifest entry exists on disk, (b) every src/**.cpp is
# classified: in the manifest, the main executable, or on the documented
# dormant/experimental whitelist (headers present but not linked — never
# silently dropped).
DORMANT_SOURCES = src/dex/api_dispatcher.cpp src/dex/exception_system.cpp \
	src/dex/execution_guard.cpp src/dex/execution_observatory.cpp \
	src/renderer/view_renderer.cpp src/resources/real_layout.cpp
# ISSUE-612 WAVE-4: in split mode (default) the original monolith is the
# KNOWN-BROKEN dormant mirror kept in the repo but not linked (the #770
# freeze-and-document notice at the DALVIK_SPLIT definition above — source
# mirror only, no compile parity); in DALVIK_SPLIT=0 mode the split parts are
# dormant instead. Exactly one classification per mode.
ifeq ($(DALVIK_SPLIT),1)
DORMANT_SOURCES += src/dex/dalvik_engine.cpp
else
DORMANT_SOURCES += $(addprefix src/,$(DALVIK_SPLIT_PARTS))
endif
# M61 (#612 section 8): the old loop ran TWO `echo | tr | grep` pipelines
# per source file (~300+ external process launches per invocation on the
# 106-file tree). Membership is now ONE in-process `case` word-match per
# file against the space-padded lists — zero external processes in the
# loop, identical decisions and diagnostic lines (verified byte-identical
# output on this tree: 92 manifest entries + 7 dormant rows + PARITY-OK).
check-source-parity:
	@status=0; \
	core=" $(CORE_SOURCES) "; dormant=" $(DORMANT_SOURCES) "; \
	for f in $(CORE_SOURCES); do \
		[ -f "$$f" ] || { echo "[PARITY-FAIL] manifest entry missing: $$f"; status=1; }; \
	done; \
	for f in $$(ls src/*/*.cpp src/*.cpp 2>/dev/null | sort); do \
		case "$$f" in \
			src/main.cpp|src/exp007_012_megabatch_main.cpp|src/exp*) continue;; \
		esac; \
		case "$$core" in *" $$f "*) continue;; esac; \
		case "$$dormant" in *" $$f "*) echo "[PARITY-DORMANT] $$f (documented dormant — not linked)"; continue;; esac; \
		echo "[PARITY-FAIL] unclassified source (not in manifest, not exp-main, not dormant): $$f"; status=1; \
	done; \
	if [ $$status -eq 0 ]; then echo "[PARITY-OK] $(words $(CORE_SOURCES)) core sources manifest-parity"; fi; \
	exit $$status

test: $(TEST_EXECUTABLE)
	./$(TEST_EXECUTABLE)

# ===== F-BG-47 (ANDROID-RUNTIME-06): AlarmManager temporal contract =====
# Deterministic, no sleeps, no host clock: the mapping law + the alarm
# table (A/B/C/D lifecycle, E ordering, F cancel, G replace, H edges).
# Reuses the generic $(BUILDDIR)/tests/% component-test rule (line 724).
FBG47_TEST_EXECUTABLE = $(BUILDDIR)/tests/fbg47_alarm_virtual_time_test

fbg47-test: $(FBG47_TEST_EXECUTABLE)
	./$(FBG47_TEST_EXECUTABLE)

.PHONY: fbg47-test

# ===== F-BG-48 (ANDROID-RUNTIME-06): crash.log entry classification =====
# Pure header law: propagation step vs app-boundary escape.
FBG48_TEST_EXECUTABLE = $(BUILDDIR)/tests/fbg48_crash_entry_class_test

# Pure header law: no runtime objects needed (explicit rule wins over the
# generic component-test rule at line 724).
$(FBG48_TEST_EXECUTABLE): $(TESTDIR)/fbg48_crash_entry_class_test.cpp $(SRCDIR)/diagnostics/crash_entry_class.h
	@mkdir -p $(BUILDDIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(TESTDIR)/fbg48_crash_entry_class_test.cpp

fbg48-test: $(FBG48_TEST_EXECUTABLE)
	./$(FBG48_TEST_EXECUTABLE)

.PHONY: fbg48-test

# ===== F-BG-22..41 (ANDROID-RUNTIME-06): bridge-law battery =====
# One row group per ADOPTED law of the recovered F_BG_22_41 series
# (F-BG-22 launch Intent, F-BG-23 regex flags, ...). Reuses the
# generic $(BUILDDIR)/tests/% component-test rule (line 724).
FBG2241_TEST_EXECUTABLE = $(BUILDDIR)/tests/fbg2241_bridge_laws_test

fbg2241-test: $(FBG2241_TEST_EXECUTABLE)
	./$(FBG2241_TEST_EXECUTABLE)

.PHONY: fbg2241-test

# ===== F-BG-06/07 (ANDROID-RUNTIME-06): per-component storage context =====
# Storage::ContextPackageScope (RAII, non-wiping) + invoke_service_method.
FBG0607_TEST_EXECUTABLE = $(BUILDDIR)/tests/fbg0607_context_isolation_test

fbg0607-test: $(FBG0607_TEST_EXECUTABLE)
	./$(FBG0607_TEST_EXECUTABLE)

.PHONY: fbg0607-test

# ===== issue #807: lost-law port battery (mirror-only arms restored) =====
MIRROR_PORT_TEST_EXECUTABLE = $(BUILDDIR)/tests/mirror_port_laws_test

mirror-port-test: $(MIRROR_PORT_TEST_EXECUTABLE)
	./$(MIRROR_PORT_TEST_EXECUTABLE)

.PHONY: mirror-port-test

# ===== SET_ALARM follow-up laws: stream chain / Calendar.set / unpark =====
BG_FOLLOWUP_TEST_EXECUTABLE = $(BUILDDIR)/tests/bg_followup_laws_test

bg-followup-test: $(BG_FOLLOWUP_TEST_EXECUTABLE)
	./$(BG_FOLLOWUP_TEST_EXECUTABLE)

.PHONY: bg-followup-test

# ===== corpus tail laws batch 2 (#808): File.equals / SingletonList.equals
#       / Trace.isEnabled / Configuration copy ctor =====
CORPUS_TAIL_TEST_EXECUTABLE = $(BUILDDIR)/tests/corpus_tail_laws_test

corpus-tail-test: $(CORPUS_TAIL_TEST_EXECUTABLE)
	./$(CORPUS_TAIL_TEST_EXECUTABLE)

.PHONY: corpus-tail-test

# ===== #599 subList backed views + F-BG-18 typed Intent extras =====
SUBLIST_VIEW_TEST_EXECUTABLE = $(BUILDDIR)/tests/sublist_view_law_test
INTENT_EXTRAS_TEST_EXECUTABLE = $(BUILDDIR)/tests/intent_extras_law_test

sublist-view-test: $(SUBLIST_VIEW_TEST_EXECUTABLE)
	./$(SUBLIST_VIEW_TEST_EXECUTABLE)

intent-extras-test: $(INTENT_EXTRAS_TEST_EXECUTABLE)
	./$(INTENT_EXTRAS_TEST_EXECUTABLE)

.PHONY: sublist-view-test intent-extras-test

# S202 repair — the registered BROKEN-LINK defect: the test link used
# CORE_OBJECTS alone while webview_engine.o references the QuickJS API and
# the runtime references the S-2 native thunk — the EXECUTABLE rule (line
# 102) always linked QUICKJS_OBJECTS + THUNK_OBJECT; the test rule must
# match or `make test` dies on undefined JS_*/thunk symbols.
$(TEST_EXECUTABLE): $(CORE_OBJECTS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(TEST_OBJECT)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $^ $(LIBS) $(FONTS_LIBS)
	@echo "Test build complete: $(TEST_EXECUTABLE)"

$(BUILDDIR)/test.o: $(TEST_SOURCE)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# Run with sample APK (if exists)
run: $(EXECUTABLE)
	./$(EXECUTABLE) run -v ./test_apks/HelloWorld.apk || echo "No sample APK available"

analyze: $(EXECUTABLE)
	./$(EXECUTABLE) analyze ./test_apks/HelloWorld.apk || echo "No sample APK available"

version: $(EXECUTABLE)
	./$(EXECUTABLE) version

# MEGA BATCH (EXP-007→EXP-012)
MEGABATCH_SOURCE = $(SRCDIR)/exp007_012_megabatch_main.cpp
MEGABATCH_OBJECT = $(BUILDDIR)/exp007_012_megabatch_main.o
MEGABATCH_EXECUTABLE = $(BUILDDIR)/miniandroid_megabatch
# S14 G3: the megabatch object compiles under the C++ config - stamp it.
$(MEGABATCH_OBJECT): $(CXX_CONF_STAMP)

megabatch: $(MEGABATCH_EXECUTABLE)
	@echo "MEGA BATCH build complete: $(MEGABATCH_EXECUTABLE)"
	@echo "Usage: ./$(MEGABATCH_EXECUTABLE) <apk_path> [output_dir]"

$(MEGABATCH_EXECUTABLE): $(CORE_OBJECTS) $(MEGABATCH_OBJECT)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $^ $(LIBS) $(FONTS_LIBS)

$(BUILDDIR)/exp007_012_megabatch_main.o: $(MEGABATCH_SOURCE)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

run-megabatch: $(MEGABATCH_EXECUTABLE)
	./$(MEGABATCH_EXECUTABLE) test_apks/HelloWorld.apk run

help:
	@echo "MiniAndroid Runtime Build System (version from VERSION + git HEAD)"
	@echo ""
	@echo "Targets:"
	@echo "  all     - Build the main executable"
	@echo "  test   - Build and run unit tests"
	@echo "  run     - Execute sample APK"
	@echo "  analyze     - Analyze sample APK"
	@echo "  version     - Show version info"
	@echo "  megabatch   - Build MEGA BATCH (EXP-007→EXP-012)"
	@echo "  run-megabatch - Run MEGA BATCH with HelloWorld APK"
	@echo "  clean       - Remove build artifacts"
	@echo ""
	@echo "Output directory: $(BUILDDIR)"

clean:
	rm -rf $(BUILDDIR)
	# UNIFIED_011 (28): never delete run/ - it contains TRACKED evidence
	# (exp096/exp097 BEFORE/AFTER proof). Only build/ is a build artifact.
	@echo "Cleaned build artifacts"

# Download nlohmann/json if not present
$(JSON_DIR)/include/nlohmann/json.hpp:
	@mkdir -p $(JSON_DIR)
	@echo "Downloading nlohmann/json..."
	curl -sL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp -o $(JSON_DIR)/include/nlohmann/json.hpp || \
	wget -q https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp -O $(JSON_DIR)/include/nlohmann/json.hpp || \
	echo "Please download json.hpp manually to $(JSON_DIR)/include/nlohmann/"

# Ensure JSON is present before building
# S13 C2 (Issue #612): order-only json.hpp prerequisites — the blanket
# normal form rebuilt EVERY wired object on any json.hpp mtime change (89
# TUs measured), hiding the .d graph's genuine-consumer set (43). The
# order-only pipe keeps the ensure-downloaded contract, nothing more.
$(CORE_OBJECTS): | $(JSON_DIR)/include/nlohmann/json.hpp
$(MAIN_OBJECT): | $(JSON_DIR)/include/nlohmann/json.hpp
$(TEST_OBJECT): | $(JSON_DIR)/include/nlohmann/json.hpp
$(MEGABATCH_OBJECT): | $(JSON_DIR)/include/nlohmann/json.hpp

# EXP-093/F017: Header dependency tracking.
# -MMD -MP in CXXFLAGS generates .d files alongside each .o file.
# This line includes them so that header changes trigger correct recompilation.
# Without this, stale .o files can cause ABI/layout corruption and false crashes.
-include $(CORE_OBJECTS:.o=.d)
-include $(MAIN_OBJECT:.o=.d)
-include $(TEST_OBJECT:.o=.d)
-include $(MEGABATCH_OBJECT:.o=.d)
# M61 (#612 section 4): the QuickJS C objects and the two bionic C shims
# now emit depfiles (-MMD -MP above); include them so a header-only change
# in third_party/quickjs/*.h or the shims' own headers rebuilds exactly the
# objects whose .d lists that header. The native thunk (native_thunk.S) has
# ZERO #include directives (verified) — a depfile for it would always be
# empty, so it keeps its source-only prerequisite.
-include $(QUICKJS_OBJECTS:.o=.d)
-include $(BUILDDIR)/jni/bionic_compat.d
-include $(BUILDDIR)/jni/pthread_shadow.d
# M61 (#612 section 3) + M62: the ordinary Static battery test depfiles.
# M61 proved the original defect (the test .d files were never included —
# a test-private header edit left a silently stale binary) and wired the
# include; M62 moved the .d with the persistent test objects (see the
# M62 block above TEST_BATTERY). -include tolerates depfiles that do not
# exist yet (the first build has no .d; the .cpp prerequisite covers that
# build), and a test-private header still invalidates ONLY the tests whose
# own .d lists it — never the whole battery.
# M62 (P0): the test depfiles moved with the persistent test objects —
# they are emitted at $(BUILDDIR)/tests/obj/<name>.d beside each object
# (the old one-step rule emitted $(BUILDDIR)/tests/<name>.d beside the
# binary). Same M61 semantics: a header listed only by a test TU's .d
# invalidates exactly that test object — never the whole battery.
-include $(addprefix $(TEST_OBJECT_DIR)/,$(TEST_BATTERY:=.d))

# GOLDEN-03 §12: reusable resource trace facility (resource -> chain -> value)
resource_trace:
	$(CXX) $(CXXFLAGS) -Wl,--no-keep-memory $(INCLUDES) $(JSON_INCLUDE) -o $(BUILDDIR)/resource_trace tools/resource_trace.cpp $(CORE_OBJECTS) $(THUNK_OBJECT) $(QUICKJS_OBJECTS) $(LIBS) $(FONTS_LIBS)

# WAVE-9 (ISSUE-612): OPT-IN shared-library development path.
# Production static build (all/, test-core) and the Monolith fallback
# (DALVIK_SPLIT=0) are UNCHANGED — this block is purely additive.
#
# Architecture (wave-8, measured): the 7 volatile dalvik TUs are recompiled
# -fPIC into build_dev_so/objects/ and linked into libminiandroid_dalvik.so
# (0.18 s relink). Test exes and miniandroid_dev keep the stable runtime +
# quickjs + thunk STATIC (debug intact) and link the dalvik set DYNAMICALLY,
# so an engine edit never relinks a test executable.
#
# Staleness safety: dev-so-test depends on $(DEV_SO_LIB), which depends on
# every PIC object — a dalvik source edit always relinks the .so BEFORE any
# test runs; a missing .so is rebuilt, never silently skipped. PIC objects
# carry -MMD dep files, so header edits rebuild the PIC object too.
# Rollback: make dev-so-clean (removes build_dev_so/ entirely); nothing else
# in the build graph references this path.
# ============================================================================

DEV_SO_DIR = build_dev_so
DEV_SO_PARTS_OBJ = $(patsubst $(SRCDIR)/%.cpp,$(BUILDDIR)/%.o,$(addprefix $(SRCDIR)/,$(DALVIK_SPLIT_PARTS)))
DEV_SO_PIC = $(patsubst $(SRCDIR)/dex/%.cpp,$(DEV_SO_DIR)/objects/%.o,$(addprefix $(SRCDIR)/,$(DALVIK_SPLIT_PARTS)))
DEV_SO_STABLE_OBJS = $(filter-out $(DEV_SO_PARTS_OBJ),$(CORE_OBJECTS))
DEV_SO_LIB = $(DEV_SO_DIR)/libminiandroid_dalvik.so
DEV_SO_TEST_EXES = $(addprefix $(DEV_SO_DIR)/tests/,$(TEST_CORE))
DEV_SO_MAIN_OBJS = $(MAIN_OBJECT) $(BUILDDIR)/jni/bionic_compat.o $(BUILDDIR)/jni/pthread_shadow.o

# PIC objects — WAVE-10 speed profiles for the DEV-SO PATH ONLY (production
# per-TU rules below are untouched: interpreter -O2 + wave-7 budget, bridge -Og).
# Attribution (wave-10, -ftime-report x5): both TUs are optimization/codegen
# bound (callgraph functions expansion 63%/50%). Dev-path profiles chosen from
# measured candidates: interpreter -O1 12.0s (RSS 1074MB, cycle <15s); bridge
# -O0 26.6s (RSS 2185MB, cycle <30s). Bridge -O1 is BLOCKED: cc1plus is
# OOM-killed by the 4GB cgroup (measured). Runtime parity for both profiles is
# proven per wave-10 acceptance (battery + 3-APK screenshot hashes).
# Audit #24: the PIC objects compile from $(CXXFLAGS) (filtered -O2), so
# they carry the C++ config stamp like every production object — a CXX/
# CXXFLAGS change now invalidates the dev-so PIC set too. Stamps are
# prerequisites only; the recipes below never put them on a command line
# and the PIC codegen flags are unchanged.
$(DEV_SO_DIR)/objects/dalvik_interpreter.o: $(SRCDIR)/dex/dalvik_interpreter.cpp $(CXX_CONF_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -O2,$(CXXFLAGS)) -O1 -g0 -fPIC --param inline-unit-growth=15 --param large-function-growth=120 $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

$(DEV_SO_DIR)/objects/dalvik_bridge.o: $(SRCDIR)/dex/dalvik_bridge.cpp $(CXX_CONF_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -O2,$(CXXFLAGS)) -O0 -g0 -fPIC $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

$(DEV_SO_DIR)/objects/dalvik_opcodes.o: $(SRCDIR)/dex/dalvik_opcodes.cpp $(CXX_CONF_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -O2,$(CXXFLAGS)) -O1 -g0 -fPIC $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

$(DEV_SO_DIR)/objects/%.o: $(SRCDIR)/dex/%.cpp $(CXX_CONF_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -O2,$(CXXFLAGS)) -O0 -g0 -fPIC $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

# Shared library: SONAME pinned; $ORIGIN rpath (make-escaped $$ORIGIN).
# Audit #25: LINK_CONF_STAMP — the .so link embeds $(LIBS), so a LIBS-only
# change re-links it WITHOUT recompiling the PIC objects (recipe names its
# inputs explicitly, so the stamp never reaches the linker line).
$(DEV_SO_LIB): $(DEV_SO_PIC) $(LINK_CONF_STAMP)
	@mkdir -p $(DEV_SO_DIR)
	$(CXX) -shared -o $@ $(DEV_SO_PIC) -Wl,-soname,libminiandroid_dalvik.so -Wl,-rpath,'$$ORIGIN' $(LIBS)

# Test exes: static stable set + dynamic dalvik. The .so is deliberately NOT
# a prerequisite (no relink per engine edit); staleness handled by dev-so-test.
# Audit #25: LINK_CONF_STAMP wired like the EXECUTABLE; inputs named
# explicitly (never $^) so the stamp can never leak into the link line.
$(DEV_SO_DIR)/tests/%: $(TESTDIR)/%.cpp $(DEV_SO_STABLE_OBJS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LINK_CONF_STAMP)
	@mkdir -p $(DEV_SO_DIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $< \
		$(DEV_SO_STABLE_OBJS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) \
		-L$(DEV_SO_DIR) -lminiandroid_dalvik \
		-Wl,-rpath,'$$ORIGIN/..' $(LIBS) $(FONTS_LIBS)

# Dev main binary: identical architecture to $(EXECUTABLE).
# Audit #25: LINK_CONF_STAMP wired; $^ replaced by the explicit input
# list (same order) so the stamp prerequisite never leaks into the link line.
$(DEV_SO_DIR)/miniandroid_dev: $(DEV_SO_MAIN_OBJS) $(DEV_SO_STABLE_OBJS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) $(LINK_CONF_STAMP)
	@mkdir -p $(DEV_SO_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -rdynamic -o $@ \
		$(DEV_SO_MAIN_OBJS) $(DEV_SO_STABLE_OBJS) $(QUICKJS_OBJECTS) $(THUNK_OBJECT) \
		-L$(DEV_SO_DIR) -lminiandroid_dalvik -Wl,-rpath,'$$ORIGIN' $(LIBS) $(FONTS_LIBS)

# W20 FIX (P2, build correctness): the dev-so PIC objects generate .d files
# (-MMD in CXXFLAGS) but those were never included — the wave-9 staleness
# comment above ("PIC objects carry -MMD dep files, so header edits rebuild
# the PIC object too") was FALSE: only the .cpp prerequisite existed, so a
# shared-header edit (dalvik_engine.h, android_shadows.h) silently relinked
# libminiandroid_dalvik.so from STALE objects (measured W20: engine.h touch
# rebuilt 13 TUs in the production graph but only the jdk domain in the dev
# graph). The -include must live BELOW the DEV_SO_PIC/DEV_SO_TEST_EXES
# definitions or the variables expand empty.
-include $(DEV_SO_PIC:.o=.d)
-include $(DEV_SO_TEST_EXES:=.d)

define DEV_SO_BATTERY
failed=0; total=0; \
for t in $(1); do \
	exe="$(DEV_SO_DIR)/tests/$$t"; \
	total=$$((total+1)); \
	if LD_LIBRARY_PATH=$(DEV_SO_DIR) timeout $(TEST_TIMEOUT) ./"$$exe" > "$(DEV_SO_DIR)/tests/$$t.log" 2>&1; then \
		echo "[PASS] $$t"; \
	else \
		rc=$$?; echo "[FAIL] $$t (rc=$$rc) — log: $(DEV_SO_DIR)/tests/$$t.log"; failed=$$((failed+1)); \
	fi; \
done; \
echo "BATTERY SUMMARY: total=$$total passed=$$((total-failed)) failed=$$failed"; \
test $$failed -eq 0
endef

.PHONY: dev-so dev-so-test dev-so-clean
dev-so: $(DEV_SO_LIB) $(DEV_SO_TEST_EXES) $(DEV_SO_DIR)/miniandroid_dev
dev-so-test: $(DEV_SO_LIB) $(DEV_SO_TEST_EXES)
	@$(call DEV_SO_BATTERY,$(TEST_CORE))
dev-so-clean:
	rm -rf $(DEV_SO_DIR)

# ============================================================================
# W20-P4 — developer feedback-loop targets (additive; nothing else changes).
#   make apk-run APK=<path> [TAP=x,y@ms] [SECS=120]   run one real APK on the
#       dev binary with trace + screenshot + report under $(W20_RUN_DIR);
#       uses the fast dev loop (libminiandroid_dalvik.so via rpath).
#   make gate      the 5-APK/11-run screenshot-hash regression gate (dev binary).
#   make cycle     edit->build->test fast loop: rebuild dev .so + battery.
# ============================================================================
W20_RUN_DIR ?= run/w20_apk
SECS ?= 120
TAP_MS ?= 25
apk-run: build_dev_so/miniandroid_dev build_dev_so/libminiandroid_dalvik.so
	@mkdir -p $(W20_RUN_DIR)
	LD_LIBRARY_PATH=build_dev_so ./build_dev_so/miniandroid_dev run \
		--max-seconds $(SECS) --frames 30 --trace \
		$(if $(TAP),--tap $(TAP)@$(TAP_MS),) \
		-o $(W20_RUN_DIR) --execution-mode real-dalvik $(APK) \
		2>&1 | tee $(W20_RUN_DIR)/run.log; \
	exit $${PIPESTATUS[0]}

gate:
	bash scripts/p0_gate.sh /tmp/w20_gate_make

cycle: build_dev_so/libminiandroid_dalvik.so
	$(MAKE) -j1 dev-so-test

# ============================================================================
# I790 P0-C (#790/#612) — SHARED TEST-SUPPORT RUNTIME (opt-in, additive).
# One PIC shared library containing the ENTIRE test-link closure (stable
# core + split Dalvik + QuickJS + native thunk); each test executable then
# links ONLY its own TU against -lminiandroid_runtime. Motivation: the
# ordinary rule statically links ~92 core objects + QuickJS + thunk into
# EVERY test executable (~112-114 MB each; measured warm-cache 2.2-13.8s
# per link, and 3.5+ min per member under the M59 battery's real
# page-cache/memory pressure — see run/i790/ evidence, #790). The STATIC
# path above is UNCHANGED: it stays the default and the full-regression
# gate; this lane is the focused-loop candidate. Rollback:
# make support-so-clean (removes build_support_so/ entirely; nothing else
# references it).
# ============================================================================
SUPPORT_SO_DIR = build_support_so
SUPPORT_SO_PIC = $(patsubst $(SRCDIR)/%.cpp,$(SUPPORT_SO_DIR)/objects/%.o,$(CORE_SOURCES))
SUPPORT_SO_QJS_PIC = $(patsubst $(QUICKJS_DIR)/%.c,$(SUPPORT_SO_DIR)/objects/quickjs/%.o,$(QUICKJS_SOURCES))
SUPPORT_SO_THUNK_PIC = $(SUPPORT_SO_DIR)/objects/jni/native_thunk.o
SUPPORT_SO_LIB = $(SUPPORT_SO_DIR)/libminiandroid_runtime.so
SUPPORT_SO_TEST_EXES = $(addprefix $(SUPPORT_SO_DIR)/tests/,$(SUPPORT_SO_TESTS))

# PIC objects mirror the production per-TU contracts (same CXXFLAGS,
# INCLUDES, JSON_INCLUDE — only -fPIC added), so codegen is the production
# codegen modulo PIC addressing. Config stamps are prerequisites (never on
# the command line): a compiler/flag change recompiles the PIC tree too.
$(SUPPORT_SO_PIC): $(SUPPORT_SO_DIR)/objects/%.o: $(SRCDIR)/%.cpp $(CXX_CONF_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fPIC $(INCLUDES) $(JSON_INCLUDE) -c -o $@ $<

$(SUPPORT_SO_QJS_PIC): $(SUPPORT_SO_DIR)/objects/quickjs/%.o: $(QUICKJS_DIR)/%.c $(QJS_CONF_STAMP)
	@mkdir -p $(dir $@)
	gcc $(QUICKJS_CFLAGS) -fPIC -I$(QUICKJS_DIR) -c -o $@ $<

$(SUPPORT_SO_THUNK_PIC): $(SRCDIR)/jni/native_thunk.S
	@mkdir -p $(dir $@)
	gcc -fPIC -c -o $@ $<

# The .so carries the system libs as DT_NEEDED so a test executable needs
# NOTHING but its own TU + this library at link time.
# M61+M62: the heavy TUs (M61: execution_engine/application_runtime/
# webview_engine; M62: the fourteen next-tier objects) mirror their
# production -g0 contract in the PIC lane (the lane's law: same per-TU
# contracts as production, only -fPIC added) — the shared .so carried the
# same debug mass. M62 unifies M61's three EXPLICIT rules into the same
# target-specific-CXXFLAGS mechanism used for the fourteen: ONE rule (the
# static pattern rule above) builds every PIC object, eliminating M61's
# 'overriding recipe' warnings. Command equivalence: the old explicit
# rules appended '-g0' before '-fPIC'; the unified form appends it after
# CXXFLAGS — independent flags, byte-identical object (verified
# sha256-equal on rebuild; evidence/i790/m62/logs/pic_g0_unify_*).
PIC_G0_TUS = runtime/execution_engine runtime/application_runtime \
	webview/webview_engine
$(foreach tu,$(PIC_G0_TUS) $(M62_G0_TUS),$(eval $(SUPPORT_SO_DIR)/objects/$(tu).o: CXXFLAGS += -g0))

$(SUPPORT_SO_LIB): $(SUPPORT_SO_PIC) $(SUPPORT_SO_QJS_PIC) $(SUPPORT_SO_THUNK_PIC) $(LINK_CONF_STAMP)
	@mkdir -p $(SUPPORT_SO_DIR)
	$(CXX) -shared -o $@ $(SUPPORT_SO_PIC) $(SUPPORT_SO_QJS_PIC) $(SUPPORT_SO_THUNK_PIC) \
		-Wl,-soname,libminiandroid_runtime.so -Wl,-rpath,'$$ORIGIN' $(LIBS) $(FONTS_LIBS)

# Test exes: own TU + the shared runtime. $ORIGIN/.. from tests/ resolves
# the .so next to it. Inputs named explicitly (never $^) so stamps can
# never leak onto the link line. $(LIBS) $(FONTS_LIBS) stay on the line:
# a test TU may call a system symbol DIRECTLY (mutf8_string_pool_test ->
# adler32 in libz) and the linker does not resolve such direct calls from
# the .so's transitive DT_NEEDED set ("DSO missing from command line").
$(SUPPORT_SO_DIR)/tests/%: $(TESTDIR)/%.cpp $(SUPPORT_SO_LIB) $(LINK_CONF_STAMP)
	@mkdir -p $(SUPPORT_SO_DIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -o $@ $< \
		-L$(SUPPORT_SO_DIR) -lminiandroid_runtime -Wl,-rpath,'$$ORIGIN/..' $(LIBS) $(FONTS_LIBS)

-include $(SUPPORT_SO_PIC:.o=.d)
-include $(SUPPORT_SO_QJS_PIC:.o=.d)
-include $(SUPPORT_SO_TEST_EXES:=.d)

.PHONY: support-so support-so-test support-so-build-tests support-so-clean
support-so: $(SUPPORT_SO_LIB)
support-so-test: $(SUPPORT_SO_LIB) $(SUPPORT_SO_TEST_EXES)
	@set -e; failed=0; total=0; \
	for t in $(SUPPORT_SO_TESTS); do \
		exe="$(SUPPORT_SO_DIR)/tests/$$t"; total=$$((total+1)); \
		if MINIANDROID_VERSION_HEADER="$(BUILDDIR)/generated/miniandroid_version.h" \
			LD_LIBRARY_PATH=$(SUPPORT_SO_DIR) timeout $(TEST_TIMEOUT) ./"$$exe" \
			> "$(SUPPORT_SO_DIR)/tests/$$t.log" 2>&1; then \
			echo "[PASS] $$t"; \
		else \
			rc=$$?; echo "[FAIL] $$t (rc=$$rc)"; failed=$$((failed+1)); \
		fi; \
	done; \
	echo "SUPPORT-SO SUMMARY: total=$$total passed=$$((total-failed)) failed=$$failed"; \
	test $$failed -eq 0
# I790 M60 (#790): BUILD-ONLY companion for the focused driver. Builds the
# shared Runtime + ONLY the test executables named in SUPPORT_SO_TESTS --
# no batch execution, no per-test logs (dev.py --link-mode support-so runs
# each test individually with live output). The test list comes from the
# REAL focused-selector result (dev.py test affected), never a hard-coded
# list here. With an empty list this degenerates to `support-so` itself.
support-so-build-tests: $(SUPPORT_SO_LIB) $(SUPPORT_SO_TEST_EXES)
support-so-clean:
	rm -rf $(SUPPORT_SO_DIR)

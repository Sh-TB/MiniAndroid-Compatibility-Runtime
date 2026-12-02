#!/bin/bash
# r4_recover2.sh — one-shot: recover the lane (r100_recover steps 1-6b) +
# re-apply the F-NEW-703 restoration (verbatim from the r4 audit context) +
# build + gates (s703/s647/f714) + the three interactive confirmation
# journeys (main / config / toggle) producing the confirmation frames.
set -uo pipefail
W=/home/z/my-project/render100
A=/home/z/my-project/upload/x_full/cpu-stats-full-evidence
M=/home/z/my-project
S=$M/scripts
ASSETS=$M/download/render100_assets
APK_SHA=56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543
ARSC_SHA16=6e11f97a1ef88d0b

echo "== [1] clone campaign base from main repo"
rm -rf "$W"
git clone --quiet "$M" "$W"
cd "$W"
git checkout --quiet -b render100-lane-r3
n=0
for f in $(git -C "$M" status --porcelain | awk '{print $2}'); do
  [ -f "$M/$f" ] && mkdir -p "$W/$(dirname "$f")" && cp "$M/$f" "$W/$f" && n=$((n+1)) || true
done
echo "   copied $n dirty base files"
git add -A && git commit -qm "RENDER-100 recovery base: main worktree C10/C11 state"
git -C "$W" rev-parse --short HEAD

echo "== [2] apply 34 lane-final sources"
cd "$W"
python3 - << 'PYEOF'
import shutil, os
A = '/home/z/my-project/upload/x_full/cpu-stats-full-evidence'
n = 0
for fn in os.listdir(f'{A}/sources'):
    rel = fn.replace('__', '/')
    if os.path.isfile(rel):
        shutil.copy2(f'{A}/sources/{fn}', rel)
        n += 1
assert n == 34, f'expected 34 lane files, applied {n}'
print(f'   lane sources applied: {n}')
PYEOF

echo "== [3-6b] r100_recover steps 3..6b (archive laws + assets)"
# reuse the surviving recovery script's edit blocks verbatim by sourcing
# the same python heredocs — extracted below exactly as in r100_recover.sh
bash /dev/stdin << 'RECOVER_STEPS'
set -uo pipefail
cd /home/z/my-project/render100
A=/home/z/my-project/upload/x_full/cpu-stats-full-evidence
ASSETS=/home/z/my-project/download/render100_assets
APK_SHA=56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543
ARSC_SHA16=6e11f97a1ef88d0b
W=/home/z/my-project/render100

# ---- step 3: android_core RCL snapshot law ----
python3 /home/z/my-project/scripts/r4c_extract_and_run.py '[3/8]'

# ---- step 4: impl.h accessor + app_runtime G1 arm ----
python3 /home/z/my-project/scripts/r4c_extract_and_run.py '[4/8]'

# ---- step 5: s647 test ----
cp "$A/tests-scripts/s647_cpustats_runtime_law_test.cpp" miniandroid/tests/s647_cpustats_runtime_law_test.cpp
sed -i 's/Storage::PathCategory::SYSFS_VIRTUAL/Storage::PathCategory::SYSFS/g' miniandroid/tests/s647_cpustats_runtime_law_test.cpp
echo "   s647 adapted"

# ---- step 6: pinned assets ----
mkdir -p "$ASSETS" /tmp/r100_assets
[ -f "$ASSETS/cpustats_26.apk" ] || curl -sL -o "$ASSETS/cpustats_26.apk" "https://f-droid.org/repo/jp.takke.cpustats_26.apk"
got_apk=$(sha256sum "$ASSETS/cpustats_26.apk" | cut -d' ' -f1)
[ "$got_apk" = "$APK_SHA" ] || { echo "APK SHA MISMATCH: $got_apk"; exit 1; }
cp "$ASSETS/cpustats_26.apk" /tmp/cpustats_26.apk
echo "   APK verified"
[ -f "$ASSETS/platform-26_r02.zip" ] || curl -sL -o "$ASSETS/platform-26_r02.zip" "https://dl.google.com/android/repository/platform-26_r02.zip"
python3 - << PYEOF
import zipfile, hashlib, os
z = zipfile.ZipFile('$ASSETS/platform-26_r02.zip')
j = zipfile.ZipFile(z.open('android-8.0.0/android.jar'))
d = j.read('resources.arsc')
got = hashlib.sha256(d).hexdigest()[:16]
assert got == '$ARSC_SHA16', f'arsc sha16 {got}'
os.makedirs('$W/miniandroid/framework_res', exist_ok=True)
n = 0
for info in j.infolist():
    if info.filename == 'resources.arsc' or info.filename.startswith('res/'):
        j.extract(info, '$W/miniandroid/framework_res')
        n += 1
print(f'   framework_res: arsc {got} verified, {n} entries')
PYEOF

# ---- step 6b: data_root materializer ----
python3 /home/z/my-project/scripts/r4c_extract_and_run.py '[6b/8]'
RECOVER_STEPS
echo "   steps 3-6b rc=$?"

echo "== [F] F-NEW-703 restoration (verbatim from the r4 audit context)"
python3 - << 'PYEOF703'
import os
W = '/home/z/my-project/render100'

# (1) the law header
hdr = '''// F-NEW-703 (R3, #599): the compound-toggle law — shared classification.
// AOSP CompoundButton family: CompoundButton and its subclasses (Switch,
// CheckBox, RadioButton, ToggleButton) plus the parallel checked-text face
// (CheckedTextView). The engine's click dispatch records COMPOUND_TOGGLE
// only for this family; plain Buttons/TextViews/ViewGroups never claim
// compound state (s703: claim-over-row / Button class default / no
// over-claiming). Name-contains matching so custom subclasses
// (Lcom/x/MySwitch;) inherit the family law.
#ifndef MINIANDROID_COMPOUND_TOGGLE_LAW_H
#define MINIANDROID_COMPOUND_TOGGLE_LAW_H

#include <string>

namespace miniandroid {
namespace dalvik {

inline bool is_compound_button_class(const std::string& cls) {
    static const char* kFamily[] = {"Switch;", "CheckBox;", "RadioButton;",
                                    "ToggleButton;", "CompoundButton;",
                                    "CheckedTextView;"};
    for (const char* m : kFamily)
        if (cls.find(m) != std::string::npos) return true;
    return false;
}

}  // namespace dalvik
}  // namespace miniandroid

#endif  // MINIANDROID_COMPOUND_TOGGLE_LAW_H
'''
os.makedirs(f'{W}/miniandroid/src/dex', exist_ok=True)
open(f'{W}/miniandroid/src/dex/compound_toggle_law.h', 'w').write(hdr)

# (2) invoke.cpp: include + dispatch_checked_changed + dispatch_click receipt
p = f'{W}/miniandroid/src/dex/dalvik_engine_invoke.cpp'
src = open(p).read()
a1 = '#include "dalvik_engine_impl.h"\n#include "dex_parser.h"'
assert a1 in src
src = src.replace(a1, '#include "dalvik_engine_impl.h"\n#include "compound_toggle_law.h"  // F-NEW-703: the compound-toggle family law\n#include "dex_parser.h"', 1)

a2 = '''// R-NEW-431: CompoundButton.onCheckedChanged(buttonView, isChecked).
void DalvikExecutionEngine::dispatch_checked_changed(uint32_t view_id,
                                                     bool checked) {
    if (shadow_registry_ == nullptr) return;
    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (view_shadow == nullptr) return;
    const auto* node = view_shadow->find_node(view_id);
    if (node == nullptr || node->checked_listener_id == 0) return;
    std::string lcls;
    if (HeapObject* lo = heap_.get(node->checked_listener_id)) lcls = lo->class_descriptor;
    if (lcls.empty()) return;
    std::vector<DalvikValue> args{
        DalvikValue::make_object(view_id, node->class_desc),
        DalvikValue::make_bool(checked)};
    DalvikValue ret = DalvikValue::make_void();
    DalvikExecutionResult res;
    try_recursive_invoke(s130_norm_cls(lcls), "onCheckedChanged", args, ret, res);
    std::cerr << "[UI-EVENT] event=CHECKED_CHANGED view=" << view_id
              << " checked=" << (checked ? "true" : "false")
              << " result=DISPATCHED" << std::endl;
}'''
assert a2 in src, 'dispatch_checked_changed not found'
n2 = '''// R-NEW-431: CompoundButton.onCheckedChanged(buttonView, isChecked).
// F-NEW-703 (R3, #599): the receipt records the state change even when no
// DEX OnCheckedChangedListener is registered (the CPU Stats SwitchPreference
// face flips checked state with listener==0) — result=STATE_ONLY. The DEX
// dispatch itself stays gated on the listener exactly as before.
void DalvikExecutionEngine::dispatch_checked_changed(uint32_t view_id,
                                                     bool checked) {
    if (shadow_registry_ == nullptr) return;
    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (view_shadow == nullptr) return;
    const auto* node = view_shadow->find_node(view_id);
    if (node == nullptr) return;
    bool dispatched = false;
    if (node->checked_listener_id != 0) {
        std::string lcls;
        if (HeapObject* lo = heap_.get(node->checked_listener_id))
            lcls = lo->class_descriptor;
        if (!lcls.empty()) {
            std::vector<DalvikValue> args{
                DalvikValue::make_object(view_id, node->class_desc),
                DalvikValue::make_bool(checked)};
            DalvikValue ret = DalvikValue::make_void();
            DalvikExecutionResult res;
            try_recursive_invoke(s130_norm_cls(lcls), "onCheckedChanged", args,
                                 ret, res);
            dispatched = true;
        }
    }
    std::cerr << "[UI-EVENT] event=CHECKED_CHANGED view=" << view_id
              << " checked=" << (checked ? "true" : "false")
              << " result=" << (dispatched ? "DISPATCHED" : "STATE_ONLY")
              << std::endl;
}'''
src = src.replace(a2, n2, 1)

a3 = '''    const auto* node = view_shadow->find_node(view_object_id);
    if (node == nullptr) {
        std::cerr << "[EXP060-CLICK] view_id=" << view_object_id
                  << " not found in ViewShadow" << std::endl;
        return false;
    }
    // S109 WEBVIEW-ENGINE: taps on WebView-family nodes route into the REAL'''
assert a3 in src, 'dispatch_click node block not found'
n3 = '''    const auto* node = view_shadow->find_node(view_object_id);
    if (node == nullptr) {
        std::cerr << "[EXP060-CLICK] view_id=" << view_object_id
                  << " not found in ViewShadow" << std::endl;
        return false;
    }
    // F-NEW-703 (R3, #599): the compound-toggle receipt — claim-over-row.
    // When the click dispatch lands on a CompoundButton-family node, the
    // compound child is the claimer (over its row) and the engine records
    // the toggle exactly ONCE — the row never emits its own toggle receipt
    // (no over-claiming). Receipt-only: the dispatch below is untouched
    // (render-neutral, re-proven by the golden wall).
    if (miniandroid::dalvik::is_compound_button_class(node->class_desc)) {
        std::cerr << "[UI-EVENT] event=COMPOUND_TOGGLE view=" << view_object_id
                  << " class=" << node->class_desc
                  << " checked=" << (node->checked ? "true" : "false")
                  << std::endl;
    }
    // S109 WEBVIEW-ENGINE: taps on WebView-family nodes route into the REAL'''
src = src.replace(a3, n3, 1)
open(p, 'w').write(src)
print('   invoke.cpp: include + STATE_ONLY receipt + COMPOUND_TOGGLE receipt')

# (3) android_shadows.h: include + handles_class family gate
p = f'{W}/miniandroid/src/framework/android_shadows.h'
src = open(p).read()
b1 = '#include "adapter_scrap_bin.h"  // F-S231-A: RecycleBin scrap contract (re-export)'
assert b1 in src
src = src.replace(b1, b1 + '\n#include "../dex/compound_toggle_law.h"  // F-NEW-703: the compound-toggle family law', 1)
b2 = '''        if (class_name.find("Landroid/") == 0 ||
            class_name.find("Ljava/") == 0 ||
            class_name.find("Ldalvik/") == 0 ||  // R-NEW-133 (CONT-137): dalvik.* is core Android runtime — InMemoryDexClassLoader.<init> was claimed by this catch-all (bogus view node) and the real ctor never reached the engine law
            class_name.find("Lkotlin/") == 0 ||
            class_name.find("Lcom/google/") == 0 ||
            class_name.find("Landroidx/") == 0) {
            // Standard framework class — let other shadows handle it.
            return false;
        }'''
assert b2 in src, 'handles_class catch-all not found'
g2 = '''        // F-NEW-703 (R3, #599): the CompoundButton family claims through the
        // ViewShadow (claim-over-row law, s703) — Switch/CheckBox/RadioButton/
        // ToggleButton/CompoundButton/CheckedTextView receivers must reach
        // the setChecked/toggle/isChecked arms; previously they fell through
        // the "standard framework class" gate below and every compound state
        // arm was dead for them. Name-contains so custom subclasses
        // (Lcom/x/MySwitch;) inherit the law.
        if (miniandroid::dalvik::is_compound_button_class(class_name)) {
            return true;
        }
''' + b2
src = src.replace(b2, g2, 1)
open(p, 'w').write(src)
print('   android_shadows.h: family gate applied')
PYEOF703
echo "   703 src rc=$?"

# (4) s703 test (with the corrected check-3 assertions)
cat > "$W/miniandroid/tests/s703_compound_toggle_law_test.cpp" << 'S703EOF'
// s703_compound_toggle_law_test — F-NEW-703 (R3, #599): the compound-toggle
// law on the production dispatch path, three checks:
//   claim_over_row     — a CompoundButton-family child owns the compound
//                        state over its row: the checked_hook fires with the
//                        CHILD id exactly once per real state change, the
//                        row's state is never touched, and the engine's
//                        CHECKED_CHANGED receipt records STATE_ONLY when no
//                        DEX OnCheckedChangedListener is registered (the
//                        CPU Stats SwitchPreference face).
//   button_class_default — the Button class default: Button/TextView/
//                        ViewGroup are NOT the compound family (no
//                        COMPOUND_TOGGLE receipt can fire for them) and are
//                        born unchecked (ViewNode.checked default false).
//   no_over_claiming   — the change gate: setChecked with the same value
//                        fires NOTHING (AOSP: no broadcast without a state
//                        change), so one toggle = one receipt = one claim;
//                        the row can never over-claim the compound state.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/compound_toggle_law.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
namespace flw = miniandroid::framework;
namespace dlk = miniandroid::dalvik;
using flw::CallResult;
using flw::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    miniandroid::dalvik::ApiCallTrace::Status st =
        miniandroid::dalvik::ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

template <typename F>
static std::string capture_cerr(F&& fn) {
    std::ostringstream ss;
    auto* old = std::cerr.rdbuf(ss.rdbuf());
    fn();
    std::cerr.rdbuf(old);
    return ss.str();
}

int main() {
    std::cout << "== s703_compound_toggle_law ==\n";

    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto& heap = engine.get_heap_public();
    auto* vs = registry.find_as<flw::ViewShadow>();

    const uint32_t A = 0xA0001, B = 0xA0002;
    auto* row = vs->get_or_create_node(A, "Landroid/widget/LinearLayout;");
    auto* sw = vs->get_or_create_node(B, "Landroid/widget/Switch;");
    row->children.push_back(B);
    sw->parent_id = A;

    {
        std::vector<std::pair<uint32_t, bool>> events;
        vs->checked_hook = [&](uint32_t vid, bool c) {
            events.push_back({vid, c});
        };
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/widget/Switch;", "setChecked",
                         {DalvikValue::make_object(B, "Landroid/widget/Switch;"),
                          DalvikValue::make_bool(true)},
                         out);
        bool child_claims = ok && events.size() == 1 &&
                            events[0].first == B && events[0].second == true;
        bool row_untouched = row->checked == false && sw->checked == true;
        std::string log = capture_cerr([&] {
            engine.dispatch_checked_changed(B, true);
        });
        bool receipt = log.find("event=CHECKED_CHANGED") != std::string::npos &&
                       log.find("result=STATE_ONLY") != std::string::npos &&
                       log.find("checked=true") != std::string::npos;
        record("claim_over_row", child_claims && row_untouched && receipt,
               "hook fired once with the CHILD id, row state untouched, "
               "CHECKED_CHANGED STATE_ONLY receipt");
    }

    {
        bool family_true =
            dlk::is_compound_button_class("Landroid/widget/Switch;") &&
            dlk::is_compound_button_class("Landroid/widget/CheckBox;") &&
            dlk::is_compound_button_class("Landroid/widget/RadioButton;") &&
            dlk::is_compound_button_class("Landroid/widget/ToggleButton;") &&
            dlk::is_compound_button_class("Landroid/widget/CompoundButton;") &&
            dlk::is_compound_button_class("Landroid/widget/CheckedTextView;") &&
            dlk::is_compound_button_class("Lcom/example/MySwitch;");
        bool non_compound_false =
            !dlk::is_compound_button_class("Landroid/widget/Button;") &&
            !dlk::is_compound_button_class("Landroid/widget/TextView;") &&
            !dlk::is_compound_button_class("Landroid/widget/LinearLayout;") &&
            !dlk::is_compound_button_class("Landroid/widget/ListView;");
        auto* btn = vs->get_or_create_node(0xA0003,
                                           "Landroid/widget/Button;");
        bool born_unchecked = btn->checked == false;
        record("button_class_default", family_true && non_compound_false &&
                                           born_unchecked,
               "compound family classified; Button/TextView/ViewGroup never "
               "claim compound state; Button born unchecked");
    }

    {
        std::vector<std::pair<uint32_t, bool>> events;
        vs->checked_hook = [&](uint32_t vid, bool c) {
            events.push_back({vid, c});
        };
        DalvikValue out;
        bridge(engine, "Landroid/widget/Switch;", "setChecked",
               {DalvikValue::make_object(B, "Landroid/widget/Switch;"),
                DalvikValue::make_bool(true)},
               out);
        size_t after_noop = events.size();
        bridge(engine, "Landroid/widget/Switch;", "setChecked",
               {DalvikValue::make_object(B, "Landroid/widget/Switch;"),
                DalvikValue::make_bool(false)},
               out);
        bool one_per_change = after_noop == 0 && events.size() == 1 &&
                              events[0] == std::make_pair(B, false);
        bool row_cannot_claim =
            !dlk::is_compound_button_class(row->class_desc);
        bool all_child_routed = true;
        for (auto& e : events) all_child_routed = all_child_routed && e.first == B;
        record("no_over_claiming",
               one_per_change && row_cannot_claim && all_child_routed,
               "same-value setChecked fired nothing; one receipt per state "
               "change, all routed to the child, never the row");
    }

    std::cout << "s703: " << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}
S703EOF
echo "   s703 test written"

# (5) Makefile registration
sed -i 's/\ts647_cpustats_runtime_law_test \\/\ts647_cpustats_runtime_law_test \\\n\ts703_compound_toggle_law_test \\/' "$W/miniandroid/Makefile"
grep -c "s703_compound_toggle_law_test" "$W/miniandroid/Makefile"

echo "== [7] full build (make -j2)"
cd "$W/miniandroid"
make -j2 all > "$S/r4c_build.log" 2>&1
rc=$?
echo "   BUILD_RC=$rc (binary $(sha256sum build/miniandroid 2>/dev/null | cut -c1-16))"
[ $rc -ne 0 ] && exit 1

echo "== [8] gates: s703 + s647 + f714"
make build/tests/s703_compound_toggle_law_test build/tests/s647_cpustats_runtime_law_test build/tests/f714_measurespec_law_test >> "$S/r4c_build.log" 2>&1
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s703_compound_toggle_law_test > "$S/r4c_s703.log" 2>&1 || true
tail -1 "$S/r4c_s703.log"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s647_cpustats_runtime_law_test > "$S/r4c_s647.log" 2>&1 || true
tail -1 "$S/r4c_s647.log"
env timeout 60 ./build/tests/f714_measurespec_law_test > "$S/r4c_f714.log" 2>&1 || true
tail -1 "$S/r4c_f714.log"

echo "== [9] confirmation journeys (main / config / toggle)"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
STORE=/tmp/ma_store_r4c
rm -rf "$STORE"
./build/miniandroid install --data-root "$STORE" /tmp/cpustats_26.apk > /dev/null 2>&1
echo "   install rc=$?"

# main journey (3 repeats for determinism)
for i in 1 2 3; do
  rm -rf /tmp/r4c_main_$i
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o /tmp/r4c_main_$i --package jp.takke.cpustats \
    --max-seconds 150 --frames 4 --frame-delay 300 > "$S/r4c_main_$i.log" 2>&1
  echo "   main$i rc=$? f003=$(sha256sum /tmp/r4c_main_$i/frames/frame_003.png 2>/dev/null | cut -c1-16) uncaught=$(grep -ci 'uncaught exception' "$S/r4c_main_$i.log" || true)"
done

# config journey (settings screen only)
rm -rf /tmp/r4c_config
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_config --package jp.takke.cpustats \
  --max-seconds 150 --frames 3 --frame-delay 300 \
  --tap 940,74 > "$S/r4c_config.log" 2>&1
echo "   config rc=$? f002=$(sha256sum /tmp/r4c_config/frames/frame_002.png 2>/dev/null | cut -c1-16)"

# toggle journey (settings → On Boot switch → 8 frames)
rm -rf /tmp/r4c_toggle
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_toggle --package jp.takke.cpustats \
  --max-seconds 150 --frames 8 --frame-delay 300 \
  --tap 940,74 --tap 940,299 > "$S/r4c_toggle.log" 2>&1
echo "   toggle rc=$? receipts: CC=$(grep -c 'event=CHECKED_CHANGED' "$S/r4c_toggle.log" || true) CT=$(grep -c 'event=COMPOUND_TOGGLE' "$S/r4c_toggle.log" || true) target=$(grep -oE 'DOWN \(940,299\) target=[0-9]+' "$S/r4c_toggle.log" | head -1)"
for f in /tmp/r4c_toggle/frames/frame_00*.png; do echo "   $(basename $f) $(sha256sum $f | cut -c1-16)"; done
PREFS=$STORE/data/data/jp.takke.cpustats/shared_prefs/jp.takke.cpustats_preferences.xml
echo "   pref: $(grep -oE 'name="[Ss]tart[Oo]n[Bb]oot" value="[a-z]*"' "$PREFS" 2>/dev/null | head -1)"

# restart lane (persisted face)
rm -rf /tmp/r4c_restart
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_restart --package jp.takke.cpustats \
  --max-seconds 150 --frames 6 --frame-delay 300 \
  --tap 940,74 > "$S/r4c_restart.log" 2>&1
echo "   restart rc=$? last=$(ls /tmp/r4c_restart/frames/frame_*.png 2>/dev/null | tail -1 | xargs -r sha256sum | cut -c1-16)"
echo "== PIPELINE COMPLETE"

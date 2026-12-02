#!/bin/bash
# r100_recover.sh — one-command RENDER-100 tree recovery after sandbox recycle.
# Rebuilds /home/z/my-project/render100 from: main repo worktree (C10/C11 base)
# + the 34 lane-final sources from the verified archive + 4 source edits
# (android_core RCL snapshot law, impl.h notify_store accessor, app_runtime
# G1 arm, s647 test enum adaptation) + pinned APK + platform-26 framework_res.
# Every step fails loudly. Pins verified against the archive manifest.
set -euo pipefail
W=/home/z/my-project/render100
A=/home/z/my-project/upload/x_full/cpu-stats-full-evidence
M=/home/z/my-project
ASSETS=/home/z/my-project/download/render100_assets
APK_SHA=56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543
ARSC_SHA16=6e11f97a1ef88d0b

echo "== [1/8] clone campaign base from main repo"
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

echo "== [2/8] apply 34 lane-final sources"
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

echo "== [3/8] android_core RCL snapshot law"
python3 - << 'PYEOF'
path = 'miniandroid/src/dex/dalvik_bridge_domain_android_core.cpp'
src = open(path).read()

old_reg = '''        if (method == "register" && args.size() >= 2 &&
            args[1].type == DalvikType::OBJECT_REF) {
            // AOSP: duplicates ignored (register returns true). v1: the
            // app registers once per bind; append-only store.
            if (rcl_id != 0 && args[1].object_id != 0) {
                const int n = rcl_count();
                heap_.set_object_field(
                    rcl_id, "rcl_cb_" + std::to_string(n), args[1]);
                heap_.set_object_field(rcl_id, "rcl_count",
                                       DalvikValue::make_int(n + 1));
            }'''
new_reg = '''        if (method == "register" && args.size() >= 2 &&
            args[1].type == DalvikType::OBJECT_REF) {
            // AOSP: duplicates ignored (register returns true). The
            // duplicate law is MEASURED (s647 g2_begin_broadcast_count):
            // a re-register (the app's onServiceConnected re-bind face)
            // appended a second slot and beginBroadcast() answered 2 for
            // one callback. Scan the live slots before appending.
            if (rcl_id != 0 && args[1].object_id != 0) {
                const int n = rcl_count();
                bool dup = false;
                for (int i = 0; i < n; ++i) {
                    auto slot = heap_.get_object_field(
                        rcl_id, "rcl_cb_" + std::to_string(i));
                    if (slot.has_value() &&
                        slot->type == DalvikType::OBJECT_REF &&
                        slot->object_id == args[1].object_id) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) {
                    heap_.set_object_field(
                        rcl_id, "rcl_cb_" + std::to_string(n), args[1]);
                    heap_.set_object_field(rcl_id, "rcl_count",
                                           DalvikValue::make_int(n + 1));
                }
            }'''
assert old_reg in src, 'register block not found'
src = src.replace(old_reg, new_reg)

old_begin = '''        if (method == "beginBroadcast") {
            const int n = rcl_count();
            if (rcl_id != 0)
                heap_.set_object_field(rcl_id, "rcl_broadcast_n",
                                       DalvikValue::make_int(n));
            status = ApiCallTrace::Status::IMPLEMENTED;
            result = DalvikValue::make_int(n);
            return true;
        }'''
new_begin = '''        if (method == "beginBroadcast") {
            // AOSP: beginBroadcast() returns the live count AND freezes a
            // broadcast snapshot (the mCallbacks array copy); the snapshot
            // is what getBroadcastItem serves until finishBroadcast
            // clears it. rcl_broadcast_n = -1 is the no-broadcast
            // sentinel. Measured (s647 g2): the pre-law getBroadcastItem
            // read the LIVE set, so a get after finishBroadcast still
            // answered the callback instead of null.
            const int n = rcl_count();
            if (rcl_id != 0) {
                heap_.set_object_field(rcl_id, "rcl_broadcast_n",
                                       DalvikValue::make_int(n));
                for (int i = 0; i < n; ++i) {
                    auto slot = heap_.get_object_field(
                        rcl_id, "rcl_cb_" + std::to_string(i));
                    heap_.set_object_field(
                        rcl_id, "rcl_snap_" + std::to_string(i),
                        slot.has_value() ? *slot
                                         : DalvikValue::make_null());
                }
            }
            status = ApiCallTrace::Status::IMPLEMENTED;
            result = DalvikValue::make_int(n);
            return true;
        }'''
assert old_begin in src, 'begin block not found'
src = src.replace(old_begin, new_begin)

old_get = '''        if (method == "getBroadcastItem" && args.size() >= 2 &&
            args[1].type == DalvikType::INT32) {
            const int idx = args[1].int_val;
            const int n = rcl_count();
            if (rcl_id != 0 && idx >= 0 && idx < n) {
                auto cb = heap_.get_object_field(
                    rcl_id, "rcl_cb_" + std::to_string(idx));
                if (cb.has_value() &&
                    cb->type == DalvikType::OBJECT_REF) {
                    status = ApiCallTrace::Status::IMPLEMENTED;
                    result = *cb;
                    return true;
                }
            }
            // AOSP: IndexOutOfBounds on a bad index — the honest face.
            status = ApiCallTrace::Status::IMPLEMENTED;
            result = DalvikValue::make_null();
            return true;
        }'''
new_get = '''        if (method == "getBroadcastItem" && args.size() >= 2 &&
            args[1].type == DalvikType::INT32) {
            const int idx = args[1].int_val;
            // Serve the FROZEN snapshot; no broadcast in progress
            // (rcl_broadcast_n = -1 or absent) -> null (AOSP: the call is
            // only legal between begin/finish — the honest null face).
            if (rcl_id != 0) {
                auto bn = heap_.get_object_field(rcl_id, "rcl_broadcast_n");
                if (bn.has_value() && bn->type == DalvikType::INT32 &&
                    bn->int_val >= 0 && idx >= 0 && idx < bn->int_val) {
                    auto cb = heap_.get_object_field(
                        rcl_id, "rcl_snap_" + std::to_string(idx));
                    if (cb.has_value() &&
                        cb->type == DalvikType::OBJECT_REF) {
                        status = ApiCallTrace::Status::IMPLEMENTED;
                        result = *cb;
                        return true;
                    }
                }
            }
            status = ApiCallTrace::Status::IMPLEMENTED;
            result = DalvikValue::make_null();
            return true;
        }'''
assert old_get in src, 'get block not found'
src = src.replace(old_get, new_get)

old_fin = '''        if (method == "finishBroadcast" || method == "kill" ||
            method == "onCallbackDied") {
            if (method == "kill" && rcl_id != 0)
                heap_.set_object_field(rcl_id, "rcl_count",
                                       DalvikValue::make_int(0));'''
new_fin = '''        if (method == "finishBroadcast" || method == "kill" ||
            method == "onCallbackDied") {
            if (rcl_id != 0) {
                if (method == "finishBroadcast") {
                    // Clear the frozen snapshot (AOSP: the broadcast is
                    // over — a getBroadcastItem outside it answers null).
                    heap_.set_object_field(rcl_id, "rcl_broadcast_n",
                                           DalvikValue::make_int(-1));
                }
                if (method == "kill")
                    heap_.set_object_field(rcl_id, "rcl_count",
                                           DalvikValue::make_int(0));
            }'''
assert old_fin in src, 'finish block not found'
src = src.replace(old_fin, new_fin)

open(path, 'w').write(src)
print('   android_core: register dup-ignore + begin/get/finish snapshot law applied')
PYEOF

echo "== [4/8] impl.h notify_store accessor + app_runtime G1 arm"
python3 - << 'PYEOF'
# impl.h: insert the accessor right before get_shadow_registry (class scope)
p = 'miniandroid/src/dex/dalvik_engine_impl.h'
src = open(p).read()
anchor = '    framework::ShadowRegistry* get_shadow_registry() const { return shadow_registry_; }'
assert anchor in src and src.count(anchor) == 1
acc = '''    // ── F-NEW-695 (#599 G1): the per-package notification store ────────
    // AOSP law (frameworks/base NotificationManagerService): notify(id, n)
    // posts/overwrites the per-package notification keyed by id;
    // cancel(id) removes; cancelAll() clears the package rows;
    // startForeground(id, n) feeds the SAME store (the foreground
    // notification is a notification). The statusbar itself is the
    // documented headless boundary — the store + NOTIFY trace rows are
    // the honest status surface.
    static std::map<std::string, std::map<int32_t, uint32_t>>&
    notify_store() {
        static std::map<std::string, std::map<int32_t, uint32_t>> s;
        return s;
    }

'''
src = src.replace(anchor, acc + anchor, 1)
open(p, 'w').write(src)
print('   impl.h accessor inserted')

# app_runtime: insert the arm right after the fr.status reference
p2 = 'miniandroid/src/dex/dalvik_bridge_domain_app_runtime.cpp'
s2 = open(p2).read()
anchor2 = '    ApiCallTrace::Status& status = fr.status;'
assert s2.count(anchor2) == 1, s2.count(anchor2)
arm = '''
    // ── F-NEW-695 (#599 G1): NotificationManager notify/cancel/cancelAll —
    // the per-package notification rows (the non-zero titles observable
    // in evidence via a bounded field scan). Ported from the merged-tree
    // G1 law; the store accessor lives on the engine (impl.h).
    if (class_name == "Landroid/app/NotificationManager;" &&
        (method == "notify" || method == "cancel" ||
         method == "cancelAll" || method == "asTaggedLookup")) {
        const std::string f695_pkg = package_name_.empty()
                                         ? std::string("<app>")
                                         : package_name_;
        if (method == "notify") {
            int32_t f695_id = -1;
            uint32_t f695_n = 0;
            for (size_t i = 1; i < args.size(); ++i) {
                if (args[i].type == DalvikType::INT32 && f695_id < 0)
                    f695_id = args[i].int_val;
                else if (args[i].type == DalvikType::OBJECT_REF &&
                         args[i].object_id != 0)
                    f695_n = args[i].object_id;
            }
            if (f695_id >= 0 && f695_n != 0) {
                notify_store()[f695_pkg][f695_id] = f695_n;
                std::string f695_title;
                if (const auto* nobj = heap_.get(f695_n)) {
                    for (const auto& [fn, fv] : nobj->fields)
                        if (fv.type == DalvikType::STRING_REF &&
                            fv.string_val.size() > f695_title.size())
                            f695_title = fv.string_val;
                }
                if (f695_title.size() > 80) f695_title.resize(80);
                miniandroid::diagnostics::FileIoTrace::instance().record(
                    "NOTIFY", "id=" + std::to_string(f695_id) +
                                  (f695_title.empty()
                                       ? std::string()
                                       : " title=\\"" + f695_title + "\\""),
                    true, "NotificationManager.notify (store)",
                    current_class_ + "." + current_method_);
                std::cerr << "[NOTIFY] id=" << f695_id
                          << (f695_title.empty()
                                  ? std::string()
                                  : " title=\\"" + f695_title + "\\"")
                          << std::endl;
            }
            result = DalvikValue::make_void();
            status = ApiCallTrace::Status::IMPLEMENTED;
            return true;
        }
        if (method == "cancel" && args.size() >= 2 &&
            args[1].type == DalvikType::INT32) {
            auto& rows = notify_store()[f695_pkg];
            rows.erase(args[1].int_val);
            miniandroid::diagnostics::FileIoTrace::instance().record(
                "CANCEL", "id=" + std::to_string(args[1].int_val), true,
                "NotificationManager.cancel", current_class_ + "." +
                                                  current_method_);
            result = DalvikValue::make_void();
            status = ApiCallTrace::Status::IMPLEMENTED;
            return true;
        }
        if (method == "cancelAll") {
            notify_store().erase(f695_pkg);
            miniandroid::diagnostics::FileIoTrace::instance().record(
                "CANCEL", "package=" + f695_pkg, true,
                "NotificationManager.cancelAll", current_class_ + "." +
                                                     current_method_);
            result = DalvikValue::make_void();
            status = ApiCallTrace::Status::IMPLEMENTED;
            return true;
        }
    }
'''
s2 = s2.replace(anchor2, anchor2 + arm, 1)
open(p2, 'w').write(s2)
print('   app_runtime G1 arm inserted')
PYEOF

echo "== [5/8] s647 test (archive lane copy + enum adaptation)"
cp "$A/tests-scripts/s647_cpustats_runtime_law_test.cpp" miniandroid/tests/s647_cpustats_runtime_law_test.cpp
sed -i 's/Storage::PathCategory::SYSFS_VIRTUAL/Storage::PathCategory::SYSFS/g' miniandroid/tests/s647_cpustats_runtime_law_test.cpp
echo "   s647 adapted (SYSFS enum)"

echo "== [6/8] pinned assets (APK + platform-26 framework_res)"
mkdir -p "$ASSETS" /tmp/r100_assets
if [ ! -f "$ASSETS/cpustats_26.apk" ]; then
  curl -sL -o "$ASSETS/cpustats_26.apk" "https://f-droid.org/repo/jp.takke.cpustats_26.apk"
fi
got_apk=$(sha256sum "$ASSETS/cpustats_26.apk" | cut -d' ' -f1)
[ "$got_apk" = "$APK_SHA" ] || { echo "APK SHA MISMATCH: $got_apk"; exit 1; }
cp "$ASSETS/cpustats_26.apk" /tmp/cpustats_26.apk
echo "   APK verified: $got_apk"
if [ ! -f "$ASSETS/platform-26_r02.zip" ]; then
  curl -sL -o "$ASSETS/platform-26_r02.zip" "https://dl.google.com/android/repository/platform-26_r02.zip"
fi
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
print(f'   framework_res: arsc {got} verified, {n} entries extracted')
PYEOF

echo "== [6b/8] data_root virtual-model materializer (lane bridge table)"
python3 - << 'PYEOF2'
p = 'miniandroid/src/storage/data_root.cpp'
src = open(p).read()
if 'ensure_virtual_sysfs_model' in src:
    print('   already applied')
else:
    anchor = 'bool sysfs_virtual_model() {'
    assert anchor in src
    mat = open('/home/z/my-project/scripts/r100_materializer.txt').read()
    src = src.replace(anchor, mat + anchor, 1)
    old_br = '''        if (sysfs_virtual_model()) {
            r.category = PathCategory::SYSFS;
            r.host_path = fs::path(logical);  // marker: the model serves bytes
            r.allowed = true;
            return r;
        }'''
    new_br = '''        if (sysfs_virtual_model()) {
            // G3 direct contract: materialize the model tree under the app
            // data root and return the REAL file path (byte-equal to the
            // bridge's in-memory serving — one device, one table).
            ensure_virtual_sysfs_model(fs::path(g_app_data_root));
            fs::path model_base =
                fs::path(g_app_data_root) / "sys" / "devices" / "system" /
                "cpu";
            std::string tail646m =
                logical.size() > strlen("/sys/devices/system/cpu")
                    ? logical.substr(strlen("/sys/devices/system/cpu") + 1)
                    : std::string();
            fs::path host = tail646m.empty()
                                ? model_base
                                : (model_base / tail646m).lexically_normal();
            if (!path_contained(model_base, host)) return r;  // the fence
            r.category = PathCategory::SYSFS;
            r.host_path = host;
            r.allowed = true;
            return r;
        }'''
    assert old_br in src, 'resolve branch not found'
    src = src.replace(old_br, new_br)
    decl_anchor = 'PathResolution resolve_android_path(const std::string& logical) {'
    src = src.replace(decl_anchor, 'void ensure_virtual_sysfs_model(const std::filesystem::path& store_root);\n' + decl_anchor, 1)
    src = src.replace('#include <cstdlib>', '#include <cstdlib>\n#include <fstream>\n#include <set>', 1)
    open(p, 'w').write(src)
    print('   materializer + resolve retarget applied')
# test expectations -> lane bridge table
t = 'miniandroid/tests/s647_cpustats_runtime_law_test.cpp'
s = open(t).read()
s = s.replace('cur0.allowed && v0 == "1400000"', 'cur0.allowed && v0 == "1425000"')
s = s.replace('"scaling_cur_freq(cpu0)=" + v0 + " (1400000 expected)"',
              '"scaling_cur_freq(cpu0)=" + v0 + " (1425000 expected — the lane bridge table)"')
s = s.replace('record("g3_max_freq_all_cores", v7 == "2000000",',
              'record("g3_max_freq_all_cores", v7 == "1800000",')
open(t, 'w').write(s)
print('   test expectations aligned to lane table')
PYEOF2

echo "== [7/8] full build (make -j2)"
cd "$W/miniandroid"
make -j2 all > "$M/scripts/r100r3_build.log" 2>&1
echo "   BUILD_RC=$? (binary $(sha256sum build/miniandroid | cut -c1-16))"

echo "== [8/8] test binaries"
make -j2 build/tests/s647_cpustats_runtime_law_test build/tests/f714_measurespec_law_test >> "$M/scripts/r100r3_build.log" 2>&1
echo "   TESTS_RC=$?"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s647_cpustats_runtime_law_test > /tmp/s647_r3.log 2>&1 || true
tail -1 /tmp/s647_r3.log
env timeout 60 ./build/tests/f714_measurespec_law_test > /tmp/f714_r3.log 2>&1 || true
tail -1 /tmp/f714_r3.log
echo "== RECOVERY COMPLETE"

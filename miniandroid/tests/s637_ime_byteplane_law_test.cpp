// S637/S638 — the IME-picker/clipboard-plane + flatbuffer-byte-plane law
// battery (#637, Simple Keyboard 5.4.9).
//
// Law references:
//   * F-SVC-USER: AOSP Context.USER_SERVICE = "user" → UserManager — the
//     never-null manager row (the F-C4-542 family); the missing row
//     Kotlin-cast-NPE'd App.onCreate live ("null cannot be cast to
//     non-null type android.os.UserManager").
//   * F-USERMGR: UserManager.isUserUnlocked() = true for the running
//     user of a booted device (AOSP UserManager).
//   * F-IME-LIST: InputMethodManager.getEnabledInputMethodList() NEVER
//     null — empty List when no IME is enabled (AOSP
//     InputMethodManager); showSoftInput/hideSoftInput answer false;
//     showInputMethodPicker void.
//   * F-BB-SHORT: ByteBuffer.getShort() — the 2-byte get, sign-extended.
//   * F-BB-INDEXED-GET: getInt(int)/getShort(int) read AT the index
//     WITHOUT advancing position (the flatbuffer generated-code idiom).
//   * F-BB-ARRAY: allocate(n) IS array-backed (a real byte[] of n);
//     array() answers it; hasArray() true; direct buffers answer
//     hasArray() false and array() throws UnsupportedOperationException.
//   * F-BB-ARRAY-READ: a wrap([B) buffer's content lives in the ARRAY —
//     get* reads consult the backing array and assemble per the
//     buffer's byte order (order(ByteOrder.X) records the OpenJDK
//     ordinal: BIG_ENDIAN 0, LITTLE_ENDIAN 1).
//   * F-SKIP-STREAM: InputStream.skip(J)J answers a WIDE long — a
//     non-wide return is truncated to 0 by move-result-wide (the
//     measured "Skip didn't move at least 1 byte forward" IOException).
//   * F-DIALOG-OUTSIDE-TAP: setCancelable/setCanceledOnTouchOutside
//     STORE the flag; route_outside_tap dismisses a cancelable dialog
//     when the tap lands outside its frame and consumes the gesture.
//
// Each CHECK names the law it guards.

#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/storage/data_root.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/dialog_shadow.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikType;
using dalvik::DalvikValue;
using dalvik::ApiCallTrace;
using framework::ShadowRegistry;

static bool val_true(const DalvikValue& v) {
    return (v.type == DalvikType::BOOLEAN && v.bool_val) ||
           (v.type == DalvikType::INT32 && v.int_val != 0);
}
static bool val_false(const DalvikValue& v) {
    return (v.type == DalvikType::BOOLEAN && !v.bool_val) ||
           (v.type == DalvikType::INT32 && v.int_val == 0);
}
static int g_checks = 0, g_fail = 0;
static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) {
        g_fail++;
        printf("  FAIL: %s\n", what);
    }
}

namespace {

struct Rig {
    DalvikExecutionEngine eng;
    ShadowRegistry reg;
    framework::DalvikHeapAdapter* hadap = nullptr;

    Rig() {
        auto& heap = eng.get_heap();
        hadap = new framework::DalvikHeapAdapter(&heap, &eng);
        reg.set_heap(hadap);
        eng.set_shadow_registry(&reg);
        // S638 F-DIALOG-OUTSIDE-TAP: the dialog subsystem needs its
        // shadow registered (the app boot path registers the full set;
        // the rig registers exactly what this battery exercises).
        reg.register_shadow<framework::DialogShadow>();
    }

    bool bridge(const std::string& cls, const std::string& m,
                const std::vector<DalvikValue>& args, DalvikValue& out) {
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        return eng.bridge_to_api(cls, m, args, out, st, 0);
    }
};

int bb_int_field(Rig& rig, uint32_t bb, const char* f) {
    auto v = rig.eng.get_heap().get_object_field(bb, f);
    return (v.has_value() && v->type == DalvikType::INT32) ? v->int_val : 0;
}

}  // namespace

int main() {
    printf("S637/S638 law battery (IME picker + flatbuffer byte plane)\n");

    // ── 1. F-SVC-USER: the "user" service row ─────────────────────────
    {
        Rig rig;
        // Context.getSystemService("user") via a Context-family receiver.
        uint32_t act = rig.eng.get_heap().allocate(
            "Lcom/t/TActivity;", 0, 0);
        DalvikValue out;
        check(rig.bridge("Lcom/t/TActivity;", "getSystemService",
                         {DalvikValue::make_object(act,
                                                   "Lcom/t/TActivity;"),
                          DalvikValue::make_string("user", 0)},
                         out),
              "F-SVC-USER: getSystemService(\"user\") served (never a null "
              "fall-through)");
        check(out.type == DalvikType::OBJECT_REF && out.object_id != 0,
              "F-SVC-USER: the UserManager manager object is non-null "
              "(the never-null row law)");
    }

    // ── 2. F-USERMGR: the UserManager law ─────────────────────────────
    {
        Rig rig;
        uint32_t um = rig.eng.get_heap().allocate(
            "Landroid/os/UserManager;", 0, 0);
        DalvikValue out;
        check(rig.bridge("Landroid/os/UserManager;", "isUserUnlocked",
                         {DalvikValue::make_object(um,
                                                   "Landroid/os/UserManager;")},
                         out),
              "F-USERMGR: isUserUnlocked served");
        check(val_true(out),
              "F-USERMGR: the running user is unlocked (true)");
        check(rig.bridge("Landroid/os/UserManager;", "isSystemUser",
                         {DalvikValue::make_object(um,
                                                   "Landroid/os/UserManager;")},
                         out),
              "F-USERMGR: isSystemUser served");
        check(val_false(out),
              "F-USERMGR: the app user is not the system user (false)");
    }

    // ── 3. F-IME-LIST: the picker plane ───────────────────────────────
    {
        Rig rig;
        uint32_t imm = rig.eng.get_heap().allocate(
            "Landroid/view/inputmethod/InputMethodManager;", 0, 0);
        DalvikValue out;
        check(rig.bridge(
                  "Landroid/view/inputmethod/InputMethodManager;",
                  "getEnabledInputMethodList",
                  {DalvikValue::make_object(
                      imm, "Landroid/view/inputmethod/"
                           "InputMethodManager;")},
                  out),
              "F-IME-LIST: getEnabledInputMethodList served");
        check(out.type == DalvikType::OBJECT_REF && out.object_id != 0,
              "F-IME-LIST: the enabled-IME List is NEVER null (empty when "
              "no IME enabled)");
        auto len = rig.eng.get_heap().get_object_field(out.object_id,
                                                       "__array_length__");
        check(len.has_value() && len->type == DalvikType::INT32 &&
                  len->int_val == 0,
              "F-IME-LIST: the virtual device's honest answer is the "
              "EMPTY list");
        check(rig.bridge(
                  "Landroid/view/inputmethod/InputMethodManager;",
                  "showSoftInput",
                  {DalvikValue::make_object(
                      imm, "Landroid/view/inputmethod/"
                           "InputMethodManager;"),
                   DalvikValue::make_int(0), DalvikValue::make_int(0)},
                  out),
              "F-IME-LIST: showSoftInput served");
        check(val_false(out),
              "F-IME-LIST: showSoftInput answers false (no bound IME)");
        check(rig.bridge(
                  "Landroid/view/inputmethod/InputMethodManager;",
                  "showInputMethodPicker",
                  {DalvikValue::make_object(
                      imm, "Landroid/view/inputmethod/"
                           "InputMethodManager;")},
                  out),
              "F-IME-LIST: showInputMethodPicker served (void)");
        check(rig.bridge(
                  "Landroid/view/inputmethod/InputMethodManager;",
                  "hideSoftInputFromWindow",
                  {DalvikValue::make_object(
                      imm, "Landroid/view/inputmethod/"
                           "InputMethodManager;"),
                   DalvikValue::make_int(0), DalvikValue::make_int(0)},
                  out),
              "F-IME-LIST: hideSoftInputFromWindow served");
        check(val_false(out),
              "F-IME-LIST: hideSoftInputFromWindow answers false");
    }

    // ── 4. F-BB-ARRAY + F-BB-ARRAY-READ + F-BB-SHORT + INDEXED ────────
    {
        Rig rig;
        auto& heap = rig.eng.get_heap();

        // allocate(8) — array-backed, born zero.
        DalvikValue out;
        check(rig.bridge("Ljava/nio/ByteBuffer;", "allocate",
                         {DalvikValue::make_int(8)}, out),
              "F-BB-ARRAY: allocate(8) served");
        check(out.type == DalvikType::OBJECT_REF,
              "F-BB-ARRAY: allocate answers a ByteBuffer object");
        uint32_t bb = out.object_id;
        auto arrf = heap.get_object_field(bb, "__bb_array__");
        check(arrf.has_value() && arrf->type == DalvikType::OBJECT_REF &&
                  arrf->object_id != 0,
              "F-BB-ARRAY: allocate() IS array-backed (the linked byte[])");
        auto alen = heap.get_object_field(arrf->object_id,
                                          "__array_length__");
        check(alen.has_value() && alen->type == DalvikType::INT32 &&
                  alen->int_val == 8,
              "F-BB-ARRAY: the backing array has the exact capacity");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "hasArray",
                         {DalvikValue::make_object(
                              bb, "Ljava/nio/ByteBuffer;")},
                         out),
              "F-BB-ARRAY: hasArray served");
        check(val_true(out),
              "F-BB-ARRAY: hasArray() true on the allocated buffer");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "array",
                         {DalvikValue::make_object(
                              bb, "Ljava/nio/ByteBuffer;")},
                         out),
              "F-BB-ARRAY: array() served");
        check(out.type == DalvikType::OBJECT_REF &&
                  out.object_id == arrf->object_id,
              "F-BB-ARRAY: array() answers the REAL backing array");

        // The allocateDirect buffer: hasArray false, array() UOE.
        check(rig.bridge("Ljava/nio/ByteBuffer;", "allocateDirect",
                         {DalvikValue::make_int(16)}, out),
              "F-BB-ARRAY: allocateDirect(16) served");
        uint32_t dbb = out.object_id;
        check(rig.bridge("Ljava/nio/ByteBuffer;", "hasArray",
                         {DalvikValue::make_object(
                              dbb, "Ljava/nio/ByteBuffer;")},
                         out),
              "F-BB-ARRAY: hasArray served (direct)");
        check(val_false(out),
              "F-BB-ARRAY: a direct buffer has NO accessible array "
              "(hasArray false)");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "array",
                         {DalvikValue::make_object(
                              dbb, "Ljava/nio/ByteBuffer;")},
                         out),
              "F-BB-ARRAY: array() served (direct → deferred UOE)");

        // wrap([B) + order(LITTLE_ENDIAN) + indexed getInt reads.
        uint32_t bytes = heap.allocate("[B", 0, 0);
        heap.set_object_field(bytes, "__array_length__",
                              DalvikValue::make_int(8));
        // 0x2A, 0x00, 0x00, 0x00 → LE int32 = 42; BIG int32 = 0x2A000000.
        heap.set_object_field(bytes, "array[0]", DalvikValue::make_byte(0x2A));
        heap.set_object_field(bytes, "array[1]", DalvikValue::make_byte(0x00));
        heap.set_object_field(bytes, "array[2]", DalvikValue::make_byte(0x00));
        heap.set_object_field(bytes, "array[3]", DalvikValue::make_byte(0x00));
        // 0x01, 0x02 → LE short = 0x0201 = 513; BIG short = 0x0102 = 258.
        heap.set_object_field(bytes, "array[4]", DalvikValue::make_byte(0x01));
        heap.set_object_field(bytes, "array[5]", DalvikValue::make_byte(0x02));

        check(rig.bridge("Ljava/nio/ByteBuffer;", "wrap",
                         {DalvikValue::make_object(bytes, "[B")}, out),
              "F-BB-ARRAY-READ: wrap([B) served");
        uint32_t wb = out.object_id;

        // The ByteOrder singletons carry the OpenJDK ordinals.
        uint32_t bo_le = heap.allocate("Ljava/nio/ByteOrder;", 0, 0);
        heap.set_object_field(bo_le, "ordinal", DalvikValue::make_int(1));
        check(rig.bridge("Ljava/nio/ByteBuffer;", "order",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_object(bo_le,
                                                   "Ljava/nio/ByteOrder;")},
                         out),
              "F-BB-ARRAY-READ: order(LITTLE_ENDIAN) served (returns this)");
        check(out.type == DalvikType::OBJECT_REF && out.object_id == wb,
              "F-BB-ARRAY-READ: order() returns this");
        check(bb_int_field(rig, wb, "__bb_order__") == 1,
              "F-BB-ARRAY-READ: the LITTLE_ENDIAN ordinal recorded (1)");

        // Indexed getInt(0) → 42 in LE, position NOT advanced.
        check(rig.bridge("Ljava/nio/ByteBuffer;", "getInt",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(0)},
                         out),
              "F-BB-INDEXED-GET: getInt(0) served");
        check(out.type == DalvikType::INT32 && out.int_val == 42,
              "F-BB-INDEXED-GET: LE indexed read answers the wrapped "
              "bytes (42)");
        check(bb_int_field(rig, wb, "__bb_pos__") == 0,
              "F-BB-INDEXED-GET: the indexed read does NOT advance "
              "position");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "getShort",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(4)},
                         out),
              "F-BB-SHORT: indexed getShort(4) served");
        check(out.type == DalvikType::INT32 && out.int_val == 513,
              "F-BB-SHORT: LE indexed getShort answers 0x0201 = 513");

        // order(BIG_ENDIAN) → BIG assembly.
        uint32_t bo_be = heap.allocate("Ljava/nio/ByteOrder;", 0, 0);
        heap.set_object_field(bo_be, "ordinal", DalvikValue::make_int(0));
        check(rig.bridge("Ljava/nio/ByteBuffer;", "order",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_object(bo_be,
                                                   "Ljava/nio/ByteOrder;")},
                         out),
              "F-BB-ARRAY-READ: order(BIG_ENDIAN) served");
        check(bb_int_field(rig, wb, "__bb_order__") == 0,
              "F-BB-ARRAY-READ: the BIG_ENDIAN ordinal recorded (0)");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "getShort",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(4)},
                         out),
              "F-BB-SHORT: BIG indexed getShort(4) served");
        check(out.type == DalvikType::INT32 && out.int_val == 258,
              "F-BB-SHORT: BIG indexed getShort answers 0x0102 = 258");

        // Sign extension: bytes 0xFF 0xFE → LE short 0xFEFF = -257.
        heap.set_object_field(bytes, "array[6]", DalvikValue::make_byte(-1));
        heap.set_object_field(bytes, "array[7]", DalvikValue::make_byte(-2));
        check(rig.bridge("Ljava/nio/ByteBuffer;", "order",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_object(bo_le,
                                                   "Ljava/nio/ByteOrder;")},
                         out),
              "F-BB-ARRAY-READ: order(LITTLE_ENDIAN) round 2 served");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "getShort",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(6)},
                         out),
              "F-BB-SHORT: negative-byte getShort served");
        check(out.type == DalvikType::INT32 && out.int_val == -257,
              "F-BB-SHORT: getShort sign-extends (0xFEFF → -257)");

        // Write-through: buf_byte_write mirrors into the backing array.
        // (put(0, 0x7F) via putInt is enough — the indexed putInt writes
        // at pos; use putShort after position(0).)
        check(rig.bridge("Ljava/nio/ByteBuffer;", "position",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(0)},
                         out),
              "F-BB-ARRAY-READ: position(0) setter served");
        check(rig.bridge("Ljava/nio/ByteBuffer;", "putShort",
                         {DalvikValue::make_object(wb,
                                                   "Ljava/nio/ByteBuffer;"),
                          DalvikValue::make_int(0x1234)},
                         out),
              "F-BB-ARRAY-READ: putShort served");
        auto b0 = heap.get_object_field(bytes, "array[0]");
        check(b0.has_value() &&
                  (b0->type == DalvikType::BYTE || b0->type == DalvikType::INT32) &&
                  ((b0->type == DalvikType::BYTE)
                       ? (b0->byte_val == 0x34)
                       : ((b0->int_val & 0xFF) == 0x34)),
              "F-BB-ARRAY-READ: put writes through to the backing array "
              "(LE byte 0x34 lands at [0])");
    }

    // ── 5. F-SKIP-STREAM: skip(J) answers a WIDE long ────────────────
    {
        Rig rig;
        // The (J)J contract test: call the bridge with an INT64 arg shape
        // and demand the answer be an INT64 (the move-result-wide law
        // zeroes every non-wide return — the live IOException root).
        uint32_t is = rig.eng.get_heap().allocate(
            "Ljava/io/InputStream;", 0, 0);
        DalvikValue out;
        // The receiver has NO registered asset → the honest 0 (a long).
        DalvikValue n;
        n.type = DalvikType::INT64;
        n.long_val = 4;
        check(rig.bridge("Ljava/io/InputStream;", "skip",
                         {DalvikValue::make_object(is,
                                                   "Ljava/io/InputStream;"),
                          n},
                         out),
              "F-SKIP-STREAM: skip(4) served");
        check(out.type == DalvikType::INT64,
              "F-SKIP-STREAM: skip answers a WIDE long (the (J)J "
              "descriptor law — an INT32 return is zeroed by "
              "move-result-wide)");
        check(out.long_val == 0,
              "F-SKIP-STREAM: the unregistered stream answers the honest "
              "0 (never an exception)");
    }

    // ── 6. F-DIALOG-OUTSIDE-TAP: the outside-touch cancel law ────────
    {
        Rig rig;
        auto* dsh = rig.reg.find_as<framework::DialogShadow>();
        check(dsh != nullptr, "F-DIALOG-OUTSIDE-TAP: the DialogShadow is "
                              "registered");
        if (dsh) {
            auto& wins = dsh->windows();
            wins.emplace_back();
            framework::DialogWindow& w = wins.back();
            w.decor_root_id = 700001;  // pretend a built decor
            w.showing = true;
            w.frame_left = 80; w.frame_top = 936;
            w.frame_w = 920; w.frame_h = 48;
            w.cancelable = true;
            w.cancel_on_touch_outside = true;
            // Inside the frame → R394 owns it, no dismissal.
            check(dsh->decor_root_at(540, 960) == 700001,
                  "F-DIALOG-OUTSIDE-TAP: the inside tap routes to the "
                  "decor (R394)");
            check(!dsh->route_outside_tap(540, 960),
                  "F-DIALOG-OUTSIDE-TAP: an INSIDE tap never cancels");
            // Outside → cancel + dismiss, gesture consumed.
            check(dsh->route_outside_tap(540, 1500),
                  "F-DIALOG-OUTSIDE-TAP: the OUTSIDE tap cancels the "
                  "cancelable dialog");
            check(!w.showing && w.dismissed,
                  "F-DIALOG-OUTSIDE-TAP: the window stopped showing "
                  "(cancel() law)");
            // A second outside tap: no showing window → false (flows to
            // the activity).
            check(!dsh->route_outside_tap(540, 1500),
                  "F-DIALOG-OUTSIDE-TAP: with no showing dialog the tap "
                  "flows to the activity");
            // A non-cancelable dialog does not cancel.
            wins.emplace_back();
            framework::DialogWindow& w2 = wins.back();
            w2.decor_root_id = 700002;
            w2.showing = true;
            w2.frame_left = 80; w2.frame_top = 936;
            w2.frame_w = 920; w2.frame_h = 48;
            w2.cancelable = false;
            w2.cancel_on_touch_outside = true;
            check(!dsh->route_outside_tap(540, 1500),
                  "F-DIALOG-OUTSIDE-TAP: setCancelable(false) blocks the "
                  "outside dismissal (the stored flag law)");
            check(w2.showing,
                  "F-DIALOG-OUTSIDE-TAP: the non-cancelable window keeps "
                  "showing");
        }
    }

    printf("S637/S638 battery: %d checks, %d failures\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}

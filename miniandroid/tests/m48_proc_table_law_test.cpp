// M48 PROC-TABLE LAW TEST — battery member #107 (M48: 107/107).
//
// WHY THIS TEST EXISTS (the F-884R recovery, #758): the per-pid /proc
// process-table channel (the S43 coder-06 tree's F-NEW-884) never merged
// into this lineage — on main File("/proc").listFiles() answered null
// (the jaredrummler AndroidProcesses scan foreach'd it and NPE'd at pc=16,
// ARR-LEN-NULL, the uncaught journey exception) and every per-pid open
// hit the PATH-LAW EACCES face ("/proc/1/stat (open failed: EACCES)",
// ServiceReader.read pc=663). The M48 law (F-NEW-884R, RE-DERIVED — the
// S43 tree is not in this repo's history) serves the SAME ONE synthetic
// table (F-NEW-818) through the DIRECT File/stream layer:
//   File("/proc")            → list()/listFiles() = the 8 table pids
//   File("/proc/<pid>")      → isDirectory true (table pids only)
//   FileReader("/proc/<pid>/{stat,statm,status,cmdline}") → the table row
//   File("/data/data/<app-pkg>") → exists true (stat-through-parent;
//     canRead FALSE — the F-NEW-375 foreign-read fence stands)
// All rows driven through the REAL bridge dispatch (bridge_to_api).
//
// Rows:
//   P1  File("/proc").listFiles() → non-null, length 8 (the pc=16 NPE
//       scenario removed — arraylength of a real array)
//   P2  every entry carries the FULL path "/proc/<pid>" and answers
//       isDirectory() true (the scan's directory gate)
//   P3  File("/proc/277").isDirectory() true; File("/proc/9999") false
//       (non-table pid keeps the absent face)
//   P4  FileReader("/proc/277/stat") opens + readLine serves the launcher3
//       row: "277 (com.android.launcher3) S 137 137 …" (tick 0)
//   P5  the stat row parses like the library: fields[0]=277,
//       fields[1]="(com.android.launcher3)", fields[40]="0" (policy —
//       SCHED_NORMAL → foreground, the AndroidAppProcess gate)
//   P6  FileReader("/proc/277/cmdline") → "com.android.launcher3" (the
//       getProcessName argv[0] face)
//   P7  FileReader("/proc/1/cmdline") → readLine null at once (the honest
//       kernel-thread EMPTY cmdline → the Stat comm fallback)
//   P8  FileReader("/proc/277/status") → the "Uid:" line 10277 (the
//       Status.getUid parse: split("\\s+")[0])
//   P9  File("/data/data/com.android.launcher3").exists() true +
//       canRead false; "/data/data/system_server" exists false (no dot —
//       not an app package); "/data/data/com.android.systemui" exists true
//   P10 the two channels agree: virtual_proc_snapshot("/proc/277/stat", 0)
//       (the su-shell/invoke channel) == the direct readLine row (P4) —
//       byte-for-byte, the ONE-table law

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << name;
    if (!passed && !detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out,
                   ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

// A File object with the given path field (the arms read the longest
// string field as the path).
static uint32_t make_file(DalvikExecutionEngine& e,
                          const std::string& path) {
    auto& heap = e.get_heap_public();
    uint32_t fid = heap.allocate("Ljava/io/File;", 0, 0);
    if (auto* fobj = heap.get(fid))
        fobj->fields["path"] = DalvikValue::make_string(path, 0);
    return fid;
}

static bool file_bool(DalvikExecutionEngine& e, uint32_t fid,
                      const std::string& method) {
    DalvikValue out;
    ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
    std::vector<DalvikValue> args{
        DalvikValue::make_object(fid, "Ljava/io/File;")};
    if (!bridge(e, "Ljava/io/File;", method, args, out, st))
        return false;
    if (out.type == DalvikType::BOOLEAN) return out.bool_val;
    if (out.type == DalvikType::INT32) return out.int_val != 0;
    return false;
}

// FileReader(String path) → BufferedReader → readLine (the exact
// ProcFile.readFile chain the library drives).
static std::string read_first_line(DalvikExecutionEngine& e,
                                   const std::string& path,
                                   bool* opened) {
    auto& heap = e.get_heap_public();
    uint32_t fr = heap.allocate("Ljava/io/FileReader;", 0, 0);
    DalvikValue out;
    ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
    {
        std::vector<DalvikValue> args{
            DalvikValue::make_object(fr, "Ljava/io/FileReader;"),
            DalvikValue::make_string(path, 0)};
        bool ok = bridge(e, "Ljava/io/FileReader;", "<init>", args, out, st);
        if (opened) *opened = ok;
        if (!ok) return "<OPEN-THREW>";  // the FNF path throws deferred
    }
    uint32_t br = heap.allocate("Ljava/io/BufferedReader;", 0, 0);
    {
        std::vector<DalvikValue> args{
            DalvikValue::make_object(br, "Ljava/io/BufferedReader;"),
            DalvikValue::make_object(fr, "Ljava/io/FileReader;")};
        bridge(e, "Ljava/io/BufferedReader;", "<init>", args, out, st);
    }
    std::vector<DalvikValue> args{
        DalvikValue::make_object(br, "Ljava/io/BufferedReader;")};
    if (!bridge(e, "Ljava/io/BufferedReader;", "readLine", args, out, st))
        return "<BRIDGE-MISS>";
    if (out.type == DalvikType::NULL_REF) return "";
    if (out.type != DalvikType::STRING_REF)
        return "<NOT-STRING type=" + std::to_string((int)out.type) + ">";
    return (std::string)out.string_val;
}

int main() {
    std::cout << "── M48: the F-884R per-pid /proc process-table laws (#758)\n";

    DalvikExecutionEngine engine;
    auto& heap = engine.get_heap_public();

    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter =
        std::make_unique<flw::DalvikHeapAdapter>(&heap, &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);

    // P1 — File("/proc").listFiles(): non-null, 8 entries (the scan NPE
    // face removed: arraylength of a REAL array).
    uint32_t f884_root = make_file(engine, "/proc");
    {
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
        std::vector<DalvikValue> args{
            DalvikValue::make_object(f884_root, "Ljava/io/File;")};
        bool handled =
            bridge(engine, "Ljava/io/File;", "listFiles", args, out, st);
        bool non_null = handled && out.type == DalvikType::OBJECT_REF &&
                        out.object_id != 0;
        int32_t n = -1;
        if (non_null) {
            auto len = heap.get_object_field(out.object_id,
                                             "__array_length__");
            if (len.has_value() && len->type == DalvikType::INT32)
                n = len->int_val;
        }
        record("P1 File(\"/proc\").listFiles() → File[8] (the pc=16 NPE "
               "removed)",
               non_null && n == 8,
               "handled=" + std::to_string(handled) +
                   " n=" + std::to_string(n));
        // P2 — every entry: full path "/proc/<pid>" + isDirectory true.
        bool all_ok = non_null && n == 8;
        std::string first_path;
        for (int i = 0; all_ok && i < n; ++i) {
            auto el = heap.get_object_field(out.object_id,
                                            "array[" + std::to_string(i) + "]");
            if (!el.has_value() || el->type != DalvikType::OBJECT_REF) {
                all_ok = false;
                break;
            }
            const auto* fobj = heap.get(el->object_id);
            std::string p;
            if (fobj) {
                for (const auto& [fn, fv] : fobj->fields)
                    if (fv.type == DalvikType::STRING_REF &&
                        fv.string_val.size() > p.size())
                        p = fv.string_val;
            }
            if (i == 0) first_path = p;
            if (p.rfind("/proc/", 0) != 0) all_ok = false;
            if (!file_bool(engine, el->object_id, "isDirectory"))
                all_ok = false;
        }
        record("P2 entries carry \"/proc/<pid>\" + isDirectory() true",
               all_ok, "first entry path=\"" + first_path + "\"");
    }

    // P3 — the table gate: 277 is a table pid, 9999 is not.
    {
        bool dir277 = file_bool(engine, make_file(engine, "/proc/277"),
                                "isDirectory");
        bool dir9999 = file_bool(engine, make_file(engine, "/proc/9999"),
                                 "isDirectory");
        bool exists_root =
            file_bool(engine, make_file(engine, "/proc"), "exists");
        record("P3 isDirectory(/proc/277)=true, (/proc/9999)=false, "
               "exists(/proc)=true",
               dir277 && !dir9999 && exists_root,
               "277=" + std::to_string(dir277) +
                   " 9999=" + std::to_string(dir9999) +
                   " root=" + std::to_string(exists_root));
    }

    // P4/P5 — the per-pid stat direct open + the library's field parse.
    {
        bool opened = false;
        std::string row = read_first_line(engine, "/proc/277/stat", &opened);
        const std::string want_head = "277 (com.android.launcher3) S 137 137";
        record("P4 FileReader(\"/proc/277/stat\") opens; readLine serves the "
               "launcher3 row",
               opened && row.rfind(want_head, 0) == 0,
               "row=\"" + row.substr(0, 64) + "\"");
        // fields[0]=pid, fields[1]=(comm), fields[40]=policy.
        std::vector<std::string> fields;
        {
            std::string cur;
            for (char c : row) {
                if (c == ' ') { fields.push_back(cur); cur.clear(); }
                else cur += c;
            }
            if (!cur.empty()) fields.push_back(cur);
        }
        bool parse_ok = fields.size() > 41 && fields[0] == "277" &&
                        fields[1] == "(com.android.launcher3)" &&
                        fields[40] == "0";
        record("P5 the row parses: fields[0]=277, fields[1]=(comm), "
               "fields[40]=0 (SCHED_NORMAL → foreground)",
               parse_ok,
               "nfields=" + std::to_string(fields.size()) +
                   " f0=\"" + (fields.empty() ? "" : fields[0]) + "\"" +
                   " f1=\"" + (fields.size() > 1 ? fields[1] : "") + "\"" +
                   " f40=\"" + (fields.size() > 40 ? fields[40] : "") + "\"");
    }

    // P6 — the app-process cmdline (argv[0]).
    {
        bool opened = false;
        std::string name =
            read_first_line(engine, "/proc/277/cmdline", &opened);
        record("P6 FileReader(\"/proc/277/cmdline\") → "
               "\"com.android.launcher3\"",
               opened && name == "com.android.launcher3",
               "got \"" + name + "\"");
    }

    // P7 — the kernel-thread cmdline: EMPTY (readLine answers null at
    // once — getProcessName falls back to the Stat comm).
    {
        bool opened = false;
        std::string line = read_first_line(engine, "/proc/1/cmdline", &opened);
        record("P7 FileReader(\"/proc/1/cmdline\") → EOF at once (the "
               "kernel-thread empty cmdline)",
               opened && line.empty(), "got \"" + line + "\"");
    }

    // P8 — the status Uid line (Status.getUid: getValue("Uid") split
    // "\\s+"[0]).
    {
        bool opened = false;
        // readLine advances per call on the SAME stream — read the whole
        // file through repeated opens is awkward; instead open once and
        // walk lines with fresh BufferedReader? The bridge arm keeps one
        // line index per STREAM id, so drive a chain and pull lines in
        // order through one BufferedReader.
        auto& hp = engine.get_heap_public();
        uint32_t fr = hp.allocate("Ljava/io/FileReader;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
        {
            std::vector<DalvikValue> args{
                DalvikValue::make_object(fr, "Ljava/io/FileReader;"),
                DalvikValue::make_string("/proc/277/status", 0)};
            bridge(engine, "Ljava/io/FileReader;", "<init>", args, out, st);
        }
        uint32_t br = hp.allocate("Ljava/io/BufferedReader;", 0, 0);
        {
            std::vector<DalvikValue> args{
                DalvikValue::make_object(br, "Ljava/io/BufferedReader;"),
                DalvikValue::make_object(fr, "Ljava/io/FileReader;")};
            bridge(engine, "Ljava/io/BufferedReader;", "<init>", args, out,
                   st);
        }
        std::string uid_line, name_line;
        for (int ln = 0; ln < 12; ++ln) {
            std::vector<DalvikValue> args{
                DalvikValue::make_object(br, "Ljava/io/BufferedReader;")};
            if (!bridge(engine, "Ljava/io/BufferedReader;", "readLine", args,
                        out, st) ||
                out.type == DalvikType::NULL_REF)
                break;
            std::string line = (std::string)out.string_val;
            if (ln == 0) name_line = line;
            if (line.rfind("Uid:", 0) == 0) { uid_line = line; break; }
        }
        bool opened2 = true;
        (void)opened2;
        record("P8 /proc/277/status → Name line + \"Uid:\\t10277\\t…\"",
               name_line == "Name:\tcom.android.launcher3" &&
                   uid_line ==
                       "Uid:\t10277\t10277\t10277\t10277",
               "name=\"" + name_line + "\" uid=\"" + uid_line + "\"");
    }

    // P9 — the /data/data stat-through-parent law.
    {
        bool ex_launcher = file_bool(
            engine, make_file(engine, "/data/data/com.android.launcher3"),
            "exists");
        bool cr_launcher = file_bool(
            engine, make_file(engine, "/data/data/com.android.launcher3"),
            "canRead");
        bool ex_sysuid = file_bool(
            engine, make_file(engine, "/data/data/com.android.systemui"),
            "exists");
        bool ex_sysserver = file_bool(
            engine, make_file(engine, "/data/data/system_server"), "exists");
        record("P9 /data/data/<app-pkg> exists=true canRead=false; "
               "system_server (no dot) exists=false",
               ex_launcher && !cr_launcher && ex_sysuid && !ex_sysserver,
               "launcher=" + std::to_string(ex_launcher) +
                   " canRead=" + std::to_string(cr_launcher) +
                   " systemui=" + std::to_string(ex_sysuid) +
                   " system_server=" + std::to_string(ex_sysserver));
    }

    // P10 — the ONE-table law: the shell channel (virtual_proc_snapshot)
    // and the direct channel (readLine) agree byte-for-byte. The direct
    // open's tick counter: P4 stat (0), P6 cmdline (1), P7 cmdline (2),
    // P8 status (3), this row's stat (4) → the 5th open carries tick 4.
    {
        std::string snap =
            engine.virtual_proc_snapshot("/proc/277/stat", 0);
        // strip the trailing newline the snapshot appends.
        if (!snap.empty() && snap.back() == '\n') snap.pop_back();
        bool opened = false;
        std::string direct =
            read_first_line(engine, "/proc/277/stat", &opened);
        std::string snap_now =
            engine.virtual_proc_snapshot("/proc/277/stat", 4);
        if (!snap_now.empty() && snap_now.back() == '\n')
            snap_now.pop_back();
        record("P10 snapshot(0) head == \"277 (com.android.launcher3) S "
               "137 137\"",
               snap.rfind("277 (com.android.launcher3) S 137 137", 0) == 0,
               "snap=\"" + snap.substr(0, 48) + "\"");
        record("P10b the 5th direct open == snapshot(tick=4) byte-for-byte",
               opened && snap_now == direct,
               "snap_now=\"" + snap_now.substr(0, 48) + "\" direct=\"" +
                   direct.substr(0, 48) + "\"");
    }

    // P11 — the membership oracle (the open-time FNF decision).
    {
        bool t277 = DalvikExecutionEngine::virtual_proc_table_pid(277);
        bool t9999 = DalvikExecutionEngine::virtual_proc_table_pid(9999);
        bool t1 = DalvikExecutionEngine::virtual_proc_table_pid(1);
        record("P11 virtual_proc_table_pid: 277/1 true, 9999 false",
               t277 && t1 && !t9999,
               "277=" + std::to_string(t277) +
                   " 1=" + std::to_string(t1) +
                   " 9999=" + std::to_string(t9999));
    }

    std::cout << (g_fail == 0 ? "── M48 law test: ALL PASS"
                              : "── M48 law test: FAILURES")
              << " (" << g_pass << "/" << (g_pass + g_fail) << ")\n";
    return g_fail == 0 ? 0 : 1;
}

// sqlite_shadow.cpp — M3 F-ROOM-CHAIN implementation (REAL sqlite3 backend).
// See sqlite_shadow.h for the law block.
#include "sqlite_shadow.h"
#include "shadow_allocator.h"  // S13 split: heap_-> field/element access

#include <sqlite3.h>

#include "../diagnostics/file_io_trace.h"  // #371 PHASE B6 (ST-10): sqlite-op provenance rows
#include "../dex/dalvik_engine_types.h"          // TRAIN-59 (S144): the ContentValues flat mirror (CvFlat + snapshot) for the SQLiteDatabase.update arm
#include "data_root.h"                     // F-C4-588 (W10): resolve_android_path for absolute DB names

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <sys/stat.h>

namespace fs = std::filesystem;

namespace miniandroid { namespace storage {

std::string DatabaseShadow::databases_dir_ = "runtime/data";

void DatabaseShadow::set_databases_dir(const std::string& dir) {
    databases_dir_ = dir;
}

const std::string& DatabaseShadow::databases_dir() { return databases_dir_; }

// ─────────────────────────────────────────────────────────────────────────
// Class claims: exact framework descriptors only (no catch-all). The
// receiver object may be an APP subclass (e.g. Room's obfuscated helper
// Lh/f extends SQLiteOpenHelper) — dispatch reaches us because the INVOKE
// declared class is the framework descriptor (invoke-super / inherited
// virtual) or because the engine's ancestry pass tries the parent.
// ─────────────────────────────────────────────────────────────────────────
bool DatabaseShadow::handles_class(const std::string& class_name) const {
    return class_name == "Landroid/database/sqlite/SQLiteOpenHelper;" ||
           class_name == "Landroid/database/sqlite/SQLiteDatabase;" ||
           class_name == "Landroid/database/sqlite/SQLiteStatement;" ||
           class_name == "Landroid/database/sqlite/SQLiteProgram;" ||
           class_name == "Landroid/database/sqlite/SQLiteCursor;" ||
           class_name == "Landroid/database/sqlite/SQLiteClosable;" ||
           class_name == "Landroid/database/Cursor;" ||
           class_name == "Landroid/database/sqlite/SQLiteQueryBuilder;";
}

std::vector<std::string> DatabaseShadow::implemented_methods() const {
    return {
        "SQLiteOpenHelper.<init>", "getWritableDatabase", "getReadableDatabase",
        "getDatabaseName", "close", "setWriteAheadLoggingEnabled",
        "execSQL", "delete", "update", "beginTransaction", "beginTransactionNonExclusive",
        "beginTransactionWithListener", "beginTransactionWithListenerExclusive",
        "beginTransactionWithListenerNonExclusive", "beginTransactionWithListenerReadOnly",
        "beginTransactionReadOnly", "clearBindings",
        "setTransactionSuccessful", "endTransaction", "inTransaction",
        "isOpen", "getPath", "getVersion", "setVersion", "compileStatement",
        "rawQueryWithFactory", "rawQuery", "setMaxSqlCacheSize",
        "SQLiteQueryBuilder.setTables", "SQLiteQueryBuilder.appendWhere",
        "SQLiteQueryBuilder.query",
        "bindLong", "bindString", "bindNull", "bindDouble",
        "executeInsert", "executeUpdateDelete", "execute",
        "getCount", "getColumnCount", "getColumnIndex", "getColumnNames",
        "getColumnIndexOrThrow", "getColumnName",
        "moveToFirst", "moveToNext", "moveToPosition",
        "moveToLast", "moveToPrevious", "getPosition",
        "isBeforeFirst", "isAfterLast", "isFirst", "isLast", "isClosed",
        "getType", "getInt", "getLong", "getShort", "getDouble", "getFloat",
        "getString", "isNull",
    };
}

// ─────────────────────────────────────────────────────────────────────────
// state lookup helpers
// ─────────────────────────────────────────────────────────────────────────
DatabaseShadow::HelperState* DatabaseShadow::helper_of(uint32_t oid) {
    auto it = helpers_.find(oid);
    return it == helpers_.end() ? nullptr : &it->second;
}
DatabaseShadow::DbState* DatabaseShadow::db_of(uint32_t oid) {
    auto it = dbs_.find(oid);
    return it == dbs_.end() ? nullptr : &it->second;
}
DatabaseShadow::StmtState* DatabaseShadow::stmt_of(uint32_t oid) {
    auto it = stmts_.find(oid);
    return it == stmts_.end() ? nullptr : &it->second;
}
DatabaseShadow::CursorState* DatabaseShadow::cursor_of(uint32_t oid) {
    auto it = cursors_.find(oid);
    return it == cursors_.end() ? nullptr : &it->second;
}
sqlite3* DatabaseShadow::sqlite_of(uint32_t db_oid) {
    DbState* s = db_of(db_oid);
    return s ? s->db : nullptr;
}

size_t DatabaseShadow::active_connections() const { return dbs_.size(); }
size_t DatabaseShadow::open_cursors() const { return cursors_.size(); }

bool DatabaseShadow::has_pending_lifecycle(uint32_t helper_oid) const {
    auto it = helpers_.find(helper_oid);
    return it != helpers_.end() &&
           (it->second.pending_create || it->second.pending_upgrade);
}

bool DatabaseShadow::consume_pending_create(uint32_t helper_oid) {
    HelperState* h = helper_of(helper_oid);
    if (!h || !h->pending_create) return false;
    h->pending_create = false;
    return true;
}

bool DatabaseShadow::consume_pending_upgrade(uint32_t helper_oid,
                                             int64_t& old_version,
                                             int64_t& new_version) {
    HelperState* h = helper_of(helper_oid);
    if (!h || !h->pending_upgrade) return false;
    h->pending_upgrade = false;
    old_version = h->upgrade_from;
    new_version = h->version;
    return true;
}

// ── F-C4-597 (W11): onOpen — the third lifecycle callback AOSP always
// delivers after onCreate/onUpgrade (SQLiteOpenHelper.getDatabaseLocked:
// db.isOpen()… onCreate(db) → onUpgrade(db,…) → onOpen(db), and onOpen
// fires on EVERY fresh open even when neither create nor upgrade ran).
bool DatabaseShadow::consume_pending_open(uint32_t helper_oid) {
    HelperState* h = helper_of(helper_oid);
    if (!h || !h->pending_open) return false;
    h->pending_open = false;
    return true;
}

void DatabaseShadow::notify_lifecycle_callbacks_done(uint32_t helper_oid) {
    HelperState* h = helper_of(helper_oid);
    if (!h) return;
    sqlite3* raw = h->db_oid ? sqlite_of(h->db_oid) : nullptr;
    if (raw) {
        std::string pragma = "PRAGMA user_version = " + std::to_string(h->version) + ";";
        char* err = nullptr;
        if (sqlite3_exec(raw, pragma.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] user_version persist failed: "
                      << (err ? err : "?") << std::endl;
            if (err) sqlite3_free(err);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────
// open path — ART law: non-null db, onCreate/onUpgrade flagging
// ─────────────────────────────────────────────────────────────────────────
// ── F-C4-588 (W10, 4APP4 Coder-4) — ANDROID-ABSOLUTE-PATH DATABASE law ──
// AOSP/Room law (androidx.sqlite.db.framework.FrameworkSQLiteOpenHelper-
// Factory + SupportSQLiteOpenHelper.Configuration.name doc): a database
// NAME may be an absolute path — "If it's an absolute path, that path is
// used" (Room passes WorkDatabasePathHelper's /data/data/<pkg>/no_backup/…
// spelling straight through; Context.getDatabasePath is NOT consulted).
// Live-proven root (Tusky v33.1 census, the 4272-exception family): the
// helper recorded db_name="/data/data/com.keylesspalace.tusky/no_backup/
// androidx.work.workdb" — `fs::path(dir) / name` with an ABSOLUTE rhs
// REPLACES the dir, so sqlite3_open_v2 was handed the ANDROID-VIRTUAL path
// on the HOST → rc=14 SQLITE_CANTOPEN ×N → getWritableDatabase not_handled
// → Room's FrameworkSQLiteDatabase wrapper built over null → every query
// NPE'd at rawQueryWithFactory. Fix: absolute names resolve through the
// ONE canonical logical-path mapper (data_root resolve_android_path —
// owner-fenced, /data/data|/data/user/0|/data/user_de/0 aware), parent
// directories are created (AOSP ContextImpl ensures the dir family), and
// the open targets the HOST path. Relative names keep the databases_dir_
// law unchanged.
static bool f588_resolve_db_path(const std::string& name, std::string& out_host_path) {
    if (name.empty() || name[0] != '/') return false;
    Storage::PathResolution pr = Storage::resolve_android_path(name);
    if (!pr.allowed || pr.host_path.empty()) {
        std::cerr << "[F-C4-588] DENIED absolute db name \"" << name
                  << "\" (outside the Android app namespace)" << std::endl;
        return false;
    }
    std::error_code ec;
    fs::create_directories(pr.host_path.parent_path(), ec);
    out_host_path = pr.host_path.string();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────
// F-NEW-944 (M49 Wave-3): THE ANDROID SQLITE COLLATIONS LAW. AOSP's
// bundled sqlite (external/sqlite/android/sqlite3_android.c +
// SQLiteConnection.register_localized_collators) registers extra
// collations on EVERY connection: UNICODE (sorts by Unicode code point
// value), PHONEBOOK, and the per-locale LOCALIZED. Apps' ORDER BY ...
// COLLATE UNICODE clauses (fossify notes live evidence: "SELECT * FROM
// notes ORDER BY title COLLATE UNICODE ASC") fail on a stock sqlite3
// with "no such collation sequence: UNICODE" — the failed rawQuery
// answered null and the Kotlin checkNotNull NPE'd (Le4/j;.d pc=23, the
// launch-killing exception). Code-point order over UTF-8 bytes IS byte
// order (UTF-8 preserves code-point ordering), so a byte-compare
// comparator is the honest UNICODE subset; PHONEBOOK/LOCALIZED answer
// the same deterministic order (a full ICU build is out of scope for
// the deterministic runtime — loud-logged, never silent).
// ─────────────────────────────────────────────────────────────────────────
static void register_android_collations_f944(sqlite3* raw) {
    if (raw == nullptr) return;
    auto f944_cmp = [](void*, int n1, const void* v1, int n2,
                       const void* v2) -> int {
        const auto* a = static_cast<const unsigned char*>(v1);
        const auto* b = static_cast<const unsigned char*>(v2);
        const int n = n1 < n2 ? n1 : n2;
        for (int i = 0; i < n; ++i)
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return n1 == n2 ? 0 : (n1 < n2 ? -1 : 1);
    };
    int f944_rc = 0;
    f944_rc += sqlite3_create_collation(raw, "UNICODE", SQLITE_UTF8,
                                        nullptr, f944_cmp);
    f944_rc += sqlite3_create_collation(raw, "PHONEBOOK", SQLITE_UTF8,
                                        nullptr, f944_cmp);
    f944_rc += sqlite3_create_collation(raw, "LOCALIZED", SQLITE_UTF8,
                                        nullptr, f944_cmp);
    if (f944_rc != SQLITE_OK) {
        std::cerr << "[F944-COLLATION] register rc=" << f944_rc
                  << " (Android collations PARTIAL — queries using them"
                     " may still fail loudly)"
                  << std::endl;
    } else {
        std::cerr << "[F944-COLLATION] UNICODE/PHONEBOOK/LOCALIZED "
                     "registered (Android collations law)"
                  << std::endl;
    }
}

framework::CallResult DatabaseShadow::open_helper_database(uint32_t helper_oid,
                                                           const std::string&) {
    HelperState* h = helper_of(helper_oid);
    if (!h) return framework::CallResult::not_handled();

    // Already opened for this helper → same object every call (identity law).
    if (h->db_oid && db_of(h->db_oid) && db_of(h->db_oid)->db) {
        return framework::CallResult::handled_object(
            h->db_oid, "Landroid/database/sqlite/SQLiteDatabase;");
    }

    DbState st;
    // AUDIT-C7 (2026-11-23): a RELATIVE db name went to sqlite3_open_v2 as
    // (databases_dir / name) with NO containment check — the F-NEW-375 law
    // fenced absolute paths but this second consumer was forgotten, so
    // "openOrCreateDatabase(\"../../x\")" walked out of the sandbox.
    // Law: resolve, normalize, and require the result to stay INSIDE the
    // databases dir (a legal "sub/name.db" stays; "../escape" DENIES to
    // :memory: — never a silent host-path open).
    auto contained_db_path = [&](const std::string& rel, std::string& out)
        -> bool {
        fs::path dir(databases_dir_);
        fs::path joined = (dir / rel).lexically_normal();
        auto d_it = dir.begin();
        auto j_it = joined.begin();
        fs::path d_acc, j_acc;
        while (d_it != dir.end()) {
            if (j_it == joined.end() || *d_it != *j_it) return false;
            d_acc /= *d_it;
            j_acc /= *j_it;
            ++d_it;
            ++j_it;
        }
        out = joined.string();
        return true;
    };
    if (h->db_name.empty() || h->db_name == ":memory:") {
        st.path = ":memory:";
    } else if (f588_resolve_db_path(h->db_name, st.path)) {
        std::cerr << "[F-C4-588] helper absolute-path db \"" << h->db_name
                  << "\" -> " << st.path << std::endl;
    } else if (contained_db_path(h->db_name, st.path)) {
        std::error_code ec;
        fs::create_directories(fs::path(st.path).parent_path(), ec);
    } else {
        std::cerr << "[AUDIT-C7] sandbox-escape db name DENIED: \""
                  << h->db_name << "\" -> :memory:" << std::endl;
        st.path = ":memory:";
        h->db_name = ":memory:";
    }

    sqlite3* raw = nullptr;
    int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
    int rc = h->db_name.empty() || h->db_name == ":memory:"
                 ? sqlite3_open_v2(":memory:", &raw, flags, nullptr)
                 : sqlite3_open_v2(st.path.c_str(), &raw, flags, nullptr);
    // #371 PHASE B6 (ST-10): sqlite-op provenance row — the ONE databases_dir
    // authority + real open result (AOSP SQLiteDatabase.openOrCreateDatabase).
    miniandroid::diagnostics::FileIoTrace::instance().record(
        "SQLITE-OPEN", st.path, rc == SQLITE_OK,
        "db=" + h->db_name + (h->wal_requested ? " wal=requested" : ""),
        "SQLiteOpenHelper");
    if (rc != SQLITE_OK) {
        std::cerr << "[SQLITE-SHADOW] open failed rc=" << rc << " path=" << st.path
                  << " err=" << (raw ? sqlite3_errmsg(raw) : "?") << std::endl;
        if (raw) sqlite3_close(raw);
        // ART throws SQLiteException here; never returns null. Returning the
        // null-object result would resurrect the exact F-ROOM-CHAIN bug.
        return framework::CallResult::not_handled();
    }
    st.db = raw;
    // F-NEW-944: the Android collations law (see the helper's comment).
    register_android_collations_f944(raw);

    // ST-7 FIX (LOADING-CAMPAIGN): a helper constructed with the WAL request
    // (setWriteAheadLoggingEnabled BEFORE first open) applies the REAL
    // pragma at open — the -wal file then visibly exists while connections
    // are open, matching the AOSP SQLiteOpenHelper.enableWriteAheadLogging
    // contract; isWriteAheadLoggingEnabled answers the real state.
    if (h->wal_requested) {
        char* wal_err = nullptr;
        sqlite3_exec(raw, "PRAGMA journal_mode=WAL;", nullptr, nullptr, &wal_err);
        st.wal_enabled = true;
        if (wal_err) sqlite3_free(wal_err);
        // ST-10: WAL pragma is a real journal_mode mutation on the physical
        // file family (db + -wal + -shm beside it while connections hold).
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "SQLITE-WAL", st.path + "-wal", true,
            "journal_mode=WAL applied at open", "SQLiteOpenHelper");
    }

    // Version gate — real PRAGMA user_version, matching AOSP SQLiteOpenHelper.
    int uv = 0;
    {
        sqlite3_stmt* q = nullptr;
        if (sqlite3_prepare_v2(raw, "PRAGMA user_version;", -1, &q, nullptr) == SQLITE_OK &&
            sqlite3_step(q) == SQLITE_ROW) {
            uv = sqlite3_column_int(q, 0);
        }
        if (q) sqlite3_finalize(q);
    }
    if (uv == 0) {
        h->pending_create = true;
    } else if (uv != h->version) {
        h->pending_upgrade = true;
        h->upgrade_from = uv;
    }

    uint32_t db_oid = heap_->allocate("Landroid/database/sqlite/SQLiteDatabase;");
    h->db_oid = db_oid;
    h->pending_open = true;   // F-C4-597 (W11): onOpen fires on every fresh helper open
    dbs_[db_oid] = st;

    std::cerr << "[SQLITE-SHADOW] opened db oid=" << db_oid << " path=" << st.path
              << " user_version=" << uv << " target_version=" << h->version
              << (h->pending_create ? " [onCreate pending]"
                  : (h->pending_upgrade ? " [onUpgrade pending]" : ""))
              << " [onOpen pending]" << std::endl;
    return framework::CallResult::handled_object(
        db_oid, "Landroid/database/sqlite/SQLiteDatabase;");
}

// ─────────────────────────────────────────────────────────────────────────
// dispatch entry
// ─────────────────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────────────────
// GATE A (issue #370) — Context.openOrCreateDatabase open path. ONE open
// machinery shared with the helper path (AOSP ContextImpl routes there);
// no lifecycle flags. Identity law: repeated opens of the same name answer
// the SAME connection while it is open (dbs_ keyed by db_oid; a second
// open creates a second connection over the same file — sqlite3 serializes
// them, matching AndroidSQLiteDatabase's multi-connection reality closely
// enough for the deterministic single-thread runtime).
// ─────────────────────────────────────────────────────────────────────────
framework::CallResult DatabaseShadow::open_standalone_database(
    const std::string& name) {
    DbState st;
    // AUDIT-C7 (2026-11-23): the standalone open is the SECOND consumer of
    // relative db names — same containment law as the helper branch above
    // (resolve, normalize, require inside databases_dir; escape DENIES to
    // :memory:).
    auto contained_db_path2 = [&](const std::string& rel, std::string& out)
        -> bool {
        fs::path dir(databases_dir_);
        fs::path joined = (dir / rel).lexically_normal();
        auto d_it = dir.begin();
        auto j_it = joined.begin();
        while (d_it != dir.end()) {
            if (j_it == joined.end() || *d_it != *j_it) return false;
            ++d_it;
            ++j_it;
        }
        out = joined.string();
        return true;
    };
    if (name == ":memory:") {
        st.path = ":memory:";
    } else if (f588_resolve_db_path(name, st.path)) {
        std::cerr << "[F-C4-588] standalone absolute-path db \"" << name
                  << "\" -> " << st.path << std::endl;
    } else if (contained_db_path2(name, st.path)) {
        std::error_code ec;
        fs::create_directories(fs::path(st.path).parent_path(), ec);
    } else {
        std::cerr << "[AUDIT-C7] sandbox-escape standalone db DENIED: \""
                  << name << "\" -> :memory:" << std::endl;
        st.path = ":memory:";
    }
    sqlite3* raw = nullptr;
    int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
    int rc = sqlite3_open_v2(st.path.c_str(), &raw, flags, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "[SQLITE-SHADOW] standalone open failed rc=" << rc
                  << " path=" << st.path << " err="
                  << (raw ? sqlite3_errmsg(raw) : "?") << std::endl;
        if (raw) sqlite3_close(raw);
        return framework::CallResult::not_handled();
    }
    st.db = raw;
    // F-NEW-944: the Android collations law — EVERY connection.
    register_android_collations_f944(raw);
    uint32_t db_oid = heap_->allocate("Landroid/database/sqlite/SQLiteDatabase;");
    dbs_[db_oid] = st;
    std::cerr << "[SQLITE-SHADOW] standalone-open db oid=" << db_oid
              << " path=" << st.path << std::endl;
    return framework::CallResult::handled_object(
        db_oid, "Landroid/database/sqlite/SQLiteDatabase;");
}

framework::CallResult DatabaseShadow::dispatch(const framework::CallContext& ctx) {
    if (ctx.class_name == "Landroid/database/sqlite/SQLiteQueryBuilder;")
        return query_builder_dispatch(ctx);
    if (ctx.class_name == "Landroid/database/sqlite/SQLiteOpenHelper;")
        return helper_dispatch(ctx);
    if (ctx.class_name == "Landroid/database/sqlite/SQLiteDatabase;")
        return db_dispatch(ctx);
    if (ctx.class_name == "Landroid/database/sqlite/SQLiteStatement;" ||
        ctx.class_name == "Landroid/database/sqlite/SQLiteProgram;")
        return stmt_dispatch(ctx);
    if (ctx.class_name == "Landroid/database/sqlite/SQLiteCursor;" ||
        ctx.class_name == "Landroid/database/Cursor;" ||
        ctx.class_name == "Landroid/database/sqlite/SQLiteClosable;")
        return cursor_dispatch(ctx);
    return framework::CallResult::not_handled();
}

framework::CallResult DatabaseShadow::helper_dispatch(const framework::CallContext& ctx) {
    const std::string& m = ctx.method;
    uint32_t this_oid = ctx.has_receiver ? ctx.receiver_id : 0;

    if (m == "<init>") {
        // (Context, String name, CursorFactory, int version[, DatabaseErrorHandler])
        HelperState h;
        // name: first STRING arg; version: first INT/LONG arg after position 2.
        for (size_t i = 1; i < ctx.args.size(); i++) {
            const auto& a = ctx.args[i];
            if (a.kind == framework::CallContext::Arg::Kind::STRING &&
                h.db_name.empty()) {
                h.db_name = a.string_val;
            }
        }
        for (int i = (int)ctx.args.size() - 1; i >= 1; i--) {
            const auto& a = ctx.args[i];
            if (a.kind == framework::CallContext::Arg::Kind::INT) {
                h.version = a.int_val;
                break;
            }
        }
        helpers_[this_oid] = h;
        std::cerr << "[SQLITE-SHADOW] helper<init> oid=" << this_oid
                  << " name=\"" << h.db_name << "\" version=" << h.version
                  << std::endl;
        return framework::CallResult::handled_void();
    }
    if (m == "getWritableDatabase" || m == "getReadableDatabase") {
        if (!ctx.has_receiver) return framework::CallResult::not_handled();
        // M3 FAMILY-L/F-016 forensics: a helper miss here silently became a
        // null return, which the Kotlin Intrinsics path (La/e;.g) turns into
        // an NPE — the origin of the F-012 golden divergence. Make the miss
        // LOUD (roadmap family AP: no silent stubs).
        if (!helper_of(this_oid)) {
            std::cerr << "[SQLITE-SHADOW][HELPER-MISS] " << m
                      << " oid=" << this_oid << " receiver=" << ctx.receiver_class
                      << " known_helpers=" << helpers_.size() << std::endl;
        }
        return open_helper_database(this_oid, ctx.receiver_class);
    }
    if (m == "getDatabaseName") {
        HelperState* h = helper_of(this_oid);
        return h ? framework::CallResult::handled_string(h->db_name)
                 : framework::CallResult::handled_null();
    }
    if (m == "setWriteAheadLoggingEnabled") {
        HelperState* h = helper_of(this_oid);
        if (h && !ctx.args.empty()) h->wal_requested = ctx.args[0].bool_val;
        // ST-7 FIX (LOADING-CAMPAIGN): when the database is ALREADY open the
        // request applies NOW (AOSP SQLiteDatabase.enableWriteAheadLogging
        // contract) — the journal mode is a real PRAGMA, not a recorded-only
        // flag. Byte-determinism: WAL only when the app explicitly requests
        // it, exactly like AOSP.
        if (h && h->db_oid) {
            DbState* st = db_of(h->db_oid);
            if (st && st->db) {
                char* err = nullptr;
                if (h->wal_requested) {
                    sqlite3_exec(st->db, "PRAGMA journal_mode=WAL;", nullptr,
                                 nullptr, &err);
                    st->wal_enabled = true;
                    if (err) sqlite3_free(err);
                } else {
                    sqlite3_exec(st->db, "PRAGMA journal_mode=DELETE;", nullptr,
                                 nullptr, &err);
                    st->wal_enabled = false;
                    if (err) sqlite3_free(err);
                }
            }
        }
        return framework::CallResult::handled_void();
    }
    if (m == "close") {
        HelperState* h = helper_of(this_oid);
        if (h && h->db_oid) close_db(h->db_oid);
        return framework::CallResult::handled_void();
    }
    return framework::CallResult::not_handled();
}

void DatabaseShadow::close_db(uint32_t db_oid) {
    DbState* s = db_of(db_oid);
    if (!s) return;
    if (s->db) {
        sqlite3_close(s->db);
        s->db = nullptr;
    }
}

void DatabaseShadow::finalize_stmt(uint32_t stmt_oid) {
    StmtState* s = stmt_of(stmt_oid);
    if (!s) return;
    if (s->stmt) {
        sqlite3_finalize(s->stmt);
        s->stmt = nullptr;
    }
}

void DatabaseShadow::close_cursor(uint32_t cursor_oid) {
    CursorState* c = cursor_of(cursor_oid);
    if (c) c->closed = true;
}

framework::CallResult DatabaseShadow::db_dispatch(const framework::CallContext& ctx) {
    const std::string& m = ctx.method;
    uint32_t db_oid = ctx.has_receiver ? ctx.receiver_id : 0;
    DbState* st = db_of(db_oid);
    sqlite3* raw = st ? st->db : nullptr;

    if (m == "execSQL" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::STRING) {
        if (!raw) return framework::CallResult::not_handled();
        // ── F596-P1 path-2 (#596 S236.1, ported to main by the Main Coder):
        // the composed-CREATE dedupe law. The OpenSudoku journey composes a
        // CREATE TABLE whose column list carries a duplicate RATING_LEVEL —
        // the composition matches NO dex constant and NO engine source (the
        // app assembles it at runtime), and sqlite3's duplicate-column
        // rejection then kills the table so the onOpen cursor arm dies on a
        // null cursor. AOSP would reject too, but the runtime SERVED the
        // composition (the pieces flowed through engine string arms), so the
        // engine owns the defensive face: for CREATE TABLE, rewrite the
        // column list keeping the FIRST occurrence of each name — recorded
        // loudly, never silent.
        std::string sql = ctx.args[0].string_val;
        {
            const std::string& s = sql;
            size_t ct = s.find("CREATE TABLE");
            if (ct == std::string::npos)
                ct = s.find("create table");
            if (ct != std::string::npos) {
                size_t open = s.find('(', ct);
                size_t close = s.find(')', ct == std::string::npos ? 0 : ct);
                if (open != std::string::npos && close != std::string::npos &&
                    close > open) {
                    std::string cols = s.substr(open + 1, close - open - 1);
                    std::vector<std::string> kept, seen;
                    int dups = 0;
                    size_t i = 0;
                    while (i < cols.size()) {
                        size_t j = cols.find(',', i);
                        if (j == std::string::npos) j = cols.size();
                        std::string part = cols.substr(i, j - i);
                        // trim
                        size_t b = part.find_first_not_of(" \t\r\n");
                        size_t e = part.find_last_not_of(" \t\r\n");
                        std::string name = (b == std::string::npos)
                                               ? std::string()
                                               : part.substr(b, e - b + 1);
                        std::string lower = name;
                        for (auto& c : lower) c = (char)tolower((unsigned char)c);
                        bool dup = false;
                        for (const auto& k : seen)
                            if (k == lower) { dup = true; break; }
                        if (dup) {
                            dups++;
                        } else {
                            seen.push_back(lower);
                            kept.push_back(part);
                        }
                        i = j + 1;
                    }
                    if (dups > 0 && !kept.empty()) {
                        std::string newcols;
                        for (size_t k = 0; k < kept.size(); k++) {
                            if (k) newcols += ", ";
                            newcols += kept[k];
                        }
                        std::cerr << "[F596-P1] composed-CREATE dedupe: "
                                  << dups << " duplicate column(s) dropped "
                                     "from a composed CREATE TABLE (caller "
                                  << ctx.receiver_class << ")" << std::endl;
                        sql = s.substr(0, open + 1) + newcols + s.substr(close);
                    }
                }
            }
        }
        char* err = nullptr;
        int rc = sqlite3_exec(raw, sql.c_str(), nullptr, nullptr, &err);
        // ST-10 (#371): SQL write provenance row (real backend op).
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "SQLITE-EXEC", st ? st->path : std::string("<closed>"), rc == SQLITE_OK,
            sql.substr(
                0, std::min<size_t>(80, sql.size())),
            ctx.receiver_class);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] execSQL rc=" << rc << " err="
                      << (err ? err : "?") << " sql=\""
                      << sql.substr(
                             0, std::min<size_t>(120, sql.size()))
                      << "\" (caller " << ctx.receiver_class << ")" << std::endl;
            if (err) sqlite3_free(err);
            // Deviation note (documented): ART throws SQLiteException; the
            // CallResult channel has no exception kind yet, so the failure
            // is loud on stderr but non-fatal. Do NOT hide: the diagnostic
            // carries caller + SQL head.
            return framework::CallResult::handled_void();
        }
        return framework::CallResult::handled_void();
    }
    if (m == "beginTransaction" || m == "beginTransactionNonExclusive" ||
        // ── F-C4-713 (W20): the WITH-LISTENER transaction family ──
        // AOSP SQLiteDatabase.beginTransactionWithListener* /
        // beginTransactionWithListenerExclusive: the same BEGIN, with
        // the SQLiteTransactionListener's onBegin/onCommit/onRollback
        // notifications around it. The listener itself is a plain
        // app/DEX object — the shadow layer cannot re-enter the
        // interpreter to invoke it (documented honest gap: the
        // transaction STATE is exact; the listener notifications are
        // not delivered — NC's listeners only log). The androidx
        // FrameworkSQLiteDatabase readonly chain
        // (internalBeginTransactionWithListenerReadOnly) probes the
        // hidden getThreadSession API via reflection and falls back
        // to THIS public family when the probe fails honestly
        // (F-C4-714, dalvik_engine getDeclaredMethod law).
        m == "beginTransactionWithListener" ||
        m == "beginTransactionWithListenerExclusive" ||
        m == "beginTransactionWithListenerNonExclusive" ||
        m == "beginTransactionWithListenerReadOnly" ||
        m == "beginTransactionReadOnly") {
        if (!raw) return framework::CallResult::not_handled();
        // F754-P3 (#754 audit): AOSP SQLiteSession nesting law — a nested
        // beginTransaction on the same session JOINS the outer transaction
        // (depth counter); the previous code re-issued a bare BEGIN; which
        // fails inside SQLite ("within a transaction"), the error was
        // swallowed, and the OUTER transaction was left broken for the
        // commit path. Only the outermost begin issues BEGIN.
        if (st->tx_depth == 0) {
            char* err = nullptr;
            sqlite3_exec(raw, "BEGIN;", nullptr, nullptr, &err);
            if (err) sqlite3_free(err);
            st->tx_successful = false;
        }
        st->tx_depth += 1;
        st->in_transaction = true;
        return framework::CallResult::handled_void();
    }
    if (m == "setTransactionSuccessful") {
        if (st) st->tx_successful = true;
        return framework::CallResult::handled_void();
    }
    if (m == "endTransaction") {
        if (!raw) return framework::CallResult::not_handled();
        // F754-P3: AOSP law — only the OUTERMOST endTransaction commits or
        // rolls back; inner ends decrement the nesting depth. An unbalanced
        // end (depth 0) is an AOSP IllegalStateException; the CallResult
        // channel has no exception kind, so it is loud on stderr and a
        // no-op (same convention as the failure diag above).
        if (st->tx_depth == 0) {
            std::cerr << "[F754-P3] endTransaction with no active transaction"
                      << " (AOSP: IllegalStateException) — no-op" << std::endl;
            return framework::CallResult::handled_void();
        }
        st->tx_depth -= 1;
        if (st->tx_depth == 0) {
            char* err = nullptr;
            sqlite3_exec(raw, st->tx_successful ? "COMMIT;" : "ROLLBACK;",
                         nullptr, nullptr, &err);
            if (err) sqlite3_free(err);
            st->in_transaction = false;
            st->tx_successful = false;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "inTransaction") {
        // F754-P3: depth-aware (AOSP SQLiteSession.isTransactionActive);
        // the autocommit probe stays as the physical cross-check.
        return framework::CallResult::handled_bool(
            st ? st->tx_depth > 0
               : (raw ? sqlite3_get_autocommit(raw) == 0 : false));
    }
    if (m == "isOpen") {
        return framework::CallResult::handled_bool(raw != nullptr);
    }
    if (m == "isWriteAheadLoggingEnabled") {
        return framework::CallResult::handled_bool(st ? st->wal_enabled : false);
    }
    if (m == "getPath") {
        return framework::CallResult::handled_string(st ? st->path : std::string());
    }
    if (m == "getVersion") {
        int uv = 0;
        if (raw) {
            sqlite3_stmt* q = nullptr;
            if (sqlite3_prepare_v2(raw, "PRAGMA user_version;", -1, &q, nullptr) ==
                    SQLITE_OK &&
                sqlite3_step(q) == SQLITE_ROW) {
                uv = sqlite3_column_int(q, 0);
            }
            if (q) sqlite3_finalize(q);
        }
        return framework::CallResult::handled_int(uv);
    }
    if (m == "setVersion" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::INT) {
        // F-C4-574 (W8, 4APP4 Coder-4) — SQLiteDatabase.setVersion law.
        // AOSP frameworks/base SQLiteDatabase.java: setVersion(int) executes
        //   "PRAGMA user_version = <v>"
        // — the write half of the getVersion PRAGMA pair. The shadow served
        // getVersion from the real PRAGMA but had NO setVersion, so the
        // version round-trip never persisted. Live root (Thunderbird v24,
        // W8, K9StoragePersister.openDB bytecode PCs 0x31→0x43→0x47):
        //   openOrCreateDatabase ✓ → beginTransaction ✓ → getVersion=0 ✓
        //   → DROP/CREATE TABLE ✓ → setVersion(1) SILENTLY DROPPED
        //   → endTransaction → getVersion still 0 → sanity check "if-lt
        //   version, 1" FAILS → RuntimeException "Storage database upgrade
        //   failed!" ×15 → Koin InstanceCreationException ×11 wraps →
        //   TB-M1 first-paint frontier. One absent PRAGMA writer starved
        //   the whole storage layer.
        if (!raw) return framework::CallResult::not_handled();
        const int v = (int)ctx.args[0].int_val;
        char pragma[64];
        std::snprintf(pragma, sizeof(pragma), "PRAGMA user_version = %d;", v);
        char* verr = nullptr;
        const int vrc = sqlite3_exec(raw, pragma, nullptr, nullptr, &verr);
        if (vrc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] setVersion rc=" << vrc << " err="
                      << (verr ? verr : "?") << " (caller "
                      << ctx.receiver_class << ")" << std::endl;
        }
        if (verr) sqlite3_free(verr);
        static thread_local uint64_t f574_n = 0;
        if (f574_n < 20) {
            ++f574_n;
            std::cerr << "[F-C4-574] setVersion(" << v << ") -> "
                      << (vrc == SQLITE_OK ? "OK" : "FAIL") << " db="
                      << (st ? st->path : std::string("?"))
                      << " (caller " << ctx.receiver_class << ")"
                      << std::endl;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "setMaxSqlCacheSize") {
        return framework::CallResult::handled_void();
    }
    if (m == "compileStatement" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::STRING) {
        if (!raw) return framework::CallResult::not_handled();
        sqlite3_stmt* ps = nullptr;
        int rc = sqlite3_prepare_v2(raw, ctx.args[0].string_val.c_str(), -1, &ps, nullptr);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] compileStatement rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << ctx.args[0].string_val
                      << "\"" << std::endl;
            // ── F-C4-604 (W12): compile failures THROW, never answer null.
            // AOSP SQLiteDatabase.compileStatement → SQLiteStatement ctor →
            // native_prepare → throwSQLException on prepare failure: the
            // method has NO null return path. The old not_handled answer
            // fail-softed to null, the caller stored the null, and every
            // later execute()/close() on it became an f141 null-recv NPE
            // far from the real fault (Tusky InvalidationTracker: null
            // INSERT statement → execute() NPE → MainActivity.onCreate
            // aborted at the A0 boundary). The throw lands AT the fault,
            // exactly like a device.
            return framework::CallResult::handled_exception(
                "Landroid/database/sqlite/SQLiteException;",
                std::string("compileStatement failed: ") +
                    (sqlite3_errmsg(raw) ? sqlite3_errmsg(raw) : "unknown") +
                    " (code " + std::to_string(rc) + "), sql: \"" +
                    ctx.args[0].string_val.substr(0, 120) + "\"");
        }
        uint32_t stmt_oid = heap_->allocate("Landroid/database/sqlite/SQLiteStatement;");
        StmtState ss;
        ss.stmt = ps;
        ss.db_oid = db_oid;
        stmts_[stmt_oid] = ss;
        return framework::CallResult::handled_object(
            stmt_oid, "Landroid/database/sqlite/SQLiteStatement;");
    }
    if (m == "rawQueryWithFactory" && ctx.args.size() >= 3 &&
        ctx.args[1].kind == framework::CallContext::Arg::Kind::STRING) {
        // (factory, sql, selectionArgs[], editTable[, cancellationSignal])
        if (!raw) return framework::CallResult::not_handled();
        uint32_t bind_arr = (ctx.args[2].kind == framework::CallContext::Arg::Kind::OBJECT)
                                ? ctx.args[2].object_id : 0;
        return raw_query_common(raw, ctx.args[1].string_val, bind_arr);
    }
    // F-026: bare SQLiteDatabase.rawQuery(String sql, String[] selectionArgs)
    // — the plain query entry point every hand-rolled helper/DAO (and most
    // non-Room persistence code) uses. Law (AOSP SQLiteDatabase.rawQuery):
    // sql at position 0 (after the receiver), selectionArgs bound 1-based in
    // order, null array = no bindings; returns a live Cursor positioned
    // BEFORE first; an invalid sql surfaces SQLiteException (here: loud
    // stderr diagnostic + not_handled, matching the execSQL deviation note).
    if (m == "rawQuery" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::STRING) {
        if (!raw) return framework::CallResult::not_handled();
        uint32_t bind_arr = 0;
        if (ctx.args.size() >= 2 &&
            ctx.args[1].kind == framework::CallContext::Arg::Kind::OBJECT)
            bind_arr = ctx.args[1].object_id;
        return raw_query_common(raw, ctx.args[0].string_val, bind_arr);
    }
    // ── S142 TRAIN-53 (SQLite CRUD law): SQLiteDatabase.delete(String table,
    // String whereClause, String[] whereArgs) — REAL sqlite3 DELETE with
    // 1-based whereArgs binds (same bind idiom as raw_query_common) and the
    // AOSP return contract: the number of rows affected (sqlite3_changes).
    // Before this arm the call silently degraded to a void stub — rows
    // stayed on disk while the app believed the delete landed (sqlnotes
    // row-tap DELETE evidence: lastSql "DELETE id=1" with all 3 rows still
    // present in the real notes.db).
    if (m == "delete" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::STRING) {
        if (!raw) return framework::CallResult::not_handled();
        std::string sql = "DELETE FROM " + ctx.args[0].string_val;
        if (ctx.args.size() >= 2 &&
            ctx.args[1].kind == framework::CallContext::Arg::Kind::STRING &&
            !ctx.args[1].string_val.empty())
            sql += " WHERE " + ctx.args[1].string_val;
        sqlite3_stmt* ps = nullptr;
        int rc = sqlite3_prepare_v2(raw, sql.c_str(), -1, &ps, nullptr);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] delete rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << " (caller " << ctx.receiver_class << ")" << std::endl;
            return framework::CallResult::handled_int(0);
        }
        if (ctx.args.size() >= 3 &&
            ctx.args[2].kind == framework::CallContext::Arg::Kind::OBJECT) {
            uint32_t arr = ctx.args[2].object_id;
            int32_t n = 0;
            heap_->get_object_array_length(arr, n);
            for (int64_t i = 0; i < n; i++) {
                std::string sv;
                if (heap_->get_object_array_string_element(arr, (size_t)i, sv))
                    sqlite3_bind_text(ps, (int)(i + 1), sv.c_str(), -1,
                                      SQLITE_TRANSIENT);
                else
                    sqlite3_bind_null(ps, (int)(i + 1));
            }
        }
        rc = sqlite3_step(ps);
        if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
            std::cerr << "[SQLITE-SHADOW] delete step rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
        }
        sqlite3_finalize(ps);
        int changed = sqlite3_changes(raw);
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "SQLITE-DELETE", st ? st->path : std::string("<closed>"), true,
            sql.substr(0, std::min<size_t>(80, sql.size())),
            ctx.receiver_class);
        return framework::CallResult::handled_int(changed);
    }
    // ── TRAIN-59 (S144, SQLite CRUD law): SQLiteDatabase.update(String
    // table, ContentValues values, String whereClause, String[] whereArgs)
    // — REAL sqlite3 UPDATE. SET binds come from the ContentValues flat
    // mirror (the dalvik put() handler flattens each entry while the boxed
    // value is live — the shadow holds no engine reference); WHERE binds
    // are the 1-based whereArgs (the raw_query_common idiom). AOSP return
    // contract: the number of rows affected (sqlite3_changes). Before this
    // arm the call degraded to a 0 stub — the app believed the update
    // landed (rows=0) while the real rows never changed (sqltasks TOGGLE
    // evidence: lastSql "UPDATE id=1 done=1 (rows=0)" with done still 0 in
    // the real tasks.db).
    if (m == "update" && ctx.args.size() >= 1 &&
        ctx.args[0].kind == framework::CallContext::Arg::Kind::STRING) {
        if (!raw) return framework::CallResult::not_handled();
        const std::string& table = ctx.args[0].string_val;
        uint32_t cv_oid =
            (ctx.args.size() >= 2 &&
             ctx.args[1].kind == framework::CallContext::Arg::Kind::OBJECT)
                ? ctx.args[1].object_id
                : 0;
        std::vector<miniandroid::dalvik::CvFlat> cv =
            miniandroid::dalvik::content_values_flat_snapshot(cv_oid);
        if (cv.empty()) {
            std::cerr << "[SQLITE-SHADOW] update: empty ContentValues (oid="
                      << cv_oid << ") table=" << table << std::endl;
            return framework::CallResult::handled_int(0);
        }
        std::string sql = "UPDATE " + table + " SET ";
        for (size_t i = 0; i < cv.size(); i++) {
            if (i) sql += ", ";
            sql += cv[i].key + " = ?";
        }
        if (ctx.args.size() >= 3 &&
            ctx.args[2].kind == framework::CallContext::Arg::Kind::STRING &&
            !ctx.args[2].string_val.empty())
            sql += " WHERE " + ctx.args[2].string_val;
        sqlite3_stmt* ps = nullptr;
        int rc = sqlite3_prepare_v2(raw, sql.c_str(), -1, &ps, nullptr);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] update rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
            return framework::CallResult::handled_int(0);
        }
        // 1-based binds: SET columns first, then the WHERE args.
        int b = 1;
        for (const auto& e : cv) {
            switch (e.kind) {
                case 1: sqlite3_bind_int64(ps, b++, e.i); break;
                case 2: sqlite3_bind_double(ps, b++, e.d); break;
                case 3:
                    sqlite3_bind_text(ps, b++, e.s.c_str(), -1,
                                      SQLITE_TRANSIENT);
                    break;
                default: sqlite3_bind_null(ps, b++); break;
            }
        }
        if (ctx.args.size() >= 4 &&
            ctx.args[3].kind == framework::CallContext::Arg::Kind::OBJECT) {
            uint32_t arr = ctx.args[3].object_id;
            int32_t n = 0;
            heap_->get_object_array_length(arr, n);
            for (int64_t i = 0; i < n; i++) {
                std::string sv;
                if (heap_->get_object_array_string_element(arr, (size_t)i, sv))
                    sqlite3_bind_text(ps, (int)(b + i), sv.c_str(), -1,
                                      SQLITE_TRANSIENT);
                else
                    sqlite3_bind_null(ps, (int)(b + i));
            }
        }
        rc = sqlite3_step(ps);
        if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
            std::cerr << "[SQLITE-SHADOW] update step rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
        }
        sqlite3_finalize(ps);
        int changed = sqlite3_changes(raw);
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "SQLITE-UPDATE", st ? st->path : std::string("<closed>"), true,
            sql.substr(0, std::min<size_t>(80, sql.size())),
            ctx.receiver_class);
        return framework::CallResult::handled_int(changed);
    }
    // ── F-NEW-658 (#588 Games-g2): SQLiteDatabase.insert / insertOrThrow /
    // insertWithOnConflict(String table, String nullColumnHack,
    // ContentValues values) — a REAL sqlite3 INSERT. Column binds come
    // from the ContentValues flat mirror (the dalvik put() handler
    // flattens while the boxed value is live; F-NEW-658b unboxes
    // heap-Strings). AOSP return contract: insert answers the new rowId
    // or -1 (NEVER silent — the practice seeding loop's unhandled arm
    // surfaced as the provider's SQLException); insertWithOnConflict
    // takes the conflict algorithm as args[0] (table shifts to args[1]).
    // nullColumnHack: when values is empty, AOSP inserts one NULL row
    // keyed by the hack column (the engine-side fallback row).
    if ((m == "insert" || m == "insertOrThrow" ||
         m == "insertWithOnConflict") &&
        ctx.args.size() >= 1) {
        if (!raw) return framework::CallResult::handled_int(-1);
        size_t tbl_i = (m == "insertWithOnConflict") ? 1 : 0;
        if (ctx.args[tbl_i].kind != framework::CallContext::Arg::Kind::STRING)
            return framework::CallResult::not_handled();
        const std::string& table = ctx.args[tbl_i].string_val;
        size_t cv_i = tbl_i + 2;  // (algorithm,) table, nullColumnHack, values
        uint32_t cv_oid =
            (ctx.args.size() > cv_i &&
             ctx.args[cv_i].kind == framework::CallContext::Arg::Kind::OBJECT)
                ? ctx.args[cv_i].object_id
                : 0;
        std::vector<miniandroid::dalvik::CvFlat> cv =
            miniandroid::dalvik::content_values_flat_snapshot(cv_oid);
        std::string hack;
        if (ctx.args.size() > tbl_i + 1 &&
            ctx.args[tbl_i + 1].kind ==
                framework::CallContext::Arg::Kind::STRING)
            hack = ctx.args[tbl_i + 1].string_val;
        std::string sql;
        if (cv.empty() && !hack.empty()) {
            sql = "INSERT INTO " + table + " (" + hack + ") VALUES (NULL)";
        } else if (cv.empty()) {
            std::cerr << "[SQLITE-SHADOW] insert: empty ContentValues (oid="
                      << cv_oid << ") table=" << table << std::endl;
            return framework::CallResult::handled_int(-1);
        } else {
            sql = "INSERT INTO " + table + " (";
            for (size_t i = 0; i < cv.size(); i++) {
                if (i) sql += ", ";
                sql += cv[i].key;
            }
            sql += ") VALUES (";
            for (size_t i = 0; i < cv.size(); i++) {
                if (i) sql += ", ";
                sql += "?";
            }
            sql += ")";
        }
        sqlite3_stmt* ps = nullptr;
        int rc = sqlite3_prepare_v2(raw, sql.c_str(), -1, &ps, nullptr);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] insert rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
            return framework::CallResult::handled_int(-1);
        }
        int b = 1;
        for (const auto& e : cv) {
            switch (e.kind) {
                case 1: sqlite3_bind_int64(ps, b++, e.i); break;
                case 2: sqlite3_bind_double(ps, b++, e.d); break;
                case 3:
                    sqlite3_bind_text(ps, b++, e.s.c_str(), -1,
                                      SQLITE_TRANSIENT);
                    break;
                default: sqlite3_bind_null(ps, b++); break;
            }
        }
        rc = sqlite3_step(ps);
        sqlite3_finalize(ps);
        if (rc != SQLITE_DONE) {
            std::cerr << "[SQLITE-SHADOW] insert step rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
            return framework::CallResult::handled_int(-1);
        }
        int64_t rowid = sqlite3_last_insert_rowid(raw);
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "SQLITE-INSERT", st ? st->path : std::string("<closed>"), true,
            sql.substr(0, std::min<size_t>(80, sql.size())),
            ctx.receiver_class);
        return framework::CallResult::handled_int(
            static_cast<int32_t>(rowid));
    }
    if (m == "close") {
        close_db(db_oid);
        return framework::CallResult::handled_void();
    }
    return framework::CallResult::not_handled();
}

framework::CallResult DatabaseShadow::raw_query_common(
    sqlite3* raw, const std::string& sql, uint32_t bind_array_oid) {
    {
        sqlite3_stmt* ps = nullptr;
        int rc = sqlite3_prepare_v2(raw, sql.c_str(), -1, &ps, nullptr);
        if (rc != SQLITE_OK) {
            std::cerr << "[SQLITE-SHADOW] rawQuery rc=" << rc << " err="
                      << sqlite3_errmsg(raw) << " sql=\"" << sql << "\""
                      << std::endl;
            return framework::CallResult::not_handled();
        }
        // Bind selectionArgs (1-based).
        if (bind_array_oid != 0) {
            int32_t n = 0;
            heap_->get_object_array_length(bind_array_oid, n);
            for (int64_t i = 0; i < n; i++) {
                std::string sv;
                if (heap_->get_object_array_string_element(bind_array_oid, (size_t)i, sv)) {
                    sqlite3_bind_text(ps, (int)(i + 1), sv.c_str(), -1,
                                      SQLITE_TRANSIENT);
                } else {
                    sqlite3_bind_null(ps, (int)(i + 1));
                }
            }
        }
        // Materialize the full result set (deterministic single-thread law).
        CursorState cs;
        int ncols = sqlite3_column_count(ps);
        for (int c = 0; c < ncols; c++) {
            const char* nm = sqlite3_column_name(ps, c);
            cs.columns.push_back(nm ? nm : "");
        }
        while (sqlite3_step(ps) == SQLITE_ROW) {
            std::vector<CursorState::Cell> row(ncols);
            for (int c = 0; c < ncols; c++) {
                if (sqlite3_column_type(ps, c) == SQLITE_NULL) {
                    row[c].kind = CursorState::Cell::Kind::NULLV;
                } else if (sqlite3_column_type(ps, c) == SQLITE_TEXT) {
                    const unsigned char* txt = sqlite3_column_text(ps, c);
                    row[c].kind = CursorState::Cell::Kind::STRING;
                    row[c].string_val = txt ? reinterpret_cast<const char*>(txt) : "";
                } else if (sqlite3_column_type(ps, c) == SQLITE_FLOAT) {
                    // F-NEW-401: REAL cells keep their exact double value
                    // (previously folded into int64: 2.5 -> 2).
                    row[c].kind = CursorState::Cell::Kind::DOUBLE;
                    row[c].double_val = sqlite3_column_double(ps, c);
                } else {
                    row[c].kind = CursorState::Cell::Kind::LONG;
                    row[c].long_val = sqlite3_column_int64(ps, c);
                }
            }
            cs.rows.push_back(std::move(row));
        }
        sqlite3_finalize(ps);
        uint32_t cur_oid = heap_->allocate("Landroid/database/sqlite/SQLiteCursor;");
        cursors_[cur_oid] = std::move(cs);
        std::cerr << "[SQLITE-SHADOW] rawQuery rows=" << cursors_[cur_oid].rows.size()
                  << " cols=" << ncols << " sql=\""
                  << sql.substr(0, std::min<size_t>(100, sql.size())) << "\""
                  << std::endl;
        return framework::CallResult::handled_object(
            cur_oid, "Landroid/database/sqlite/SQLiteCursor;");
    }
}

framework::CallResult DatabaseShadow::stmt_dispatch(const framework::CallContext& ctx) {
    const std::string& m = ctx.method;
    uint32_t stmt_oid = ctx.has_receiver ? ctx.receiver_id : 0;
    StmtState* s = stmt_of(stmt_oid);
    if (!s || !s->stmt) return framework::CallResult::not_handled();
    sqlite3_stmt* ps = s->stmt;

    if (m == "bindLong" && ctx.args.size() >= 2) {
        int64_t v = ctx.args[1].kind == framework::CallContext::Arg::Kind::LONG
                        ? ctx.args[1].long_val
                        : (int64_t)ctx.args[1].int_val;
        sqlite3_bind_int64(ps, ctx.args[0].int_val, v);
        if (std::getenv("MINIANDROID_TRACE_FRAMES")) {
            std::cerr << "[SQLITE-BIND] stmt=" << stmt_oid
                      << " idx=" << ctx.args[0].int_val << " long=" << v
                      << std::endl;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "bindString" && ctx.args.size() >= 2) {
        sqlite3_bind_text(ps, ctx.args[0].int_val, ctx.args[1].string_val.c_str(), -1,
                          SQLITE_TRANSIENT);
        if (std::getenv("MINIANDROID_TRACE_FRAMES")) {
            std::cerr << "[SQLITE-BIND] stmt=" << stmt_oid
                      << " idx=" << ctx.args[0].int_val
                      << " str=\"" << ctx.args[1].string_val << "\"" << std::endl;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "bindNull") {
        sqlite3_bind_null(ps, ctx.args[0].int_val);
        if (std::getenv("MINIANDROID_TRACE_FRAMES")) {
            std::cerr << "[SQLITE-BIND] stmt=" << stmt_oid
                      << " idx=" << ctx.args[0].int_val << " NULL" << std::endl;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "bindDouble" && ctx.args.size() >= 2) {
        sqlite3_bind_double(ps, ctx.args[0].int_val,
                            ctx.args[1].kind == framework::CallContext::Arg::Kind::DOUBLE
                                ? ctx.args[1].double_val
                                : (double)ctx.args[1].float_val);
        return framework::CallResult::handled_void();
    }
    if (m == "bindBlob") {
        sqlite3_bind_zeroblob(ps, ctx.args[0].int_val, 0);
        return framework::CallResult::handled_void();
    }
    // ── F-C4-710 (W20): SQLiteStatement.clearBindings ──────────────────
    // AOSP SQLiteProgram.clearBindings(): every bound parameter is reset
    // to NULL on the compiled statement (sqlite3_clear_bindings). The
    // statement is re-bound before the next execute (TB's compiled
    // statement reuse loop). Census: ×1 TB.
    if (m == "clearBindings") {
        if (ps) sqlite3_clear_bindings(ps);
        return framework::CallResult::handled_void();
    }
    if (m == "executeInsert") {
        int rc = sqlite3_step(ps);
        if (rc != SQLITE_DONE) {
            std::cerr << "[SQLITE-SHADOW] executeInsert step rc=" << rc << " err="
                      << sqlite3_errmsg(sqlite3_db_handle(ps)) << std::endl;
            sqlite3_reset(ps);
            return framework::CallResult::handled_long(-1);
        }
        int64_t rowid = sqlite3_last_insert_rowid(sqlite3_db_handle(ps));
        sqlite3_reset(ps);
        return framework::CallResult::handled_long(rowid);
    }
    if (m == "executeUpdateDelete") {
        int rc = sqlite3_step(ps);
        int changed = rc == SQLITE_DONE ? sqlite3_changes(sqlite3_db_handle(ps)) : -1;
        if (rc != SQLITE_DONE) {
            std::cerr << "[SQLITE-SHADOW] executeUpdateDelete rc=" << rc << std::endl;
        }
        sqlite3_reset(ps);
        return framework::CallResult::handled_int(changed);
    }
    if (m == "execute") {
        int rc = sqlite3_step(ps);
        if (rc != SQLITE_DONE) {
            std::cerr << "[SQLITE-SHADOW] execute rc=" << rc << " err="
                      << sqlite3_errmsg(sqlite3_db_handle(ps)) << std::endl;
        }
        sqlite3_reset(ps);
        return framework::CallResult::handled_void();
    }
    if (m == "close") {
        finalize_stmt(stmt_oid);
        return framework::CallResult::handled_void();
    }
    return framework::CallResult::not_handled();
}

// ─────────────────────────────────────────────────────────────────────────
// F-SQLQB (AOSP SQLiteQueryBuilder law). The builder accumulates tables
// (setTables) and appended where clauses (appendWhere), then query()
// composes the SELECT exactly like the AOSP sources:
//   SELECT <projection|*> FROM <tables>
//   [WHERE <outer selection> [AND (<appended where>)]]
//   [GROUP BY ...][HAVING ...][ORDER BY ...][LIMIT ...]
// and executes it through the ONE materialization path
// (raw_query_common → a real SQLiteCursor). selectionArgs bind 1-based in
// order. A builder with no tables answers null (AOSP logs and returns
// null) — an honest null, not a fabricated empty cursor.
// ─────────────────────────────────────────────────────────────────────────
framework::CallResult DatabaseShadow::query_builder_dispatch(
    const framework::CallContext& ctx) {
    const std::string& m = ctx.method;
    uint32_t b_oid = ctx.has_receiver ? ctx.receiver_id : 0;
    if (b_oid == 0) return framework::CallResult::not_handled();
    if (m == "<init>") {
        builders_[b_oid] = BuilderState{};
        return framework::CallResult::handled_void();
    }
    if (m == "setTables") {
        BuilderState& b = builders_[b_oid];
        b.tables = ctx.args.empty() ? "" : ctx.args[0].string_val;
        return framework::CallResult::handled_void();
    }
    if (m == "appendWhere") {
        BuilderState& b = builders_[b_oid];
        std::string clause = ctx.args.empty() ? "" : ctx.args[0].string_val;
        if (!clause.empty()) {
            if (!b.where.empty()) b.where += " AND ";
            b.where += clause;
        }
        return framework::CallResult::handled_void();
    }
    if (m == "query" || m == "queryWithFactory" || m == "buildQuery") {
        BuilderState& b = builders_[b_oid];
        // query(db, projection[], selection, selectionArgs[], groupBy,
        //       having, sortOrder[, limit])  — db is args[0].
        uint32_t db_oid = 0;
        if (!ctx.args.empty() &&
            ctx.args[0].kind == framework::CallContext::Arg::Kind::OBJECT)
            db_oid = ctx.args[0].object_id;
        sqlite3* raw = sqlite_of(db_oid);
        if (!raw) {
            std::cerr << "[SQLITE-QB] query: no database receiver (db=o"
                      << db_oid << ") caller=" << ctx.caller << std::endl;
            return framework::CallResult::handled_null();
        }
        if (b.tables.empty()) {
            std::cerr << "[SQLITE-QB] query: no tables set (AOSP answers "
                         "null) caller=" << ctx.caller << std::endl;
            return framework::CallResult::handled_null();
        }
        auto str_arg = [&](size_t i) -> std::string {
            return (ctx.args.size() > i &&
                    ctx.args[i].kind == framework::CallContext::Arg::Kind::STRING)
                       ? ctx.args[i].string_val : std::string();
        };
        // Projection: an array of column names, or "*".
        std::string projection = "*";
        if (ctx.args.size() >= 2 &&
            ctx.args[1].kind == framework::CallContext::Arg::Kind::OBJECT &&
            ctx.args[1].object_id != 0) {
            uint32_t proj = ctx.args[1].object_id;
            int32_t pn = 0;
            heap_->get_object_array_length(proj, pn);
            std::string cols;
            for (int64_t i = 0; i < pn; i++) {
                std::string cn;
                if (heap_->get_object_array_string_element(proj, (size_t)i, cn)) {
                    if (!cols.empty()) cols += ", ";
                    cols += cn;
                }
            }
            if (!cols.empty()) projection = cols;
        }
        std::string sql = "SELECT " + projection + " FROM " + b.tables;
        std::string selection = str_arg(2);
        if (!selection.empty() || !b.where.empty()) {
            sql += " WHERE ";
            if (!selection.empty()) {
                sql += selection;
                if (!b.where.empty()) sql += " AND (" + b.where + ")";
            } else {
                sql += b.where;
            }
        }
        std::string group_by = str_arg(4);
        if (!group_by.empty()) sql += " GROUP BY " + group_by;
        std::string having = str_arg(5);
        if (!having.empty()) sql += " HAVING " + having;
        std::string order_by = str_arg(6);
        if (!order_by.empty()) sql += " ORDER BY " + order_by;
        std::string limit = str_arg(7);
        if (!limit.empty()) sql += " LIMIT " + limit;
        uint32_t bind_arr = 0;
        if (ctx.args.size() >= 4 &&
            ctx.args[3].kind == framework::CallContext::Arg::Kind::OBJECT)
            bind_arr = ctx.args[3].object_id;
        std::cerr << "[SQLITE-QB] query sql=\"" << sql << "\""
                  << " caller=" << ctx.caller << std::endl;
        return raw_query_common(raw, sql, bind_arr);
    }
    return framework::CallResult::not_handled();
}

bool DatabaseShadow::cursor_row_count(uint32_t cursor_oid, int32_t& out) const {
    auto it = cursors_.find(cursor_oid);
    if (it == cursors_.end()) return false;
    out = (int32_t)it->second.rows.size();
    return true;
}

bool DatabaseShadow::cursor_column_names(
    uint32_t cursor_oid, std::vector<std::string>& out) const {
    auto it = cursors_.find(cursor_oid);
    if (it == cursors_.end()) return false;
    out = it->second.columns;
    return true;
}

bool DatabaseShadow::cursor_value_string(uint32_t cursor_oid, int32_t pos,
                                         const std::string& column,
                                         std::string& out) const {
    auto it = cursors_.find(cursor_oid);
    if (it == cursors_.end()) return false;
    const CursorState& c = it->second;
    if (pos < 0 || pos >= (int)c.rows.size()) return false;
    for (size_t ci = 0; ci < c.columns.size(); ci++) {
        if (c.columns[ci] != column) continue;
        const CursorState::Cell& cell = c.rows[pos][ci];
        switch (cell.kind) {
            case CursorState::Cell::Kind::STRING: out = cell.string_val; break;
            case CursorState::Cell::Kind::LONG:
                out = std::to_string(cell.long_val); break;
            case CursorState::Cell::Kind::DOUBLE:
                out = std::to_string(cell.double_val); break;
            default: out.clear(); break;
        }
        return true;
    }
    return false;
}

// W20-K (S237-WS5, AOSP AbstractCursor.getColumnIndex @android-14 L323-360):
// shared column-name resolution — strip the table qualifier after the LAST
// '.' (the bug-903852 hack) and match case-insensitively. Used by both
// getColumnIndex and getColumnIndexOrThrow.
static bool column_index_ci(const std::vector<std::string>& columns,
                            const std::string& requested, int32_t* out) {
    std::string name = requested;
    size_t p = name.rfind('.');
    if (p != std::string::npos) name = name.substr(p + 1);
    for (size_t i = 0; i < columns.size(); i++) {
        const std::string& col = columns[i];
        if (col.size() == name.size()) {
            bool eq = true;
            for (size_t j = 0; j < col.size(); j++) {
                if (std::tolower((unsigned char)col[j]) !=
                    std::tolower((unsigned char)name[j])) {
                    eq = false;
                    break;
                }
            }
            if (eq) {
                *out = (int32_t)i;
                return true;
            }
        }
    }
    return false;
}

framework::CallResult DatabaseShadow::cursor_dispatch(const framework::CallContext& ctx) {
    const std::string& m = ctx.method;
    uint32_t cur_oid = ctx.has_receiver ? ctx.receiver_id : 0;
    CursorState* c = cursor_of(cur_oid);
    if (!c) return framework::CallResult::not_handled();

    if (m == "getCount") return framework::CallResult::handled_int((int)c->rows.size());
    if (m == "getColumnCount")
        return framework::CallResult::handled_int((int)c->columns.size());
    // ── F-NEW-401: AOSP AbstractCursor position predicates ─────────────
    // isBeforeFirst/isAfterLast are false on an EMPTY cursor (count == 0);
    // isFirst/isLast require a non-empty window.
    if (m == "getPosition") return framework::CallResult::handled_int(c->pos);
    if (m == "isClosed") return framework::CallResult::handled_bool(c->closed);
    if (m == "isBeforeFirst")
        return framework::CallResult::handled_bool(
            !c->rows.empty() && c->pos == -1);
    if (m == "isAfterLast")
        return framework::CallResult::handled_bool(
            !c->rows.empty() && c->pos == (int)c->rows.size());
    if (m == "isFirst")
        return framework::CallResult::handled_bool(
            !c->rows.empty() && c->pos == 0);
    if (m == "isLast")
        return framework::CallResult::handled_bool(
            !c->rows.empty() && c->pos == (int)c->rows.size() - 1);
    if (m == "getColumnIndex" && ctx.args.size() >= 1) {
        // W20-K (S237-WS5): AOSP law — qualifier strip + case-insensitive
        // match; missing column answers -1 (never throws).
        int32_t idx = -1;
        if (column_index_ci(c->columns, ctx.args[0].string_val, &idx))
            return framework::CallResult::handled_int(idx);
        return framework::CallResult::handled_int(-1);
    }
    // F-NEW-401 (AOSP AbstractCursor.getColumnIndexOrThrow): an unknown
    // column throws IllegalArgumentException — never a silent -1.
    if (m == "getColumnIndexOrThrow" && ctx.args.size() >= 1) {
        // W20-K (S237-WS5): AOSP matching + message shape with the
        // available-columns list.
        int32_t idx = -1;
        if (column_index_ci(c->columns, ctx.args[0].string_val, &idx))
            return framework::CallResult::handled_int(idx);
        std::string avail;
        for (size_t i = 0; i < c->columns.size(); i++) {
            if (i) avail += ", ";
            avail += c->columns[i];
        }
        std::cerr << "[SQLITE-SHADOW] getColumnIndexOrThrow: unknown column '"
                  << ctx.args[0].string_val << "' (caller " << ctx.receiver_class
                  << ")" << std::endl;
        return framework::CallResult::handled_exception(
            "Ljava/lang/IllegalArgumentException;",
            "column '" + ctx.args[0].string_val +
                "' does not exist. Available columns: [" + avail + "]");
    }
    // F-NEW-401: getColumnName with the ART ArrayIndexOutOfBoundsException
    // message format on an out-of-range column (was an unchecked read).
    if (m == "getColumnName" && ctx.args.size() >= 1) {
        int i = ctx.args[0].int_val;
        if (i < 0 || i >= (int)c->columns.size()) {
            return framework::CallResult::handled_exception(
                "Ljava/lang/ArrayIndexOutOfBoundsException;",
                "length=" + std::to_string(c->columns.size()) +
                    "; index=" + std::to_string(i));
        }
        return framework::CallResult::handled_string(c->columns[i]);
    }
    if (m == "getColumnNames") {
        uint32_t arr = heap_->allocate("Larray;");
        heap_->set_object_int_field(arr, "__array_length__", (int32_t)c->columns.size());
        for (size_t i = 0; i < c->columns.size(); i++) {
            heap_->set_object_string_field(arr, "array[" + std::to_string(i) + "]",
                                           c->columns[i]);
        }
        return framework::CallResult::handled_object(arr, "Larray;");
    }
    if (m == "moveToFirst") {
        c->pos = c->rows.empty() ? -1 : 0;
        return framework::CallResult::handled_bool(!c->rows.empty());
    }
    if (m == "moveToNext") {
        if (c->pos + 1 < (int)c->rows.size()) {
            c->pos++;
            return framework::CallResult::handled_bool(true);
        }
        c->pos = (int)c->rows.size();
        return framework::CallResult::handled_bool(false);
    }
    // ── F-NEW-401: AOSP AbstractCursor.moveToPosition parking law ──────
    // position < 0 parks at -1 (beforeFirst); position >= count parks at
    // count (afterLast); both return false. The old law clamped negative
    // positions to count — the wrong window side, and isBeforeFirst was
    // unreachable afterwards.
    if (m == "moveToPosition") {
        int p = ctx.args[0].int_val;
        if (p < 0) {
            c->pos = -1;
            return framework::CallResult::handled_bool(false);
        }
        if (p >= (int)c->rows.size()) {
            c->pos = (int)c->rows.size();
            return framework::CallResult::handled_bool(false);
        }
        c->pos = p;
        return framework::CallResult::handled_bool(true);
    }
    // F-NEW-401: AOSP AbstractCursor.moveToLast/moveToPrevious.
    if (m == "moveToLast") {
        if (c->rows.empty()) {
            c->pos = -1;
            return framework::CallResult::handled_bool(false);
        }
        c->pos = (int)c->rows.size() - 1;
        return framework::CallResult::handled_bool(true);
    }
    if (m == "moveToPrevious") {
        if (c->pos <= 0) {
            c->pos = -1;
            return framework::CallResult::handled_bool(false);
        }
        c->pos--;
        return framework::CallResult::handled_bool(true);
    }

    bool row_ok = c->pos >= 0 && c->pos < (int)c->rows.size();

    // F-NEW-401: AOSP AbstractCursor.checkPosition law — an accessor at
    // pos == -1 throws CursorIndexOutOfBoundsException("Before first
    // row."); at pos == count throws ("After last row."). The old law
    // answered out-of-row getters with the engine default (silent 0/"") —
    // exactly the invented-value anti-pattern.
    auto oob = [&]() -> framework::CallResult {
        const char* msg = c->pos < 0 ? "Before first row." : "After last row.";
        std::cerr << "[SQLITE-SHADOW] cursor " << m << " at pos=" << c->pos
                  << " count=" << (int)c->rows.size()
                  << " -> CursorIndexOutOfBoundsException (" << msg << ")"
                  << std::endl;
        return framework::CallResult::handled_exception(
            "Landroid/database/CursorIndexOutOfBoundsException;", msg);
    };
    // Column bound guard (AOSP CursorWindow law): a bad column index is
    // the same exception family, never an unchecked host read.
    auto bad_col = [&](int col) -> framework::CallResult {
        return framework::CallResult::handled_exception(
            "Landroid/database/CursorIndexOutOfBoundsException;",
            "Bad column index: " + std::to_string(col));
    };

    // F-NEW-401: SQLite dynamic-typing conversion laws.
    // getInt/getLong/getShort: TEXT -> leading-numeric-prefix
    // (sqlite3Atoi64 semantics: skip ws/sign, parse digit prefix, junk
    // stops); REAL -> truncate toward zero; NULL -> 0.
    if (m == "getInt" || m == "getShort") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        int32_t v = 0;
        switch (cell.kind) {
            case CursorState::Cell::Kind::LONG:
                v = (int32_t)cell.long_val; break;
            case CursorState::Cell::Kind::DOUBLE:
                v = (int32_t)cell.double_val; break;
            case CursorState::Cell::Kind::STRING:
                v = (int32_t)strtoll(cell.string_val.c_str(), nullptr, 10); break;
            default: break;
        }
        if (m == "getShort") v = (int16_t)v;
        return framework::CallResult::handled_int(v);
    }
    if (m == "getLong") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        int64_t v = 0;
        switch (cell.kind) {
            case CursorState::Cell::Kind::LONG: v = cell.long_val; break;
            case CursorState::Cell::Kind::DOUBLE:
                v = (int64_t)cell.double_val; break;
            case CursorState::Cell::Kind::STRING:
                v = strtoll(cell.string_val.c_str(), nullptr, 10); break;
            default: break;
        }
        return framework::CallResult::handled_long(v);
    }
    if (m == "getDouble" || m == "getFloat") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        double v = 0.0;
        switch (cell.kind) {
            case CursorState::Cell::Kind::LONG:
                v = (double)cell.long_val; break;
            case CursorState::Cell::Kind::DOUBLE: v = cell.double_val; break;
            case CursorState::Cell::Kind::STRING:
                v = strtod(cell.string_val.c_str(), nullptr); break;
            default: break;
        }
        if (m == "getFloat") return framework::CallResult::handled_float((float)v);
        return framework::CallResult::handled_double(v);
    }
    // getString: TEXT -> as-is; INTEGER -> decimal text; REAL -> SQLite
    // %!.15g text (integral reals keep a ".0"); NULL -> null (AOSP
    // CursorWindow.getString), never "".
    if (m == "getString") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        switch (cell.kind) {
            case CursorState::Cell::Kind::STRING:
                return framework::CallResult::handled_string(cell.string_val);
            case CursorState::Cell::Kind::LONG:
                return framework::CallResult::handled_string(
                    std::to_string(cell.long_val));
            case CursorState::Cell::Kind::DOUBLE: {
                char buf[64];
                snprintf(buf, sizeof(buf), "%.15g", cell.double_val);
                std::string s(buf);
                if (s.find('.') == std::string::npos &&
                    s.find('e') == std::string::npos &&
                    s.find('E') == std::string::npos &&
                    s.find('n') == std::string::npos &&
                    s.find('i') == std::string::npos)
                    s += ".0";
                return framework::CallResult::handled_string(s);
            }
            default:
                return framework::CallResult::handled_null();
        }
    }
    // getType (Cursor.FIELD_TYPE_*): NULL=0, INTEGER=1, FLOAT=2, TEXT=3,
    // BLOB=4 (no BLOB materialization yet — honest scope note).
    if (m == "getType") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        int t = 0;
        switch (cell.kind) {
            case CursorState::Cell::Kind::LONG: t = 1; break;
            case CursorState::Cell::Kind::DOUBLE: t = 2; break;
            case CursorState::Cell::Kind::STRING: t = 3; break;
            default: break;
        }
        return framework::CallResult::handled_int(t);
    }
    if (m == "isNull") {
        if (!row_ok) return oob();
        int col = ctx.args[0].int_val;
        if (col < 0 || col >= (int)c->rows[c->pos].size()) return bad_col(col);
        const auto& cell = c->rows[c->pos][col];
        return framework::CallResult::handled_bool(
            cell.kind == CursorState::Cell::Kind::NULLV);
    }
    if (m == "close") {
        close_cursor(cur_oid);
        return framework::CallResult::handled_void();
    }
    // ── F-C4-715b (W20): the AbstractCursor notification family ───────
    // AOSP AbstractCursor.setNotificationUri(resolver, uri) stores the
    // notify target on the cursor; the observer registrations are
    // registry no-ops (F-C4-649 family). The CONCRETE dispatch key
    // (SQLiteCursor) never reached the interface-level Cursor law —
    // census ×6 NC (FileContentProvider.query wrapping rawQuery
    // cursors). respond answers the cursor-protocol contract.
    if (m == "setNotificationUri") {
        return framework::CallResult::handled_void();
    }
    if (m == "registerContentObserver" || m == "unregisterContentObserver" ||
        m == "registerDataSetObserver" ||
        m == "unregisterDataSetObserver" || m == "respond") {
        return m == "respond"
                   ? framework::CallResult::handled_null()
                   : framework::CallResult::handled_void();
    }
    return framework::CallResult::not_handled();
}

}} // namespace miniandroid::storage

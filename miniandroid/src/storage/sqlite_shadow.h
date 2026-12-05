// sqlite_shadow.h — M3 F-ROOM-CHAIN: SQLite family shadow (REAL sqlite3).
//
// ─────────────────────────────────────────────────────────────────────────
// LAW (AOSP frameworks/base + SQLite project):
//   * SQLiteOpenHelper.getWritableDatabase()/getReadableDatabase() MUST
//     return a NON-NULL SQLiteDatabase. On first open the helper invokes
//     the app override onCreate(SQLiteDatabase) (virtual, real DEX) and
//     then persists PRAGMA user_version = requested version. A version
//     bump invokes onUpgrade(old, new) instead. ART never returns null —
//     a null here is what collapsed microtimer's Alarm.expiresMs to zero
//     (the app's R8-inlined Kotlin Intrinsics null-check threw, the
//     artifact AIOOBE from the stack walk was swallowed, and the whole
//     Room open chain silently died → no tick scheduling).
//   * SQLiteDatabase is backed by a REAL SQLite database file under the
//     app sandbox (databases/<name>), exactly like /data/data/<pkg>/
//     databases on a device. Room's generated SQL (CREATE TABLE /
//     INSERT OR ABORT / UPDATE OR ABORT / SELECT) executes for real.
//   * Determinism: the single-threaded deterministic runtime means one
//     connection, sequenced statements; queries MATERIALIZ their full
//     result set into the cursor object at query time (no lazy stepping
//     across frame boundaries).
//
// Lifecycle callbacks (onCreate/onUpgrade) are fired ENGINE-SIDE via
// try_recursive_invoke — see DalvikExecutionEngine::bridge_to_api —
// because shadows have no interpreter access. The shadow only records
// pending_create / pending_upgrade; the engine consumes the flags right
// after a successful open dispatch.
// ─────────────────────────────────────────────────────────────────────────
#ifndef MINIANDROID_SQLITE_SHADOW_H
#define MINIANDROID_SQLITE_SHADOW_H

#include "../framework/shadow_registry.h"

#include <string>
#include <unordered_map>
#include <vector>

struct sqlite3;
struct sqlite3_stmt;

namespace miniandroid { namespace storage {

class DatabaseShadow : public framework::Shadow {
public:
    // Engine sets this at APK load: <sandbox>/<package>/databases.
    // Default keeps parity with the SharedPreferences bridge path.
    static void set_databases_dir(const std::string& dir);
    static const std::string& databases_dir();

    // W20-K (S237-WS5): public so the contract fixture can drive the exact
    // cursor surface the engine dispatches (s248_sqlite_cursor_contract).
    framework::CallResult cursor_dispatch(const framework::CallContext& ctx);

    std::string name() const override { return "DatabaseShadow"; }
    bool handles_class(const std::string& class_name) const override;
    framework::CallResult dispatch(const framework::CallContext& ctx) override;
    std::vector<std::string> implemented_methods() const override;

    // ── engine-side lifecycle callback protocol ──────────────────────────
    // True when this helper oid has a pending onCreate/onUpgrade flag —
    // the engine polls this after ANY successful open-method dispatch
    // (the declared class at the call site may be the app subclass, not
    // SQLiteOpenHelper, because dispatch reaches us via the superclass
    // retry pass).
    bool has_pending_lifecycle(uint32_t helper_oid) const;
    // Returns true exactly once per open that needs the app onCreate.
    bool consume_pending_create(uint32_t helper_oid);
    // Returns true exactly once per open that needs onUpgrade; fills versions.
    bool consume_pending_upgrade(uint32_t helper_oid, int64_t& old_version,
                                 int64_t& new_version);
    // ── F-C4-597 (W11): the onOpen lifecycle flag. AOSP
    // SQLiteOpenHelper.getDatabaseLocked ALWAYS calls onOpen(db) after
    // the onCreate/onUpgrade dispatch on EVERY fresh open — Room 2.7's
    // RoomOpenHelper.onOpen runs checkIdentity +
    // internalInitInvalidationTracker (the CREATE TEMP TABLE
    // room_table_modification_log + the trigger sync) on that callback;
    // the engine delivered only onCreate/onUpgrade, so the temp table
    // never existed and TriggerBasedInvalidationTracker's
    // compileStatement("INSERT OR IGNORE INTO room_table_modification_log
    // …") failed → null statement → execute() NPE family →
    // MainActivity.onCreate aborted mid-body (Tusky: setContentView
    // never ran → the whole activity tree missing). Returns true exactly
    // once per open.
    bool consume_pending_open(uint32_t helper_oid);
    // Engine calls after the onCreate/onUpgrade DEX callback returned:
    // persists PRAGMA user_version = requested version.
    void notify_lifecycle_callbacks_done(uint32_t helper_oid);

    // ── GATE A (issue #370): Context.openOrCreateDatabase open path ─────
    // AOSP ContextImpl.openOrCreateDatabase routes to the SAME open
    // machinery as SQLiteOpenHelper (non-null SQLiteDatabase backed by
    // databases/<name> or throw). No lifecycle flags (onCreate/onUpgrade
    // belong to helpers only). Returns handled_object(SQLiteDatabase)
    // or not_handled on open failure (engine converts to a loud
    // SQLiteException — never a silent null).
    framework::CallResult open_standalone_database(const std::string& name);

    size_t active_connections() const;
    size_t open_cursors() const;

    // ── F-SQLQB (AOSP SQLiteQueryBuilder law) ───────────────────────────
    // AOSP SQLiteQueryBuilder composes a SELECT from setTables/appendWhere
    // plus the query(...) call's projection/selection/groupBy/having/
    // orderBy, then runs it through SQLiteDatabase.rawQuery. Before this
    // law the whole class was an S186I stub: setTables/appendWhere were
    // silent no-ops and query(...) answered null — the app's Cursor was
    // null, SimpleCursorAdapter.getCount() saw 0 rows and every list
    // (OpenSudoku FolderListActivity folder list, and the many
    // hand-rolled DAOs that use the builder) rendered EMPTY on a database
    // that really held rows. State is per-builder; query() is the ONE
    // materialization path (raw_query_common).
    //
    // Cursor row accessors for the engine's CursorAdapter laws
    // (SimpleCursorAdapter.getView must read a cell by column name).
    bool cursor_row_count(uint32_t cursor_oid, int32_t& out) const;
    bool cursor_column_names(uint32_t cursor_oid,
                             std::vector<std::string>& out) const;
    bool cursor_value_string(uint32_t cursor_oid, int32_t pos,
                             const std::string& column, std::string& out) const;

private:
    struct HelperState {
        std::string db_name;
        int64_t version = 1;
        uint32_t db_oid = 0;       // cached SQLiteDatabase heap object
        bool pending_create = false;
        bool pending_upgrade = false;
        bool pending_open = false;   // F-C4-597 (W11): onOpen callback flag
        int64_t upgrade_from = 0;
        bool wal_requested = false;
    };
    struct DbState {
        sqlite3* db = nullptr;
        std::string path;          // ":memory:" or sandbox file path
        bool in_transaction = false;
        int tx_depth = 0;  // F754-P3: AOSP SQLiteSession nesting depth
        bool tx_successful = false;
        bool wal_enabled = false;
    };
    struct StmtState {
        sqlite3_stmt* stmt = nullptr;
        uint32_t db_oid = 0;
    };
    struct CursorState {
        std::vector<std::string> columns;
        // Row cell values (variant of the CallContext::Arg kinds we need).
        // F-NEW-401: DOUBLE kind added — SQLITE_FLOAT previously collapsed
        // into int64 (2.5 materialized as 2 — silent data corruption).
        struct Cell {
            enum class Kind { LONG, DOUBLE, STRING, NULLV } kind = Kind::NULLV;
            int64_t long_val = 0;
            double double_val = 0.0;
            std::string string_val;
        };
        std::vector<std::vector<Cell>> rows;
        int pos = -1;              // -1 = before first (AOSP Cursor law)
        bool closed = false;
    };

    framework::CallResult helper_dispatch(const framework::CallContext& ctx);
    framework::CallResult db_dispatch(const framework::CallContext& ctx);
    framework::CallResult stmt_dispatch(const framework::CallContext& ctx);
        framework::CallResult query_builder_dispatch(const framework::CallContext& ctx);

    // Shared query materialization for rawQuery / rawQueryWithFactory
    // (F-026: bare rawQuery(String,String[]) previously had NO handler —
    // the fail-soft bridge turned every scalar read into a null cursor).
    framework::CallResult raw_query_common(sqlite3* raw, const std::string& sql,
                                           uint32_t bind_array_oid);

    // Shared open path for getWritableDatabase/getReadableDatabase.
    framework::CallResult open_helper_database(uint32_t helper_oid,
                                               const std::string& helper_class);

    HelperState* helper_of(uint32_t oid);
    DbState* db_of(uint32_t oid);
    StmtState* stmt_of(uint32_t oid);
    CursorState* cursor_of(uint32_t oid);
    sqlite3* sqlite_of(uint32_t db_oid);

    void close_db(uint32_t db_oid);
    void finalize_stmt(uint32_t stmt_oid);
    void close_cursor(uint32_t cursor_oid);

    std::unordered_map<uint32_t, HelperState> helpers_;
    std::unordered_map<uint32_t, DbState> dbs_;
    std::unordered_map<uint32_t, StmtState> stmts_;
    std::unordered_map<uint32_t, CursorState> cursors_;
    // F-SQLQB: per-builder composed SQL state (tables + appended where).
    struct BuilderState {
        std::string tables;
        std::string where;
    };
    std::unordered_map<uint32_t, BuilderState> builders_;

    static std::string databases_dir_;
};

}} // namespace miniandroid::storage

#endif // MINIANDROID_SQLITE_SHADOW_H

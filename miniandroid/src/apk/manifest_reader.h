/*
 * MiniAndroid Runtime v0.1 - Manifest Reader (AXML Parser)
 * EXP-001: HelloWorld Loader
 * 
 * Parses Android's binary XML format used in AndroidManifest.xml
 */

#ifndef MINIANDROID_MANIFEST_READER_H
#define MINIANDROID_MANIFEST_READER_H

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <optional>

// S75 (A7): forward declaration — the resolver takes an ArscParser reference;
// the full type comes from resources/arsc_parser.h (included by the .cpp).
namespace miniandroid { namespace resources { class ArscParser; } }

namespace miniandroid {
namespace apk {

// AXML token types
enum class AxmlToken : uint16_t {
    // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
    // The previous token table was wrong. Real AXML chunk types per AOSP
    // frameworks/base/libs/androidfw/include/androidfw/ResourceTypes.h:
    //   RES_XML_TYPE              = 0x0003  (outer wrapper of every AXML file)
    //   RES_STRING_POOL_TYPE      = 0x0001  (string table)
    //   RES_XML_RESOURCE_MAP_TYPE = 0x0180  (resource ID map)
    //   RES_XML_START_NAMESPACE   = 0x0100
    //   RES_XML_END_NAMESPACE     = 0x0101
    //   RES_XML_START_ELEMENT     = 0x0102
    //   RES_XML_END_ELEMENT       = 0x0103
    //   RES_XML_CDATA_TYPE        = 0x0104
    //
    // The previous code invented START_DOCUMENT=0x0000 / END_DOCUMENT=0x0001
    // and the header check required type==0x0000. No real AXML file ever has
    // type=0x0000 — that corresponds to no chunk at all. END_DOCUMENT=0x0001
    // was even worse: 0x0001 is RES_STRING_POOL_TYPE, so the switch statement
    // was silently no-op-ing the string pool (and the positional default-case
    // fallback happened to handle it correctly by accident).
    RES_XML_TYPE              = 0x0003,  // Outer AXML file header
    STRING_POOL               = 0x0001,  // String table chunk
    RESOURCE_MAP              = 0x0180,  // Resource ID map chunk
    START_NAMESPACE           = 0x0100,
    END_NAMESPACE             = 0x0101,
    START_ELEMENT             = 0x0102,
    END_ELEMENT               = 0x0103,
    CDATA                     = 0x0104
};

// AXML resource values — GOLDEN-03 §7: AOSP Res_value dataType constants
// (ResourceTypes.h; the ONLY constants binary AXML can carry).
// The previous table (STRING=1, REFERENCE=6, INT=18, INT_BOOLEAN=21…) was
// non-AOSP: typed-STRING (0x03) attrs fell to the int fallback and typed
// INT_DEC/INT_BOOLEAN missed the int branch entirely.
enum class AxmlDataType : uint8_t {
    NULL_TYPE = 0x00,   // TYPE_NULL
    REFERENCE = 0x01,   // TYPE_REFERENCE      (data = resource id)
    ATTRIBUTE = 0x02,   // TYPE_ATTRIBUTE      (data = attr id)
    STRING    = 0x03,   // TYPE_STRING         (data = string pool index)
    FLOAT     = 0x04,   // TYPE_FLOAT          (data = IEEE-754 bits)
    DIMENSION = 0x05,   // TYPE_DIMENSION      (complex)
    FRACTION  = 0x06,   // TYPE_FRACTION       (complex)
    INT_DEC   = 0x10,   // TYPE_INT_DEC        (signed decimal int)
    INT_HEX   = 0x11,   // TYPE_INT_HEX
    INT_BOOLEAN = 0x12, // TYPE_INT_BOOLEAN    (0 or 1)
};

// Parsed manifest information
struct ManifestInfo {
    // Package identification
    std::string package_name;
    std::string version_name;
    int version_code = 0;
    // CODER7 WAVE-9 (AOSP PackageParser.ApplicationInfo.isEnabled —
    // android:enabled on <application>): false disables EVERY component
    // in the application (invisible to resolution, delivery, and foreign
    // start; AOSP ApplicationInfo.enabled=false). Absent ⇒ true.
    bool application_enabled = true;
    
    // SDK versions
    std::string min_sdk_version;
    std::string target_sdk_version;
    
    // Main activity (from intent filter)
    std::string main_activity;       // Short form (.MainActivity)
    std::string main_activity_full;  // Full form (com.example.MainActivity)
    
    // CODER7 WAVE-3 (AOSP IntentFilter.matchData model): a <data> child of
    // an <intent-filter> — mimeType/scheme/host/pathPrefix are the match
    // dimensions the dispatch (broadcast) and resolution (activity/service)
    // laws consult. path/pathPattern remain unmodeled (documented).
    struct DataSpec {
        std::string mime_type;
        std::string scheme;
        std::string host;
        std::string path_prefix;
    };

    // All activities found
    struct ActivityInfo {
        std::string name;
        bool is_main_activity = false;
        bool is_launcher = false;
        // CODER7 WAVE-3 (AOSP PackageParser.ApplicationInfo.isEnabled /
        // PackageItemInfo chain): android:enabled on the component — a
        // disabled component is invisible to every resolution and delivery
        // law (PackageManager.MATCH_ENABLEDCOMPONENTS semantics). The
        // attribute defaults to true when absent.
        bool enabled = true;
        bool enabled_declared = false;
        // CONT-102 (F-NEW-425): per-activity android:exported +
        // android:launchMode (AOSP PackageParser.ActivityInfo laws).
        // exported_declared distinguishes "manifest said exported=false"
        // from "attribute absent" (the AOSP-31+ default is false; the
        // pre-31 default granted filter-carrying activities true — the
        // runtime serves the declared value verbatim and defaults false).
        bool exported = false;
        bool exported_declared = false;
        int launch_mode = 0;  // 0 standard, 1 singleTop, 2 singleTask, 3 singleInstance
        // CODER7 WAVE-12 (AOSP PackageParser.ActivityInfo →
        // ActivityInfo.parentActivityName, R.attr#parentActivityName):
        // the parent activity class as written in the manifest (relative
        // ".Foo" forms resolved by the engine transfer law). The
        // TaskStackBuilder.addParentStack walk consumes it (AOSP: each
        // step new ComponentName(info.packageName, parentActivity)).
        std::string parent_activity_name;
        // S123 ACTION-RESOLVE law: every <action android:name> declared by
        // this activity's <intent-filter> elements (AOSP PackageParser
        // keeps the full filter set per activity; the runtime needs the
        // action→activity map to resolve implicit/action-string Intents).
        std::vector<std::string> actions;
        // CODER7 WAVE-3: per-activity filter records — the matchable unit
        // for the resolution laws (resolveActivity/queryIntentActivities
        // with MATCH_DEFAULT_ONLY requires CATEGORY_DEFAULT on the MATCHING
        // filter; the union field above cannot express that).
        struct FilterInfo {
            std::vector<std::string> actions;
            std::vector<std::string> categories;
            // CODER7 WAVE-8 L4: android:priority on the filter (AOSP
            // IntentFilter.getPriority) — the resolution ordering refines
            // by it (higher priority wins; same priority ⇒ ingest order).
            int priority = 0;
            std::vector<DataSpec> datas;
        };
        std::vector<FilterInfo> filters;
        // CONT-68 (F-NEW-366): per-activity android:theme (AOSP
        // ActivityInfo.theme — the raw @resid from the AXML REFERENCE;
        // 0 = unset). The effective activity theme follows the
        // ActivityInfo.getThemeResource law: activity theme, else the
        // <application android:theme>. Previously only the MAIN
        // activity's theme was kept (S68 W2), so second activities and
        // splash-style launchers resolved against the wrong theme bag
        // (Privacy Friendly Memory/Notes: platform SplashTheme seeds the
        // launch base theme while MainActivity's AppCompat theme is the
        // one createSubDecor must see).
        uint32_t theme_resid = 0;
        // F-094 companion: plain-text manifests carry android:theme as a
        // reference string ("@style/AppTheme.NoActionBar") — resolved via
        // ARSC find_id at use time (no ARSC access inside the parser).
        std::string theme_ref;
        // ── F-NEW-875 (S39, #599): AOSP ActivityInfo.labelRes /
        // nonLocalizedLabel — android:label on the COMPONENT. AOSP
        // ActivityThread.performLaunchActivity loads the activity title
        // through ActivityInfo.loadLabel BEFORE attach: the component's
        // own label (nonLocalizedLabel literal, else labelRes resolved
        // through Resources), falling back to the application label.
        // The engine previously kept ONLY the application label (A7), so
        // Activity.getTitle() answered "" and the appcompat
        // setSupportActionBar-inline chain (CPU Stats PreviewActivity →
        // ToolbarWidgetWrapper title) never received the "CPU Stats"
        // title. REFERENCE form → label_resid (identity); literal →
        // non_localized_label; plain-text "@string/x" → label_ref.
        uint32_t label_resid = 0;
        std::string label_ref;
        std::string non_localized_label;
    };
    std::vector<ActivityInfo> activities;
    
    // F-116 (R-NEW-384 family): <meta-data> name/value pairs — AOSP
    // PackageItemInfo.metaData contract (application level + per-activity).
    std::vector<std::pair<std::string, std::string>> application_meta_data;
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> activity_meta_data;

    // 371-CLOSEOUT: component <meta-data> with RESOURCE references (AOSP
    // PackageParser law). Every manifest component (application, activity,
    // activity-alias, provider, service, receiver) can declare <meta-data>
    // children; android:resource="@xml/foo" arrives as an AXML TYPE_REFERENCE
    // (0x01) and AOSP stores the RESOLVED INTEGER resource id in the Bundle.
    // androidx FileProvider.parsePathStrategy → ProviderInfo.loadXmlMetaData
    // reads exactly this (metaData.getInt("android.support.FILE_PROVIDER_PATHS")
    // → pm.getXml(resid)); without the resource capture the lookup returns
    // null and every FileProvider-declaring app dies at provider install
    // (Suntimes CalculatorProvider.onCreate chain = first divergence).
    struct MetaDataEntry {
        std::string name;
        std::string value;         // android:value raw string (may be empty)
        bool has_resource = false; // android:resource present
        uint32_t resource_id = 0;  // resolved AXML reference id (has_resource)
    };
    // key = component class (dotted or descriptor form as written); "" =
    // application level. Value/string entries AND resource entries unified.
    std::map<std::string, std::vector<MetaDataEntry>> component_meta_data;
    
    // Permissions
    std::vector<std::string> permissions;
    
    // Uses features
    std::vector<std::string> uses_features;
    
    // Application info
    std::string application_label;
    std::string application_name;  // EXP-093/F005: android:name attribute
    // S75 FOUNDATION (A7): <application android:label> / android:icon as a
    // REFERENCE (aapt compiles "@string/app_name" / "@mipmap/ic_launcher"
    // to a typed REFERENCE whose id sits in the attr data word). AOSP
    // PackageParser keeps the resid on ApplicationInfo (labelRes /
    // icon) — it NEVER degrades the reference to a literal string.
    // Previously the REFERENCE fell through get_attribute_value's
    // "@0x…" branch, so application_label read back as the literal
    // "@0x7f0a0000" and the icon attr was not parsed at all.
    uint32_t application_label_resid = 0;
    uint32_t application_icon_resid = 0;
    // VISUAL-CAMPAIGN G49: <application android:theme> raw resource id
    // (attribute 0x01010000, REFERENCE value) — the style whose
    // windowBackground item paints the window behind all content.
    uint32_t application_theme_resid = 0;
    // S68 W2 (A1/A10): per-ACTIVITY android:theme override (AOSP
    // ActivityInfo.theme — overrides <application android:theme> for the
    // activity's window/theme resolution). Captured for the MAIN activity.
    uint32_t activity_theme_resid = 0;
    std::string activity_theme_ref;   // plain-text manifest fallback
    // F-094 (R-NEW-327): plain-text manifests store android:theme as a
    // REFERENCE STRING ("@style/AppTheme.NoActionBar") — no binary attr
    // id exists. The resolver turns the name into a resid through the
    // ARSC (find_id) when application_theme_resid is 0.
    std::string application_theme_ref;
    bool has_application = false;
    
    // Raw data access
    bool parse_success = false;
    std::string error_message;

    // #835 Slice 1 (finding A): explicit decode quality. `partial` marks a
    // decode that produced a usable element stream but hit recoverable loss
    // (trailing truncation after elements, string-pool warnings). Callers
    // must surface PARTIAL instead of silently claiming a clean decode.
    // recoverable_warnings counts the loss sites (report evidence).
    bool partial = false;
    int recoverable_warnings = 0;

    // S-1 FIX (LOADING-CAMPAIGN): manifest <provider> components (AOSP
    // PackageParser keeps every <provider> android:name; ActivityThread
    // installs them BEFORE Application.onCreate — androidx.startup's
    // InitializationProvider runs its init chain in that window).
    struct ProviderInfo {
        std::string name;         // android:name (class, short or full)
        std::string authorities;  // android:authorities (identity only)
        // #371 PHASE D fix (probe-discovered, generic): AOSP PackageParser
        // parses android:grantUriPermissions into ProviderInfo —
        // androidx FileProvider.attachInfo REQUIRES it to be true and
        // throws SecurityException("Provider must grant uri permissions")
        // otherwise. Without this field every FileProvider app died at
        // install (notes_secuso SplashActivity chain = first divergence).
        bool grant_uri_permissions = false;
        bool exported = false;
        // CODER7 WAVE-3: android:enabled — a disabled provider is not
        // published (resolveContentProvider answers null).
        bool enabled = true;
        bool enabled_declared = false;
        // CODER7 WAVE-8 L1: android:readPermission / android:writePermission
        // (AOSP PackageParser.Provider → ProviderInfo; the ContentProvider
        // transport gates each CRUD op on them — checkContentProviderAccess).
        std::string read_permission;
        std::string write_permission;
        // CODER7 WAVE-11 (AOSP PackageParser.Provider parses the
        // provider's <intent-filter> children into ProviderIntentResolver
        // — PackageManager.queryIntentContentProviders matches against
        // THEM). Additive per-filter capture (actions/categories/datas),
        // same shape the service/receiver filters already use.
        struct FilterInfo {
            std::vector<std::string> actions;
            std::vector<std::string> categories;
            std::vector<DataSpec> datas;
        };
        std::vector<FilterInfo> filters;
    };
    std::vector<ProviderInfo> providers;

    // GATE A (issue #370 §12): <service> / <receiver> components (AOSP
    // PackageParser keeps every manifest component; an agent must answer
    // what is installed WITHOUT rendering — GATE A ≠ GATE B). Additive
    // parse: name + declared intent-filter <action> strings, manifest order.
    struct ServiceInfo {
        std::string name;
        std::vector<std::string> actions;
        // CODER7 ORDERED-BCAST/SVC law: AOSP PackageParser parses the
        // component-level attributes android:exported and android:permission
        // on <service> (ServiceInfo.exported / ServiceInfo.permission).
        // Additive capture; exported=false when the attr is absent and the
        // component has NO intent-filter (AOSP exported-default law).
        bool exported = false;
        bool has_exported_attr = false;
        // CODER7 WAVE-3: android:enabled (AOSP disabled-components law) +
        // per-filter matchable records for resolveService/queryIntentServices.
        bool enabled = true;
        bool enabled_declared = false;
        // CODER7 WAVE-12 (AOSP PackageParser.Service →
        // ServiceInfo.foregroundServiceType, R.attr#foregroundServiceType):
        // the manifest-declared FGS type bitmask. aapt2 compiles the flag
        // attribute to an INT (the OR of the named types, e.g.
        // "dataSync|location" → 1|8 = 9); the reader accepts the compiled
        // INT form verbatim and the string form by name. 0 = no type
        // declared (AOSP ServiceInfo.FOREGROUND_SERVICE_TYPE_NONE).
        int foreground_service_type = 0;
        struct FilterInfo {
            std::vector<std::string> actions;
            std::vector<std::string> categories;
            std::vector<DataSpec> datas;
        };
        std::vector<FilterInfo> filters;
        std::string permission;
    };
    struct ReceiverInfo {
        std::string name;
        std::vector<std::string> actions;
        // CODER7 ORDERED-BCAST law: AOSP PackageParser parses per-filter
        // android:priority (IntentFilter.getPriority) and per-receiver
        // android:exported / android:permission
        // (ReceiverInfo.exported / ReceiverInfo.permission). The receiver's
        // recorded priority is the MAX across its intent-filters (dispatch
        // simplification, documented: single-filter receivers — the norm —
        // are exact). Categories are the union across the receiver's
        // filters (AOSP IntentFilter.matchCategories: every intent category
        // must be declared by the filter).
        int priority = 0;
        bool exported = false;
        bool has_exported_attr = false;
        std::string permission;
        std::vector<std::string> categories;
        // CODER7 WAVE-2 per-filter model: AOSP PackageParser records EVERY
        // <intent-filter> as its own matchable unit (own actions, own
        // categories, own priority). The receiver-level fields above keep
        // their union/MAX semantics for the existing consumers; the ordered
        // dispatch now reads the per-filter records.
        struct FilterInfo {
            std::vector<std::string> actions;
            std::vector<std::string> categories;
            int priority = 0;
            // CODER7 WAVE-3: the filter's <data> match dimensions
            // (IntentFilter.matchData: MIME half + scheme/host/pathPrefix
            // half).
            std::vector<DataSpec> datas;
        };
        std::vector<FilterInfo> filters;
        // CODER7 WAVE-3: android:enabled (disabled receivers are not
        // delivered).
        bool enabled = true;
        bool enabled_declared = false;
    };
    std::vector<ServiceInfo> services;
    std::vector<ReceiverInfo> receivers;
};

// AXML chunk header
#pragma pack(push, 1)
struct AxmlChunkHeader {
    uint16_t type;
    uint16_t header_size;
    uint32_t size;  // Including header
};
#pragma pack(pop)

// AXML header
#pragma pack(push, 1)
struct AxmlHeader {
    uint32_t magic;          // 0x00080003
    AxmlChunkHeader header;
};
#pragma pack(pop)

// String pool header
#pragma pack(push, 1)
struct AxmlStringPoolHeader {
    AxmlChunkHeader chunk;
    uint32_t string_count;
    uint32_t style_count;
    uint32_t flags;
    uint32_t strings_start;
    uint32_t styles_start;
};
#pragma pack(pop)

// Resource ID array header
#pragma pack(push, 1)
struct AxmlResourceIdsHeader {
    AxmlChunkHeader chunk;
    // Followed by uint32_t ids[]
};
#pragma pack(pop)

// Start namespace element
// EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
// Per AOSP frameworks/base/libs/androidfw/include/androidfw/ResourceTypes.h,
// ResXMLTree_node extends ResChunk_header with two extra fields:
//   uint32_t lineNumber;
//   uint32_t comment;
// All XML element chunk types (namespace/element/cdata) inherit these
// fields. The previous code omitted them, causing every field after the
// chunk_header to be read from the wrong offset (off-by-8).
#pragma pack(push, 1)
struct AxmlStartNamespace {
    AxmlChunkHeader chunk;     // 8 bytes (offset 0)
    uint32_t lineNumber;       // 4 bytes (offset 8)  — was MISSING
    uint32_t comment;          // 4 bytes (offset 12) — was MISSING
    uint32_t prefix_index;    // 4 bytes (offset 16)
    uint32_t uri_index;        // 4 bytes (offset 20)
};
#pragma pack(pop)

// End namespace element
#pragma pack(push, 1)
struct AxmlEndNamespace {
    AxmlChunkHeader chunk;     // 8 bytes
    uint32_t lineNumber;       // 4 bytes — was MISSING
    uint32_t comment;          // 4 bytes — was MISSING
    uint32_t prefix_index;
    uint32_t uri_index;
};
#pragma pack(pop)

// Start element
// AOSP ResXMLTree_attrExt layout (44-byte total struct, but headerSize in
// the chunk header is 16 — only ResXMLTree_node part is counted as the
// "header" by AAPT2; the attrExt-specific fields are part of the body).
#pragma pack(push, 1)
struct AxmlStartElement {
    AxmlChunkHeader chunk;            // 8 bytes (offset 0)
    uint32_t lineNumber;              // 4 bytes (offset 8)  — was MISSING
    uint32_t comment;                 // 4 bytes (offset 12) — was MISSING
    uint32_t namespace_index;        // 4 bytes (offset 16)
    uint32_t name_index;             // 4 bytes (offset 20)
    uint16_t attribute_start;        // 2 bytes (offset 24) — was MISSING
    uint16_t attribute_size;         // 2 bytes (offset 26) — was MISSING
    uint16_t attribute_count;        // 2 bytes (offset 28)
    uint16_t id_attribute_index;     // 2 bytes (offset 30) — was class_attribute_index
    uint16_t class_attribute_index;  // 2 bytes (offset 32)
    uint16_t style_attribute_index;   // 2 bytes (offset 34) — was MISSING
};
#pragma pack(pop)

// End element
#pragma pack(push, 1)
struct AxmlEndElement {
    AxmlChunkHeader chunk;     // 8 bytes
    uint32_t lineNumber;       // 4 bytes — was MISSING
    uint32_t comment;          // 4 bytes — was MISSING
    uint32_t namespace_index;
    uint32_t name_index;
};
#pragma pack(pop)

// Attribute data
// EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
// Per AOSP ResourceTypes.h, ResXMLTree_attribute is:
//   ns(4) + name(4) + rawValue(4) + Res_value{size(2)+res0(1)+dataType(1)+data(4)}
// The previous struct read Res_value's first 4 bytes as a single u32
// "value_type", which conflated size, res0, and dataType. The actual
// dataType is in the HIGH byte (byte 3) of that u32 when read as LE.
// Code that checks `value_type == AxmlDataType::STRING` therefore never
// matched, because the comparison was against the low 8 bits (size=8)
// not the high 8 bits (dataType=1 for STRING).
#pragma pack(push, 1)
struct AxmlAttribute {
    uint32_t namespace_index;        // 4 bytes (offset 0)
    uint32_t name_index;              // 4 bytes (offset 4)
    uint32_t value_string_index;     // 4 bytes (offset 8) — rawValue, string index or -1
    uint16_t value_size;             // 2 bytes (offset 12) — size of Res_value (always 8)
    uint8_t  value_res0;             // 1 byte  (offset 14) — always 0
    uint8_t  value_data_type;        // 1 byte  (offset 15) — Res_value dataType
    uint32_t value_data;              // 4 bytes (offset 16) — Res_value data
};
#pragma pack(pop)

/**
 * Binary XML (AXML) Parser for AndroidManifest.xml
 * 
 * Android uses a custom binary XML format in APKs to save space and
 * improve parsing speed. This class decodes that format.
 */
class ManifestReader {
public:
    ManifestReader();
    ~ManifestReader();
    
    /**
     * Parse binary manifest data
     * @param data Raw bytes of AndroidManifest.xml from APK
     * @return ManifestInfo structure with parsed data
     */
    ManifestInfo parse(const std::vector<uint8_t>& data);

    /**
     * S75 FOUNDATION (A7): resolve a manifest REFERENCE resid through the
     * app's resources.arsc (AOSP PackageParser law: ApplicationInfo.labelRes
     * resolves through Resources.getText at loadLabel() time — the resid is
     * kept on the info object, resolution happens where Resources exist).
     * Returns std::nullopt when the resid resolves to nothing (resolution
     * failure is REPORTED, never invented).
     */
    static std::optional<std::string> resolve_resid_string(
        uint32_t resid, const resources::ArscParser& arsc);
    
    /**
     * Get raw string pool (for debugging)
     */
    const std::vector<std::string>& get_strings() const { return strings_; }
    
    /**
     * Set verbose logging
     */
    void set_verbose(bool verbose) { verbose_ = verbose; }

private:
    // Parsing methods
    bool parse_header(const uint8_t* data, size_t size);
    bool parse_string_pool(const uint8_t* chunk, size_t size);
    bool parse_resource_ids(const uint8_t* chunk, size_t size);
    bool parse_element(const uint8_t* data, size_t size, size_t& offset);
    
    // String pool helpers
    std::string get_string(size_t index) const;
    // (decode_string_length removed — FIND-REUSE-004 moved pool entry
    //  decoding into resources/string_pool.cpp, AOSP decodeLength law)
    
    // Namespace tracking
    void push_namespace(const std::string& prefix, const std::string& uri);
    void pop_namespace();
    std::string resolve_namespace(uint32_t ns_index) const;
    
    // Element processing
    void process_start_element(const std::string& ns, const std::string& name,
                               const std::vector<AxmlAttribute>& attrs);
    void process_end_element(const std::string& ns, const std::string& name);
    
    // Attribute helpers
    std::string get_attribute_value(const std::vector<AxmlAttribute>& attrs, 
                                    const std::string& name) const;
    int get_attribute_int(const std::vector<AxmlAttribute>& attrs,
                          const std::string& name) const;
    
    // Logging
    void log(const std::string& message);
    
    // Utility helpers
    static std::string int_to_hex(uint32_t value);
    
    // Plain XML parser for non-binary manifests
    ManifestInfo parse_plain_xml(const std::vector<uint8_t>& data);
    
    // State
    std::vector<std::string> strings_;
    std::vector<uint32_t> resource_ids_;
    
    // Namespace stack: {prefix -> uri}
    std::vector<std::map<std::string, std::string>> namespace_stack_;
    
    // Current parsing state
    ManifestInfo result_;
    int depth_ = 0;
    bool in_activity_ = false;
    // GATE A: <service>/<receiver> component context (actions routing).
    bool in_service_ = false;
    bool in_receiver_ = false;
    // 371-CLOSEOUT: <provider> component context + unified component key for
    // <meta-data> capture (AOSP PackageParser: meta-data attaches to whatever
    // component element it is nested inside).
    bool in_provider_ = false;
    std::string current_provider_name_;
    std::string current_service_name_;
    std::string current_receiver_name_;
    uint32_t activity_theme_resid_pending_ = 0;   // S68 W2: android:theme of the element being parsed
    std::string activity_theme_ref_pending_;      // CONT-68: plain-text theme ref of the element being parsed
    std::string current_activity_name_;
    std::string current_activity_target_;  // EXP-038: targetActivity for activity-alias
    bool activity_has_main_action_ = false;
    bool activity_has_launcher_category_ = false;
    // F-NEW-643 (S235-1, #588 Wave-5 lane): MAIN+HOME launch gate —
    // home-screen apps (ADW.Launcher) carry android.intent.category.HOME
    // with NO LAUNCHER category; AOSP Intent.resolveActivity treats
    // MAIN+HOME as a launchable entry point.
    bool activity_has_home_category_ = false;
    
    // #835 Slice 1 continuation (findings A/B/C): recoverable-loss flags.
    // Every one of these escalates the binary-AXML verdict to PARTIAL —
    // a clean DECODED requires the WHOLE document to decode lawfully.
    // Reset per parse().
    bool attributes_truncated_ = false;    // attr array truncated/invalid
    size_t attributes_lost_elements_ = 0;  // elements whose attrs were cut
    bool resource_map_failed_ = false;     // RESOURCE_MAP chunk failed
    bool declared_size_overrun_ = false;   // declared size > actual bytes
    uint32_t declared_size_ = 0;           // outer header declared size

    bool verbose_ = false;
};

} // namespace apk
} // namespace miniandroid

#endif // MINIANDROID_MANIFEST_READER_H

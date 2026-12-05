/**
 * @file shared_prefs.cpp
 * @brief Implementation of Android SharedPreferences compatibility layer
 * 
 * @description
 * Complete implementation of persistent key-value storage using XML files.
 * Compatible with Android's SharedPreferences XML format for interoperability.
 * 
 * Key Implementation Details:
 * - XML parsing: Custom lightweight parser (no external dependencies)
 * - Thread safety: std::shared_mutex for read-write locking
 * - Atomic writes: Write to temp file, then rename
 * - Memory model: Load-once, read-from-memory, write-on-commit
 * 
 * @author EXP-037 Development (Phase A, Week 2)
 * @date 2026-08-14
 * @version 1.0.0
 * 
 * @license MIT
 */

#include "shared_prefs.h"
#include "../storage/data_root.h"
#include "../diagnostics/file_io_trace.h"
#include <iostream>
// F754-P1 (#754 audit): durable-commit support — write → fsync(file) →
// rename → fsync(dir). POSIX on Linux; MSVC _commit on the Windows port.
#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#define MA_FSYNC(fd) _commit(fd)
#else
#include <fcntl.h>
#include <unistd.h>
#define MA_FSYNC(fd) fsync(fd)
#endif
#include <algorithm>
#include <cstring>
#include <ctime>
#include <cassert>
#include <thread>
#include <future>
#include <shared_mutex>

namespace AndroidAPI {

// ============================================================================
// SHARED PREFERENCES EDITOR IMPLEMENTATION
// ============================================================================

SharedPreferencesEditor::SharedPreferencesEditor(SharedPreferences* prefs)
    : m_prefs(prefs)
    , m_clear_all(false) {
    assert(prefs != nullptr);
}

SharedPreferencesEditor& SharedPreferencesEditor::putString(
    const std::string& key, const std::string& value) {
    m_puts[key] = PrefValue::fromString(value);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putString(
    const std::string& key, std::string&& value) {
    m_puts[key] = PrefValue::fromString(std::move(value));
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putInt(
    const std::string& key, int32_t value) {
    m_puts[key] = PrefValue::fromInt(value);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putLong(
    const std::string& key, int64_t value) {
    m_puts[key] = PrefValue::fromLong(value);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putFloat(
    const std::string& key, float value) {
    m_puts[key] = PrefValue::fromFloat(value);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putBoolean(
    const std::string& key, bool value) {
    m_puts[key] = PrefValue::fromBoolean(value);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::putStringSet(
    const std::string& key, const std::set<std::string>& values) {
    m_puts[key] = PrefValue::fromStringSet(values);
    m_modified_keys.insert(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::remove(const std::string& key) {
    // Mark for removal by storing empty string (special handling in commit)
    m_removes.insert(key);
    m_modified_keys.insert(key);
    // Remove from puts if it was added then removed
    m_puts.erase(key);
    return *this;
}

SharedPreferencesEditor& SharedPreferencesEditor::clear() {
    m_clear_all = true;
    m_modified_keys.clear();  // All keys will be modified
    return *this;
}

bool SharedPreferencesEditor::hasPendingChanges() const {
    return !m_puts.empty() || !m_removes.empty() || m_clear_all;
}

size_t SharedPreferencesEditor::pendingChangeCount() const {
    size_t count = m_puts.size() + m_removes.size();
    if (m_clear_all) count++;  // Clear counts as one operation
    return count;
}

bool SharedPreferencesEditor::commit() {
    if (!m_prefs) {
        return false;
    }
    
    // Delegate to parent's apply method
    bool success = m_prefs->applyEditorChanges(*this);
    
    if (success) {
        // Notify listeners of changes
        m_prefs->notifyListeners(m_modified_keys);
        
        // Clear pending changes after successful commit
        m_puts.clear();
        m_removes.clear();
        m_modified_keys.clear();
        m_clear_all = false;
    }
    
    return success;
}

void SharedPreferencesEditor::apply() {
    // AUDIT-M1 (2026-11-23): the "fire and forget" here was a lie —
    // std::async's returned future was DISCARDED, and per [futures.states]
    // the destructor of an async future BLOCKS until the task finishes, so
    // apply() was fully synchronous anyway (plus a wasted thread hop and
    // a raw-pointer capture whose safety was accidental). The honest law
    // (documented): the runtime is single-threaded-deterministic, so apply
    // commits synchronously — identical observable behavior, no phantom
    // async promise, no dangling-capture risk.
    auto prefs_ptr = m_prefs;
    auto modified_keys = m_modified_keys;

    // Clear local state immediately (apply is non-blocking)
    auto puts_copy = std::move(m_puts);
    auto removes_copy = std::move(m_removes);
    bool clear_all_flag = m_clear_all;
    m_puts.clear();
    m_removes.clear();
    m_modified_keys.clear();
    m_clear_all = false;

    {
        std::lock_guard<std::shared_mutex> lock(prefs_ptr->m_rw_lock);

        if (clear_all_flag) {
            prefs_ptr->m_data.clear();
        }

        for (const auto& key : removes_copy) {
            prefs_ptr->m_data.erase(key);
        }

        for (const auto& [key, value] : puts_copy) {
            prefs_ptr->m_data[key] = value;
        }

        // Save to file
        prefs_ptr->saveToFile();
    }

    // Listener notification: synchronous, same channel as commit()
    // (the old async body skipped it entirely).
    if (!modified_keys.empty()) prefs_ptr->notifyListeners(modified_keys);
}


// ============================================================================
// SHARED PREFERENCES IMPLEMENTATION - CONSTRUCTION
// ============================================================================

SharedPreferences::SharedPreferences(
    const std::string& package_name,
    const std::string& prefs_name,
    const std::string& base_path)
    : m_package_name(package_name)
    , m_name(prefs_name) {
    
    // Construct path: <base_path>/<package>/shared_prefs/<name>.xml
    // F-NEW-234: when the caller did not pin an explicit base path (the
    // "runtime/data" default sentinel), the AOSP ContextImpl law applies —
    // prefs live under the RUNNING package's private data dir
    // <data-root>/data/data/<pkg>/shared_prefs/.
    fs::path base(base_path);
    fs::path pkg_dir =
        (base_path == "runtime/data")
            ? Storage::context_dir("shared_prefs")
            : base / package_name / "shared_prefs";
    // AUDIT-C6 (2026-11-23): the prefs name rode verbatim into the host
    // path — fs::path operator/ with an ABSOLUTE rhs REPLACES the whole
    // prefix and a "../" rhs walks out of shared_prefs entirely. A prefs
    // name is a single path token: keep [A-Za-z0-9._-], defuse everything
    // else (same law as the AOSP ContextImpl.makeFilename separator
    // rejection and the app_runtime arm of this fix).
    std::string prefs_token;
    for (char c : prefs_name)
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')
            prefs_token.push_back(c);
    // Collapse consecutive dots — a filtered traversal name must never
    // still contain a ".." substring.
    std::string prefs_collapsed;
    for (char c : prefs_token) {
        if (c == '.' && !prefs_collapsed.empty() && prefs_collapsed.back() == '.')
            continue;
        prefs_collapsed.push_back(c);
    }
    if (prefs_collapsed.empty()) prefs_collapsed = "default";
    m_file_path = pkg_dir / (prefs_collapsed + ".xml");
    
    // Ensure directory exists
    fs::create_directories(pkg_dir);
    miniandroid::diagnostics::FileIoTrace::instance().record(
        "MKDIR", pkg_dir.string(), true, "SharedPreferences.ctor",
        package_name);
    
    // Load existing data if file exists
    if (fs::exists(m_file_path)) {
        loadFromFile();
    }
}

SharedPreferences::SharedPreferences(const fs::path& xml_file)
    : m_package_name("custom")
    , m_name(xml_file.stem().string())
    , m_file_path(xml_file) {
    
    // Ensure parent directory exists
    fs::create_directories(m_file_path.parent_path());
    
    // Load existing data if file exists
    if (fs::exists(m_file_path)) {
        loadFromFile();
    }
}


// ============================================================================
// READ OPERATIONS
// ============================================================================

std::string SharedPreferences::getString(
    const std::string& key, const std::string& def_value) const {
    
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::STRING) {
        m_last_error = "Type mismatch: expected STRING for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asString();
}

int32_t SharedPreferences::getInt(const std::string& key, int32_t def_value) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::INT) {
        m_last_error = "Type mismatch: expected INT for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asInt();
}

int64_t SharedPreferences::getLong(const std::string& key, int64_t def_value) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::LONG) {
        m_last_error = "Type mismatch: expected LONG for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asLong();
}

float SharedPreferences::getFloat(const std::string& key, float def_value) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::FLOAT) {
        m_last_error = "Type mismatch: expected FLOAT for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asFloat();
}

bool SharedPreferences::getBoolean(const std::string& key, bool def_value) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::BOOLEAN) {
        m_last_error = "Type mismatch: expected BOOLEAN for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asBoolean();
}

std::set<std::string> SharedPreferences::getStringSet(
    const std::string& key, const std::set<std::string>& def_value) const {
    
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    auto it = m_data.find(key);
    if (it == m_data.end()) {
        return def_value;
    }
    
    if (it->second.type != PrefType::STRING_SET) {
        m_last_error = "Type mismatch: expected STRING_SET for key '" + key + "'";
        return def_value;
    }
    
    return it->second.asStringSet();
}


// ============================================================================
// QUERY OPERATIONS
// ============================================================================

bool SharedPreferences::contains(const std::string& key) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    return m_data.find(key) != m_data.end();
}

std::set<std::string> SharedPreferences::getAllKeys() const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    std::set<std::string> keys;
    for (const auto& [key, value] : m_data) {
        keys.insert(key);
    }
    return keys;
}

std::map<std::string, PrefValue> SharedPreferences::getAll() const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    return m_data;  // Copy the entire map
}

size_t SharedPreferences::size() const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    return m_data.size();
}

bool SharedPreferences::isEmpty() const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    return m_data.empty();
}


// ============================================================================
// EDITOR OPERATIONS
// ============================================================================

SharedPreferencesEditor SharedPreferences::edit() {
    return SharedPreferencesEditor(this);
}


// ============================================================================
// LISTENER REGISTRATION
// ============================================================================

void SharedPreferences::registerOnSharedPreferenceChangeListener(
    OnSharedPreferenceChangeListener listener) {
    
    std::unique_lock<std::shared_mutex> lock(m_rw_lock);
    m_listeners.push_back(listener);
}

void SharedPreferences::unregisterOnSharedPreferenceChangeListener(
    OnSharedPreferenceChangeListener listener) {

    std::unique_lock<std::shared_mutex> lock(m_rw_lock);

    // AUDIT-M2 (2026-11-23): the erase-remove predicate was literally
    // `return false;` and the body then ran m_listeners.clear() —
    // unregistering ONE listener silently detached EVERY observer.
    // std::function gives no identity for closures, so a full match is
    // not recoverable at this layer; the honest behavior is a best-effort
    // single-entry removal: function-pointer targets compare by address,
    // everything else is left registered (documented boundary) — and
    // NEVER a blanket clear.
    if (!listener) return;
    if (m_listeners.empty()) return;
    if (listener.target_type() == m_listeners.front().target_type()) {
        void* want = nullptr;
        if (auto* fp = listener.template target<
                void (*)(SharedPreferences*,
                         const std::string&)>())
            want = (void*)fp;
        for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it) {
            void* have = nullptr;
            if (auto* fp = it->template target<
                    void (*)(SharedPreferences*,
                             const std::string&)>())
                have = (void*)fp;
            if (want && have && want == have) {
                m_listeners.erase(it);
                return;
            }
        }
    }
}


// ============================================================================
// FILE OPERATIONS
// ============================================================================

bool SharedPreferences::reload() {
    std::unique_lock<std::shared_mutex> lock(m_rw_lock);
    m_data.clear();
    return loadFromFile();
}

fs::path SharedPreferences::getFilePath() const {
    return m_file_path;
}

std::string SharedPreferences::getPackageName() const {
    return m_package_name;
}

std::string SharedPreferences::getName() const {
    return m_name;
}

bool SharedPreferences::fileExists() const {
    return fs::exists(m_file_path);
}

bool SharedPreferences::deleteFile() {
    std::unique_lock<std::shared_mutex> lock(m_rw_lock);
    
    if (fs::exists(m_file_path)) {
        m_data.clear();
        return fs::remove(m_file_path);
    }
    return true;  // Already doesn't exist
}


// ============================================================================
// DEBUG / DIAGNOSTICS
// ============================================================================

void SharedPreferences::debugPrint(bool verbose) const {
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    
    std::cout << "=== SharedPreferences Debug Info ===" << std::endl;
    std::cout << "Package: " << m_package_name << std::endl;
    std::cout << "Name: " << m_name << std::endl;
    std::cout << "File: " << m_file_path.string() << std::endl;
    std::cout << "Exists: " << (fs::exists(m_file_path) ? "Yes" : "No") << std::endl;
    std::cout << "Entries: " << m_data.size() << std::endl;
    std::cout << std::endl;
    
    if (verbose || m_data.size() <= 20) {
        std::cout << "Contents:" << std::endl;
        std::cout << "--------------------------------" << std::endl;
        
        for (const auto& [key, value] : m_data) {
            std::cout << "  [";
            switch (value.type) {
                case PrefType::STRING:    std::cout << "STRING"; break;
                case PrefType::INT:       std::cout << "INT"; break;
                case PrefType::LONG:      std::cout << "LONG"; break;
                case PrefType::FLOAT:     std::cout << "FLOAT"; break;
                case PrefType::BOOLEAN:   std::cout << "BOOL"; break;
                case PrefType::STRING_SET: std::cout << "SET"; break;
            }
            
            std::cout << "] " << key << " = ";
            
            switch (value.type) {
                case PrefType::STRING:
                    std::cout << "\"" << value.asString() << "\"";
                    break;
                case PrefType::INT:
                    std::cout << value.asInt();
                    break;
                case PrefType::LONG:
                    std::cout << value.asLong() << "L";
                    break;
                case PrefType::FLOAT:
                    std::cout << value.asFloat() << "f";
                    break;
                case PrefType::BOOLEAN:
                    std::cout << (value.asBoolean() ? "true" : "false");
                    break;
                case PrefType::STRING_SET: {
                    std::cout << "{";
                    auto set = value.asStringSet();
                    bool first = true;
                    for (const auto& s : set) {
                        if (!first) std::cout << ", ";
                        std::cout << "\"" << s << "\"";
                        first = false;
                    }
                    std::cout << "}";
                    break;
                }
            }
            std::cout << std::endl;
        }
    } else {
        std::cout << "(Too many entries to display, showing first 20)" << std::endl;
        int count = 0;
        for (const auto& [key, value] : m_data) {
            if (count++ >= 20) break;
            std::cout << "  " << key << std::endl;
        }
    }
    
    std::cout << "==================================" << std::endl;
}

bool SharedPreferences::validate() const {
    if (!fs::exists(m_file_path)) {
        return true;  // No file is valid (empty state)
    }
    
    std::ifstream file(m_file_path);
    if (!file.is_open()) {
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    // Try parsing - if it fails, file is invalid
    std::map<std::string, PrefValue> test_data;
    // We'd need to make parseXml non-const or create a test version
    // For now, just check basic XML structure
    std::string content = buffer.str();
    return content.find("<map>") != std::string::npos ||
           content.find("<map />") != std::string::npos;
}

std::string SharedPreferences::getLastError() const {
    // AUDIT-M1: read under the same lock the writers use (m_last_error is
    // mutated under m_rw_lock) — the unlocked read was a data-race face.
    std::shared_lock<std::shared_mutex> lock(m_rw_lock);
    return m_last_error;
}


// ============================================================================
// PRIVATE METHODS - EDITOR INTEGRATION
// ============================================================================

bool SharedPreferences::applyEditorChanges(const SharedPreferencesEditor& editor) {
    std::unique_lock<std::shared_mutex> lock(m_rw_lock);
    
    // Apply clear all first
    if (editor.m_clear_all) {
        m_data.clear();
    }
    
    // Apply removals
    for (const auto& key : editor.m_removes) {
        m_data.erase(key);
    }
    
    // Apply puts
    for (const auto& [key, value] : editor.m_puts) {
        m_data[key] = value;
    }
    
    // Save to file
    if (!saveToFile()) {
        m_last_error = "Failed to save preferences to file";
        return false;
    }
    
    return true;
}

void SharedPreferences::notifyListeners(const std::set<std::string>& keys) {
    // AUDIT-H3 (2026-11-23): `*keys.begin()` on an EMPTY set is UB — and
    // clear() empties m_modified_keys while commit() calls here
    // unconditionally, so the plain edit().clear().commit() chain
    // dereferenced end(). The signature carries a key by reference (no
    // AOSP-null channel), so the honest law is: no changed keys → no
    // notification.
    if (keys.empty()) return;
    // Make a copy of listeners under lock, then call outside lock
    std::vector<OnSharedPreferenceChangeListener> listeners_copy;
    {
        std::shared_lock<std::shared_mutex> lock(m_rw_lock);
        listeners_copy = m_listeners;
    }

    // Call each listener (outside lock to prevent deadlocks)
    for (auto& listener : listeners_copy) {
        try {
            listener(this, *keys.begin());  // first changed key (set is sorted)
        } catch (const std::exception& e) {
            std::cerr << "[SharedPreferences] Listener exception: " << e.what() << std::endl;
        }
    }
}


// ============================================================================
// XML I/O METHODS
// ============================================================================

bool SharedPreferences::loadFromFile() {
    if (!fs::exists(m_file_path)) {
        m_last_error = "File does not exist: " + m_file_path.string();
        return false;  // Not an error, just no file yet
    }
    
    std::ifstream file(m_file_path);
    if (!file.is_open()) {
        m_last_error = "Cannot open file for reading: " + m_file_path.string();
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    std::string content = buffer.str();
    if (content.empty()) {
        // Empty file is valid (no preferences)
        return true;
    }
    
    return parseXml(content);
}

bool SharedPreferences::saveToFile() {
    // Generate XML content
    std::string xml_content = generateXml();
    
    // Write to temporary file first (atomic write pattern), then make it
    // DURABLE before the rename: F754-P1 (#754 audit) — the previous chain
    // (ofstream close → rename) could lose the content on power loss
    // because close() reaches the page cache, not the platter, and the
    // rename may be journaled ahead of the data. AOSP AtomicFile law:
    // write temp → fsync(temp fd) → close → rename → fsync(parent dir).
    fs::path temp_path = m_file_path.string() + ".tmp";

    {
        const int fd = ::open(temp_path.c_str(),
                              O_WRONLY | O_CREAT | O_TRUNC, 0644);
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "WRITE", m_file_path.string(), fd >= 0,
            "SharedPreferences.saveToFile", m_package_name);
        if (fd < 0) {
            m_last_error = "Cannot open temp file for writing: " +
                           temp_path.string();
            return false;
        }
        const ssize_t wrc = ::write(fd, xml_content.data(),
                                    static_cast<size_t>(xml_content.size()));
        if (wrc < 0 ||
            static_cast<size_t>(wrc) != xml_content.size()) {
            m_last_error = "Write failed to temp file: " + temp_path.string();
            ::close(fd);
            fs::remove(temp_path);
            return false;
        }
        MA_FSYNC(fd);  // data durable BEFORE the rename publishes it
        ::close(fd);
    }

    // Atomic rename (works on most filesystems including Windows 10+)
    try {
        // On Windows, rename replaces existing file
        fs::rename(temp_path, m_file_path);
        // F754-P1: make the rename itself durable (fsync the parent dir).
        {
            const fs::path parent = m_file_path.parent_path();
            const int dfd = ::open(parent.c_str(), O_RDONLY);
            if (dfd >= 0) {
                MA_FSYNC(dfd);
                ::close(dfd);
            }
        }
    } catch (const std::exception& e) {
        m_last_error = std::string("Rename failed: ") + e.what();
        // Try to clean up temp file
        fs::remove(temp_path);
        return false;
    }
    
    return true;
}

bool SharedPreferences::parseXml(const std::string& content) {
    // Simple XML parser for Android SharedPreferences format
    // Handles: <map>, <string name="...">, <int name="..." value="..."/>,
    //          <long name="..." value="..."/>, <float name="..." value="..."/>,
    //          <boolean name="..." value="..."/>, <set name="...">
    
    size_t pos = 0;
    const size_t len = content.length();
    
    // Skip XML declaration if present
    if (content.find("<?xml") == 0) {
        pos = content.find("?>", pos);
        if (pos == std::string::npos) {
            m_last_error = "Malformed XML declaration";
            return false;
        }
        pos += 2;  // Skip ?>
    }
    
    // Find <map> element
    pos = content.find("<map", pos);
    if (pos == std::string::npos) {
        m_last_error = "Missing <map> element";
        return false;
    }
    
    // Check for self-closing <map /> (empty preferences)
    size_t map_end = content.find('>', pos);
    if (map_end == std::string::npos) {
        m_last_error = "Malformed <map> element";
        return false;
    }
    
    std::string map_tag(content, pos, map_end - pos + 1);
    if (map_tag.find("/>") != std::string::npos) {
        // Empty map, no preferences
        return true;  // Valid but empty
    }
    
    pos = map_end + 1;
    
    // Parse entries until </map>
    while (pos < len) {
        // Skip whitespace
        while (pos < len && (content[pos] == ' ' || content[pos] == '\n' || 
               content[pos] == '\r' || content[pos] == '\t')) {
            pos++;
        }
        
        if (pos >= len) break;
        
        // Check for end tag
        if (content.compare(pos, 6, "</map>") == 0) {
            break;  // Done parsing
        }
        
        // Expecting <element
        if (content[pos] != '<') {
            pos++;
            continue;
        }
        
        size_t elem_start = ++pos;
        
        // Find end of tag
        size_t elem_end = content.find('>', pos);
        if (elem_end == std::string::npos) {
            m_last_error = "Malformed element (missing >)";
            return false;
        }
        
        std::string element(content, elem_start, elem_end - elem_start);
        pos = elem_end + 1;
        
        // Determine element type and extract attributes
        bool self_closing = (element.back() == '/');
        if (self_closing) {
            element.pop_back();  // Remove trailing /
        }
        
        // Extract element type
        size_t space_pos = element.find(' ');
        std::string elem_type = (space_pos == std::string::npos) ? 
                                  element : element.substr(0, space_pos);
        
        // Extract name attribute
        std::string name_attr = "name=\"";
        size_t name_start = element.find(name_attr);
        if (name_start == std::string::npos) {
            m_last_error = "Missing name attribute in element";
            continue;  // Skip malformed entry
        }
        name_start += name_attr.length();
        size_t name_end = element.find('"', name_start);
        if (name_end == std::string::npos) {
            m_last_error = "Malformed name attribute";
            continue;
        }
        std::string key(element, name_start, name_end - name_start);
        
        // Handle based on element type
        if (elem_type == "string") {
            // <string name="key">value</string>
            if (self_closing) {
                m_data[key] = PrefValue::fromString("");
            } else {
                // Find closing tag
                std::string close_tag = "</string>";
                size_t value_end = content.find(close_tag, pos);
                if (value_end == std::string::npos) {
                    m_last_error = "Missing </string> closing tag";
                    continue;
                }
                
                std::string value(content, pos, value_end - pos);
                m_data[key] = PrefValue::fromString(unescapeXml(value));
                pos = value_end + close_tag.length();
            }
        }
        else if (elem_type == "int") {
            // <int name="key" value="123"/>
            std::string val_attr = "value=\"";
            size_t val_start = element.find(val_attr);
            if (val_start != std::string::npos) {
                val_start += val_attr.length();
                size_t val_end = element.find('"', val_start);
                if (val_end != std::string::npos) {
                    std::string val_str(element, val_start, val_end - val_start);
                    // GP-EXC-002 (issue #582): corrupt prefs XML must not terminate the
                    // host — checked parse, malformed value skipped honestly.
                    try {
                        m_data[key] = PrefValue::fromInt(
                            static_cast<int32_t>(std::stoi(val_str)));
                    } catch (...) {
                        std::cerr << "[GP-EXC-002] prefs int value malformed: "
                                  << val_str << " (skipped)" << std::endl;
                    }
                }
            }
        }
        else if (elem_type == "long") {
            // <long name="key" value="123456"/>
            std::string val_attr = "value=\"";
            size_t val_start = element.find(val_attr);
            if (val_start != std::string::npos) {
                val_start += val_attr.length();
                size_t val_end = element.find('"', val_start);
                if (val_end != std::string::npos) {
                    std::string val_str(element, val_start, val_end - val_start);
                    try {
                        m_data[key] = PrefValue::fromLong(std::stoll(val_str));
                    } catch (...) {
                        std::cerr << "[GP-EXC-002] prefs long value malformed: "
                                  << val_str << " (skipped)" << std::endl;
                    }
                }
            }
        }
        else if (elem_type == "float") {
            // <float name="key" value="3.14"/>
            std::string val_attr = "value=\"";
            size_t val_start = element.find(val_attr);
            if (val_start != std::string::npos) {
                val_start += val_attr.length();
                size_t val_end = element.find('"', val_start);
                if (val_end != std::string::npos) {
                    std::string val_str(element, val_start, val_end - val_start);
                    try {
                        m_data[key] = PrefValue::fromFloat(std::stof(val_str));
                    } catch (...) {
                        std::cerr << "[GP-EXC-002] prefs float value malformed: "
                                  << val_str << " (skipped)" << std::endl;
                    }
                }
            }
        }
        else if (elem_type == "boolean") {
            // <boolean name="key" value="true"/>
            std::string val_attr = "value=\"";
            size_t val_start = element.find(val_attr);
            if (val_start != std::string::npos) {
                val_start += val_attr.length();
                size_t val_end = element.find('"', val_start);
                if (val_end != std::string::npos) {
                    std::string val_str(element, val_start, val_end - val_start);
                    // Handle various boolean representations
                    bool val = (val_str == "true" || val_str == "1" || 
                               val_str == "True" || val_str == "TRUE");
                    m_data[key] = PrefValue::fromBoolean(val);
                }
            }
        }
        else if (elem_type == "set") {
            // <set name="key"><string>item1</string><string>item2</string></set>
            if (self_closing) {
                m_data[key] = PrefValue::fromStringSet({});
            } else {
                std::set<std::string> items;
                std::string close_set = "</set>";
                size_t set_end = content.find(close_set, pos);
                
                if (set_end != std::string::npos) {
                    // Parse inner <string> elements
                    size_t search_pos = pos;
                    while (search_pos < set_end) {
                        size_t str_open = content.find("<string>", search_pos);
                        if (str_open == std::string::npos || str_open > set_end) break;
                        
                        size_t val_start = str_open + 8;  // strlen("<string>")
                        size_t str_close = content.find("</string>", val_start);
                        
                        if (str_close == std::string::npos || str_close > set_end) break;
                        
                        std::string item(content, val_start, str_close - val_start);
                        items.insert(unescapeXml(item));
                        
                        search_pos = str_close + 9;  // strlen("</string>")
                    }
                    
                    pos = set_end + close_set.length();
                    m_data[key] = PrefValue::fromStringSet(items);
                } else {
                    m_last_error = "Missing </set> closing tag";
                    continue;
                }
            }
        }
        else {
            // Unknown element type - skip
            m_last_error = "Unknown element type: " + elem_type;
            if (!self_closing) {
                // Skip to matching close tag (simplified)
                std::string close_tag = "</" + elem_type + ">";
                size_t close_pos = content.find(close_tag, pos);
                if (close_pos != std::string::npos) {
                    pos = close_pos + close_tag.length();
                }
            }
        }
    }
    
    return true;
}

std::string SharedPreferences::generateXml() const {
    std::ostringstream xml;
    
    // XML declaration
    xml << "<?xml version='1.0' encoding='utf-8' standalone='yes' ?>\n";
    
    // Root element
    xml << "<map>\n";
    
    // Sort keys for consistent output (helps with diff/testing)
    std::vector<std::string> sorted_keys;
    sorted_keys.reserve(m_data.size());
    for (const auto& [key, value] : m_data) {
        sorted_keys.push_back(key);
    }
    std::sort(sorted_keys.begin(), sorted_keys.end());
    
    // Generate elements
    for (const auto& key : sorted_keys) {
        const auto& value = m_data.at(key);
        
        switch (value.type) {
            case PrefType::STRING:
                xml << "    <string name=\"" << escapeXml(key) << "\">"
                    << escapeXml(value.asString()) << "</string>\n";
                break;
                
            case PrefType::INT:
                xml << "    <int name=\"" << escapeXml(key) 
                    << "\" value=\"" << value.asInt() << "\" />\n";
                break;
                
            case PrefType::LONG:
                xml << "    <long name=\"" << escapeXml(key) 
                    << "\" value=\"" << value.asLong() << "\" />\n";
                break;
                
            case PrefType::FLOAT:
                // Use enough precision for float representation
                xml << "    <float name=\"" << escapeXml(key) 
                    << "\" value=\"" << value.asFloat() << "\" />\n";
                break;
                
            case PrefType::BOOLEAN:
                xml << "    <boolean name=\"" << escapeXml(key) 
                    << "\" value=\"" << (value.asBoolean() ? "true" : "false") << "\" />\n";
                break;
                
            case PrefType::STRING_SET: {
                xml << "    <set name=\"" << escapeXml(key) << "\">\n";
                const auto& items = value.asStringSet();
                for (const auto& item : items) {
                    xml << "        <string>" << escapeXml(item) << "</string>\n";
                }
                xml << "    </set>\n";
                break;
            }
        }
    }
    
    xml << "</map>\n";
    
    return xml.str();
}

std::string SharedPreferences::escapeXml(const std::string& input) {
    std::string output;
    output.reserve(input.size() * 1.1);  // Slight overestimate for efficiency
    
    for (char c : input) {
        switch (c) {
            case '&':  output.append("&amp;");  break;
            case '<':  output.append("&lt;");   break;
            case '>':  output.append("&gt;");   break;
            case '"':  output.append("&quot;"); break;
            case '\'': output.append("&apos;"); break;
            default:   output += c;              break;
        }
    }
    
    return output;
}

std::string SharedPreferences::unescapeXml(const std::string& input) {
    std::string output;
    output.reserve(input.size());
    
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '&' && i + 3 < input.size()) {
            if (input.compare(i, 5, "&amp;") == 0) {
                output += '&';
                i += 4;
            } else if (input.compare(i, 4, "&lt;") == 0) {
                output += '<';
                i += 3;
            } else if (input.compare(i,4, "&gt;") == 0) {
                output += '>';
                i += 3;
            } else if (input.compare(i, 6, "&quot;") == 0) {
                output += '"';
                i += 5;
            } else if (input.compare(i, 6, "&apos;") == 0) {
                output += '\'';
                i += 5;
            } else {
                output += input[i];
            }
        } else {
            output += input[i];
        }
    }
    
    return output;
}


// ============================================================================
// FACTORY / UTILITY FUNCTION IMPLEMENTATIONS
// ============================================================================

namespace SharedPreferencesFactory {

std::shared_ptr<SharedPreferences> create(
    const std::string& package_name,
    const std::string& prefs_name) {
    
    return std::make_shared<SharedPreferences>(package_name, prefs_name);
}

std::shared_ptr<SharedPreferences> createForTelegram(
    const std::string& prefs_name) {
    
    static const std::string TELEGRAM_PACKAGE = "org.telegram.messenger";
    return std::make_shared<SharedPreferences>(TELEGRAM_PACKAGE, prefs_name);
}

std::vector<std::string> listPreferences(const std::string& package_name) {
    std::vector<std::string> result;
    
    // M3 FINDING-012 + F-NEW-234: root follows the app-data root, scoped to
    // the RUNNING package (AOSP ContextImpl shared_prefs dir law).
    fs::path prefs_dir = Storage::context_dir("shared_prefs");
    
    if (!fs::exists(prefs_dir)) {
        return result;
    }
    
    for (const auto& entry : fs::directory_iterator(prefs_dir)) {
        if (entry.path().extension() == ".xml") {
            result.push_back(entry.path().stem().string());
        }
    }
    
    std::sort(result.begin(), result.end());
    return result;
}

size_t deleteAllPreferences(const std::string& package_name) {
    size_t count = 0;
    
    // M3 FINDING-012 + F-NEW-234: root follows the app-data root, scoped to
    // the RUNNING package (AOSP ContextImpl shared_prefs dir law).
    fs::path prefs_dir = Storage::context_dir("shared_prefs");
    
    if (!fs::exists(prefs_dir)) {
        return 0;
    }
    
    for (const auto& entry : fs::directory_iterator(prefs_dir)) {
        if (entry.path().extension() == ".xml") {
            if (fs::remove(entry.path())) {
                count++;
            }
        }
    }
    
    return count;
}

} // namespace SharedPreferencesFactory

} // namespace AndroidAPI

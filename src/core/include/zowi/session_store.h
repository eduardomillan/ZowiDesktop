#pragma once

#include <string>
#include <vector>
#include <functional>
#include <nlohmann/json.hpp>

namespace zowi {

class SessionStore {
public:
    // `configDir` optionally pins the configuration directory (platform default
    // resolution is used when empty). Android/Flutter hosts pass their app data
    // directory here so the store stays framework-free.
    explicit SessionStore(const std::string &organization = "ZowiDesktop",
                          const std::string &application = "ZowiApp",
                          const std::string &configDir = "");

    std::string getString(const std::string &key, const std::string &defaultValue = "") const;
    bool getBool(const std::string &key, bool defaultValue = false) const;
    int getInt(const std::string &key, int defaultValue = 0) const;

    void setString(const std::string &key, const std::string &value);
    void setBool(const std::string &key, bool value);
    void setInt(const std::string &key, int value);

    bool contains(const std::string &key) const;
    std::string getRaw(const std::string &key) const;
    std::vector<std::string> keys() const;

    void removeKey(const std::string &key);

    // Reads the file again (another process, like `zowi_cli`, may have changed it). Returns
    // true and calls the changed callback only when the content really differs; an
    // unreadable or half-written file is ignored and the data in memory is kept.
    bool reload();
    const std::string &filePath() const { return m_filePath; }

    // Keep the file readable/writable by its owner only (POSIX 0600): for files
    // that hold a secret. Applied now and on every save; no-op on Windows.
    void restrictToOwner();

    using ChangedCallback = std::function<void()>;
    void onChanged(ChangedCallback cb) { m_onChanged = std::move(cb); }
    // Called when the content changed because of ANOTHER process (found by reload(), or
    // picked up just before one of our own writes).
    void onExternalChange(ChangedCallback cb) { m_onExternalChange = std::move(cb); }

private:
    std::string m_filePath;
    nlohmann::json m_data;
    ChangedCallback m_onChanged;
    ChangedCallback m_onExternalChange;
    bool m_ownerOnly = false;

    void load();
    bool readFresh(nlohmann::json &out) const;   // false if missing/invalid
    void refreshSilently();                       // pick up outside changes before a write
    void save();
    static std::string resolveConfigPath(const std::string &org, const std::string &app,
                                         const std::string &configDir);
};

} // namespace zowi

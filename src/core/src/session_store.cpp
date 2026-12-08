#include <zowi/session_store.h>
#include <fstream>
#include <cstdlib>
#include <filesystem>

namespace zowi {

SessionStore::SessionStore(const std::string &organization, const std::string &application,
                           const std::string &configDir)
    : m_filePath(resolveConfigPath(organization, application, configDir))
{
    load();
}

std::string SessionStore::getString(const std::string &key, const std::string &defaultValue) const {
    if (m_data.contains(key) && m_data[key].is_string())
        return m_data[key].get<std::string>();
    return defaultValue;
}

bool SessionStore::getBool(const std::string &key, bool defaultValue) const {
    if (m_data.contains(key) && m_data[key].is_boolean())
        return m_data[key].get<bool>();
    return defaultValue;
}

int SessionStore::getInt(const std::string &key, int defaultValue) const {
    if (m_data.contains(key) && m_data[key].is_number_integer())
        return m_data[key].get<int>();
    return defaultValue;
}

void SessionStore::setString(const std::string &key, const std::string &value) {
    refreshSilently();   // do not overwrite what another process wrote meanwhile
    m_data[key] = value;
    save();
    if (m_onChanged) m_onChanged();
}

void SessionStore::setBool(const std::string &key, bool value) {
    refreshSilently();   // do not overwrite what another process wrote meanwhile
    m_data[key] = value;
    save();
    if (m_onChanged) m_onChanged();
}

void SessionStore::setInt(const std::string &key, int value) {
    refreshSilently();   // do not overwrite what another process wrote meanwhile
    m_data[key] = value;
    save();
    if (m_onChanged) m_onChanged();
}

bool SessionStore::contains(const std::string &key) const {
    return m_data.contains(key);
}

std::string SessionStore::getRaw(const std::string &key) const {
    if (!m_data.contains(key)) return "";
    auto &val = m_data[key];
    if (val.is_string()) return val.get<std::string>();
    if (val.is_boolean()) return val.get<bool>() ? "true" : "false";
    if (val.is_number_integer()) return std::to_string(val.get<int>());
    if (val.is_number_float()) return std::to_string(val.get<double>());
    return val.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::vector<std::string> SessionStore::keys() const {
    std::vector<std::string> result;
    if (m_data.is_object()) {
        for (auto it = m_data.begin(); it != m_data.end(); ++it) {
            result.push_back(it.key());
        }
    }
    return result;
}

void SessionStore::removeKey(const std::string &key) {
    refreshSilently();   // do not overwrite what another process wrote meanwhile
    if (!m_data.contains(key))
        return;
    m_data.erase(key);
    save();
    if (m_onChanged) m_onChanged();
}

bool SessionStore::readFresh(nlohmann::json &out) const {
    std::ifstream file(m_filePath);
    if (!file.is_open()) return false;
    try {
        out = nlohmann::json::parse(file);
    } catch (...) {
        return false;
    }
    return out.is_object();
}

void SessionStore::refreshSilently() {
    nlohmann::json fresh;
    if (!readFresh(fresh) || fresh == m_data) return;
    m_data = std::move(fresh);
    if (m_onExternalChange) m_onExternalChange();
}

bool SessionStore::reload() {
    nlohmann::json fresh;
    if (!readFresh(fresh) || fresh == m_data) return false;
    m_data = std::move(fresh);
    if (m_onChanged) m_onChanged();
    if (m_onExternalChange) m_onExternalChange();
    return true;
}

void SessionStore::load() {
    std::ifstream file(m_filePath);
    if (file.is_open()) {
        try {
            m_data = nlohmann::json::parse(file);
        } catch (...) {
            m_data = nlohmann::json::object();
        }
    } else {
        m_data = nlohmann::json::object();
    }
}

namespace {
void applyOwnerOnly(const std::string &path) {
#ifndef _WIN32
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write,
                    fs::perm_options::replace, ec);
#else
    (void)path;
#endif
}
} // namespace

void SessionStore::restrictToOwner() {
    m_ownerOnly = true;
    if (std::filesystem::exists(m_filePath)) applyOwnerOnly(m_filePath);
}

void SessionStore::save() {
    // A new secret-holding file is created empty and locked down before it
    // receives any data, so it is never readable by others.
    if (m_ownerOnly && !std::filesystem::exists(m_filePath)) {
        std::ofstream create(m_filePath);
        create.close();
        applyOwnerOnly(m_filePath);
    }
    std::ofstream file(m_filePath);
    if (file.is_open()) {
        // Values such as the robot's name come from the wire: invalid UTF-8 is replaced
        // (U+FFFD) instead of throwing and losing the save.
        file << m_data.dump(4, ' ', false, nlohmann::json::error_handler_t::replace);
    }
    file.close();
    if (m_ownerOnly) applyOwnerOnly(m_filePath);
}

std::string SessionStore::resolveConfigPath(const std::string &org, const std::string &app,
                                            const std::string &configDir) {
    std::filesystem::path dir;

    if (!configDir.empty()) {
        // Explicit app-data directory supplied by the host (e.g. Android
        // getDataDir(), Flutter path_provider). Keeps core free of platform
        // APIs; create_directories is a no-op when it already exists.
        dir = configDir;
    } else {
#ifdef _WIN32
        const char *appdata = std::getenv("APPDATA");
        dir = appdata ? std::filesystem::path(appdata) : std::filesystem::path(".");
        dir /= org;
#elif __APPLE__
        const char *home = std::getenv("HOME");
        dir = home ? std::filesystem::path(home) / "Library/Application Support"
                   : std::filesystem::path(".");
        dir /= org;
#else
        const char *xdg = std::getenv("XDG_CONFIG_HOME");
        const char *home = std::getenv("HOME");
        dir = xdg ? std::filesystem::path(xdg)
                  : std::filesystem::path(home ? home : ".") / ".config";
        dir /= org;
#endif
    }

    std::filesystem::create_directories(dir);
    return (dir / (app + ".json")).string();
}

} // namespace zowi

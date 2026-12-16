#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace zowi {

// Where the optional configuration layers come from. Empty paths use the
// platform defaults; `getEnv` defaults to std::getenv. Tests inject all three.
struct ConfigLayers {
    std::string systemPath;
    std::string userPath;
    std::function<std::string(const std::string &name)> getEnv;
};

// Which optional configuration files exist (for the status bar). A layer counts
// as found when its file opens and holds a JSON object.
struct ConfigLayerStatus {
    std::string systemPath;
    bool systemFound = false;
    std::string userPath;
    bool userFound = false;
    // The user file is honoured: the final `allow_user_config` is true.
    bool userAllowed = false;
};

// Which layer gave a key its value in effect (`zowi_cli config sources`).
enum class ConfigOrigin { Default, User, Environment, System };

// A value that a layer defines but that is not in effect because the layer is
// switched off (allow_user_config / allow_environment_config is false).
struct IgnoredOverride {
    std::string key;
    std::string value;
    ConfigOrigin origin = ConfigOrigin::User;
};

// An administration lock in effect: something an administrator could switch on
// that is switched off now (the GUI lists them in the status bar detail panel).
// `origin` is System when the system file decides it, Default when it is the
// compiled ("factory") value.
struct AdminLock {
    std::string id;   // "shortcuts", "user_config", "environment_config", "startup_connect"
    ConfigOrigin origin = ConfigOrigin::Default;
};

// One key written in a configuration file (system or user), as the file has it,
// and what became of it (the status bar's Ctrl+Alt+click list, for administrators).
enum class ConfigEntryState {
    Active,      // the value is in effect
    Overridden,  // user file: a higher layer (environment, system file) sets the key
    Ignored      // user file switched off, an allow_* switch (system only), or not a text/number/boolean
};
struct ConfigFileEntry {
    std::string key;
    std::string value;   // as text, like the config values (other JSON types: their JSON form)
    ConfigEntryState state = ConfigEntryState::Active;
    bool known = true;   // the key exists in the compiled config.json (false: probably a typo)
};

class ConfigStore {
public:
    explicit ConfigStore(const std::string &jsonPath);
    ConfigStore() : m_data(nlohmann::json::object()) {}

    void loadFromString(const std::string &jsonStr);
    std::string get(const std::string &key) const;
    bool has(const std::string &key) const;
    std::vector<std::string> keys() const;

    // Boolean view of a key: "true"/"false"/"1"/"0" (any case), default otherwise.
    bool getBool(const std::string &key, bool defaultValue = false) const;
    static bool parseBool(const std::string &value, bool defaultValue = false);

    // Merges a JSON object over the current values (keys of the new object win,
    // the others stay). Booleans and numbers are stored as text, like the rest
    // of the config. Returns false when the JSON is not an object.
    bool mergeFromString(const std::string &jsonStr);
    // Same, from a file; a missing or invalid file is ignored (returns false).
    bool mergeFromFile(const std::string &path);

    // Applies the override layers on top of the values already loaded (the
    // compiled config.json). From lowest to highest priority:
    //   user file   (only if allow_user_config is true)
    //   environment (only if allow_environment_config is true): ZOWI_<KEY>
    //   system file (always wins; sets the allow_* switches)
    // Each key is resolved on its own: a layer that does not define a key
    // leaves the value of the layer below. The allow_* switches are read only
    // from the system file or the compiled config, never from user/environment.
    void applyOverrides(const ConfigLayers &layers = {});

    // Which layer files exist. Call it on the store after applyOverrides(): the
    // allow_user_config switch is read from the final values (the system file
    // wins), which is what decides whether the user file is in effect.
    ConfigLayerStatus layerStatus(const ConfigLayers &layers = {}) const;

    // True when the system file (the last applyOverrides()) defines the key, so
    // no lower layer or user choice can change it.
    bool definedBySystem(const std::string &key) const { return m_systemKeys.count(key) > 0; }

    // True when any override layer in effect (system file, environment or user file) defines the key
    // (the last applyOverrides()). Used for the switches that a session choice may only
    // fill in: system > environment > user > session choice > compiled default.
    bool definedByOverride(const std::string &key) const { return m_overrideKeys.count(key) > 0; }

    // Layer that gave the key its value in effect (the last applyOverrides());
    // Default when no override layer defines it (compiled config.json).
    ConfigOrigin originOf(const std::string &key) const;
    // Values that were defined by a layer switched off, so they have no effect
    // (the last applyOverrides()). The allow_* switches are never listed.
    const std::vector<IgnoredOverride> &ignoredOverrides() const { return m_ignored; }

    // Administration locks in effect (the last applyOverrides()), in a fixed order:
    //   shortcuts          achievements_allow_shortcuts is false (always listed then)
    //   user_config        the user file exists but allow_user_config is false
    //   environment_config some ZOWI_* variable is ignored because allow_environment_config is false
    //   startup_connect    the system file fixes startup_connect (the Settings option is locked)
    // A lock only shows up when it has an effect, except `shortcuts`, whose effect
    // (shortcuts that do nothing) cannot be seen otherwise.
    std::vector<AdminLock> adminLocks(const ConfigLayerStatus &layers) const;

    // Keys written in the system file (`layer` System) or the user file (`layer`
    // User), sorted by key, with their state after the last applyOverrides(). The
    // file is read again (paths from `layers`); empty when it is missing or invalid.
    // Other layers give an empty list.
    std::vector<ConfigFileEntry> fileEntries(ConfigOrigin layer, const ConfigLayerStatus &layers) const;
    static std::string entryStateName(ConfigEntryState state);  // "active", "overridden", "ignored"

    static std::string originName(ConfigOrigin origin);  // "default", "user", "environment", "system"

    static std::string defaultSystemConfigPath();  // /etc/ZowiDesktop/config.json
    static std::string defaultUserConfigPath();    // <config dir>/ZowiDesktop/config.json
    static std::string envNameFor(const std::string &key);  // "ranking_enabled" -> ZOWI_RANKING_ENABLED

private:
    nlohmann::json m_data;
    std::set<std::string> m_defaultKeys;   // keys of the compiled config (before the layers)
    std::set<std::string> m_systemKeys;
    std::set<std::string> m_overrideKeys;
    std::map<std::string, ConfigOrigin> m_origins;
    std::vector<IgnoredOverride> m_ignored;
};

} // namespace zowi

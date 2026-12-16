#include <zowi/config_store.h>
#include <cassert>
#include <iostream>
#include <fstream>
#include <cstdio>
#include <filesystem>
#include <map>

void test_config_load() {
    std::cout << "test_config_load: " << std::flush;

    std::string tmpPath = std::tmpnam(nullptr);
    tmpPath += ".json";

    {
        std::ofstream f(tmpPath);
        f << R"({
            "know_more": "https://example.com",
            "splash_image": "qrc:/images/test.png",
            "count": 42
        })";
    }

    zowi::ConfigStore store(tmpPath);
    assert(store.get("know_more") == "https://example.com");
    assert(store.get("splash_image") == "qrc:/images/test.png");
    assert(store.get("missing") == "");
    assert(store.has("know_more") == true);
    assert(store.has("missing") == false);

    std::remove(tmpPath.c_str());
    std::cout << "OK" << std::endl;
}

void test_config_empty_file() {
    std::cout << "test_config_empty_file: " << std::flush;

    std::string tmpPath = std::tmpnam(nullptr);
    tmpPath += ".json";

    {
        std::ofstream f(tmpPath);
        f << "{}";
    }

    zowi::ConfigStore store(tmpPath);
    assert(store.get("anything") == "");
    assert(store.has("anything") == false);

    std::remove(tmpPath.c_str());
    std::cout << "OK" << std::endl;
}

void test_config_missing_file() {
    std::cout << "test_config_missing_file: " << std::flush;

    zowi::ConfigStore store("/nonexistent/path.json");
    assert(store.get("key") == "");

    std::cout << "OK" << std::endl;
}

namespace {

struct LayerFiles {
    std::filesystem::path dir;
    std::string systemPath, userPath;

    explicit LayerFiles(const char *name) {
        dir = std::filesystem::temp_directory_path() / (std::string("zowi_config_test_") + name);
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);
        systemPath = (dir / "system.json").string();
        userPath = (dir / "user.json").string();
    }
    ~LayerFiles() { std::filesystem::remove_all(dir); }

    static void write(const std::string &path, const std::string &text) {
        std::ofstream f(path);
        f << text;
    }
};

const char *kCompiled = R"({
    "ranking_enabled": "true",
    "window_size_ratio": "0.75",
    "log_level": "info",
    "allow_environment_config": "false",
    "allow_user_config": "false"
})";

zowi::ConfigLayers makeLayers(const LayerFiles &files, std::map<std::string, std::string> env = {}) {
    zowi::ConfigLayers layers;
    layers.systemPath = files.systemPath;
    layers.userPath = files.userPath;
    layers.getEnv = [env](const std::string &name) {
        auto it = env.find(name);
        return it == env.end() ? std::string() : it->second;
    };
    return layers;
}

} // namespace

void test_bool_parsing() {
    std::cout << "test_bool_parsing: " << std::flush;
    assert(zowi::ConfigStore::parseBool("true") && zowi::ConfigStore::parseBool("TRUE") && zowi::ConfigStore::parseBool("1"));
    assert(!zowi::ConfigStore::parseBool("false") && !zowi::ConfigStore::parseBool("False") && !zowi::ConfigStore::parseBool("0"));
    assert(zowi::ConfigStore::parseBool("maybe", true) && !zowi::ConfigStore::parseBool("", false));
    assert(zowi::ConfigStore::envNameFor("ranking_enabled") == "ZOWI_RANKING_ENABLED");
    std::cout << "OK" << std::endl;
}

void test_merge_converts_values() {
    std::cout << "test_merge_converts_values: " << std::flush;
    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    assert(store.mergeFromString(R"({"ranking_enabled": false, "message_duration": 2500, "log_level": "warn", "bad": [1,2]})"));
    assert(store.get("ranking_enabled") == "false");   // bool -> text
    assert(store.get("message_duration") == "2500");   // number -> text
    assert(store.get("log_level") == "warn");
    assert(!store.has("bad"));                          // unsupported type skipped
    assert(store.get("window_size_ratio") == "0.75");   // untouched keys stay
    assert(!store.mergeFromString("not json"));
    assert(!store.mergeFromString("[1,2]"));
    std::cout << "OK" << std::endl;
}

void test_defaults_without_files() {
    std::cout << "test_defaults_without_files: " << std::flush;
    LayerFiles files("none");
    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_RANKING_ENABLED", "false"}}));
    // allow_* are false in the compiled config: environment is ignored
    assert(store.get("ranking_enabled") == "true");
    assert(!store.getBool("allow_user_config", true));
    std::cout << "OK" << std::endl;
}

void test_system_file_wins_and_enables_layers() {
    std::cout << "test_system_file_wins_and_enables_layers: " << std::flush;
    LayerFiles files("system");
    LayerFiles::write(files.systemPath, R"({"allow_environment_config": true, "allow_user_config": "true", "log_level": "warn"})");
    LayerFiles::write(files.userPath, R"({"window_size_ratio": "0.5", "log_level": "debug", "ranking_enabled": "false"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_WINDOW_SIZE_RATIO", "0.9"}, {"ZOWI_LOG_LEVEL", "error"}}));

    assert(store.get("log_level") == "warn");           // system beats user and environment
    assert(store.get("window_size_ratio") == "0.9");    // environment beats user
    assert(store.get("ranking_enabled") == "false");    // user beats compiled
    assert(store.getBool("allow_user_config") && store.getBool("allow_environment_config"));
    std::cout << "OK" << std::endl;
}

void test_per_layer_enabling() {
    std::cout << "test_per_layer_enabling: " << std::flush;
    LayerFiles files("enabling");
    LayerFiles::write(files.systemPath, R"({"allow_user_config": "true"})");   // environment stays off
    LayerFiles::write(files.userPath, R"({"window_size_ratio": "0.5"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_WINDOW_SIZE_RATIO", "0.9"}}));
    assert(store.get("window_size_ratio") == "0.5");    // user honoured, env not
    std::cout << "OK" << std::endl;
}

void test_system_locks_a_key() {
    std::cout << "test_system_locks_a_key: " << std::flush;
    LayerFiles files("lock");
    LayerFiles::write(files.systemPath, R"({"allow_environment_config": "true", "allow_user_config": "true", "ranking_enabled": "false"})");
    LayerFiles::write(files.userPath, R"({"ranking_enabled": "true"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_RANKING_ENABLED", "true"}}));
    assert(store.get("ranking_enabled") == "false");   // fixed by the system file
    std::cout << "OK" << std::endl;
}

void test_allow_switches_only_from_system() {
    std::cout << "test_allow_switches_only_from_system: " << std::flush;
    LayerFiles files("switches");
    // The user file and the environment try to switch the layers on for themselves.
    LayerFiles::write(files.userPath, R"({"allow_user_config": "true", "allow_environment_config": "true", "achievements_allow_shortcuts": "true", "window_size_ratio": "0.5"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_ALLOW_USER_CONFIG", "true"}, {"ZOWI_ALLOW_ENVIRONMENT_CONFIG", "true"}, {"ZOWI_WINDOW_SIZE_RATIO", "0.9"}}));
    assert(store.get("window_size_ratio") == "0.75");   // nothing was allowed
    assert(!store.getBool("allow_user_config", true));
    assert(!store.getBool("achievements_allow_shortcuts", false));

    // Allowed by the system file, the user file still cannot change the switches.
    LayerFiles::write(files.systemPath, R"({"allow_user_config": "true", "allow_environment_config": "false"})");
    zowi::ConfigStore second;
    second.loadFromString(kCompiled);
    second.applyOverrides(makeLayers(files));
    assert(second.get("window_size_ratio") == "0.5");
    assert(!second.getBool("allow_environment_config", true));
    assert(!second.getBool("achievements_allow_shortcuts", false));   // the user file cannot enable the shortcuts
    std::cout << "OK" << std::endl;
}

void test_corrupt_and_non_object_layers() {
    std::cout << "test_corrupt_and_non_object_layers: " << std::flush;
    LayerFiles files("corrupt");
    LayerFiles::write(files.systemPath, "{ not json");
    LayerFiles::write(files.userPath, "[1,2,3]");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files));
    assert(store.get("ranking_enabled") == "true");
    assert(store.get("log_level") == "info");
    std::cout << "OK" << std::endl;
}

void test_default_paths() {
    std::cout << "test_default_paths: " << std::flush;
#ifndef _WIN32
    assert(zowi::ConfigStore::defaultSystemConfigPath() == "/etc/ZowiDesktop/config.json");
    const std::string user = zowi::ConfigStore::defaultUserConfigPath();
    const std::string tail = "/ZowiDesktop/config.json";
    assert(user.size() > tail.size() && user.compare(user.size() - tail.size(), tail.size(), tail) == 0);
#endif
    std::cout << "OK" << std::endl;
}

void test_layer_status() {
    std::cout << "test_layer_status: " << std::flush;
    const std::string base = std::tmpnam(nullptr);
    const std::string sysPath = base + "_sys.json";
    const std::string userPath = base + "_user.json";
    auto write = [](const std::string &p, const std::string &text) { std::ofstream f(p); f << text; };

    zowi::ConfigLayers layers;
    layers.systemPath = sysPath;
    layers.userPath = userPath;
    layers.getEnv = [](const std::string &) { return std::string(); };

    // No files at all.
    {
        zowi::ConfigStore s; s.loadFromString(R"({"allow_user_config": "false"})");
        s.applyOverrides(layers);
        auto st = s.layerStatus(layers);
        assert(!st.systemFound && !st.userFound && !st.userAllowed);
        assert(st.systemPath == sysPath && st.userPath == userPath);
    }
    // User file present but not allowed: found, yet not in effect.
    write(userPath, R"({"ranking_enabled": "false"})");
    {
        zowi::ConfigStore s; s.loadFromString(R"({"allow_user_config": "false"})");
        s.applyOverrides(layers);
        auto st = s.layerStatus(layers);
        assert(!st.systemFound && st.userFound && !st.userAllowed);
        assert(s.get("ranking_enabled") == "");   // ignored
    }
    // The system file enables it.
    write(sysPath, R"({"allow_user_config": "true"})");
    {
        zowi::ConfigStore s; s.loadFromString(R"({"allow_user_config": "false"})");
        s.applyOverrides(layers);
        auto st = s.layerStatus(layers);
        assert(st.systemFound && st.userFound && st.userAllowed);
        assert(s.get("ranking_enabled") == "false");
    }
    // Invalid JSON or a non-object does not count as a layer.
    write(sysPath, "{ nope");
    write(userPath, "[1, 2]");
    {
        zowi::ConfigStore s; s.loadFromString("{}");
        s.applyOverrides(layers);
        auto st = s.layerStatus(layers);
        assert(!st.systemFound && !st.userFound);
    }
    // An empty object is still a configuration file.
    write(sysPath, "{}");
    {
        zowi::ConfigStore s; s.loadFromString("{}");
        s.applyOverrides(layers);
        assert(s.layerStatus(layers).systemFound);
    }
    std::remove(sysPath.c_str());
    std::remove(userPath.c_str());
    std::cout << "OK" << std::endl;
}

void test_defined_by_system() {
    std::cout << "test_defined_by_system: " << std::flush;
    LayerFiles files("defined_by_system");
    LayerFiles::write(files.systemPath, R"({"log_level": "warn"})");
    LayerFiles::write(files.userPath, R"({"ranking_enabled": "false"})");
    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {}));
    assert(store.definedBySystem("log_level"));
    assert(!store.definedBySystem("ranking_enabled"));
    assert(!store.definedBySystem("nope"));
    std::cout << "OK" << std::endl;
}

void test_config_origins() {
    std::cout << "test_config_origins: " << std::flush;
    LayerFiles files("origins");
    LayerFiles::write(files.systemPath, R"({"allow_user_config": "true", "allow_environment_config": "true", "log_level": "warn"})");
    LayerFiles::write(files.userPath, R"({"ranking_enabled": "false", "window_size_ratio": "0.5"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_WINDOW_SIZE_RATIO", "0.9"}}));
    assert(store.originOf("ranking_enabled") == zowi::ConfigOrigin::User);
    assert(store.originOf("window_size_ratio") == zowi::ConfigOrigin::Environment);  // env beats user
    assert(store.originOf("log_level") == zowi::ConfigOrigin::System);
    assert(store.originOf("allow_user_config") == zowi::ConfigOrigin::System);
    assert(store.originOf("not_in_any_layer") == zowi::ConfigOrigin::Default);
    assert(zowi::ConfigStore::originName(zowi::ConfigOrigin::Environment) == "environment");
    assert(zowi::ConfigStore::originName(zowi::ConfigOrigin::Default) == "default");
    assert(store.ignoredOverrides().empty());   // both layers in effect: nothing ignored
    std::cout << "OK" << std::endl;
}

void test_ignored_layers_are_listed() {
    std::cout << "test_ignored_layers_are_listed: " << std::flush;
    LayerFiles files("ignored");
    // The system file switches the environment off and sets log_level itself.
    LayerFiles::write(files.systemPath, R"({"allow_environment_config": "false", "log_level": "warn"})");
    // allow_user_config is not set anywhere, so the user file is off.
    LayerFiles::write(files.userPath, R"({"ranking_enabled": "false", "log_level": "debug", "allow_user_config": "true"})");

    zowi::ConfigStore store;
    store.loadFromString(kCompiled);
    store.applyOverrides(makeLayers(files, {{"ZOWI_WINDOW_SIZE_RATIO", "0.9"}, {"ZOWI_LOG_LEVEL", "error"}}));
    assert(store.get("ranking_enabled") == "true");                  // user file ignored
    assert(store.originOf("ranking_enabled") == zowi::ConfigOrigin::Default);
    assert(store.get("window_size_ratio") == "0.75");                // environment ignored
    assert(store.get("log_level") == "warn");

    // Listed: the user value and the environment value, but not log_level
    // (the system file defines it, so it would not apply anyway) nor allow_* switches.
    const auto &ignored = store.ignoredOverrides();
    assert(ignored.size() == 2);
    bool sawUser = false, sawEnv = false;
    for (const auto &item : ignored) {
        if (item.key == "ranking_enabled") {
            assert(item.value == "false" && item.origin == zowi::ConfigOrigin::User);
            sawUser = true;
        } else if (item.key == "window_size_ratio") {
            assert(item.value == "0.9" && item.origin == zowi::ConfigOrigin::Environment);
            sawEnv = true;
        } else {
            assert(false && "unexpected ignored key");
        }
    }
    assert(sawUser && sawEnv);
    std::cout << "OK" << std::endl;
}

void test_admin_locks() {
    std::cout << "test_admin_locks: " << std::flush;
    auto ids = [](const std::vector<zowi::AdminLock> &locks) {
        std::string out;
        for (const auto &l : locks) out += l.id + ":" + zowi::ConfigStore::originName(l.origin) + " ";
        return out;
    };

    // Factory values, no files, no environment: only the shortcuts, from the defaults.
    {
        LayerFiles files("admin_default");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files);
        store.applyOverrides(layers);
        assert(ids(store.adminLocks(store.layerStatus(layers))) == "shortcuts:default ");
    }

    // The system file says no to shortcuts and fixes startup_connect; a user file and
    // a ZOWI_* variable exist but are ignored (switches left at the factory value).
    {
        LayerFiles files("admin_system");
        LayerFiles::write(files.systemPath, R"({"achievements_allow_shortcuts": "false", "startup_connect": "true"})");
        LayerFiles::write(files.userPath, R"({"ranking_enabled": "false"})");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files, {{"ZOWI_LOG_LEVEL", "debug"}});
        store.applyOverrides(layers);
        assert(ids(store.adminLocks(store.layerStatus(layers)))
               == "shortcuts:system user_config:default environment_config:default startup_connect:system ");
    }

    // Everything allowed by the system file: no locks, even with files and variables.
    {
        LayerFiles files("admin_open");
        LayerFiles::write(files.systemPath, R"({"achievements_allow_shortcuts": "true", "allow_user_config": "true", "allow_environment_config": "true"})");
        LayerFiles::write(files.userPath, R"({"ranking_enabled": "false"})");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files, {{"ZOWI_LOG_LEVEL", "debug"}});
        store.applyOverrides(layers);
        assert(store.adminLocks(store.layerStatus(layers)).empty());
    }

    // Switched off by the system file, with something to ignore: the origin is the system.
    {
        LayerFiles files("admin_off_by_system");
        LayerFiles::write(files.systemPath, R"({"achievements_allow_shortcuts": "true", "allow_user_config": "false", "allow_environment_config": "false"})");
        LayerFiles::write(files.userPath, R"({"ranking_enabled": "false"})");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files, {{"ZOWI_LOG_LEVEL", "debug"}});
        store.applyOverrides(layers);
        assert(ids(store.adminLocks(store.layerStatus(layers)))
               == "user_config:system environment_config:system ");
    }
    std::cout << "OK" << std::endl;
}

void test_file_entries() {
    std::cout << "test_file_entries: " << std::flush;
    auto list = [](const std::vector<zowi::ConfigFileEntry> &entries) {
        std::string out;
        for (const auto &e : entries)
            out += e.key + "=" + e.value + ":" + zowi::ConfigStore::entryStateName(e.state)
                 + (e.known ? "" : "?") + " ";
        return out;
    };

    // User file allowed: its own keys are active, the one the system fixes is
    // overridden, an allow_* switch and a list are ignored, a typo is unknown.
    {
        LayerFiles files("entries_allowed");
        LayerFiles::write(files.systemPath, R"({"allow_user_config": true, "log_level": "warn"})");
        LayerFiles::write(files.userPath,
            R"({"ranking_enabled": false, "log_level": "debug", "allow_environment_config": "true", "bad": [1], "rankng_enabled": "false"})");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files);
        store.applyOverrides(layers);
        const auto status = store.layerStatus(layers);
        assert(list(store.fileEntries(zowi::ConfigOrigin::System, status))
               == "allow_user_config=true:active log_level=warn:active ");
        assert(list(store.fileEntries(zowi::ConfigOrigin::User, status))
               == "allow_environment_config=true:ignored bad=[1]:ignored? log_level=debug:overridden "
                  "ranking_enabled=false:active rankng_enabled=false:active? ");
    }

    // User file not allowed: every key is ignored. No system file: empty list.
    {
        LayerFiles files("entries_ignored");
        LayerFiles::write(files.userPath, R"({"ranking_enabled": "false"})");
        zowi::ConfigStore store;
        store.loadFromString(kCompiled);
        const auto layers = makeLayers(files);
        store.applyOverrides(layers);
        const auto status = store.layerStatus(layers);
        assert(store.fileEntries(zowi::ConfigOrigin::System, status).empty());
        assert(list(store.fileEntries(zowi::ConfigOrigin::User, status)) == "ranking_enabled=false:ignored ");
        assert(store.fileEntries(zowi::ConfigOrigin::Environment, status).empty());
    }
    std::cout << "OK" << std::endl;
}

int main() {
    test_config_load();
    test_config_empty_file();
    test_config_missing_file();
    test_bool_parsing();
    test_merge_converts_values();
    test_defaults_without_files();
    test_system_file_wins_and_enables_layers();
    test_per_layer_enabling();
    test_system_locks_a_key();
    test_allow_switches_only_from_system();
    test_corrupt_and_non_object_layers();
    test_default_paths();
    test_layer_status();
    test_defined_by_system();
    test_config_origins();
    test_ignored_layers_are_listed();
    test_admin_locks();
    test_file_entries();

    std::cout << "\nAll ConfigStore tests passed!" << std::endl;
    return 0;
}

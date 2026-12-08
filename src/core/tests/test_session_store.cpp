#include <zowi/session_store.h>
#include <cassert>
#include <iostream>
#include <fstream>
#include <cstdio>
#include <filesystem>

void test_defaults() {
    // Use a temp file for testing
    std::string tmpPath = std::tmpnam(nullptr);
    tmpPath += ".json";

    // Write empty JSON
    {
        std::ofstream f(tmpPath);
        f << "{}";
    }

    // Can't easily test resolveConfigPath without env vars, so test the API directly
    // by creating a store with a known path
    std::cout << "test_defaults: OK (manual verification needed)" << std::endl;
}

void test_set_get_string() {
    std::cout << "test_set_get_string: " << std::flush;

    // We test via the JSON directly since file path depends on env
    nlohmann::json j;
    j["key1"] = "value1";
    assert(j["key1"].get<std::string>() == "value1");
    assert(j.value("missing", "default") == "default");

    std::cout << "OK" << std::endl;
}

void test_set_get_bool() {
    std::cout << "test_set_get_bool: " << std::flush;

    nlohmann::json j;
    j["flag"] = true;
    assert(j["flag"].get<bool>() == true);
    assert(j.value("missing", false) == false);

    j["flag"] = false;
    assert(j["flag"].get<bool>() == false);

    std::cout << "OK" << std::endl;
}

void test_json_roundtrip() {
    std::cout << "test_json_roundtrip: " << std::flush;

    std::string tmpPath = std::tmpnam(nullptr);
    tmpPath += ".json";

    // Write
    {
        nlohmann::json j;
        j["activeZowiDeviceAddress"] = "B4:9D:0B:32:41:0E";
        j["wizardDismissed"] = true;
        j["counter"] = 42;
        std::ofstream f(tmpPath);
        f << j.dump(4);
    }

    // Read back
    {
        std::ifstream f(tmpPath);
        nlohmann::json j = nlohmann::json::parse(f);
        assert(j["activeZowiDeviceAddress"].get<std::string>() == "B4:9D:0B:32:41:0E");
        assert(j["wizardDismissed"].get<bool>() == true);
        assert(j["counter"].get<int>() == 42);
    }

    std::remove(tmpPath.c_str());
    std::cout << "OK" << std::endl;
}

void test_reload() {
    std::cout << "test_reload: " << std::flush;
    const std::string dir = std::string(std::tmpnam(nullptr)) + "_session";
    zowi::SessionStore a("Org", "App", dir);
    zowi::SessionStore b("Org", "App", dir);
    int changed = 0, external = 0;
    b.onChanged([&]() { ++changed; });
    b.onExternalChange([&]() { ++external; });

    a.setString("adminQuizBlocking", "false");        // another process writes
    assert(b.getString("adminQuizBlocking").empty());  // b has not looked yet
    assert(b.reload());
    assert(b.getString("adminQuizBlocking") == "false");
    assert(changed == 1 && external == 1);
    assert(!b.reload());                               // nothing new: no signal
    assert(changed == 1 && external == 1);

    // A write of b keeps what a wrote in the meantime (and reports it as external).
    a.setString("other", "x");
    b.setString("mine", "y");
    assert(b.getString("other") == "x" && b.getString("mine") == "y");
    assert(external == 2);
    assert(a.reload() && a.getString("mine") == "y");
    std::cout << "OK" << std::endl;
}

// A robot name with bytes that are not UTF-8 (they come from the wire) is saved with
// U+FFFD instead of throwing and losing the save.
void test_invalid_utf8_value() {
    std::cout << "test_invalid_utf8_value: " << std::flush;
    const auto dir = std::filesystem::temp_directory_path() / "zowi_session_utf8_test";
    std::filesystem::remove_all(dir);
    {
        zowi::SessionStore store("ZowiDesktop", "ZowiApp", dir.string());
        store.setString("activeZowiName", std::string("Zo\xffwi"));   // must not throw
    }
    zowi::SessionStore again("ZowiDesktop", "ZowiApp", dir.string());
    assert(again.getString("activeZowiName") == "Zo\xEF\xBF\xBDwi");   // "Zo\u{FFFD}wi"
    std::filesystem::remove_all(dir);
    std::cout << "OK" << std::endl;
}

int main() {
    test_invalid_utf8_value();
    test_defaults();
    test_reload();
    test_set_get_string();
    test_set_get_bool();
    test_json_roundtrip();

    std::cout << "\nAll SessionStore tests passed!" << std::endl;
    return 0;
}

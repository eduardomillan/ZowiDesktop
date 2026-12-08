#include <zowi/update_check.h>
#include <cassert>
#include <iostream>

using namespace zowi;

static void testLinuxSuiteAndMethod() {
    std::cout << "test_linux_suite_and_method: " << std::flush;
    assert(updateLinuxSuite("VERSION_CODENAME=jammy\n", "x86_64") == "stable");
    assert(updateLinuxSuite("VERSION_CODENAME=other\nUBUNTU_CODENAME=\"noble\"\n", "x86_64") == "zowi-noble");
    assert(updateLinuxSuite("ID=lliurex\nVERSION_ID=\"23.1\"\n", "x86_64") == "stable");
    assert(updateLinuxSuite("ID=lliurex\nVERSION_ID=25\n", "x86_64") == "zowi-noble");
    assert(updateLinuxSuite("VERSION_CODENAME=noble\n", "arm64").empty());
    assert(updateLinuxSuite("VERSION_CODENAME=other\n", "x86_64").empty());
    assert(updateMethod(true, false) == "appimage");
    assert(updateMethod(true, true) == "appimage");
    assert(updateMethod(false, true) == "apt");
    assert(updateMethod(false, false) == "manual");
    std::cout << "OK" << std::endl;
}

static void testVersionText() {
    std::cout << "test_version_text_and_compare: " << std::flush;
    assert(isVersionText("1.2"));
    assert(isVersionText("1.2.3"));
    assert(!isVersionText("1"));
    assert(!isVersionText("1.2.3.4"));
    assert(!isVersionText("v1.2"));
    assert(!isVersionText("1.2-3"));

    assert(compareVersions("0.14.0", "0.13.2") == 1);
    assert(compareVersions("0.13.2", "0.14.0") == -1);
    assert(compareVersions("1.2", "1.2.0") == 0);          // missing parts are 0
    assert(compareVersions("1.10", "1.9") == 1);           // numbers, not text
    assert(compareVersions("01.2", "1.2") == 0);           // leading zeros do not matter
    assert(!compareVersions("1.2", "later").has_value());  // not a version: no answer
    std::cout << "OK" << std::endl;
}

static void testReleaseVersion() {
    std::cout << "test_release_version: " << std::flush;
    const std::string published =
        R"({"tag_name":"v0.14.0","draft":false,"prerelease":false,"name":"Zowi 0.14.0"})";
    assert(releaseVersion(published) == std::optional<std::string>("0.14.0"));
    assert(releaseVersion(R"({"tag_name":"0.14","draft":false,"prerelease":false})") == std::optional<std::string>("0.14"));
    assert(!releaseVersion(R"({"tag_name":"v0.14.0","draft":true,"prerelease":false})").has_value());
    assert(!releaseVersion(R"({"tag_name":"v0.14.0","draft":false,"prerelease":true})").has_value());
    assert(!releaseVersion(R"({"tag_name":"v0.14.0","prerelease":false})").has_value());   // draft not given
    assert(!releaseVersion(R"({"tag_name":"vnext","draft":false,"prerelease":false})").has_value());
    assert(!releaseVersion("not json").has_value());
    assert(!releaseVersion("[]").has_value());
    std::cout << "OK" << std::endl;
}

static void testPackageVersion() {
    std::cout << "test_package_version: " << std::flush;
    const std::string index =
        "Package: zowi-desktop\n"
        "Architecture: amd64\n"
        "Version: 0.13.2-1\n"
        "\n"
        "Package: zowi-desktop\n"
        "Architecture: arm64\n"
        "Version: 9.9.9-1\n"
        "\n"
        "Package: other-app\n"
        "Architecture: amd64\n"
        "Version: 8.8.8-1\n"
        "\n"
        "Package: zowi-desktop\n"
        "Architecture: amd64\n"
        "Version: 0.14.0-1\n";
    assert(packageVersion(index) == std::optional<std::string>("0.14.0"));

    // CR LF line endings give the same answer.
    std::string crlf;
    for (const char c : index) {
        if (c == '\n') crlf += '\r';
        crlf += c;
    }
    assert(packageVersion(crlf) == std::optional<std::string>("0.14.0"));

    // No entry for this package and architecture: no version.
    assert(!packageVersion("Package: other-app\nArchitecture: amd64\nVersion: 1.0\n").has_value());
    // A malformed version of the package makes the whole index unreadable.
    assert(!packageVersion("Package: zowi-desktop\nArchitecture: amd64\nVersion: soon\n").has_value());
    std::cout << "OK" << std::endl;
}

static void testUrls() {
    std::cout << "test_urls: " << std::flush;
    assert(githubLatestReleaseUrl() ==
           "https://api.github.com/repos/eduardomillan/ZowiDesktop/releases/latest");
    assert(packagesIndexUrl("zowi-noble") ==
           "https://packages.edutictac.es/dists/zowi-noble/main/binary-amd64/Packages");
    std::cout << "OK" << std::endl;
}

int main() {
    testLinuxSuiteAndMethod();
    testVersionText();
    testReleaseVersion();
    testPackageVersion();
    testUrls();

    std::cout << "\nAll update rule tests passed!" << std::endl;
    return 0;
}

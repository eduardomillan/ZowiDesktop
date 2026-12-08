#include "UpdatePlatform.h"
#include "controllers/UpdateRulesController.h"

#include <QCoreApplication>
#include <iostream>

// The GUI's update check: the platform choice (UpdatePlatform.h) and the rules that the
// Settings screen calls through UpdateCheck (controllers/UpdateRulesController.h). The
// rules themselves are tested in core (test_update_rules).
int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    int failures = 0;
    auto check = [&](bool ok, const char *description) {
        if (!ok) {
            std::cerr << "FAIL: " << description << '\n';
            ++failures;
        }
    };

    check(updateLinuxSuite("VERSION_CODENAME=jammy\n", "x86_64") == "stable", "Jammy");
    check(updateLinuxSuite("VERSION_CODENAME=other\nUBUNTU_CODENAME=\"noble\"\n", "x86_64") == "zowi-noble", "Noble derivative");
    check(updateLinuxSuite("ID=lliurex\nVERSION_ID=\"23.1\"\n", "x86_64") == "stable", "LliureX 23");
    check(updateLinuxSuite("ID=lliurex\nVERSION_ID=25\n", "x86_64") == "zowi-noble", "LliureX 25");
    check(updateLinuxSuite("VERSION_CODENAME=noble\n", "arm64").isEmpty(), "Unsupported architecture");
    check(updateLinuxSuite("VERSION_CODENAME=other\n", "x86_64").isEmpty(), "Unsupported distribution");
    check(updateLinuxMethod(true, false) == "appimage", "AppImage method");
    check(updateLinuxMethod(true, true) == "appimage", "AppImage overrides package build");
    check(updateLinuxMethod(false, true) == "apt", "Debian package method");
    check(updateLinuxMethod(false, false) == "manual", "Manual build method");

    UpdateRulesController rules;
    check(rules.compareVersions("0.10.0", "0.9.9").toInt() > 0, "Numeric version comparison");
    check(rules.compareVersions("1.2", "1.2.0").toInt() == 0, "Equivalent versions");
    check(rules.compareVersions("0.9.0", "0.10.0").toInt() < 0, "Older version");
    check(rules.compareVersions("1.2-rc1", "1.2").isNull(), "Invalid version is null");
    check(rules.releaseVersion(QStringLiteral("{\"tag_name\":\"v1.2.3\",\"draft\":false,\"prerelease\":false}")).toString() == "1.2.3",
          "Stable release");
    check(rules.releaseVersion(QStringLiteral("{\"tag_name\":\"v1.2.3\",\"draft\":false,\"prerelease\":true}")).isNull(),
          "Prerelease rejected");
    check(rules.releaseVersion(QStringLiteral("not JSON")).isNull(), "Invalid JSON");
    const QString packages = QStringLiteral("Package: other\nVersion: 9.0.0-1\nArchitecture: amd64\n\n"
        "Package: zowi-desktop\nVersion: 0.9.0-1+jammy\nArchitecture: amd64\n\n"
        "Package: zowi-desktop\nVersion: 0.10.0-2+jammy\nArchitecture: amd64\n");
    check(rules.packageVersion(packages).toString() == "0.10.0", "Newest package upstream version");
    check(rules.packageVersion(QStringLiteral("Package: zowi-desktop\nVersion: 1.0.0-1\nArchitecture: arm64\n")).isNull(),
          "Wrong architecture");
    check(rules.packageVersion(QStringLiteral("Package: zowi-desktop\nVersion: 1.0.0~rc1-1\nArchitecture: amd64\n")).isNull(),
          "Invalid package version");
    check(rules.packageVersion(QStringLiteral("unrelated")).isNull(), "Missing package");
    check(rules.packagesIndexUrl("zowi-noble") ==
          "https://packages.edutictac.es/dists/zowi-noble/main/binary-amd64/Packages", "Packages URL");
    return failures ? 1 : 0;
}

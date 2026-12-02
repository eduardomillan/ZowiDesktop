#include "UpdatePlatform.h"

#include <QCoreApplication>
#include <QFile>
#include <QJSEngine>
#include <QJSValue>
#include <iostream>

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

    QFile script(QStringLiteral(UPDATE_SCRIPT_PATH));
    if (!script.open(QIODevice::ReadOnly)) {
        std::cerr << "Cannot open update script\n";
        return 1;
    }
    QJSEngine engine;
    QJSValue loaded = engine.evaluate(QString::fromUtf8(script.readAll()));
    check(!loaded.isError(), "Load JavaScript");
    auto call = [&](const char *name, const QJSValueList &args) {
        return engine.globalObject().property(QString::fromLatin1(name)).call(args);
    };
    auto compare = [&](const char *a, const char *b) {
        return call("compareVersions", {QString::fromLatin1(a), QString::fromLatin1(b)});
    };
    check(compare("0.10.0", "0.9.9").toInt() > 0, "Numeric version comparison");
    check(compare("1.2", "1.2.0").toInt() == 0, "Equivalent versions");
    check(compare("0.9.0", "0.10.0").toInt() < 0, "Older version");
    check(compare("1.2-rc1", "1.2").isNull(), "Invalid version");
    check(call("releaseVersion", {QStringLiteral("{\"tag_name\":\"v1.2.3\",\"draft\":false,\"prerelease\":false}")}).toString() == "1.2.3", "Stable release");
    check(call("releaseVersion", {QStringLiteral("{\"tag_name\":\"v1.2.3\",\"draft\":false,\"prerelease\":true}")}).isNull(), "Prerelease rejected");
    check(call("releaseVersion", {QStringLiteral("not JSON")}).isNull(), "Invalid JSON");
    const QString packages = QStringLiteral("Package: other\nVersion: 9.0.0-1\nArchitecture: amd64\n\n"
        "Package: zowi-desktop\nVersion: 0.9.0-1+jammy\nArchitecture: amd64\n\n"
        "Package: zowi-desktop\nVersion: 0.10.0-2+jammy\nArchitecture: amd64\n");
    check(call("packageVersion", {packages}).toString() == "0.10.0", "Newest package upstream version");
    check(call("packageVersion", {QStringLiteral("Package: zowi-desktop\nVersion: 1.0.0-1\nArchitecture: arm64\n")}).isNull(), "Wrong architecture");
    check(call("packageVersion", {QStringLiteral("Package: zowi-desktop\nVersion: 1.0.0~rc1-1\nArchitecture: amd64\n")}).isNull(), "Invalid package version");
    check(call("packageVersion", {QStringLiteral("unrelated")}).isNull(), "Missing package");
    return failures ? 1 : 0;
}

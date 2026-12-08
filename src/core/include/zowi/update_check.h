#pragma once

#include <optional>
#include <string>

// Update rules shared by `zowi_cli version --check`, `zowi_cli doctor --network` and the
// GUI's Settings check (the GUI reaches these rules through UpdateRulesController).
// Qt-free: the platform facts (os-release, architecture, AppImage, package build) are
// passed in, and the HTTP request is made by the host.
namespace zowi {

// Where the new versions are published: the Ubuntu-style suite of the EduTicTac apt
// repository for this Linux ("stable" for jammy, "zowi-noble" for noble and LliureX 25),
// or "" when the system has no suite. `osRelease` is the content of /etc/os-release,
// `architecture` is the CPU name ("x86_64" is the only one with packages).
std::string updateLinuxSuite(const std::string &osRelease, const std::string &architecture);

// "appimage" when running from an AppImage, else "apt" for the Debian package build,
// else "manual".
std::string updateMethod(bool appImage, bool debianPackage);

// "1.2" or "1.2.3" (digits only, two or three parts).
bool isVersionText(const std::string &text);

// -1, 0 or 1 when both are versions (a < b, equal, a > b); nullopt otherwise.
// Missing parts count as 0, and leading zeros do not matter.
std::optional<int> compareVersions(const std::string &a, const std::string &b);

// Version of the newest GitHub release, from the body of the "latest release" request:
// a published (not draft, not pre-release) release with a tag such as "v0.14.0".
std::optional<std::string> releaseVersion(const std::string &json);

// Newest zowi-desktop version of an apt "Packages" index (amd64 entries only). A
// malformed version in such an entry makes the whole index unreadable (nullopt).
std::optional<std::string> packageVersion(const std::string &packagesIndex);

std::string githubLatestReleaseUrl();
std::string packagesIndexUrl(const std::string &suite);

} // namespace zowi

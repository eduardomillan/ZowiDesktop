// `zowi_cli version` prints the version; `version --check` asks the update server
// whether a newer one exists. Asked for only: nothing checks at start-up.

#include "cli_commands.h"
#include "cli_network.h"

#include <zowi/update_check.h>

#include <QCoreApplication>

#include <iostream>
#include <optional>
#include <string>

namespace zowi_cli {

namespace {

const char *kReleasesPage = "https://github.com/eduardomillan/ZowiDesktop/releases/latest";

std::string guidanceFor(const std::string &method)
{
    if (method == "apt") return "Update it with: sudo apt update && sudo apt upgrade";
    if (method == "appimage") return std::string("Download the new AppImage from ") + kReleasesPage;
    if (method == "windows") return std::string("Download the new installer or zip from ") + kReleasesPage;
    return std::string("See ") + kReleasesPage;
}

} // namespace

// Exit codes: 0 up to date (or no check asked), 1 a new version exists, 2 the check failed.
int runVersion(int argc, char **argv, const VersionArgs &a)
{
    const std::string current = ZOWI_VERSION;
    std::cout << current << std::endl;
    if (!a.check) return 0;

    QCoreApplication qtApp(argc, argv);
    const UpdateSource where = detectUpdateSource();
    if (where.source.empty()) {
        std::cout << "This system has no update source. See " << kReleasesPage << std::endl;
        return 2;
    }

    const bool fromGitHub = where.source == "github";
    const std::string url = fromGitHub ? zowi::githubLatestReleaseUrl() : zowi::packagesIndexUrl(where.source);
    const HttpAnswer answer = httpGet(url);
    if (!answer.ok) {
        std::cerr << "Could not check for updates: "
                  << (answer.answered ? "the server answered HTTP " + std::to_string(answer.status) : answer.error)
                  << std::endl;
        return 2;
    }

    const auto latest = fromGitHub ? zowi::releaseVersion(answer.body) : zowi::packageVersion(answer.body);
    const auto order = latest ? zowi::compareVersions(*latest, current) : std::nullopt;
    if (!order) {
        std::cerr << "The update server gave no version that can be read." << std::endl;
        return 2;
    }
    if (*order <= 0) {
        std::cout << "Up to date (" << current << ")." << std::endl;
        return 0;
    }
    std::cout << "A new version is available: " << *latest << " (you have " << current << ")." << std::endl;
    std::cout << guidanceFor(where.method) << std::endl;
    return 1;
}

} // namespace zowi_cli

#pragma once

// Network helpers of the CLI: the update source of this system and one HTTP GET.
// Used by `version --check` and `doctor --network`; nothing calls them at start-up.

#include <string>

namespace zowi_cli {

// Where this system looks for new versions: source "github" (the release API) or an
// apt suite of the EduTicTac repository ("stable", "zowi-noble"); empty when the system
// has none. method: "appimage", "apt", "manual" or "windows" (what the user should do).
struct UpdateSource {
    std::string source;
    std::string method;
};
UpdateSource detectUpdateSource();

// Result of one GET. `answered` is true when the server replied at all (any HTTP status),
// even an error one, so a rate-limit answer still shows that the network works.
struct HttpAnswer {
    bool answered = false;
    bool ok = false;        // HTTP 200 with a body
    int status = 0;
    std::string body;
    std::string error;      // the reason when not ok
};

// Needs a QCoreApplication (the caller creates it). The request identifies itself with a
// generic name only; no personal data is sent.
HttpAnswer httpGet(const std::string &url, int timeoutMs = 10000);

} // namespace zowi_cli

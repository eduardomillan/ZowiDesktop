#include <zowi/update_check.h>

#include <algorithm>
#include <cctype>
#include <regex>
#include <vector>

#include <nlohmann/json.hpp>

namespace zowi {

namespace {

std::string trimmed(const std::string &text)
{
    std::size_t begin = 0, end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

std::vector<std::string> splitLines(const std::string &text)
{
    std::vector<std::string> lines;
    std::string current;
    for (const char c : text) {
        if (c == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    lines.push_back(current);
    return lines;
}

// Parts of a version such as "1.2.3", or nullopt when the text is not one.
std::optional<std::vector<std::string>> versionParts(const std::string &text)
{
    if (!isVersionText(text)) return std::nullopt;
    std::vector<std::string> parts;
    std::string current;
    for (const char c : text) {
        if (c == '.') {
            parts.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}

// The value of the first "Name: value" line of a stanza, or "" when there is none.
std::string fieldValue(const std::string &stanza, const std::string &name)
{
    for (const auto &line : splitLines(stanza)) {
        if (line.compare(0, name.size() + 1, name + ":") == 0)
            return trimmed(line.substr(name.size() + 1));
    }
    return std::string();
}

} // namespace

std::string updateLinuxSuite(const std::string &osRelease, const std::string &architecture)
{
    if (architecture != "x86_64") return std::string();
    std::string ubuntuCodename, codename, id, version;
    for (const auto &rawLine : splitLines(osRelease)) {
        const std::string line = trimmed(rawLine);
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = line.substr(0, equals);
        std::string value = line.substr(equals + 1);
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
            value = value.substr(1, value.size() - 2);
        if (key == "UBUNTU_CODENAME") ubuntuCodename = value;
        else if (key == "VERSION_CODENAME") codename = value;
        else if (key == "ID") id = value;
        else if (key == "VERSION_ID") version = value;
    }
    const std::string base = ubuntuCodename.empty() ? codename : ubuntuCodename;
    if (base == "jammy") return "stable";
    if (base == "noble") return "zowi-noble";
    if (id == "lliurex") {
        if (version == "23" || version.rfind("23.", 0) == 0) return "stable";
        if (version == "25" || version.rfind("25.", 0) == 0) return "zowi-noble";
    }
    return std::string();
}

std::string updateMethod(bool appImage, bool debianPackage)
{
    if (appImage) return "appimage";
    return debianPackage ? "apt" : "manual";
}

bool isVersionText(const std::string &text)
{
    static const std::regex pattern(R"(\d+(\.\d+){1,2})");
    return std::regex_match(text, pattern);
}

std::optional<int> compareVersions(const std::string &a, const std::string &b)
{
    const auto left = versionParts(a);
    const auto right = versionParts(b);
    if (!left || !right) return std::nullopt;
    const std::size_t count = std::max(left->size(), right->size());
    for (std::size_t i = 0; i < count; ++i) {
        auto normal = [](std::string part) {
            const auto first = part.find_first_not_of('0');
            return first == std::string::npos ? std::string("0") : part.substr(first);
        };
        const std::string x = i < left->size() ? normal((*left)[i]) : "0";
        const std::string y = i < right->size() ? normal((*right)[i]) : "0";
        if (x.size() != y.size()) return x.size() > y.size() ? 1 : -1;
        if (x != y) return x > y ? 1 : -1;
    }
    return 0;
}

std::optional<std::string> releaseVersion(const std::string &json)
{
    nlohmann::json release;
    try {
        release = nlohmann::json::parse(json);
    } catch (...) {
        return std::nullopt;
    }
    if (!release.is_object()) return std::nullopt;
    // Only a published release counts: draft and pre-release must be exactly false.
    const auto draft = release.find("draft");
    const auto prerelease = release.find("prerelease");
    if (draft == release.end() || !draft->is_boolean() || draft->get<bool>()) return std::nullopt;
    if (prerelease == release.end() || !prerelease->is_boolean() || prerelease->get<bool>()) return std::nullopt;
    const auto tag = release.find("tag_name");
    if (tag == release.end() || !tag->is_string()) return std::nullopt;
    std::string version = tag->get<std::string>();
    if (!version.empty() && version.front() == 'v') version.erase(0, 1);
    if (!isVersionText(version)) return std::nullopt;
    return version;
}

std::optional<std::string> packageVersion(const std::string &packagesIndex)
{
    // Paragraphs are separated by blank lines (CR LF is normalised first).
    std::string text;
    for (std::size_t i = 0; i < packagesIndex.size(); ++i) {
        if (packagesIndex[i] == '\r' && i + 1 < packagesIndex.size() && packagesIndex[i + 1] == '\n') continue;
        text += packagesIndex[i];
    }
    std::vector<std::string> stanzas;
    std::string current;
    for (const auto &line : splitLines(text)) {
        if (trimmed(line).empty()) {
            if (!current.empty()) stanzas.push_back(current);
            current.clear();
        } else {
            current += line + "\n";
        }
    }
    if (!current.empty()) stanzas.push_back(current);

    static const std::regex versionField(R"((\d+(?:\.\d+){1,2})(?:-[0-9][A-Za-z0-9.+~]*)?)");
    std::optional<std::string> newest;
    for (const auto &stanza : stanzas) {
        if (fieldValue(stanza, "Package") != "zowi-desktop") continue;
        if (fieldValue(stanza, "Architecture") != "amd64") continue;
        std::smatch match;
        const std::string field = fieldValue(stanza, "Version");
        if (!std::regex_match(field, match, versionField)) return std::nullopt;
        const std::string candidate = match[1].str();
        if (!newest) {
            newest = candidate;
        } else {
            const auto order = compareVersions(candidate, *newest);
            if (order && *order > 0) newest = candidate;
        }
    }
    return newest;
}

std::string githubLatestReleaseUrl()
{
    return "https://api.github.com/repos/eduardomillan/ZowiDesktop/releases/latest";
}

std::string packagesIndexUrl(const std::string &suite)
{
    return "https://packages.edutictac.es/dists/" + suite + "/main/binary-amd64/Packages";
}

} // namespace zowi

function parseVersion(value) {
    if (typeof value !== "string" || !/^\d+(?:\.\d+){1,2}$/.test(value))
        return null
    return value.split(".")
}

function compareVersions(a, b) {
    var left = parseVersion(a)
    var right = parseVersion(b)
    if (!left || !right) return null
    for (var i = 0; i < Math.max(left.length, right.length); ++i) {
        var x = (left[i] || "0").replace(/^0+/, "") || "0"
        var y = (right[i] || "0").replace(/^0+/, "") || "0"
        if (x.length !== y.length) return x.length > y.length ? 1 : -1
        if (x !== y) return x > y ? 1 : -1
    }
    return 0
}

function releaseVersion(body) {
    try {
        var release = JSON.parse(body)
        if (!release || release.draft !== false || release.prerelease !== false
                || typeof release.tag_name !== "string")
            return null
        var version = release.tag_name.replace(/^v/, "")
        return parseVersion(version) ? version : null
    } catch (e) {
        return null
    }
}

function packageVersion(body) {
    var paragraphs = body.split(/\r?\n\r?\n/)
    var newest = null
    for (var i = 0; i < paragraphs.length; ++i) {
        var name = /^Package:\s*(\S+)\s*$/m.exec(paragraphs[i])
        if (!name || name[1] !== "zowi-desktop") continue
        var arch = /^Architecture:\s*(\S+)\s*$/m.exec(paragraphs[i])
        if (!arch || arch[1] !== "amd64") continue
        var field = /^Version:\s*(\S+)\s*$/m.exec(paragraphs[i])
        var match = field && /^(\d+(?:\.\d+){1,2})(?:-[0-9][A-Za-z0-9.+~]*)?$/.exec(field[1])
        if (!match) return null
        if (newest === null || compareVersions(match[1], newest) > 0)
            newest = match[1]
    }
    return newest
}

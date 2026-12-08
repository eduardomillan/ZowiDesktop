#pragma once

#include <QObject>
#include <QString>
#include <QVariant>

// The update rules of the core (zowi/update_check.h), for the Settings screen of the
// GUI. QML calls it as UpdateCheck.<method>(...). The rules are not copied to QML: a
// missing answer is null in QML (typeof is not "number"/"string").
class UpdateRulesController : public QObject {
    Q_OBJECT
public:
    explicit UpdateRulesController(QObject *parent = nullptr) : QObject(parent) {}

    // -1, 0 or 1, or null when one of the versions is not a version.
    Q_INVOKABLE QVariant compareVersions(const QString &a, const QString &b) const;
    // Version of a GitHub release body, or null.
    Q_INVOKABLE QVariant releaseVersion(const QString &body) const;
    // Newest version of an apt Packages index body, or null.
    Q_INVOKABLE QVariant packageVersion(const QString &body) const;

    Q_INVOKABLE QString githubLatestReleaseUrl() const;
    Q_INVOKABLE QString packagesIndexUrl(const QString &suite) const;
};

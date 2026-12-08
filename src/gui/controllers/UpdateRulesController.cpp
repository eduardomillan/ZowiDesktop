#include "UpdateRulesController.h"

#include <zowi/update_check.h>

QVariant UpdateRulesController::compareVersions(const QString &a, const QString &b) const
{
    const auto order = zowi::compareVersions(a.toStdString(), b.toStdString());
    if (!order) return QVariant::fromValue(nullptr);
    return *order;
}

QVariant UpdateRulesController::releaseVersion(const QString &body) const
{
    const auto version = zowi::releaseVersion(body.toStdString());
    if (!version) return QVariant::fromValue(nullptr);
    return QString::fromStdString(*version);
}

QVariant UpdateRulesController::packageVersion(const QString &body) const
{
    const auto version = zowi::packageVersion(body.toStdString());
    if (!version) return QVariant::fromValue(nullptr);
    return QString::fromStdString(*version);
}

QString UpdateRulesController::githubLatestReleaseUrl() const
{
    return QString::fromStdString(zowi::githubLatestReleaseUrl());
}

QString UpdateRulesController::packagesIndexUrl(const QString &suite) const
{
    return QString::fromStdString(zowi::packagesIndexUrl(suite.toStdString()));
}

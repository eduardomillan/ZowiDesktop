#pragma once

#include <QFile>
#include <QSysInfo>
#include <QVariantMap>

#include <zowi/update_check.h>

// The rules live in core (zowi/update_check.h), shared with `zowi_cli version --check`.
inline QString updateLinuxSuite(const QByteArray &osRelease, const QString &architecture)
{
    return QString::fromStdString(zowi::updateLinuxSuite(osRelease.toStdString(), architecture.toStdString()));
}

inline QString updateLinuxMethod(bool appImage, bool debianPackage)
{
    return QString::fromStdString(zowi::updateMethod(appImage, debianPackage));
}

inline QVariantMap updatePlatform()
{
#ifdef Q_OS_WIN
    return {{QStringLiteral("source"), QStringLiteral("github")},
            {QStringLiteral("method"), QStringLiteral("windows")}};
#elif defined(Q_OS_LINUX)
    QFile release(QStringLiteral("/etc/os-release"));
    QByteArray osRelease;
    if (release.open(QIODevice::ReadOnly | QIODevice::Text))
        osRelease = release.readAll();
    QString suite = updateLinuxSuite(osRelease, QSysInfo::currentCpuArchitecture());

    bool debianPackage = false;
#ifdef ZOWI_DEBIAN_PACKAGE
    debianPackage = true;
#endif
    const QString method = updateLinuxMethod(!qEnvironmentVariableIsEmpty("APPIMAGE"), debianPackage);
    if (suite.isEmpty() && method == QLatin1String("appimage"))
        suite = QStringLiteral("github");
    return {{QStringLiteral("source"), suite}, {QStringLiteral("method"), method}};
#else
    return {};
#endif
}

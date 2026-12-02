#pragma once

#include <QFile>
#include <QSysInfo>
#include <QVariantMap>

inline QString updateLinuxSuite(const QByteArray &osRelease, const QString &architecture)
{
    if (architecture != QLatin1String("x86_64"))
        return {};
    QString ubuntuCodename, codename, id, version;
    for (const QByteArray &rawLine : osRelease.split('\n')) {
        const QString line = QString::fromUtf8(rawLine).trimmed();
        const int equals = line.indexOf(QLatin1Char('='));
        if (equals < 0) continue;
        const QString key = line.left(equals);
        QString value = line.mid(equals + 1);
        if (value.size() >= 2 && value.startsWith(QLatin1Char('"')) && value.endsWith(QLatin1Char('"')))
            value = value.mid(1, value.size() - 2);
        if (key == QLatin1String("UBUNTU_CODENAME")) ubuntuCodename = value;
        else if (key == QLatin1String("VERSION_CODENAME")) codename = value;
        else if (key == QLatin1String("ID")) id = value;
        else if (key == QLatin1String("VERSION_ID")) version = value;
    }
    const QString base = ubuntuCodename.isEmpty() ? codename : ubuntuCodename;
    if (base == QLatin1String("jammy")) return QStringLiteral("stable");
    if (base == QLatin1String("noble")) return QStringLiteral("zowi-noble");
    if (id == QLatin1String("lliurex")) {
        if (version == QLatin1String("23") || version.startsWith(QLatin1String("23.")))
            return QStringLiteral("stable");
        if (version == QLatin1String("25") || version.startsWith(QLatin1String("25.")))
            return QStringLiteral("zowi-noble");
    }
    return {};
}

inline QString updateLinuxMethod(bool appImage, bool debianPackage)
{
    if (appImage) return QStringLiteral("appimage");
    return debianPackage ? QStringLiteral("apt") : QStringLiteral("manual");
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

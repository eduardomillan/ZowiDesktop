#include "ConfigController.h"
#include <QFile>
#include <QDebug>
#include <QVariantMap>
#include <QProcessEnvironment>

ConfigController::ConfigController(QObject *parent)
    : QObject(parent)
    , m_devOverlayVisible(false)
{
    QFile file(":/src/config.json");
    if (file.open(QIODevice::ReadOnly)) {
        std::string jsonStr = file.readAll().toStdString();
        m_store.loadFromString(jsonStr);
        file.close();
    } else {
        qWarning() << "ConfigController: cannot open config.json";
    }
    // System / environment / user layers on top of the compiled defaults
    // (see docs/project/CONFIG_HOWTO.md).
    m_store.applyOverrides();
    m_layers = m_store.layerStatus();
    m_devOverlayVisible = devMode();
}

bool ConfigController::devMode() const
{
    QString env = qEnvironmentVariable("DEV_MODE");
    if (!env.isEmpty()) {
        static const QStringList truthy = {"1", "true", "on"};
        return truthy.contains(env.trimmed().toLower());
    }
    QString value = QString::fromStdString(m_store.get("dev_mode"));
    return value.compare("true", Qt::CaseInsensitive) == 0
        || value == "1";
}

QVariantList ConfigController::adminLocks() const
{
    QVariantList out;
    for (const auto &lock : m_store.adminLocks(m_layers)) {
        QVariantMap item;
        item.insert(QStringLiteral("id"), QString::fromStdString(lock.id));
        item.insert(QStringLiteral("bySystem"), lock.origin == zowi::ConfigOrigin::System);
        out.append(item);
    }
    return out;
}

QVariantList ConfigController::fileEntries(const QString &layer) const
{
    QVariantList out;
    const auto origin = layer == QLatin1String("system") ? zowi::ConfigOrigin::System
                      : layer == QLatin1String("user")   ? zowi::ConfigOrigin::User
                                                         : zowi::ConfigOrigin::Default;
    for (const auto &entry : m_store.fileEntries(origin, m_layers)) {
        QVariantMap item;
        item.insert(QStringLiteral("key"), QString::fromStdString(entry.key));
        item.insert(QStringLiteral("value"), QString::fromStdString(entry.value));
        item.insert(QStringLiteral("state"), QString::fromStdString(zowi::ConfigStore::entryStateName(entry.state)));
        item.insert(QStringLiteral("known"), entry.known);
        out.append(item);
    }
    return out;
}

QVariantList ConfigController::environmentEntries() const
{
    const QStringList known = keys();
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QStringList names;
    for (const QString &name : env.keys())
        if (name.startsWith(QLatin1String("ZOWI_")) && !env.value(name).isEmpty()) names << name;
    names.sort();
    QVariantList out;
    for (const QString &name : names) {
        const QString key = name.mid(5).toLower();
        const std::string k = key.toStdString();
        QString state;
        if (m_store.originOf(k) == zowi::ConfigOrigin::Environment)
            state = QStringLiteral("active");
        else if (m_store.definedBySystem(k))
            state = QStringLiteral("overridden");
        else
            state = QStringLiteral("ignored");
        QVariantMap item;
        item.insert(QStringLiteral("name"), name);
        item.insert(QStringLiteral("key"), key);
        item.insert(QStringLiteral("value"), env.value(name));
        item.insert(QStringLiteral("state"), state);
        item.insert(QStringLiteral("known"), known.contains(key));
        out.append(item);
    }
    return out;
}

QString ConfigController::filePath(const QString &layer) const
{
    if (layer == QLatin1String("system")) return QString::fromStdString(m_layers.systemPath);
    if (layer == QLatin1String("user")) return QString::fromStdString(m_layers.userPath);
    return QString();
}

QStringList ConfigController::keys() const
{
    QStringList out;
    for (const auto &key : m_store.keys()) out << QString::fromStdString(key);
    return out;
}

qreal ConfigController::dimOpacity() const
{
    bool ok = false;
    const qreal v = get(QStringLiteral("disabled_opacity")).toDouble(&ok);
    return ok ? qBound<qreal>(0.1, v, 1.0) : 0.65;
}

QString ConfigController::btn(const QString &emoji, const QString &text) const
{
    return m_store.getBool("button_emojis", true) ? emoji + QLatin1Char(' ') + text : text;
}

QString ConfigController::get(const QString &key) const
{
    return QString::fromStdString(m_store.get(key.toStdString()));
}

bool ConfigController::devOverlayVisible() const
{
    return m_devOverlayVisible;
}

void ConfigController::setDevOverlayVisible(bool visible)
{
    if (m_devOverlayVisible != visible) {
        m_devOverlayVisible = visible;
        emit devOverlayVisibleChanged();
    }
}

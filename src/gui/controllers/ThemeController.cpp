#include "ThemeController.h"

#include "ConfigController.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

const QString ThemeController::kDefaultTheme = QStringLiteral("classic");

QString ThemeController::roleName(const QString &key)
{
    static const QString prefix = QStringLiteral("color_");
    if (!key.startsWith(prefix) || key.size() == prefix.size()) return QString();
    const QStringList parts = key.mid(prefix.size()).split(QLatin1Char('_'), Qt::SkipEmptyParts);
    if (parts.isEmpty()) return QString();
    QString role = parts.first();
    for (int i = 1; i < parts.size(); ++i) {
        QString part = parts.at(i);
        part[0] = part.at(0).toUpper();
        role += part;
    }
    return role;
}

namespace {

QMap<QString, QString> colorsOf(const ConfigController &config)
{
    QMap<QString, QString> out;
    for (const QString &key : config.keys()) out.insert(key, config.get(key));
    return out;
}

} // namespace

ThemeController::ThemeController(const ConfigController &config, QObject *parent)
    : ThemeController(colorsOf(config), parent)
{
}

ThemeController::ThemeController(const QMap<QString, QString> &configValues, QObject *parent)
    : QQmlPropertyMap(parent)
{
    for (auto it = configValues.constBegin(); it != configValues.constEnd(); ++it) {
        const QString role = roleName(it.key());
        if (role.isEmpty()) continue;
        insert(role, it.value());
        m_base.insert(role, it.value());
    }
    m_current = kDefaultTheme;
}

void ThemeController::setColor(const QString &role, const QString &value)
{
    if (contains(role)) insert(role, value);
}

QStringList ThemeController::themeIds() const
{
    QStringList ids;
    const QStringList files = QDir(QStringLiteral(":/themes")).entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString &file : files) ids << file.left(file.size() - 5);
    ids.removeAll(kDefaultTheme);
    ids.prepend(kDefaultTheme);
    return ids;
}

QMap<QString, QString> ThemeController::parseTheme(const QByteArray &json)
{
    QMap<QString, QString> out;
    const QJsonObject colors = QJsonDocument::fromJson(json).object().value(QStringLiteral("colors")).toObject();
    for (auto it = colors.constBegin(); it != colors.constEnd(); ++it) {
        if (!roleName(it.key()).isEmpty() && it.value().isString()) out.insert(it.key(), it.value().toString());
    }
    return out;
}

void ThemeController::applyColors(const QMap<QString, QString> &configValues)
{
    // Back to the base, then the theme on top (so a colour a theme does not define comes back).
    for (auto it = m_base.constBegin(); it != m_base.constEnd(); ++it) insert(it.key(), it.value());
    for (auto it = configValues.constBegin(); it != configValues.constEnd(); ++it) {
        const QString role = roleName(it.key());
        if (!role.isEmpty() && m_base.contains(role)) insert(role, it.value());
    }
}

bool ThemeController::applyTheme(const QString &id)
{
    QMap<QString, QString> colors;
    if (id != kDefaultTheme) {
        QFile file(QStringLiteral(":/themes/%1.json").arg(id));
        if (id.isEmpty() || id.contains(QLatin1Char('/')) || !file.open(QIODevice::ReadOnly)) return false;
        colors = parseTheme(file.readAll());
    }
    applyColors(colors);
    if (m_current != id) {
        m_current = id;
        emit themeChanged();
    }
    return true;
}

QVariantMap ThemeController::themeColors(const QString &id) const
{
    QVariantMap out;
    if (id == kDefaultTheme) {
        for (auto it = m_base.constBegin(); it != m_base.constEnd(); ++it) out.insert(it.key(), it.value());
        return out;
    }
    QFile file(QStringLiteral(":/themes/%1.json").arg(id));
    if (id.contains(QLatin1Char('/')) || !file.open(QIODevice::ReadOnly)) return out;
    const auto colors = parseTheme(file.readAll());
    for (auto it = m_base.constBegin(); it != m_base.constEnd(); ++it) out.insert(it.key(), it.value());
    for (auto it = colors.constBegin(); it != colors.constEnd(); ++it) out.insert(roleName(it.key()), it.value());
    return out;
}

ThemeSwitcher::ThemeSwitcher(ThemeController *theme, QObject *parent)
    : QObject(parent), m_theme(theme)
{
    connect(theme, &ThemeController::themeChanged, this, &ThemeSwitcher::changed);
}

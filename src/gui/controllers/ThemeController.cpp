#include "ThemeController.h"

#include "ConfigController.h"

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
        if (!role.isEmpty()) insert(role, it.value());
    }
}

void ThemeController::setColor(const QString &role, const QString &value)
{
    if (contains(role)) insert(role, value);
}

#pragma once

#include <QMap>
#include <QQmlPropertyMap>
#include <QString>

class ConfigController;

// The colours of the app, for QML: `Theme.primary`, `Theme.bgApp`, `Theme.onAccent`...
// One property per `color_*` key of config.json (the prefix dropped, snake_case turned
// into camelCase: `color_bg_app` -> `bgApp`), with the value of the merged configuration
// (compiled defaults, then the system / environment / user layers). The properties are
// notifying, so a theme change (TN14) can repaint the open screens through `setColor`.
//
// QML must not carry a colour of its own: every colour is a `color_*` key, so that an
// installation (or a theme) can change it. The exceptions are the flags (the colours of
// the countries) and the developer-only screens; see docs/project/COLORS_HOWTO.md.
class ThemeController : public QQmlPropertyMap
{
    Q_OBJECT

public:
    explicit ThemeController(const ConfigController &config, QObject *parent = nullptr);
    // From configuration keys and values; the keys that are not `color_*` are ignored.
    explicit ThemeController(const QMap<QString, QString> &configValues, QObject *parent = nullptr);

    // "color_bg_app" -> "bgApp"; "" when `key` is not a colour key.
    static QString roleName(const QString &key);

    // Changes a colour at run time (a theme). `role` is the camelCase name.
    Q_INVOKABLE void setColor(const QString &role, const QString &value);
};

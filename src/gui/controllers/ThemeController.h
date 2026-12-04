#pragma once

#include <QMap>
#include <QStringList>
#include <QVariantMap>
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

    // ── Themes (themes/<id>.json, shipped in the resources) ─────────────
    // A theme is a set of `color_*` values over the configuration colours; "classic" (or
    // an unknown id) is the configuration as it is.
    static const QString kDefaultTheme;
    // Ids of the available themes, "classic" first and then alphabetical.
    Q_INVOKABLE QStringList themeIds() const;
    Q_INVOKABLE QString currentTheme() const { return m_current; }
    // Applies the theme; false (and nothing changes) when it does not exist.
    Q_INVOKABLE bool applyTheme(const QString &id);
    // role -> value of the colours the theme defines (for previews).
    Q_INVOKABLE QVariantMap themeColors(const QString &id) const;
    // role -> value of a theme file's `colors` object (`color_*` keys); empty on bad JSON.
    static QMap<QString, QString> parseTheme(const QByteArray &json);
    // Applies colour values (keys `color_*`) over the base colours of the configuration.
    void applyColors(const QMap<QString, QString> &configValues);

signals:
    void themeChanged();

private:
    QMap<QString, QString> m_base;   // role -> configuration value
    QString m_current;
};

// QML cannot see the methods of a QQmlPropertyMap subclass (only its properties), so the
// theme operations are exposed to QML as `Themes`, and the colours as `Theme`.
class ThemeSwitcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString current READ current NOTIFY changed)
    Q_PROPERTY(QStringList ids READ ids CONSTANT)

public:
    explicit ThemeSwitcher(ThemeController *theme, QObject *parent = nullptr);
    QString current() const { return m_theme->currentTheme(); }
    QStringList ids() const { return m_theme->themeIds(); }
    Q_INVOKABLE bool apply(const QString &id) { return m_theme->applyTheme(id); }
    Q_INVOKABLE QVariantMap colors(const QString &id) const { return m_theme->themeColors(id); }

signals:
    void changed();

private:
    ThemeController *m_theme;
};

#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <zowi/config_store.h>

class ConfigController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool devMode READ devMode CONSTANT)
    // Opacity of the controls that cannot be used now (no robot, disabled): `disabled_opacity`.
    Q_PROPERTY(qreal dimOpacity READ dimOpacity CONSTANT)
    // Which optional configuration files exist (status bar indicators). Read once at
    // start: the layers are applied at start too, so a change needs a restart.
    Q_PROPERTY(bool systemConfigFound READ systemConfigFound CONSTANT)
    Q_PROPERTY(bool userConfigFound READ userConfigFound CONSTANT)
    // The user file exists and the system allows it (allow_user_config).
    Q_PROPERTY(bool userConfigActive READ userConfigActive CONSTANT)
    // Administration locks in effect (zowi::ConfigStore::adminLocks): a list of
    // { id, bySystem } maps, for the status bar detail panel and the shortcut notices.
    Q_PROPERTY(QVariantList adminLocks READ adminLocks CONSTANT)
    Q_PROPERTY(bool devOverlayVisible READ devOverlayVisible WRITE setDevOverlayVisible NOTIFY devOverlayVisibleChanged)

public:
    explicit ConfigController(QObject *parent = nullptr);

    Q_INVOKABLE QString get(const QString &key) const;
    // Label of a text button: the emoticon in front of the text, unless `button_emojis` is false.
    Q_INVOKABLE QString btn(const QString &emoji, const QString &text) const;
    // The system config file defines this key (nothing below it can change it).
    bool definedBySystem(const QString &key) const { return m_store.definedBySystem(key.toStdString()); }
    bool definedByOverride(const QString &key) const { return m_store.definedByOverride(key.toStdString()); }
    // Every key of the merged configuration (compiled defaults and the override layers).
    QStringList keys() const;
    bool devMode() const;
    qreal dimOpacity() const;

    bool systemConfigFound() const { return m_layers.systemFound; }
    bool userConfigFound() const { return m_layers.userFound; }
    bool userConfigActive() const { return m_layers.userFound && m_layers.userAllowed; }
    QVariantList adminLocks() const;
    // Keys written in the system ("system") or user ("user") config file, for the
    // status bar's Ctrl+Alt+click list: { key, value, state, known } maps, sorted by
    // key; state is "active", "overridden" or "ignored" (zowi::ConfigStore::fileEntries).
    Q_INVOKABLE QVariantList fileEntries(const QString &layer) const;
    // ZOWI_* variables of the environment, sorted by name, for the start-up log:
    // { name, key, value, state, known } maps; state is "active", "overridden" (the
    // system file sets the key) or "ignored" (allow_environment_config is false, or the
    // key can only be set by the system file). Empty variables count as not set.
    QVariantList environmentEntries() const;
    // Path of that file ("system" / "user"), shown at the top of the list.
    Q_INVOKABLE QString filePath(const QString &layer) const;

    bool devOverlayVisible() const;
    void setDevOverlayVisible(bool visible);

signals:
    void devOverlayVisibleChanged();

private:
    zowi::ConfigStore m_store;
    zowi::ConfigLayerStatus m_layers;
    bool m_devOverlayVisible;
};

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <zowi/achievements.h>

class RobotController;
class ConfigController;

// QML bridge over zowi::AchievementsStore: the achievements layer. 28
// collectible achievements (movements, animations, games, the robot) that are unlocked
// by playing; unlocking one shows a notice, celebrates on the robot and can open
// content (the gamepad movements, the Mouths Editor). Its own file
// (ZowiAchievements.json), separate from the session.
//
// The whole layer is switched by config keys (see CONFIG_HOWTO.md):
// `achievements_enabled` turns it off completely (nothing is recorded, shown or
// locked), `achievements_lock_content` decides whether achievements gate content,
// `achievements_notify`, `achievements_robot_celebration`,
// `achievements_easter_egg` and the threshold keys (`achievements_days_of_use`,
// `achievements_timeline_chips`, ...) tune the rest.
class AchievementsController : public QObject
{
    Q_OBJECT

public:
    struct Settings {
        bool enabled = true;
        bool lockContent = true;
        bool notify = true;
        bool robotCelebration = true;
        bool easterEgg = true;
        bool allowShortcuts = false;   // `achievements_allow_shortcuts` (system file only)
        // Thresholds of the unlock rules (`achievements_*` keys); the defaults are
        // those of AchievementRules, a bad or missing value keeps the default.
        zowi::AchievementRules rules;
    };

    explicit AchievementsController(const Settings &settings, QObject *parent = nullptr);
    // Reads the `achievements_*` keys of config.json (with its override layers).
    static Settings settingsFrom(const ConfigController &config);

    Q_PROPERTY(bool enabled READ enabled NOTIFY settingsChanged)
    Q_PROPERTY(bool locking READ locking NOTIFY settingsChanged)  // enabled and achievements gate content
    Q_PROPERTY(bool lockContent READ lockContent NOTIFY settingsChanged)  // the lock switch itself (TN22 panel)
    Q_PROPERTY(bool shortcutsAllowed READ shortcutsAllowed CONSTANT)
    Q_PROPERTY(bool notifyEnabled READ notifyEnabled CONSTANT)
    Q_PROPERTY(bool easterEggEnabled READ easterEggEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QStringList unlockedIds READ unlockedIds NOTIFY achievementsChanged)
    Q_PROPERTY(int unlockedCount READ unlockedCount NOTIFY achievementsChanged)
    Q_PROPERTY(int total READ total CONSTANT)
    // Thresholds of the unlock rules, for the "how to unlock" texts.
    Q_PROPERTY(int daysOfUse READ daysOfUse CONSTANT)
    Q_PROPERTY(int timelineChips READ timelineChips CONSTANT)
    Q_PROPERTY(int danceMovements READ danceMovements CONSTANT)
    Q_PROPERTY(int memoryScore READ memoryScore CONSTANT)
    Q_PROPERTY(int mouthsLevel READ mouthsLevel CONSTANT)
    Q_PROPERTY(int mouthsSent READ mouthsSent CONSTANT)
    Q_PROPERTY(int soundsPlayed READ soundsPlayed CONSTANT)
    Q_PROPERTY(int memoryElephantScore READ memoryElephantScore CONSTANT)
    Q_PROPERTY(int podiumPlaces READ podiumPlaces CONSTANT)
    // How many projects award an achievement by passing their quiz ("top_student").
    Q_PROPERTY(int quizCount READ quizCount NOTIFY achievementsChanged)

    bool enabled() const { return m_settings.enabled; }
    bool locking() const { return m_settings.enabled && m_settings.lockContent; }
    bool lockContent() const { return m_settings.lockContent; }
    bool shortcutsAllowed() const { return m_settings.allowShortcuts; }
    bool notifyEnabled() const { return m_settings.notify; }
    bool easterEggEnabled() const { return m_settings.enabled && m_settings.easterEgg; }
    QStringList unlockedIds() const { return m_unlocked; }
    int unlockedCount() const { return m_unlocked.size(); }
    int total() const { return zowi::AchievementsStore::total(); }
    int daysOfUse() const { return m_rules.daysOfUse; }
    int timelineChips() const { return m_rules.timelineChips; }
    int danceMovements() const { return m_rules.danceMovements; }
    int memoryScore() const { return m_rules.memoryScore; }
    int mouthsLevel() const { return m_rules.mouthsLevel; }
    int mouthsSent() const { return m_rules.mouthsSent; }
    int soundsPlayed() const { return m_rules.soundsPlayed; }
    int memoryElephantScore() const { return m_rules.memoryElephant; }
    int podiumPlaces() const { return m_rules.podiumPlaces; }
    int quizCount() const;

    // Run-time switches (keyboard shortcuts of main.qml). They only last until the
    // app closes: the config keys `achievements_enabled` / `achievements_lock_content`
    // stay the defaults. Both return the new value.
    Q_INVOKABLE bool toggleEnabled();
    Q_INVOKABLE bool toggleLockContent();

    // The robot celebrates every unlock with the VICTORY gesture (when connected).
    // It also watches the connection: the first one earns "hello", and the first
    // one over each transport (USB, Bluetooth) counts for "both_ways".
    void setRobotController(RobotController *robot);
    // Applies the administrator switches (layer on/off, content locking), e.g. after the session changed.
    void setAdminSwitches(bool enabled, bool lockContent);
    // Achievement ids that passing a project quiz awards (for "top_student").
    void setQuizAchievementIds(const QStringList &ids);

    // [{ id, type ("movement"|"animation"|"game"), unlocked }] in catalog order.
    Q_INVOKABLE QVariantList list() const;
    Q_INVOKABLE bool isUnlocked(const QString &id) const;
    Q_INVOKABLE QString typeOf(const QString &id) const;  // "movement" | "animation" | "game" | ""
    // True when the content tied to `id` can be used: the layer or its locking is
    // off, or the achievement is unlocked.
    Q_INVOKABLE bool available(const QString &id) const;

    // ── events from the app (all no-ops while the layer is disabled) ────
    Q_INVOKABLE void appStarted();                 // once per launch, after the Home screen is up
    Q_INVOKABLE void gamepadOpened();
    Q_INVOKABLE void timelineOpened();
    Q_INVOKABLE void projectCompleted(const QString &achievementId);
    Q_INVOKABLE void mouthSent(const QString &command);     // a mouth reached the robot
    Q_INVOKABLE void soundPlayed(int melodyId);              // a sound was played on the robot
    Q_INVOKABLE void robotRenamed();                         // the robot confirmed its new name
    Q_INVOKABLE void firmwareInstalled();                    // a project firmware was installed

    // The hidden corner buttons of the achievements screen: pressing 1, 2 and 3
    // in order unlocks everything.
    Q_INVOKABLE void easterEggStep(int step);
    // A locked control was pressed: the UI explains how to unlock it.
    Q_INVOKABLE void showLockedHint(const QString &id);

    // A calibration was saved for the first time (or again): unlocks `calibrated`.
    Q_INVOKABLE void onCalibrated();

    // "Delete achievements": back to the initial state. Rankings are untouched.
    Q_INVOKABLE void resetAll();

public slots:
    void onMemoryGameOver(int score);
    void onMouthsGameOver(int score);
    void onTimelineCompleted(int score, bool eligible, int chips, int movements, int kinds);
    // Position (1-based) in the world ranking after sharing a score.
    void onWorldPosition(int position);
    void onRobotConnectionChanged();

signals:
    void achievementsChanged();
    void settingsChanged();
    void achievementUnlocked(const QString &id);
    void lockedHint(const QString &id);

private:
    bool unlock(const QString &id);
    void checkTopStudent();
    void refresh();
    void celebrate();
    void watchFile();

    Settings m_settings;
    zowi::AchievementRules m_rules;
    zowi::AchievementsStore m_store;
    QStringList m_unlocked;
    RobotController *m_robot = nullptr;
    std::vector<std::string> m_quizIds;
    bool m_egg1 = false;
    bool m_egg2 = false;
    // Watches ZowiAchievements.json (and its folder, for when it is created) so a change
    // made by `zowi_cli achievements lock/unlock/reset` reaches the running app.
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
};

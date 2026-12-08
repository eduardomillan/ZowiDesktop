#include "AchievementsController.h"
#include <QFileInfo>

#include <algorithm>

#include <QDate>
#include <QDebug>

#include <zowi/robot_commands.h>

#include <zowi/config_store.h>

#include "ConfigController.h"
#include "RobotController.h"

AchievementsController::Settings AchievementsController::settingsFrom(const ConfigController &config)
{
    auto flag = [&](const char *key, bool fallback) {
        return zowi::ConfigStore::parseBool(config.get(QString::fromLatin1(key)).toStdString(), fallback);
    };
    Settings s;
    s.enabled = flag("achievements_enabled", true);
    s.lockContent = flag("achievements_lock_content", true);
    s.notify = flag("achievements_notify", true);
    s.robotCelebration = flag("achievements_robot_celebration", true);
    s.easterEgg = flag("achievements_easter_egg", true);
    s.allowShortcuts = flag("achievements_allow_shortcuts", false);
    // Thresholds: a positive whole number replaces the default, anything else is ignored.
    auto threshold = [&](const char *key, int &target) {
        bool ok = false;
        const int value = config.get(QString::fromLatin1(key)).toInt(&ok);
        if (ok && value > 0) target = value;
    };
    threshold("achievements_choreography_kinds", s.rules.choreographyKinds);
    threshold("achievements_dance_movements", s.rules.danceMovements);
    threshold("achievements_days_of_use", s.rules.daysOfUse);
    threshold("achievements_memory_elephant_score", s.rules.memoryElephant);
    threshold("achievements_memory_score", s.rules.memoryScore);
    threshold("achievements_mouths_level", s.rules.mouthsLevel);
    threshold("achievements_mouths_sent", s.rules.mouthsSent);
    threshold("achievements_podium_places", s.rules.podiumPlaces);
    threshold("achievements_sounds_played", s.rules.soundsPlayed);
    threshold("achievements_timeline_chips", s.rules.timelineChips);
    return s;
}

AchievementsController::AchievementsController(const Settings &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    m_rules = settings.rules;
    refresh();

    // A change made by `zowi_cli` (lock / unlock / reset) reaches the running app. Our own
    // writes find no difference in refresh() and signal nothing.
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(150);
    connect(&m_reloadTimer, &QTimer::timeout, this, [this]() {
        refresh();
        watchFile();   // a replaced file loses its watch
    });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    watchFile();
}

void AchievementsController::watchFile()
{
    const QString path = QString::fromStdString(m_store.filePath());
    const QString dir = QFileInfo(path).absolutePath();
    if (!m_watcher.directories().contains(dir)) m_watcher.addPath(dir);
    if (QFileInfo::exists(path) && !m_watcher.files().contains(path)) m_watcher.addPath(path);
}

void AchievementsController::setAdminSwitches(bool enabled, bool lockContent)
{
    if (m_settings.enabled == enabled && m_settings.lockContent == lockContent) return;
    m_settings.enabled = enabled;
    m_settings.lockContent = lockContent;
    emit settingsChanged();
}

void AchievementsController::setRobotController(RobotController *robot)
{
    m_robot = robot;
    if (m_robot) {
        connect(m_robot, &RobotController::connectionChanged,
                this, &AchievementsController::onRobotConnectionChanged);
    }
}

void AchievementsController::setQuizAchievementIds(const QStringList &ids)
{
    m_quizIds.clear();
    for (const auto &id : ids) {
        const std::string s = id.toStdString();
        if (zowi::AchievementsStore::isKnown(s) &&
            std::find(m_quizIds.begin(), m_quizIds.end(), s) == m_quizIds.end())
            m_quizIds.push_back(s);
    }
    emit achievementsChanged();
}

int AchievementsController::quizCount() const
{
    return static_cast<int>(m_quizIds.size());
}

void AchievementsController::refresh()
{
    QStringList ids;
    for (const auto &a : m_store.list()) {
        if (a.unlocked) ids << QString::fromStdString(a.id);
    }
    if (ids != m_unlocked) {
        m_unlocked = ids;
        emit achievementsChanged();
    }
}

QVariantList AchievementsController::list() const
{
    QVariantList out;
    for (const auto &a : m_store.list()) {
        QVariantMap m;
        m["id"] = QString::fromStdString(a.id);
        m["type"] = QString::fromUtf8(zowi::achievementTypeName(a.type));
        m["unlocked"] = a.unlocked;
        out << m;
    }
    return out;
}

QString AchievementsController::typeOf(const QString &id) const
{
    for (const auto &a : zowi::AchievementsStore::catalog()) {
        if (QString::fromStdString(a.id) == id) return QString::fromUtf8(zowi::achievementTypeName(a.type));
    }
    return QString();
}

bool AchievementsController::isUnlocked(const QString &id) const
{
    return m_unlocked.contains(id);
}

bool AchievementsController::available(const QString &id) const
{
    return !locking() || m_unlocked.contains(id);
}

bool AchievementsController::unlock(const QString &id)
{
    if (!m_settings.enabled) return false;
    if (!m_store.unlock(id.toStdString())) return false;
    qInfo() << "[achievements] unlocked" << id;
    refresh();
    emit achievementUnlocked(id);
    celebrate();
    return true;
}

bool AchievementsController::toggleEnabled()
{
    if (!m_settings.allowShortcuts) return m_settings.enabled;
    m_settings.enabled = !m_settings.enabled;
    emit settingsChanged();
    return m_settings.enabled;
}

bool AchievementsController::toggleLockContent()
{
    if (!m_settings.allowShortcuts) return m_settings.lockContent;
    m_settings.lockContent = !m_settings.lockContent;
    emit settingsChanged();
    return m_settings.lockContent;
}

void AchievementsController::celebrate()
{
    if (!m_settings.robotCelebration || !m_robot || !m_robot->isConnected()) return;
    m_robot->sendData(QString::fromStdString(zowi::commandGesture(zowi::GestureId::Victory)));
}

void AchievementsController::appStarted()
{
    if (!m_settings.enabled) return;
    const auto start = m_store.logAppStart(QDate::currentDate().toString(Qt::ISODate).toStdString());
    for (const auto &id : zowi::achievementsForAppStart(start.notFirstUsage, start.daysOfUse, m_rules))
        unlock(QString::fromStdString(id));
}

void AchievementsController::gamepadOpened()
{
    if (!m_settings.enabled) return;
    const bool timelineSeen = m_store.hasVisited(zowi::kTimelineGame);
    const bool first = m_store.markVisited(zowi::kGamepadGame);
    if (zowi::shakeLegOnFirstVisit(first, timelineSeen)) unlock(QStringLiteral("shake_leg"));
}

void AchievementsController::timelineOpened()
{
    if (!m_settings.enabled) return;
    const bool gamepadSeen = m_store.hasVisited(zowi::kGamepadGame);
    const bool first = m_store.markVisited(zowi::kTimelineGame);
    if (zowi::shakeLegOnFirstVisit(first, gamepadSeen)) unlock(QStringLiteral("shake_leg"));
}

void AchievementsController::projectCompleted(const QString &achievementId)
{
    // Projects carry the id of the achievement they award; an unknown id (for
    // example a new project without one) simply awards nothing.
    if (achievementId.isEmpty()) return;
    unlock(achievementId);
    checkTopStudent();
}

void AchievementsController::checkTopStudent()
{
    std::vector<std::string> unlocked;
    for (const auto &id : m_unlocked) unlocked.push_back(id.toStdString());
    if (zowi::unlocksTopStudent(m_quizIds, unlocked)) unlock(QStringLiteral("top_student"));
}

void AchievementsController::onMemoryGameOver(int score)
{
    if (zowi::unlocksInLove(score, m_rules)) unlock(QStringLiteral("in_love"));
    if (zowi::unlocksMemoryElephant(score, m_rules)) unlock(QStringLiteral("memory_elephant"));
}

void AchievementsController::onMouthsGameOver(int score)
{
    if (zowi::unlocksMouthsEditor(score, m_rules)) unlock(QStringLiteral("mouths_editor"));
}

void AchievementsController::onTimelineCompleted(int score, bool eligible, int chips, int movements, int kinds)
{
    Q_UNUSED(score)
    Q_UNUSED(eligible)
    if (zowi::unlocksAnxious(chips, m_rules)) unlock(QStringLiteral("anxious"));
    if (zowi::unlocksAscendingTurn(movements, m_rules)) unlock(QStringLiteral("ascending_turn"));
    if (zowi::unlocksChoreographer(kinds, m_rules)) unlock(QStringLiteral("choreographer"));
}

void AchievementsController::mouthSent(const QString &command)
{
    if (!m_settings.enabled) return;
    const int distinct = m_store.addDistinct(zowi::kMouthsSentSet, command.trimmed().toStdString());
    if (zowi::unlocksMouthArtist(distinct, m_rules)) unlock(QStringLiteral("mouth_artist"));
}

void AchievementsController::soundPlayed(int melodyId)
{
    if (!m_settings.enabled) return;
    const int distinct = m_store.addDistinct(zowi::kSoundsPlayedSet, std::to_string(melodyId));
    if (zowi::unlocksDj(distinct, m_rules)) unlock(QStringLiteral("dj"));
}

void AchievementsController::robotRenamed()
{
    unlock(QStringLiteral("new_name"));
}

void AchievementsController::firmwareInstalled()
{
    unlock(QStringLiteral("new_brain"));
}

void AchievementsController::onWorldPosition(int position)
{
    if (zowi::unlocksPodium(position, m_rules)) unlock(QStringLiteral("podium"));
}

void AchievementsController::onRobotConnectionChanged()
{
    if (!m_settings.enabled || !m_robot || !m_robot->isConnected()) return;
    unlock(QStringLiteral("hello"));
    const int transport = m_robot->activeTransport();
    if (transport == RobotController::Usb) m_store.markVisited(zowi::kUsbTransport);
    else if (transport == RobotController::Bluetooth) m_store.markVisited(zowi::kBluetoothTransport);
    else return;
    if (zowi::unlocksBothWays(m_store.hasVisited(zowi::kUsbTransport),
                              m_store.hasVisited(zowi::kBluetoothTransport)))
        unlock(QStringLiteral("both_ways"));
}

void AchievementsController::onCalibrated()
{
    unlock(QStringLiteral("calibrated"));
}

void AchievementsController::easterEggStep(int step)
{
    if (!easterEggEnabled()) return;
    if (step == 1) {
        m_egg1 = true;
    } else if (step == 2) {
        if (m_egg1) m_egg2 = true;
    } else if (step == 3) {
        if (m_egg1 && m_egg2) {
            m_egg1 = m_egg2 = false;
            const int newly = m_store.unlockAll();
            qInfo() << "[achievements] easter egg: unlocked" << newly;
            refresh();
            celebrate();
        }
    }
}

void AchievementsController::showLockedHint(const QString &id)
{
    if (locking() && !m_unlocked.contains(id)) emit lockedHint(id);
}

void AchievementsController::resetAll()
{
    if (!m_settings.enabled) return;
    m_store.reset();
    m_egg1 = m_egg2 = false;
    qInfo() << "[achievements] reset";
    refresh();
}

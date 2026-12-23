#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QLocale>
#include <QIcon>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <QStandardPaths>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>
#include <QMutexLocker>
#include <QQuickStyle>
#include <QFont>
#include <QFontDatabase>
#ifdef QT_DEBUG
#include <QFileSystemWatcher>
#include <QDirIterator>
#endif

// --- Logging to a daily file ------------------------------------------------
// All qDebug/qInfo/qWarning/qCritical output is forwarded both to stderr and to
// a per-day log file under the platform's AppData location, so users/developers
// can inspect what happened across runs. Append mode preserves past runs.
namespace {
QMutex g_logMutex;
QFile   g_logFile;

// Minimum severity mirrored to the terminal (stderr). Lower number => more
// verbose. Configured from config.json "log_level" (debug/info/warning/error);
// defaults to INFO so DEBUG noise stays out of the terminal. The daily file
// always keeps the full history regardless of this level.
int g_logLevel = 1; // 0=debug 1=info 2=warning 3=error

int logLevelFromName(const QString &name)
{
    if (name.compare("debug", Qt::CaseInsensitive) == 0) return 0;
    if (name.compare("warning", Qt::CaseInsensitive) == 0 ||
        name.compare("warn", Qt::CaseInsensitive) == 0) return 2;
    if (name.compare("error", Qt::CaseInsensitive) == 0) return 3;
    return 1; // "info" (and anything unrecognized) => INFO and above
}

void messageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    int severity;
    const char *level = "DEBUG";
    switch (type) {
    case QtDebugMsg:    severity = 0; level = "DEBUG"; break;
    case QtInfoMsg:     severity = 1; level = "INFO";  break;
    case QtWarningMsg:  severity = 2; level = "WARN";  break;
    case QtCriticalMsg: severity = 3; level = "ERROR"; break;
    case QtFatalMsg:    severity = 3; level = "FATAL"; break;
    default:            severity = 1; level = "INFO";  break;
    }

    QString category = ctx.category && ctx.category[0]
                       ? QString::fromUtf8(ctx.category) : QString();
    QString line = QStringLiteral("[%1] %2%3 %4")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz"))
            .arg(QString::fromUtf8(level))
            .arg(category.isEmpty() ? QString() : " (" + category + ")")
            .arg(msg);

    // Mirror to stderr only when at or above the configured terminal level.
    if (severity >= g_logLevel) {
        fprintf(stderr, "%s\n", line.toUtf8().constData());
        fflush(stderr);
    }

    // The daily file keeps the complete history regardless of level.
    QMutexLocker lock(&g_logMutex);
    if (g_logFile.isOpen()) {
        g_logFile.write((line + QStringLiteral("\n")).toUtf8());
        g_logFile.flush();
    }
}

QString openLogFile()
{
    // Logs live under ~/.local/share/ZowiDesktop (Linux) regardless of the
    // application/organization names, so use the generic data location and
    // append the app folder explicitly (AppDataLocation would produce a
    // duplicated ~/.local/share/ZowiDesktop/ZowiDesktop on Linux).
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/ZowiDesktop";
    if (!QDir().mkpath(dir))
        return QString();
    // One file per day, e.g. ZowiDesktop-2026-07-19.log
    const QString path = dir + "/ZowiDesktop-" +
            QDate::currentDate().toString("yyyy-MM-dd") + ".log";
    g_logFile.setFileName(path);
    // Append (preserve previous runs); open for read/write, create if missing.
    if (!g_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return QString();
    return path;
}
} // namespace

#include "controllers/TranslatorController.h"
#include "controllers/SessionController.h"
#include "controllers/RobotController.h"
#include "controllers/ConfigController.h"
#include "controllers/SingleInstanceController.h"
#include "controllers/GamepadController.h"
#include "controllers/ThemeController.h"
#include "controllers/UpdateRulesController.h"
#include "controllers/CalibrationSessionController.h"
#include "controllers/CommandsController.h"
#include "controllers/ProjectsController.h"
#include <zowi/connection_rules.h>
#include "controllers/ZowiDiceController.h"
#include "controllers/MouthsGameController.h"
#include "controllers/TimelineController.h"
#include "controllers/RankingController.h"
#include "controllers/AchievementsController.h"
#include "controllers/OnlineRankingClient.h"
#include "UpdatePlatform.h"

static QQmlApplicationEngine *s_engine = nullptr;
static QString s_qmlPath;

static void reloadQml()
{
    if (!s_engine) return;
    auto roots = s_engine->rootObjects();
    for (auto *obj : roots)
        obj->deleteLater();
    s_engine->clearComponentCache();
    s_engine->load(s_qmlPath);
}

#ifdef QT_DEBUG
static void watchQmlDir(QFileSystemWatcher &watcher, const QString &dir)
{
    watcher.addPath(dir);
    QDirIterator it(dir, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext())
        watcher.addPath(it.next());
}
#endif

int main(int argc, char *argv[])
{
    // Create the application and set its identity first: QStandardPaths
    // (e.g. the config and session folders) depend on the application and
    // organization names being set. The daily log folder does not.
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    app.setApplicationName("ZowiDesktop");
    app.setOrganizationName("ZowiDesktop");
    app.setWindowIcon(QIcon(":/images/app_icon.png"));

    // Bundled Noto Sans as the app-wide font: the system fonts of some
    // targets (e.g. LliureX monospace) lack accents/Cyrillic glyphs.
    QFontDatabase::addApplicationFont(":/fonts/NotoSans-Regular.ttf");
    QFontDatabase::addApplicationFont(":/fonts/NotoSans-Bold.ttf");
    app.setFont(QFont(QStringLiteral("Noto Sans")));

    // Install the log handler early so every message (including ones emitted
    // during setup below) is captured to the daily file.
    const QString logPath = openLogFile();
    qInstallMessageHandler(messageHandler);
    qAddPostRoutine([]() {
        QMutexLocker lock(&g_logMutex);
        if (g_logFile.isOpen()) {
            g_logFile.flush();
            g_logFile.close();
        }
    });

    // One window only (`single_instance`, default "true"). A second copy finds the
    // first one, tells it to show its notice, logs a warning and closes. It stops
    // before the "started" line, so its log only holds that warning.
    ConfigController config;
    SingleInstanceController singleInstance;
    const bool singleInstanceOn = zowi::ConfigStore::parseBool(config.get("single_instance").toStdString(), true);
    if (singleInstanceOn) {
        if (SingleInstanceController::anotherInstanceRunning(SingleInstanceController::defaultName())) {
            qWarning() << "ZowiDesktop is already running: this copy closes and the open window is shown";
            return 0;
        }
        singleInstance.listen(SingleInstanceController::defaultName());
    }

    if (logPath.isEmpty())
        qWarning() << "Logging: could not open the daily log file";
    else
        qInfo() << "ZowiDesktop started; logging to" << logPath;

    QString appDir = QCoreApplication::applicationDirPath();
    app.addLibraryPath(appDir);

    // --- Controllers (wrapping core library) ---
    TranslatorController translator;
    SessionController session;
    RobotController robot;
    ThemeController theme(config);
    UpdateRulesController updateRules;
    ThemeSwitcher themes(&theme);
    // Real game controller (SDL2): off with `gamepad_enabled` false or in a build without SDL2.
    GamepadController gamepad(zowi::ConfigStore::parseBool(config.get("gamepad_enabled").toStdString(), true));
    CalibrationSessionController calibration;
    CommandsController commands;
    ProjectsController projects(&translator, &session);
    projects.configureQuizBlocking(zowi::ConfigStore::parseBool(config.get("projects_quiz_wait").toStdString(), true),
                                   config.definedByOverride("projects_quiz_wait"));
    ZowiDiceController zowiDice;
    MouthsGameController mouths;
    TimelineController timeline;
    RankingController ranking(zowi::ConfigStore::parseBool(config.get("ranking_enabled").toStdString(), true));
    // `zowi_cli achievements layer|locking on|off` leave a choice in the session ("true" /
    // "false"). It only fills in what no override layer (system file, environment, user
    // file) defines: system > user > session > compiled default (zowi::resolveAdminSwitch).
    auto achievementsSettings = AchievementsController::settingsFrom(config);
    const auto adminChoice = [&session, &config](const char *sessionKey, const char *configKey, bool &value) {
        const QString v = session.getString(QString::fromLatin1(sessionKey));
        const bool has = v == QLatin1String("true") || v == QLatin1String("false");
        value = zowi::resolveAdminSwitch(config.definedByOverride(QString::fromLatin1(configKey)), value,
                                         has, v == QLatin1String("true"));
    };
    // The two switches as they resolve now (config layers, then the session choice).
    const auto resolveAchievementSwitches = [&](bool &enabled, bool &lockContent) {
        const auto base = AchievementsController::settingsFrom(config);
        enabled = base.enabled;
        lockContent = base.lockContent;
        adminChoice("adminAchievementsEnabled", "achievements_enabled", enabled);
        adminChoice("adminAchievementsLockContent", "achievements_lock_content", lockContent);
    };
    resolveAchievementSwitches(achievementsSettings.enabled, achievementsSettings.lockContent);
    AchievementsController achievements(achievementsSettings);
    // `zowi_cli` changed the session file while the app runs: read the switches again.
    QObject::connect(&session, &SessionController::externalChange, &achievements, [&]() {
        bool enabled = false, lockContent = false;
        resolveAchievementSwitches(enabled, lockContent);
        achievements.setAdminSwitches(enabled, lockContent);
    });
    QObject::connect(&session, &SessionController::externalChange, &projects, [&]() {
        projects.sessionChangedExternally();
    });
    achievements.setRobotController(&robot);
    achievements.setQuizAchievementIds(projects.quizAchievementIds());
    // Game results that can unlock achievements (Memory, Draw the mouths, Timeline).
    QObject::connect(&zowiDice, &ZowiDiceController::gameOver, &achievements, &AchievementsController::onMemoryGameOver);
    QObject::connect(&mouths, &MouthsGameController::gameOver, &achievements, &AchievementsController::onMouthsGameOver);
    QObject::connect(&timeline, &TimelineController::sequenceCompleted, &achievements, &AchievementsController::onTimelineCompleted);
    OnlineRankingClient onlineRanking(
        &ranking,
        zowi::ConfigStore::parseBool(config.get("ranking_online_allowed").toStdString(), true),
        config.get("ranking_online_read_url"), config.get("ranking_online_submit_url"));
    onlineRanking.setSession(&session);
    QObject::connect(&onlineRanking, &OnlineRankingClient::shared, &achievements, &AchievementsController::onWorldPosition);
    g_logLevel = logLevelFromName(config.get("log_level"));
    robot.setSessionController(&session);
    robot.configureStartup(config.definedBySystem("startup_connect"),
                           zowi::ConfigStore::parseBool(config.get("startup_connect").toStdString(), false));

    // Wire ZowiDiceController
    zowiDice.setRobotController(&robot);
    zowiDice.setSessionController(&session);
    zowiDice.setCommandsController(&commands);

    // Wire TimelineController
    timeline.setSessionController(&session);
    timeline.setRobotController(&robot);

    // Wire MouthsGameController (Draw the mouths / Pintabocas). Cosmetics are
    // forwarded to the robot only while connected (game logic works offline).
    QObject::connect(&mouths, &MouthsGameController::sendCommand, &robot,
                     [&robot](const QString &data) {
        if (robot.isConnected())
            robot.sendData(data);
    });
    mouths.setSessionController(&session);

    QString locale = session.getString("locale", "");
    // Until 0.14 "ca_ES" was the Valencian translation; it is now "va_ES" and
    // "ca_ES" is Catalan. Move a choice saved by an older version once.
    if (session.getString("localeSplitCaVa", "").isEmpty()) {
        if (locale == QLatin1String("ca_ES"))
            locale = QStringLiteral("va_ES");
        session.saveString("localeSplitCaVa", QStringLiteral("1"));
        if (!locale.isEmpty())
            session.saveString("locale", locale);
    }
    if (locale.isEmpty()) {
        locale = QLocale::system().name();
        // Valencian systems (LliureX) say ca_ES.UTF-8@valencia; QLocale drops the "@valencia".
        if (locale.startsWith(QLatin1String("ca"))) {
            for (const char *var : {"LC_ALL", "LC_MESSAGES", "LANG", "LANGUAGE"}) {
                const QString v = qEnvironmentVariable(var);
                if (v.isEmpty()) continue;
                if (v.contains(QLatin1String("valencia"))) locale = QStringLiteral("va_ES");
                break;
            }
        }
        if (locale.startsWith(QLatin1String("ca")) && locale != QLatin1String("va_ES"))
            locale = QStringLiteral("ca_ES");
        QStringList supported = translator.availableLocales();
        if (!supported.contains(locale))
            locale = "en_US";
        session.saveString("locale", locale);
    }
    translator.load(locale);

    // --- QML engine ---
    QQmlApplicationEngine engine;
    s_engine = &engine;

    engine.addImportPath(appDir + "/Qt/qml");

    engine.rootContext()->setContextProperty("Session", &session);
    engine.rootContext()->setContextProperty("Translator", &translator);
    engine.rootContext()->setContextProperty("Robot", &robot);
    engine.rootContext()->setContextProperty("Config", &config);
    engine.rootContext()->setContextProperty("SingleInstance", &singleInstance);
    engine.rootContext()->setContextProperty("Gamepad", &gamepad);
    engine.rootContext()->setContextProperty("Theme", &theme);
    theme.applyTheme(session.getString("theme", ThemeController::kDefaultTheme));
    engine.rootContext()->setContextProperty("Themes", &themes);
    engine.rootContext()->setContextProperty("Calibration", &calibration);
    engine.rootContext()->setContextProperty("Commands", &commands);
    engine.rootContext()->setContextProperty("Projects", &projects);
    engine.rootContext()->setContextProperty("ZowiDice", &zowiDice);
    engine.rootContext()->setContextProperty("Mouths", &mouths);
    engine.rootContext()->setContextProperty("Timeline", &timeline);
    engine.rootContext()->setContextProperty("Ranking", &ranking);
    engine.rootContext()->setContextProperty("Achievements", &achievements);
    engine.rootContext()->setContextProperty("OnlineRanking", &onlineRanking);
    engine.rootContext()->setContextProperty("AppVersion", QString(ZOWI_VERSION));
    engine.rootContext()->setContextProperty("UpdateCheck", &updateRules);
    engine.rootContext()->setContextProperty("UpdatePlatform", updatePlatform());

    // Live G commands from the calibration screen go through the same write path
    // as everything else the UI sends to the robot.
    QObject::connect(&calibration, &CalibrationSessionController::sendCommand,
                     &robot, &RobotController::sendData);

#ifdef QT_DEBUG
    s_qmlPath = QUrl::fromLocalFile("src/views/main.qml").toString();
#else
    s_qmlPath = "qrc:/src/views/main.qml";
#endif

    // No QML reload on a language change: that destroyed and recreated the
    // window. The language is only changed on the splash screen (and nothing
    // else is alive then but main.qml), and both rebuild their texts on
    // TranslatorController::languageChanged instead. A screen created later
    // already reads the new language. (Debug builds still hot-reload on file
    // changes, see below.)

    reloadQml();

#ifdef QT_DEBUG
    QFileSystemWatcher watcher;
    watchQmlDir(watcher, "src/views");
    QObject::connect(&watcher, &QFileSystemWatcher::directoryChanged,
                     [&watcher](const QString &path) {
        Q_UNUSED(path)
        watchQmlDir(watcher, "src/views");
    });
    QObject::connect(&watcher, &QFileSystemWatcher::fileChanged,
                     [](const QString &path) {
        reloadQml();
    });
#endif

    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}

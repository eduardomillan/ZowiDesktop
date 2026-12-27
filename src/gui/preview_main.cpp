#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QFont>
#include <QFontDatabase>
#include <QImage>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

#include "controllers/ConfigController.h"
#include "controllers/ThemeController.h"
#include "controllers/TranslatorController.h"
#include "controllers/CalibrationSessionController.h"
#include "controllers/CommandsController.h"
#include "controllers/MouthsGameController.h"
#include "controllers/ProjectsController.h"
#include "controllers/SessionController.h"
#include "controllers/TimelineController.h"
#include "controllers/RankingController.h"
#include "controllers/AchievementsController.h"
#include "controllers/OnlineRankingClient.h"
#include "UpdatePlatform.h"

class PreviewSession final : public QObject
{
    Q_OBJECT

public:
    explicit PreviewSession(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE QString loadActiveZowiDeviceAddress() const { return m_address; }
    Q_INVOKABLE QString loadActiveZowiName() const { return m_name; }
    Q_INVOKABLE QString loadActiveZowiTransport() const { return QStringLiteral("bt"); }
    Q_INVOKABLE bool hasDismissedWizard() const { return m_wizardDismissed; }
signals:
    void sessionChanged();
public:

    Q_INVOKABLE void saveActiveZowiDeviceAddress(const QString &address) { m_address = address; }
    Q_INVOKABLE void saveActiveZowiName(const QString &name) { m_name = name; }
    Q_INVOKABLE void saveWizardDismissed(bool dismissed) { m_wizardDismissed = dismissed; }

    Q_INVOKABLE QStringList keys() const { return m_values.keys(); }
    Q_INVOKABLE QString getRaw(const QString &key) const { return m_values.value(key).toString(); }
    Q_INVOKABLE QString getString(const QString &key, const QString &defaultValue = QString()) const
    { return m_values.value(key, defaultValue).toString(); }
    Q_INVOKABLE void saveString(const QString &key, const QString &value) { m_values.insert(key, value); }
    Q_INVOKABLE void clearActive() {
        QStringList toRemove;
        for (const auto &key : m_values.keys())
            if (key.startsWith("active"))
                toRemove.append(key);
        for (const auto &key : toRemove)
            m_values.remove(key);
        m_address.clear();
        m_name.clear();
    }
    Q_INVOKABLE void clearActiveWithContent() {
        QStringList toRemove;
        for (const auto &key : m_values.keys())
            if (key.startsWith("active") && !m_values.value(key).toString().isEmpty())
                toRemove.append(key);
        for (const auto &key : toRemove)
            m_values.remove(key);
        m_address.clear();
        m_name.clear();
    }

private:
    QString m_address;
    QString m_name;
    bool m_wizardDismissed = false;
    QVariantMap m_values;
};

class PreviewBluetooth final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(bool scanning READ isScanning NOTIFY scanningChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceChanged)
    Q_PROPERTY(QString deviceAddress READ deviceAddress NOTIFY deviceChanged)
    // Minimal subset of RobotController's status API, for StatusBar.qml.
    Q_PROPERTY(bool connecting READ isConnecting CONSTANT)
    Q_PROPERTY(int battery READ battery NOTIFY connectionChanged)
    Q_PROPERTY(int lowBatteryThreshold READ lowBatteryThreshold CONSTANT)
    Q_PROPERTY(QString appId READ appId NOTIFY connectionChanged)
    Q_PROPERTY(int activeTransport READ activeTransport CONSTANT)
    Q_PROPERTY(int TransportBluetooth READ transportBluetooth CONSTANT)
    Q_PROPERTY(int TransportUsb READ transportUsb CONSTANT)
    Q_PROPERTY(int situation READ situation NOTIFY connectionChanged)
    Q_PROPERTY(int SituationDemo READ situationDemo CONSTANT)
    Q_PROPERTY(int SituationTransportLost READ situationTransportLost CONSTANT)
    Q_PROPERTY(int SituationStandby READ situationStandby CONSTANT)
    Q_PROPERTY(bool startupConnect READ startupConnect WRITE setStartupConnect NOTIFY connectionChanged)
    Q_PROPERTY(bool startupConnectLocked READ startupConnectLocked CONSTANT)

public:
    explicit PreviewBluetooth(QObject *parent = nullptr) : QObject(parent) {}

    bool isConnected() const { return m_connected; }
    bool isScanning() const { return m_scanning; }
    QString deviceName() const { return m_deviceName; }
    QString deviceAddress() const { return m_deviceAddress; }
    bool isConnecting() const { return false; }
    int battery() const { return m_connected ? 80 : -1; }
    int lowBatteryThreshold() const { return 50; }
    QString appId() const { return m_connected ? QStringLiteral("ZOWI_BASE_v2") : QString(); }
    int activeTransport() const { return 1; }
    int transportBluetooth() const { return 1; }
    int transportUsb() const { return 2; }
    // 1 = Unregistered, 3 = Connected (same numbering as RobotController).
    int situation() const { return m_connected ? 3 : 1; }
    int situationDemo() const { return 0; }
    int situationTransportLost() const { return 5; }
    int situationStandby() const { return 6; }
    bool startupConnect() const { return m_startupConnect; }
    void setStartupConnect(bool on) { m_startupConnect = on; emit connectionChanged(); }
    bool startupConnectLocked() const { return false; }

    void setInitialConnection(const QString &name, const QString &address)
    {
        m_connected = true;
        m_deviceName = name;
        m_deviceAddress = address;
    }

    // Mirrors RobotController::setDeviceName (used after a successful rename).
    Q_INVOKABLE void setDeviceName(const QString &name)
    {
        m_deviceName = name;
        emit deviceChanged();
    }

    Q_INVOKABLE void startScan()
    {
        if (m_scanning)
            return;

        m_scanning = true;
        emit scanningChanged();

        QTimer::singleShot(250, this, [this]() {
            emit deviceDiscovered(QStringLiteral("Zowi Demo"), QStringLiteral("B4:9D:0B:32:41:0E"));
        });
        QTimer::singleShot(450, this, [this]() {
            emit deviceDiscovered(QStringLiteral("Zowi Lab"), QStringLiteral("B4:9D:0B:32:41:0F"));
        });
        QTimer::singleShot(700, this, [this]() {
            stopScan();
        });
    }

    Q_INVOKABLE void stopScan()
    {
        if (!m_scanning)
            return;

        m_scanning = false;
        emit scanningChanged();
        emit scanFinished();
    }

    Q_INVOKABLE void connectToDevice(const QString &address)
    {
        m_deviceAddress = address;
        emit deviceChanged();

        QTimer::singleShot(300, this, [this, address]() {
            m_connected = true;
            m_deviceName = address.endsWith(QLatin1Char('F'))
                ? QStringLiteral("Zowi Lab")
                : QStringLiteral("Zowi Demo");
            emit deviceChanged();
            emit connectionChanged();
        });
    }

    Q_INVOKABLE void disconnectFromDevice()
    {
        m_connected = false;
        m_deviceName.clear();
        m_deviceAddress.clear();
        emit deviceChanged();
        emit connectionChanged();
    }

    // No-op: the preview has no periodic data poll to pause. Present so the
    // CalibrationScreen preview can call it safely.
    Q_INVOKABLE void setDataPollingEnabled(bool /*enabled*/) {}

    Q_INVOKABLE void sendData(const QString &data) {
        // Simulate the firmware's acknowledge flow for the rename command
        // ("R <name>\r"): it replies with &&A (received) then &&F (final ack
        // after the EEPROM write). Used by the WizardRenameScreen preview.
        // Same pattern for melodies ("K <id>\r"): final ack after playback.
        const bool rename = data.startsWith(QStringLiteral("R "));
        const bool sing = data.startsWith(QStringLiteral("K "));
        if (rename || sing) {
            QTimer::singleShot(400, this, [this]() {
                emit dataReceived(QStringLiteral("&&A%%"));
            });
            QTimer::singleShot(900, this, [this]() {
                emit dataReceived(QStringLiteral("&&F%%"));
                emit finalAckReceived();
            });
        }
    }

    Q_INVOKABLE void unpairDevice(const QString &) {
        emit unpairFinished(true, QString());
    }

signals:
    void deviceDiscovered(const QString &name, const QString &address);
    void scanFinished();
    void connectionChanged();
    void scanningChanged();
    void deviceChanged();
    void dataReceived(const QString &data);
    void finalAckReceived();
    void errorOccurred(const QString &message);
    void unpairFinished(bool success, const QString &message);

private:
    bool m_connected = false;
    bool m_startupConnect = false;
    bool m_scanning = false;
    QString m_deviceName;
    QString m_deviceAddress;
};

struct PreviewOptions
{
    QString screenPath;
    QString locale = QStringLiteral("en_US");
    QString deviceName = QStringLiteral("Zowi Demo");
    QString deviceAddress = QStringLiteral("B4:9D:0B:32:41:0E");
    QString projectId;
    bool connected = false;
    int step = -1;   // -1 = not specified (screen uses its internal default)
};

static PreviewOptions parseOptions(const QStringList &arguments)
{
    PreviewOptions options;

    for (int i = 1; i < arguments.size(); ++i) {
        const QString arg = arguments.at(i);
        if (arg == QStringLiteral("--connected")) {
            options.connected = true;
        } else if (arg.startsWith(QStringLiteral("--locale="))) {
            options.locale = arg.section(QLatin1Char('='), 1);
        } else if (arg == QStringLiteral("--locale") && i + 1 < arguments.size()) {
            options.locale = arguments.at(++i);
        } else if (arg.startsWith(QStringLiteral("--device-name="))) {
            options.deviceName = arg.section(QLatin1Char('='), 1);
        } else if (arg == QStringLiteral("--device-name") && i + 1 < arguments.size()) {
            options.deviceName = arguments.at(++i);
        } else if (arg.startsWith(QStringLiteral("--device-address="))) {
            options.deviceAddress = arg.section(QLatin1Char('='), 1);
        } else if (arg == QStringLiteral("--device-address") && i + 1 < arguments.size()) {
            options.deviceAddress = arguments.at(++i);
        } else if (arg.startsWith(QStringLiteral("--step="))) {
            options.step = arg.section(QLatin1Char('='), 1).toInt();
        } else if (arg == QStringLiteral("--step") && i + 1 < arguments.size()) {
            options.step = arguments.at(++i).toInt();
        } else if (arg.startsWith(QStringLiteral("--project-id="))) {
            options.projectId = arg.section(QLatin1Char('='), 1);
        } else if (arg == QStringLiteral("--project-id") && i + 1 < arguments.size()) {
            options.projectId = arguments.at(++i);
        } else if (!arg.startsWith(QStringLiteral("--")) && options.screenPath.isEmpty()) {
            options.screenPath = arg;
        }
    }

    return options;
}

static void loadScreen(QQuickView &view, const PreviewOptions &options)
{
    view.setTitle(QStringLiteral("Zowi Screen Preview - %1").arg(QFileInfo(options.screenPath).baseName()));
    if (options.projectId.isEmpty()) {
        view.setSource(QUrl::fromLocalFile(options.screenPath));
    } else {
        // Pass projectId as an initial property so generic screens like
        // ProjectScreen.qml resolve their per-project data at load time.
        view.setInitialProperties({{QStringLiteral("projectId"), options.projectId}});
        view.setSource(QUrl::fromLocalFile(options.screenPath));
    }
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("zowi_screen_preview"));
    // Same bundled app-wide font as the real app (see main.cpp).
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/NotoSans-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/NotoSans-Bold.ttf"));
    app.setFont(QFont(QStringLiteral("Noto Sans")));

    const PreviewOptions options = parseOptions(QCoreApplication::arguments());
    if (options.screenPath.isEmpty()) {
        qCritical("Usage: zowi_screen_preview <screen.qml> [--locale xx_YY] [--connected] [--device-name NAME] [--device-address MAC] [--step N] [--project-id ID]");
        return 1;
    }

    const QString screenName = QFileInfo(options.screenPath).fileName();
    const bool scanPreview = screenName == QLatin1String("ScanConceptPreviewScreen.qml")
                          || screenName == QLatin1String("ScanScreen.qml");
    QTemporaryDir previewConfig;
    if (scanPreview) {
        if (!previewConfig.isValid()) {
            qCritical("Could not create an isolated preview configuration directory");
            return 1;
        }
        const QByteArray path = previewConfig.path().toUtf8();
        qputenv("XDG_CONFIG_HOME", path);
        qputenv("APPDATA", path);
        qputenv("HOME", path);
    }

    TranslatorController translator;
    translator.load(options.locale);

    ConfigController config;
    ThemeController theme(config);
    ThemeSwitcher themes(&theme);
    // PREVIEW_THEME=<id> renders with a colour theme (to review the themes headless).
    if (const QString id = qEnvironmentVariable("PREVIEW_THEME"); !id.isEmpty()) theme.applyTheme(id);
    PreviewSession session;
    PreviewBluetooth robot;
    CalibrationSessionController calibration;
    CommandsController commands;
    SessionController sessionStore;
    ProjectsController projects(&translator, &sessionStore);
    MouthsGameController mouths;
    TimelineController timeline;
    RankingController ranking(zowi::ConfigStore::parseBool(config.get("ranking_enabled").toStdString(), true));
    AchievementsController achievements(AchievementsController::settingsFrom(config));
    OnlineRankingClient onlineRanking(
        &ranking,
        !scanPreview && zowi::ConfigStore::parseBool(config.get("ranking_online_allowed").toStdString(), true),
        config.get("ranking_online_read_url"), config.get("ranking_online_submit_url"));
    onlineRanking.setSession(&sessionStore);

    // Forward the game's cosmetic commands (mouth/gesture) to the preview
    // robot mock, gated by its connection state.
    QObject::connect(&mouths, &MouthsGameController::sendCommand, &robot,
                     [&robot](const QString &data) {
        if (robot.isConnected())
            robot.sendData(data);
    });

    if (options.connected) {
        session.saveActiveZowiDeviceAddress(options.deviceAddress);
        session.saveActiveZowiName(options.deviceName);
        robot.setInitialConnection(options.deviceName, options.deviceAddress);
    }

    // Let the calibration screen open on a specific step (0..3) from --step.
    // Handled inside the QML via the UI's PreviewStep hook (see Context
    // property set below), which the screen reads in Component.onCompleted.
    if (options.step >= 0)
        calibration.jumpToStep(options.step);

    QQuickView view;
    view.rootContext()->setContextProperty(QStringLiteral("Translator"), &translator);
    view.rootContext()->setContextProperty(QStringLiteral("Config"), &config);
    view.rootContext()->setContextProperty(QStringLiteral("Theme"), &theme);
    view.rootContext()->setContextProperty(QStringLiteral("Themes"), &themes);
    view.rootContext()->setContextProperty(QStringLiteral("Session"), &session);
    view.rootContext()->setContextProperty(QStringLiteral("Robot"), &robot);
    view.rootContext()->setContextProperty(QStringLiteral("Calibration"), &calibration);
    view.rootContext()->setContextProperty(QStringLiteral("Commands"), &commands);
    view.rootContext()->setContextProperty(QStringLiteral("Mouths"), &mouths);
    view.rootContext()->setContextProperty(QStringLiteral("Projects"), &projects);
    view.rootContext()->setContextProperty(QStringLiteral("Timeline"), &timeline);
    view.rootContext()->setContextProperty(QStringLiteral("Ranking"), &ranking);
    view.rootContext()->setContextProperty(QStringLiteral("Achievements"), &achievements);
    view.rootContext()->setContextProperty(QStringLiteral("OnlineRanking"), &onlineRanking);
    view.rootContext()->setContextProperty(QStringLiteral("AppVersion"), QString(ZOWI_VERSION));
    view.rootContext()->setContextProperty(QStringLiteral("AppTitleVersion"), QString(ZOWI_TITLE_VERSION));
    view.rootContext()->setContextProperty(QStringLiteral("UpdatePlatform"), updatePlatform());
    // Optional: let a screen open on an internal step (e.g. calibration steps
    // 0..3). Screens read it as `PreviewStep` and fall back to their own default.
    if (options.step >= 0)
        view.rootContext()->setContextProperty(QStringLiteral("PreviewStep"), options.step);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setWidth(1024);
    view.setHeight(600);
    view.setColor(QColor(QStringLiteral("#f4f9f4")));

    // PREVIEW_NO_RELOAD=1: keep the screen alive on a language change, to check
    // that it translates itself in place (as it must in the real app).
    if (qEnvironmentVariableIsEmpty("PREVIEW_NO_RELOAD")) {
        QObject::connect(&translator, &TranslatorController::languageChanged, [&view, options]() {
            loadScreen(view, options);
        });
    }

    loadScreen(view, options);
    if (view.status() != QQuickView::Ready)
        return 1;

    // Optional headless screen capture: when PREVIEW_GRAB_DIR is set, grab the
    // window to "<dir>/<ScreenName>_step<N>.png" (or _step-1 when none) and exit.
    // Useful for iterating on layout without a display.
    const QByteArray grabDirEnv = qgetenv("PREVIEW_GRAB_DIR");
    if (!grabDirEnv.isEmpty()) {
        const QString grabDir = QString::fromUtf8(grabDirEnv);
        QTimer::singleShot(300, &view, [&view, grabDir, options]() {
            QImage img = view.grabWindow();
            const QString name = QFileInfo(options.screenPath).baseName();
            const QString path = QDir(grabDir).filePath(
                QStringLiteral("%1_step%2.png").arg(name).arg(options.step));
            if (img.save(path))
                qInfo().noquote() << "[preview] saved" << path;
            else
                qWarning().noquote() << "[preview] failed to write" << path;
            QCoreApplication::quit();
        });
        view.show();
        return app.exec();
    }

    view.show();
    return app.exec();
}

#include "preview_main.moc"

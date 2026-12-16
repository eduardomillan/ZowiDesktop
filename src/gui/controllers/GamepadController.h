#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <zowi/gamepad_map.h>

// Reads a real game controller (USB or Bluetooth) with SDL2 and turns it into the
// same tokens as the keyboard (zowi::gamepadTokenForButton, core). It knows nothing
// about the robot: main.qml sends each token to the Gamepad screen or, with the
// Settings option, to the "from any screen" driver, so every rule of the buttons
// (no robot, locked movements) stays in one place.
//
// One controller at a time: the first one plugged in is used; when it goes, the next
// one still plugged in takes its place. Built without SDL2 (ZOWI_HAVE_SDL2 unset) or
// with `gamepad_enabled` false, it is a stub: `supported` is false and nothing fires.
class GamepadController : public QObject
{
    Q_OBJECT
    // SDL2 is built in, `gamepad_enabled` is on and SDL started.
    Q_PROPERTY(bool supported READ supported CONSTANT)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(QString name READ name NOTIFY connectedChanged)

public:
    explicit GamepadController(bool enabled, QObject *parent = nullptr);
    ~GamepadController() override;

    bool supported() const { return m_supported; }
    bool connected() const { return m_controller != nullptr; }
    QString name() const { return m_name; }

    // Releases whatever is held (the app lost focus, a dialog opened...): emits
    // `released` for it, so the robot stops.
    Q_INVOKABLE void releaseAll();

signals:
    void connectedChanged();
    // A controller was plugged in / the one in use went away (hot-plug notices).
    void plugged(const QString &name);
    void unplugged();
    // A button with a meaning (see gamepad_map.h) went down / up. The stick and the
    // triggers arrive here too, as the tokens of the buttons they stand for.
    void pressed(const QString &token);
    void released(const QString &token);

private:
    void poll();
    void openFirstAvailable();
    bool open(int deviceIndex);
    void close();
    void press(const std::string &token);
    void release(const std::string &token);

    bool m_supported = false;
    QTimer m_pollTimer;
    void *m_controller = nullptr;   // SDL_GameController*
    int m_instanceId = -1;          // SDL_JoystickID of m_controller
    QString m_name;
    zowi::StickDirection m_stick;
    bool m_leftTrigger = false;
    bool m_rightTrigger = false;
    // Tokens held now; a token held from two places (D-pad and stick) is listed
    // twice and only released when both let go.
    QStringList m_held;
};

#include "GamepadController.h"

#include <QDebug>

#ifdef ZOWI_HAVE_SDL2
#define SDL_MAIN_HANDLED   // Qt owns main(); SDL must not replace it (Windows)
#include <SDL.h>
#endif

namespace {

#ifdef ZOWI_HAVE_SDL2
SDL_GameController *asPad(void *p) { return static_cast<SDL_GameController *>(p); }

// SDL's button -> the core's layout-neutral button. False for buttons not in the map.
bool padButtonFor(Uint8 button, zowi::PadButton &out)
{
    using zowi::PadButton;
    switch (button) {
    case SDL_CONTROLLER_BUTTON_A:             out = PadButton::A; return true;
    case SDL_CONTROLLER_BUTTON_B:             out = PadButton::B; return true;
    case SDL_CONTROLLER_BUTTON_X:             out = PadButton::X; return true;
    case SDL_CONTROLLER_BUTTON_Y:             out = PadButton::Y; return true;
    case SDL_CONTROLLER_BUTTON_BACK:          out = PadButton::Back; return true;
    case SDL_CONTROLLER_BUTTON_GUIDE:         out = PadButton::Guide; return true;
    case SDL_CONTROLLER_BUTTON_START:         out = PadButton::Start; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:     out = PadButton::LeftStick; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:    out = PadButton::RightStick; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  out = PadButton::LeftShoulder; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: out = PadButton::RightShoulder; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:       out = PadButton::DpadUp; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:     out = PadButton::DpadDown; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:     out = PadButton::DpadLeft; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:    out = PadButton::DpadRight; return true;
    default: return false;
    }
}

float axisValue(SDL_GameController *pad, SDL_GameControllerAxis axis)
{
    return static_cast<float>(SDL_GameControllerGetAxis(pad, axis)) / 32767.0f;
}
#endif

} // namespace

GamepadController::GamepadController(bool enabled, QObject *parent)
    : QObject(parent)
{
#ifdef ZOWI_HAVE_SDL2
    if (!enabled) {
        qInfo("Gamepad: off (gamepad_enabled is false)");
        return;
    }
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");               // Qt handles signals
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // there is no SDL window
    if (SDL_Init(SDL_INIT_GAMECONTROLLER) != 0) {
        qWarning("Gamepad: SDL could not start the game controller support: %s", SDL_GetError());
        return;
    }
    m_supported = true;
    openFirstAvailable();   // one already plugged in at start-up: no notice
    m_pollTimer.setInterval(16);
    connect(&m_pollTimer, &QTimer::timeout, this, &GamepadController::poll);
    m_pollTimer.start();
#else
    Q_UNUSED(enabled);
    qInfo("Gamepad: built without SDL2, no game controller support");
#endif
}

GamepadController::~GamepadController()
{
#ifdef ZOWI_HAVE_SDL2
    m_pollTimer.stop();
    if (m_controller) SDL_GameControllerClose(asPad(m_controller));
    m_controller = nullptr;
    if (m_supported) SDL_Quit();
#endif
}

void GamepadController::openFirstAvailable()
{
#ifdef ZOWI_HAVE_SDL2
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i) && open(i)) return;
    }
#endif
}

bool GamepadController::open(int deviceIndex)
{
#ifdef ZOWI_HAVE_SDL2
    SDL_GameController *pad = SDL_GameControllerOpen(deviceIndex);
    if (!pad) {
        qWarning("Gamepad: cannot open controller %d: %s", deviceIndex, SDL_GetError());
        return false;
    }
    m_controller = pad;
    m_instanceId = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
    const char *n = SDL_GameControllerName(pad);
    m_name = n ? QString::fromUtf8(n) : QString();
    qInfo("Gamepad: using \"%s\"", qPrintable(m_name));
    emit connectedChanged();
    return true;
#else
    Q_UNUSED(deviceIndex);
    return false;
#endif
}

void GamepadController::close()
{
#ifdef ZOWI_HAVE_SDL2
    if (!m_controller) return;
    releaseAll();
    SDL_GameControllerClose(asPad(m_controller));
    m_controller = nullptr;
    m_instanceId = -1;
    qInfo("Gamepad: \"%s\" went away", qPrintable(m_name));
    m_name.clear();
    emit connectedChanged();
#endif
}

void GamepadController::releaseAll()
{
    const QStringList held = m_held;
    m_held.clear();
    QStringList done;
    for (const QString &token : held) {
        if (done.contains(token)) continue;
        done << token;
        emit released(token);
    }
    m_stick.reset();
    m_leftTrigger = false;
    m_rightTrigger = false;
}

void GamepadController::press(const std::string &token)
{
    if (token.empty()) return;
    const QString t = QString::fromStdString(token);
    const bool first = !m_held.contains(t);
    m_held << t;
    if (first) emit pressed(t);
}

void GamepadController::release(const std::string &token)
{
    if (token.empty()) return;
    const QString t = QString::fromStdString(token);
    if (!m_held.removeOne(t)) return;   // already let go (releaseAll)
    if (!m_held.contains(t)) emit released(t);
}

void GamepadController::poll()
{
#ifdef ZOWI_HAVE_SDL2
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:          // `which` is a device index here
            if (!m_controller && open(e.cdevice.which)) emit plugged(m_name);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:        // `which` is an instance id here
            if (m_controller && e.cdevice.which == m_instanceId) {
                close();
                emit unplugged();
                openFirstAvailable();            // another one still plugged in?
                if (m_controller) emit plugged(m_name);
            }
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            if (e.cbutton.which != m_instanceId) break;
            zowi::PadButton button = zowi::PadButton::A;
            if (!padButtonFor(e.cbutton.button, button)) break;
            const std::string token = zowi::gamepadTokenForButton(button);
            if (e.type == SDL_CONTROLLERBUTTONDOWN) press(token); else release(token);
            break;
        }
        case SDL_CONTROLLERAXISMOTION: {
            if (e.caxis.which != m_instanceId || !m_controller) break;
            SDL_GameController *pad = asPad(m_controller);
            const auto axis = static_cast<SDL_GameControllerAxis>(e.caxis.axis);
            if (axis == SDL_CONTROLLER_AXIS_LEFTX || axis == SDL_CONTROLLER_AXIS_LEFTY) {
                const std::string before = m_stick.current();
                const std::string now = m_stick.update(axisValue(pad, SDL_CONTROLLER_AXIS_LEFTX),
                                                       axisValue(pad, SDL_CONTROLLER_AXIS_LEFTY));
                if (now != before) { release(before); press(now); }
            } else if (axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
                const bool left = axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT;
                bool &state = left ? m_leftTrigger : m_rightTrigger;
                const bool now = zowi::triggerPressed(axisValue(pad, axis), state);
                if (now == state) break;
                state = now;
                const std::string token = zowi::gamepadTokenForButton(
                    left ? zowi::PadButton::LeftTrigger : zowi::PadButton::RightTrigger);
                if (now) press(token); else release(token);
            }
            break;
        }
        default:
            break;
        }
    }
#endif
}

#include "zowi/robot_link.h"

#include <cmath>

#include <zowi/protocol.h>
#include <zowi/transport_constants.h>

namespace zowi {

RobotLink::RobotLink(Scheduler &scheduler, float lowBatteryThreshold)
    : m_scheduler(scheduler), m_lowBattery(lowBatteryThreshold),
      m_pollMs(kIdentityPollMs)
{
}

bool RobotLink::setName(const std::string &name)
{
    if (m_name == name) return false;
    m_name = name;
    return true;
}

void RobotLink::onConnected(std::optional<std::string> verifyName)
{
    m_connected = true;
    if (verifyName) {
        m_verifyPending = true;
        m_verifyName = *verifyName;
    }
    requestData();
    startPolling();
}

void RobotLink::onDisconnected()
{
    m_connected = false;
    stopPolling();
    cancelVerify();
    m_name.clear();
    m_battery = -1.0f;
    m_lowBattery.rearm();
    m_appId.clear();
}

void RobotLink::clearNameAndBattery()
{
    m_name.clear();
    m_battery = -1.0f;
    m_lowBattery.rearm();
}

void RobotLink::clearNameAndAppId()
{
    m_name.clear();
    m_appId.clear();
}

void RobotLink::onData(const std::string &data)
{
    m_parser.feed(data);
    processIncoming();
}

void RobotLink::processIncoming()
{
    // The robot frames responses as &&<cmd>[ <value>]%% (e.g. &&B 85.0) and
    // can also send legacy line-based messages (e.g. "B 85.0"). Frame
    // reassembly lives in MessageParser and the identity value rules in
    // RobotState; this maps the parsed updates to the link state and callbacks.
    bool batteryUpdated = false;

    for (const auto &msg : m_parser.drain()) {
        const auto upd = m_robotState.apply(msg);
        if (upd.battery) {
            if (m_robotState.battery != m_battery) {
                m_battery = m_robotState.battery;
                batteryUpdated = true;
                if (m_lowBattery.update(m_battery) && m_cb.lowBatteryDetected)
                    m_cb.lowBatteryDetected(static_cast<int>(std::lround(m_battery)));
            }
        }
        if (upd.name) {
            if (m_robotState.name != m_name) {
                m_name = m_robotState.name;
                if (m_cb.nameChanged) m_cb.nameChanged();
            }
            if (m_verifyPending) {
                m_verifyPending = false;
                const bool match = (m_name == m_verifyName) || isUnwrittenRobotName(m_name) || isUnwrittenRobotName(m_verifyName);
                m_verifyName.clear();
                if (m_cb.identityChecked) m_cb.identityChecked(match);
                break;   // stop processing further messages, as before
            }
        }
        if (upd.appId) {
            if (m_robotState.appId != m_appId) {
                m_appId = m_robotState.appId;
                if (m_cb.appIdChanged) m_cb.appIdChanged();
            }
        }
        if (msg.cmd == toChar(Command::Ack) && !msg.legacy && m_cb.softwareAck)
            m_cb.softwareAck();
        if (msg.cmd == toChar(Command::FinalAck) && !msg.legacy && m_cb.finalAck)
            m_cb.finalAck();
    }

    if (batteryUpdated && m_cb.batteryChanged) m_cb.batteryChanged();
}

void RobotLink::requestData()
{
    if (!m_connected || !m_backend) return;
    if (m_paused && m_paused()) return;
    sendIdentityQueries(*m_backend);
}

void RobotLink::setPollingEnabled(bool enabled)
{
    if (enabled) {
        if (m_connected && !(m_paused && m_paused())) startPolling();
    } else {
        stopPolling();
    }
}

void RobotLink::startPolling()
{
    stopPolling();
    m_pollTimer = m_scheduler.schedule(m_pollMs, [this]() { pollTick(); });
}

void RobotLink::stopPolling()
{
    if (m_pollTimer != Scheduler::kNoTimer) {
        m_scheduler.cancel(m_pollTimer);
        m_pollTimer = Scheduler::kNoTimer;
    }
}

void RobotLink::pollTick()
{
    m_pollTimer = Scheduler::kNoTimer;   // this one-shot has fired
    requestData();
    if (m_connected) startPolling();     // repeating
}

} // namespace zowi

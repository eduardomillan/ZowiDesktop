#include "TimelineController.h"
#include "SessionController.h"
#include "RobotController.h"
#include "zowi/timeline_command.h"
#include "zowi/timeline_score.h"
#include "zowi/timeline_player.h"

#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

TimelineController::TimelineController(QObject* parent)
    : QObject(parent)
    , m_player(std::make_unique<zowi::TimelinePlayer>())
{
    m_moveStartTimeout.setSingleShot(true);
    m_moveStartTimeout.setInterval(m_player->startTimeoutMs());
    connect(&m_moveStartTimeout, &QTimer::timeout, this, [this]() {
        qWarning() << "[Timeline] Movement &&A not received within"
                   << m_player->startTimeoutMs() << "ms; stopping playback.";
        stop();
    });

    m_motionlessDisplay.setSingleShot(true);
    connect(&m_motionlessDisplay, &QTimer::timeout, this, &TimelineController::onMotionlessDisplayTimeout);
}

TimelineController::~TimelineController() = default;

void TimelineController::setSessionController(SessionController* session) {
    m_session = session;
}

void TimelineController::setRobotController(RobotController* robot) {
    m_robot = robot;
    if (m_robot) {
        connect(m_robot, &RobotController::softwareAckReceived, this, &TimelineController::onRobotSoftwareAck);
        connect(m_robot, &RobotController::finalAckReceived, this, &TimelineController::onRobotFinalAck);
        connect(m_robot, &RobotController::connectionChanged, this, [this]() {
            // Link lost during playback: the acks that drive the sequence can never arrive
            // (only movements have a timeout), so end it here instead of staying "playing".
            if (m_robot->isConnected() || !isPlaying()) return;
            qWarning() << "[Timeline] Robot disconnected during playback; stopping.";
            m_moveStartTimeout.stop();
            m_motionlessDisplay.stop();
            m_player->cancel();
            updateFromPlayer();
            emit playbackInterrupted();
        });
    }
}

bool TimelineController::isPlaying() const {
    return m_player && m_player->isPlaying();
}

int TimelineController::currentIndex() const {
    return m_player ? m_player->currentIndex() : -1;
}

int TimelineController::currentChipIndex() const {
    return m_player ? m_player->currentChipIndex() : -1;
}

bool TimelineController::commandSupportsDirection(const QString& name) const {
    return zowi::timelineMovementSupportsDirection(name.toStdString());
}

bool TimelineController::commandUsesFrontBackDirection(const QString& name) const {
    return zowi::timelineMovementUsesFrontBack(name.toStdString());
}

void TimelineController::saveSequence(const QVariantList &items) {
    if (!m_session) return;

    std::vector<zowi::TimelineCommand> timeline;
    for (const auto& item : items) {
        timeline.push_back(commandFromMap(item.toMap()));
    }

    std::string json = zowi::serializeTimeline(timeline);
    m_session->saveString("timeline_sequence", QString::fromStdString(json));
    qDebug() << "[Timeline] Saved" << items.size() << "commands to timeline_sequence";
}

zowi::TimelineCommand TimelineController::commandFromMap(const QVariantMap& map) {
    // The name <-> enum tables live in core (timeline_command.h).
    return zowi::TimelineCommand(
        zowi::stringToType(map.value("type", "movement").toString().toStdString()),
        map.value("name", "").toString().toStdString(),
        map.value("reps", 1).toInt(),
        zowi::stringToDuration(map.value("duration", "Medium").toString().toStdString()),
        zowi::stringToDirection(map.value("direction", "Front").toString().toStdString())
    );
}

QVariantList TimelineController::loadSequence() const {
    QVariantList result;
    if (!m_session) return result;

    QString jsonStr = m_session->getString("timeline_sequence", "[]");
    std::vector<zowi::TimelineCommand> timeline = zowi::parseTimeline(jsonStr.toStdString());

    for (const auto& cmd : timeline) {
        QVariantMap map;
        map["type"] = QString::fromStdString(zowi::typeToString(cmd.type));
        map["name"] = QString::fromStdString(cmd.name);
        map["reps"] = cmd.repetitions;
        map["duration"] = QString::fromStdString(zowi::durationToString(cmd.duration));
        map["direction"] = QString::fromStdString(zowi::directionToString(cmd.direction));

        // supportsDuration / supportsDirection (mirrors GameTimelineScreen logic)
        const bool isMovement = cmd.type == zowi::TimelineItemType::Movement;
        map["supportsDuration"] = isMovement || cmd.type == zowi::TimelineItemType::Mouth;
        map["supportsDirection"] = isMovement && zowi::timelineMovementSupportsDirection(cmd.name);

        result.append(map);
    }

    qDebug() << "[Timeline] Loaded" << result.size() << "commands from timeline_sequence";
    return result;
}

void TimelineController::play(const QVariantList &items) {
    if (!m_robot || !m_robot->isConnected()) {
        qWarning() << "[Timeline] Cannot play: robot not connected";
        return;
    }

    // Resolve the chips to wire commands and expand the repetitions (each one a
    // separate command, like Android does): all in core.
    std::vector<zowi::TimelineCommand> chips;
    for (const auto& item : items)
        chips.push_back(commandFromMap(item.toMap()));
    zowi::TimelineBuild build = zowi::buildTimelineSteps(chips);

    for (int chip : build.skipped) {
        qWarning() << "[Timeline] Skipping unknown command:"
                   << QString::fromStdString(zowi::typeToString(chips[chip].type))
                   << QString::fromStdString(chips[chip].name);
    }
    if (build.steps.empty()) {
        qWarning() << "[Timeline] Cannot play: no valid commands";
        return;
    }

    // Reset and start player
    m_playedCommands = std::move(build.played);
    m_player->start(build.steps);
    updateFromPlayer();
    sendNextCommand();
}

void TimelineController::stop() {
    if (!m_player) return;
    m_moveStartTimeout.stop();
    m_motionlessDisplay.stop();
    m_player->cancel();
    if (m_robot) {
        m_robot->sendData(QString::fromStdString(zowi::commandStop()));
    }
    updateFromPlayer();
}

void TimelineController::onRobotSoftwareAck() {
    if (!m_player || !m_player->isPlaying()) return;
    qDebug() << "[Timeline] &&A received; index=" << m_player->currentIndex()
              << "isMovement=" << m_player->currentStepIsMovement();
    m_moveStartTimeout.stop();
    m_player->onSoftwareAck();
    sendNextCommand();
}

void TimelineController::onRobotFinalAck() {
    if (!m_player || !m_player->isPlaying()) return;

    qDebug() << "[Timeline] &&F received; index=" << m_player->currentIndex()
              << "isMovement=" << m_player->currentStepIsMovement();
    // The player decides what comes next (core).
    const zowi::TimelineNext next = m_player->onFinalAck();
    updateFromPlayer();

    switch (next) {
    case zowi::TimelineNext::SendNext:
        // A movement completed and advanced: send whatever comes next.
        sendNextCommand();
        break;
    case zowi::TimelineNext::StartDisplayTimer:
        // Non-movement confirmed by the firmware: show it for its duration,
        // then advance.
        m_motionlessDisplay.setInterval(m_player->currentSpeed());
        m_motionlessDisplay.start();
        break;
    case zowi::TimelineNext::Finished:
        // The last step was a movement: complete the sequence (final Stop, score).
        sendNextCommand();
        break;
    case zowi::TimelineNext::Nothing:
        break;
    }
}

void TimelineController::onMotionlessDisplayTimeout() {
    if (m_player && m_player->isPlaying()) {
        // Non-movement display time is over; advance to next step and send its command
        m_player->advanceNonmovement();
        sendNextCommand();
        // updateFromPlayer() is called inside sendNextCommand() when the next item is sent
    }
}

void TimelineController::sendNextCommand() {
    if (!m_player || !m_robot) return;

    std::string cmd = m_player->nextRobotCommand();
    if (!cmd.empty()) {
        QString qcmd = QString::fromStdString(cmd);
        m_robot->sendData(qcmd);
        qDebug() << "[Timeline] Sending:" << qcmd.trimmed();

        // Update UI to reflect the currently executing item
        updateFromPlayer();

        // Arm guard timeout only for movements (waiting for hardware &&A)
        if (m_player->currentStepIsMovement()) {
            m_moveStartTimeout.start();
        }
        // For non-movements: display timer will be started when &&F ack arrives from firmware
    } else if (m_player->finished()) {
        // Sequence complete: send final stop command
        m_robot->sendData(QString::fromStdString(zowi::commandStop()));
        qDebug() << "[Timeline] Sequence complete, sending final stop";
        m_player->reset();
        updateFromPlayer();

        const int score = zowi::timelineScore(m_playedCommands);
        const bool eligible = zowi::timelineQualifiesForRanking(m_playedCommands);
        qInfo() << "[Timeline] Sequence completed; score" << score << "eligible" << eligible;
        emit sequenceCompleted(score, eligible, static_cast<int>(m_playedCommands.size()),
                               zowi::timelineDistinctMovements(m_playedCommands),
                               zowi::timelineItemKinds(m_playedCommands));
    }
}

void TimelineController::updateFromPlayer() {
    emit isPlayingChanged();
    emit currentIndexChanged();
    emit currentChipIndexChanged();
}

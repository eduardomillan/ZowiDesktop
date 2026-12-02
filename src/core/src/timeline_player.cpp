#include "zowi/timeline_player.h"
#include "zowi/protocol.h"

namespace zowi {

void TimelinePlayer::start(const std::vector<TimelineStep>& steps) {
    m_steps = steps;
    m_currentStepIndex = 0;
    m_phase = StepPhase::Idle;
    m_softwareAckSeen = false;
    m_state = TimelinePlayerState::Playing;
}

void TimelinePlayer::cancel() {
    m_state = TimelinePlayerState::Idle;
    m_phase = StepPhase::Idle;
}

void TimelinePlayer::reset() {
    cancel();
    m_steps.clear();
    m_currentStepIndex = 0;
}

std::string TimelinePlayer::nextRobotCommand() {
    if (m_state != TimelinePlayerState::Playing || m_currentStepIndex >= static_cast<int>(m_steps.size())) {
        return {};
    }

    const TimelineStep& step = m_steps[m_currentStepIndex];

    if (step.isMovement) {
        // Movement: send M, wait for &&A + &&F
        if (m_phase == StepPhase::Idle) {
            m_phase = StepPhase::MoveQueued;
            m_currentSpeed = step.speed;
            m_softwareAckSeen = false;
            return step.wireCommand;  // Send the M command
        }
    } else {
        // Non-movement (animation/mouth): send H/L, wait for &&F, then display timer
        if (m_phase == StepPhase::Idle) {
            m_phase = StepPhase::MotionlessRunning;
            m_currentSpeed = step.speed;  // Use speed as display duration
            return step.wireCommand;
        }
    }

    return {};
}

void TimelinePlayer::onSoftwareAck() {
    if (m_state != TimelinePlayerState::Playing) return;
    if (m_currentStepIndex >= static_cast<int>(m_steps.size())) return;

    const TimelineStep& step = m_steps[m_currentStepIndex];

    if (step.isMovement && m_phase == StepPhase::MoveQueued) {
        // M command accepted
        m_phase = StepPhase::MoveRunning;
        m_softwareAckSeen = true;
    }
}

TimelineBuild buildTimelineSteps(const std::vector<TimelineCommand>& chips) {
    TimelineBuild out;
    int chipIndex = 0;
    for (const auto& chip : chips) {
        const std::string wire = timelineWireCommand(chip);
        if (wire.empty()) {
            out.skipped.push_back(chipIndex);
            ++chipIndex;
            continue;
        }
        const bool isMovement = chip.type == TimelineItemType::Movement;
        const MovementSpeed speed = static_cast<MovementSpeed>(timelineDurationMs(chip.duration));
        out.played.push_back(chip);
        // Each repetition is a separate command, like the Android app does.
        for (int rep = 0; rep < chip.repetitions; ++rep)
            out.steps.push_back({wire, isMovement, speed, chipIndex});
        ++chipIndex;
    }
    return out;
}

TimelineNext TimelinePlayer::onFinalAck() {
    if (m_state != TimelinePlayerState::Playing) return TimelineNext::Nothing;
    if (m_currentStepIndex >= static_cast<int>(m_steps.size())) return TimelineNext::Nothing;
    const bool wasMovement = m_steps[m_currentStepIndex].isMovement;

    const TimelineStep& step = m_steps[m_currentStepIndex];

    if (step.isMovement && m_phase == StepPhase::MoveRunning) {
        // Movement complete; advance to next step
        advanceToNextStep();
    } else if (!step.isMovement && m_phase == StepPhase::MotionlessRunning) {
        // Non-movement: firmware ack received; wait for display timer
        m_phase = StepPhase::MotionlessAwaitingDisplay;
    }

    // After a finished movement the host sends whatever comes next; after a
    // confirmed animation/mouth it shows it for a while first. When that movement
    // was the last step, the host must send the final Stop and complete the sequence.
    if (finished()) return TimelineNext::Finished;
    if (!isPlaying()) return TimelineNext::Nothing;
    return wasMovement ? TimelineNext::SendNext : TimelineNext::StartDisplayTimer;
}

void TimelinePlayer::advanceToNextStep() {
    m_currentStepIndex++;
    m_phase = StepPhase::Idle;
    m_softwareAckSeen = false;

    if (m_currentStepIndex >= static_cast<int>(m_steps.size())) {
        m_state = TimelinePlayerState::Finished;
    }
}

void TimelinePlayer::advanceNonmovement() {
    // Display timer expired; move to next step
    advanceToNextStep();
}

} // namespace zowi

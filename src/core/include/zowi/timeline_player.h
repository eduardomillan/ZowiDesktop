#pragma once

#include <vector>
#include <string>

#include <zowi/robot_commands.h>
#include <zowi/timeline_command.h>

namespace zowi {

struct TimelineStep {
    std::string wireCommand;      // The wire string to send (M.../H.../L.../S...)
    bool isMovement;              // True if this is a movement
    MovementSpeed speed;          // Speed/duration in ms
    int chipIndex = 0;            // Index into the original (unexpanded) GUI chip list; stable across all repetitions of one chip
};

enum class TimelinePlayerState {
    Idle,
    Playing,
    Finished
};

// What the host does after a final ack (&&F) was fed to the player.
enum class TimelineNext {
    Nothing,            // the ack was ignored (not playing)
    SendNext,           // a movement finished: send whatever comes next
    StartDisplayTimer,  // an animation/mouth was confirmed: show it for currentSpeed() ms, then advanceNonmovement()
    Finished            // a movement finished the sequence: send the final Stop and complete it
};

// The chips of a sequence expanded into the steps the player runs: one step per
// repetition, each tagged with its chip index. Chips whose name is unknown for
// their type are skipped (their index is still counted, so it stays aligned with
// the GUI list) and reported in `skipped`.
struct TimelineBuild {
    std::vector<TimelineStep> steps;
    std::vector<TimelineCommand> played;   // one per chip that resolved, for the ranking score
    std::vector<int> skipped;              // chip indexes that could not be resolved
};
TimelineBuild buildTimelineSteps(const std::vector<TimelineCommand>& chips);

class TimelinePlayer {
public:
    TimelinePlayer() = default;
    ~TimelinePlayer() = default;

    void start(const std::vector<TimelineStep>& steps);
    void cancel();
    void reset();

    // Feed one parsed robot message from RobotController
    void onSoftwareAck();
    // Returns what the host does next.
    TimelineNext onFinalAck();

    // Query next command to send
    std::string nextRobotCommand();

    TimelinePlayerState state() const { return m_state; }
    bool isPlaying() const { return m_state == TimelinePlayerState::Playing; }
    bool finished() const { return m_state == TimelinePlayerState::Finished; }
    int currentIndex() const { return m_currentStepIndex; }
    int totalSteps() const { return static_cast<int>(m_steps.size()); }
    int currentSpeed() const { return static_cast<int>(m_currentSpeed); }
    bool currentStepIsMovement() const {
        if (m_currentStepIndex >= static_cast<int>(m_steps.size())) return false;
        return m_steps[m_currentStepIndex].isMovement;
    }

    int currentChipIndex() const {
        if (m_currentStepIndex >= static_cast<int>(m_steps.size())) return -1;
        return m_steps[m_currentStepIndex].chipIndex;
    }

    // For UI-driven advancement of non-movement items after display timer
    void advanceNonmovement();

    // Timeout guidance
    int startTimeoutMs() const { return 20000; }
    int cycleTimeoutMs() const { return static_cast<int>(m_currentSpeed) + 1500; }

private:
    enum class StepPhase { Idle, MoveQueued, MoveRunning, MotionlessRunning, MotionlessAwaitingDisplay };

    void advanceToNextStep();

    TimelinePlayerState m_state = TimelinePlayerState::Idle;
    std::vector<TimelineStep> m_steps;
    int m_currentStepIndex = 0;
    StepPhase m_phase = StepPhase::Idle;
    bool m_softwareAckSeen = false;

    MovementSpeed m_currentSpeed = MovementSpeed::Medium;
};

} // namespace zowi

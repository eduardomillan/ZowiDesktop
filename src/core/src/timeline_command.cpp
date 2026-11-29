#include "zowi/timeline_command.h"
#include <nlohmann/json.hpp>

namespace zowi {

using json = nlohmann::json;

std::string typeToString(TimelineItemType type) {
    switch (type) {
        case TimelineItemType::Movement: return "movement";
        case TimelineItemType::Animation: return "animation";
        case TimelineItemType::Mouth: return "mouth";
    }
    return "movement";
}

TimelineItemType stringToType(const std::string& s) {
    if (s == "animation") return TimelineItemType::Animation;
    if (s == "mouth") return TimelineItemType::Mouth;
    return TimelineItemType::Movement;
}

std::string durationToString(TimelineDuration dur) {
    switch (dur) {
        case TimelineDuration::Slow: return "Slow";
        case TimelineDuration::Medium: return "Medium";
        case TimelineDuration::Fast: return "Fast";
    }
    return "Medium";
}

TimelineDuration stringToDuration(const std::string& s) {
    if (s == "Slow") return TimelineDuration::Slow;
    if (s == "Fast") return TimelineDuration::Fast;
    return TimelineDuration::Medium;
}

std::string directionToString(TimelineDirection dir) {
    switch (dir) {
        case TimelineDirection::Left: return "Left";
        case TimelineDirection::Right: return "Right";
        case TimelineDirection::Front: return "Front";
        case TimelineDirection::Back: return "Back";
    }
    return "Front";
}

TimelineDirection stringToDirection(const std::string& s) {
    if (s == "Left") return TimelineDirection::Left;
    if (s == "Right") return TimelineDirection::Right;
    if (s == "Back") return TimelineDirection::Back;
    return TimelineDirection::Front;
}

std::string serializeTimeline(const std::vector<TimelineCommand>& commands) {
    json arr = json::array();
    for (const auto& cmd : commands) {
        arr.push_back({
            {"type", typeToString(cmd.type)},
            {"name", cmd.name},
            {"reps", cmd.repetitions},
            {"duration", durationToString(cmd.duration)},
            {"direction", directionToString(cmd.direction)}
        });
    }
    return arr.dump();
}

std::vector<TimelineCommand> parseTimeline(const std::string& jsonStr) {
    std::vector<TimelineCommand> result;
    try {
        auto arr = json::parse(jsonStr);
        if (!arr.is_array()) return result;

        for (const auto& obj : arr) {
            TimelineCommand cmd;
            cmd.type = stringToType(obj.value("type", "movement"));
            cmd.name = obj.value("name", "");
            cmd.repetitions = obj.value("reps", 1);
            cmd.duration = stringToDuration(obj.value("duration", "Medium"));
            cmd.direction = stringToDirection(obj.value("direction", "Front"));
            result.push_back(cmd);
        }
    } catch (...) {
        // Malformed JSON: return empty timeline
    }
    return result;
}

int timelineDurationMs(TimelineDuration dur) {
    return static_cast<int>(dur);
}

bool timelineMovementUsesFrontBack(const std::string& name) {
    return name == "Crusaito" || name == "Bend Forward";
}

bool timelineMovementUsesLeftRight(const std::string& name) {
    return name == "Shake Leg" || name == "Flapping";
}

bool timelineMovementSupportsDirection(const std::string& name) {
    return timelineMovementUsesFrontBack(name) || timelineMovementUsesLeftRight(name);
}

namespace {

std::string movementCommand(const TimelineCommand& c) {
    const MovementSpeed speed = static_cast<MovementSpeed>(timelineDurationMs(c.duration));
    const std::string& n = c.name;
    const bool back = c.direction == TimelineDirection::Back;
    const bool right = c.direction == TimelineDirection::Right;

    if (n == "Walk Forward") return commandWalkForward(speed);
    if (n == "Walk Backward") return commandWalkBackward(speed);
    if (n == "Turn Left") return commandTurnLeft(speed);
    if (n == "Turn Right") return commandTurnRight(speed);
    if (n == "Moonwalker Left") return commandMoonwalkerLeft(speed);
    if (n == "Moonwalker Right") return commandMoonwalkerRight(speed);
    if (n == "Bend Forward") return back ? commandBendBackward(speed) : commandBendForward(speed);
    if (n == "Shake Leg") return right ? commandShakeLegRight(speed) : commandShakeLegLeft(speed);
    if (n == "Up/Down") return commandUpDown(speed);
    if (n == "Jitter") return commandJitter(speed);
    if (n == "Swing") return commandSwing(speed);
    if (n == "Flapping") return right ? commandFlappingRight(speed) : commandFlappingLeft(speed);
    if (n == "Crusaito") return back ? commandCrusaitoBackward(speed) : commandCrusaitoForward(speed);
    if (n == "Jump") return commandJump(speed);
    if (n == "Tiptoe Swing") return commandTiptoeSwing(speed);
    return {};
}

// Animation names -> gesture ids (the same names GestureSelectorContent.qml sends).
std::string animationCommand(const std::string& n) {
    static const struct { const char* name; GestureId id; } kGestures[] = {
        {"Happy", GestureId::Happy}, {"SuperHappy", GestureId::SuperHappy},
        {"Sad", GestureId::Sad}, {"Sleeping", GestureId::Sleeping},
        {"Fart", GestureId::Fart}, {"Confused", GestureId::Confused},
        {"Love", GestureId::Love}, {"Angry", GestureId::Angry},
        {"Fretful", GestureId::Fretful}, {"Magic", GestureId::Magic},
        {"Wave", GestureId::Wave}, {"Victory", GestureId::Victory},
        {"Fail", GestureId::Fail},
    };
    for (const auto& g : kGestures)
        if (n == g.name) return commandGesture(g.id);
    return {};
}

// Mouth names -> mouth ids (the same names MouthSelectorContent.qml sends).
std::string mouthCommand(const std::string& n) {
    static const struct { const char* name; MouthId id; } kMouths[] = {
        {"Smile", MouthId::Smile}, {"HappyOpen", MouthId::HappyOpen},
        {"HappyClosed", MouthId::HappyClosed}, {"Heart", MouthId::Heart},
        {"BigSurprise", MouthId::BigSurprise}, {"SmallSurprise", MouthId::SmallSurprise},
        {"TongueOut", MouthId::TongueOut}, {"Vamp1", MouthId::Vamp1},
        {"Vamp2", MouthId::Vamp2}, {"LineMouth", MouthId::LineMouth},
        {"Confused", MouthId::Confused}, {"DiagLeft", MouthId::Diagonal},
        {"Sad", MouthId::Sad}, {"SadOpen", MouthId::SadOpen},
        {"SadClosed", MouthId::SadClosed}, {"Ok", MouthId::Ok},
        {"X", MouthId::X}, {"Interrogation", MouthId::Interrogation},
        {"Thunder", MouthId::Thunder}, {"Culito", MouthId::Culito},
        {"Angry", MouthId::Angry},
    };
    // "DiagRight" has no MouthId: it is the reverse diagonal, sent as a raw pattern.
    if (n == "DiagRight") return commandMouth(kMouthReverseDiagonal);
    for (const auto& m : kMouths)
        if (n == m.name) return commandMouthById(m.id);
    return {};
}

} // namespace

std::string timelineWireCommand(const TimelineCommand& command) {
    switch (command.type) {
        case TimelineItemType::Movement:  return movementCommand(command);
        case TimelineItemType::Animation: return animationCommand(command.name);
        case TimelineItemType::Mouth:     return mouthCommand(command.name);
    }
    return {};
}

} // namespace zowi

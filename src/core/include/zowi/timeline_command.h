#pragma once

#include <string>
#include <vector>

#include <zowi/robot_commands.h>

namespace zowi {

enum class TimelineItemType {
    Movement,
    Animation,
    Mouth
};

enum class TimelineDuration {
    Slow = 2000,    // ms
    Medium = 1000,
    Fast = 700
};

enum class TimelineDirection {
    Left,
    Right,
    Front,
    Back
};

struct TimelineCommand {
    TimelineItemType type;
    std::string name;          // display name (e.g. "Walk Forward", "Happy")
    int repetitions = 1;       // how many times to repeat this command
    TimelineDuration duration = TimelineDuration::Medium;
    TimelineDirection direction = TimelineDirection::Front;

    TimelineCommand() = default;
    TimelineCommand(TimelineItemType t, const std::string& n, int reps = 1,
                    TimelineDuration dur = TimelineDuration::Medium,
                    TimelineDirection dir = TimelineDirection::Front)
        : type(t), name(n), repetitions(reps), duration(dur), direction(dir) {}
};

// Names used by the GUI chips and the saved JSON <-> enums. Unknown text falls
// back to Movement / Medium / Front.
std::string typeToString(TimelineItemType type);
TimelineItemType stringToType(const std::string& s);
std::string durationToString(TimelineDuration dur);
TimelineDuration stringToDuration(const std::string& s);
std::string directionToString(TimelineDirection dir);
TimelineDirection stringToDirection(const std::string& s);

// Slow 2000 / Medium 1000 / Fast 700. For a movement it is the firmware's period
// T; for an animation or a mouth it is how long the result stays on show.
int timelineDurationMs(TimelineDuration dur);

// Which movements take a direction: Crusaito and Bend Forward go front/back,
// Shake Leg and Flapping go left/right.
bool timelineMovementUsesFrontBack(const std::string& name);
bool timelineMovementUsesLeftRight(const std::string& name);
bool timelineMovementSupportsDirection(const std::string& name);

// The wire command for one chip ("M ...", "H ...", "L ..."), or "" when the name
// is not known for its type.
std::string timelineWireCommand(const TimelineCommand& command);

// Serialize timeline to JSON string (for persistence).
std::string serializeTimeline(const std::vector<TimelineCommand>& commands);

// Deserialize timeline from JSON string.
std::vector<TimelineCommand> parseTimeline(const std::string& json);

} // namespace zowi

#include "zowi/timeline_command.h"
#include <iostream>

namespace {

int test_count = 0;
int fail_count = 0;

void checkBool(const char* name, bool result) {
    test_count++;
    if (result) {
        std::cout << "ok [" << name << "]\n";
    } else {
        std::cout << "FAIL [" << name << "]\n";
        fail_count++;
    }
}

void checkInt(const char* name, int got, int expected) {
    test_count++;
    if (got == expected) {
        std::cout << "ok [" << name << "]\n";
    } else {
        std::cout << "FAIL [" << name << "] got=" << got << " expected=" << expected << "\n";
        fail_count++;
    }
}

void checkString(const char* name, const std::string& got, const std::string& expected) {
    test_count++;
    if (got == expected) {
        std::cout << "ok [" << name << "]\n";
    } else {
        std::cout << "FAIL [" << name << "] got=" << got << " expected=" << expected << "\n";
        fail_count++;
    }
}

} // namespace

int main() {
    // Test serialize/parse round-trip
    {
        std::vector<zowi::TimelineCommand> original;
        original.push_back(zowi::TimelineCommand(
            zowi::TimelineItemType::Movement, "Walk Forward", 2,
            zowi::TimelineDuration::Slow, zowi::TimelineDirection::Front));
        original.push_back(zowi::TimelineCommand(
            zowi::TimelineItemType::Animation, "Happy", 1,
            zowi::TimelineDuration::Medium, zowi::TimelineDirection::Front));
        original.push_back(zowi::TimelineCommand(
            zowi::TimelineItemType::Mouth, "Smile", 1,
            zowi::TimelineDuration::Medium, zowi::TimelineDirection::Front));

        std::string json = zowi::serializeTimeline(original);
        std::vector<zowi::TimelineCommand> restored = zowi::parseTimeline(json);

        checkInt("round_trip_count", restored.size(), 3);
        checkBool("round_trip_type_0", restored[0].type == zowi::TimelineItemType::Movement);
        checkString("round_trip_name_0", restored[0].name, "Walk Forward");
        checkInt("round_trip_reps_0", restored[0].repetitions, 2);
        checkBool("round_trip_duration_0", restored[0].duration == zowi::TimelineDuration::Slow);

        checkBool("round_trip_type_1", restored[1].type == zowi::TimelineItemType::Animation);
        checkString("round_trip_name_1", restored[1].name, "Happy");
        checkInt("round_trip_reps_1", restored[1].repetitions, 1);

        checkBool("round_trip_type_2", restored[2].type == zowi::TimelineItemType::Mouth);
        checkString("round_trip_name_2", restored[2].name, "Smile");
    }

    // Test empty timeline
    {
        std::vector<zowi::TimelineCommand> empty;
        std::string json = zowi::serializeTimeline(empty);
        auto restored = zowi::parseTimeline(json);
        checkInt("empty_timeline", restored.size(), 0);
    }

    // Test malformed JSON
    {
        auto restored = zowi::parseTimeline("not valid json");
        checkInt("malformed_json", restored.size(), 0);
    }

    // Test defaults
    {
        zowi::TimelineCommand cmd(zowi::TimelineItemType::Movement, "Test");
        checkInt("default_reps", cmd.repetitions, 1);
        checkBool("default_duration", cmd.duration == zowi::TimelineDuration::Medium);
    }

    // Test Back direction (new enum value)
    {
        std::vector<zowi::TimelineCommand> original;
        original.push_back(zowi::TimelineCommand(
            zowi::TimelineItemType::Movement, "Crusaito", 1,
            zowi::TimelineDuration::Medium, zowi::TimelineDirection::Back));
        original.push_back(zowi::TimelineCommand(
            zowi::TimelineItemType::Movement, "Bend Forward", 1,
            zowi::TimelineDuration::Medium, zowi::TimelineDirection::Back));

        std::string json = zowi::serializeTimeline(original);
        std::vector<zowi::TimelineCommand> restored = zowi::parseTimeline(json);

        checkInt("back_direction_count", restored.size(), 2);
        checkBool("back_direction_crusaito", restored[0].direction == zowi::TimelineDirection::Back);
        checkBool("back_direction_bend", restored[1].direction == zowi::TimelineDirection::Back);
    }

    // Test all four direction values round-trip correctly
    {
        std::vector<zowi::TimelineDirection> all_dirs = {
            zowi::TimelineDirection::Left,
            zowi::TimelineDirection::Right,
            zowi::TimelineDirection::Front,
            zowi::TimelineDirection::Back
        };

        for (auto dir : all_dirs) {
            std::vector<zowi::TimelineCommand> original;
            original.push_back(zowi::TimelineCommand(
                zowi::TimelineItemType::Movement, "TestMove", 1,
                zowi::TimelineDuration::Medium, dir));
            std::string json = zowi::serializeTimeline(original);
            std::vector<zowi::TimelineCommand> restored = zowi::parseTimeline(json);
            checkBool((std::string("roundtrip_") + std::to_string(static_cast<int>(dir))).c_str(),
                      restored.size() == 1 && restored[0].direction == dir);
        }
    }

    // --- Names <-> enums, duration, directions ---
    {
        using namespace zowi;
        checkBool("names_type_roundtrip",
                  stringToType(typeToString(TimelineItemType::Animation)) == TimelineItemType::Animation &&
                  stringToType(typeToString(TimelineItemType::Mouth)) == TimelineItemType::Mouth &&
                  stringToType("nonsense") == TimelineItemType::Movement);
        checkBool("names_duration_fallback",
                  stringToDuration("Slow") == TimelineDuration::Slow &&
                  stringToDuration("Fast") == TimelineDuration::Fast &&
                  stringToDuration("???") == TimelineDuration::Medium);
        checkBool("names_direction_fallback",
                  stringToDirection("Left") == TimelineDirection::Left &&
                  stringToDirection("Back") == TimelineDirection::Back &&
                  stringToDirection("???") == TimelineDirection::Front);
        checkInt("duration_ms_slow", timelineDurationMs(TimelineDuration::Slow), 2000);
        checkInt("duration_ms_medium", timelineDurationMs(TimelineDuration::Medium), 1000);
        checkInt("duration_ms_fast", timelineDurationMs(TimelineDuration::Fast), 700);

        checkBool("dir_front_back", timelineMovementUsesFrontBack("Crusaito") &&
                  timelineMovementUsesFrontBack("Bend Forward") && !timelineMovementUsesFrontBack("Flapping"));
        checkBool("dir_left_right", timelineMovementUsesLeftRight("Shake Leg") &&
                  timelineMovementUsesLeftRight("Flapping") && !timelineMovementUsesLeftRight("Crusaito"));
        checkBool("dir_supports", timelineMovementSupportsDirection("Flapping") &&
                  timelineMovementSupportsDirection("Bend Forward") &&
                  !timelineMovementSupportsDirection("Walk Forward") && !timelineMovementSupportsDirection(""));
    }

    // --- Wire command resolution ---
    {
        using namespace zowi;
        auto move = [](const char* name, TimelineDuration d = TimelineDuration::Medium,
                       TimelineDirection dir = TimelineDirection::Front) {
            return TimelineCommand(TimelineItemType::Movement, name, 1, d, dir);
        };
        checkString("wire_walk_forward", timelineWireCommand(move("Walk Forward")),
                    commandWalkForward(MovementSpeed::Medium));
        checkString("wire_walk_backward_slow", timelineWireCommand(move("Walk Backward", TimelineDuration::Slow)),
                    commandWalkBackward(MovementSpeed::Slow));
        checkString("wire_turn_left_fast", timelineWireCommand(move("Turn Left", TimelineDuration::Fast)),
                    commandTurnLeft(MovementSpeed::Fast));
        checkString("wire_turn_right", timelineWireCommand(move("Turn Right")), commandTurnRight(MovementSpeed::Medium));
        checkString("wire_moonwalker_left", timelineWireCommand(move("Moonwalker Left")), commandMoonwalkerLeft(MovementSpeed::Medium));
        checkString("wire_moonwalker_right", timelineWireCommand(move("Moonwalker Right")), commandMoonwalkerRight(MovementSpeed::Medium));
        checkString("wire_updown", timelineWireCommand(move("Up/Down")), commandUpDown(MovementSpeed::Medium));
        checkString("wire_jitter", timelineWireCommand(move("Jitter")), commandJitter(MovementSpeed::Medium));
        checkString("wire_swing", timelineWireCommand(move("Swing")), commandSwing(MovementSpeed::Medium));
        checkString("wire_jump", timelineWireCommand(move("Jump")), commandJump(MovementSpeed::Medium));
        // The latin spelling; the old GUI code compared a name with a Cyrillic "e".
        checkString("wire_tiptoe_swing", timelineWireCommand(move("Tiptoe Swing")), commandTiptoeSwing(MovementSpeed::Medium));
        checkString("wire_tiptoe_cyrillic_is_unknown",
                    timelineWireCommand(move("Tipto\xD0\xB5 Swing")), "");

        // Directions: front/back movements default to forward, left/right ones to left.
        checkString("wire_bend_front", timelineWireCommand(move("Bend Forward")), commandBendForward(MovementSpeed::Medium));
        checkString("wire_bend_back",
                    timelineWireCommand(move("Bend Forward", TimelineDuration::Medium, TimelineDirection::Back)),
                    commandBendBackward(MovementSpeed::Medium));
        checkString("wire_crusaito_front", timelineWireCommand(move("Crusaito")), commandCrusaitoForward(MovementSpeed::Medium));
        checkString("wire_crusaito_back",
                    timelineWireCommand(move("Crusaito", TimelineDuration::Medium, TimelineDirection::Back)),
                    commandCrusaitoBackward(MovementSpeed::Medium));
        checkString("wire_shake_default_left", timelineWireCommand(move("Shake Leg")), commandShakeLegLeft(MovementSpeed::Medium));
        checkString("wire_shake_right",
                    timelineWireCommand(move("Shake Leg", TimelineDuration::Medium, TimelineDirection::Right)),
                    commandShakeLegRight(MovementSpeed::Medium));
        checkString("wire_flapping_left",
                    timelineWireCommand(move("Flapping", TimelineDuration::Medium, TimelineDirection::Left)),
                    commandFlappingLeft(MovementSpeed::Medium));
        checkString("wire_flapping_right",
                    timelineWireCommand(move("Flapping", TimelineDuration::Fast, TimelineDirection::Right)),
                    commandFlappingRight(MovementSpeed::Fast));

        // Animations: every name the selector sends, in the gesture-id order.
        const char* gestures[] = {"Happy", "SuperHappy", "Sad", "Sleeping", "Fart", "Confused", "Love",
                                  "Angry", "Fretful", "Magic", "Wave", "Victory", "Fail"};
        bool gesturesOk = true;
        for (int i = 0; i < 13; ++i)
            gesturesOk = gesturesOk &&
                timelineWireCommand(TimelineCommand(TimelineItemType::Animation, gestures[i])) ==
                commandGesture(static_cast<GestureId>(i));
        checkBool("wire_all_13_gestures", gesturesOk);

        // Mouths: every name the selector sends (22, incl. both diagonals).
        const struct { const char* name; MouthId id; } mouths[] = {
            {"Smile", MouthId::Smile}, {"HappyOpen", MouthId::HappyOpen}, {"HappyClosed", MouthId::HappyClosed},
            {"Heart", MouthId::Heart}, {"BigSurprise", MouthId::BigSurprise}, {"SmallSurprise", MouthId::SmallSurprise},
            {"TongueOut", MouthId::TongueOut}, {"Vamp1", MouthId::Vamp1}, {"Vamp2", MouthId::Vamp2},
            {"LineMouth", MouthId::LineMouth}, {"Confused", MouthId::Confused}, {"DiagLeft", MouthId::Diagonal},
            {"Sad", MouthId::Sad}, {"SadOpen", MouthId::SadOpen}, {"SadClosed", MouthId::SadClosed},
            {"Ok", MouthId::Ok}, {"X", MouthId::X}, {"Interrogation", MouthId::Interrogation},
            {"Thunder", MouthId::Thunder}, {"Culito", MouthId::Culito}, {"Angry", MouthId::Angry},
        };
        bool mouthsOk = true;
        for (const auto& m : mouths)
            mouthsOk = mouthsOk &&
                timelineWireCommand(TimelineCommand(TimelineItemType::Mouth, m.name)) == commandMouthById(m.id);
        checkBool("wire_mouths_by_id", mouthsOk);
        checkString("wire_mouth_diag_right",
                    timelineWireCommand(TimelineCommand(TimelineItemType::Mouth, "DiagRight")),
                    commandMouth(kMouthReverseDiagonal));
        checkInt("reverse_diagonal_value", static_cast<int>(kMouthReverseDiagonal), 17318416);

        // Unknown names and wrong-type names do not resolve.
        checkString("wire_unknown_movement", timelineWireCommand(move("Moonwalk Backwards")), "");
        checkString("wire_unknown_animation", timelineWireCommand(TimelineCommand(TimelineItemType::Animation, "Dance")), "");
        checkString("wire_unknown_mouth", timelineWireCommand(TimelineCommand(TimelineItemType::Mouth, "Pout")), "");
        checkString("wire_name_of_other_type",
                    timelineWireCommand(TimelineCommand(TimelineItemType::Animation, "Walk Forward")), "");
        checkString("wire_empty_name", timelineWireCommand(TimelineCommand(TimelineItemType::Movement, "")), "");
    }

    std::cout << "\n" << test_count << " tests, " << fail_count << " failures\n";
    return fail_count;
}

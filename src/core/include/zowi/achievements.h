#pragma once

#include <string>
#include <vector>

namespace zowi {

// Achievements layer (ported from ZowiAppReborn, extended): 28 collectible achievements
// of four kinds. Unlocking one can open content (the gamepad movements, the
// Mouths Editor) and shows a notice. Qt-free; the GUI controller wraps it.
//
// Persistence is its own file (ZowiAchievements.json, next to ZowiApp.json), so
// `session clear` never touches the progress, like the ranking.

enum class AchievementType { Movement, Animation, Game, Robot };

struct Achievement {
    std::string id;       // "crusaito", "super_happy", "mouths_editor", ...
    AchievementType type = AchievementType::Movement;
    bool unlocked = false;
};

// Thresholds of the unlock rules (the config keys live in config.json).
struct AchievementRules {
    int daysOfUse = 4;       // "fart": distinct days the app was opened
    int timelineChips = 15;  // "anxious": chips of a Timeline sequence played to the end
    int memoryScore = 12;    // "in_love": Zowi says score (sequence length - 1)
    int mouthsLevel = 8;     // "mouths_editor": level reached in Draw the mouths
    int danceMovements = 3;  // "ascending_turn": distinct movements in a Timeline sequence played to the end
    int mouthsSent = 10;     // "mouth_artist": distinct mouths sent to the robot
    int soundsPlayed = 10;   // "dj": distinct sounds played on the robot
    int choreographyKinds = 3;  // "choreographer": kinds of item (movement, animation, mouth) in a sequence played to the end
    int memoryElephant = 20; // "memory_elephant": Zowi says score
    int podiumPlaces = 3;    // "podium": best world-ranking position that counts
};

// Games whose first visit is tracked (the "shake_leg" rule needs both).
inline constexpr const char *kGamepadGame = "gamepad";
inline constexpr const char *kTimelineGame = "timeline";
// First connection over each transport (the "both_ways" rule needs both).
inline constexpr const char *kUsbTransport = "transport_usb";
inline constexpr const char *kBluetoothTransport = "transport_bt";
// Sets of distinct values counted by addDistinct().
inline constexpr const char *kMouthsSentSet = "mouths_sent";
inline constexpr const char *kSoundsPlayedSet = "sounds_played";

const char *achievementTypeName(AchievementType type);  // "movement" | "animation" | "game" | "robot"

// ── Pure unlock rules (no state, unit-tested) ───────────────────────────────
// App start: `crusaito` from the second launch on, `fart` after enough distinct days.
std::vector<std::string> achievementsForAppStart(bool notFirstUsage, int daysOfUse,
                                                 const AchievementRules &rules = {});
// `shake_leg` unlocks when the first visit of the gamepad happens after the
// Timeline was already visited, or the other way round (i.e. on the second
// distinct feature the player tries).
bool shakeLegOnFirstVisit(bool firstVisitOfThis, bool otherAlreadyVisited);
bool unlocksAnxious(int chipsPlayed, const AchievementRules &rules = {});
// `ascending_turn` ("dancing"): a sequence played to the end with enough different movements.
bool unlocksAscendingTurn(int distinctMovements, const AchievementRules &rules = {});
bool unlocksInLove(int memoryScore, const AchievementRules &rules = {});
// `score` is the Draw the mouths score (level - 1).
bool unlocksMouthsEditor(int mouthsScore, const AchievementRules &rules = {});
// `both_ways`: the robot was connected over USB and over Bluetooth.
bool unlocksBothWays(bool usedUsb, bool usedBluetooth);
// `mouth_artist` / `dj`: enough distinct mouths sent / sounds played.
bool unlocksMouthArtist(int distinctMouths, const AchievementRules &rules = {});
bool unlocksDj(int distinctSounds, const AchievementRules &rules = {});
// `choreographer`: a sequence played to the end that uses enough kinds of item.
bool unlocksChoreographer(int kindsUsed, const AchievementRules &rules = {});
bool unlocksMemoryElephant(int memoryScore, const AchievementRules &rules = {});
// `podium`: `position` is the 1-based world-ranking position (0 = unknown).
bool unlocksPodium(int position, const AchievementRules &rules = {});
// `top_student`: every achievement that a project quiz awards is unlocked.
// `quizAchievementIds` may contain empty or unknown ids (ignored); with none
// left the rule is false.
bool unlocksTopStudent(const std::vector<std::string> &quizAchievementIds,
                       const std::vector<std::string> &unlockedIds);

class AchievementsStore {
public:
    explicit AchievementsStore(const std::string &configDir = "");

    // The 28 achievements in canonical order with their initial state
    // (all of them start locked; the Android app opened `ascending_turn`).
    static const std::vector<Achievement> &catalog();
    static bool isKnown(const std::string &id);
    static int total() { return static_cast<int>(catalog().size()); }

    std::vector<Achievement> list() const;          // catalog order, current state
    // The file the achievements are kept in (ZowiAchievements.json), for hosts that
    // watch it to notice changes made by another process (e.g. `zowi_cli`).
    std::string filePath() const;
    bool isUnlocked(const std::string &id) const;
    int unlockedCount() const;

    // True only when the achievement was locked and is now unlocked; false for
    // an unknown id or one already unlocked.
    bool unlock(const std::string &id);
    int unlockAll();                                 // how many were newly unlocked
    // Locks one achievement again (admin / testing). True only when it was unlocked
    // and is now locked; false for an unknown id or one already locked. The usage
    // counters are kept, so its rule may unlock it again later; reset() starts over.
    bool lock(const std::string &id);
    // Back to the initial state: locks everything but the initial ones and
    // forgets the usage counters and first visits. Rankings are untouched.
    void reset();

    // ── usage tracking (inputs of the rules) ────────────────────────────
    struct AppStart {
        bool notFirstUsage = false;  // the app had been opened before
        int daysOfUse = 0;           // distinct days, including today
    };
    // Records an app start on `isoDate` ("YYYY-MM-DD") and returns the counters.
    AppStart logAppStart(const std::string &isoDate);
    bool hasVisited(const std::string &game) const;
    // Marks the first visit of `game`; true when it was the first one.
    bool markVisited(const std::string &game);
    // Adds `value` to the named set of distinct values (e.g. the mouths sent)
    // and returns how many different ones the set holds now.
    int addDistinct(const std::string &set, const std::string &value);
    int distinctCount(const std::string &set) const;

private:
    std::string m_configDir;
};

} // namespace zowi

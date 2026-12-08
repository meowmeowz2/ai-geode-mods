// Shared declarations. Keep this header free of Geode includes.
#pragma once
#include <string>
#include <vector>

namespace cml {

// Per-level edits made by the user in the in-game editor. Empty / zero / -1 means "not overridden".
struct UserOverride {
    std::string name;
    std::string desc;
    int songType = 0;   // 0 = keep (file / vanilla), 1 = official track, 2 = custom song ID
    int songId = 0;
    int diff = 0;       // index into kDiffNames, 0 = keep
    int stars = -1;     // -1 = keep

    bool empty() const {
        return name.empty() && desc.empty() && songType == 0 && diff == 0 && stars < 0;
    }
};

inline constexpr const char* kDiffNames[] = {
    "Default", "N/A", "Easy", "Normal", "Hard", "Harder", "Insane",
    "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon",
};
inline constexpr int kDiffCount = 12;

struct DiffFields {
    int ratings;        // m_ratings
    int ratingsSum;     // m_ratingsSum
    bool demon;         // m_demon
    int demonDiff;      // m_demonDifficulty (3 easy, 4 medium, 0 hard, 5 insane, 6 extreme)
    int difficultyEnum; // m_difficulty (0 N/A, 1 easy ... 5 insane, 6 demon)
};

// Values GD uses for each face. Index matches kDiffNames (index 0 is not valid here).
inline DiffFields diffFields(int idx) {
    switch (idx) {
        case 1:  return {0, 0, false, 0, -1};    // N/A (GD uses -1 for unrated)
        case 2:  return {10, 10, false, 0, 1};   // Easy
        case 3:  return {10, 20, false, 0, 2};   // Normal
        case 4:  return {10, 30, false, 0, 3};   // Hard
        case 5:  return {10, 40, false, 0, 4};   // Harder
        case 6:  return {10, 50, false, 0, 5};   // Insane
        case 7:  return {10, 50, true, 3, 6};    // Easy Demon
        case 8:  return {10, 50, true, 4, 6};    // Medium Demon
        case 9:  return {10, 50, true, 0, 6};    // Hard Demon
        case 10: return {10, 50, true, 5, 6};    // Insane Demon
        case 11: return {10, 50, true, 6, 6};    // Extreme Demon
        default: return {0, 0, false, 0, 0};
    }
}

// Implemented in main.cpp
UserOverride getUser(int levelID);
void saveUser(int levelID, UserOverride const& u);
void clearUser(int levelID);
void reloadFiles();          // re-scan the levels folder
std::vector<std::string> getLevelFiles(); // list .gdlvl files in the mod save directory
bool importLevelFile(int levelID, std::string const& sourcePath); // validate and copy a picked .gdlvl into levels/<id>.gdlvl
int getMaxLevels();
bool hasFile(int levelID);   // is there a levels/<id>.gdlvl override?

} // namespace cml

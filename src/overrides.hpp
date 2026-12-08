// Shared declarations. Keep this header free of Geode includes.
#pragma once
#include <string>
#include <vector>

namespace cml {

// Per-level edits made by the user in the in-game editor. Empty / zero / -1 means "not overridden".
struct UserOverride {
    std::string name;
    int songType = 0;   // 0 = keep (file / vanilla), 1 = official track, 2 = custom song ID
    int songId = 0;
    int diff = 0;       // index into kDiffNames, 0 = keep
    int stars = -1;     // -1 = keep

    bool empty() const {
        return name.empty() && songType == 0 && diff == 0 && stars < 0;
    }
};

inline constexpr const char* kDiffNames[] = {
    "Default", "Easy", "Normal", "Hard", "Harder", "Insane", "Demon",
};
inline constexpr int kDiffCount = 7;

struct DiffFields {
    int ratings;
    int ratingsSum;
    bool demon;
    int demonDiff;
    int difficultyEnum;
};

// Index 0 means keep the game's current difficulty.
inline DiffFields diffFields(int idx) {
    switch (idx) {
        case 1: return {10, 10, false, 0, 1}; // Easy
        case 2: return {10, 20, false, 0, 2}; // Normal
        case 3: return {10, 30, false, 0, 3}; // Hard
        case 4: return {10, 40, false, 0, 4}; // Harder
        case 5: return {10, 50, false, 0, 5}; // Insane
        case 6: return {10, 50, true, 0, 6};  // Demon (single generic choice)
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
std::string getLevelString(int levelID);
bool hasFile(int levelID);   // is there a levels/<id>.gdlvl override?
bool removeLevelFile(int levelID); // delete levels/<id>.gdlvl and reload overrides

} // namespace cml

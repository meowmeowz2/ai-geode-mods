#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/LocalLevelManager.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <vector>

#include "overrides.hpp"
#include "parse.hpp"

using namespace geode::prelude;

// Written for Geode 6.x / GD 2.2091. File access deliberately goes through plain
// std::string paths + std::ifstream so it does not depend on Geode's own file/path
// types (which changed in v6: gd::string removed, std::filesystem -> asp::fs).

namespace cml {

static std::map<int, ParsedLevel> s_files;
static std::map<int, UserOverride> s_user;
static bool s_loaded = false;

static std::string levelsDirString() {
    auto saveDir = Mod::get()->getSaveDir();
    return (saveDir / "levels").string();
}

static bool readFile(std::string const& path, std::string& out) {
    std::ifstream in(std::filesystem::path(path), std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static void loadFiles() {
    if (s_loaded) return;
    s_loaded = true;

    const bool verbose = Mod::get()->getSettingValue<bool>("verbose-log");
    std::error_code ec;
    std::filesystem::path dir(levelsDirString());
    std::filesystem::create_directories(dir, ec);
    if (verbose) log::info("Custom Main Levels folder: {}", dir.string());

    for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file()) continue;
        auto path = entry.path();
        auto ext = path.extension().string();
        for (auto& c : ext) c = (char)std::tolower((unsigned char)c);
        if (ext != ".gdlvl" && ext != ".txt") continue;

        auto name = path.filename().string();
        auto id = levelIdFromName(path.stem().string());
        if (!id) {
            if (verbose) log::warn("Skipping {}: file name must start with the level ID (e.g. 1.gdlvl)", name);
            continue;
        }

        std::string raw;
        if (!readFile(path.string(), raw)) {
            log::warn("Could not read {}", name);
            continue;
        }
        std::string content = trim(raw);

        // .gdlvl = base64url(gzip(plist)); ZipUtils handles both steps.
        std::string decoded = std::string(ZipUtils::decompressString(content, false, 0));

        auto parsed = parseLevel(content, decoded);
        if (!parsed) {
            log::warn("Skipping {}: not a valid .gdlvl", name);
            continue;
        }
        s_files[*id] = std::move(*parsed);
        if (verbose) log::info("Loaded override for level {} from {}", *id, name);
    }
    log::info("Custom Main Levels: {} level file(s) loaded", s_files.size());
}

void reloadFiles() {
    s_loaded = false;
    s_files.clear();
    loadFiles();
}

bool removeLevelFile(int levelID) {
    if (levelID < 1 || levelID > 999999) return false;
    std::error_code ec;
    auto path = std::filesystem::path(levelsDirString()) / (std::to_string(levelID) + ".gdlvl");
    if (!std::filesystem::exists(path, ec) || ec) return false;
    if (!std::filesystem::remove(path, ec) || ec) {
        log::warn("Could not remove {}.gdlvl: {}", levelID, ec.message());
        return false;
    }
    reloadFiles();
    return true;
}

std::vector<std::string> getLevelFiles() {
    std::vector<std::string> files;
    std::error_code ec;
    std::filesystem::path dir(levelsDirString());
    std::filesystem::create_directories(dir, ec);
    if (ec) return files;

    for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        if (!entry.is_regular_file()) continue;
        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (ext == ".gdlvl") files.push_back(entry.path().string());
    }
    std::sort(files.begin(), files.end());
    return files;
}

bool importLevelFile(int levelID, std::string const& sourcePath) {
    if (levelID < 1 || levelID > 999999) return false;

    std::string raw;
    if (!readFile(sourcePath, raw)) {
        log::warn("Could not read imported level file: {}", sourcePath);
        return false;
    }

    auto content = trim(raw);
    auto decoded = std::string(ZipUtils::decompressString(content, false, 0));
    if (!parseLevel(content, decoded)) {
        log::warn("Rejected imported file: it is not a valid .gdlvl level");
        return false;
    }

    std::error_code ec;
    std::filesystem::path dir(levelsDirString());
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        log::warn("Could not create levels directory: {}", ec.message());
        return false;
    }

    auto destination = dir / (std::to_string(levelID) + ".gdlvl");
    std::ofstream out(destination, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(raw.data(), static_cast<std::streamsize>(raw.size()));
    out.close();
    if (!out) return false;

    reloadFiles();
    return hasFile(levelID);
}

std::string getLevelString(int levelID) {
    loadFiles();
    auto it = s_files.find(levelID);
    return it == s_files.end() ? std::string{} : it->second.levelString;
}

int getMaxLevels() {
    auto value = Mod::get()->getSettingValue<int64_t>("max-levels");
    return static_cast<int>(std::clamp<int64_t>(value, 1, 22));
}

bool hasFile(int levelID) {
    loadFiles();
    return s_files.count(levelID) > 0;
}

// ---- user edits, persisted with Geode's saved values ----
static std::string key(int id, char const* field) {
    return "ovr-" + std::to_string(id) + "-" + field;
}

UserOverride getUser(int id) {
    auto it = s_user.find(id);
    if (it != s_user.end()) return it->second;
    auto m = Mod::get();
    UserOverride u;
    u.name     = m->getSavedValue<std::string>(key(id, "name"), "");
    u.songType = (int)m->getSavedValue<int64_t>(key(id, "songType"), 0);
    u.songId   = (int)m->getSavedValue<int64_t>(key(id, "songId"), 0);
    u.diff     = (int)m->getSavedValue<int64_t>(key(id, "diff"), 0);
    // Old selector: 1=N/A, 2-6=regular, 7-11=demon subtypes.
    // New selector: 0=Default, 1-5=regular, 6=Demon.
    if (u.diff == 1) u.diff = 0;
    else if (u.diff >= 2 && u.diff <= 6) u.diff -= 1;
    else if (u.diff >= 7 && u.diff <= 11) u.diff = 6;
    else if (u.diff < 0 || u.diff > 11) u.diff = 0;
    u.stars    = (int)m->getSavedValue<int64_t>(key(id, "stars"), -1);
    s_user[id] = u;
    return u;
}

void saveUser(int id, UserOverride const& u) {
    auto m = Mod::get();
    m->setSavedValue<std::string>(key(id, "name"), u.name);
    m->setSavedValue<int64_t>(key(id, "songType"), u.songType);
    m->setSavedValue<int64_t>(key(id, "songId"), u.songId);
    m->setSavedValue<int64_t>(key(id, "diff"), u.diff);
    m->setSavedValue<int64_t>(key(id, "stars"), u.stars);
    s_user[id] = u;
}

void clearUser(int id) {
    saveUser(id, UserOverride{});
}

static void setSong(GJGameLevel* level, int type, int id) {
    if (type == 2 && id > 0) {            // custom
        level->m_songID = id;
        level->m_audioTrack = 0;
    } else {                              // official
        level->m_songID = 0;
        level->m_audioTrack = id;
    }
}

static void setDifficulty(GJGameLevel* level, int idx) {
    auto f = diffFields(idx);
    level->m_ratings = f.ratings;
    level->m_ratingsSum = f.ratingsSum;
    level->m_demon = f.demon;
    level->m_demonDifficulty = f.demonDiff;
    level->m_autoLevel = false;
    level->m_difficulty = static_cast<GJDifficulty>(f.difficultyEnum);
}

// Idempotent: safe to call every time a main level is handed out.
// Priority: user edits > .gdlvl file contents > vanilla.
static void applyToLevel(GJGameLevel* level, int levelID) {
    if (!level) return;
    loadFiles();

    if (auto it = s_files.find(levelID); it != s_files.end()) {
        auto const& f = it->second;
        level->m_levelString = f.levelString;
        if (!f.name.empty()) level->m_levelName = f.name;
        if (f.songID > 0) setSong(level, 2, f.songID);
        else setSong(level, 1, f.audioTrack);
    }

    auto u = getUser(levelID);
    if (u.empty()) return;
    if (!u.name.empty()) level->m_levelName = u.name;
    if (u.songType != 0) setSong(level, u.songType, u.songId);
    if (u.diff > 0) setDifficulty(level, u.diff);
    if (u.stars >= 0) level->m_stars = u.stars;
}

} // namespace cml

class $modify(CMLLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int levelID, bool loadFromSaved) {
        auto level = LevelTools::getLevel(levelID, loadFromSaved);
        cml::applyToLevel(level, levelID);
        return level;
    }
};

// Main levels are cached by the level manager, so also patch what it hands out.
// This is what makes edits made in the in-game editor show up without a restart.
class $modify(CMLLevelManager, GameLevelManager) {
    GJGameLevel* getMainLevel(int levelID, bool loadFromSaved) {
        auto level = GameLevelManager::getMainLevel(levelID, loadFromSaved);
        cml::applyToLevel(level, levelID);
        return level;
    }
};

// Main-level geometry is fetched separately from the GJGameLevel metadata.
// Returning the imported k4 string here is what actually replaces the playable
// contents; changing GJGameLevel::m_levelString alone is overwritten by GD.
class $modify(CMLLocalLevelManager, LocalLevelManager) {
    std::string getMainLevelString(int levelID) {
        auto custom = cml::getLevelString(levelID);
        if (!custom.empty()) return custom;
        return LocalLevelManager::getMainLevelString(levelID);
    }
};

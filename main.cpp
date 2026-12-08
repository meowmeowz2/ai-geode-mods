#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "parse.hpp"

using namespace geode::prelude;

// Written for Geode 6.x / GD 2.2091. File access deliberately goes through plain
// std::string paths + std::ifstream so it does not depend on Geode's own file/path
// types (which changed in v6: gd::string removed, std::filesystem -> asp::fs).

namespace {

std::map<int, cml::ParsedLevel> g_overrides;
bool g_loaded = false;

std::string levelsDirString() {
    auto saveDir = Mod::get()->getSaveDir();
    return (saveDir / "levels").string();
}

bool readFile(std::string const& path, std::string& out) {
    std::ifstream in(std::filesystem::path(path), std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

void loadOverrides() {
    if (g_loaded) return;
    g_loaded = true;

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
        auto id = cml::levelIdFromName(path.stem().string());
        if (!id) {
            if (verbose) log::warn("Skipping {}: file name must start with the level ID (e.g. 1.gdlvl)", name);
            continue;
        }

        std::string raw;
        if (!readFile(path.string(), raw)) {
            log::warn("Could not read {}", name);
            continue;
        }
        std::string content = cml::trim(raw);

        // .gdlvl = base64url(gzip(plist)); ZipUtils handles both steps.
        std::string decoded = std::string(ZipUtils::decompressString(content, false, 0));

        auto parsed = cml::parseLevel(content, decoded);
        if (!parsed) {
            log::warn("Skipping {}: not a valid .gdlvl", name);
            continue;
        }
        g_overrides[*id] = std::move(*parsed);
        if (verbose) log::info("Loaded override for level {} from {}", *id, name);
    }
    log::info("Custom Main Levels: {} level(s) overridden", g_overrides.size());
}

void applyOverride(GJGameLevel* level, int levelID) {
    loadOverrides();
    auto it = g_overrides.find(levelID);
    if (it == g_overrides.end() || !level) return;
    auto const& ov = it->second;

    level->m_levelString = ov.levelString;
    if (!ov.name.empty()) level->m_levelName = ov.name;
    if (ov.songID > 0) {
        level->m_songID = ov.songID;
        level->m_audioTrack = 0;
    } else {
        level->m_songID = 0;
        level->m_audioTrack = ov.audioTrack;
    }
}

} // namespace

class $modify(CMLLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int levelID, bool loadFromSaved) {
        auto level = LevelTools::getLevel(levelID, loadFromSaved);
        applyOverride(level, levelID);
        return level;
    }
};

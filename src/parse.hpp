// Pure-std helpers for reading level info out of a decoded .gdlvl plist.
// No Geode / GD dependencies so this can be unit-tested on its own.
#pragma once
#include <cctype>
#include <optional>
#include <string>

namespace cml {

struct ParsedLevel {
    std::string levelString;   // compressed level data (the plist's k4), ready for GJGameLevel::m_levelString
    std::string name;          // k2 (empty if absent)
    int audioTrack = 0;        // k8  (official song)
    int songID = 0;            // k45 (custom song)
    int ratings = 0;           // k8 (rating denominator)
    int ratingsSum = 0;        // k9 (rating numerator)
    bool demon = false;        // k25
    int demonDifficulty = 0;   // k76: 3 easy, 4 medium, 0 hard, 5 insane, 6 extreme
    bool hasDifficulty = false;
};

inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) a++;
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

inline std::optional<std::string> between(const std::string& s, const std::string& open, const std::string& close) {
    auto a = s.find(open);
    if (a == std::string::npos) return std::nullopt;
    a += open.size();
    auto b = s.find(close, a);
    if (b == std::string::npos) return std::nullopt;
    return s.substr(a, b - a);
}

inline std::string xmlUnescape(std::string s) {
    auto rep = [&](const std::string& from, const std::string& to) {
        for (size_t p = 0; (p = s.find(from, p)) != std::string::npos; p += to.size()) s.replace(p, from.size(), to);
    };
    rep("&lt;", "<"); rep("&gt;", ">"); rep("&quot;", "\""); rep("&apos;", "'"); rep("&amp;", "&");
    return s;
}

inline int intKey(const std::string& xml, const std::string& key) {
    auto v = between(xml, "<k>" + key + "</k><i>", "</i>");
    if (!v) return 0;
    try { return std::stoi(*v); } catch (...) { return 0; }
}

inline bool boolKey(const std::string& xml, const std::string& key) {
    auto pos = xml.find("<k>" + key + "</k>");
    if (pos == std::string::npos) return false;
    pos += key.size() + 7;
    pos = xml.find_first_not_of(" \\t\\r\\n", pos);
    if (pos == std::string::npos) return false;
    return xml.compare(pos, 7, "<true/>") == 0 || xml.compare(pos, 8, "<true />") == 0;
}

inline bool hasKey(const std::string& xml, const std::string& key) {
    return xml.find("<k>" + key + "</k>") != std::string::npos;
}

// `decoded` is the gunzip'd outer layer of a .gdlvl. If it is a plist, pull the fields out of it.
// Otherwise the file was a bare level string and `original` is used as-is.
inline std::optional<ParsedLevel> parseLevel(const std::string& original, const std::string& decoded) {
    ParsedLevel out;
    if (decoded.rfind("<?xml", 0) == 0 || decoded.find("<plist") != std::string::npos) {
        auto k4 = between(decoded, "<k>k4</k><s>", "</s>");
        if (!k4 || k4->empty()) return std::nullopt;
        out.levelString = trim(*k4);
        if (auto n = between(decoded, "<k>k2</k><s>", "</s>")) out.name = xmlUnescape(*n);
        out.audioTrack = intKey(decoded, "k8");
        out.songID = intKey(decoded, "k45");
        // The plist's k8/k9 pair describes the normal difficulty rating.
        // Demon state and its sub-difficulty are stored separately.
        out.ratings = intKey(decoded, "k8");
        out.ratingsSum = intKey(decoded, "k9");
        out.demon = boolKey(decoded, "k25");
        out.demonDifficulty = intKey(decoded, "k76");
        out.hasDifficulty = hasKey(decoded, "k8") || hasKey(decoded, "k9") ||
                            hasKey(decoded, "k25") || hasKey(decoded, "k76");
        return out;
    }
    if (decoded.rfind("kS", 0) == 0 || decoded.rfind("kA", 0) == 0) {   // bare compressed level string
        out.levelString = trim(original);
        return out;
    }
    return std::nullopt;
}

// "12 Something.gdlvl" -> 12, "1.gdlvl" -> 1, "Something.gdlvl" -> nullopt
inline std::optional<int> levelIdFromName(const std::string& stem) {
    size_t i = 0;
    while (i < stem.size() && std::isdigit((unsigned char)stem[i])) i++;
    if (i == 0 || i > 6) return std::nullopt;
    return std::stoi(stem.substr(0, i));
}

} // namespace cml

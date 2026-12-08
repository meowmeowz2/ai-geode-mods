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

inline std::optional<std::string> stringKey(const std::string& xml, const std::string& key) {
    const std::string legacy = "<k>" + key + "</k>";
    const std::string plist = "<key>" + key + "</key>";
    for (auto const& marker : {legacy, plist}) {
        auto p = xml.find(marker);
        if (p == std::string::npos) continue;
        p += marker.size();
        auto a = xml.find("<s>", p);
        auto aEnd = xml.find("<string>", p);
        bool longTag = aEnd != std::string::npos && (a == std::string::npos || aEnd < a);
        if (longTag) {
            a = aEnd + 8;
            auto b = xml.find("</string>", a);
            if (b != std::string::npos) return xml.substr(a, b - a);
        } else if (a != std::string::npos) {
            a += 3;
            auto b = xml.find("</s>", a);
            if (b != std::string::npos) return xml.substr(a, b - a);
        }
    }
    return std::nullopt;
}

inline int intKey(const std::string& xml, const std::string& key) {
    const std::string legacy = "<k>" + key + "</k>";
    const std::string plist = "<key>" + key + "</key>";
    for (auto const& marker : {legacy, plist}) {
        auto p = xml.find(marker);
        if (p == std::string::npos) continue;
        p += marker.size();
        auto a = xml.find("<i>", p);
        auto aEnd = xml.find("<integer>", p);
        bool longTag = aEnd != std::string::npos && (a == std::string::npos || aEnd < a);
        if (longTag) {
            a = aEnd + 9;
            auto b = xml.find("</integer>", a);
            if (b != std::string::npos) {
                try { return std::stoi(xml.substr(a, b - a)); } catch (...) {}
            }
        } else if (a != std::string::npos) {
            a += 3;
            auto b = xml.find("</i>", a);
            if (b != std::string::npos) {
                try { return std::stoi(xml.substr(a, b - a)); } catch (...) {}
            }
        }
    }
    return 0;
}

// `decoded` is the gunzip'd outer layer of a .gdlvl. If it is a plist, pull the fields out of it.
// Otherwise the file was a bare level string and `original` is used as-is.
inline std::optional<ParsedLevel> parseLevel(const std::string& original, const std::string& decoded) {
    ParsedLevel out;
    if (decoded.rfind("<?xml", 0) == 0 || decoded.find("<plist") != std::string::npos) {
        auto k4 = stringKey(decoded, "k4");
        if (!k4 || k4->empty()) return std::nullopt;
        out.levelString = trim(*k4);
        if (auto n = stringKey(decoded, "k2")) out.name = xmlUnescape(*n);
        out.audioTrack = intKey(decoded, "k8");
        out.songID = intKey(decoded, "k45");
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

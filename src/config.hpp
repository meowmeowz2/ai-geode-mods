#pragma once

#include <Geode/Geode.hpp>

namespace config {
    inline bool isEnabled() {
        return geode::Mod::get()->getSettingValue<bool>("enabled");
    }

    inline bool debugLogging() {
        return geode::Mod::get()->getSettingValue<bool>("debug-logging");
    }
}

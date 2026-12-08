#pragma once

#include <Geode/Geode.hpp>

namespace config {
    inline bool isEnabled() {
        return geode::Mod::get()->getSettingValue<bool>("enabled");
    }

    inline int64_t exampleValue() {
        return geode::Mod::get()->getSettingValue<int64_t>("example-value");
    }
}

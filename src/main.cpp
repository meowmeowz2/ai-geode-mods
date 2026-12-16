#include <Geode/Geode.hpp>
#include "config.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    if (!config::isEnabled()) {
        log::info("GDPS Utils is disabled in settings.");
        return;
    }

    log::info("GDPS Utils loaded.");
    if (config::debugLogging()) {
        log::debug("GDPS Utils debug logging is enabled.");
    }
}

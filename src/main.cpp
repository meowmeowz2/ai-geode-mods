#include <Geode/Geode.hpp>
#include "config.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    if (!config::isEnabled()) {
        log::info("Example feature is disabled.");
        return;
    }

    log::info("Example mod loaded. Example value: {}", config::exampleValue());
}

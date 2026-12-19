#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "config.hpp"

using namespace geode::prelude;

namespace {
    void postCommand(GJGameLevel* level, std::string const& command) {
        if (!level) {
            FLAlertLayer::create("Door GDPS Utils", "Couldn't find the level for this command.", "OK")->show();
            return;
        }
        GameLevelManager::sharedState()->uploadLevelComment(
            static_cast<int>(level->m_levelID), command, 0
        );
        FLAlertLayer::create("Door GDPS Utils", "Command sent as a level comment.", "OK")->show();
    }

    class RatePopup : public Popup<GJGameLevel*> {
        GJGameLevel* m_level = nullptr;
        size_t m_difficulty = 0;
        size_t m_tier = 0;
        size_t m_stars = 0;

        std::vector<std::string> m_difficulties = {
            "Auto", "Easy", "Normal", "Hard", "Harder", "Insane",
            "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon"
        };
        std::vector<std::string> m_tiers = {
            "Nofeature", "Feature", "Epic", "Legendary", "Mythic"
        };
        std::vector<std::string> m_starOptions = {
            "1 Star", "2 Stars", "3 Stars", "4 Stars", "5 Stars",
            "6 Stars", "7 Stars", "8 Stars", "9 Stars", "10 Stars"
        };

        CCLabelBMFont* m_difficultyLabel = nullptr;
        CCLabelBMFont* m_tierLabel = nullptr;
        CCLabelBMFont* m_starsLabel = nullptr;

        void refreshLabels() {
            m_difficultyLabel->setString(("Difficulty: " + m_difficulties[m_difficulty]).c_str());
            m_tierLabel->setString(("Rating: " + m_tiers[m_tier]).c_str());
            m_starsLabel->setString(("Stars: " + m_starOptions[m_stars]).c_str());
        }

        CCMenuItemSpriteExtra* makeButton(char const* text, SEL_MenuHandler handler) {
            auto sprite = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_05.png", .7f);
            return CCMenuItemSpriteExtra::create(sprite, this, handler);
        }

    protected:
        bool setup(GJGameLevel* level) override {
            m_level = level;
            this->setTitle("Rate Level");
            auto size = m_mainLayer->getContentSize();

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            auto difficultyBtn = makeButton("Change Difficulty", menu_selector(RatePopup::onDifficulty));
            difficultyBtn->setPosition({size.width / 2, size.height - 55.f});
            menu->addChild(difficultyBtn);

            auto tierBtn = makeButton("Change Rating", menu_selector(RatePopup::onTier));
            tierBtn->setPosition({size.width / 2, size.height - 95.f});
            menu->addChild(tierBtn);

            auto starsBtn = makeButton("Change Stars", menu_selector(RatePopup::onStars));
            starsBtn->setPosition({size.width / 2, size.height - 135.f});
            menu->addChild(starsBtn);

            m_difficultyLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_difficultyLabel->setScale(.42f);
            m_difficultyLabel->setPosition({size.width / 2, size.height - 75.f});
            m_mainLayer->addChild(m_difficultyLabel);

            m_tierLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_tierLabel->setScale(.42f);
            m_tierLabel->setPosition({size.width / 2, size.height - 115.f});
            m_mainLayer->addChild(m_tierLabel);

            m_starsLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_starsLabel->setScale(.42f);
            m_starsLabel->setPosition({size.width / 2, size.height - 155.f});
            m_mainLayer->addChild(m_starsLabel);

            auto submit = makeButton("Submit Rating", menu_selector(RatePopup::onSubmit));
            submit->setPosition({size.width / 2, 28.f});
            menu->addChild(submit);

            refreshLabels();
            return true;
        }

    public:
        static RatePopup* create(GJGameLevel* level) {
            auto ret = new RatePopup();
            if (ret && ret->init(300.f, 220.f, level)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onDifficulty(CCObject*) {
            m_difficulty = (m_difficulty + 1) % m_difficulties.size();
            refreshLabels();
        }
        void onTier(CCObject*) {
            m_tier = (m_tier + 1) % m_tiers.size();
            refreshLabels();
        }
        void onStars(CCObject*) {
            m_stars = (m_stars + 1) % m_starOptions.size();
            refreshLabels();
        }
        void onSubmit(CCObject*) {
            auto difficulty = m_difficulties[m_difficulty];
            std::transform(difficulty.begin(), difficulty.end(), difficulty.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            std::replace(difficulty.begin(), difficulty.end(), ' ', '_');

            auto tier = m_tiers[m_tier];
            std::transform(tier.begin(), tier.end(), tier.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            auto stars = std::to_string(m_stars + 1);
            postCommand(m_level, "!rate " + difficulty + " " + tier + " " + stars);
            this->onClose(nullptr);
        }
    };

    class DoorUtilsPopup : public Popup<GJGameLevel*> {
        GJGameLevel* m_level = nullptr;

        CCMenuItemSpriteExtra* makeButton(char const* text, SEL_MenuHandler handler) {
            auto sprite = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_01.png", .8f);
            return CCMenuItemSpriteExtra::create(sprite, this, handler);
        }

    protected:
        bool setup(GJGameLevel* level) override {
            m_level = level;
            this->setTitle("Door Utils");
            auto size = m_mainLayer->getContentSize();

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            auto rate = makeButton("Rate Level", menu_selector(DoorUtilsPopup::onRate));
            rate->setPosition({size.width / 2, size.height - 45.f});
            menu->addChild(rate);

            auto daily = makeButton("Set as Daily", menu_selector(DoorUtilsPopup::onDaily));
            daily->setPosition({size.width / 2, size.height - 85.f});
            menu->addChild(daily);

            auto weekly = makeButton("Set as Weekly", menu_selector(DoorUtilsPopup::onWeekly));
            weekly->setPosition({size.width / 2, size.height - 125.f});
            menu->addChild(weekly);

            auto event = makeButton("Set as Event Level", menu_selector(DoorUtilsPopup::onEvent));
            event->setPosition({size.width / 2, size.height - 165.f});
            menu->addChild(event);

            return true;
        }

    public:
        static DoorUtilsPopup* create(GJGameLevel* level) {
            auto ret = new DoorUtilsPopup();
            if (ret && ret->init(280.f, 210.f, level)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onRate(CCObject*) {
            RatePopup::create(m_level)->show();
        }
        void onDaily(CCObject*) {
            postCommand(m_level, "!setdaily");
            this->onClose(nullptr);
        }
        void onWeekly(CCObject*) {
            postCommand(m_level, "!setweekly");
            this->onClose(nullptr);
        }
        void onEvent(CCObject*) {
            postCommand(m_level, "!setevent");
            this->onClose(nullptr);
        }
    };
}

class $modify(DoorLevelInfoLayer, LevelInfoLayer) {
    void setupLevelInfo() {
        LevelInfoLayer::setupLevelInfo();

        if (!config::isEnabled() || !m_playBtnMenu) return;
        if (m_playBtnMenu->getChildByID("door-gdps-utils-button")) return;

        auto sprite = ButtonSprite::create("Door Utils", "bigFont.fnt", "GJ_button_05.png", .65f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(DoorLevelInfoLayer::onDoorUtils)
        );
        button->setID("door-gdps-utils-button");
        m_playBtnMenu->addChild(button);
        m_playBtnMenu->updateLayout();
    }

    void onDoorUtils(CCObject*) {
        DoorUtilsPopup::create(m_level)->show();
    }
};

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

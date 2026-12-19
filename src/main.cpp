#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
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

    class RatePopup : public Popup {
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

        ButtonSprite* m_difficultySprite = nullptr;
        ButtonSprite* m_tierSprite = nullptr;
        ButtonSprite* m_starsSprite = nullptr;

        void refreshLabels() {
            m_difficultySprite->setString(("Difficulty: " + m_difficulties[m_difficulty]).c_str());
            m_tierSprite->setString(("Rating: " + m_tiers[m_tier]).c_str());
            m_starsSprite->setString(("Stars: " + std::to_string(m_stars)).c_str());
        }

        CCMenuItemSpriteExtra* makeButton(ButtonSprite* sprite, SEL_MenuHandler handler) {
            return CCMenuItemSpriteExtra::create(sprite, this, handler);
        }

    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(300.f, 220.f)) return false;
            m_level = level;
            this->setTitle("Rate Level");
            auto size = m_mainLayer->getContentSize();

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            m_difficultySprite = ButtonSprite::create("Difficulty: Auto", "bigFont.fnt", "GJ_button_05.png", .62f);
            auto difficultyBtn = makeButton(m_difficultySprite, menu_selector(RatePopup::onDifficulty));
            difficultyBtn->setPosition({size.width / 2, size.height - 48.f});
            menu->addChild(difficultyBtn);

            m_tierSprite = ButtonSprite::create("Rating: Nofeature", "bigFont.fnt", "GJ_button_05.png", .62f);
            auto tierBtn = makeButton(m_tierSprite, menu_selector(RatePopup::onTier));
            tierBtn->setPosition({size.width / 2, size.height - 92.f});
            menu->addChild(tierBtn);

            m_starsSprite = ButtonSprite::create("Stars: 0", "bigFont.fnt", "GJ_button_05.png", .62f);
            auto starsBtn = makeButton(m_starsSprite, menu_selector(RatePopup::onStars));
            starsBtn->setPosition({size.width / 2, size.height - 136.f});
            menu->addChild(starsBtn);

            auto submit = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Submit Rating", "bigFont.fnt", "GJ_button_01.png", .7f),
                this, menu_selector(RatePopup::onSubmit)
            );
            submit->setPosition({size.width / 2, 25.f});
            menu->addChild(submit);

            refreshLabels();
            return true;
        }

    public:
        static RatePopup* create(GJGameLevel* level) {
            auto ret = new RatePopup();
            if (ret && ret->init(level)) {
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
            m_stars = (m_stars + 1) % 11;
            refreshLabels();
        }
        void onSubmit(CCObject*) {
            auto difficulty = m_difficulties[m_difficulty];
            std::transform(difficulty.begin(), difficulty.end(), difficulty.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            auto tier = m_tiers[m_tier];
            std::transform(tier.begin(), tier.end(), tier.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            postCommand(m_level, "!rate " + difficulty + " " + tier + " " + std::to_string(m_stars));
            this->onClose(nullptr);
        }
    };

    class CopyPopup : public Popup {
        GJGameLevel* m_level = nullptr;
        geode::TextInput* m_copiedFromInput = nullptr;
        bool m_isCopy = true;
        ButtonSprite* m_toggleSprite = nullptr;

        void refreshToggle() {
            m_toggleSprite->setString(m_isCopy ? "Copy: true" : "Copy: false");
        }

    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(280.f, 180.f)) return false;
            m_level = level;
            this->setTitle("Set Copy");

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            m_copiedFromInput = geode::TextInput::create(190.f, "Copied from level ID");
            m_copiedFromInput->setCommonFilter(geode::CommonFilter::Uint);
            m_copiedFromInput->setNumericMode(true);
            m_copiedFromInput->setPosition({140.f, 112.f});
            m_mainLayer->addChild(m_copiedFromInput);

            m_toggleSprite = ButtonSprite::create("Copy: true", "bigFont.fnt", "GJ_button_05.png", .7f);
            auto toggle = CCMenuItemSpriteExtra::create(
                m_toggleSprite, this, menu_selector(CopyPopup::onToggle)
            );
            toggle->setPosition({140.f, 65.f});
            menu->addChild(toggle);

            auto submit = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Submit", "bigFont.fnt", "GJ_button_01.png", .7f),
                this, menu_selector(CopyPopup::onSubmit)
            );
            submit->setPosition({140.f, 25.f});
            menu->addChild(submit);

            return true;
        }

    public:
        static CopyPopup* create(GJGameLevel* level) {
            auto ret = new CopyPopup();
            if (ret && ret->init(level)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onToggle(CCObject*) {
            m_isCopy = !m_isCopy;
            refreshToggle();
        }

        void onSubmit(CCObject*) {
            if (!m_level || m_copiedFromInput->getString().empty()) {
                FLAlertLayer::create("Door GDPS Utils", "Enter the level ID this level was copied from.", "OK")->show();
                return;
            }

            auto command = "!copy " + std::to_string(m_level->m_levelID) + " "
                + (m_isCopy ? "true" : "false") + " " + m_copiedFromInput->getString();
            postCommand(m_level, command);
            this->onClose(nullptr);
        }
    };

    class DoorUtilsPopup : public Popup {
        GJGameLevel* m_level = nullptr;

        CCMenuItemSpriteExtra* makeButton(char const* text, SEL_MenuHandler handler) {
            auto sprite = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_01.png", .8f);
            return CCMenuItemSpriteExtra::create(sprite, this, handler);
        }

    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(280.f, 250.f)) return false;
            m_level = level;
            this->setTitle("Door Utils");
            auto size = m_mainLayer->getContentSize();

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            auto rate = makeButton("Rate Level", menu_selector(DoorUtilsPopup::onRate));
            rate->setPosition({size.width / 2, size.height - 45.f});
            menu->addChild(rate);

            auto copy = makeButton("Set Copy", menu_selector(DoorUtilsPopup::onCopy));
            copy->setPosition({size.width / 2, size.height - 85.f});
            menu->addChild(copy);

            auto daily = makeButton("Set as Daily", menu_selector(DoorUtilsPopup::onDaily));
            daily->setPosition({size.width / 2, size.height - 125.f});
            menu->addChild(daily);

            auto weekly = makeButton("Set as Weekly", menu_selector(DoorUtilsPopup::onWeekly));
            weekly->setPosition({size.width / 2, size.height - 165.f});
            menu->addChild(weekly);

            auto event = makeButton("Set as Event Level", menu_selector(DoorUtilsPopup::onEvent));
            event->setPosition({size.width / 2, size.height - 205.f});
            menu->addChild(event);

            return true;
        }

    public:
        static DoorUtilsPopup* create(GJGameLevel* level) {
            auto ret = new DoorUtilsPopup();
            if (ret && ret->init(level)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onRate(CCObject*) {
            RatePopup::create(m_level)->show();
        }
        void onCopy(CCObject*) {
            CopyPopup::create(m_level)->show();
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
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!config::isEnabled()) return true;

        auto sprite = CircleButtonSprite::create(
            CCSprite::createWithSpriteFrameName("GJ_bigStar_001.png"),
            CircleBaseColor::Pink,
            CircleBaseSize::Medium
        );

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(DoorLevelInfoLayer::onDoorUtils)
        );
        button->setID("door-gdps-utils-button");

        auto leftSideMenu = getChildByID("left-side-menu");
        if (!leftSideMenu) {
            log::warn("Door GDPS Utils: LevelInfoLayer left-side-menu was not found.");
            return true;
        }

        leftSideMenu->addChild(button);
        leftSideMenu->updateLayout();
        log::info("Door GDPS Utils button added to LevelInfoLayer left-side-menu.");

        return true;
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

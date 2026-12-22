#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include "config.hpp"

using namespace geode::prelude;

namespace {
    std::string urlEncode(std::string const& value) {
        static char const* hex = "0123456789ABCDEF";
        std::string encoded;
        for (unsigned char c : value) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '*') {
                encoded += static_cast<char>(c);
            } else if (c == ' ') {
                encoded += '+';
            } else {
                encoded += '%';
                encoded += hex[c >> 4];
                encoded += hex[c & 15];
            }
        }
        return encoded;
    }

    bool commandNeedsLevelID(std::string const& command) {
        auto end = command.find(' ');
        auto name = command.substr(0, end);
        static std::vector<std::string> const commands = {
            "!setdaily", "!setweekly", "!setevent", "!hype", "!unhype",
            "!setstars", "!hide", "!show", "!send", "!crp", "!rate", "!unrate"
        };
        return std::find(commands.begin(), commands.end(), name) != commands.end();
    }

    void postCommand(GJGameLevel* level, std::string const& command) {
        auto account = GJAccountManager::sharedState();
        if (!account || account->m_accountID <= 0 || account->m_GJP2.empty()) {
            FLAlertLayer::create("GDPS Admin", "Log in to your GDPS account before sending commands.", "OK")->show();
            return;
        }

        bool needsLevel = commandNeedsLevelID(command);
        if (needsLevel && !level) {
            FLAlertLayer::create("GDPS Admin", "This command requires a level ID.", "OK")->show();
            return;
        }

        auto endpoint = Mod::get()->getSettingValue<std::string>("admin-endpoint");
        if (endpoint.empty()) {
            FLAlertLayer::create("GDPS Admin", "Configure the adminCommands.php endpoint in mod settings.", "OK")->show();
            return;
        }

        std::string body = "accountID=" + urlEncode(std::to_string(account->m_accountID)) +
            "&gjp2=" + urlEncode(account->m_GJP2) + "&command=" + urlEncode(command);
        if (needsLevel) body += "&levelID=" + urlEncode(std::to_string(level->m_levelID));

        auto request = web::WebRequest();
        request.header("Content-Type", "application/x-www-form-urlencoded");
        request.userAgent("GDPS-Utils/1.0");
        request.bodyString(body);

        async::spawn(request.post(endpoint), [](web::WebResponse response) {
            auto result = response.string().unwrapOr("");
            while (!result.empty() && std::isspace(static_cast<unsigned char>(result.back()))) result.pop_back();
            auto first = result.find_first_not_of(" \t\r\n");
            if (first != std::string::npos) result.erase(0, first);
            else result.clear();
            if (response.ok() && result == "1") {
                FLAlertLayer::create("GDPS Admin", "Command accepted by the server.", "OK")->show();
            } else {
                FLAlertLayer::create("GDPS Admin",
                    "The server rejected the command or the request failed. Response: " +
                    (result.empty() ? std::string("No response") : result), "OK")->show();
            }
        });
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


    class UsernameChangePopup : public Popup {
        GJGameLevel* m_level = nullptr;
        geode::TextInput* m_userInput = nullptr;
        geode::TextInput* m_newInput = nullptr;
    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(280.f, 190.f)) return false;
            m_level = level; this->setTitle("Change Username");
            m_userInput = geode::TextInput::create(210.f, "Current username");
            m_userInput->setPosition({140.f, 120.f}); m_mainLayer->addChild(m_userInput);
            m_newInput = geode::TextInput::create(210.f, "New username");
            m_newInput->setPosition({140.f, 78.f}); m_mainLayer->addChild(m_newInput);
            auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_mainLayer->addChild(menu);
            auto submit = CCMenuItemSpriteExtra::create(ButtonSprite::create("Submit", "bigFont.fnt", "GJ_button_01.png", .7f), this, menu_selector(UsernameChangePopup::onSubmit));
            submit->setPosition({140.f, 25.f}); menu->addChild(submit);
            return true;
        }
    public:
        static UsernameChangePopup* create(GJGameLevel* level) {
            auto ret = new UsernameChangePopup();
            if (ret && ret->init(level)) { ret->autorelease(); return ret; }
            CC_SAFE_DELETE(ret); return nullptr;
        }
        void onSubmit(CCObject*) {
            if (m_userInput->getString().empty() || m_newInput->getString().empty()) { FLAlertLayer::create("GDPS Admin", "Fill in both username fields.", "OK")->show(); return; }
            postCommand(m_level, "!changeusername " + m_userInput->getString() + " " + m_newInput->getString());
            this->onClose(nullptr);
        }
    };

    class PasswordChangePopup : public Popup {
        GJGameLevel* m_level = nullptr;
        geode::TextInput* m_userInput = nullptr;
        geode::TextInput* m_passwordInput = nullptr;
    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(280.f, 190.f)) return false;
            m_level = level; this->setTitle("Change Password");
            m_userInput = geode::TextInput::create(210.f, "Username");
            m_userInput->setPosition({140.f, 120.f}); m_mainLayer->addChild(m_userInput);
            m_passwordInput = geode::TextInput::create(210.f, "New password");
            m_passwordInput->setPosition({140.f, 78.f}); m_mainLayer->addChild(m_passwordInput);
            auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_mainLayer->addChild(menu);
            auto submit = CCMenuItemSpriteExtra::create(ButtonSprite::create("Submit", "bigFont.fnt", "GJ_button_01.png", .7f), this, menu_selector(PasswordChangePopup::onSubmit));
            submit->setPosition({140.f, 25.f}); menu->addChild(submit);
            return true;
        }
    public:
        static PasswordChangePopup* create(GJGameLevel* level) {
            auto ret = new PasswordChangePopup();
            if (ret && ret->init(level)) { ret->autorelease(); return ret; }
            CC_SAFE_DELETE(ret); return nullptr;
        }
        void onSubmit(CCObject*) {
            if (m_userInput->getString().empty() || m_passwordInput->getString().empty()) { FLAlertLayer::create("GDPS Admin", "Fill in both fields.", "OK")->show(); return; }
            postCommand(m_level, "!changepassword " + m_userInput->getString() + " " + m_passwordInput->getString());
            this->onClose(nullptr);
        }
    };

    class MappackPopup : public Popup {
        geode::TextInput* m_packName = nullptr;
        geode::TextInput* m_value = nullptr;
        geode::TextInput* m_level1 = nullptr;
        geode::TextInput* m_level2 = nullptr;
        geode::TextInput* m_level3 = nullptr;
        ButtonSprite* m_actionSprite = nullptr;
        ButtonSprite* m_difficultySprite = nullptr;
        size_t m_action = 0;
        size_t m_difficulty = 0;

        std::vector<std::string> m_actions = {
            "Add Pack", "Set Pack Levels", "Add Level", "Remove Level",
            "Set Difficulty", "Set Stars", "Set Coins", "Set Color",
            "Set Bar Color", "Rename Pack", "Remove Pack"
        };
        std::vector<std::string> m_difficulties = {
            "auto", "easy", "normal", "hard", "harder", "insane",
            "easy demon", "medium demon", "hard demon", "insane demon", "extreme demon"
        };

        static std::string quoted(std::string const& value) {
            return "\"" + value + "\"";
        }

        void refreshButtons() {
            m_actionSprite->setString(m_actions[m_action].c_str());
            m_difficultySprite->setString(("Difficulty: " + m_difficulties[m_difficulty]).c_str());
            m_difficultySprite->setVisible(m_action == 4);
        }

        std::string levelList() const {
            std::string ids;
            auto add = [&ids](std::string value) {
                if (value.empty()) return;
                if (!ids.empty()) ids += ",";
                ids += value;
            };
            add(m_level1->getString());
            add(m_level2->getString());
            add(m_level3->getString());
            return ids;
        }

    protected:
        bool init(GJGameLevel*) {
            if (!Popup::init(360.f, 310.f)) return false;
            this->setTitle("Manage Mappacks");

            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            m_mainLayer->addChild(menu);

            m_actionSprite = ButtonSprite::create("Add Pack", "bigFont.fnt", "GJ_button_05.png", .58f);
            auto action = CCMenuItemSpriteExtra::create(
                m_actionSprite, this, menu_selector(MappackPopup::onAction)
            );
            action->setPosition({180.f, 255.f});
            menu->addChild(action);

            m_packName = geode::TextInput::create(290.f, "Mappack name");
            m_packName->setPosition({180.f, 213.f});
            m_mainLayer->addChild(m_packName);

            m_value = geode::TextInput::create(290.f, "Value / new name / hex color");
            m_value->setPosition({180.f, 171.f});
            m_mainLayer->addChild(m_value);

            auto levelHint = CCLabelBMFont::create("Level IDs (up to 3; leave unused boxes empty)", "chatFont.fnt");
            levelHint->setPosition({180.f, 137.f});
            levelHint->setScale(.43f);
            m_mainLayer->addChild(levelHint);

            m_level1 = geode::TextInput::create(88.f, "Level 1");
            m_level1->setCommonFilter(geode::CommonFilter::Uint);
            m_level1->setNumericMode(true);
            m_level1->setPosition({75.f, 111.f});
            m_mainLayer->addChild(m_level1);

            m_level2 = geode::TextInput::create(88.f, "Level 2");
            m_level2->setCommonFilter(geode::CommonFilter::Uint);
            m_level2->setNumericMode(true);
            m_level2->setPosition({180.f, 111.f});
            m_mainLayer->addChild(m_level2);

            m_level3 = geode::TextInput::create(88.f, "Level 3");
            m_level3->setCommonFilter(geode::CommonFilter::Uint);
            m_level3->setNumericMode(true);
            m_level3->setPosition({285.f, 111.f});
            m_mainLayer->addChild(m_level3);

            m_difficultySprite = ButtonSprite::create("Difficulty: auto", "bigFont.fnt", "GJ_button_05.png", .52f);
            auto difficulty = CCMenuItemSpriteExtra::create(
                m_difficultySprite, this, menu_selector(MappackPopup::onDifficulty)
            );
            difficulty->setPosition({180.f, 73.f});
            menu->addChild(difficulty);

            auto submit = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Apply", "bigFont.fnt", "GJ_button_01.png", .7f),
                this, menu_selector(MappackPopup::onSubmit)
            );
            submit->setPosition({180.f, 30.f});
            menu->addChild(submit);

            refreshButtons();
            return true;
        }

    public:
        static MappackPopup* create(GJGameLevel* level) {
            auto ret = new MappackPopup();
            if (ret && ret->init(level)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onAction(CCObject*) {
            m_action = (m_action + 1) % m_actions.size();
            refreshButtons();
        }

        void onDifficulty(CCObject*) {
            m_difficulty = (m_difficulty + 1) % m_difficulties.size();
            refreshButtons();
        }

        void onSubmit(CCObject*) {
            auto name = m_packName->getString();
            auto value = m_value->getString();
            auto ids = levelList();
            if (name.empty()) {
                FLAlertLayer::create("Mappacks", "Enter the mappack name first.", "OK")->show();
                return;
            }

            std::string command;
            switch (m_action) {
                case 0: // Add Pack
                    if (ids.empty()) {
                        FLAlertLayer::create("Mappacks", "Enter at least one level ID.", "OK")->show();
                        return;
                    }
                    command = "!mappack add " + quoted(name) + " " + ids;
                    break;
                case 1: // Set Pack Levels
                    if (ids.empty()) {
                        FLAlertLayer::create("Mappacks", "Enter at least one level ID.", "OK")->show();
                        return;
                    }
                    command = "!mappack levels " + quoted(name) + " " + ids;
                    break;
                case 2: // Add Level
                    if (m_level1->getString().empty()) {
                        FLAlertLayer::create("Mappacks", "Enter a level ID in the first box.", "OK")->show();
                        return;
                    }
                    command = "!mappack addlevel " + quoted(name) + " " + m_level1->getString();
                    break;
                case 3: // Remove Level
                    if (m_level1->getString().empty()) {
                        FLAlertLayer::create("Mappacks", "Enter a level ID in the first box.", "OK")->show();
                        return;
                    }
                    command = "!mappack removelevel " + quoted(name) + " " + m_level1->getString();
                    break;
                case 4:
                    command = "!mappack difficulty " + quoted(name) + " " + m_difficulties[m_difficulty];
                    break;
                case 5:
                    if (value.empty()) break;
                    command = "!mappack stars " + quoted(name) + " " + value;
                    break;
                case 6:
                    if (value.empty()) break;
                    command = "!mappack coins " + quoted(name) + " " + value;
                    break;
                case 7:
                    if (value.empty()) break;
                    command = "!mappack color " + quoted(name) + " " + value;
                    break;
                case 8:
                    if (value.empty()) break;
                    command = "!mappack barcolor " + quoted(name) + " " + value;
                    break;
                case 9:
                    if (value.empty()) {
                        FLAlertLayer::create("Mappacks", "Enter the new mappack name in the value box.", "OK")->show();
                        return;
                    }
                    command = "!mappack rename " + quoted(name) + " " + quoted(value);
                    break;
                case 10:
                    command = "!mappack remove " + quoted(name);
                    break;
            }

            if (command.empty()) {
                FLAlertLayer::create("Mappacks", "Enter a value for this action.", "OK")->show();
                return;
            }
            // Mappack commands are server-wide and are sent without a levelID.
            postCommand(nullptr, command);
            this->onClose(nullptr);
        }
    };

    class AdminPopup : public Popup {
        GJGameLevel* m_level = nullptr;
        size_t m_role = 0;
        std::vector<std::string> m_roles = {"moderator", "eldermod", "leaderboardmod"};
        ButtonSprite* m_roleSprite = nullptr;
        geode::TextInput* m_usernameInput = nullptr;
        void refreshRole() { m_roleSprite->setString(("Role: " + m_roles[m_role]).c_str()); }
    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(300.f, 190.f)) return false;
            m_level = level; this->setTitle("GDPS Admin");
            auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_mainLayer->addChild(menu);
            m_roleSprite = ButtonSprite::create("Role: moderator", "bigFont.fnt", "GJ_button_05.png", .65f);
            auto role = CCMenuItemSpriteExtra::create(m_roleSprite, this, menu_selector(AdminPopup::onRole));
            role->setPosition({150.f, 145.f}); menu->addChild(role);
            m_usernameInput = geode::TextInput::create(210.f, "Username");
            m_usernameInput->setPosition({150.f, 105.f}); m_mainLayer->addChild(m_usernameInput);
            auto addMod = CCMenuItemSpriteExtra::create(ButtonSprite::create("Add Moderator", "bigFont.fnt", "GJ_button_01.png", .7f), this, menu_selector(AdminPopup::onAddMod));
            addMod->setPosition({150.f, 60.f}); menu->addChild(addMod);
            auto changeUser = CCMenuItemSpriteExtra::create(ButtonSprite::create("Change Username", "bigFont.fnt", "GJ_button_01.png", .65f), this, menu_selector(AdminPopup::onChangeUsername));
            changeUser->setPosition({150.f, 20.f}); menu->addChild(changeUser);
            auto changePass = CCMenuItemSpriteExtra::create(ButtonSprite::create("Change Password", "bigFont.fnt", "GJ_button_01.png", .65f), this, menu_selector(AdminPopup::onChangePassword));
            changePass->setPosition({150.f, -20.f}); menu->addChild(changePass);
            return true;
        }
    public:
        static AdminPopup* create(GJGameLevel* level) {
            auto ret = new AdminPopup();
            if (ret && ret->init(level)) { ret->autorelease(); return ret; }
            CC_SAFE_DELETE(ret); return nullptr;
        }
        void onRole(CCObject*) { m_role = (m_role + 1) % m_roles.size(); refreshRole(); }
        void onAddMod(CCObject*) {
            if (m_usernameInput->getString().empty()) { FLAlertLayer::create("GDPS Admin", "Enter a username.", "OK")->show(); return; }
            postCommand(m_level, "!addmod " + m_roles[m_role] + " " + m_usernameInput->getString());
            this->onClose(nullptr);
        }
        void onChangeUsername(CCObject*) { UsernameChangePopup::create(m_level)->show(); }
        void onChangePassword(CCObject*) { PasswordChangePopup::create(m_level)->show(); }
    };


    class SentLevelsPopup : public Popup {
        geode::TextInput* m_id = nullptr;
        CCNode* m_rows = nullptr;

        static std::string field(matjson::Value const& item, char const* key) {
            auto result = item.get(key);
            if (!result.isOk()) return "-";
            auto const& value = result.unwrap();
            if (value.isString()) return value.asString().unwrapOr("");
            if (value.isNumber()) return value.dump();
            return "-";
        }

        static CCSprite* makeIcon(char const* frame, float scale = 0.45f) {
            auto icon = CCSprite::createWithSpriteFrameName(frame);
            if (icon) icon->setScale(scale);
            return icon;
        }

        void clearRows() {
            if (m_rows) m_rows->removeAllChildrenWithCleanup(true);
        }

        void addSuggestion(matjson::Value const& item, int index) {
            auto username = field(item, "username");
            auto difficulty = field(item, "difficulty");
            auto stars = field(item, "stars");
            auto tier = field(item, "tier");
            auto status = field(item, "status");
            auto suggestionID = field(item, "suggestion_id");

            auto row = CCNode::create();
            row->setContentSize({320.f, 42.f});
            row->setPosition({0.f, 105.f - index * 45.f});
            m_rows->addChild(row);

            int diff = 0;
            auto d = difficulty;
            std::transform(d.begin(), d.end(), d.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            if (d == "easy") diff = 1;
            else if (d == "normal") diff = 2;
            else if (d == "hard") diff = 3;
            else if (d == "harder") diff = 4;
            else if (d == "insane") diff = 5;
            else if (d.find("demon") != std::string::npos) diff = 6;

            char difficultyFrame[64];
            std::snprintf(difficultyFrame, sizeof(difficultyFrame), "difficulty_%02d_btn_001.png", diff);
            auto difficultyIcon = makeIcon(difficultyFrame, .42f);
            if (difficultyIcon) {
                difficultyIcon->setPosition({18.f, 23.f});
                row->addChild(difficultyIcon);
            }

            // Tier is shown as text below; avoid unavailable tier sprite frames.

            auto starIcon = makeIcon("GJ_starsIcon_001.png", .35f);
            if (starIcon) {
                starIcon->setPosition({80.f, 23.f});
                row->addChild(starIcon);
            }

            auto label = CCLabelBMFont::create(
                (username + "  " + stars + "★  " + tier + "  [" + status + "]").c_str(),
                "chatFont.fnt"
            );
            label->setAnchorPoint({0.f, .5f});
            label->setPosition({98.f, 23.f});
            label->setScale(.38f);
            row->addChild(label);

            // The cancel endpoint identifies a send by suggestion_id.
            try {
                auto numericID = std::stoi(suggestionID);
                auto cancel = CCMenuItemSpriteExtra::create(
                    ButtonSprite::create("Dismiss", "bigFont.fnt", "GJ_button_06.png", .42f),
                    this,
                    menu_selector(SentLevelsPopup::onCancel)
                );
                cancel->setTag(numericID);
                auto cancelMenu = CCMenu::create();
                cancelMenu->setPosition({0.f, 0.f});
                cancel->setPosition({292.f, 23.f});
                cancelMenu->addChild(cancel);
                row->addChild(cancelMenu);
            } catch (...) {
                log::warn("Sent Levels: invalid suggestion_id '{}'", suggestionID);
            }
        }

    protected:
        bool init(GJGameLevel* level) {
            if (!Popup::init(360.f, 270.f)) return false;
            setTitle("Sent Levels");
            m_id = geode::TextInput::create(200.f, "Level ID");
            m_id->setCommonFilter(geode::CommonFilter::Uint);
            m_id->setNumericMode(true);
            m_id->setPosition({180.f, 215.f});
            if (level && level->m_levelID > 0) m_id->setString(std::to_string(level->m_levelID));
            m_mainLayer->addChild(m_id);

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);
            auto load = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Load Sends", "bigFont.fnt", "GJ_button_01.png", .7f),
                this, menu_selector(SentLevelsPopup::onLoad)
            );
            load->setPosition({180.f, 175.f});
            menu->addChild(load);

            m_rows = CCNode::create();
            m_rows->setPosition({20.f, 0.f});
            m_mainLayer->addChild(m_rows);

            auto dismissHint = CCLabelBMFont::create(
                "To dismiss a send, use Sent Levels on the GDPS website.",
                "chatFont.fnt"
            );
            dismissHint->setPosition({180.f, 17.f});
            dismissHint->setScale(.42f);
            m_mainLayer->addChild(dismissHint);
            return true;
        }

    public:
        static SentLevelsPopup* create(GJGameLevel* level) {
            auto ret = new SentLevelsPopup();
            if (ret && ret->init(level)) { ret->autorelease(); return ret; }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        void onCancel(CCObject* sender) {
            auto account = GJAccountManager::sharedState();
            if (!account || account->m_accountID <= 0 || account->m_GJP2.empty()) {
                FLAlertLayer::create("Sent Levels", "Log in to your GDPS account first.", "OK")->show();
                return;
            }
            auto id = m_id->getString();
            if (id.empty() || sender->getTag() <= 0) {
                FLAlertLayer::create("Sent Levels", "Missing level ID or suggestion ID.", "OK")->show();
                return;
            }

            auto endpoint = Mod::get()->getSettingValue<std::string>("admin-endpoint");
            auto at = endpoint.rfind("adminCommands.php");
            if (at == std::string::npos) {
                FLAlertLayer::create("Sent Levels", "The admin endpoint must end in adminCommands.php.", "OK")->show();
                return;
            }
            endpoint.replace(at, 17, "sent.php");

            std::string body = "levelID=" + urlEncode(id) +
                "&accountID=" + urlEncode(std::to_string(account->m_accountID)) +
                "&gjp2=" + urlEncode(account->m_GJP2) +
                "&format=json&cancel=" + urlEncode(std::to_string(sender->getTag()));

            auto request = web::WebRequest();
            request.header("Content-Type", "application/x-www-form-urlencoded");
            request.userAgent("GDPS-Utils/1.0");
            request.bodyString(body);

            async::spawn(request.post(endpoint), [self = Ref<SentLevelsPopup>(this)](web::WebResponse response) {
                if (!self) return;
                auto result = response.string().unwrapOr("");
                if (response.ok() && (result == "1" || result == "{\"success\":true}")) {
                    FLAlertLayer::create("Sent Levels", "Send dismissed.", "OK")->show();
                    self->onLoad(nullptr);
                } else {
                    FLAlertLayer::create("Sent Levels",
                        "Could not dismiss this send. Response: " +
                        (result.empty() ? std::string("No response") : result), "OK")->show();
                }
            });
        }

        void onLoad(CCObject*) {
            auto account = GJAccountManager::sharedState();
            if (!account || account->m_accountID <= 0 || account->m_GJP2.empty()) {
                FLAlertLayer::create("Sent Levels", "Log in to your GDPS account first.", "OK")->show();
                return;
            }
            auto id = m_id->getString();
            if (id.empty()) {
                FLAlertLayer::create("Sent Levels", "Enter a level ID.", "OK")->show();
                return;
            }
            auto endpoint = Mod::get()->getSettingValue<std::string>("admin-endpoint");
            auto at = endpoint.rfind("adminCommands.php");
            if (at == std::string::npos) {
                FLAlertLayer::create("Sent Levels", "The admin endpoint must end in adminCommands.php.", "OK")->show();
                return;
            }
            endpoint.replace(at, 17, "sent.php");
            std::string body = "levelID=" + urlEncode(id) +
                "&accountID=" + urlEncode(std::to_string(account->m_accountID)) +
                "&gjp2=" + urlEncode(account->m_GJP2) + "&format=json";
            auto request = web::WebRequest();
            request.header("Content-Type", "application/x-www-form-urlencoded");
            request.userAgent("GDPS-Utils/1.0");
            request.bodyString(body);
            clearRows();

            async::spawn(request.post(endpoint), [self = Ref<SentLevelsPopup>(this)](web::WebResponse response) {
                if (!self) return;
                auto raw = response.string().unwrapOr("");
                if (!response.ok()) {
                    FLAlertLayer::create("Sent Levels", raw == "-1" ? "Login failed or account is not staff (403)." : "Request failed. Check staff login and endpoint.", "OK")->show();
                    return;
                }
                auto parsed = matjson::parse(raw);
                if (!parsed.isOk()) {
                    FLAlertLayer::create("Sent Levels", "Invalid JSON response from sent.php.", "OK")->show();
                    return;
                }
                auto json = parsed.unwrap();
                auto listResult = json.get("suggestions");
                if (!listResult.isOk() || !listResult.unwrap().isArray() || listResult.unwrap().size() == 0) {
                    auto empty = CCLabelBMFont::create("No sends found.", "chatFont.fnt");
                    empty->setPosition({160.f, 110.f});
                    self->m_rows->addChild(empty);
                    return;
                }
                auto const& list = listResult.unwrap();
                int index = 0;
                for (auto const& item : list) {
                    if (index >= 4) break;
                    self->addSuggestion(item, index++);
                }
                if (list.size() > 4) {
                    auto more = CCLabelBMFont::create("More results available on sent.php", "chatFont.fnt");
                    more->setPosition({160.f, -72.f});
                    more->setScale(.45f);
                    self->m_rows->addChild(more);
                }
            });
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
            if (!Popup::init(280.f, 330.f)) return false;
            m_level = level;
            this->setTitle("Door Utils");
            auto size = m_mainLayer->getContentSize();

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            m_mainLayer->addChild(menu);

            auto rate = makeButton("Rate Level", menu_selector(DoorUtilsPopup::onRate));
            rate->setPosition({size.width / 2, size.height - 45.f});
            menu->addChild(rate);

            auto unrate = makeButton("Unrate Level", menu_selector(DoorUtilsPopup::onUnrate));
            unrate->setPosition({size.width / 2, size.height - 85.f});
            menu->addChild(unrate);

            auto copy = makeButton("Set Copy", menu_selector(DoorUtilsPopup::onCopy));
            copy->setPosition({size.width / 2, size.height - 125.f});
            menu->addChild(copy);

            auto daily = makeButton("Set as Daily", menu_selector(DoorUtilsPopup::onDaily));
            daily->setPosition({size.width / 2, size.height - 165.f});
            menu->addChild(daily);

            auto weekly = makeButton("Set as Weekly", menu_selector(DoorUtilsPopup::onWeekly));
            weekly->setPosition({size.width / 2, size.height - 205.f});
            menu->addChild(weekly);

            auto event = makeButton("Set as Event Level", menu_selector(DoorUtilsPopup::onEvent));
            event->setPosition({size.width / 2, size.height - 245.f});
            menu->addChild(event);

            auto sent = makeButton("View Sent Levels", menu_selector(DoorUtilsPopup::onSent));
            sent->setPosition({size.width / 2, size.height - 285.f});
            menu->addChild(sent);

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
        void onUnrate(CCObject*) {
            postCommand(m_level, "!unrate");
            this->onClose(nullptr);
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
        void onSent(CCObject*) {
            SentLevelsPopup::create(m_level)->show();
        }
    };
}

class $modify(DoorLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!config::isEnabled()) return true;

        auto icon = CCSprite::createWithSpriteFrameName("GJ_bigStar_001.png");
        if (icon) icon->setScale(2.0f);

        auto sprite = CircleButtonSprite::create(
            icon,
            CircleBaseColor::Pink,
            CircleBaseSize::Medium
        );
        sprite->setScale(0.95f);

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
        if (m_level && m_level->m_levelID == 1) {
            AdminPopup::create(m_level)->show();
            return;
        }
        DoorUtilsPopup::create(m_level)->show();
    }
};


class $modify(DoorLevelBrowserLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* object) {
        if (!LevelBrowserLayer::init(object)) return false;
        if (!config::isEnabled() || !object) return true;

        // The Map Packs browser uses the map-pack search type.
        if (object->m_searchType != SearchType::MapPack) return true;

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("door-gdps-mappacks-menu");

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Manage Mappacks", "bigFont.fnt", "GJ_button_01.png", .65f),
            this,
            menu_selector(DoorLevelBrowserLayer::onManageMappacks)
        );
        auto size = CCDirector::sharedDirector()->getWinSize();
        button->setPosition({size.width / 2.f, 34.f});
        menu->addChild(button);
        this->addChild(menu, 100);

        return true;
    }

    void onManageMappacks(CCObject*) {
        MappackPopup::create(nullptr)->show();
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

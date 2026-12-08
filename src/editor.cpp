#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>

#include "overrides.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <utility>

using namespace geode::prelude;

class EditLevelPopup : public geode::Popup {
protected:
    int m_levelID = 1;
    cml::UserOverride m_u;
    TextInput* m_name = nullptr;
    TextInput* m_desc = nullptr;
    TextInput* m_songId = nullptr;
    TextInput* m_stars = nullptr;
    CCMenu* m_menu = nullptr;
    CCMenuItemSpriteExtra* m_songTypeBtn = nullptr;
    CCMenuItemSpriteExtra* m_diffBtn = nullptr;

    static char const* songTypeName(int type) {
        return type == 1 ? "Official track" : type == 2 ? "Custom song ID" : "Keep current";
    }

    void setBtnText(CCMenuItemSpriteExtra* btn, std::string const& text) {
        if (auto spr = typeinfo_cast<ButtonSprite*>(btn->getNormalImage())) spr->setString(text.c_str());
    }

    CCMenuItemSpriteExtra* addButton(char const* text, SEL_MenuHandler callback, CCPoint pos, float width = 0.f) {
        auto spr = width > 0.f
            ? ButtonSprite::create(text, static_cast<int>(width), true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.7f)
            : ButtonSprite::create(text);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, callback);
        btn->setPosition(pos);
        m_menu->addChild(btn);
        return btn;
    }

    void addLabel(char const* text, CCPoint pos, float scale = 0.42f) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(scale);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(pos);
        m_mainLayer->addChild(label);
    }

    bool init(int levelID) {
        if (!Popup::init(430.f, 380.f)) return false;
        m_levelID = levelID;
        m_u = cml::getUser(levelID);
        this->setTitle(fmt::format("Main Level {}", levelID).c_str());

        auto size = m_mainLayer->getContentSize();
        m_menu = CCMenu::create();
        m_menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_menu);

        const float left = 24.f;
        const float right = size.width - 24.f;
        const float top = size.height - 52.f;

        // Level metadata section
        addLabel("LEVEL DETAILS", {left, top}, 0.36f);
        addLabel("Name", {left, top - 27.f});
        m_name = TextInput::create(285.f, "Leave empty to keep current name");
        m_name->setString(m_u.name);
        m_name->setPosition({left + 190.f, top - 52.f});
        m_mainLayer->addChild(m_name);

        addLabel("Description", {left, top - 83.f});
        m_desc = TextInput::create(365.f, "Description (stored only)");
        m_desc->setString(m_u.desc);
        m_desc->setPosition({size.width / 2.f, top - 108.f});
        m_mainLayer->addChild(m_desc);

        // Audio and rating section
        addLabel("AUDIO & RATING", {left, top - 143.f}, 0.36f);
        addLabel("Song", {left, top - 170.f});
        m_songTypeBtn = addButton(songTypeName(m_u.songType), menu_selector(EditLevelPopup::onSongType), {left + 92.f, top - 195.f}, 145.f);
        m_songId = TextInput::create(95.f, "ID");
        m_songId->setCommonFilter(CommonFilter::Uint);
        m_songId->setString(m_u.songId > 0 ? std::to_string(m_u.songId) : "");
        m_songId->setPosition({right - 48.f, top - 195.f});
        m_mainLayer->addChild(m_songId);

        addLabel("Difficulty", {left, top - 225.f});
        m_diffBtn = addButton(cml::kDiffNames[m_u.diff], menu_selector(EditLevelPopup::onDiff), {left + 105.f, top - 250.f}, 145.f);
        addLabel("Stars", {right - 105.f, top - 225.f});
        m_stars = TextInput::create(65.f, "#");
        m_stars->setCommonFilter(CommonFilter::Uint);
        m_stars->setString(m_u.stars >= 0 ? std::to_string(m_u.stars) : "");
        m_stars->setPosition({right - 35.f, top - 250.f});
        m_mainLayer->addChild(m_stars);

        // File actions are separate from metadata edits.
        addButton("Import .gdlvl", menu_selector(EditLevelPopup::onImport), {left + 48.f, 28.f}, 105.f);
        addButton("Save", menu_selector(EditLevelPopup::onSave), {left + 155.f, 28.f}, 72.f);
        addButton("Reload", menu_selector(EditLevelPopup::onReload), {left + 260.f, 28.f}, 90.f);
        addButton("Reset", menu_selector(EditLevelPopup::onReset), {right - 25.f, 28.f}, 72.f);
        return true;
    }

    void onSongType(CCObject*) {
        m_u.songType = (m_u.songType + 1) % 3;
        setBtnText(m_songTypeBtn, songTypeName(m_u.songType));
    }

    void onDiff(CCObject*) {
        m_u.diff = (m_u.diff + 1) % cml::kDiffCount;
        setBtnText(m_diffBtn, cml::kDiffNames[m_u.diff]);
    }

    static int toInt(std::string const& value, int fallback) {
        if (value.empty()) return fallback;
        try { return std::stoi(value); } catch (...) { return fallback; }
    }

    void readFields() {
        m_u.name = m_name->getString();
        m_u.desc = m_desc->getString();
        m_u.songId = toInt(m_songId->getString(), 0);
        m_u.stars = toInt(m_stars->getString(), -1);
        if (m_u.songType == 2 && m_u.songId <= 0) m_u.songType = 0;
    }

    void refreshScreen() {
        auto scene = LevelSelectLayer::scene(m_levelID - 1);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.25f, scene));
    }

    void onSave(CCObject*) {
        readFields();
        cml::saveUser(m_levelID, m_u);
        this->onClose(nullptr);
        refreshScreen();
    }

    void onReload(CCObject*) {
        readFields();
        cml::saveUser(m_levelID, m_u);
        cml::reloadFiles();
        this->onClose(nullptr);
        refreshScreen();
    }

    void onImport(CCObject*) {
        geode::utils::file::FilePickOptions options;
        options.filters.push_back({"Geometry Dash Level", {"gdlvl"}});
        const int targetLevel = m_levelID;

        geode::async::spawn(
            geode::utils::file::pick(geode::utils::file::PickMode::OpenFile, std::move(options)),
            [targetLevel](geode::utils::file::PickResult result) {
                if (result.isErr()) {
                    FLAlertLayer::create("Import failed", "Could not open the selected file.", "OK")->show();
                    return;
                }
                auto selected = result.unwrap();
                if (!selected) return;

                auto path = selected->string();
                auto extension = std::filesystem::path(path).extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                if (extension != ".gdlvl") {
                    FLAlertLayer::create("Wrong file", "Please select a .gdlvl file.", "OK")->show();
                    return;
                }

                if (!cml::importLevelFile(targetLevel, path)) {
                    FLAlertLayer::create("Invalid level", "That file could not be imported. Make sure it contains valid Geometry Dash level data.", "OK")->show();
                    return;
                }

                FLAlertLayer::create("Imported", fmt::format("The selected level was imported into main level {}.", targetLevel).c_str(), "OK")->show();
                auto scene = LevelSelectLayer::scene(targetLevel - 1);
                CCDirector::get()->replaceScene(CCTransitionFade::create(0.25f, scene));
            }
        );
    }

    void onReset(CCObject*) {
        cml::clearUser(m_levelID);
        FLAlertLayer::create("Reset", "Your metadata edits for this level were cleared.", "OK")->show();
        this->onClose(nullptr);
        refreshScreen();
    }

public:
    static EditLevelPopup* create(int levelID) {
        auto ret = new EditLevelPopup();
        if (ret->init(levelID)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(CMLLevelSelect, LevelSelectLayer) {
    bool init(int page) {
        page = std::clamp(page, 0, cml::getMaxLevels() - 1);
        if (!LevelSelectLayer::init(page)) return false;

        auto menu = CCMenu::create();
        auto btn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Edit level"), this,
                                                 menu_selector(CMLLevelSelect::onCMLEdit));
        menu->addChild(btn);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({win.width - 66.f, 24.f});
        this->addChild(menu, 100);
        return true;
    }

    void onCMLEdit(CCObject*) {
        int id = m_scrollLayer->m_page + 1;
        if (auto popup = EditLevelPopup::create(id)) popup->show();
    }
};

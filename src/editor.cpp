#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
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
    CCMenuItemSpriteExtra* m_fileBtn = nullptr;
    std::vector<std::string> m_levelFiles;
    size_t m_selectedFile = 0;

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
        auto win = CCDirector::get()->getWinSize();
        float responsiveScale = std::min({1.f, (win.width - 24.f) / 430.f, (win.height - 24.f) / 380.f});
        setScale(std::max(0.65f, responsiveScale));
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

        // Choose from files already in the mod save directory; no device picker is used.
        m_levelFiles = cml::getLevelFiles();
        m_fileBtn = addButton("No .gdlvl files found", menu_selector(EditLevelPopup::onNextFile), {left + 135.f, 48.f}, 200.f);
        updateFileButton();
        addButton("Open folder", menu_selector(EditLevelPopup::onOpenFolder), {right - 45.f, 48.f}, 90.f);
        addButton("Import selected", menu_selector(EditLevelPopup::onImport), {left + 58.f, 18.f}, 105.f);
        addButton("Save", menu_selector(EditLevelPopup::onSave), {left + 165.f, 18.f}, 72.f);
        addButton("Reload", menu_selector(EditLevelPopup::onReload), {right - 88.f, 18.f}, 78.f);
        addButton("Reset", menu_selector(EditLevelPopup::onReset), {right - 20.f, 18.f}, 68.f);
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

    void updateFileButton() {
        if (!m_fileBtn) return;
        if (m_levelFiles.empty()) {
            setBtnText(m_fileBtn, "No .gdlvl files found");
            m_fileBtn->setEnabled(false);
            return;
        }
        m_selectedFile %= m_levelFiles.size();
        auto filename = std::filesystem::path(m_levelFiles[m_selectedFile]).filename().string();
        if (filename.size() > 28) filename = filename.substr(0, 25) + "...";
        setBtnText(m_fileBtn, fmt::format("File: {}", filename));
        m_fileBtn->setEnabled(true);
    }

    void onNextFile(CCObject*) {
        if (m_levelFiles.empty()) return;
        m_selectedFile = (m_selectedFile + 1) % m_levelFiles.size();
        updateFileButton();
    }

    void onOpenFolder(CCObject*) {
        auto folder = Mod::get()->getSaveDir() / "levels";
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(folder.string()), ec);
        if (ec || !geode::utils::file::openFolder(folder)) {
            FLAlertLayer::create(
                "Open folder",
                fmt::format("Couldn't open the levels folder. Its location is:\\n{}", folder.string()).c_str(),
                "OK"
            )->show();
        }
    }

    void onImport(CCObject*) {
        if (m_levelFiles.empty()) {
            FLAlertLayer::create("No level files", "Put .gdlvl files in the mod's levels folder, then press Reload.", "OK")->show();
            return;
        }
        auto const path = m_levelFiles[m_selectedFile];
        if (!cml::importLevelFile(m_levelID, path)) {
            FLAlertLayer::create("Invalid level", "That file could not be imported. Make sure it contains valid Geometry Dash level data.", "OK")->show();
            return;
        }
        FLAlertLayer::create("Imported", fmt::format("Imported {} into main level {}.", std::filesystem::path(path).filename().string(), m_levelID).c_str(), "OK")->show();
        auto scene = LevelSelectLayer::scene(m_levelID - 1);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.25f, scene));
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

        // Remove the unused tail pages so navigation and page indicators really stop
        // at the configured count, rather than merely clamping the initial page.
        if (m_scrollLayer) {
            const int maxLevels = cml::getMaxLevels();
            while (m_scrollLayer->getTotalPages() > maxLevels) {
                m_scrollLayer->removePageWithNumber(m_scrollLayer->getTotalPages() - 1);
            }
            m_scrollLayer->quickUpdate();
        }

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

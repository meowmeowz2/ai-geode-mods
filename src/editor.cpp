#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include "overrides.hpp"

using namespace geode::prelude;

// In-game editor for one main level. Everything here is plain UI wiring; the actual
// overriding happens in main.cpp (cml::applyToLevel), which re-runs whenever the game
// asks for the level.
class EditLevelPopup : public geode::Popup {
protected:
    int m_levelID = 1;
    cml::UserOverride m_u;
    TextInput* m_name = nullptr;
    TextInput* m_desc = nullptr;
    TextInput* m_songId = nullptr;
    TextInput* m_stars = nullptr;
    CCMenu* m_menu = nullptr;   // our own menu, origin at the popup's bottom-left
    CCMenuItemSpriteExtra* m_songTypeBtn = nullptr;
    CCMenuItemSpriteExtra* m_diffBtn = nullptr;

    static char const* songTypeName(int t) {
        return t == 1 ? "Song: Official" : t == 2 ? "Song: Custom ID" : "Song: Keep";
    }

    void setBtnText(CCMenuItemSpriteExtra* btn, std::string const& text) {
        if (auto spr = typeinfo_cast<ButtonSprite*>(btn->getNormalImage())) spr->setString(text.c_str());
    }

    CCMenuItemSpriteExtra* addButton(char const* text, SEL_MenuHandler cb, CCPoint pos, float width = 0.f) {
        auto spr = width > 0.f ? ButtonSprite::create(text, (int)width, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.7f)
                               : ButtonSprite::create(text);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        btn->setPosition(pos);
        m_menu->addChild(btn);
        return btn;
    }

    void addLabel(char const* text, CCPoint pos) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.4f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition(pos);
        m_mainLayer->addChild(lbl);
    }

    bool init(int levelID) {
        if (!Popup::init(400.f, 290.f)) return false;
        m_levelID = levelID;
        m_u = cml::getUser(levelID);
        this->setTitle(fmt::format("Edit main level {}", levelID).c_str());

        auto size = m_mainLayer->getContentSize();
        m_menu = CCMenu::create();
        m_menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_menu);

        float left = 24.f, top = size.height - 56.f;

        addLabel("Name", {left, top + 12.f});
        m_name = TextInput::create(250.f, "(leave empty to keep)");
        m_name->setString(m_u.name);
        m_name->setPosition({left + 125.f, top - 10.f});
        m_mainLayer->addChild(m_name);

        addLabel("Description", {left, top - 38.f});
        m_desc = TextInput::create(350.f, "(shown here only; the game has no screen for it)");
        m_desc->setString(m_u.desc);
        m_desc->setPosition({left + 175.f, top - 60.f});
        m_mainLayer->addChild(m_desc);

        addLabel("Song", {left, top - 88.f});
        m_songTypeBtn = addButton(songTypeName(m_u.songType), menu_selector(EditLevelPopup::onSongType),
                                  {left + 80.f, top - 112.f});
        m_songId = TextInput::create(110.f, "song ID");
        m_songId->setCommonFilter(CommonFilter::Uint);
        m_songId->setString(m_u.songId > 0 ? std::to_string(m_u.songId) : "");
        m_songId->setPosition({left + 270.f, top - 112.f});
        m_mainLayer->addChild(m_songId);

        addLabel("Difficulty face", {left, top - 142.f});
        m_diffBtn = addButton(cml::kDiffNames[m_u.diff], menu_selector(EditLevelPopup::onDiff),
                              {left + 80.f, top - 166.f});
        addLabel("Stars", {left + 200.f, top - 142.f});
        m_stars = TextInput::create(80.f, "stars");
        m_stars->setCommonFilter(CommonFilter::Uint);
        m_stars->setString(m_u.stars >= 0 ? std::to_string(m_u.stars) : "");
        m_stars->setPosition({left + 250.f, top - 166.f});
        m_mainLayer->addChild(m_stars);

        float cx = size.width / 2.f;
        addButton("Save", menu_selector(EditLevelPopup::onSave), {cx - 110.f, 30.f});
        addButton("Reload files", menu_selector(EditLevelPopup::onReload), {cx, 30.f});
        addButton("Reset", menu_selector(EditLevelPopup::onReset), {cx + 110.f, 30.f});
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

    static int toInt(std::string const& s, int fallback) {
        if (s.empty()) return fallback;
        try { return std::stoi(s); } catch (...) { return fallback; }
    }

    void readFields() {
        m_u.name = m_name->getString();
        m_u.desc = m_desc->getString();
        m_u.songId = toInt(m_songId->getString(), 0);
        m_u.stars = toInt(m_stars->getString(), -1);
        if (m_u.songType != 0 && m_u.songId <= 0 && m_u.songType == 2) m_u.songType = 0; // custom needs an ID
    }

    // Rebuild the level select screen on the same page so the new data is shown.
    void refreshScreen() {
        auto scene = LevelSelectLayer::scene(m_levelID - 1);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.3f, scene));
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
        cml::reloadFiles();   // picks up changed / new levels/<id>.gdlvl files
        this->onClose(nullptr);
        refreshScreen();
    }

    void onReset(CCObject*) {
        cml::clearUser(m_levelID);
        FLAlertLayer::create("Reset", "Your edits for this level were cleared. Fields the game already changed return to normal after a restart.", "OK")->show();
        this->onClose(nullptr);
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
        if (!LevelSelectLayer::init(page)) return false;

        auto menu = CCMenu::create();
        auto btn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Edit level"), this,
                                                 menu_selector(CMLLevelSelect::onCMLEdit));
        menu->addChild(btn);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({win.width - 60.f, 22.f});
        this->addChild(menu, 100);
        return true;
    }

    void onCMLEdit(CCObject*) {
        int id = m_scrollLayer->m_page + 1;   // page 0 = level 1
        if (auto p = EditLevelPopup::create(id)) p->show();
    }
};

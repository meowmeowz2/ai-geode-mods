#include <Geode/Geode.hpp>

using namespace geode::prelude;

// First GDOS prototype: a compact desktop-style launcher popup.
class GDOSDesktop : public geode::Popup<> {
protected:
    bool init() override {
        if (!Popup::init(360.f, 220.f)) return false;

        this->setTitle("GDOS Desktop");

        auto winSize = this->getContentSize();

        auto subtitle = CCLabelBMFont::create("GEOMETRY DASH OPERATING SYSTEM", "goldFont.fnt");
        subtitle->setScale(.42f);
        subtitle->setPosition({winSize.width / 2.f, winSize.height - 48.f});
        this->addChild(subtitle);

        // Desktop panel
        auto panel = CCScale9Sprite::create("square02_001.png");
        panel->setColor({30, 34, 48});
        panel->setOpacity(210);
        panel->setContentSize({winSize.width - 34.f, 118.f});
        panel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 13.f});
        this->addChild(panel);

        const char* apps[] = {"Explorer", "Mod Manager", "Terminal", "Settings"};
        const float xPositions[] = {62.f, 140.f, 220.f, 298.f};

        for (int i = 0; i < 4; ++i) {
            auto icon = CCLabelBMFont::create("[ ]", "bigFont.fnt");
            icon->setScale(.72f);
            icon->setPosition({xPositions[i], winSize.height / 2.f + 13.f});
            this->addChild(icon);

            auto label = CCLabelBMFont::create(apps[i], "bigFont.fnt");
            label->setScale(.34f);
            label->setPosition({xPositions[i], winSize.height / 2.f - 17.f});
            this->addChild(label);
        }

        auto taskbar = CCScale9Sprite::create("square02_001.png");
        taskbar->setColor({15, 18, 26});
        taskbar->setOpacity(230);
        taskbar->setContentSize({winSize.width - 34.f, 22.f});
        taskbar->setPosition({winSize.width / 2.f, 24.f});
        this->addChild(taskbar);

        auto start = CCLabelBMFont::create("GDOS  |  Desktop  |  v0.1", "bigFont.fnt");
        start->setScale(.38f);
        start->setPosition(taskbar->getPosition());
        this->addChild(start);

        return true;
    }

public:
    static GDOSDesktop* create() {
        auto ret = new GDOSDesktop();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

$modify(GDOSMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto label = CCLabelBMFont::create("GDOS", "bigFont.fnt");
        label->setScale(.55f);

        auto button = CCMenuItemLabel::create(
            label,
            this,
            menu_selector(GDOSMenuLayer::onOpenGDOS)
        );
        button->setID("gdos-desktop-button");

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition({0.f, 0.f});

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        button->setPosition({winSize.width - 42.f, 32.f});
        this->addChild(menu, 100);

        return true;
    }

    void onOpenGDOS(CCObject*) {
        GDOSDesktop::create()->show();
    }
};

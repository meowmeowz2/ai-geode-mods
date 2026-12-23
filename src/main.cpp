#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace {
    constexpr char SAVE_KEY[] = "cube-clicker-count";

    class CubeClickerLayer final : public CCLayer {
        CCLabelBMFont* m_countLabel = nullptr;
        uint64_t m_clicks = 0;

        void updateCount() {
            if (m_countLabel) {
                m_countLabel->setString(fmt::format("{}", m_clicks).c_str());
            }
            Mod::get()->setSavedValue<uint64_t>(SAVE_KEY, m_clicks);
        }

        void onClick(CCObject*) {
            ++m_clicks;
            updateCount();
        }

        void onBack(CCObject*) {
            CCDirector::get()->popScene();
        }

    public:
        static CubeClickerLayer* create() {
            auto ret = new CubeClickerLayer();
            if (ret && ret->init()) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            m_clicks = Mod::get()->getSavedValue<uint64_t>(SAVE_KEY, 0);
            auto winSize = CCDirector::get()->getWinSize();

            // A new full-screen layer, not a popup.
            this->setID("cube-clicker-layer");
            this->setTouchEnabled(true);

            auto title = CCLabelBMFont::create("CUBE CLICKER", "bigFont.fnt");
            title->setPosition({winSize.width / 2, winSize.height - 45});
            title->setScale(0.7f);
            this->addChild(title);

            m_countLabel = CCLabelBMFont::create("0", "bigFont.fnt");
            m_countLabel->setPosition({winSize.width / 2, winSize.height * 0.70f});
            m_countLabel->setScale(0.8f);
            this->addChild(m_countLabel);
            updateCount();

            auto hint = CCLabelBMFont::create("CLICKS", "goldFont.fnt");
            hint->setPosition({winSize.width / 2, winSize.height * 0.63f});
            hint->setScale(0.55f);
            this->addChild(hint);

            // Use the game's cube sprite as the clickable target.
            auto cubeSprite = CCSprite::createWithSpriteFrameName("player_001.png");
            if (!cubeSprite) {
                cubeSprite = CCLabelBMFont::create("CUBE", "bigFont.fnt");
            }
            cubeSprite->setScale(2.0f);
            auto cubeButton = CCMenuItemSpriteExtra::create(
                cubeSprite,
                this,
                menu_selector(CubeClickerLayer::onClick)
            );
            cubeButton->setPosition({winSize.width / 2, winSize.height * 0.43f});

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            menu->addChild(cubeButton);
            this->addChild(menu);

            auto tapText = CCLabelBMFont::create("TAP YOUR CUBE TO +1", "goldFont.fnt");
            tapText->setPosition({winSize.width / 2, winSize.height * 0.28f});
            tapText->setScale(0.5f);
            this->addChild(tapText);

            auto backLabel = CCLabelBMFont::create("BACK", "bigFont.fnt");
            backLabel->setScale(0.45f);
            auto backButton = CCMenuItemSpriteExtra::create(
                backLabel,
                this,
                menu_selector(CubeClickerLayer::onBack)
            );
            backButton->setPosition({45, 30});
            menu->addChild(backButton);

            return true;
        }
    };
}

$modify(CubeClickerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto label = CCLabelBMFont::create("CUBE CLICKER", "goldFont.fnt");
        label->setScale(0.45f);
        auto button = CCMenuItemSpriteExtra::create(
            label,
            [](CCObject*) {
                auto scene = CCScene::create();
                scene->addChild(CubeClickerLayer::create());
                CCDirector::get()->pushScene(CCTransitionFade::create(0.25f, scene));
            }
        );

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        auto winSize = CCDirector::get()->getWinSize();
        button->setPosition({winSize.width - 85, 35});
        menu->addChild(button);
        this->addChild(menu, 100);
        return true;
    }
};

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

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

            setID("cube-clicker-layer");

            // Dark blue background with a teal accent band.
            auto background = CCLayerColor::create({20, 28, 58, 255});
            background->setContentSize(winSize);
            addChild(background, -10);
            auto accent = CCLayerColor::create({25, 70, 105, 90});
            accent->setContentSize({winSize.width, winSize.height * 0.34f});
            accent->setPosition({0, winSize.height * 0.33f});
            addChild(accent, -9);

            auto title = CCLabelBMFont::create("CUBE CLICKER", "bigFont.fnt");
            title->setPosition({winSize.width / 2, winSize.height - 45});
            title->setScale(0.7f);
            addChild(title);

            m_countLabel = CCLabelBMFont::create("0", "bigFont.fnt");
            m_countLabel->setPosition({winSize.width / 2, winSize.height * 0.70f});
            m_countLabel->setScale(0.8f);
            addChild(m_countLabel);
            updateCount();

            auto hint = CCLabelBMFont::create("CLICKS", "goldFont.fnt");
            hint->setPosition({winSize.width / 2, winSize.height * 0.63f});
            hint->setScale(0.55f);
            addChild(hint);

            // Render the currently selected cube with the player colors.
            auto gm = GameManager::sharedState();
            auto playerIcon = SimplePlayer::create(1);
            playerIcon->updatePlayerFrame(gm->m_playerFrame, IconType::Cube);
            playerIcon->setColor(gm->colorForIdx(gm->m_playerColor));
            playerIcon->setSecondColor(gm->colorForIdx(gm->m_playerColor2));
            CCNode* cubeSprite = playerIcon;
            cubeSprite->setScale(2.0f);
            auto cubeButton = CCMenuItemSpriteExtra::create(
                cubeSprite, this, menu_selector(CubeClickerLayer::onClick)
            );
            cubeButton->setPosition({winSize.width / 2, winSize.height * 0.43f});
            cubeButton->setContentSize({90, 90});

            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            menu->addChild(cubeButton);
            addChild(menu);

            auto tapText = CCLabelBMFont::create("TAP YOUR CUBE TO +1", "goldFont.fnt");
            tapText->setPosition({winSize.width / 2, winSize.height * 0.28f});
            tapText->setScale(0.5f);
            addChild(tapText);

            auto backLabel = CCLabelBMFont::create("BACK", "bigFont.fnt");
            backLabel->setScale(0.45f);
            auto backButton = CCMenuItemSpriteExtra::create(
                backLabel, this, menu_selector(CubeClickerLayer::onBack)
            );
            backButton->setPosition({45, 30});
            menu->addChild(backButton);

            return true;
        }
    };
}

class $modify(CubeClickerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto label = CCLabelBMFont::create("CUBE CLICKER", "goldFont.fnt");
        label->setScale(0.45f);
        auto button = CCMenuItemSpriteExtra::create(
            label, this, menu_selector(CubeClickerMenuLayer::onCubeClick)
        );

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        auto winSize = CCDirector::get()->getWinSize();
        button->setPosition({winSize.width - 85, 35});
        menu->addChild(button);
        addChild(menu, 100);
        return true;
    }

    void onCubeClick(CCObject*) {
        auto scene = CCScene::create();
        scene->addChild(CubeClickerLayer::create());
        CCDirector::get()->pushScene(CCTransitionFade::create(0.25f, scene));
    }
};

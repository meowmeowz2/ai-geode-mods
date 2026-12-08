#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <cctype>
#include <algorithm>
#include <Geode/utils/file.hpp>
#include <kx_.custom-emotes-api/CustomEmotes.hpp>

using namespace geode::prelude;
using namespace CustomEmotes;

namespace {
    CustomEmotesContainer* g_container = nullptr;
    constexpr char const* SAVE_FOLDER = "emotes";

    std::string makeEmoteName(std::string name) {
        auto dot = name.find_last_of('.');
        if (dot != std::string::npos) name.erase(dot);
        std::string out;
        bool lastUnderscore = false;
        for (unsigned char c : name) {
            if (std::isalnum(c)) {
                out.push_back(static_cast<char>(std::tolower(c)));
                lastUnderscore = false;
            } else if (!out.empty() && !lastUnderscore) {
                out.push_back('_');
                lastUnderscore = true;
            }
        }
        while (!out.empty() && out.back() == '_') out.pop_back();
        return out.empty() ? "custom_emote" : out;
    }

    bool isPng(asp::fs::Path const& path) {
        auto extension = path.extension();
        if (!extension) return false;

        std::string ext(*extension);
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        // Geode's Path::extension() may return "png" without the leading dot.
        if (!ext.empty() && ext.front() == '.') ext.erase(ext.begin());
        return ext == "png";
    }

    std::string getFilename(asp::fs::Path const& path) {
        auto filename = path.filename();
        return filename ? filename->string() : "custom_emote.png";
    }

    void registerImage(asp::fs::Path const& path) {
        if (!g_container || g_container->IsFull()) {
            log::warn("Custom emote limit reached.");
            return;
        }

        CustomEmoteOptions options;
        options.scale = 0.8f;

        auto name = makeEmoteName(getFilename(path));
        auto result = g_container->NewEmoteFromImage(path.string(), name, options);
        if (result.isErr()) {
            log::warn("Could not register emote '{}': {}", name, result.unwrapErr());
        } else {
            log::info("Registered custom emote '{}'.", name);
        }
    }

    void loadSavedEmotes() {
        auto folder = Mod::get()->getSaveDir() / SAVE_FOLDER;
        auto made = file::createDirectoryAll(folder);
        if (made.isErr()) {
            log::error("Could not create emote folder: {}", made.unwrapErr());
            return;
        }

        auto files = file::readDirectory(folder);
        if (files.isErr()) {
            log::warn("Could not read emote folder: {}", files.unwrapErr());
            return;
        }

        for (auto const& path : files.unwrap()) {
            if (isPng(path)) registerImage(path);
        }
    }

    void openMaker() {
#ifdef GEODE_IS_ANDROID
        auto folder = Mod::get()->getSaveDir() / SAVE_FOLDER;
        auto made = file::createDirectoryAll(folder);
        if (made.isErr()) {
            FLAlertLayer::create("Custom Emote Maker", "Could not create the emote folder.", "Close")->show();
            return;
        }

        FLAlertLayer::create(
            "Custom Emote Maker",
            fmt::format(
                "Put PNG files in this folder, then restart Geometry Dash to register them:\n\n{}\n\nEach PNG is imported using its filename as the emote name. Maximum: 150 emotes.",
                folder.string()
            ),
            "Close"
        )->show();
#else
        file::FilePickOptions options;
        options.filters.push_back({ "PNG images", { ".png" } });
        async::spawn(file::pick(file::PickMode::OpenFile, options), [](file::PickResult result) {
            if (result.isErr()) {
                FLAlertLayer::create("Emote Maker", "The file picker failed.", "OK")->show();
                return;
            }
            auto selected = result.unwrap();
            if (!selected) return;

            auto folder = Mod::get()->getSaveDir() / SAVE_FOLDER;
            auto made = file::createDirectoryAll(folder);
            if (made.isErr()) {
                FLAlertLayer::create("Emote Maker", "Could not create the emote folder.", "OK")->show();
                return;
            }

            auto source = *selected;
            if (!isPng(source)) {
                FLAlertLayer::create("Emote Maker", "Please select a PNG image.", "OK")->show();
                return;
            }

            auto bytes = file::readBinary(source);
            if (bytes.isErr()) {
                FLAlertLayer::create("Emote Maker", "Could not read that image.", "OK")->show();
                return;
            }

            auto sourceFilename = source.filename();
            if (!sourceFilename) {
                FLAlertLayer::create("Emote Maker", "Could not determine the selected image's filename.", "OK")->show();
                return;
            }

            auto destination = folder / *sourceFilename;
            auto written = file::writeBinary(destination, bytes.unwrap());
            if (written.isErr()) {
                FLAlertLayer::create("Emote Maker", "Could not copy the image into the mod's save folder.", "OK")->show();
                return;
            }

            registerImage(destination);
            FLAlertLayer::create(
                "Emote Maker",
                fmt::format("Imported '{}'. It should now appear in the custom emotes section.", makeEmoteName(getFilename(source))),
                "OK"
            )->show();
        });
#endif
    }
}

$on_mod(Loaded) {
    auto created = CustomEmotesContainer::create("My Custom Emotes");
    if (created.isErr()) {
        log::error("Could not create custom emote container: {}", created.unwrapErr());
        return;
    }
    g_container = created.unwrap();
    loadSavedEmotes();
}

class $modify(EmoteMakerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});

        auto buttonSprite = ButtonSprite::create("Emote Maker", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto button = CCMenuItemSpriteExtra::create(
            buttonSprite,
            this,
            menu_selector(EmoteMakerMenuLayer::onOpenEmoteMaker)
        );
        button->setPosition({ CCDirector::sharedDirector()->getWinSize().width / 2.f, 28.f });
        menu->addChild(button);
        this->addChild(menu, 100);
        return true;
    }

    void onOpenEmoteMaker(CCObject*) {
        openMaker();
    }
};

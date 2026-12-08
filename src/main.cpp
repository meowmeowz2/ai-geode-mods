#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/file.hpp>
#include <kx_.custom-emotes-api/CustomEmotes.hpp>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

using namespace geode::prelude;
using namespace CustomEmotes;

namespace {
    constexpr char const* SAVE_FOLDER = "emotes";

    struct EmoteGroup {
        std::string name;
        asp::fs::Path folder;
        CustomEmotesContainer* container = nullptr;
    };

    std::vector<EmoteGroup> g_groups;
    std::string g_selectedGroup = "default";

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
        if (!ext.empty() && ext.front() == '.') ext.erase(ext.begin());
        return ext == "png";
    }

    std::string getFilename(asp::fs::Path const& path) {
        auto filename = path.filename();
        return filename ? filename->string() : "custom_emote.png";
    }

    asp::fs::Path getRootFolder() {
        return Mod::get()->getSaveDir() / SAVE_FOLDER;
    }

    EmoteGroup* findGroup(std::string const& name) {
        for (auto& group : g_groups) {
            if (group.name == name) return &group;
        }
        return nullptr;
    }

    bool registerImage(EmoteGroup& group, asp::fs::Path const& path, std::string* error = nullptr) {
        if (!group.container || group.container->IsFull()) {
            if (error) *error = "This group has reached the 150-emote limit.";
            return false;
        }

        CustomEmoteOptions options;
        options.scale = 0.8f;

        auto name = makeEmoteName(getFilename(path));
        auto result = group.container->NewEmoteFromImage(path.string(), name, options);
        if (result.isErr()) {
            auto reason = result.unwrapErr();
            log::warn("Could not register emote '{}': {}", name, reason);
            if (error) *error = fmt::format("Could not add '{}': {}", name, reason);
            return false;
        }

        log::info("Registered custom emote '{}' in group '{}'.", name, group.name);
        return true;
    }

    EmoteGroup* createGroup(std::string const& rawName) {
        auto name = makeEmoteName(rawName);
        if (auto* existing = findGroup(name)) return existing;

        auto folder = getRootFolder() / name;
        auto made = file::createDirectoryAll(folder);
        if (made.isErr()) {
            log::error("Could not create group folder '{}': {}", name, made.unwrapErr());
            return nullptr;
        }

        auto created = CustomEmotesContainer::create(name);
        if (created.isErr()) {
            log::error("Could not create emote group '{}': {}", name, created.unwrapErr());
            return nullptr;
        }

        g_groups.push_back({ name, folder, created.unwrap() });
        return &g_groups.back();
    }

    void registerFolderContents(EmoteGroup& group) {
        auto files = file::readDirectory(group.folder);
        if (files.isErr()) {
            log::warn("Could not read emote group '{}': {}", group.name, files.unwrapErr());
            return;
        }

        for (auto const& path : files.unwrap()) {
            if (isPng(path)) {
                registerImage(group, path);
            }
        }
    }

    void loadSavedEmotes() {
        auto root = getRootFolder();
        auto made = file::createDirectoryAll(root);
        if (made.isErr()) {
            log::error("Could not create emote folder: {}", made.unwrapErr());
            return;
        }

        auto* defaultGroup = createGroup("default");
        if (!defaultGroup) return;

        // Load files saved by older versions directly in /emotes.
        auto rootFiles = file::readDirectory(root);
        if (rootFiles.isOk()) {
            for (auto const& path : rootFiles.unwrap()) {
                if (isPng(path)) registerImage(*defaultGroup, path);
            }
        }

        // Load each group directory as its own section in the emote picker.
        std::error_code ec;
        for (std::filesystem::directory_iterator it(root.string(), ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_directory(ec)) continue;
            auto folderName = it->path().filename().string();
            if (folderName == "default") continue;

            auto* group = createGroup(folderName);
            if (group) registerFolderContents(*group);
        }

        // Creating more groups can reallocate g_groups, so reacquire this pointer.
        if (auto* loadedDefault = findGroup("default")) {
            registerFolderContents(*loadedDefault);
        }
    }

    void deletePngsInFolder(asp::fs::Path const& folder) {
        auto files = file::readDirectory(folder);
        if (files.isErr()) return;

        for (auto const& path : files.unwrap()) {
            if (!isPng(path)) continue;
            std::error_code ec;
            std::filesystem::remove(path.string(), ec);
        }
    }
}

class EmoteEditorPopup : public geode::Popup {
protected:
    TextInput* m_groupInput = nullptr;
    TextInput* m_emoteInput = nullptr;
    TextInput* m_newNameInput = nullptr;
    CCLabelBMFont* m_groupLabel = nullptr;
    CCLabelBMFont* m_emoteLabel = nullptr;
    CCLabelBMFont* m_helpLabel = nullptr;

    void buildUI() {
        this->setTitle("Custom Emote Manager");

        auto size = m_mainLayer->getContentSize();

        auto groupTitle = CCLabelBMFont::create("Group name", "goldFont.fnt");
        groupTitle->setScale(0.55f);
        groupTitle->setPosition({ size.width / 2.f, size.height - 48.f });
        m_mainLayer->addChild(groupTitle);

        m_groupInput = TextInput::create(210.f, "Enter group name", "bigFont.fnt");
        m_groupInput->setMaxCharCount(32);
        m_groupInput->setPosition({ size.width / 2.f, size.height - 76.f });
        m_mainLayer->addChild(m_groupInput);

        auto emoteTitle = CCLabelBMFont::create("Current emote name", "goldFont.fnt");
        emoteTitle->setScale(0.52f);
        emoteTitle->setPosition({ size.width / 2.f, size.height - 108.f });
        m_mainLayer->addChild(emoteTitle);

        m_emoteInput = TextInput::create(210.f, "Example: happy_cat", "bigFont.fnt");
        m_emoteInput->setMaxCharCount(48);
        m_emoteInput->setPosition({ size.width / 2.f, size.height - 132.f });
        m_mainLayer->addChild(m_emoteInput);

        auto newNameTitle = CCLabelBMFont::create("New name (for rename)", "goldFont.fnt");
        newNameTitle->setScale(0.52f);
        newNameTitle->setPosition({ size.width / 2.f, size.height - 158.f });
        m_mainLayer->addChild(newNameTitle);

        m_newNameInput = TextInput::create(210.f, "Enter new emote name", "bigFont.fnt");
        m_newNameInput->setMaxCharCount(48);
        m_newNameInput->setPosition({ size.width / 2.f, size.height - 181.f });
        m_mainLayer->addChild(m_newNameInput);

        m_groupLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_groupLabel->setScale(0.48f);
        m_groupLabel->setPosition({ size.width / 2.f, size.height - 205.f });
        m_mainLayer->addChild(m_groupLabel);

        m_emoteLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_emoteLabel->setScale(0.43f);
        m_emoteLabel->setPosition({ size.width / 2.f, size.height - 225.f });
        m_mainLayer->addChild(m_emoteLabel);

        m_helpLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_helpLabel->setScale(0.42f);
        m_helpLabel->setPosition({ size.width / 2.f, 16.f });
        m_mainLayer->addChild(m_helpLabel);

        auto makeButton = [this](char const* title, SEL_MenuHandler callback, CCPoint position) {
            auto sprite = ButtonSprite::create(title, "goldFont.fnt", "GJ_button_01.png", 0.55f);
            auto button = CCMenuItemSpriteExtra::create(sprite, this, callback);
            button->setPosition(position);
            m_buttonMenu->addChild(button);
        };

        makeButton("Use / Create", menu_selector(EmoteEditorPopup::onUseGroup), { 85.f, 83.f });
        makeButton("Import PNG", menu_selector(EmoteEditorPopup::onImport), { 265.f, 83.f });
        makeButton("Rename Emote", menu_selector(EmoteEditorPopup::onRenameEmote), { 85.f, 48.f });
        makeButton("Delete Emote", menu_selector(EmoteEditorPopup::onDeleteEmote), { 265.f, 48.f });
        makeButton("Delete Group", menu_selector(EmoteEditorPopup::onDeleteGroup), { 175.f, 18.f });

        this->refreshInfo();
    }

    void refreshInfo() {
        auto* group = findGroup(g_selectedGroup);
        if (!group) return;

        m_groupLabel->setString(fmt::format("Active group: {}", group->name).c_str());

        std::string groups = "Groups: ";
        for (size_t i = 0; i < g_groups.size(); ++i) {
            if (i) groups += ", ";
            groups += g_groups[i].name;
        }
        std::string emotes = "Emotes: ";
        auto files = file::readDirectory(group->folder);
        bool firstEmote = true;
        if (files.isOk()) {
            for (auto const& path : files.unwrap()) {
                if (!isPng(path)) continue;
                if (!firstEmote) emotes += ", ";
                emotes += makeEmoteName(getFilename(path));
                firstEmote = false;
            }
        }
        if (group->name == "default") {
            auto rootFiles = file::readDirectory(getRootFolder());
            if (rootFiles.isOk()) {
                for (auto const& path : rootFiles.unwrap()) {
                    if (!isPng(path)) continue;
                    if (!firstEmote) emotes += ", ";
                    emotes += makeEmoteName(getFilename(path));
                    firstEmote = false;
                }
            }
        }
        if (firstEmote) emotes += "(none yet)";
        if (emotes.size() > 150) emotes = emotes.substr(0, 147) + "...";
        m_emoteLabel->setString(fmt::format("{} | {}", groups, emotes).c_str());

#ifdef GEODE_IS_ANDROID
        m_helpLabel->setString(fmt::format("Place PNGs in:\n{}", group->folder.string()).c_str());
#else
        m_helpLabel->setString("Import opens a PNG picker. Names come from filenames.");
#endif
    }

    void onUseGroup(CCObject*) {
        auto rawName = m_groupInput->getString();
        if (rawName.empty()) {
            Notification::create("Enter a group name first.", NotificationIcon::Error)->show();
            return;
        }

        auto name = makeEmoteName(rawName);
        auto* group = createGroup(name);
        if (!group) {
            Notification::create("Could not create that group.", NotificationIcon::Error)->show();
            return;
        }

        g_selectedGroup = group->name;
        this->refreshInfo();
        Notification::create(fmt::format("Selected group: {}", group->name), NotificationIcon::Success)->show();
    }

    void onImport(CCObject*) {
#ifdef GEODE_IS_ANDROID
        auto* group = findGroup(g_selectedGroup);
        if (!group) return;
        FLAlertLayer::create(
            "Import PNG",
            fmt::format("Copy PNG files into this folder, then restart Geometry Dash:\n\n{}", group->folder.string()),
            "OK"
        )->show();
#else
        auto selectedGroup = g_selectedGroup;
        file::FilePickOptions options;
        options.filters.push_back({ "PNG images", { ".png" } });

        async::spawn(file::pick(file::PickMode::OpenFile, options), [selectedGroup](file::PickResult result) {
            if (result.isErr()) {
                FLAlertLayer::create("Emote Manager", "The file picker failed.", "OK")->show();
                return;
            }

            auto selected = result.unwrap();
            if (!selected) return;

            auto* group = findGroup(selectedGroup);
            if (!group) return;

            auto source = *selected;
            if (!isPng(source)) {
                FLAlertLayer::create("Emote Manager", "Please select a PNG image.", "OK")->show();
                return;
            }

            auto bytes = file::readBinary(source);
            if (bytes.isErr()) {
                FLAlertLayer::create("Emote Manager", "Could not read that image.", "OK")->show();
                return;
            }

            auto sourceFilename = source.filename();
            if (!sourceFilename) {
                FLAlertLayer::create("Emote Manager", "Could not determine the selected image's filename.", "OK")->show();
                return;
            }

            auto destination = group->folder / *sourceFilename;
            auto written = file::writeBinary(destination, bytes.unwrap());
            if (written.isErr()) {
                FLAlertLayer::create("Emote Manager", "Could not copy the image into the group folder.", "OK")->show();
                return;
            }

            std::string error;
            if (!registerImage(*group, destination, &error)) {
                FLAlertLayer::create("Emote Manager", error, "OK")->show();
                return;
            }

            FLAlertLayer::create(
                "Emote Manager",
                fmt::format("Added '{}' to group '{}'.", makeEmoteName(getFilename(source)), group->name),
                "OK"
            )->show();
        });
#endif
    }

    void onRenameEmote(CCObject*) {
        auto oldRawName = m_emoteInput->getString();
        auto newRawName = m_newNameInput->getString();
        if (oldRawName.empty() || newRawName.empty()) {
            Notification::create("Enter the current name and the new name.", NotificationIcon::Error)->show();
            return;
        }

        auto* group = findGroup(g_selectedGroup);
        if (!group) return;

        auto oldName = makeEmoteName(oldRawName);
        auto newName = makeEmoteName(newRawName);
        if (oldName == newName) {
            Notification::create("That is already the emote's name.", NotificationIcon::Error)->show();
            return;
        }

        auto found = group->container->DefByName(oldName);
        if (found.isErr()) {
            Notification::create("The current emote name was not found.", NotificationIcon::Error)->show();
            return;
        }

        if (group->container->DefByName(newName).isOk()) {
            Notification::create("An emote with that name already exists.", NotificationIcon::Error)->show();
            return;
        }

        // Find the saved PNG so the new name survives a restart.
        asp::fs::Path oldFile;
        bool hasFile = false;
        auto scanFolder = [&](asp::fs::Path const& folder) {
            auto files = file::readDirectory(folder);
            if (files.isErr()) return;
            for (auto const& path : files.unwrap()) {
                if (isPng(path) && makeEmoteName(getFilename(path)) == oldName) {
                    oldFile = path;
                    hasFile = true;
                    return;
                }
            }
        };
        scanFolder(group->folder);
        if (!hasFile && group->name == "default") scanFolder(getRootFolder());

        if (!hasFile) {
            Notification::create("Could not find the saved PNG for that emote.", NotificationIcon::Error)->show();
            return;
        }

        auto oldPath = std::filesystem::path(oldFile.string());
        auto newPath = oldPath.parent_path() / (newName + ".png");
        std::error_code ec;
        if (std::filesystem::exists(newPath, ec)) {
            Notification::create("A PNG with the new name already exists.", NotificationIcon::Error)->show();
            return;
        }

        std::filesystem::rename(oldPath, newPath, ec);
        if (ec) {
            Notification::create("Could not rename the saved PNG file.", NotificationIcon::Error)->show();
            return;
        }

        // The API has no direct rename method. Add an alias under the new name,
        // then disable the old definition. On restart, the renamed PNG loads natively.
        auto alias = group->container->AddAliasForEmote(found.unwrap(), newName);
        if (alias.isErr()) {
            std::error_code rollbackError;
            std::filesystem::rename(newPath, oldPath, rollbackError);
            Notification::create("The API could not create the renamed emote.", NotificationIcon::Error)->show();
            return;
        }

        found.unwrap()->SetEnabled(false);
        m_emoteInput->setString(newName);
        m_newNameInput->setString("");
        this->refreshInfo();
        Notification::create(fmt::format("Renamed '{}' to '{}'. Restart to fully refresh the picker.", oldName, newName), NotificationIcon::Success)->show();
    }

    void onDeleteEmote(CCObject*) {
        auto rawName = m_emoteInput->getString();
        if (rawName.empty()) {
            Notification::create("Enter the emote name to delete.", NotificationIcon::Error)->show();
            return;
        }

        auto* group = findGroup(g_selectedGroup);
        if (!group) return;

        auto name = makeEmoteName(rawName);
        auto found = group->container->DefByName(name);
        if (found.isErr()) {
            Notification::create("That emote was not found in this group.", NotificationIcon::Error)->show();
            return;
        }

        // The API has no physical removal call. Disable it now and remove its saved PNG.
        found.unwrap()->SetEnabled(false);

        bool removed = false;
        auto removeMatching = [&](asp::fs::Path const& folder) {
            auto files = file::readDirectory(folder);
            if (files.isErr()) return;
            for (auto const& path : files.unwrap()) {
                if (isPng(path) && makeEmoteName(getFilename(path)) == name) {
                    std::error_code ec;
                    removed = std::filesystem::remove(path.string(), ec) || removed;
                }
            }
        };

        removeMatching(group->folder);
        if (group->name == "default") removeMatching(getRootFolder());

        m_emoteInput->setString("");
        this->refreshInfo();
        Notification::create(
            removed ? fmt::format("Deleted '{}'. Restart to fully clear it.", name) : fmt::format("Disabled '{}'. Its PNG file was not found.", name),
            NotificationIcon::Success
        )->show();
    }

    void onDeleteGroup(CCObject*) {
        auto* group = findGroup(g_selectedGroup);
        if (!group) return;
        if (group->name == "default") {
            Notification::create("The default group cannot be deleted.", NotificationIcon::Error)->show();
            return;
        }

        auto groupName = group->name;
        auto groupFolder = group->folder;
        group->container->SetEnabled(false);
        deletePngsInFolder(groupFolder);

        std::error_code ec;
        std::filesystem::remove_all(groupFolder.string(), ec);

        g_groups.erase(
            std::remove_if(g_groups.begin(), g_groups.end(), [&](EmoteGroup const& item) {
                return item.name == groupName;
            }),
            g_groups.end()
        );
        g_selectedGroup = "default";
        this->refreshInfo();
        Notification::create("Group deleted. Restart to clear its picker section.", NotificationIcon::Success)->show();
    }

public:
    static EmoteEditorPopup* create() {
        auto ret = new EmoteEditorPopup();
        if (ret->init(350.f, 300.f)) {
            ret->buildUI();
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

namespace {
    void openMaker() {
        if (auto popup = EmoteEditorPopup::create()) popup->show();
    }
}

$on_mod(Loaded) {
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

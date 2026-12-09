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
    std::string g_selectedGroup = "custom";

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

        auto* defaultGroup = createGroup("custom");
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
            if (folderName == "custom" || folderName == "default") continue;

            auto* group = createGroup(folderName);
            if (group) registerFolderContents(*group);
        }

        // Creating more groups can reallocate g_groups, so reacquire this pointer.
        // Migrate the old built-in "default" folder into the renamed "custom" group.
        auto oldDefaultFolder = root / "default";
        auto newCustomFolder = root / "custom";
        auto oldDefaultFiles = file::readDirectory(oldDefaultFolder);
        if (oldDefaultFiles.isOk()) {
            for (auto const& oldPath : oldDefaultFiles.unwrap()) {
                if (!isPng(oldPath)) continue;
                auto filename = oldPath.filename();
                if (!filename) continue;
                auto newPath = newCustomFolder / *filename;
                std::error_code migrateError;
                if (!std::filesystem::exists(newPath.string(), migrateError)) {
                    std::filesystem::rename(oldPath.string(), newPath.string(), migrateError);
                }
            }
        }

        if (auto* loadedDefault = findGroup("custom")) {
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
    CCLabelBMFont* m_statusLabel = nullptr;
    CCMenu* m_listMenu = nullptr;
    std::vector<std::string> m_visibleEmotes;
    int m_page = 0;
    static constexpr int EMOTE_PAGE_SIZE = 12;

    std::vector<std::string> getEmotes(EmoteGroup const& group) {
        std::vector<std::string> names;
        auto collect = [&](asp::fs::Path const& folder) {
            auto files = file::readDirectory(folder);
            if (files.isErr()) return;
            for (auto const& path : files.unwrap()) {
                if (!isPng(path)) continue;
                auto name = makeEmoteName(getFilename(path));
                if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(name);
            }
        };
        collect(group.folder);
        if (group.name == "custom") collect(getRootFolder());
        std::sort(names.begin(), names.end());
        return names;
    }

    void makeButton(char const* title, SEL_MenuHandler callback, CCPoint position, float scale = 0.48f) {
        auto sprite = ButtonSprite::create(title, "goldFont.fnt", "GJ_button_01.png", scale);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, callback);
        button->setPosition(position);
        m_buttonMenu->addChild(button);
    }

    void buildUI() {
        this->setTitle("Custom Emote Manager");
        auto size = m_mainLayer->getContentSize();
        auto centerX = size.width / 2.f;

        auto groupTitle = CCLabelBMFont::create("GROUPS", "goldFont.fnt");
        groupTitle->setScale(0.48f);
        groupTitle->setPosition({ centerX, size.height - 32.f });
        m_mainLayer->addChild(groupTitle);

        m_groupLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_groupLabel->setScale(0.52f);
        m_groupLabel->setPosition({ centerX, size.height - 58.f });
        m_mainLayer->addChild(m_groupLabel);

        // Group controls are split into two tidy columns.
        m_groupInput = TextInput::create(145.f, "Group name", "bigFont.fnt");
        m_groupInput->setMaxCharCount(32);
        m_groupInput->setPosition({ 100.f, size.height - 91.f });
        m_mainLayer->addChild(m_groupInput);

        m_emoteInput = TextInput::create(145.f, "Select an emote", "bigFont.fnt");
        m_emoteInput->setMaxCharCount(48);
        m_emoteInput->setPosition({ 100.f, 39.f });
        m_mainLayer->addChild(m_emoteInput);

        m_newNameInput = TextInput::create(145.f, "New emote name", "bigFont.fnt");
        m_newNameInput->setMaxCharCount(48);
        m_newNameInput->setPosition({ 290.f, 39.f });
        m_mainLayer->addChild(m_newNameInput);

        auto listTitle = CCLabelBMFont::create("YOUR EMOTES", "goldFont.fnt");
        listTitle->setScale(0.48f);
        listTitle->setPosition({ centerX, size.height - 137.f });
        m_mainLayer->addChild(listTitle);

        m_listMenu = CCMenu::create();
        m_listMenu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(m_listMenu, 5);

        m_statusLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_statusLabel->setScale(0.38f);
        m_statusLabel->setPosition({ centerX, 62.f });
        m_mainLayer->addChild(m_statusLabel);

        makeButton("Create / Switch", menu_selector(EmoteEditorPopup::onUseGroup), { 100.f, size.height - 119.f }, 0.34f);
        makeButton("Next Group", menu_selector(EmoteEditorPopup::onNextGroup), { 290.f, size.height - 91.f }, 0.34f);
        makeButton("Import PNGs", menu_selector(EmoteEditorPopup::onImport), { 290.f, size.height - 119.f }, 0.34f);
        makeButton("Delete Group", menu_selector(EmoteEditorPopup::onDeleteGroup), { 290.f, size.height - 147.f }, 0.32f);

        makeButton("<", menu_selector(EmoteEditorPopup::onPrevPage), { 95.f, 62.f }, 0.32f);
        makeButton(">", menu_selector(EmoteEditorPopup::onNextPage), { 295.f, 62.f }, 0.32f);

        makeButton("Remove", menu_selector(EmoteEditorPopup::onDeleteEmote), { 75.f, 12.f }, 0.32f);
        makeButton("Move", menu_selector(EmoteEditorPopup::onMoveEmote), { 195.f, 12.f }, 0.32f);
        makeButton("Rename", menu_selector(EmoteEditorPopup::onRenameEmote), { 315.f, 12.f }, 0.32f);

        this->refreshInfo();
    }
    void refreshInfo() {
        auto* group = findGroup(g_selectedGroup);
        if (!group) return;

        m_groupLabel->setString(fmt::format("[ {} ]", group->name).c_str());
        m_visibleEmotes = getEmotes(*group);
        int pageCount = std::max(1, static_cast<int>((m_visibleEmotes.size() + EMOTE_PAGE_SIZE - 1) / EMOTE_PAGE_SIZE));
        m_page = std::clamp(m_page, 0, pageCount - 1);
        m_listMenu->removeAllChildrenWithCleanup(true);

        auto size = m_mainLayer->getContentSize();
        int first = m_page * EMOTE_PAGE_SIZE;
        int last = std::min(first + EMOTE_PAGE_SIZE, static_cast<int>(m_visibleEmotes.size()));
        for (int i = first; i < last; ++i) {
            auto slot = i - first;
            auto column = slot % 4;
            auto row = slot / 4;
            auto x = 65.f + column * 87.f;
            auto y = size.height - 166.f - row * 31.f;

            asp::fs::Path imagePath;
            CCMenuItem* item = nullptr;
            if (findEmoteFile(*group, m_visibleEmotes[i], imagePath)) {
                auto sprite = CCSprite::create(imagePath.string().c_str());
                if (sprite) {
                    auto imageSize = sprite->getContentSize();
                    auto scale = std::min(34.f / std::max(1.f, imageSize.width),
                                          34.f / std::max(1.f, imageSize.height));
                    sprite->setScale(scale);
                    item = CCMenuItemSpriteExtra::create(
                        sprite, this, menu_selector(EmoteEditorPopup::onSelectEmote)
                    );
                }
            }

            if (!item) {
                auto label = CCLabelBMFont::create(m_visibleEmotes[i].c_str(), "bigFont.fnt");
                label->setScale(0.34f);
                item = CCMenuItemLabel::create(
                    label, this, menu_selector(EmoteEditorPopup::onSelectEmote)
                );
            }

            item->setTag(i);
            item->setPosition({ x, y });
            m_listMenu->addChild(item);
        }

        m_statusLabel->setString(fmt::format("{} emote(s)  |  Page {}/{}", m_visibleEmotes.size(), m_page + 1, pageCount).c_str());
    }
    void onSelectEmote(CCObject* sender) {
        auto index = sender->getTag();
        if (index < 0 || index >= static_cast<int>(m_visibleEmotes.size())) return;
        m_emoteInput->setString(m_visibleEmotes[index].c_str());
    }

    void onPrevPage(CCObject*) { if (m_page > 0) --m_page; refreshInfo(); }
    void onNextPage(CCObject*) {
        auto count = static_cast<int>(m_visibleEmotes.size());
        int pages = std::max(1, (count + EMOTE_PAGE_SIZE - 1) / EMOTE_PAGE_SIZE);
        if (m_page + 1 < pages) ++m_page;
        refreshInfo();
    }

    void onNextGroup(CCObject*) {
        if (g_groups.empty()) return;
        auto it = std::find_if(g_groups.begin(), g_groups.end(), [](auto const& g) { return g.name == g_selectedGroup; });
        size_t index = it == g_groups.end() ? 0 : (static_cast<size_t>(it - g_groups.begin()) + 1) % g_groups.size();
        g_selectedGroup = g_groups[index].name;
        m_page = 0;
        m_emoteInput->setString("");
        refreshInfo();
    }

    void onUseGroup(CCObject*) {
        auto rawName = m_groupInput->getString();
        if (rawName.empty()) {
            Notification::create("Enter a group name first.", NotificationIcon::Error)->show();
            return;
        }
        auto* group = createGroup(rawName);
        if (!group) {
            Notification::create("Could not create or open that group.", NotificationIcon::Error)->show();
            return;
        }
        g_selectedGroup = group->name;
        m_page = 0;
        m_emoteInput->setString("");
        refreshInfo();
    }

    void onImport(CCObject*) {
#ifdef GEODE_IS_ANDROID
        auto* group = findGroup(g_selectedGroup);
        if (!group) return;
        FLAlertLayer::create("Import PNGs", fmt::format("Copy PNG files into this folder, then restart Geometry Dash:\n\n{}", group->folder.string()), "OK")->show();
#else
        auto selectedGroup = g_selectedGroup;
        file::FilePickOptions options;
        options.filters.push_back({ "PNG images", { ".png", "png" } });
        async::spawn(file::pickMany(options), [selectedGroup](file::PickManyResult result) {
            if (result.isErr()) {
                FLAlertLayer::create("PNG Import", fmt::format("The file picker failed: {}", result.unwrapErr()), "OK")->show();
                return;
            }
            auto paths = result.unwrap();
            if (paths.empty()) return;
            auto* group = findGroup(selectedGroup);
            if (!group) return;

            int added = 0;
            std::vector<std::string> failures;
            for (auto const& source : paths) {
                if (!isPng(source)) {
                    failures.push_back(getFilename(source) + " (not PNG)");
                    continue;
                }
                auto filename = source.filename();
                if (!filename) {
                    failures.push_back("Unknown filename");
                    continue;
                }
                auto destination = group->folder / *filename;
                std::error_code ec;
                if (std::filesystem::exists(destination.string(), ec)) {
                    failures.push_back(getFilename(source) + " (already exists)");
                    continue;
                }
                auto bytes = file::readBinary(source);
                if (bytes.isErr()) {
                    failures.push_back(getFilename(source) + " (could not read)");
                    continue;
                }
                auto written = file::writeBinary(destination, bytes.unwrap());
                if (written.isErr()) {
                    failures.push_back(getFilename(source) + " (could not copy)");
                    continue;
                }
                std::string error;
                if (!registerImage(*group, destination, &error)) {
                    std::filesystem::remove(destination.string(), ec);
                    failures.push_back(getFilename(source) + " (registration failed)");
                    continue;
                }
                ++added;
            }
            Notification::create(fmt::format("Imported {} of {} PNG(s).", added, paths.size()), added ? NotificationIcon::Success : NotificationIcon::Error)->show();
        });
#endif
    }

    bool findEmoteFile(EmoteGroup& group, std::string const& name, asp::fs::Path& found) {
        auto scan = [&](asp::fs::Path const& folder) {
            auto files = file::readDirectory(folder);
            if (files.isErr()) return false;
            for (auto const& path : files.unwrap()) {
                if (isPng(path) && makeEmoteName(getFilename(path)) == name) {
                    found = path;
                    return true;
                }
            }
            return false;
        };
        return scan(group.folder) || (group.name == "custom" && scan(getRootFolder()));
    }

    void onRenameEmote(CCObject*) {
        auto* group = findGroup(g_selectedGroup);
        auto oldName = makeEmoteName(m_emoteInput->getString());
        auto newName = makeEmoteName(m_newNameInput->getString());
        if (!group || oldName.empty() || newName.empty() || oldName == newName) return;
        auto found = group->container->DefByName(oldName);
        if (found.isErr() || group->container->DefByName(newName).isOk()) {
            Notification::create("Emote not found, or the new name is already used.", NotificationIcon::Error)->show();
            return;
        }
        asp::fs::Path oldFile;
        if (!findEmoteFile(*group, oldName, oldFile)) {
            Notification::create("Could not find the emote PNG.", NotificationIcon::Error)->show();
            return;
        }
        auto oldPath = std::filesystem::path(oldFile.string());
        auto newPath = oldPath.parent_path() / (newName + ".png");
        std::error_code ec;
        if (std::filesystem::exists(newPath, ec)) return;
        std::filesystem::rename(oldPath, newPath, ec);
        if (ec) return;
        auto alias = group->container->AddAliasForEmote(found.unwrap(), newName);
        if (alias.isErr()) {
            std::filesystem::rename(newPath, oldPath, ec);
            Notification::create("Could not rename this emote in the API.", NotificationIcon::Error)->show();
            return;
        }
        found.unwrap()->SetEnabled(false);
        m_emoteInput->setString(newName.c_str());
        m_newNameInput->setString("");
        refreshInfo();
    }

    void onDeleteEmote(CCObject*) {
        auto* group = findGroup(g_selectedGroup);
        auto name = makeEmoteName(m_emoteInput->getString());
        if (!group || name.empty()) return;
        auto found = group->container->DefByName(name);
        if (found.isErr()) {
            Notification::create("Select an emote from the list first.", NotificationIcon::Error)->show();
            return;
        }
        found.unwrap()->SetEnabled(false);
        asp::fs::Path path;
        if (findEmoteFile(*group, name, path)) {
            std::error_code ec;
            std::filesystem::remove(path.string(), ec);
        }
        m_emoteInput->setString("");
        refreshInfo();
        Notification::create("Emote removed. Restart to fully clear its picker entry.", NotificationIcon::Success)->show();
    }

    void onMoveEmote(CCObject*) {
        auto* sourceGroup = findGroup(g_selectedGroup);
        auto name = makeEmoteName(m_emoteInput->getString());
        auto targetRaw = m_groupInput->getString();
        if (!sourceGroup || name.empty() || targetRaw.empty()) {
            Notification::create("Select an emote and enter the destination group.", NotificationIcon::Error)->show();
            return;
        }
        auto targetName = makeEmoteName(targetRaw);
        createGroup(targetName);
        // Creating a group can reallocate g_groups, so reacquire both pointers.
        sourceGroup = findGroup(g_selectedGroup);
        auto* targetGroup = findGroup(targetName);
        if (!sourceGroup || !targetGroup || targetGroup->name == sourceGroup->name) return;
        if (targetGroup->container->DefByName(name).isOk()) {
            Notification::create("That group already contains an emote with this name.", NotificationIcon::Error)->show();
            return;
        }
        asp::fs::Path sourceFile;
        if (!findEmoteFile(*sourceGroup, name, sourceFile)) return;
        auto filename = sourceFile.filename();
        if (!filename) return;
        auto destination = targetGroup->folder / *filename;
        std::error_code ec;
        if (std::filesystem::exists(destination.string(), ec)) return;
        std::filesystem::rename(sourceFile.string(), destination.string(), ec);
        if (ec) {
            Notification::create("Could not move the PNG file.", NotificationIcon::Error)->show();
            return;
        }
        std::string error;
        if (!registerImage(*targetGroup, destination, &error)) {
            std::filesystem::rename(destination.string(), sourceFile.string(), ec);
            Notification::create(error, NotificationIcon::Error)->show();
            return;
        }
        auto oldDef = sourceGroup->container->DefByName(name);
        if (oldDef.isOk()) oldDef.unwrap()->SetEnabled(false);
        m_emoteInput->setString("");
        refreshInfo();
        Notification::create(fmt::format("Moved '{}' to '{}'. Restart to refresh the picker.", name, targetGroup->name), NotificationIcon::Success)->show();
    }

    void onDeleteGroup(CCObject*) {
        auto* group = findGroup(g_selectedGroup);
        if (!group || group->name == "custom") {
            Notification::create("The default group cannot be deleted.", NotificationIcon::Error)->show();
            return;
        }
        auto groupName = group->name;
        auto folder = group->folder;
        group->container->SetEnabled(false);
        deletePngsInFolder(folder);
        std::error_code ec;
        std::filesystem::remove_all(folder.string(), ec);
        g_groups.erase(std::remove_if(g_groups.begin(), g_groups.end(),
            [&](EmoteGroup const& item) { return item.name == groupName; }), g_groups.end());
        g_selectedGroup = "custom";
        m_page = 0;
        m_emoteInput->setString("");
        refreshInfo();
    }

public:
    static EmoteEditorPopup* create() {
        auto ret = new EmoteEditorPopup();
        if (ret->init(390.f, 360.f)) {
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

$on_game(Loaded) {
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

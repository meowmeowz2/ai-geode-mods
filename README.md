# Custom Main Levels (Geode mod)

Replaces the built-in main levels with your own `.gdlvl` files, and lets you edit each level's name,
description, song, difficulty face and stars **in-game**. Targets Geode 6.1.0 / Geometry Dash 2.2091,
including Android64 (arm64-v8a).

## Editing in-game
Open the main levels screen and press **Edit level** (bottom right). It edits the level on the page you are on:

| Field | Notes |
|---|---|
| Name | Empty keeps the current name. |
| Description | Stored on the level. The game has no screen that shows a main level's description, so it is only visible in this editor. |
| Song | Tap to cycle Keep / Official / Custom ID, then type the track number or song ID. |
| Difficulty face | Tap to cycle: N/A, Easy ... Insane, Easy Demon ... Extreme Demon. N/A is stored as an unrated level; demon sub-difficulty is read from the imported level file. |
| Stars | Number shown on the level. |

- **Save** applies the change and reloads the screen on the same page. Edits are saved and survive restarts.
- **Select file** cycles through `.gdlvl` files in the mod's `levels/` folder. **Open folder** opens that folder in the system file browser where supported. **Import selected** validates the chosen file and imports it into the level currently open. No Android/device file picker is used.
- **Reload** re-reads the `levels` folder (see below) so you can swap a level without restarting.
- **Reset** clears your metadata edits for that level.

The **Main levels shown** setting in the mod's Geode settings limits the carousel to 1-22 built-in main levels. Pages above that number are removed from the carousel, including its navigation and page indicators. Geometry Dash itself has 22 built-in main-level pages; this setting can shorten that list, not extend the game's carousel beyond 22.

Priority when several things set the same field: your in-game edits, then the `.gdlvl` file, then vanilla.

## Replacing level data with files
1. In Geode's mod list open **Custom Main Levels** and open its save directory. A `levels` folder is created there.
2. Put any `.gdlvl` files in that folder. The in-game selector lists them by filename.
3. In the editor, press **Reload**, tap **File: ...** to cycle through the files, then press **Import selected** to assign one to the main level currently open. The file is validated before import.

For automatic overrides without importing, name files by target level ID: `1.gdlvl` = Stereo Madness ... `22.gdlvl` = Dash. Anything after the number is ignored (`3 Polargeist.gdlvl` works).

Files can be a full `.gdlvl` (base64url+gzip plist) or a bare compressed level string.
Custom songs only play if that song is already downloaded or available in-game.

## Building
Needs Geode SDK 6.x and CLI 4.0.0 or newer, C++23. Setup: https://docs.geode-sdk.org/getting-started/

    geode build

Or push this folder to GitHub: the included workflow builds Windows / macOS / Android32 / Android64 and uploads a `.geode`.
For a local Android64 build, use `geode build -p android64` with the Android NDK and Geode Android64 SDK binaries installed.

## Layout
- `src/main.cpp`   hooks, file loading, applying overrides (idempotent, runs whenever the game hands out a main level)
- `src/editor.cpp` the in-game editor popup and the **Edit level** button
- `src/parse.hpp`, `src/overrides.hpp`  plain C++ helpers with no Geode dependency

## Not verified
This has not been built against the real SDK. The likeliest compile problems are Geode 6 API details:
`Popup` / `TextInput` usage, `Mod::getSaveDir()`'s path type, `ZipUtils::decompressString`, and the exact
types of `GJGameLevel` fields (`m_demon`, `m_difficulty`, `m_stars`, `m_ratings`). Whether the level page
redraws the difficulty face from those fields should also be checked in-game.

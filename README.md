# Custom Main Levels (Geode mod)
# NOTE MADE BY CLAUDE NOT ME !!!!!!!!!!!!!!!!!!
Replaces the built-in main levels with your own `.gdlvl` files, and lets you edit each level's name,
description, song, difficulty face and stars **in-game**. Targets Geode 6.1.0 / Geometry Dash 2.2091.

## Editing in-game
Open the main levels screen and press **Edit level** (bottom right). It edits the level on the page you are on:

| Field | Notes |
|---|---|
| Name | Empty keeps the current name. |
| Description | Stored on the level. The game has no screen that shows a main level's description, so it is only visible in this editor. |
| Song | Tap to cycle Keep / Official / Custom ID, then type the track number or song ID. |
| Difficulty face | Tap to cycle: N/A, Easy ... Insane, Easy Demon ... Extreme Demon. |
| Stars | Number shown on the level. |

- **Save** applies the change and reloads the screen on the same page. Edits are saved and survive restarts.
- **Reload files** re-reads the `levels` folder (see below) so you can swap a level without restarting.
- **Reset** clears your edits for that level. Values the game already changed go back to normal after a restart.

Priority when several things set the same field: your in-game edits, then the `.gdlvl` file, then vanilla.

## Replacing level data with files
1. In Geode's mod list open **Custom Main Levels** and open its save directory. A `levels` folder is created there.
2. Put `.gdlvl` files in it, **named by level ID**: `1.gdlvl` = Stereo Madness ... `22.gdlvl` = Dash.
   Anything after the number is ignored (`3 Polargeist.gdlvl` works).
3. Press **Reload files** in the editor (or restart). The file's name and song are used unless you edited them.

Files can be a full `.gdlvl` (base64url+gzip plist) or a bare compressed level string.
Custom songs only play if that song is already downloaded or available in-game.

## Building
Needs Geode SDK 6.x and CLI 4.0.0 or newer, C++23. Setup: https://docs.geode-sdk.org/getting-started/

    geode build

Or push this folder to GitHub: the included workflow builds Windows / macOS / Android and uploads a `.geode`.

## Layout
- `src/main.cpp`   hooks, file loading, applying overrides (idempotent, runs whenever the game hands out a main level)
- `src/editor.cpp` the in-game editor popup and the **Edit level** button
- `src/parse.hpp`, `src/overrides.hpp`  plain C++ helpers with no Geode dependency

## Not verified
This has not been built against the real SDK. The likeliest compile problems are Geode 6 API details:
`Popup` / `TextInput` usage, `Mod::getSaveDir()`'s path type, `ZipUtils::decompressString`, and the exact
types of `GJGameLevel` fields (`m_demon`, `m_difficulty`, `m_stars`, `m_ratings`). Whether the level page
redraws the difficulty face from those fields should also be checked in-game.

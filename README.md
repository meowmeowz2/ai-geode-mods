# Custom Main Levels (Geode mod)

Replaces the built-in main levels with your own `.gdlvl` files. The level's name and song are taken from the
file too (`k2`, `k8` official song, `k45` custom song ID), so a decrypted level from the GD Pack Tool works as-is.

## Using it
1. Install the built `.geode` (see below) and start the game once.
2. In Geode's mod list open **Custom Main Levels** and click the folder icon to open its save directory.
   A `levels` folder is created there on first launch.
3. Put `.gdlvl` files in `levels`, **named by level ID**: `1.gdlvl` = Stereo Madness, `2.gdlvl` = Back on Track,
   ... `22.gdlvl` = Dash. Anything after the number is ignored (`3 Polargeist.gdlvl` works). Levels you don't
   provide stay vanilla.
4. Restart the game. (Overrides are read once, the first time a main level is requested.)

Files may be a full `.gdlvl` (base64url+gzip plist) or a bare compressed level string.
Custom songs only play if the song is still available to download in-game.

## Building
Targets **Geode 6.1.0 / Geometry Dash 2.2091** (needs Geode SDK 6.x and CLI 4.0.0 or newer, C++23).
Setup: https://docs.geode-sdk.org/getting-started/ . Then:

    geode build

Or push this folder to GitHub: the included workflow builds Windows / macOS / Android and uploads a `.geode`.

## Notes
- `mod.json` is set to Geode `6.1.0` and GD `2.2091`.
- Files are read with plain `std::ifstream` on purpose, so the mod doesn't depend on Geode 6's changed file/path types.
- The mod hooks `LevelTools::getLevel`, which is how the game creates main-level objects. If a level
  still loads vanilla, check the Geode log for "Loaded override for level N".

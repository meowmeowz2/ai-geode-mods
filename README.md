# Custom Emote Maker

A Geometry Dash mod that lets you import your own PNG images and register them as custom emotes through the [Custom Emotes API](https://geode-sdk.org/mods/kx_.custom-emotes-api).

Built for **Geode 6.1.0** and **Geometry Dash 2.2091**.

## Features

- Import one or multiple PNG images as custom emotes.
- Browse your emotes in an image-thumbnail grid.
- Organize emotes into named groups.
- Create groups and switch between them.
- Move emotes between groups.
- Rename emotes.
- Remove individual emotes or delete entire groups.
- Keeps saved emote images between game sessions.

## Installation

1. Install Geode for your Geometry Dash platform.
2. Install the [Custom Emotes API](https://geode-sdk.org/mods/kx_.custom-emotes-api) dependency.
3. Download the latest `.geode` package from the project's [GitHub Releases](https://github.com/meowmeowz2/ai-geode-mods/releases).
4. Open the `.geode` file with Geometry Dash / Geode to install it.

The GitHub Actions workflow builds the supported platforms and publishes a combined `.geode` package as a prerelease on pushes to the `custom-emote-maker` branch.

## Using the mod

1. Launch Geometry Dash and open **Emote Maker** from the main menu.
2. Choose a group, or enter a name and select **Create / Switch** to make or open one.
3. Import PNG images.
4. Select an emote thumbnail to use it with the management controls.
5. Use **Rename**, **Remove**, or **Move** to manage the selected emote.
6. Use **Next Group** to cycle through your groups. Use **Delete Group** to remove the current group.

The built-in group is named `custom` and cannot be deleted.

### Importing images

**Windows / desktop:** Select **Import PNGs** and choose one or more PNG files in the file picker.

**Android:** Select **Import PNGs** to display the save folder. Copy your PNG files into that folder using a file manager, then restart Geometry Dash so the images are loaded.

Use PNG images for emotes. The mod normalizes filenames into emote names (for example, `My Emote.png` becomes `my_emote`).

### Saved files

Emote images are stored in the mod's save directory:

```
emotes/
├── custom/
│   └── my_emote.png
├── group_name/
│   └── another_emote.png
└── legacy_emote.png
```

The root-level PNG location is retained for compatibility with images saved by older versions. The old `default` group folder is migrated into `custom` when possible.

Some API changes, such as renaming or removing an emote, may require restarting Geometry Dash to fully refresh entries already registered in the emote picker.

## Building from source

Requirements:
- Geode SDK 6.1.0
- Geode CLI
- A supported C++ build environment

Clone the repository and build with Geode CLI:

```sh
geode build
```

The project uses the `kx_.custom-emotes-api` dependency declared in `mod.json`.

## Supported targets

The GitHub Actions workflow currently builds:

- Windows
- macOS
- Android 32-bit (ARMv7)
- Android 64-bit (ARM64)

Builds are combined into a Geode package and published as a prerelease on the `custom-emote-maker` branch.

## Compatibility

| Component | Version |
|---|---|
| Geode | 6.1.0 |
| Geometry Dash | 2.2091 |
| Custom Emotes API | 1.0.0 or newer |

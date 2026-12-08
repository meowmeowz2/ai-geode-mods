# Geode Mod Template

A small starting point for a Geometry Dash mod using Geode 6.1.0 and Geometry Dash 2.2091.

## Getting started

1. Rename the project in `CMakeLists.txt`.
2. Change the mod ID, name, version, and description in `mod.json`.
3. Replace the example settings with the configuration your mod needs.
4. Add your mod code under `src/`.

## Configuration

Geode settings are declared in `mod.json`. This template includes:
- `enabled`: a boolean setting.
- `example-value`: an integer setting from 0 to 100.

Read settings from C++ with `Mod::get()->getSettingValue<T>("setting-id")`.

## Source layout

- `src/main.cpp`: mod entry point and example startup logging.
- `src/config.hpp`: small helper for reading the example settings.

## Building

Requires the Geode SDK and Geode CLI. See the [Geode getting started guide](https://docs.geode-sdk.org/getting-started/).

```sh
geode build
```

The included GitHub Actions workflow builds the supported targets when you push to a branch.

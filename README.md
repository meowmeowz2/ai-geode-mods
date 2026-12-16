# GDPS Utils

A Geode mod for Geometry Dash 2.2091, intended to provide useful in-game tools for GDPS owners and administrators.

## Current status

This branch is the starting point for GDPS Utils. It currently includes:
- Geode 6.1.0 project metadata.
- Windows, Android, macOS, and iOS game-version declarations inherited from the project template.
- Enable/disable and debug-logging settings.
- A minimal startup entry point.

## Development

Requirements:
- Geometry Dash 2.2091.
- Geode 6.1.0 SDK and Geode CLI.
- A configured `GEODE_SDK` environment variable.

Build with:

```sh
geode build
```

## Planned direction

The mod is intended for GDPS owner/admin workflows. Server-specific actions should use documented GDPS APIs and explicit configuration; credentials should never be hard-coded or committed to the repository.

The exact in-game tools and supported GDPS API will be added as their requirements are defined.

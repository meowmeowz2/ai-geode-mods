# Door GDPS Utils

**Door GDPS Utils** is a Geode mod for Geometry Dash that adds a convenient **Door Utils** menu to level pages. It is designed for GDPS workflows that use level comments as command input.

## Features

Open the **Door Utils** menu from a level's info page to access:

- **Rate Level** — compose a rating command with a difficulty, feature tier, and star count.
- **Set as Daily** — send the `!setdaily` command.
- **Set as Weekly** — send the `!setweekly` command.
- **Set as Event Level** — send the `!setevent` command.

### Rating options

The Rate Level menu lets you cycle through:

- **Difficulty:** Auto, Easy, Normal, Hard, Harder, Insane, Easy Demon, Medium Demon, Hard Demon, Insane Demon, Extreme Demon
- **Feature tier:** Nofeature, Feature, Epic, Legendary, Mythic
- **Stars:** 1–10

The rating is sent as a level comment in this format:

```
!rate <difficulty> <tier> <stars>
```

The other actions send their corresponding command as a level comment as well.

## Requirements

- Geometry Dash 2.2091
- Geode 6.1.0

## Build

With the Geode SDK configured (for example, through the `GEODE_SDK` environment variable), build the mod using:

```sh
geode build
```

## Notes

Commands are submitted as level comments, so the target GDPS must support and recognize these commands. The mod's in-game confirmation indicates that the command was submitted by the client; it does not independently verify that the server processed it.

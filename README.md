# Door GDPS Utils

**Door GDPS Utils** is a Geode mod for Geometry Dash made specifically for **Door GDPS**, a custom-written GDPS. It adds a **Door Utils** menu to level info pages for Door GDPS's custom level-management commands.

## Features

Open **Door Utils** from a level's info page to access:

- **Rate Level** — choose a difficulty, feature tier, and star count, then send a rating command.
- **Set as Daily** — send `!setdaily`.
- **Set as Weekly** — send `!setweekly`.
- **Set as Event Level** — send `!setevent`.

### Rating options

The Rate Level menu provides these selections:

- **Difficulty:** Auto, Easy, Normal, Hard, Harder, Insane, Easy Demon, Medium Demon, Hard Demon, Insane Demon, Extreme Demon
- **Feature tier:** Nofeature, Feature, Epic, Legendary, Mythic
- **Stars:** 1–10

The rating command is sent in this format:

```
!rate <difficulty> <tier> <stars>
```

The commands are submitted as level comments for Door GDPS's custom command system. This mod is tailored to Door GDPS and is not intended to promise compatibility with other GDPS servers.

## Requirements

- Door GDPS
- Geometry Dash 2.2091
- Geode 6.1.0

## Build

Configure the Geode SDK (such as by setting the `GEODE_SDK` environment variable), then run:

```sh
geode build
```

## Important note

The mod displays a client-side confirmation after submitting a command. That confirmation does not independently verify that Door GDPS processed the command successfully.

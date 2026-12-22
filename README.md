# Door GDPS Utils

**Door GDPS Utils** is a Geode mod for Geometry Dash made for Door GDPS. It adds level-management and administrator tools to level info pages.

## Command submission

Commands are sent directly to the configured `adminCommands.php` endpoint using an authenticated POST request. Every request includes `accountID`, `gjp2`, and the original `command` text. Commands that operate on a level also include `levelID`.

Set the full endpoint URL in Geode mod settings under **Admin command endpoint**. The default is the Door GDPS endpoint used by this project.

The mod does not publish commands as level comments. Form encoding preserves special characters in the command text for the endpoint to decode.

## Available tools

Open the Door Utils button from a level's info page:

- **Rate Level** — choose a difficulty, feature tier, and star count.
- **Set as Daily**
- **Set as Weekly**
- **Set as Event Level**
- **Set Copy**
- **GDPS Admin** (shown on level ID 1) — add moderators, change usernames or passwords, and manage mappacks with the `!mappack` command interface.

The following commands include the selected level's ID: `!setdaily`, `!setweekly`, `!setevent`, `!hype`, `!unhype`, `!setstars`, `!hide`, `!show`, `!send`, `!crp`, `!rate`, and `!unrate`.

Server-wide commands such as `!enablelogs`, `!mappack`, `!addmod`, `!deleteaccount`, and `!changeusername` omit `levelID` when sent through the endpoint.

### Mappack commands

Open **Door Utils → Mappacks** from any level info page and enter a command beginning with `!mappack`. The server still enforces the RobTop-only permission. Commands are sent directly to `adminCommands.php` without a `levelID`.

Supported command forms include:

```text
!mappack add Cool Pack 128 129 130
!mappack add Big Pack 128,129,130 difficulty=hard stars=5 coins=1 color=ff8800
!mappack levels Cool Pack 128,131
!mappack addlevel Cool Pack 132
!mappack removelevel Cool Pack 128
!mappack difficulty Cool Pack insane demon
!mappack stars Cool Pack 8
!mappack coins Cool Pack 2
!mappack color Cool Pack ff8800
!mappack barcolor Cool Pack 0,255,0
!mappack rename "Cool Pack" "Cooler Pack"
!mappack remove Cooler Pack
```

Mappacks are limited to **3 levels**. The server enforces that limit and requires every included level to be public and not hidden. For a single level, quote the pack name before the ID (for example, `!mappack add "Cool Pack" 128`). In `add`, use one-word difficulty values such as `difficulty=harddemon`. Long commands should be entered through this endpoint-backed interface rather than in-game comments.

## Requirements

- Door GDPS
- Geometry Dash 2.2091
- Geode 6.1.0

## Build

Configure the Geode SDK (for example, by setting `GEODE_SDK`), then run:

```sh
geode build
```

The UI reports success only when the endpoint responds with exactly `1`; a failure response or network error is shown as a rejection.

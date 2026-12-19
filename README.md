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
- **GDPS Admin** (shown on level ID 1) — add moderators and change usernames or passwords.

The following commands include the selected level's ID: `!setdaily`, `!setweekly`, `!setevent`, `!hype`, `!unhype`, `!setstars`, `!hide`, `!show`, `!send`, `!crp`, `!rate`, and `!unrate`.

Server-wide commands such as `!enablelogs`, `!mappack`, `!addmod`, `!deleteaccount`, and `!changeusername` omit `levelID` when sent through the endpoint.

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

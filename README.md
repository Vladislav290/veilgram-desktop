# Veilgram Desktop

Two unofficial Windows builds with ghost mode and a telemetry block. GPLv3 with OpenSSL exception, as upstream.

| Workflow | Base | Look |
|---|---|---|
| **Windows build (Material 3).** | [FAgram Desktop](https://github.com/fagramdesktop/fadesktop) 2.6.2 (Telegram Desktop 7.4.7) | Material 3 |
| **Windows build.** | [Mercurygram Desktop](https://github.com/Mercurygram/mdesktop) v7.5.3.3 | regular |

Each workflow downloads a clean upstream tree, applies `patch-md3.ps1` or `patch.ps1` and builds a portable x64 zip.

## Build

1. Settings > Secrets and variables > Actions: add `APP_ID` and `APP_HASH` from https://my.telegram.org.
2. Actions > **Windows build (Material 3).** > Run workflow.
3. Take `veilgram-md3-windows-x64` from the finished run.

The first run is long, because it also builds the libraries. If it fails halfway, run it again: it continues from the cache.

## What the Material 3 build changes in FAgram

Settings > Veilgram Preferences:

- **Privacy.** Ghost mode. Third-party servers: media sent by bots as direct links, embedded players and maps, mini apps, Google and Yandex translators, peer-to-peer calls, the DNS fallback through Google and Cloudflare. Third-party links open, ask or are blocked. A list of allowed sites.
- **Protection from lookup bots.** Shows what strangers see and closes it with one button (these are account settings, so they work on every device). The phone number is not given to bots and sites. Exif, GPS and previews are removed from JPEG and PNG, also when sent as files. Deletes all own messages in a public group.
- **Device.** The device name, system version, system language and time zone that the app sends to Telegram. They are invented on the first launch and can be edited. The country, the city and the IP address are taken by the server from the connection, only a VPN or a proxy changes them.
- **Look.** Presets, fast mode, message text size, corners of messages and cards, chat list density, what to hide, items of the side menu.
- **Plugins.** Lua 5.4, see [plugins/README.md](plugins/README.md).

Also:

- Up to 10000 messages can be selected, forwarded and deleted at once. They are sent in batches of 100, the server does not take more.
- User ids are never sent to the third-party bot `tgdb_bot`, Last.fm is not asked about other people's profiles.
- FAgram's updater is off, because it would replace this build with FAgram. New versions are built by hand.
- Own data folder and app id, so it can run next to FAgram and Telegram Desktop.

Not covered by the third-party switches: payment pages, the TON wallet, proxies given by a domain name (it is looked up through Google and Cloudflare).

## Files

- `md3/src` new C++ files, copied over `Telegram/SourceFiles`
- `md3/prelude.lua` the Lua side of the plugin API, compiled into the app
- `md3/strings.*.json` texts of the settings
- `plugins` bundled plugins, they appear in the plugins folder on the first launch, turned off

Lua is downloaded from lua.org during the build and checked against the published hash. MIT license.

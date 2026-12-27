<p align="center"><img src="docs/images/banner.svg" alt="Veilgram" width="100%"></p>

**English** · [Русский](README.ru.md) · [Українська](README.uk.md) · [Беларуская](README.be.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md)

Veilgram is an unofficial Telegram client for Windows: private, fast and open source. There is a [version for Android](https://github.com/Vladislav290/veilgram-android) too.

| Windows 11 style | macOS style, dark |
| --- | --- |
| ![Windows 11 style](docs/images/screen-windows.png) | ![macOS style, dark](docs/images/screen-mac-dark.png) |
| **Style and theme** | **macOS style, settings** |
| ![Style and theme](docs/images/screen-material-settings.png) | ![macOS style, settings](docs/images/screen-mac-settings-dark.png) |

## What it does

**Privacy**
- Ghost mode: no read receipts, no online, no typing, silent story views. Each one separately
- Encrypted text in ordinary chats: agree on a phrase, and nobody else can read it, [how it works](docs/ENCRYPTION.md)
- Tor is built in, with obfs4, Snowflake and your own bridges. While it is on, the app has no other route out
- An invented device in the sessions list: name, system, language, time zone
- Protection from lookup bots: shows what strangers see and closes it in one click
- Exif and GPS are removed from pictures before sending
- Third-party servers (players, maps, mini apps, translators) are switched off one by one, with a list of allowed sites
- The windows can be hidden from screenshots, recordings and screen sharing
- No telemetry

**Chats**
- Messages deleted by others stay until you close the app
- Muted words: messages with them are covered with a spoiler, regular expressions work too
- Up to 10000 messages can be selected, forwarded and deleted at once
- Extra things are hidden: gifts, Premium badges, stories, menu items

**Assistant**
- Connect Gemini, OpenAI, Claude, OpenRouter, a local Ollama or any server with the same API
- It finds, reads, writes, edits and deletes messages on your request and asks before every change. [Details](docs/ASSISTANT.md)

**Plugins**
- Runs exteraGram `.plugin` files, except the ones that change Android screens. [What works](docs/PLUGINS.md)
- Included: auto-reply, typography, snippets, reminders, clean links

**Look**
- Three styles: Windows 11, macOS and Material 3, with their own fonts, corners, switches and title bar
- Themes Lavender, Violet, AMOLED, Midnight and Sunset for any style
- Sizes of text, message corners and the chat list

**Speed and battery**
- Files start with one, four or eight connections, messages do not wait for animations
- Partial and full energy saving, the app steps aside while it is in the background

The settings are in Settings, at the top: Look, Privacy, Protection from lookup bots, Device, Tor, Assistant, Plugins. They are in seven languages and follow the language of Telegram. [The full catalogue and what other forks have](docs/FEATURES.md) (in Russian).

## Install

Download the zip from [Releases](https://github.com/Vladislav290/veilgram-desktop/releases), unpack it anywhere and run `Veilgram.exe`. It keeps its data next to itself and doesn't touch Telegram Desktop.

Windows 10 or 11, x64. The builds are not signed, so SmartScreen will ask the first time.

## Build

1. Fork this repository.
2. Get `api_id` and `api_hash` at [my.telegram.org](https://my.telegram.org) and add them as the `APP_ID` and `APP_HASH` secrets.
3. Run the **Build** workflow.

The first build takes about two and a half hours, later ones reuse the cache.

`patch.ps1` puts the sources from this repository on top of the upstream tree, the workflow does it by itself.

## How it is made

| Part | Made with | Where |
| --- | --- | --- |
| Client | C++ and Qt on the open Telegram Desktop code | `patch.ps1`, `edits.ps1`, `src/` |
| Styles | nine own palettes, own switches, title bar and rounded lists | `src/fa/veil/veil_look.cpp`, `tools/make-themes.ps1` |
| Logo, icons, banners | drawn as vector shapes | `brand/`, `tools/render-icons.ps1`, `docs/images/` |
| Encrypted chats | OpenSSL: scrypt, HMAC-SHA256, AES-256-GCM | `src/fa/veil/veil_crypt.cpp` |
| Assistant | any chat/completions API with function calls | `src/fa/veil/veil_ai.cpp` |
| Plugins | Python 3.14 in a separate process | `host/`, `src/fa/veil/veil_plugins.cpp` |
| Tor | Tor Expert Bundle 16.0.4 | `src/fa/veil/veil_tor.cpp` |
| Builds | GitHub Actions, hashes of downloads are checked | `.github/` |

Who did what:

- [Vladislav](https://github.com/Vladislav290): idea, design decisions, testing
- Claude (Anthropic): code, logo and design, documentation
- Grok (xAI): build fixes

Upstream projects and their copyrights are listed in [LEGAL](LEGAL).

## License

GPLv3 with OpenSSL exception, see [LICENSE](LICENSE).

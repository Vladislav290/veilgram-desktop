<p align="center"><img src="docs/images/banner.svg" alt="Veilgram" width="100%"></p>

[На русском](README.ru.md)

Veilgram is an unofficial Telegram client for Windows.

<p align="center"><img src="docs/images/styles.svg" alt="Windows 11, macOS and Material 3 styles" width="100%"></p>

## Features

**Look**
- Three styles: Windows 11 (default), macOS and Material 3. Each one has its own light and dark palette, font, corners, switches and title bar
- Sizes of text, bubbles and the chat list
- Hide what you don't use: gifts, premium badges, stories, menu items

**Speed**
- Files start with several connections at once, messages are not held back by animations
- Partial and full energy saving, the app steps aside while it is in the background

**Network**
- Tor is built in, with obfs4, Snowflake and your own bridges. While it is on, the app has no other route out
- Switches for everything that connects to third-party servers

**Privacy**
- Encrypted text in ordinary chats, [how it works](docs/ENCRYPTION.md)
- Ghost mode: no read receipts, no online, no typing, silent story views
- Exif and GPS are removed from pictures before sending
- The device name and system that Telegram shows in the sessions list can be changed

**Assistant**
- Connect Gemini, OpenAI, Claude, OpenRouter, a local Ollama or any server with the same API
- It finds, reads, writes, edits and deletes messages on your request, and asks before every change. [Details](docs/ASSISTANT.md)

**Plugins**
- Runs exteraGram `.plugin` files, except the ones that change Android screens. [What works](docs/PLUGINS.md)

**Other**
- Up to 10000 messages can be selected, forwarded and deleted at once
- No telemetry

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
| Styles | four own palettes, own switches, title bar and rounded lists | `src/fa/veil/veil_look.cpp`, `tools/make-themes.ps1` |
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

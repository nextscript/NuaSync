<p align="center"><img src="icon.png" width="350" height="350"></p>


# NuaSync

**Send the sound of each Windows program to its own virtual audio cable.**

**English** · [Deutsch](docs/showcase/README.de.md) · [Español](docs/showcase/README.es.md) · [Français](docs/showcase/README.fr.md) · [Italiano](docs/showcase/README.it.md) · [Nederlands](docs/showcase/README.nl.md) · [Polski](docs/showcase/README.pl.md) · [Português (Brasil)](docs/showcase/README.pt_BR.md) · [Ελληνικά](docs/showcase/README.el.md) · [Türkçe](docs/showcase/README.tr.md) · [Русский](docs/showcase/README.ru.md) · [日本語](docs/showcase/README.ja.md) · [简体中文](docs/showcase/README.zh_CN.md)

**[⬇ Download](../../releases/latest)**

OBS, Discord and other programs then record each cable like a microphone: music, voice chat and game, neatly separated.

![Programs and their cables](docs/showcase/img/en/routing.png)

## Features

- **One program, one cable:** assign running programs with a click, or several at once.
- **You keep hearing everything:** by default the cable receives a copy while the original plays on.
- **Uses cables you already have:** pick an installed virtual cable such as VB-Matrix or VAudio from a list. NuaSync installs no driver.
- **Detects games:** games from Steam, Epic, GOG, Ubisoft, Battle.net and EA can go to a gaming cable automatically.
- **Master mix:** combine several cables, with level meters, volume, mute and local listening.
- **Warns about silence:** if no sound arrives at the other end of the cable, its card tells you.
- **Private:** no telemetry. Settings stay on your PC.

## Getting started

1. Run `NuaSync-Setup.exe`, or unzip `NuaSync-portable.zip` and start `NuaSync.exe`.
2. Choose an installed virtual cable on a card.
3. Choose that cable in the “Output” column next to a program.
4. In OBS or Discord, select the recording endpoint shown on the card as the microphone.

## 13 languages

NuaSync follows the Windows language. Under **Settings → Language** you can switch at any time, without a restart.

![Settings with language selection](docs/showcase/img/en/settings.png)

## Requirements

- Windows 10 version 2004 (build 19041) or later, 64-bit. Windows 11 has not been tested.
- At least one installed virtual audio cable.
- The setup is not digitally signed yet, so SmartScreen may show a warning.

## Good to know

- The copy arrives with a delay: about 95 ms measured with VAudio and 225 ms with VB-Matrix. OBS can compensate with its sync offset.
- Protected content (DRM) can be silent. Programs using ASIO or exclusive device access cannot be captured.
- Automatic game detection does not find every game; you can mark games by hand.

## More

[Bedienung](docs/BEDIENUNG.md) · [Installation](docs/INSTALLATION.md) · [Einschränkungen](docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](docs/BUILDING.md) · [Changelog](CHANGELOG.md) (English) · [License](LICENSE)

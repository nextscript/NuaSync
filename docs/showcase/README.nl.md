<img src="../../icon.png" alt="" width="96">

# NuaSync

**Stuur het geluid van elk Windows-programma naar een eigen virtuele audiokabel.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · **Nederlands** · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Downloaden](../../../../releases/latest)**

OBS, Discord en andere programma's nemen elke kabel op als een microfoon: muziek, voicechat en game, netjes gescheiden.

![Programma's en hun kabels](img/nl/routing.png)

## Functies

- **Eén programma, één kabel:** wijs actieve programma's met één klik toe, ook meerdere tegelijk.
- **Je blijft alles horen:** standaard krijgt de kabel een kopie en speelt het origineel verder.
- **Gebruikt kabels die je al hebt:** kies een geïnstalleerde virtuele kabel zoals VB-Matrix of VAudio uit een lijst. NuaSync installeert geen stuurprogramma.
- **Herkent games:** games van Steam, Epic, GOG, Ubisoft, Battle.net en EA kunnen automatisch naar een gamekabel.
- **Mastermix:** combineer meerdere kabels, met niveaumeters, volume, dempen en lokaal meeluisteren.
- **Waarschuwt bij stilte:** komt er aan het andere eind van de kabel geen geluid aan, dan zie je dat op de kaart.
- **Privé:** geen telemetrie. Instellingen blijven op je pc.

## Aan de slag

1. Start `NuaSync-Setup.exe`, of pak `NuaSync-portable.zip` uit en start `NuaSync.exe`.
2. Kies op een kaart een geïnstalleerde virtuele kabel.
3. Kies die kabel in de kolom ‘Uitvoer’ naast een programma.
4. Kies in OBS of Discord het opnameapparaat dat op de kaart staat als microfoon.

## 13 talen

NuaSync volgt de taal van Windows. Onder **Instellingen → Taal** kun je altijd wisselen, zonder opnieuw te starten.

![Instellingen met taalkeuze](img/nl/settings.png)

## Vereisten

- Windows 10 versie 2004 (build 19041) of nieuwer, 64-bits. Windows 11 is niet getest.
- Minstens één geïnstalleerde virtuele audiokabel.
- De installatie is nog niet digitaal ondertekend, dus SmartScreen kan een waarschuwing tonen.

## Goed om te weten

- De kopie komt met vertraging aan: gemeten ongeveer 95 ms met VAudio en 225 ms met VB-Matrix. OBS kan dit opvangen met de synchronisatieverschuiving.
- Beveiligde inhoud (DRM) kan stil zijn. Programma's met ASIO of exclusieve apparaattoegang kunnen niet worden opgenomen.
- De automatische herkenning vindt niet elke game; je kunt games met de hand markeren.

## Meer

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

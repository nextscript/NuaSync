<img src="../../icon.png" alt="" width="96">

# NuaSync

**Schicke den Ton jedes Windows-Programms auf ein eigenes virtuelles Audiokabel.**

[English](../../README.md) · **Deutsch** · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Herunterladen](../../../../releases/latest)**

OBS, Discord und andere Programme nehmen jedes Kabel wie ein Mikrofon auf: Musik, Sprachchat und Spiel, sauber getrennt.

![Programme und ihre Kabel](img/de/routing.png)

## Funktionen

- **Ein Programm, ein Kabel:** Weise laufende Programme mit einem Klick zu, auch mehrere auf einmal.
- **Du hörst alles weiter:** Das Kabel bekommt standardmäßig eine Kopie, das Original läuft weiter.
- **Nutzt vorhandene Kabel:** Wähle ein installiertes virtuelles Kabel wie VB-Matrix oder VAudio aus einer Liste. NuaSync installiert keinen Treiber.
- **Erkennt Spiele:** Spiele aus Steam, Epic, GOG, Ubisoft, Battle.net und EA können automatisch auf ein Gaming-Kabel gehen.
- **Master-Mix:** Fasse mehrere Kabel zusammen, mit Pegelanzeige, Lautstärke, Stummschaltung und lokalem Mithören.
- **Warnt bei Stille:** Kommt am anderen Ende des Kabels kein Ton an, zeigt es die Karte.
- **Privat:** Keine Telemetrie. Die Einstellungen bleiben auf deinem PC.

## Erste Schritte

1. Starte `NuaSync-Setup.exe` oder entpacke `NuaSync-portable.zip` und starte `NuaSync.exe`.
2. Wähle auf einer Karte ein installiertes virtuelles Kabel.
3. Wähle dieses Kabel in der Spalte „Ausgabe“ neben einem Programm.
4. Stelle in OBS oder Discord den auf der Karte gezeigten Aufnahme-Endpunkt als Mikrofon ein.

## 13 Sprachen

NuaSync folgt der Windows-Sprache. Unter **Einstellungen → Sprache** kannst du jederzeit umschalten, ohne Neustart.

![Einstellungen mit Sprachauswahl](img/de/settings.png)

## Voraussetzungen

- Windows 10 Version 2004 (Build 19041) oder neuer, 64 Bit. Windows 11 ist nicht getestet.
- Mindestens ein installiertes virtuelles Audiokabel.
- Das Setup ist noch nicht digital signiert, SmartScreen kann deshalb warnen.

## Gut zu wissen

- Die Kopie kommt verzögert an: gemessen etwa 95 ms mit VAudio und 225 ms mit VB-Matrix. OBS kann das über den Sync-Versatz ausgleichen.
- Geschützte Inhalte (DRM) können stumm sein. Programme mit ASIO oder exklusivem Gerätezugriff lassen sich nicht aufnehmen.
- Die Spiele-Erkennung findet nicht jedes Spiel; du kannst Spiele von Hand markieren.

## Mehr

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

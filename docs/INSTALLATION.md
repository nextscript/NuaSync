# Installation

**Voraussetzung:** Windows 10 Version 2004 (Build 19041) oder neuer, 64 Bit.

## Setup
1. Lade `NuaSync-Setup.exe` von der [Release-Seite](../../../releases/latest) herunter, starte sie und bestätige die Administrator-Abfrage.
2. Das Setup installiert alles Nötige selbst: Programm, Qt- und Visual-C++-Laufzeit. Ein virtuelles Audiokabel ist nicht enthalten; NuaSync verbindet sich mit einem, das schon installiert ist.

Die Datei hat noch keine digitale Signatur. Windows SmartScreen kann deshalb warnen.

Unbeaufsichtigt: `NuaSync-Setup.exe /S`, anderer Ordner mit `/D=C:\Pfad` als letztem Argument.

## Portable Version
Entpacke `NuaSync-portable.zip` in einen beschreibbaren Ordner und starte `NuaSync.exe`. Einstellungen liegen im Unterordner `config`.

## Deinstallation
Windows-Einstellungen → Apps → NuaSync → Deinstallieren. Entfernt werden nur NuaSync-Dateien. Deine virtuellen Kabel bleiben unverändert. Deine Einstellungen in `%LOCALAPPDATA%\NuaSync` bleiben, außer du stimmst dem Löschen zu.

Stand ein Programm bei „Direkt“ von Hand auf einem Kabel, prüfe danach seine Ausgabe im Windows-Lautstärkemixer.

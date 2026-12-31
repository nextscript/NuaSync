# Komponenten und Vorlagen Dritter

| Komponente | Quelle und Stand | Lizenz | Verwendung und Änderungen |
|---|---|---|---|
| Windows-driver-samples, `audio/simpleaudiosample` | https://github.com/microsoft/Windows-driver-samples, Commit `bc620750290b6bd463a8168ade5e54255ab9cac7` | MS-PL ([Text](licenses/Windows-driver-samples-MS-PL.txt)) | Grundlage des archivierten Treibers in `driver/cable`, nicht im Paket. Umbenannt; mehrere Instanzen; eigener Kabelpuffer statt Tongenerator und WAV-Ausgabe; Streamtransfer neu geschrieben; ein festes Format (48 kHz, Stereo, 32 Bit); WDF-, ETW- und Mikrofonteile entfernt |
| Windows-classic-samples, `ApplicationLoopback` | https://github.com/microsoft/Windows-classic-samples, Commit `434f6002bdf9cf9829406c3ff2b33387982d6168` | MIT ([Text](licenses/Windows-classic-samples-MIT.txt)) | Vorlage für die Aktivierung der Prozess-Aufnahme in `src/capture/capture_node.cpp`; neu geschrieben |
| EarTrumpet | https://github.com/File-New-Project/EarTrumpet, Commit `cbb786862c25755b5fbbde574dd2423494583a8f` | MIT ([Text](licenses/EarTrumpet-MIT.txt)) | Aufbau der nicht dokumentierten Schnittstelle `AudioPolicyConfig` in `src/routing/policy_config.cpp`; in C++ neu geschrieben |
| Qt 6.10.3 (Core, Gui, Widgets, Network, Svg) | https://download.qt.io/official_releases/qt/6.10/6.10.3/ | LGPL-3.0 ([LGPL](licenses/LGPL-3.0.txt), [GPL](licenses/GPL-3.0.txt)) | Unverändert, dynamisch gelinkt. Die DLLs lassen sich austauschen. In Qt enthaltene Fremdkomponenten stehen in den mitgelieferten Dateien `licenses/qt*.spdx` |
| Microsoft Visual C++ Runtime 14.44 | Visual Studio 2022 Build Tools | Microsoft-Softwarelizenz (weitergebbare Dateien) | Unverändert neben dem Programm |
| GoogleTest 1.15.2 | https://github.com/google/googletest, Commit `b514bdc898e2951020cbdca1304b75f5950d1f59` | BSD-3-Clause | Nur für Tests, nicht im Paket |
| NSIS | https://nsis.sourceforge.io | zlib/libpng | Erzeugt das Setup |

Nur gelesen, kein Code übernommen: AudioMirror (https://github.com/JannesP/AudioMirror, Commit `a9618d1ab4114e3e35e8e50ae804a4205315d1f2`, MIT).

Schaltflächensymbole kommen zur Laufzeit aus der Windows-Schrift „Segoe MDL2 Assets“ und werden nicht mitgeliefert. Programmsymbole liest NuaSync aus den jeweiligen Programmen.

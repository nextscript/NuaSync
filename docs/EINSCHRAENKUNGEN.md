# Bekannte Einschränkungen

- **Kein eigenes virtuelles Kabel.** NuaSync braucht für jedes Kabel ein bereits installiertes virtuelles Audiokabel.
- **Verzögerung:** Die Kopie kommt mit VAudio gemessen rund 95 ms nach dem Original, der Master rund 155 ms. VB-Matrix braucht mit eigener Verarbeitung etwa 225 ms. Das Projektziel von 40 ms ist nicht erreicht; allein die Aufnahme durch Windows kostet rund 17 ms. In OBS lässt sich das über den Sync-Versatz ausgleichen.
- **Kopie statt Umleitung:** Im Modus „Kopie“ bleibt das Original auf dem bisherigen Gerät hörbar.
- **Direkt** braucht meist einen Handgriff im Windows-Lautstärkemixer, manche Programme auch einen Neustart.
- **Geschützte Inhalte** (DRM) kann Windows als Stille liefern.
- **Programme mit exklusivem Gerätezugriff oder ASIO** lassen sich nicht aufnehmen.
- **Spiele-Erkennung** ist nicht vollständig. Die Steam-Bibliothek wurde auf einem echten PC eingelesen, Epic nur mit Beispieldateien. Für GOG, Ubisoft, Battle.net und EA fehlt ein Test mit echten Spielen.
- **Installationsdateien sind nicht signiert**, SmartScreen kann warnen.
- **Windows 11** ist nicht getestet.
- Alle Kabel arbeiten mit 48 kHz und Stereo.
- **Übersetzungen** wurden nicht von Muttersprachlern geprüft. Diese ausführlichen Anleitungen gibt es nur auf Deutsch.

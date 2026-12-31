# NuaSync bedienen

NuaSync schickt den Ton einzelner Programme auf virtuelle Kabel. OBS, Discord und andere Programme nehmen ein Kabel wie ein Mikrofon auf.

## Zuerst: ein Kabel wählen
NuaSync verwendet virtuelle Audiokabel, die auf deinem PC schon installiert sind. Klappe auf der Karte die Liste auf und wähle eines aus. Das passende Aufnahmegerät stellt NuaSync selbst ein; es steht unten auf der Karte unter „Aufnahme-Endpunkt“.

- Jedes Kabel lässt sich nur einmal verwenden. Belegte Kabel sind grau.
- „Kein Kabel“ löst die Auswahl wieder.
- Fehlt dein Gerät in der Liste, etwa bei Voicemeeter, wähle „Andere Geräte wählen …“ und gib Wiedergabe- und Aufnahmegerät selbst an.
- Zeigt die Karte **„Kein Ton am Ausgang“**, spielt NuaSync zwar auf das Kabel, am Aufnahmegerät kommt aber nichts an. Bei VB-Matrix und Voicemeeter musst du dort den Eingang mit dem Ausgang verbinden, zum Beispiel VBMatrix In 3 mit VBMatrix Out 3. Danach verschwindet die Meldung von selbst.

Für diese Prüfung vergleicht NuaSync die Pegel, während ein Programm spielt. Bis das Ergebnis feststeht, hört es kurz am Aufnahmegerät mit; gespeichert wird nichts.

## Programme zuweisen
1. Öffne **Audio-Routing**. „Audio aktiv“ zeigt Programme mit Ton, „Alle“ zeigt jedes laufende Programm.
2. Wähle in der Spalte **Ausgabe** das Kabel. Für mehrere Programme setzt du Häkchen, wählst unten das Ziel und klickst auf „Zuweisen“.
3. „Rückgängig“ nimmt die letzte Zuweisung zurück. „Standard“ löst das Programm vom Kabel.

Ein Rechtsklick zeigt weitere Befehle: stummschalten, Lautstärke, als Spiel markieren, ausschließen.

## Kopie oder Direkt
| | Kopie | Direkt |
|---|---|---|
| Was passiert | Das Kabel bekommt eine Kopie, das Original läuft weiter | Das Programm spielt nur auf dem Kabel |
| Du hörst das Programm | wie bisher | nur mit „Lokal mithören“ |
| Einrichtung | automatisch | Kabel im Windows-Lautstärkemixer als Ausgabe wählen |

„Automatisch“ nimmt die Kopie, wenn Windows das unterstützt. Umschalten kannst du per Rechtsklick unter **Übertragung**. Die Option „Direktes Umleiten (experimentell)“ stellt die Windows-Ausgabe für dich um. Sie nutzt eine Schnittstelle, die Microsoft nicht dokumentiert.

## Kabelkarten
- **Name:** Doppelklicke darauf, tippe den neuen Namen und bestätige mit Enter. Esc bricht ab.
- **Mülleimer (oben rechts):** löscht das Kabel nach einer Rückfrage. Der Master lässt sich nicht löschen. Neue Kabel legst du mit „Kabel hinzufügen“ an.
- **Lautstärke, Stumm:** gelten für das ganze Kabel, auch für dessen Anteil im Master.
- **Lokal mithören:** gibt das Kabel zusätzlich auf einem Gerät deiner Wahl aus. NuaSync pausiert das Mithören, wenn das Original dort schon zu hören ist.
- **An Master senden:** mischt das Kabel in den Master. Nimm in OBS entweder den Master oder die einzelnen Kabel auf, sonst ist der Ton doppelt.
- **Spiele automatisch zuweisen:** Erkannte Spiele landen auf diesem Kabel. Das geht nur für ein Kabel gleichzeitig. Programme auf der **Blacklist** bleiben außen vor. Eine Zuweisung von Hand hat immer Vorrang.

## Spiele
NuaSync erkennt Spiele aus installierten Bibliotheken (Steam, Epic, GOG, Ubisoft, Battle.net, EA). „Spiel?“ bedeutet: vielleicht ein Spiel, es wird nicht automatisch zugewiesen. Mit „Als Spiel markieren“ oder „Ist kein Spiel“ legst du es fest.

## Sprache
NuaSync übernimmt die Sprache von Windows. Unter **Einstellungen → Sprache** wählst du eine der 13 Sprachen selbst; die Umstellung gilt sofort. „Automatisch“ folgt wieder Windows. Gibt es deine Windows-Sprache nicht, erscheint NuaSync auf Englisch. Nicht umbenannte Kabel („Kabel A“, „Kabel B“) heißen in jeder Sprache passend, eigene Namen bleiben unverändert.

## Tastatur
Strg+1 bis Strg+3 wechselt die Seite, Strg+F sucht, Leertaste setzt ein Häkchen, Eingabe öffnet die Zielauswahl, Strg+Z macht rückgängig.

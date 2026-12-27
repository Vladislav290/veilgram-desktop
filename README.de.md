<p align="center"><img src="docs/images/banner.svg" alt="Veilgram" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [Беларуская](README.be.md) · **Deutsch** · [Español](README.es.md) · [Français](README.fr.md)

Veilgram ist ein inoffizieller Telegram-Client für Windows: privat, schnell und quelloffen. Es gibt auch eine [Version für Android](https://github.com/Vladislav290/veilgram-android).

| Stil Windows 11 | Stil macOS, dunkel |
| --- | --- |
| ![Stil Windows 11](docs/images/screen-windows.png) | ![Stil macOS, dunkel](docs/images/screen-mac-dark.png) |
| **Stil und Design** | **Stil macOS, Einstellungen** |
| ![Stil und Design](docs/images/screen-material-settings.png) | ![Stil macOS, Einstellungen](docs/images/screen-mac-settings-dark.png) |

## Was er kann

**Privatsphäre**
- Geistmodus: keine Lesebestätigungen, kein „online“, kein „schreibt“, keine Story-Aufrufe. Jeder Punkt einzeln
- Verschlüsselter Text in gewöhnlichen Chats: Ihr vereinbart einen Satz, und sonst kann niemand mitlesen, [so funktioniert es](docs/ENCRYPTION.md) (Englisch)
- Tor ist eingebaut, mit obfs4, Snowflake und eigenen Brücken. Solange es an ist, hat die App keinen anderen Weg ins Netz
- Ein erfundenes Gerät in der Sitzungsliste: Name, System, Sprache, Zeitzone
- Schutz vor Ausspäh-Bots: zeigt, was Fremde sehen, und schließt es mit einem Klick
- Exif und Koordinaten werden vor dem Senden aus Bildern entfernt
- Server von Dritten (Player, Karten, Mini-Apps, Übersetzer) lassen sich einzeln abschalten, mit einer Liste erlaubter Seiten
- Die Fenster lassen sich vor Bildschirmfotos, Aufnahmen und Bildschirmfreigabe verbergen
- Keine Telemetrie

**Chats**
- Von anderen gelöschte Nachrichten bleiben, bis du die App schließt
- Stummgeschaltete Wörter: Nachrichten damit werden verdeckt, reguläre Ausdrücke gehen auch
- Bis zu 10000 Nachrichten auf einmal auswählen, weiterleiten und löschen
- Überflüssiges verschwindet: Geschenke, Premium-Abzeichen, Storys, Menüpunkte

**Assistent**
- Verbinde Gemini, OpenAI, Claude, OpenRouter, ein lokales Ollama oder jeden Server mit derselben API
- Er findet, liest, schreibt, ändert und löscht Nachrichten auf Wunsch und fragt vor jeder Änderung

**Plugins**
- Führt `.plugin`-Dateien von exteraGram aus, außer denen, die Android-Bildschirme ändern
- Dabei sind: automatische Antwort, Typografie, Textbausteine, Erinnerungen, saubere Links

**Aussehen**
- Drei Stile: Windows 11, macOS und Material 3, jeder mit eigener Schrift, Ecken, Schaltern und Titelleiste
- Designs Lavendel, Veilchen, AMOLED, Mitternacht und Sonnenuntergang für jeden Stil
- Größe von Text, Nachrichtenecken und Chatliste

**Tempo und Akku**
- Dateien beginnen mit einer, vier oder acht Verbindungen, Nachrichten warten nicht auf Animationen
- Teilweises und volles Energiesparen, im Hintergrund tritt die App zurück

Alles steht oben in den Einstellungen, in sieben Sprachen, passend zur Sprache von Telegram.

## Installation

Lade die Zip-Datei aus den [Releases](https://github.com/Vladislav290/veilgram-desktop/releases), entpacke sie und starte `Veilgram.exe`. Die Daten liegen neben dem Programm, Telegram Desktop bleibt unberührt. Windows 10 oder 11, x64. Die Builds sind nicht signiert, deshalb fragt SmartScreen beim ersten Mal nach.

Bauen und Aufbau stehen in der [englischen Fassung](README.md#build).

# Saber Web-App

Die erste Version der App konfiguriert das Lichtschwert über einen nur bei Bedarf aktiven
WLAN-Access-Point. Sie verwendet HTTP für die Seite und WebSockets für alle Aktionen.
Die Oberfläche ist vollständig lokal: keine Cloud, keine CDNs und keine Internetverbindung.

## Verbinden und beenden

1. Die Klinge ausschalten, das System aber eingeschaltet lassen.
2. Den Taster bei vollständig eingefahrener Klinge **zwei Sekunden** halten. Die Taster-LED blinkt.
   Sobald der Access Point bereit ist, leuchtet die einzelne Debug-WLED schwach cyan.
   Nach dem Abschalten des WLANs erlischt sie wieder. Bestehende Fehlerfarben haben Vorrang.
3. Das Handy mit **`LED-Saber-XXXXXX`** verbinden. Das Passwort steht in der lokalen Secrets-Datei (siehe `docs/configuration.md`).
4. Trotz „Kein Internet“ im WLAN bleiben und **`http://192.168.4.1`** öffnen.
5. In der Werkstatt Profile auswählen, duplizieren, benennen und bearbeiten. Die Font-Reihenfolge
   lässt sich mit den Pfeilen ändern.
6. **Änderungen speichern** schreibt auf die SD-Karte. **WLAN beenden** bietet Speichern oder
   Verwerfen an. Die gespeicherten Einstellungen werden anschließend übernommen.

Ein kurzer Tastendruck oder erneutes Halten für zwei Sekunden beendet den App-Modus ebenfalls.
Dabei gehen Änderungen seit dem letzten Speichern verloren. Der vorhandene mittellange Druck
schaltet das gesamte System weiterhin aus. Loslassen nach der WLAN-Aktivierung löst keine zweite
Aktion aus. Die bestehende Lockup-/Tip-Drag-Belegung bei eingeschalteter Klinge bleibt bestehen.

Ein kurzer Druck schaltet die Klinge weiterhin ohne Doppelklick-Wartezeit ein.
Der Taster wird direkt am GPIO mit 20 ms Entprellung gelesen, auch wenn ein
Interrupt verpasst wurde. Ein während des Einfahrens begonnener Haltedruck bleibt
gültig; WLAN startet erst bei vollständig eingefahrener Klinge. Die Zwei-Sekunden-
Schwelle wird auch beim Loslassen geprüft, ohne zusätzliche obere Zeitgrenze.

Solange ein Gerät mit dem Access Point verbunden ist, läuft die Sitzung ohne Zeitlimit. Ohne
verbundenes Gerät endet sie nach **drei Minuten**; die Frist beginnt beim Start und nach dem
Trennen des letzten Geräts von Neuem. Damit bleibt nach einem kurzen Verbindungsabbruch Zeit zum
Wiederverbinden. WebSocket-Pings und reine Statusabfragen ändern daran nichts. Die Seite verbindet
sich nach einem Abbruch selbstständig neu – auch beim Zurückkehren aus dem Hintergrund – und lädt
sich nach einem Firmware-Update automatisch neu, sobald das Lichtschwert wieder erreichbar ist.
Schreibende Befehle werden dabei nicht wiederholt.

Das Passwort lässt sich beim Kompilieren über `SABER_AP_PASSWORD` überschreiben. Es muss die
Anforderungen eines WPA2-Passworts erfüllen (8–63 Zeichen). Standardmäßig sind zwei WLAN-Clients
zugelassen. Ein Captive Portal ist nicht enthalten. OTA lässt sich in den Einstellungen für
fünf Minuten freigeben; Ablauf, Upload und Grenzen stehen in [OTA.md](OTA.md).

## Profile und Soundfonts in der App

Der Einrichtungsassistent ist ausschließlich über die Profilsammlung erreichbar.
Unter **Profile** liegen die Sammlung sowie **Neu erstellen**, **Duplizieren**
und **Aktuelles Profil bearbeiten**. Die Einstellungen enthalten weiterhin
Font-Reihenfolge, OTA und WLAN-Abschaltung.

Der Assistent führt durch Name/Soundfont, Farbe/Effekt/Helligkeit und schließlich
Lautstärke/Zusammenfassung. Ein neues Profil startet unabhängig von vorhandenen
Profilen mit Blau, ruhiger Klinge, 100 % Helligkeit und 30 % Lautstärke.
Duplizieren übernimmt die bisherigen Werte als bearbeitbare Vorlage. Bis zum
abschließenden **Profil anlegen** bleiben alle Eingaben lokal; Abbrechen legt
kein Profil an. Danach sichert **Speichern** die Änderung auf der SD-Karte.

Im Sound-Menü enthält das Dropdown jeden beim WLAN-Start auf der SD gefundenen
Font. Bei eigenen Profilen ändert es nur die Font-Zuordnung. Bei Basisprofilen
öffnet die Wahl eines anderen Fonts den Assistenten für eine eigene Variante;
das Basisprofil behält seine feste Zuordnung. Der ESP validiert Font und
Profilfelder gemeinsam vor der Übernahme. Bestehende gespeicherte Profile bleiben
kompatibel; Original-Konfigurationen und Audiodateien bleiben unverändert.

Die Effektvorschau unterscheidet globales Pulsieren, lokales sanftes Funkeln,
einen zwanzigsekündigen Farbzyklus und wandernde Regenbogenbänder im Schein einer
weißen Klinge. Sie ist eine visuelle Annäherung: profilspezifische Pulse-/Sparkle-
Parameter aus der Font-Konfiguration werden bisher nicht zum Browser übertragen.
Die echten Klingen- und Audioeffekte werden nicht verändert.
Beim Pulsieren bleibt die Vorschau zwischen 80 und 100 % ihrer eingestellten
Helligkeit, damit der weiße Kern auch in den dunkleren Phasen hell bleibt.

Funkeln wird an 130 festen LED-Positionen gezeichnet: unabhängige Zufallswerte
alle 100 ms, weich überblendet und auf kleine Helligkeitsänderungen begrenzt.
Es gibt keine vertikal wandernde Textur und kein globales Abdunkeln. Bei
verdeckter, ausgeschalteter oder durch „Bewegung reduzieren“ deaktivierter
Vorschau pausiert die Animation.

## Was die erste Version verändert

- Klingenfarbe, Helligkeit der Grundfarbe, Master-Lautstärke und Idle-Effekt pro Profil.
- Ein Basisprofil für jeden SD-Soundfont sowie bis zu 32 eigene Varianten insgesamt.
- Reihenfolge der vorhandenen Fonts für die Twist-Geste.
- Name und Auswahl des Profils. Ein Basisprofil pro Font bleibt erhalten; eigene Kopien können
  gelöscht werden. Beim normalen Wechsel auf einen anderen Font wird dessen Basisprofil verwendet.

Der Griff und die Klinge in der App sind eine **Display-Vorschau**. Auch der Vorschau-Taster steuert
nur die Darstellung. Die echte Klinge bleibt aus, und Audio wird während der WLAN-Sitzung pausiert.
Beim Verlassen wird der ausgewählte Font mit dem bestehenden Ladepfad neu geladen; seine Ansage
kann wieder abgespielt werden. Das Lichtschwert zündet dabei nicht automatisch.

Die ursprünglichen `/lightsaber/<font>/config.json` und alle WAV-Dateien werden nicht geschrieben.
Die App speichert ihre kleinen Overrides in **`/saber-app.json`**. Beim Fontwechsel wird zuerst die
ursprüngliche Konfiguration geladen, danach werden ausschließlich Name, RGB, Helligkeit, Master-Lautstärke und
Idle-Effekt des App-Profils übernommen. Winkel, Soundfaktoren, Filter und Timings bleiben im
bisherigen Konfigurationsformat. Zusätzliche WAV-Uploads und ein Editor für sämtliche Parameter
sind noch nicht enthalten.

Beim Speichern wird zunächst `/saber-app.tmp` geschrieben, geschlossen und wieder gelesen. Erst
nach erfolgreicher Prüfung wird die bisherige gültige Datei nach `/saber-app.bak` verschoben und
die neue Datei installiert. Ein fehlgeschlagener Austausch stellt die vorherige Datei wieder her.
Beim Start dient die Sicherung als Rückfall, falls die Hauptdatei fehlt oder ungültig ist. Das ist
eine Wiederherstellungsstrategie für FAT, keine Garantie gegen jede Form von SD-Karten-Ausfall.
Ungespeicherte Änderungen bleiben im RAM und werden beim Beenden/Timeout auf den letzten
Speicherstand innerhalb der Sitzung zurückgesetzt.

Beim Öffnen des WLAN-Modus wird die SD-Liste mit dem vorhandenen Scanner erneut gelesen.
Die durchsuchbare Bibliothek zeigt alle erkannten Fonts; die Kürzung auf 32 Basisprofile entfällt.
Neue Fonts bekommen ein Basisprofil. Die Firmware nutzt weiterhin 8-Bit-Font-Indizes (höchstens 255
Verzeichnisse); der freie ESP-RAM begrenzt sehr große Kataloge zusätzlich. JSON-Pools wachsen mit
dem Katalog. Einzelne `moveFont`-Befehle halten Umordnungsanfragen unter der 1024-Byte-Grenze.

Die Font-Verzeichnisliste wird durch das Umordnen in der App nicht umsortiert. Dadurch behalten die bisherigen EEPROM-Indizes
ihre Bedeutung; `nextFont()` und `previousFont()` schlagen den nächsten Index in der separaten
Reihenfolgeliste nach. Neue Fonts werden an diese Liste angehängt, entfernte übersprungen.

## Lokaler HTML-Simulator

Für eine vom iPhone-Home-Bildschirm startbare Offline-Demo siehe [PWA.md](PWA.md).
`python tools/build_pwa.py` erzeugt dafür das separat per HTTPS auszuliefernde
Paket `dist/pwa/`. Die ESP-Seite und der bisherige Simulator bleiben verfügbar.

**`tools/simulator.html` kann direkt im Browser geöffnet werden.** Er enthält dieselbe Oberfläche
wie die Firmware und benötigt weder ESP noch Server. Beispielprofile werden lokal im Browser
gespeichert. Ein eigener Simulator-Balken bietet Verbindungsabbruch, Sitzungsende, Neustart und
einen absichtlich fehlschlagenden SD-Schreibzugriff an. Die dargestellten Fonts sind Beispieldaten.

Nach Änderungen an `web/`:

```sh
python tools/build_web.py
```

Für eine automatisch aktualisierte Entwicklungsvorschau:

```sh
python tools/preview.py --port 8000
```

Danach `http://127.0.0.1:8000/` öffnen; nach Änderungen die Seite neu laden. Unter `/mobile` steht
eine Vorschau in einem 390 Pixel breiten Frame bereit. Beenden mit Strg+C.

## Codeaufteilung

| Datei | Aufgabe |
| --- | --- |
| `src/app_mode.cpp` | WLAN-Lebenszyklus, temporäre Netzwerk-Task, Queues, WebSocket-Protokoll |
| `include/app_session.h` | Drei-Minuten-Nachlaufzeit ohne verbundenes Gerät; verbundene Geräte halten die Sitzung offen, überlaufsicher |
| `src/app_profiles.cpp` | Profilverwaltung, Validierung, SD-Speicherung, Font-Reihenfolge |
| `src/app_ota.cpp` | Zeitfenster, Passwort, Fortschritt und Transfersteuerung im Netzwerk-Task |
| `web/index.html` | Mobile Struktur, freigestellter Griff und Sound-Bibliothek |
| `web/styles.css` | Responsive Gestaltung, Display-Effekte |
| `web/app.js` | Gemeinsamer Client mit Bestätigungen, Entwürfen und Wiederverbindung |
| `tools/simulator.js` | Lokaler Ersatz für die WebSocket-Verbindung mit demselben Nachrichtenformat |
| `tools/build_web.py` | Erzeugt die gzip-Seite im Flash-Header und den eigenständigen HTML-Simulator |

Der PlatformIO-Pre-Build erzeugt `include/generated/app_page.h` automatisch aus `web/`.
Der Header wird nicht versioniert; der eigenständige Simulator wird mitgeführt. Die UI-Dateien
sind die gemeinsame Quelle für ESP und Simulator. Kein Frontend-Paketmanager ist erforderlich.

Die Oberfläche ist eine mobile Hochkant-App, auch auf großen Bildschirmen. Sound, Effekte und
Profilverwaltung öffnen sich als Bottom Sheets. Der Taster auf dem dargestellten Griff schaltet
nur die Display-Vorschau. Helligkeit skaliert die Grundfarbe beim Übernehmen; separate
Flash-/Spezialeffekte behalten ihre bisherigen Farben und Pegel. Alte App-Profile ohne
Helligkeitsfeld bleiben mit 100 % unverändert.

Für iOS werden ein 180-Pixel-Touch-Icon, Favicon, Manifest und Standalone-Metadaten mitgeschickt.
[Icon-Dateien, Generierungs-Prompt und Home-Bildschirm-Einrichtung](ICON_ASSETS.md).
Im Simulator ist der 78-%-Akkustand ausdrücklich ein Beispielwert. Auf dem ESP wird die
Batteriespannung unmittelbar vor dem Start des Access Points gemessen und als Momentaufnahme
angezeigt; während WLAN aktiv ist, liefert ADC2 keine Werte. Die Verbindungsanzeige meldet den
WebSocket-Zustand, keine gemessene WLAN-Signalstärke.

Das Transportmuster orientiert sich an
[gps-speedometer](https://github.com/TheNextVision/gps-speedometer): HTTP auf Port 80, WebSockets
auf Port 81 und ein lokaler Simulator. Die zusätzliche Abhängigkeit ist
`links2004/WebSockets@2.7.2`.

## Tasks und bestehende Pipelines

Die bisherige Verteilung bleibt erhalten: Audio/IMU/Bedienung im Hauptloop auf Core 1, Blade-Task
auf Core 0. Nur während der App-Sitzung kommt eine Netzwerk-Task auf Core 0 hinzu (Priorität 1,
8 KB Stack). Sie besitzt sämtliche HTTP- und WebSocket-Objekte. Ihre Callbacks lesen und schreiben
weder `cfg` noch WAV-Dateien oder die SD-Karte.

Anfragen wandern über eine begrenzte Queue zum Hauptloop. Dieser validiert und verarbeitet die
Profilbefehle. Antworten wandern über eine zweite Queue zurück. Währenddessen läuft `playWavs()`
unverändert weiter und liefert bei gestoppten Kanälen Stille. Webdateien kommen aus dem internen
Flash. Nach dem Schließen der Server und dem Abschalten von WLAN werden die Queues freigegeben,
die Netzwerk-Task beendet und die gespeicherten Einstellungen über `setCurrentFont()` übernommen.
Bewegungsgesten bleiben zusätzlich eine Sekunde nach dem Verlassen gesperrt.

**GPIO 13 gehört beim klassischen ESP32 zu ADC2.** Während der Access Point aktiv ist, besitzt der
Wi-Fi-Treiber ADC2; eine Live-Messung ist deshalb nicht möglich. Die App misst die Spannung
unmittelbar vor dem WLAN-Start und zeigt sie als Momentaufnahme an. Der vorhandene Batteriecheck
beim Fontladen läuft erst nach der bestätigten WLAN-Abschaltung. Für einen live aktualisierten
Akkustand müsste der Spannungsteiler auf einen ADC1-Eingang (GPIO32–39) gelegt werden. Die
Firmware erkennt das am konfigurierten Pin, wählt die passende ADC-Kalibrierung und misst dann
während der Sitzung alle fünf Sekunden live nach; die Anzeige kennzeichnet das als „Live-Messung“.

## WebSocket-Protokoll

Anfragen sind JSON mit einer numerischen `id` und `action`; maximal 1024 Bytes, unfragmentierter Text.
Eine passende Antwort lautet `{"type":"result","id":1,"ok":true}` oder enthält `ok:false` und
`error`. Schreibende Aktionen werden erst nach Bestätigung als erfolgreich behandelt.

| Aktion | Weitere Felder |
| --- | --- |
| `getState` | keine |
| `selectProfile` | `profileId` |
| `updateProfile` | `profile: {id, name, font, color:"#rrggbb", brightness:0..255, volume:0..1, effect:0..4}`; Basisprofile behalten ihren Font |
| `createProfile` | `profile` für ein neues Profil; optional `sourceId` zum Duplizieren |
| `deleteProfile` | `profileId`, nur eigene Profile |
| `reorderFonts` | `fontOrder`, jedes vorhandene Verzeichnis genau einmal |
| `moveFont` | `font`, `offset:-1` oder `offset:1` |
| `otaEnable` | `password`, nur bei gespeichertem Zustand |
| `otaDisable` | keine, nur ohne laufenden Transfer |
| `save` | keine |
| `close` | `save:true` speichert zuerst; bei Fehler bleibt die Sitzung offen |

`state` liefert Profile, Reihenfolge, Auswahl, `dirty` und Sitzungsdaten. `session` liefert einmal
pro Sekunde die verbleibende Zeit; `closing` kündigt die Abschaltung an. Der Transport bestätigt
auch reine Statusabfragen, diese zählen jedoch nicht als Bedienaktivität.

`state.ota` und die Nachricht `type:ota` enthalten `active`, `pending`, `busy`, `seconds`,
`progress` und `error`. Während OTA gelten die in [OTA.md](OTA.md) beschriebenen Sperren und
abweichenden Timeout-Regeln. Ein tatsächlicher Upload-Test steht weiterhin aus.

## Prüfung

```sh
pio run -e main_lightsaber_esp32
python tools/test_app.py
python tools/test_ota.py
node test/host/test_simulator.cjs
node --check web/app.js
node --check tools/simulator.js
python tools/test_web.py
python tools/test_buttons.py
node --check web/profile_wizard.js
```

Die Hosttests kompilieren die echte `app_profiles.cpp` gegen einen kleinen SD-Adapter und benötigen
`g++` sowie die durch PlatformIO installierte ArduinoJson-Abhängigkeit. Sie prüfen unter anderem
Zeitüberlauf, harte Sitzungsgrenze, unveränderte Font-Dateien, Normalisierung, Reihenfolge,
Schreibfehler, wiederholte Rename-Fehler, Sicherungswiederherstellung sowie 43 Fonts mit 32 eigenen Varianten.

Die Hardwareprüfung steht noch aus. Vor einem Commit auf dem Gerät prüfen:

1. Bisherige Zündung, Retraktion, Twist-Fontwechsel, Lockup, Tip-Drag und Systemabschaltung.
2. WLAN nur bei eingefahrener Klinge: zwei Sekunden halten, loslassen, verbinden; die Klinge bleibt aus.
3. Mehrere WLAN-Sitzungen hintereinander, inklusive Handy-Abbruch und automatischem Timeout.
4. Farbe/Lautstärke/Profil/Reihenfolge speichern, WLAN beenden, zünden, ausschalten und neu starten.
5. Danach SmoothSwing/Audio wie bisher prüfen sowie Stromaufnahme mit und ohne WLAN messen.

Der serielle Monitor meldet beim Start den freien Heap und beim Ende die verbleibende
Netzwerk-Stackreserve. Es wurde kein automatisches Flashen oder Hardwaretest durch den Simulator
ersetzt.


### Temporäre Diagnose für den WLAN-Ausstieg / SD-Startfehler

`src/runtime_diagnostics.cpp` hält Ablaufmarken in RTC-RAM. Bei einem SD-Initialisierungsfehler
schreibt `runtimeDiagnosticsCaptureSdFailure()` vor der fatalen Fehlerschleife einen
versionierten Datensatz in den separaten NVS-Namensraum `saber-diag`, Schlüssel `sd-fault`.
Ein gültiger erster Datensatz bleibt unverändert: keine weiteren Diagnose-Schreibvorgänge
bei wiederholten Fehlern, normalen Starts, WLAN-Sitzungen oder beim Öffnen der Debug-Seite.
Der bestehende EEPROM-Speicher für den Fontindex wird hierfür nicht verwendet.

Die Debug-Seite zeigt den gespeicherten Neustartgrund und, falls RTC-RAM erhalten war,
die letzten Hauptprogramm-/Netzwerkschritte vor diesem Neustart. Bei vollständigem
Stromverlust vor dem Fehler sind diese Ablaufmarken nicht rekonstruierbar. Der persistierte
Fehlerdatensatz übersteht nachfolgendes Ausschalten. Ein Fehler vor oder während des
Flash-Schreibens kann nicht garantiert aufgezeichnet werden. Die Firmware muss mindestens
einmal erfolgreich bis zum WLAN-Modus starten, damit der Datensatz in der Web-App lesbar ist.

Nach der Fehlersuche den Capture-Aufruf in `sdCardInit()` und den temporären Diagnosebaustein
entfernen; alternativ deaktiviert `-DSABER_PERSISTENT_DIAGNOSTICS=0` sämtliche diagnostischen
NVS-Zugriffe. Das deaktiviert keine bestehenden EEPROM-Schreibvorgänge der Fontauswahl.
Ein vorhandener Datensatz wird beim normalen Betrieb weder gelöscht noch zurückgesetzt.
Prüfung: `python tools/test_runtime_diagnostics.py`.

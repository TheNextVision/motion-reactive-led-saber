# Firmware per WLAN aktualisieren

Wie im [Speedometer-Projekt](https://github.com/TheNextVision/gps-speedometer/blob/main/OTA.md)
wird OTA in der Web-App freigeschaltet. **PlatformIO auf dem Computer überträgt die Firmware**;
die App bietet keinen Browser-Dateiupload. Es wird nichts automatisch geflasht.

1. Diese Firmware zunächst einmal per USB installieren. Der normale Build bleibt
   `main_lightsaber_esp32`, mit der vorhandenen Partitionstabelle und zwei App-Slots.
2. WLAN-Modus bei ausgeschalteter Klinge aktivieren (Taster zwei Sekunden halten).
   Computer und Handy mit dem Saber-WLAN verbinden; `http://192.168.4.1` öffnen.
3. Profiländerungen speichern. Unter **Einstellungen → Firmware-Update** ein eigenes
   Sitzungspasswort setzen und OTA für fünf Minuten aktivieren.
4. Auf dem Computer das Passwort in die Umgebung übernehmen und ausführen:

   ```sh
   set THENEXTVISION_OTA_PASSWORD=<ota-password>      # Windows CMD
   export THENEXTVISION_OTA_PASSWORD=<ota-password>   # bash
   pio run -e main_lightsaber_ota -t upload
   ```

   Das Environment verwendet `192.168.4.1` und ESP32-OTA-Port 3232. Das Passwort
   wird aus `THENEXTVISION_OTA_PASSWORD` gelesen; `platformio.ini` enthält keines.
   Erlaubt sind 8–64 sichtbare ASCII-Zeichen ohne Leerzeichen.
5. Die App zeigt Fortschritt und Fehler. Nach erfolgreicher Prüfung startet das Lichtschwert neu;
   OTA und WLAN sind danach wieder aus. Zum Verbinden WLAN erneut aktivieren und die Seite neu laden.

## Zeitfenster, Sperren und Architektur

OTA ist nach jedem Boot und bei jeder neuen WLAN-Sitzung aus. Ohne laufenden Transfer endet die
Freigabe nach fünf Minuten und lässt sich vorher in der App deaktivieren. Das Passwort wird nur
für die Sitzung übergeben, weder auf SD gespeichert noch in Statusmeldungen oder im Serial-Monitor
ausgegeben. Fortschritt und Fehler gehen als WebSocket-Nachricht `type:ota` an die App.

Während OTA sind Profil-/SD-Schreibaktionen sowie der mittellange Ausschalt-Tastendruck gesperrt.
Ein kurzer Tastendruck beendet WLAN, sofern gerade kein Transfer läuft; während des Transfers
wird auch dieser ignoriert. OTA hält die Drei-Minuten-Nachlaufzeit offen, falls das Handy die
Verbindung verliert. Eine feste Zehn-Minuten-Grenze gibt es nicht mehr: Ein verbundenes Gerät hält
die Sitzung offen, und ein laufender Transfer darf immer fertig werden.

Der Netzwerk-Task auf Core 0 besitzt ArduinoOTA. Steuerbefehle gelangen über eine Queue dorthin;
Status und Sperren werden atomar geteilt. Die bestehende Audio-Pipeline bleibt im pausierten App-Modus.
Nach erfolgreichem Transfer bleiben die Sperren bis zum verzögerten Neustart aktiv. Fehler aktivieren
die unvollständige Firmware nicht; die App erlaubt einen erneuten Versuch.

Nur App-Firmware ist zugelassen. ArduinoOTA-Dateisystem-Uploads werden im Start-Callback vor dem ersten
Schreibblock abgebrochen. Die SD-Karte, Soundfonts und ihre Konfigurationen werden nicht aktualisiert.
Ein gültiges ESP32-Image wird nicht als speziell für dieses Lichtschwert passend erkannt: ausschließlich
Firmware aus diesem Projekt mit unverändertem Flash-Layout hochladen.

Stabile Versorgung und WLAN-Reichweite beibehalten. Die Firewall des Upload-Rechners muss die
Rückverbindung des ESP erlauben. Passwortauthentifizierung verschlüsselt den Transfer nicht; das
Saber-WLAN ist ein lokales, vertrauenswürdiges Gerätenetz. Der WebSocket-Handshake akzeptiert nur
die Origin der ausgelieferten App (`http://192.168.4.1`).

## Prüfung

`python tools/test_ota.py` testet die echte Steuerung mit Queue-, ArduinoOTA- und Netzwerkadaptern:
Passwort, Aktivierung, Ablauf, Transfersperre, Fortschritt, Fehler, Dateisystem-Ablehnung, fehlenden
App-Slot und Neustart-Verzögerung. `node test/host/test_simulator.cjs` prüft das Simulator-Protokoll.
**Demo-Transfer starten** führt den Ablauf im Simulator vor, ohne eine Firmware zu schreiben.

Build und Hosttests ersetzen keinen echten Upload-Test. Weder ein OTA-Transfer noch Stromausfall-
oder Firewall-Verhalten wurden auf dem Gerät geprüft.

Referenzen: [Speedometer-Implementierung](https://github.com/TheNextVision/gps-speedometer/blob/main/src/main.cpp),
[ESP32 ArduinoOTA API der gepinnten Version](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/ArduinoOTA/src/ArduinoOTA.h).

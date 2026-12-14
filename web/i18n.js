/* Translate interface text and accessibility labels, never SD/user content.
   Retain German originals so switching back is lossless, including live updates. */
(() => {
  'use strict';
  const words = {
    'Ausgewählt:':'Selected:',
    'Simulator mit Beispieldaten. Am Lichtschwert erscheinen hier die Soundfonts deiner SD-Karte.':'Simulator with sample data. On your saber, the soundfonts from your SD card appear here.',
    'Gespeicherter SD-Fehler':'Stored SD failure',
    'Erster SD-Initialisierungsfehler gespeichert.':'First SD initialization failure recorded.',
    'Kein SD-Fehler gespeichert.':'No SD failure recorded.',
    'Neustartgrund beim SD-Fehler':'Reset reason at SD failure',
    'Hauptprogramm vor diesem Neustart':'Main program before that reset',
    'Netzwerk vor diesem Neustart':'Network before that reset',
    'Temporäre Diagnose: Nur der erste SD-Initialisierungsfehler wird einmalig in Flash gespeichert. Normale Starts und WLAN-Sitzungen schreiben keine Diagnose in Flash oder EEPROM.':'Temporary diagnostics: only the first SD initialization failure is stored once in flash. Normal boots and Wi-Fi sessions never write diagnostics to flash or EEPROM.',
    'Die laufende Ablaufspur nutzt RTC-RAM und geht bei Stromverlust verloren. Der gespeicherte SD-Fehler bleibt erhalten.':'The live trace uses RTC RAM and is lost on power loss. The stored SD failure is retained.',
    'Neustart-Diagnose':'Reset diagnostics','Neustartgrund':'Reset reason',
    'Letzter Hauptprogramm-Schritt vor Neustart':'Last main program step before reset',
    'Letzter Netzwerk-Schritt vor Neustart':'Last network step before reset',
    'Aktueller Hauptprogramm-Schritt':'Current main program step','Aktueller Netzwerk-Schritt':'Current network step',

    'Änderungen speichern':'Save changes',
    'Vor OTA bitte die Änderungen speichern oder verwerfen.':'Please save or discard your changes before enabling OTA.',
    'Information zur Akkumessung':'Battery measurement information','Akkumessung':'Battery measurement','Akku-Info schließen':'Close battery information',
    'Die Prozentanzeige wird aus der gemessenen Akkuspannung geschätzt. Bei ADC2 stammt die Messung von vor dem WLAN-Start, weil WLAN diesen ADC blockiert.':'The percentage is estimated from the measured battery voltage. With ADC2, the reading is taken before Wi-Fi starts because Wi-Fi blocks this ADC.',
    'Diagnose':'Diagnostics','Neu laden':'Reload','App-Werkzeuge':'App tools',
    'WLAN-Signalstärke':'Wi-Fi signal strength',
    'Empfangsstärke deines Geräts am ESP · geglättet, alle 2 Sekunden.':'Signal received from your device at the ESP · smoothed, every 2 seconds.',
    'Verbindung und Ansicht aktualisieren':'Refresh connection and view',
    'Ansicht aktualisiert.':'View refreshed.',
    'Verbindung wird neu aufgebaut …':'Reconnecting …',
    'Verbunden':'Connected','Getrennt':'Disconnected','WLAN beendet':'Wi-Fi ended','Update beendet':'Update finished',
    'Update abgeschlossen.':'Update complete.','Sitzung beendet.':'Session ended.','Neustart …':'Restarting …',
    'Ein anderer Soundfont startet die Einrichtung einer eigenen Variante. Dein Basisprofil bleibt erhalten.':'Choosing another soundfont starts setup of a custom variant. Your base profile is preserved.',
    'Simulator-Beispieldaten · auf dem ESP werden alle Soundfonts beim WLAN-Start von der SD-Karte eingelesen.':'Simulator sample data · on the ESP all soundfonts are scanned from the SD card when Wi-Fi starts.',
    'Bitte einen Namen mit höchstens 40 UTF-8-Bytes eingeben.':'Enter a name of at most 40 UTF-8 bytes.',
    'Bitte einen vorhandenen Soundfont wählen.':'Choose an available soundfont.',
    'Profil entfernt. Zum Behalten der Änderung bitte speichern.':'Profile removed. Save to keep this change.',
    'Unbekannte Aktion.':'Unknown action.','Profil nicht gefunden.':'Profile not found.',
    'SD-Karte konnte nicht beschrieben werden.':'Could not write to the SD card.',
    'Soundfont nicht auf der SD-Karte gefunden.':'Soundfont not found on the SD card.',
    'Name & Sound':'Name & sound','Abschluss':'Finish','Wie soll dein Saber heißen?':'What is your saber called?',
    'Beginne mit einem Namen und dem Klang deiner Klinge.':'Start with a name and the sound of your blade.',
    'Gestalte deine Klinge':'Design your blade','Klingenfarbe':'Blade color','Dein Profil ist bereit':'Your profile is ready',
    'Mit „Profil anlegen“ wird dein Profil ausgewählt. Anschließend mit „Speichern“ dauerhaft auf der SD-Karte sichern.':'Create your profile to select it, then use Save to keep it on the SD card.',
    'Profil anlegen':'Create profile','PROFIL DUPLIZIEREN':'DUPLICATE PROFILE','Deine eigene Variante':'Your custom variant',
    'Aktiviere OTA und übertrage die Firmware anschließend mit PlatformIO vom Computer im Saber-WLAN. Gespeicherte Profile bleiben auf der SD-Karte.':'Enable OTA, then transfer firmware with PlatformIO from your computer on Saber Wi-Fi. Saved profiles remain on the SD card.',
    'UPDATE-PASSWORT':'UPDATE PASSWORD','Eigenes Passwort':'Custom password',
    '8–64 ZEICHEN, OHNE LEERZEICHEN':'8–64 CHARACTERS, NO SPACES','FIRMWARE WIRD ÜBERTRAGEN':'TRANSFERRING FIRMWARE',
    'Vor dem Aktivieren Änderungen speichern. Während OTA sind Einstellungen gesperrt. Stromversorgung und WLAN-Verbindung während des Updates beibehalten.':'Save changes before enabling OTA. Settings are locked during OTA. Keep power and Wi-Fi connected throughout the update.',
    'OTA für 5 Minuten aktivieren':'Enable OTA for 5 minutes','OTA ausschalten':'Disable OTA','Demo-Transfer starten':'Start demo transfer',
    'Upload mit PlatformIO':'Upload with PlatformIO',
    'Ziel: 192.168.4.1 · Port 3232. Das Upload-Passwort aus der lokalen Secrets-Datei als THENEXTVISION_OTA_PASSWORD setzen. Nur Firmware hochladen, kein Dateisystem. Diese Firmware muss zunächst einmal per USB installiert werden.':'Target: 192.168.4.1 · Port 3232. Replace the default upload password if using a custom one. Upload firmware only, no filesystem. Install this firmware once via USB first.',
    'Profil':'Profile','Farbe':'Color','Effekt':'Effect','Helligkeit':'Brightness',
    'VERBINDE …':'CONNECTING …','VERBUNDEN':'CONNECTED','VERBINDUNG':'CONNECTION',
    'AKKU':'BATTERY','FARBE':'COLOR','EIGENE':'CUSTOM','HELLIGKEIT':'BRIGHTNESS','SOUNDPROFIL':'SOUND PROFILE',
    'Profile':'Profiles','Gespeichert':'Saved','Ungespeicherte Änderungen':'Unsaved changes',
    'Speichern':'Save','Warte …':'Please wait …','Änderungen verwerfen':'Discard changes','Aktiv':'Active',
    'KLINGE':'BLADE','EFFEKTE':'EFFECTS','Sprache':'Language','Diagnose / Debug':'Diagnostics / Debug',
    'Display-Vorschau · Die echte Klinge bleibt im WLAN-Modus aus.':'Display preview · The real blade stays off in Wi-Fi mode.',
    'Vorschau ausschalten':'Turn preview off','Vorschau zünden':'Ignite preview','Dein Saber':'Your saber','Wird geladen …':'Loading …',
    'Nicht verfügbar':'Unavailable','Nicht verbunden':'Disconnected','Simulierter Wert':'Simulated value','Live-Messung':'Live measurement',
    'Vor WLAN-Start gemessen':'Measured before Wi-Fi started','Live-Messung · alle 5 Sekunden':'Live measurement · every 5 seconds',
    'Einstellungen':'Settings','Firmware-Update':'Firmware update','OTA vom Computer aktivieren':'Enable OTA from your computer',
    'Font-Reihenfolge':'Font order','Reihenfolge für den Fontwechsel mit der Twist-Geste.':'Order used when switching fonts with the twist gesture.',
    'Kyber auf deinem Home-Bildschirm':'Kyber on your home screen',
    'In Safari: Teilen → Zum Home-Bildschirm. Zum Verbinden muss das Saber-WLAN aktiv sein.':'In Safari: Share → Add to Home Screen. Enable Saber Wi-Fi to connect.',
    'WLAN beenden':'End Wi-Fi session','WLAN wird beendet':'Ending Wi-Fi session',
    'DEINE SAMMLUNG':'YOUR COLLECTION','＋ Neu erstellen':'＋ Create new','Duplizieren':'Duplicate','Aktuelles Profil bearbeiten':'Edit current profile',
    'Soundfonts und Profile durchsuchen':'Search soundfonts and profiles','Name oder Soundfont suchen …':'Search name or soundfont …',
    'DEIN PROFIL':'YOUR PROFILE','Profil bearbeiten':'Edit profile','PROFILNAME':'PROFILE NAME','Profil löschen':'Delete profile',
    'Farbe und Helligkeit findest du auf der Hauptseite. Soundfont, Lautstärke und Effekt in den jeweiligen Menüs.':'Color and brightness are on the main page. Soundfont, volume and effect are in their respective menus.',
    'NEUES PROFIL':'NEW PROFILE','Dein neues Profil':'Your new profile','Profil duplizieren':'Duplicate profile',
    'Name & Soundfont':'Name & soundfont','Klinge':'Blade','Klang':'Sound','Zurück':'Back','Weiter':'Next','Profil erstellen':'Create profile',
    'Abbrechen':'Cancel','NAME':'NAME','SOUNDFONT':'SOUNDFONT','FARBE & EFFEKT':'COLOR & EFFECT',
    'LAUTSTÄRKE':'VOLUME','KLINGENEFFEKT':'BLADE EFFECT','Ruhige Klinge':'Steady blade','Sanftes Pulsieren':'Gentle pulse',
    'Instabiles Funkeln':'Unstable sparkle','Farbverlauf':'Slow fade','Regenbogen':'Rainbow',
    'Dein Klang':'Your sound','Deine Energie':'Your energy','SOUNDFONT VON DER SD-KARTE':'SOUNDFONT FROM SD CARD',
    'Eigene Variante einrichten':'Set up custom variant',
    'Gilt für das gewählte Profil. Audio ist während der WLAN-Sitzung pausiert.':'Applies to the selected profile. Audio is paused during the Wi-Fi session.',
    'Speichern & beenden':'Save & exit','Ohne Speichern beenden':'Exit without saving',
    'Die gespeicherten Einstellungen werden übernommen. Das Lichtschwert bleibt ausgeschaltet.':'Saved settings will be applied. The lightsaber stays off.',
    'Ungespeicherte Änderungen werden beim Beenden ohne Speichern verworfen.':'Exiting without saving discards unsaved changes.',
    'Noch nicht auf der SD-Karte gespeichert.':'Not yet saved to the SD card.',
    'Gespeicherte Einstellungen werden beim Beenden übernommen.':'Saved settings will be applied when you exit.',
    'Änderungen werden beim Beenden übernommen.':'Changes will be applied when you exit.',
    'Deine Einstellungen sind auf der SD-Karte gespeichert.':'Your settings have been saved to the SD card.',
    'Änderungen verworfen. Der gespeicherte Stand ist wiederhergestellt.':'Changes discarded. Saved settings restored.',
    'DIAGNOSE':'DIAGNOSTICS','Batteriespannung':'Battery voltage','Messstand aktualisieren':'Refresh reading',
    'Gemessene Akkuspannung vor der Umrechnung in Prozent, inklusive Spannungsteiler-Korrektur.':'Measured battery voltage before conversion to percent, including voltage divider correction.',
    'Bei ADC2 wird vor dem WLAN-Start gemessen, da WLAN den ADC2 blockiert.':'ADC2 is sampled before Wi-Fi starts because Wi-Fi blocks ADC2.',
    'Debug schließen':'Close debug','Einstellungen öffnen':'Open settings','Einstellungen schließen':'Close settings',
    'Vorheriges Profil':'Previous profile','Nächstes Profil':'Next profile','Sound-Bibliothek öffnen':'Open sound library',
    'Klingenfarben':'Blade colors','Klingenhelligkeit':'Blade brightness','Eigene Klingenfarbe':'Custom blade color',
    'Display-Vorschau ein- oder ausschalten':'Toggle display preview','Saber-Bereiche':'Saber sections',
    'Blau':'Blue','Rot':'Red','Grün':'Green','Violett':'Violet','Gold':'Gold','Weiß':'White',
    'Profilauswahl schließen':'Close profile library','Profil schließen':'Close profile','Einrichtung abbrechen':'Cancel setup',
    'Sound schließen':'Close sound','Effekte schließen':'Close effects','Zurück zur App':'Back to app',
    'Bitte deine Änderungen zuerst speichern.':'Please save your changes first.',
    'Für einen anderen Soundfont bitte ein eigenes Profil erstellen oder duplizieren.':'Create or duplicate a profile to use a different soundfont.',
    'Firmware-Transfer läuft':'Firmware transfer in progress','OTA aktivieren':'Enable OTA','OTA deaktivieren':'Disable OTA',
    'OTA ist ausgeschaltet':'OTA is disabled','Bereit für dein Update':'Ready for your update','Firmware wird übertragen':'Transferring firmware',
    'Update geprüft. Neustart …':'Update verified. Restarting …','OTA wird umgeschaltet …':'Changing OTA state …',
    'Einstellungen sind während OTA gesperrt.':'Settings are locked during OTA.',
    'Nur bei Bedarf für fünf Minuten freigeben.':'Enable for five minutes when needed.',
    'Verbindung und Stromversorgung beibehalten.':'Keep the connection and power supply on.',
    'LOKALER SIMULATOR':'LOCAL SIMULATOR','Kein ESP verbunden · Beispieldaten':'No ESP connected · Sample data',
    'Verbindung trennen':'Disconnect','Wieder verbinden':'Reconnect','Zeitlimit auslösen':'Trigger timeout','Neustart':'Restart','SD-Schreibfehler':'SD write failure'
  };
  const originals = new WeakMap();
  let language = 'de';
  try { language = localStorage.getItem('kyber-language') === 'en' ? 'en' : 'de'; } catch (_) {}
  const select = document.getElementById('language');
  // These contain arbitrary user names or actual SD directory names.
  const content = '#activeName,#activeFont,#profileList,#libraryList,#fontList,#soundFont,#wizardFont,#wizardSummary dd,#libraryActiveProfile span';
  function translate(text) {
    if (words[text]) return words[text];
    return text.replace(/(\d+) PROFILE \/ (\d+) FONTS/g,'$1 PROFILES / $2 FONTS')
      .replace(/^(\d+) Profile? gefunden$/,'$1 profiles found')
      .replace(/^(\d+) Profile? verfügbar$/,'$1 profiles available')
      .replace(/(\d+) Soundfonts von der SD-Karte\. Farbe, Effekt und Lautstärke bleiben beim Fontwechsel erhalten\./g,'$1 soundfonts from the SD card. Color, effect and volume are preserved when changing fonts.')
      .replace(/(\d+) Soundfonts von deiner SD-Karte · beim Start des WLAN-Modus neu eingelesen\./g,'$1 soundfonts from your SD card · scanned when Wi-Fi starts.');
  }
  function apply() {
    observer.disconnect();
    document.documentElement.lang = language;
    document.querySelectorAll('[data-language]').forEach(button => button.setAttribute('aria-pressed', String(button.dataset.language === language)));
    const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
    while (walker.nextNode()) {
      const node = walker.currentNode, parent = node.parentElement;
      if (!parent || parent.closest('script,style,' + content)) continue;
      let record = originals.get(node);
      if (!record || node.nodeValue !== record.rendered) record = {source:node.nodeValue};
      const trimmed = record.source.trim();
      record.rendered = language === 'en' ? record.source.replace(trimmed, translate(trimmed)) : record.source;
      if (node.nodeValue !== record.rendered) node.nodeValue = record.rendered;
      originals.set(node, record);
    }
    document.querySelectorAll('[aria-label],[placeholder]').forEach(element => {
      if (element.closest(content)) return;
      let records = originals.get(element) || {};
      for (const attr of ['aria-label','placeholder']) {
        if (!element.hasAttribute(attr)) continue;
        const value = element.getAttribute(attr);
        let record = records[attr];
        if (!record || value !== record.rendered) record = {source:value};
        record.rendered = language === 'en' ? translate(record.source) : record.source;
        if (value !== record.rendered) element.setAttribute(attr,record.rendered);
        records[attr] = record;
      }
      originals.set(element,records);
    });
    observer.observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['aria-label','placeholder']});
  }
  const observer = new MutationObserver(apply);
  document.querySelectorAll('[data-language]').forEach(button => button.addEventListener('click', () => {
    select.value = button.dataset.language;
    select.dispatchEvent(new Event('change'));
  }));
  select.value = language;
  select.addEventListener('change', () => {
    language = select.value;
    try { localStorage.setItem('kyber-language',language); } catch (_) {}
    apply();
  });
  apply();
})();

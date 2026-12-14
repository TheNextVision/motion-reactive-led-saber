/* Shared by the ESP page and standalone simulator. No external dependencies. */
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  // Reuse the loaded cutout, including its data URL in the standalone simulator.
  document.querySelector('.hilt-reflection img').src = document.querySelector('.hilt-image').src;
  let state = null, socket = null, connected = false, closing = false;
  let ota = {active:false,busy:false,pending:false,seconds:0,progress:0,error:''};
  let previewOn = true, editTimer = null, draft = false, busy = 0;
  let editRevision = 0;
  let sequence = 0, retry = 500, retryTimer = null, toastTimer = null;
  let connectTimer = null, lastMessage = 0, attemptStarted = 0, pageSuspended = false, awaitingReload = false;
  const preview = !!window.SaberPreviewSocket;
  const CONNECT_TIMEOUT_MS = 4000, STALE_CONNECTION_MS = 8000;
  let pipeline = Promise.resolve();
  const pending = new Map();
  const Socket = window.SaberPreviewSocket || window.WebSocket;
  if (preview) {
    document.querySelector('.preview-hint').textContent = 'DEMO · Display-Vorschau ohne verbundenes Lichtschwert.';
    document.querySelector('#exit').textContent = 'Demo beenden';
    document.querySelector('#exitDialog h2').textContent = 'Demo beenden';
    document.querySelector('#exitDialog .small-copy').textContent = 'Gespeicherte Demo-Einstellungen bleiben auf diesem Gerät. Es ist kein Lichtschwert verbunden.';
    document.querySelector('#wizardStep2 .small-copy').textContent = 'Mit „Profil anlegen“ wird dein Demo-Profil ausgewählt. Anschließend mit „Speichern“ auf diesem Gerät sichern.';
    document.querySelector('.install-note p').textContent = 'In Safari: Teilen → Zum Home-Bildschirm. Nach „Offline bereit“ funktioniert die Demo ohne Internet und Lichtschwert.';
  }

  function toast(message, error = false) {
    // Native modal dialogs live above the page; put feedback in that same layer.
    (document.querySelector('dialog[open]') || document.body).append($('toast'));
    $('toast').textContent = message;
    $('toast').classList.toggle('error', error);
    $('toast').hidden = false;
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { $('toast').hidden = true; }, 5000);
  }

  function currentProfile() { return state?.profiles.find(profile => profile.id === state.selected); }
  function setEnabled() {
    document.querySelectorAll('[data-device]').forEach(element => {
      element.disabled = !connected || !state || closing || busy > 0 || ota.active || ota.pending || ota.busy;
    });
    if (!state?.dirty && !draft) $('discard').disabled = true;
    $('footerRefresh').disabled = $('refreshConnection').disabled = busy > 0 || ota.busy || ota.pending;
    const profile = currentProfile();
    $('deleteProfile').hidden = !profile || profile.builtin;
    if (state && state.profiles.length >= state.maxProfiles) for (const id of ['createProfile','duplicateProfile','soundCreateProfile','wizardFinish']) $(id).disabled = true;
    $('linkState').textContent = connected && !closing ? (preview ? 'DEMO' : 'LIVE') : 'OFFLINE';
    document.querySelector('.link-card').classList.toggle('online', connected && !closing);
    $('otaEnable').disabled = !connected || !state || closing || busy > 0 || ota.active || ota.pending || ota.busy;
    $('otaDisable').disabled = !connected || closing || busy > 0 || !ota.active || ota.pending || ota.busy;
    $('otaPassword').disabled = ota.active || ota.pending || ota.busy;
    $('simulateOta').disabled = !ota.active || ota.busy;
    for (const id of ['powerNav','exit','saveAndExit','discardAndExit']) $(id).disabled = !connected || ota.busy || ota.pending || closing;
  }

  let signalRssi = null, signalAt = 0;
  function renderSignal() {
    const fresh = connected && !closing && Date.now() - signalAt < 7000;
    const valid = fresh && Number.isFinite(signalRssi);
    const bars = valid ? [ -90, -80, -70, -60, -50 ].filter(limit => signalRssi >= limit).length : 0;
    document.querySelectorAll('.signal-bars i').forEach((bar, index) => bar.classList.toggle('lit', index < bars));
    $('debugRssi').textContent = valid ? `${signalRssi} dBm` : '— dBm';
    $('signalDetail').textContent = valid ? `${signalRssi} dBm` : '— dBm';
  }
  setInterval(renderSignal, 1000);

  function renderPreview(profile) {
    document.documentElement.style.setProperty('--blade', profile.color);
    document.documentElement.style.setProperty('--brightness', (profile.brightness ?? 255) / 255);
    document.documentElement.style.setProperty('--brightness-percent', `${Math.round((profile.brightness ?? 255) / 255 * 100)}%`);
    $('saberScene').className = `saber-scene effect-${profile.effect}${previewOn ? '' : ' blade-off'}`;
    window.SaberPulsePreview.configure(document.getElementById("saberScene"), state?.pulseSettings?.[profile.font]);
    window.SaberBladePreview.refresh();
    $('activeName').textContent = profile.name;
    $('activeFont').textContent = profile.font;
    $('colorValue').textContent = profile.color.toUpperCase();
    $('volumeValue').textContent = `${Math.round(profile.volume * 100)} %`;
    $('brightnessValue').textContent = `${Math.round((profile.brightness ?? 255) / 255 * 100)} %`;
    document.querySelectorAll('[data-color]').forEach(button => button.classList.toggle('selected', button.dataset.color.toLowerCase() === profile.color.toLowerCase()));
  }

  function renderSaveState() {
    const changed = state?.dirty || draft;
    $('otaUnsaved').hidden = !changed || ota.active || ota.pending || ota.busy;
    $('dirtyDot').classList.toggle('dirty', !!changed);
    $('saveLabel').textContent = closing ? (preview ? 'Demo beendet' : 'WLAN wird beendet') : changed ? 'Ungespeicherte Änderungen' : 'Gespeichert';
    $('saveHint').textContent = preview
      ? (changed ? 'Noch nicht auf diesem Gerät gespeichert.' : 'Demo-Einstellungen sind auf diesem Gerät gespeichert.')
      : changed ? 'Noch nicht auf der SD-Karte gespeichert.' : 'Gespeicherte Einstellungen werden beim Beenden übernommen.';
    $('save').textContent = busy ? 'Warte …' : 'Speichern';
  }

  function renderProfiles() {
    $('profileCount').textContent = `${state.profiles.length} PROFILE / ${state.fontOrder.length} FONTS`;
    $('libraryCount').textContent = `(${state.profiles.length})`;
    $('profileDots').replaceChildren();
    const selectedIndex = state.profiles.findIndex(profile => profile.id === state.selected);
    $('profilePosition').textContent = `${String(selectedIndex + 1).padStart(2,'0')} / ${state.profiles.length}`;
    const first = Math.max(0, Math.min(selectedIndex - 3, state.profiles.length - 7));
    for (const profile of state.profiles.slice(first, first + 7)) {
      const dot = document.createElement('button');
      dot.className = profile.id === state.selected ? 'active' : '';
      dot.setAttribute('aria-label', profile.name + ' auswählen');
      dot.setAttribute('aria-pressed', String(profile.id === state.selected));
      dot.setAttribute('data-device', '');
      dot.addEventListener('click', () => perform(async () => { await flushEdit(); await request('selectProfile', {profileId: profile.id}); }));
      $('profileDots').append(dot);
    }
  }

  function renderLibrary() {
    if (!state) return;
    const term = $('profileSearch').value.trim().toLocaleLowerCase();
    const matches = state.profiles.filter(profile => `${profile.name} ${profile.font}`.toLocaleLowerCase().includes(term));
    const selectedName = document.createElement('span');
    selectedName.textContent = currentProfile()?.name || '—';
    $('libraryActiveProfile').replaceChildren(document.createTextNode('Ausgewählt: '), selectedName);
    $('librarySource').textContent = window.SaberPreviewSocket
      ? 'Simulator mit Beispieldaten. Am Lichtschwert erscheinen hier die Soundfonts deiner SD-Karte.'
      : `${state.fontOrder.length} Soundfonts von deiner SD-Karte · beim Start des WLAN-Modus neu eingelesen.`;
    $('libraryResults').textContent = `${matches.length} ${matches.length === 1 ? 'Profil' : 'Profile'}${term ? ' gefunden' : ' verfügbar'}`;
    const list = $('libraryList'); list.replaceChildren();
    for (const profile of matches) {
      const button = document.createElement('button');
      button.className = `profile-item${profile.id === state.selected ? ' selected' : ''}`;
      button.setAttribute('data-device',''); button.setAttribute('aria-pressed',String(profile.id === state.selected));
      const color = document.createElement('span'); color.className='profile-color';color.style.setProperty('--profile-color',profile.color);
      const detail = document.createElement('span'); detail.className='profile-details';
      const title = document.createElement('strong'); title.textContent=profile.name;
      const subtitle = document.createElement('small'); subtitle.textContent=`${profile.font}${profile.builtin ? '' : ' · Eigene Variante'}`;
      detail.append(title,subtitle);button.append(color,detail);
      button.addEventListener('click', () => perform(async () => {
        await flushEdit(); await request('selectProfile',{profileId:profile.id}); $('libraryDialog').close();
      })); list.append(button);
    }
    setEnabled();
  }

  function renderOta() {
    const completed = ota.busy && ota.progress >= 100;
    $('otaStatus').textContent = completed ? 'Update geprüft. Neustart …' : ota.busy ? 'Firmware wird übertragen' : ota.pending ? 'OTA wird umgeschaltet …' : ota.active ? 'Bereit für dein Update' : 'OTA ist ausgeschaltet';
    $('otaDetail').textContent = ota.busy ? 'Verbindung und Stromversorgung beibehalten.' : ota.active ? 'Einstellungen sind während OTA gesperrt.' : 'Nur bei Bedarf für fünf Minuten freigeben.';
    $('otaClock').textContent = ota.active && !ota.busy ? `${Math.floor(ota.seconds/60)}:${String(ota.seconds%60).padStart(2,'0')}` : '';
    $('otaTransfer').hidden = !ota.busy && !ota.progress;
    $('otaProgress').value = ota.progress; $('otaPercent').textContent = `${ota.progress} %`;
    $('otaError').hidden = !ota.error; $('otaError').textContent = ota.error;
    $('otaDialog').classList.toggle('ota-active',ota.active);
    $('simulateOta').hidden = !window.SaberPreviewSocket;
    document.querySelector('.app-shell').classList.toggle('ota-locked',ota.active || ota.pending || ota.busy);
    setEnabled();
  }

  function renderFonts() {
    $('fontList').replaceChildren();
    state.fontOrder.forEach((font, index) => {
      const row = document.createElement('li');
      const number = document.createElement('span'); number.className = 'font-index'; number.textContent = String(index + 1).padStart(2, '0');
      const name = document.createElement('span'); name.className = 'font-name'; name.textContent = font;
      row.append(number, name);
      for (const direction of [-1, 1]) {
        const button = document.createElement('button');
        button.type = 'button'; button.className = 'move-button'; button.textContent = direction < 0 ? '↑' : '↓';
        button.setAttribute('aria-label', `${font} nach ${direction < 0 ? 'oben' : 'unten'}`);
        button.disabled = index + direction < 0 || index + direction >= state.fontOrder.length || !connected || busy > 0 || closing || ota.active || ota.pending || ota.busy;
        button.addEventListener('click', () => perform(async () => {
          await flushEdit();
          await request('moveFont', {font, offset:direction});
        }));
        row.append(button);
      }
      $('fontList').append(row);
    });
  }

  function render() {
    if (!state) return;
    if (state.ota) ota = state.ota;
    renderProfiles(); renderFonts();
    if (!draft) {
      const selectedFont = currentProfile()?.font;
      $('soundFont').replaceChildren(...state.fontOrder.map(font => new Option(font, font)));
      $('soundFont').value = selectedFont || '';
    }
    const base = currentProfile()?.builtin;
    $('soundFontHint').textContent = base ? 'Ein anderer Soundfont startet die Einrichtung einer eigenen Variante. Dein Basisprofil bleibt erhalten.' : `${state.fontOrder.length} Soundfonts von der SD-Karte. Farbe, Effekt und Lautstärke bleiben beim Fontwechsel erhalten.`;
    $('soundCreateProfile').hidden = !base;
    if ($('libraryDialog').open) renderLibrary();
    renderOta();
    const profile = currentProfile();
    if (profile && !draft) {
      $('profileName').value = profile.name; $('colorPicker').value = profile.color;
      $('volume').value = Math.round(profile.volume * 100); $('effect').value = profile.effect;
      $('brightness').value = Math.round((profile.brightness ?? 255) / 255 * 100);
      renderPreview(profile);
    }

    const trace = state.runtimeDiagnostics;
    const fault = trace?.sdFault;
    $('debugStoredFault').textContent = fault?.available ? 'Erster SD-Initialisierungsfehler gespeichert.' : 'Kein SD-Fehler gespeichert.';
    $('debugStoredTrace').hidden = !fault?.available;
    $('debugStoredReset').textContent = fault?.resetReason || 'Nicht verfügbar';
    $('debugStoredMain').textContent = fault?.previousAvailable ? fault.previousMain : 'Nicht verfügbar';
    $('debugStoredNetwork').textContent = fault?.previousAvailable ? fault.previousNetwork : 'Nicht verfügbar';
    $('debugReset').textContent = trace?.resetReason || 'Nicht verfügbar';
    $('debugPreviousMain').textContent = trace?.previousAvailable ? trace.previousMain : 'Nicht verfügbar';
    $('debugPreviousNetwork').textContent = trace?.previousAvailable ? trace.previousNetwork : 'Nicht verfügbar';
    $('debugCurrentMain').textContent = trace?.currentMain || 'Nicht verfügbar';
    $('debugCurrentNetwork').textContent = trace?.currentNetwork || 'Nicht verfügbar';
    $('debugVoltage').textContent = Number.isFinite(state.batteryVoltage) ? `${state.batteryVoltage.toFixed(3)} V` : '— V';
    $('debugBatterySource').textContent = preview ? 'Simulierter Wert' : !connected ? 'Nicht verbunden' : state.batteryLive ? 'Live-Messung · alle 5 Sekunden' : 'Vor WLAN-Start gemessen';
    const battery = state.batteryAvailable && Number.isFinite(state.batteryPercent);
    $('batteryValue').replaceChildren(document.createTextNode(battery ? Math.round(state.batteryPercent) : '—'));
    if (battery) { const unit = document.createElement('small'); unit.textContent = '%'; $('batteryValue').append(unit); }
    $('batteryFill').style.width = battery ? Math.max(0, Math.min(100, state.batteryPercent)) + '%' : '0%';
    $('batteryDetail').textContent = battery
      ? (preview ? 'Simulierter Wert' : state.batteryLive ? 'Live-Messung' : 'Vor WLAN-Start gemessen')
      : 'Nicht verfügbar';
    renderSaveState(); setEnabled();
  }

  function transmit(action, fields) {
    return new Promise((resolve, reject) => {
      if (!connected || closing || socket?.readyState !== 1) { reject(new Error('Keine Verbindung zum Lichtschwert.')); return; }
      const id = ++sequence;
      const raw = JSON.stringify({id, action, ...fields});
      if (new TextEncoder().encode(raw).length > 1024) { reject(new Error('Die Anfrage ist zu groß für das Gerät.')); return; }
      const timer = setTimeout(() => { pending.delete(id); reject(new Error('Keine Bestätigung erhalten. Bitte Verbindung prüfen.')); }, 8000);
      pending.set(id, {resolve, reject, timer});
      socket.send(raw);
    });
  }

  function request(action, fields = {}) {
    const next = pipeline.catch(() => {}).then(() => transmit(action, fields));
    pipeline = next;
    return next;
  }

  async function perform(action) {
    busy++; setEnabled(); renderSaveState(); renderFontsIfReady();
    try { await action(); }
    catch (error) { toast(error.message || 'Aktion fehlgeschlagen.', true); }
    finally { busy--; setEnabled(); renderSaveState(); renderFontsIfReady(); }
  }
  function renderFontsIfReady() { if (state) renderFonts(); }

  function editorValue() {
    return {...currentProfile(), name: $('profileName').value.trim(), font: $('soundFont').value, color: $('colorPicker').value,
      volume: Number($('volume').value) / 100, effect: Number($('effect').value),
      brightness: Math.round(Number($('brightness').value) / 100 * 255)};
  }

  async function flushEdit() {
    clearTimeout(editTimer);
    if (!draft) return;
    const profile = editorValue();
    const revision = editRevision;
    if (!profile.name || new TextEncoder().encode(profile.name).length > 40) throw new Error('Bitte einen Profilnamen mit höchstens 40 UTF-8-Bytes eingeben.');
    // Hold the draft while awaiting the acknowledged update so incoming states
    // cannot overwrite a slider/name the user is still editing.
    await request('updateProfile', {profile});
    if (revision !== editRevision) return; // A newer local edit owns the controls now.
    draft = false;
    if (state) { state.dirty = true; const index = state.profiles.findIndex(item => item.id === profile.id); if (index >= 0) state.profiles[index] = profile; }
    render();
  }

  function edited() {
    if (!currentProfile()) return;
    draft = true;
    editRevision++;
    renderPreview(editorValue()); renderSaveState();
    clearTimeout(editTimer);
    editTimer = setTimeout(() => flushEdit().catch(error => toast(error.message, true)), 450);
  }

  function showClosing() {
    closing = true;

    $('connectionLabel').textContent = preview ? 'Demo beendet' : 'WLAN wird beendet';
    $('notice').hidden = false;
    $('notice').textContent = preview
      ? 'Demo-Sitzung beendet. Zum erneuten Starten die Seite neu laden. Gespeicherte Demo-Profile bleiben auf diesem Gerät.'
      : 'Die WLAN-Sitzung ist beendet. Gespeicherte Einstellungen werden am Lichtschwert übernommen. Zum erneuten Verbinden den Taster bei ausgeschalteter Klinge zwei Sekunden halten.';
    document.querySelectorAll('dialog[open]').forEach(dialog => dialog.close());
    setEnabled(); renderSaveState(); renderFontsIfReady();
  }

  function disposeSocket() {
    clearTimeout(connectTimer); connectTimer = null;
    const old = socket; socket = null;
    if (old) {
      // Late callbacks from an obsolete attempt must not touch the UI.
      old.onopen = old.onmessage = old.onclose = old.onerror = null;
      try { old.close(); } catch (_) {}
    }
  }

  function scheduleReconnect(delay = retry) {
    clearTimeout(retryTimer); retryTimer = null;
    if (closing || pageSuspended) return;
    retryTimer = setTimeout(connect, delay);
    retry = Math.min(5000, retry * 2);
  }

  function connectionLost() {
    if (!socket) return; // A watchdog and the close event may race; handle it once.
    clearTimeout(connectTimer); connectTimer = null;
    disposeSocket();
    connected = false;
    signalRssi = null; renderSignal(); lastMessage = 0;
    $('statusDot').classList.remove('online');
    const updated = awaitingReload || (ota.busy && ota.progress >= 100);
    if (updated) {
      awaitingReload = true;
      $('notice').hidden = false;
      if (preview) {
        closing = true;
        $('notice').textContent = 'Demo-Transfer beendet. Für eine neue Simulator-Sitzung diese Seite neu laden.';
      } else {
        $('notice').textContent = 'Firmware übertragen. Das Lichtschwert startet neu. WLAN am ausgeschalteten Lichtschwert wieder aktivieren – diese Seite verbindet sich automatisch neu.';
      }
      document.querySelectorAll('dialog[open]').forEach(dialog => dialog.close());
    }
    if (closing) { $('connectionLabel').textContent = updated ? 'Update beendet' : preview ? 'Demo beendet' : 'WLAN beendet'; $('saveLabel').textContent = updated ? 'Update abgeschlossen.' : 'Sitzung beendet.'; }
    else {
      $('connectionLabel').textContent = updated ? 'Neustart …' : 'Getrennt';
      $('notice').hidden = false;
      if (!updated) $('notice').textContent = 'Verbindung unterbrochen. Verbinde dein Handy mit dem Saber-WLAN und bleibe trotz „Kein Internet“ in diesem Netzwerk. Die Werkstatt verbindet sich automatisch neu.';
    }
    for (const item of pending.values()) { clearTimeout(item.timer); item.reject(new Error('Verbindung unterbrochen. Den Zustand nach dem Wiederverbinden bitte prüfen.')); }
    pending.clear(); clearTimeout(editTimer); // Keep local edits across reconnection.
    setEnabled(); renderFontsIfReady();
    scheduleReconnect();
  }

  function connect() {
    clearTimeout(retryTimer); retryTimer = null;
    if (closing || pageSuspended) return;
    disposeSocket();
    attemptStarted = Date.now();
    let current;
    try { current = new Socket(`ws://${location.hostname || '192.168.4.1'}:81/`); }
    catch (_) { scheduleReconnect(); return; }
    socket = current;
    // A missing close event (AP gone, phone switched networks) must not leave a
    // half-open socket behind; the timeout and the watchdog below recover.
    connectTimer = setTimeout(() => {
      if (socket === current && current.readyState !== 1) connectionLost();
    }, CONNECT_TIMEOUT_MS);
    current.onopen = () => {
      if (socket !== current) return;
      clearTimeout(connectTimer); connectTimer = null;
      connected = true; retry = 500; lastMessage = Date.now();
      $('statusDot').classList.add('online');
      $('connectionLabel').textContent = preview ? 'Simulator' : 'Verbunden';
      $('notice').hidden = true;
      setEnabled();
      if (awaitingReload) { awaitingReload = false; location.reload(); return; }
      request('getState').catch(error => toast(error.message, true));
    };
    current.onmessage = event => {
      if (socket !== current) return;
      lastMessage = Date.now();
      let message;
      try { message = JSON.parse(event.data); } catch (_) { return; }
      if (message.type === 'signal') { signalRssi = message.rssi; signalAt = Date.now(); renderSignal(); }
      else if (message.type === 'state') { state = message; render(); }
      else if (message.type === 'ota') {
        const wasLocked = ota.active || ota.pending || ota.busy;
        ota = message.ota; if(state)state.ota=ota;
        if (ota.busy && ota.progress >= 100) awaitingReload = true;
        renderOta();
        if (wasLocked !== (ota.active || ota.pending || ota.busy)) renderFontsIfReady();
      }
      else if (message.type === 'session') { if (state) state.secondsRemaining = message.secondsRemaining;  }
      else if (message.type === 'result') {
        const item = pending.get(message.id);
        if (!item) return;
        clearTimeout(item.timer); pending.delete(message.id);
        if (message.ok) item.resolve(); else item.reject(new Error(message.error || 'Aktion fehlgeschlagen.'));
      } else if (message.type === 'closing') showClosing();
      else if (message.type === 'error') toast(message.error, true);
    };
    current.onerror = () => {};
    current.onclose = () => { if (socket === current) connectionLost(); };
  }

  function resumeConnection(force = false) {
    if (document.hidden) return;
    pageSuspended = false;
    const now = Date.now();
    if (!force && socket && (
      (socket.readyState === 0 && now - attemptStarted < CONNECT_TIMEOUT_MS) ||
      (socket.readyState === 1 && now - lastMessage <= STALE_CONNECTION_MS))) return;
    retry = 500;
    if (socket) connectionLost();
    else connect();
  }

  setInterval(() => {
    if (pageSuspended || closing) return;
    const now = Date.now();
    if (!socket) { if (!retryTimer) connect(); return; }
    if ((socket.readyState === 0 && now - attemptStarted >= CONNECT_TIMEOUT_MS) ||
        (socket.readyState === 1 && now - lastMessage > STALE_CONNECTION_MS) ||
        socket.readyState >= 2) connectionLost();
  }, 1000);

  document.addEventListener('visibilitychange', () => { if (!document.hidden) resumeConnection(); });
  window.addEventListener('online', () => resumeConnection(true));
  window.addEventListener('focus', () => resumeConnection());
  window.addEventListener('pageshow', event => resumeConnection(!!event.persisted));
  window.addEventListener('pagehide', () => {
    pageSuspended = true;
    clearTimeout(retryTimer); retryTimer = null;
    clearTimeout(connectTimer); connectTimer = null;
    disposeSocket();
    connected = false;
    signalRssi = null; renderSignal();
  });

  for (const id of ['profileName', 'colorPicker', 'volume', 'effect', 'brightness']) $(id).addEventListener('input', edited);
  document.querySelectorAll('[data-color]').forEach(button => button.addEventListener('click', () => { $('colorPicker').value = button.dataset.color; edited(); }));
  $('previewToggle').addEventListener('click', () => {
    previewOn = !previewOn;
    $('previewToggle').setAttribute('aria-pressed', String(previewOn));
    $('previewLabel').textContent = previewOn ? 'Vorschau ausschalten' : 'Vorschau zünden';
    if (currentProfile()) renderPreview(draft ? editorValue() : currentProfile());
  });
  $('deleteProfile').addEventListener('click', () => perform(async () => { await flushEdit(); await request('deleteProfile', {profileId: state.selected}); $('profileDialog').close(); toast('Profil entfernt. Zum Behalten der Änderung bitte speichern.'); }));
  $('save').addEventListener('click', () => perform(async () => { await flushEdit(); await request('save'); toast(preview ? 'Deine Demo-Einstellungen sind auf diesem Gerät gespeichert.' : 'Deine Einstellungen sind auf der SD-Karte gespeichert.'); }));
  $('discard').addEventListener('click', () => perform(async () => {
    // Cancel unsent edits and invalidate any update already awaiting its reply.
    clearTimeout(editTimer);
    editRevision++;
    draft = false;
    await request('discardChanges');
    await request('getState');
    toast('Änderungen verworfen. Der gespeicherte Stand ist wiederhergestellt.');
  }));
  function openSheet(id, navId) {
    document.querySelectorAll('dialog[open]').forEach(dialog => dialog.close());
    document.querySelectorAll('.bottom-nav button').forEach(button => {
      button.classList.toggle('active', button.id === navId);
      if (button.id === navId) button.setAttribute('aria-current', 'page'); else button.removeAttribute('aria-current');
    });
    $(id).showModal();
    window.SaberBladePreview.refresh();
  }
  function openPower() { $('unsavedWarning').hidden = !state?.dirty && !draft; openSheet('exitDialog', 'powerNav'); }
  $('exit').addEventListener('click', openPower);
  $('powerNav').addEventListener('click', openPower);
  $('footerRefresh').addEventListener('click', () => $('refreshConnection').click());
  $('refreshConnection').addEventListener('click', () => perform(async () => {
    if (connected && socket?.readyState === 1 && Date.now() - lastMessage <= STALE_CONNECTION_MS) {
      await flushEdit();
      try {
        await request('getState');
        toast('Ansicht aktualisiert.');
        return;
      } catch (_) { /* Recover a socket that looked healthy but stopped replying. */ }
    }
    closing = false;
    resumeConnection(true);
    toast('Verbindung wird neu aufgebaut …');
  }));
  $('batteryInfo').addEventListener('click', () => openSheet('batteryInfoDialog', 'bladeNav'));
  $('openDebug').addEventListener('click', () => openSheet('debugDialog', 'bladeNav'));
  $('settings').addEventListener('click', () => openSheet('settingsDialog', 'bladeNav'));
  function openLibrary() { renderLibrary(); openSheet('libraryDialog','bladeNav'); }
  $('openProfiles').addEventListener('click', openLibrary);
  $('browseProfiles').addEventListener('click', openLibrary);
  $('profileSearch').addEventListener('input',renderLibrary);
  $('editProfile').addEventListener('click', () => openSheet('profileDialog','bladeNav'));
  const wizard = window.SaberProfileWizard({getState: () => state, flushEdit, request, perform, openSheet, toast});
  $('soundFont').addEventListener('change', () => {
    const profile = currentProfile();
    if (profile?.builtin) {
      const font = $('soundFont').value;
      $('soundFont').value = profile.font;
      if (font !== profile.font) perform(() => wizard.open(true, {font}));
    } else edited();
  });
  $('openOta').addEventListener('click',() => { renderOta(); openSheet('otaDialog','bladeNav'); });
  $('otaSaveChanges').addEventListener('click', () => $('save').click());
  $('otaDiscardChanges').addEventListener('click', () => $('discard').click());
  $('otaEnable').addEventListener('click',() => perform(async () => {
    await flushEdit();
    if (state?.dirty || draft) {
      $('otaUnsaved').hidden = false;
      $('otaUnsaved').scrollIntoView({block:'nearest', behavior:'smooth'});
      toast('Vor OTA bitte die Änderungen speichern oder verwerfen.');
      return;
    }
    const password = $('otaPassword').value;
    if (!/^[!-~]{8,64}$/.test(password)) throw new Error('Passwort: 8–64 sichtbare ASCII-Zeichen ohne Leerzeichen.');
    await request('otaEnable',{password}); $('otaPassword').value='';
  }));
  $('otaDisable').addEventListener('click',() => perform(() => request('otaDisable')));
  $('simulateOta').addEventListener('click',() => perform(() => request('simulateOta')));
  $('soundNav').addEventListener('click', () => openSheet('soundDialog', 'soundNav'));
  $('effectsNav').addEventListener('click', () => openSheet('effectsDialog', 'effectsNav'));
  $('bladeNav').addEventListener('click', () => document.querySelectorAll('dialog[open]').forEach(dialog => dialog.close()));
  document.querySelectorAll('dialog').forEach(dialog => dialog.addEventListener('close', () => {
    if ($('toast').parentElement === dialog) document.body.append($('toast'));
    if (document.querySelector('dialog[open]')) return;
    document.querySelectorAll('.bottom-nav button').forEach(button => {
      button.classList.toggle('active', button.id === 'bladeNav');
      if (button.id === 'bladeNav') button.setAttribute('aria-current', 'page'); else button.removeAttribute('aria-current');
    });
  }));
  function stepProfile(direction) {
    perform(async () => {
      await flushEdit();
      const index = state.profiles.findIndex(profile => profile.id === state.selected);
      const profile = state.profiles[(index + direction + state.profiles.length) % state.profiles.length];
      await request('selectProfile', {profileId: profile.id});
    });
  }
  $('previousProfile').addEventListener('click', () => stepProfile(-1));
  $('nextProfile').addEventListener('click', () => stepProfile(1));
  $('saveAndExit').addEventListener('click', () => perform(async () => { await flushEdit(); await request('close', {save: true}); showClosing(); }));
  $('discardAndExit').addEventListener('click', () => perform(async () => { clearTimeout(editTimer); draft = false; await request('close', {save: false}); showClosing(); }));
  window.addEventListener('beforeunload', event => { if ((state?.dirty || draft) && !closing) { event.preventDefault(); event.returnValue = ''; } });
  document.querySelector('#pwaHome')?.addEventListener('click', event => {
    if ((state?.dirty || draft) && !closing) {
      if (!window.confirm('Ungespeicherte Demo-Änderungen verwerfen und zur Simulator-Startseite zurückkehren?')) {
        event.preventDefault(); return;
      }
      closing = true; // Navigation was explicitly confirmed; avoid a second prompt.
    }
  });
  connect();
})();

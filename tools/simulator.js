/* Local WebSocket stand-in. Runs the same page/protocol without a device. */
(() => {
  'use strict';
  const storageKey = 'kyber-saber-simulator-v1';
  const initial = {
    selected: 'f-jade', fontOrder: ['01_Ahsoka', '02_Dark_Kyber', '03_Smooth_Jedi'], maxProfiles: 32,
    profiles: [
      {id:'f-jade',name:'Jade Guardian',font:'01_Ahsoka',color:'#65d9b0',volume:0.3,effect:0,builtin:true},
      {id:'f-ember',name:'Ember Core',font:'02_Dark_Kyber',color:'#ff865d',volume:0.45,effect:2,builtin:true},
      {id:'f-blue',name:'Blue Horizon',font:'03_Smooth_Jedi',color:'#68b5ff',volume:0.35,effect:1,builtin:true}
    ]
  };
  const clone = value => JSON.parse(JSON.stringify(value));
  // Additional preview-only fonts exercise the full, scrollable library.
  for (const [index,name,color] of [[4,'Crystal Echo','#75e6ff'],[5,'Sith Relic','#ff364c'],[6,'Temple Guard','#ffdc54'],[7,'Violet Tempest','#a343ff'],[8,'White Sentinel','#edf6ff']]) {
    const font=`${String(index).padStart(2,'0')}_${name.replaceAll(' ','_')}`;
    initial.fontOrder.push(font);initial.profiles.push({id:`f-demo-${index}`,name,font,color,volume:0.3,effect:0,brightness:255,builtin:true});
  }
  let saved = clone(initial);
  try { const value = JSON.parse(localStorage.getItem(storageKey)); if (value?.profiles?.length && value.fontOrder?.length && value.selected) saved = value; } catch (_) {}
  for (const profile of initial.profiles) if (!saved.fontOrder.includes(profile.font)) { saved.fontOrder.push(profile.font);saved.profiles.push(clone(profile)); }
  saved.maxProfiles = saved.fontOrder.length + 32;
  for (const profile of saved.profiles) profile.brightness ??= 255;
  let state = clone(saved), dirty = false, online = true, ended = false, failWrites = false;
  let activity = Date.now();
  let ota = {active:false,busy:false,pending:false,seconds:0,progress:0,error:''}, otaSince=0;
  const sockets = new Set();
  // A connected preview socket keeps the session open, exactly like an
  // associated device on the ESP. Without one, the three-minute grace runs.
  const seconds = () => sockets.size ? null : Math.max(0, Math.ceil((180000 - (Date.now() - activity)) / 1000));
  const snapshot = () => ({...clone(state), type:'state',runtimeDiagnostics:{resetReason:'Simulator',previousAvailable:false,currentMain:'Wi-Fi: entering app mode',currentNetwork:'Network: running'},pulseSettings:Object.fromEntries(state.fontOrder.map(font=>[font,[100,255,10,500,200,150,50]])),dirty,ssid:'Saber-SIMULATOR',secondsRemaining:seconds(),batteryVoltage:3.95,batteryLive:true,batteryAvailable:true,batteryPercent:78,ota:{...ota}});
  function validateProfile(p, previous) {
    if (typeof p.name !== 'string' || !p.name.trim() || /[\x00-\x1f]/.test(p.name.trim()) || new TextEncoder().encode(p.name.trim()).length>40 || !/^#[0-9a-f]{6}$/i.test(p.color) || !Number.isFinite(p.volume) || p.volume<0 || p.volume>1 || !Number.isInteger(p.effect) || p.effect<0 || p.effect>4) return 'Ungültige Profilwerte.';
    if (p.brightness !== undefined && (!Number.isInteger(p.brightness) || p.brightness<0 || p.brightness>255)) return 'Ungültige Helligkeit.';
    if (!state.fontOrder.includes(p.font)) return 'Soundfont nicht auf der SD-Karte gefunden.';
    if (previous?.builtin && p.font!==previous.font) return 'Für einen anderen Soundfont bitte ein eigenes Profil erstellen oder duplizieren.';
    return '';
  }
  function broadcast(message) { for (const socket of sockets) socket.emit(message); }
  function finish() {
    broadcast({type:'closing'});
    ended = true; online = false; state = clone(saved); dirty = false;
    setTimeout(() => { for (const socket of [...sockets]) socket.close(); }, 200);
  }
  class PreviewSocket {
    static CONNECTING = 0; static OPEN = 1; static CLOSING = 2; static CLOSED = 3;
    constructor(url) {
      this.url = url; this.readyState = 0; sockets.add(this);
      setTimeout(() => {
        if (!online || ended) { this.close(); return; }
        this.readyState = 1; this.onopen?.({}); this.emit(snapshot()); this.emit({type:"signal",rssi:-57});
      }, 90);
    }
    emit(message) { if (this.readyState === 1) this.onmessage?.({data:JSON.stringify(message)}); }
    send(raw) {
      if (this.readyState !== 1) throw new Error('Simulator ist nicht verbunden.');
      setTimeout(() => {
        if (this.readyState !== 1) return;
        let request;
        try { request = JSON.parse(raw); } catch (_) { return; }
        const action = request.action;
        let error = '';
        if (action === 'getState') this.emit(snapshot());
        else if (ota.busy) error='Ein Firmware-Transfer läuft. Bitte warten.';
        else if (action === 'otaEnable') {
          if (dirty) error='Bitte Änderungen vor OTA speichern.';
          else if (!/^[!-~]{8,64}$/.test(request.password || '')) error='Ungültiges OTA-Passwort.';
          else if (ota.active) error='OTA ist bereits aktiv.';
          else { ota={active:true,busy:false,pending:false,seconds:300,progress:0,error:''};otaSince=Date.now(); }
        } else if (action === 'otaDisable') {
          if (ota.busy) error='OTA ist beschäftigt.'; else ota.active=false;
        } else if (action === 'simulateOta') {
          if (!ota.active || ota.busy) error='OTA zuerst aktivieren.';
          else {
            ota.busy=true;
            const transfer=setInterval(() => {
              ota.progress=Math.min(100,ota.progress+5);broadcast({type:'ota',ota:{...ota}});
              if (ota.progress===100) { clearInterval(transfer);setTimeout(finish,1500); }
            },180);
          }
        } else if (ota.active && action !== 'close') error='Einstellungen sind während OTA gesperrt.';
        else if (action === 'discardChanges') { state = clone(saved); dirty = false; }
        else if (action === 'selectProfile') {
          if (!state.profiles.some(p => p.id === request.profileId)) error = 'Profil nicht gefunden.';
          else state.selected = request.profileId;
        } else if (action === 'updateProfile') {
          const p = request.profile, index = state.profiles.findIndex(item => item.id === p?.id);
          if (index < 0) error = 'Profil nicht gefunden.';
          else {
            const candidate = {...state.profiles[index], ...p, id:state.profiles[index].id, builtin:state.profiles[index].builtin};
            error = validateProfile(candidate, state.profiles[index]);
            if (!error) state.profiles[index] = {...candidate, name:candidate.name.trim(), brightness:candidate.brightness??255};
          }
        } else if (action === 'createProfile') {
          const source = state.profiles.find(p => p.id === request.sourceId);
          if (state.profiles.length >= state.maxProfiles) error = 'Kein Platz für ein weiteres Profil.';
          else if (request.sourceId !== undefined && !source) error = 'Quellprofil nicht gefunden.';
          else if (!source && !request.profile) error = 'Bitte das neue Profil vollständig einrichten.';
          else {
            const initial = source ? {...source, name:source.name.slice(0,30)+' Kopie'} : {name:'',font:'',color:'#159cff',volume:.3,effect:0,brightness:255};
            const p = {...initial, ...request.profile, id:`p-${Date.now().toString(36)}-${request.id}`, builtin:false};
            error = validateProfile(p);
            if (!error) { p.name=p.name.trim();state.profiles.push(p);state.selected=p.id; }
          }
        } else if (action === 'deleteProfile') {
          const p = state.profiles.find(item => item.id === request.profileId);
          if (!p || p.builtin) error = 'Basisprofile können nicht gelöscht werden.';
          else { state.profiles = state.profiles.filter(item => item.id !== p.id); if(state.selected===p.id) state.selected=state.profiles.find(item=>item.font===p.font&&item.builtin).id; }
        } else if (action === 'moveFont') {
          const index=state.fontOrder.indexOf(request.font), offset=request.offset;
          if(index<0 || ![-1,1].includes(offset) || index+offset<0 || index+offset>=state.fontOrder.length) error='Ungültige Font-Verschiebung.';
          else [state.fontOrder[index],state.fontOrder[index+offset]]=[state.fontOrder[index+offset],state.fontOrder[index]];
        } else if (action === 'reorderFonts') {
          const order=request.fontOrder;
          if (!Array.isArray(order) || order.length!==state.fontOrder.length || new Set(order).size!==order.length || order.some(font=>!state.fontOrder.includes(font))) error='Ungültige Font-Reihenfolge.';
          else state.fontOrder=[...order];
        } else if (action === 'save' || (action === 'close' && request.save)) {
          if (failWrites) error = 'SD-Karte konnte nicht beschrieben werden. (Simulierter Fehler)';
          else { try { localStorage.setItem(storageKey, JSON.stringify(state)); saved=clone(state);dirty=false; } catch (_) {error='Lokaler Speicher nicht verfügbar.';} }
        } else if (action !== 'close') error = 'Unbekannte Aktion.';
        if (!error && action!=='getState') { activity=Date.now(); if(!['save','close','discardChanges','otaEnable','otaDisable','simulateOta'].includes(action)) dirty=true; }
        this.emit({type:'result',id:request.id,ok:!error,...(error?{error}:{})});
        if (!error && action==='close') finish();
        else if (action!=='getState') broadcast(snapshot());
      }, 65);
    }
    close() { if(this.readyState===3)return;this.readyState=3;sockets.delete(this);this.onclose?.({code:1000}); }
  }
  window.SaberPreviewSocket = PreviewSocket;
  setInterval(() => {
    if (ended) return;
    broadcast({type:'signal',rssi:-57});
    if (ota.active) activity=Date.now();
    if (ota.active && !ota.busy) {
      ota.seconds=Math.max(0,Math.ceil((300000-(Date.now()-otaSince))/1000));
      if(!ota.seconds)ota.active=false;
      broadcast({type:'ota',ota:{...ota}});
    }
    if (seconds()===0 && !ota.busy) finish();
    else broadcast({type:'session',secondsRemaining:seconds(),closing:false});
  }, 1000);
  const bar = document.createElement('details'); bar.className='simulator-bar';bar.setAttribute('aria-label','Simulator-Steuerung');
  const caption=document.createElement('strong');caption.textContent='LOKALER SIMULATOR';
  const hint=document.createElement('span');hint.textContent='Kein ESP verbunden · Beispieldaten';
  const connection=document.createElement('button');connection.type='button';connection.textContent='Verbindung trennen';
  connection.onclick=()=>{ online=!online;connection.textContent=online?'Verbindung trennen':'Wieder verbinden';if(!online){for(const socket of [...sockets])socket.close();activity=Date.now();} };
  const expiry=document.createElement('button');expiry.type='button';expiry.textContent='Zeitlimit auslösen';expiry.onclick=finish;
  const reset=document.createElement('button');reset.type='button';reset.textContent='Neustart';reset.onclick=()=>location.reload();
  const label=document.createElement('label'), failure=document.createElement('input');failure.type='checkbox';failure.id='simulateWriteError';failure.onchange=()=>{failWrites=failure.checked;};label.append(failure,'SD-Schreibfehler');
  const summary=document.createElement('summary');summary.append(caption,hint);
  const controls=document.createElement('div');controls.className='simulator-controls';controls.append(connection,expiry,label,reset);
  bar.append(summary,controls);document.body.prepend(bar);
  new ResizeObserver(() => document.documentElement.style.setProperty('--simulator-height',bar.offsetHeight+'px')).observe(bar);
})();

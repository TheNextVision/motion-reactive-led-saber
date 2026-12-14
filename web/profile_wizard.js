/* Local wizard draft: nothing is sent until the final confirmation. */
'use strict';
window.SaberProfileWizard = ({getState, flushEdit, request, perform, openSheet, toast}) => {
  const $ = id => document.getElementById(id);
  let step = 0, sourceId = null, starting = false;

  function value() {
    return {name: $('wizardName').value.trim(), font: $('wizardFont').value,
      color: $('wizardColor').value, effect: Number($('wizardEffect').value),
      brightness: Math.round(Number($('wizardBrightness').value) * 255 / 100),
      volume: Number($('wizardVolume').value) / 100};
  }
  function validate() {
    const profile = value();
    const valid = profile.name && !/[\x00-\x1f]/.test(profile.name) && new TextEncoder().encode(profile.name).length <= 40;
    const error = !valid ? 'Bitte einen Namen mit höchstens 40 UTF-8-Bytes eingeben.'
      : !getState()?.fontOrder.includes(profile.font) ? 'Bitte einen vorhandenen Soundfont wählen.' : '';
    $('wizardError').textContent = error; $('wizardError').hidden = !error;
    if (error) (valid ? $('wizardFont') : $('wizardName')).focus();
    return !error;
  }
  function preview() {
    const p = value(), scene = $('wizardPreview');
    scene.className = `wizard-preview effect-${p.effect}`;
    scene.style.setProperty('--blade', p.color);
    scene.style.setProperty('--brightness', p.brightness / 255);
    window.SaberPulsePreview.configure(scene, getState()?.pulseSettings?.[p.font]);
    window.SaberBladePreview.refresh();
    $('wizardBrightnessValue').textContent = `${$('wizardBrightness').value} %`;
    $('wizardVolumeValue').textContent = `${$('wizardVolume').value} %`;
    $('wizardSummary').replaceChildren();
    for (const [label, text] of [['Profil', p.name], ['Soundfont', p.font], ['Farbe', p.color.toUpperCase()], ['Effekt', $('wizardEffect').selectedOptions[0]?.textContent], ['Helligkeit', `${$('wizardBrightness').value} %`]]) {
      const term = document.createElement('dt'), detail = document.createElement('dd');
      term.textContent = label; detail.textContent = text;
      $('wizardSummary').append(term, detail);
    }
  }
  function showStep() {
    for (let i = 0; i < 3; i++) {
      $(`wizardStep${i}`).hidden = i !== step;
      const marker = document.querySelectorAll('.wizard-steps li')[i];
      if (i === step) marker.setAttribute('aria-current', 'step'); else marker.removeAttribute('aria-current');
    }
    $('wizardBack').hidden = step === 0;
    $('wizardNext').hidden = step === 2;
    $('wizardFinish').hidden = step !== 2;
    $('wizardError').hidden = true;
    preview();
    $('wizardDialog').scrollTop = 0;
    if (step === 0) $('wizardName').focus();
    else { const heading = $(`wizardStep${step}`).querySelector('h3'); heading.tabIndex = -1; heading.focus(); }
  }
  async function open(copy = false, overrides = {}) {
    if (starting) return;
    starting = true;
    try {
      await flushEdit();
      const state = getState(), source = state?.profiles.find(p => p.id === state.selected);
      if (!state || state.profiles.length >= state.maxProfiles) throw new Error('Kein Platz für ein weiteres Profil.');
      if (copy && !source) throw new Error('Bitte zuerst ein Profil wählen.');
      sourceId = copy ? source.id : null;
      let copyName = source?.name || '';
      while (new TextEncoder().encode(copyName).length > 30) copyName = Array.from(copyName).slice(0, -1).join('');
      const initial = {...(copy ? {...source, name: copyName + ' Kopie'}
        : {name: '', font: state.fontOrder[0], color: '#159cff', effect: 0, brightness: 255, volume: .3}), ...overrides};
      $('wizardFont').replaceChildren(...state.fontOrder.map(font => new Option(font, font)));
      $('wizardEffect').replaceChildren(...[...$('effect').options].map(option => new Option(option.textContent, option.value)));
      $('wizardName').value = initial.name; $('wizardFont').value = initial.font;
      $('wizardColor').value = initial.color; $('wizardEffect').value = initial.effect;
      $('wizardBrightness').value = Math.round((initial.brightness ?? 255) * 100 / 255);
      $('wizardVolume').value = Math.round(initial.volume * 100);
      $('wizardMode').textContent = copy ? 'PROFIL DUPLIZIEREN' : 'NEUES PROFIL';
      $('wizardTitle').textContent = copy ? 'Deine eigene Variante' : 'Dein neues Profil';
      step = 0; openSheet('wizardDialog', 'bladeNav'); showStep();
    } finally { starting = false; }
  }
  $('wizardNext').addEventListener('click', () => { if (validate()) { step++; showStep(); } });
  $('wizardBack').addEventListener('click', () => { step--; showStep(); });
  $('wizardFinish').addEventListener('click', () => perform(async () => {
    if (!validate()) return;
    await request('createProfile', {...(sourceId ? {sourceId} : {}), profile: value()});
    await request('getState');
    $('wizardDialog').close();
    toast('Profil angelegt. Mit „Speichern“ dauerhaft auf der SD-Karte sichern.');
  }));
  for (const id of ['wizardColor', 'wizardEffect', 'wizardBrightness', 'wizardVolume']) $(id).addEventListener('input', preview);
  $('createProfile').addEventListener('click', () => perform(() => open(false)));
  for (const id of ['duplicateProfile', 'soundCreateProfile']) $(id).addEventListener('click', () => perform(() => open(true)));
  // Enter advances the current step instead of submitting a dialog or reloading.
  $('wizardDialog').addEventListener('keydown', event => {
    if (event.key === 'Enter' && event.target.tagName === 'INPUT' && event.target.type === 'text') {
      event.preventDefault(); if (step < 2) $('wizardNext').click();
    }
  });
  return {open};
};

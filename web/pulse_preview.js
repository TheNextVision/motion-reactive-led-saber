/* Same Gaussian and integer rounding as idlePulseEffect()/helper_math.cpp.
   Values come from the selected SD font; defaults match sdcard.cpp. */
window.SaberPulsePreview = (() => {
  'use strict';
  const defaults = [100, 255, 10, 500, 200, 150, 50];
  const surfaces = new Map();
  const motion = matchMedia('(prefers-reduced-motion: reduce)');
  let frame = 0;
  const randomRange = (center, variation) => variation
    ? Math.floor(center - variation + Math.random() * variation * 2) : center;
  function brightness(t, mu, sigma, min, max) {
    return Math.round(min + (max - min) * Math.exp(-Math.pow(t - mu, 2) / (2 * sigma * sigma))) / 255;
  }
  function draw(now) {
    frame = 0;
    if (document.hidden || motion.matches) return;
    let active = false;
    for (const [scene, s] of surfaces) {
      const dialog = scene.closest('dialog');
      if (!scene.classList.contains('effect-1') || scene.classList.contains('blade-off') ||
          (dialog ? !dialog.open : document.querySelector('dialog[open]')) || !scene.getClientRects().length) continue;
      active = true;
      if (s.start === null) s.start = now;
      const [min, max, interval, mu, muVariation, sigma, sigmaVariation] = s.values;
      if (now - s.updated > interval) {
        s.updated = now;
        const elapsed = Math.floor(now - s.start);
        scene.style.setProperty('--pulse-level', brightness(elapsed, s.mu, s.sigma, min, max));
        if (elapsed > s.mu + 3 * s.sigma) {
          s.mu = randomRange(mu, muVariation);
          s.sigma = randomRange(sigma, sigmaVariation);
          s.start = now;
        }
      }
    }
    if (active) frame = requestAnimationFrame(draw);
  }
  function refresh() {
    if (motion.matches) for (const scene of surfaces.keys()) scene.style.setProperty('--pulse-level', 1);
    if (!frame && !document.hidden && !motion.matches) frame = requestAnimationFrame(draw);
  }
  function configure(scene, parameters = defaults) {
    const values = parameters.length === 7 ? parameters : defaults;
    const old = surfaces.get(scene);
    if (!old || old.values.some((value, i) => value !== values[i])) {
      surfaces.set(scene, {values: [...values], mu: values[3], sigma: values[5], start: null, updated: 0});
    }
    refresh();
  }
  document.addEventListener('visibilitychange', refresh);
  document.addEventListener('close', refresh, true);
  motion.addEventListener('change', refresh);
  return {configure, refresh, brightness};
})();

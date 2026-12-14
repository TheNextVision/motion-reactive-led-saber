/* Sparkle varies individual LED positions, never scrolls a texture or dims the
   whole blade. The white core stays bright; small changes blend over time. */
window.SaberBladePreview = (() => {
  'use strict';
  const motion = matchMedia('(prefers-reduced-motion: reduce)');
  const leds = 130;
  const surfaces = [...document.querySelectorAll('.blade-visual')].map(blade => {
    const canvas = document.createElement('canvas');
    canvas.className = 'blade-sparkle'; canvas.width = 4; canvas.height = leds;
    canvas.setAttribute('aria-hidden', 'true'); blade.append(canvas);
    return {canvas, context: canvas.getContext('2d'), level: new Float32Array(leds), target: new Float32Array(leds), changed: 0};
  });
  let frame = 0, lastFrame = 0;
  function visible(surface) {
    if (motion.matches || document.hidden || !surface.context) return false;
    const canvas = surface.canvas;
    if (!canvas.closest('.effect-2') || canvas.closest('.blade-off')) return false;
    const dialog = canvas.closest('dialog');
    if (dialog ? !dialog.open : document.querySelector('dialog[open]')) return false;
    return canvas.getClientRects().length > 0;
  }
  function draw(now) {
    frame = 0;
    const active = surfaces.filter(visible);
    if (!active.length) { lastFrame = 0; return; }
    // 30 fps is enough for a gentle preview; LED targets change at 10 Hz.
    if (now - lastFrame >= 32) {
      const blend = lastFrame ? 1 - Math.exp(-Math.min(now - lastFrame, 100) / 75) : 1;
      lastFrame = now;
      for (const s of active) {
        if (now - s.changed >= 100) {
          s.changed = now;
          for (let i = 0; i < leds; i++) s.target[i] = Math.random() < .8 ? .025 + Math.random() * .115 : 0;
        }
        s.context.clearRect(0, 0, 4, leds);
        for (let i = 0; i < leds; i++) {
          s.level[i] += (s.target[i] - s.level[i]) * blend;
          s.context.fillStyle = `rgba(30,55,75,${s.level[i]})`;
          s.context.fillRect(0, i, 4, 1);
        }
      }
    }
    frame = requestAnimationFrame(draw);
  }
  function refresh() {
    if (motion.matches) for (const s of surfaces) s.context?.clearRect(0, 0, 4, leds);
    if (!frame && surfaces.some(visible)) frame = requestAnimationFrame(draw);
  }
  document.addEventListener('visibilitychange', refresh);
  document.addEventListener('close', refresh, true);
  motion.addEventListener('change', refresh);
  return {refresh};
})();

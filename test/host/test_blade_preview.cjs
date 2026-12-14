/* Exercise the actual renderer: bounded local changes and no work when hidden. */
const assert = require('node:assert/strict'), fs = require('node:fs'), vm = require('node:vm');
let queued = null, effect = true, bladeOff = false, clearCount = 0, calls = [], alpha = 0;
const listeners = {}, motion = {matches:false,addEventListener:(name,fn)=>listeners.motion=fn};
const context = {
  clearRect(){ ++clearCount; calls=[]; },
  set fillStyle(value){ alpha=Number(value.match(/,([\d.]+)\)$/)[1]); },
  fillRect(x,y,w,h){calls.push({x,y,w,h,alpha});}
};
const canvas = {setAttribute(){},getContext:()=>context,getClientRects:()=>[{}],
  closest(selector){return selector==='.effect-2' ? effect : selector==='.blade-off' ? bladeOff : null;}};
const document = {hidden:false,querySelectorAll:()=>[{append(){}}],createElement:()=>canvas,
  querySelector:()=>null,addEventListener:(name,fn)=>listeners[name]=fn};
const scope = {window:{},document,matchMedia:()=>motion,Float32Array,Math,
  requestAnimationFrame(fn){queued=fn;return 1;}};
vm.runInNewContext(fs.readFileSync('web/blade_preview.js','utf8'),scope);
const refresh = scope.window.SaberBladePreview.refresh;
function tick(time){const fn=queued;queued=null;fn?.(time);}
refresh();tick(100);
assert.equal(canvas.height,130);assert.equal(calls.length,130);
const first=calls.map(c=>c.alpha);
for(const call of calls){assert(call.alpha>=0 && call.alpha<=.141);assert.equal(call.h,1);}
tick(204);
assert(calls.some((c,i)=>c.alpha!==first[i]));
assert.deepEqual(calls.map(c=>c.y),Array.from({length:130},(_,i)=>i));
document.hidden=true;tick(240);assert.equal(queued,null);
document.hidden=false;refresh();assert(queued);
bladeOff=true;tick(280);assert.equal(queued,null);
bladeOff=false;effect=false;refresh();assert.equal(queued,null);
effect=true;refresh();tick(320);
const before=clearCount;motion.matches=true;listeners.motion();
assert(clearCount>before);tick(360);assert.equal(queued,null);
console.log('Blade preview passed: stationary LED positions, subtle local variation, pause when hidden/off and reduced motion.');

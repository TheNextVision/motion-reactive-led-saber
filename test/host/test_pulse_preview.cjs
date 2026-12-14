const assert = require('node:assert/strict');
const fs = require('node:fs'), vm = require('node:vm');
let callback, frames = 0, level;
const listeners = {};
const document = {hidden:false, addEventListener:(name, fn)=>listeners[name]=fn, querySelector:()=>null};
const context = {window:{},document,Math,Map,matchMedia:()=>({matches:false,addEventListener(){}}),
  requestAnimationFrame:fn=>{callback=fn;return ++frames;}};
vm.runInNewContext(fs.readFileSync('web/pulse_preview.js','utf8'),context);
const pulse = context.window.SaberPulsePreview;
const scene = {closest:()=>null,classList:{contains:name=>name==='effect-1'},getClientRects:()=>[{}],
  style:{setProperty:(key,value)=>{level=value;}}};
// Fixed sample points match round(min + (max-min)*exp(...)) in helper_math.cpp.
assert.equal(pulse.brightness(500,500,150,100,255),1);
assert.equal(pulse.brightness(50,500,150,100,255),102/255);
assert.equal(pulse.brightness(350,500,150,100,255),194/255);
pulse.configure(scene,[180,240,10,1000,0,300,0]);
callback(0);callback(1000);assert.equal(level,240/255);
callback(2000);assert.equal(level,180/255);
callback(3000);assert.equal(level,240/255); // New cycle, same zero-variation parameters.
document.hidden=true;const before=frames;callback(3010);assert.equal(frames,before);
console.log('Pulse preview passed: firmware Gaussian samples, SD parameters, cycle restart and background pause.');

const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('web/app.js','utf8').split('  let signalRssi = null, signalAt = 0;')[1].split('  setInterval(renderSignal, 1000);')[0];
let now=10000;const nodes={debugRssi:{},signalDetail:{}},bars=Array.from({length:5},()=>({lit:false,classList:{toggle(name,value){this.owner.lit=value;}}}));
for(const bar of bars)bar.classList.owner=bar;
const ctx={connected:true,closing:false,signalRssi:null,signalAt:now,Date:{now:()=>now},Number,setInterval(){},document:{querySelectorAll:()=>bars},$:id=>nodes[id]};
vm.createContext(ctx);vm.runInContext(source,ctx);
for(const [rssi,count] of [[-95,0],[-90,1],[-80,2],[-70,3],[-60,4],[-50,5],[-57,4],[null,0]]){
 ctx.signalRssi=rssi;ctx.renderSignal();assert.equal(bars.filter(b=>b.lit).length,count);
}
ctx.signalRssi=-57;ctx.renderSignal();assert.equal(nodes.debugRssi.textContent,'-57 dBm');
now+=7001;ctx.renderSignal();assert.equal(nodes.debugRssi.textContent,'— dBm');assert.equal(bars.filter(b=>b.lit).length,0);
now=10000;ctx.connected=false;ctx.renderSignal();assert.equal(bars.filter(b=>b.lit).length,0);
console.log('Signal tests passed: RSSI boundaries, null, stale readings and disconnect.');

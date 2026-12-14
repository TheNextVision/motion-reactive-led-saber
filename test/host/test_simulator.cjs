/* Protocol tests for the actual simulator; no browser or hardware involved. */
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
let now=1000,nextTimer=1;const timers=new Map(),store=new Map();
function schedule(fn,delay,interval=0){const id=nextTimer++;timers.set(id,{fn,at:now+delay,interval});return id;}
function advance(ms){const end=now+ms;for(;;){let first=null;for(const [id,t]of timers)if(t.at<=end&&(!first||t.at<first[1].at))first=[id,t];if(!first)break;const[id,t]=first;timers.delete(id);now=t.at;if(t.interval)timers.set(id,{...t,at:now+t.interval});t.fn();}now=end;}
const element=()=>({append(){},setAttribute(){},offsetHeight:32,style:{setProperty(){}}});
const context={window:{},document:{createElement:element,body:{prepend(){}},documentElement:{style:{setProperty(){}}}},
  Date:class extends Date{static now(){return now;}},TextEncoder,console,
  localStorage:{getItem:key=>store.get(key)||null,setItem:(key,value)=>store.set(key,value)},
  setTimeout:(fn,delay)=>schedule(fn,delay),setInterval:(fn,delay)=>schedule(fn,delay,delay),
  clearInterval:id=>timers.delete(id),ResizeObserver:class{constructor(fn){this.fn=fn;}observe(){this.fn();}},location:{reload(){}}};
vm.runInNewContext(fs.readFileSync('tools/simulator.js','utf8'),context);
const socket=new context.window.SaberPreviewSocket('ws://simulator:81'),messages=[];
socket.onmessage=event=>messages.push(JSON.parse(event.data));advance(100);
let sequence=0;
const state=()=>messages.filter(m=>m.type==='state').at(-1);
function request(action,fields={}){const id=++sequence;socket.send(JSON.stringify({id,action,...fields}));advance(80);return messages.find(m=>m.type==='result'&&m.id===id);}
assert.equal(state().profiles.length,8);assert.equal(state().maxProfiles,40);
assert.equal(state().secondsRemaining,null); // Connected preview socket has no time limit.
const fresh={name:'Fresh',font:state().fontOrder[1],color:'#159cff',volume:.3,effect:2,brightness:128};
assert.equal(request('createProfile',{profile:{...fresh,font:'Missing'}}).ok,false);
assert.equal(state().profiles.length,8);
assert.equal(request('createProfile',{profile:fresh}).ok,true);
let custom=state().profiles.find(p=>p.id===state().selected);
assert.equal(custom.name,'Fresh');assert.equal(custom.builtin,false);
assert.equal(request('updateProfile',{profile:{...custom,font:state().fontOrder[2]}}).ok,true);
custom=state().profiles.find(p=>p.id===state().selected);
assert.equal(custom.font,state().fontOrder[2]);
assert.equal(request('updateProfile',{profile:{...custom,font:'Missing',name:'Bad'}}).ok,false);
assert.equal(state().profiles.find(p=>p.id===custom.id).name,'Fresh');
assert.equal(request('updateProfile',{profile:{...state().profiles[0],font:state().fontOrder[2]}}).ok,false);
assert.equal(request('createProfile',{sourceId:custom.id,profile:{...fresh,name:'Copy'}}).ok,true);
const copyId=state().selected;
assert.equal(request('deleteProfile',{profileId:copyId}).ok,true);
assert.equal(request('deleteProfile',{profileId:custom.id}).ok,true);
assert.equal(request('selectProfile',{profileId:state().profiles.at(-1).id}).ok,true);
assert.equal(state().selected,'f-demo-8');
assert.equal(request('otaEnable',{password:'example-password-123'}).ok,false); // Unsaved selection.
assert.equal(request('save').ok,true);
const checkpoint=JSON.parse(JSON.stringify(state()));
const storedBefore=JSON.stringify([...store]);
assert.equal(request('createProfile',{profile:fresh}).ok,true);
assert.equal(request('moveFont',{font:state().fontOrder[0],offset:1}).ok,true);
assert.equal(request('discardChanges').ok,true);
assert.deepEqual(state().profiles,checkpoint.profiles);
assert.deepEqual(state().fontOrder,checkpoint.fontOrder);
assert.equal(state().selected,checkpoint.selected);
assert.equal(state().dirty,false);
assert.equal(socket.readyState,1);
assert.equal(JSON.stringify([...store]),storedBefore);
assert.equal(request('otaEnable',{password:'short'}).ok,false);
assert.equal(request('otaEnable',{password:'example-password-123'}).ok,true);
assert.equal(state().ota.active,true);assert.equal(state().dirty,false);
assert.equal(request('selectProfile',{profileId:state().profiles[0].id}).ok,false);
assert.equal(request('otaDisable').ok,true);
assert.equal(request('moveFont',{font:state().fontOrder[0],offset:1}).ok,true);
assert.equal(request('save').ok,true);
assert.equal(request('otaEnable',{password:'example123'}).ok,true);
advance(301000);assert.equal(messages.filter(m=>m.type==='ota').at(-1).ota.active,false);
assert.equal(socket.readyState,1); // A connected device keeps the session open during and after OTA.
assert.equal(request('otaEnable',{password:'example-password-123'}).ok,true);
assert.equal(request('simulateOta').ok,true);
assert.equal(request('close',{save:false}).ok,false); // Cannot interrupt an active transfer.
advance(6000);
assert.equal(messages.filter(m=>m.type==='ota').at(-1).ota.progress,100);
assert.equal(socket.readyState,3);
console.log('Simulator tests passed: full library, selection, save guard, password, edit lock, ordering, OTA expiry and demo transfer.');

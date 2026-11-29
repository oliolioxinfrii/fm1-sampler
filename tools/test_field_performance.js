// Node regression harness for the embedded pure DSP and invalidation helpers.
const fs=require('node:fs'),assert=require('node:assert/strict'),vm=require('node:vm');
const html=fs.readFileSync(require('node:path').join(__dirname,'../android/app/src/main/assets/field-recording.html'),'utf8');
const scripts=[...html.matchAll(/<script(?:\s[^>]*)?>([\s\S]*?)<\/script>/g)].map(x=>x[1]);
for(const script of scripts)new vm.Script(script);
const main=scripts[0],extract=(a,b)=>{const i=main.indexOf(a),j=main.indexOf(b,i);assert(i>=0&&j>i);return main.slice(i,j);};
const key=extract('function restorationKey(){','function applyRestorationStage(');
const fft=extract('function fft(','const win=');
const test=vm.runInNewContext(`(()=>{let p={dc:false,click:false,hum:false,denoise:false,filter:false,expand:false},profile=null,profileVersion=0;${key}${fft}
let base=restorationKey();p.gain=true;p.level=12;p.comp=true;p.ct=-20;p.pitch=4;if(base!==restorationKey())throw Error('preparation invalidates restoration');
p.hp=900;if(base!==restorationKey())throw Error('disabled filter invalidates restoration');
p.filter=true;let enabled=restorationKey();if(enabled===base)throw Error('enabled filter did not invalidate');
p.hp=1200;if(restorationKey()===enabled)throw Error('filter adjustment did not invalidate');
p.filter=false;p.denoise=true;if(restorationKey()!==base)throw Error('unlearned denoise invalidates restoration');
profile=[[]];profileVersion++;let learned=restorationKey();if(learned===base)throw Error('profile did not invalidate');
profileVersion++;if(restorationKey()===learned)throw Error('new profile did not invalidate');
let re=Float64Array.from({length:1024},(_,i)=>Math.sin(i*.37)+.2*Math.cos(i*.11)),im=new Float64Array(1024),original=re.slice();fft(re,im);fft(re,im,true);for(let i=0;i<re.length;i++)if(Math.abs(re[i]-original[i])>1e-10||Math.abs(im[i])>1e-10)throw Error('FFT round trip');
return true})()`);
assert(test);console.log('field performance: script syntax, restoration invalidation and FFT round trip passed');

// Execute the same worker program, using a deterministic message sink.
const pure=extract('function difference(','function fft(')+extract('function fft(','const win=')+extract('function spectrum(','function learn(')+extract('function denoise(','let restoredKey=')+extract('function learnNoiseProfile(','let restoreWorker=');
const workerSource=new Function("const restoration=['dc','click','hum','denoise','filter','expand'];"+pure+"return restorationWorkerSource()")();
new vm.Script(workerSource);
const messages=[],self={postMessage:m=>messages.push(m)};
new Function('self','performance',workerSource)(self,{now:()=>0});
const source=[Float32Array.from({length:24000},(_,i)=>.02+.2*Math.sin(i*.17)+.03*Math.sin(i*.01))],params={dc:true,click:true,hum:false,denoise:false,filter:true,expand:false,hp:60,hps:12,lp:10000,lps:12};
const load=()=>self.onmessage({data:{kind:'source',channels:source,sr:24000}}),render=(id,p,preview)=>self.onmessage({data:{kind:'render',id,key:String(id),params:p,profile:null,profileVersion:0,preview}});
load();render(1,params,{lo:500,hi:5500});assert.equal(messages[0].kind,'preview');assert.equal(messages[0].retained[0].length,5000);assert.equal(messages[1].kind,'complete');assert.equal(messages[1].retained[0].length,24000);
render(2,{...params,hp:120});assert.equal(messages[2].reused,2);const cached=messages[2].retained[0];load();render(3,{...params,hp:120});assert.equal(messages[3].reused,0);assert.deepEqual(messages[3].retained[0],cached);console.log('field worker: preview ordering, cache reuse and full output equality passed');

// A valid cached denoise prefix should bypass a redundant local FFT render.
const denoiseParams={...params,denoise:true,reduction:15,sensitivity:55},noise=[new Float64Array(513).fill(.01)];
load();let offset=messages.length;const noiseRender=(id,p)=>self.onmessage({data:{kind:'render',id,key:String(id),params:p,profile:noise,profileVersion:1,preview:{lo:500,hi:5500}}});
noiseRender(4,denoiseParams);assert.deepEqual(messages.slice(offset).map(m=>m.kind),['preview','complete']);offset=messages.length;
noiseRender(5,{...denoiseParams,hp:120});assert.deepEqual(messages.slice(offset).map(m=>m.kind),['complete']);assert.equal(messages[offset].reused,3);offset=messages.length;
noiseRender(6,{...denoiseParams,hp:120,reduction:18});assert.deepEqual(messages.slice(offset).map(m=>m.kind),['preview','complete']);assert.equal(messages[offset+1].reused,2);console.log('field worker: cached denoise preview bypass passed');

// Startup modal and acceleration policy: execute the actual helpers with a DOM stub.
const startupHelpers=extract('function syncStartupState()','const specs=');
const startupCheck=new Function(startupHelpers+`let src=null;let nodes={};for(const id of ['startupNotice','file','name','status','ordinary'])nodes[id]={};nodes.stage={children:[nodes.ordinary,nodes.file,nodes.startupNotice]};const $=id=>nodes[id];syncStartupState();if(nodes.startupNotice.hidden||!nodes.ordinary.inert||nodes.file.inert)throw Error('empty gate');for(const id of ['transport','dc','filter','comp','expand','gain','norm'])if(fieldInputAllowed(false,id))throw Error('empty command '+id);for(const id of ['record','theme','exit'])if(!fieldInputAllowed(false,id))throw Error('empty allowed '+id);src=[new Float32Array(3)];syncStartupState();if(!nodes.startupNotice.hidden||nodes.ordinary.inert)throw Error('loaded gate');for(const page of [null,'filter','comp','fade','denoise','hum','gain','expand','norm'])for(let i=0;i<4;i++){let expected=!page||page==='filter'&&i<2||page==='comp'||page==='fade'||page==='denoise'&&i===1;if(fieldAccelerates(page,i)!==expected)throw Error('accel '+page+' '+i);}return true;`)();
assert(startupCheck);assert(!main.includes('function demo()'));assert(!main.includes('demo();'));console.log('field startup: modal gate and selective acceleration passed');

// Automatic stationarity search includes later material and does not accept silence.
let seed=42;const rand=()=>((seed=Math.imul(seed,1664525)+1013904223|0)>>>0)/4294967296;
const sr=24000,arr=new Float32Array(sr*5);for(let i=0;i<arr.length;i++){let sec=i/sr;arr[i]=sec<1?(.1+.1*Math.sin(sec*42))*Math.sin(i*(.1+.00001*i)):sec<2?.25*Math.sin(i*.55):.08*(2*rand()-1);}
const noiseSend=data=>{self.onmessage({data});return messages[messages.length-1]};noiseSend({kind:'source',channels:[arr],sr});let candidate=noiseSend({kind:'noise-auto',id:100}).result;assert(candidate&&candidate.lo>=sr*1.8&&candidate.hi>=sr*4.6);let learnedProfile=noiseSend({kind:'noise-learn',id:101,lo:sr*3,hi:sr*4});assert.equal(learnedProfile.result[0].length,513);assert(noiseSend({kind:'noise-learn',id:102,lo:0,hi:10}).error);noiseSend({kind:'source',channels:[new Float32Array(sr)],sr});assert.equal(noiseSend({kind:'noise-auto',id:103}).result,null);console.log('field noise: later stationary region, arbitrary profile, short rejection and silence passed');

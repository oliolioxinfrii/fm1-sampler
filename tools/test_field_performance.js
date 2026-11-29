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

// Exercise the actual selection handlers in isolation, including the V2 stride.
const noiseNavigation=extract('function setNoiseBound(','function scheduleNoiseGraph()')+extract('function bindNoiseGraph(){','function requestNoise(kind){');
const noisePolicy=extract('function fieldAccelerates(','function fieldInputAllowed(');
const noiseGestureCheck=new Function('assert',noiseNavigation+noisePolicy+`
const cl=(x,a,b)=>Math.max(a,Math.min(b,x)),sr=48000,N=1024,duration=()=>300,src=[{length:300*sr}];
let p0=10,p1=10.65,a=.1,b=.9,pos=.2,cursor=.3,v0=.2,v1=.4,noiseView=null,noiseJob={id:3},noiseMessage='pending';
const node=()=>({getBoundingClientRect:()=>({left:0,top:0,width:1000}),setPointerCapture(){},hasPointerCapture(){return true;}});
const cv=node(),ov=node(),$=id=>id==='graph'?cv:ov;
let draws=0,edits=0;function scheduleNoiseGraph(){draws++;}function syncParams(){edits++;}function refreshWindowState(){}function draw(){}
const e=(pointerId,x,y=0)=>({pointerId,clientX:x,clientY:y,preventDefault(){}});
const sameSelection=()=>{assert.equal(p0,10);assert.equal(p1,10.65);assert.equal(a,.1);assert.equal(b,.9);assert.equal(pos,.2);assert.equal(cursor,.3);assert.equal(v0,.2);assert.equal(v1,.4);assert.equal(noiseJob.id,3);assert.equal(noiseMessage,'pending');assert.equal(edits,0);};
const width=()=>noiseSpan()[1]-noiseSpan()[0],near=(a,b)=>assert(Math.abs(a-b)<1e-8);
bindNoiseGraph();const start=noiseSpan()[0],w=width();
cv.onpointerdown(e(1,500));cv.onpointerup(e(1,500));near(noiseSpan()[0],start);sameSelection();
cv.onpointerdown(e(2,500));cv.onpointermove(e(2,250));cv.onpointerup(e(2,250));near(noiseSpan()[0],start+w*.25);near(width(),w);sameSelection();
cv.onpointerdown(e(3,250));cv.onpointerdown(e(4,750));const anchor=noiseSpan()[0]+width()*.5;
cv.onpointermove(e(3,0));cv.onpointermove(e(4,1000));near(width(),w*.5);near(noiseSpan()[0]+width()*.5,anchor);
cv.onpointerup(e(4,1000));const afterPinch=noiseSpan()[0];cv.onpointermove(e(3,100));assert(noiseSpan()[0]<afterPinch);cv.onpointercancel(e(3,100));const stopped=noiseSpan()[0];cv.onpointermove(e(3,500));near(noiseSpan()[0],stopped);sameSelection();
ov.onpointerdown(e(5,800));near((noiseSpan()[0]+noiseSpan()[1])/2,240);ov.onpointermove(e(5,1000));near(noiseSpan()[1],300);ov.onpointerup(e(5,1000));sameSelection();
cv.onwheel({...e(6,500),deltaY:-300});assert(width()<w*.5);sameSelection();assert(draws>0);
// Diagonal/vertical pinch, captured motion beyond the graph, and strip ownership.
setNoiseView(100,110);cv.onpointerdown(e(7,500,10));cv.onpointerdown(e(8,500,60));
cv.onpointermove(e(8,500,110));near(width(),5);near((noiseSpan()[0]+noiseSpan()[1])/2,105);
cv.onpointermove(e(8,500,60));near(width(),10);cv.onpointerup(e(7,500,10));cv.onlostpointercapture(e(8,500,60));sameSelection();
setNoiseView(100,110);cv.onpointerdown(e(9,250,40));ov.onpointerdown(e(10,750,40));near(noiseSpan()[0],100);
ov.onpointermove(e(10,1250,40));near(width(),5);ov.onpointerup(e(10,1250,40));cv.onpointerup(e(9,250,40));sameSelection();
ov.onpointerdown(e(11,400));near((noiseSpan()[0]+noiseSpan()[1])/2,120);
const stripWidth=width();ov.onpointerdown(e(12,700));ov.onpointermove(e(12,900));cv.onpointerdown(e(13,200));cv.onpointermove(e(13,800));
near((noiseSpan()[0]+noiseSpan()[1])/2,120);near(width(),stripWidth);
ov.onpointermove(e(11,600));near((noiseSpan()[0]+noiseSpan()[1])/2,180);ov.onpointercancel(e(11,600));ov.onpointermove(e(11,100));near((noiseSpan()[0]+noiseSpan()[1])/2,180);sameSelection();
// Reversing after hitting a clamped zoom boundary is based on the original gesture.
setNoiseView(0,300);cv.onpointerdown(e(14,200));cv.onpointerdown(e(15,800));cv.onpointermove(e(15,500));near(width(),300);
cv.onpointermove(e(15,800));near(width(),300);cv.onpointermove(e(15,1400));near(width(),150);
cv.onpointerup(e(14,200));cv.onpointerup(e(15,1400));sameSelection();
setNoiseView(10,10.01);assert.equal(noiseSurfaceStep(),1);const fine=noiseStride();
setNoiseView(0,300);assert(noiseStride()>fine*100);assert(noiseSurfaceStep()>1);
assert(fieldAccelerates('denoise',0,true)&&fieldAccelerates('denoise',1,true));assert(!fieldAccelerates('denoise',0,false)&&fieldAccelerates('denoise',1,false));
// Visible marker crossing the right edge expands only that edge.
setNoiseView(9.9,11);setNoiseBound('noiseEnd',12);near(p1,12);near(noiseSpan()[0],9.9);near(noiseSpan()[1],12.11);assert.equal(noiseJob,null);
// Moving an already offscreen OUT in either direction must reveal it.
for(const target of [11.9,12.1]){
  p1=12;setNoiseView(2,4);near(noiseSpan()[1],4);
  setNoiseBound('noiseEnd',target);near(p1,target);near(noiseSpan()[0],2);near(noiseSpan()[1],target+.2);
}
// Symmetric behavior for IN, whether crossing or already offscreen.
p0=10;p1=14;setNoiseView(9,13);setNoiseBound('noiseStart',8);
near(noiseSpan()[0],7.6);near(noiseSpan()[1],13);
for(const target of [7.9,8.1]){
  p0=8;setNoiseView(10,13);
  setNoiseBound('noiseStart',target);near(p0,target);near(noiseSpan()[0],target-.3);near(noiseSpan()[1],13);
}
// Follow the marker's actual side, not its IN/OUT label.
p0=8;p1=14;setNoiseView(1,3);setNoiseBound('noiseStart',8.5);
near(noiseSpan()[0],1);near(noiseSpan()[1],8.7);
setNoiseView(20,25);setNoiseBound('noiseEnd',13);
near(noiseSpan()[0],12.5);near(noiseSpan()[1],25);
// In-view edits and no-op edits preserve the manually chosen viewport.
setNoiseView(7,15);setNoiseBound('noiseEnd',12);near(noiseSpan()[0],7);near(noiseSpan()[1],15);
setNoiseView(20,25);setNoiseBound('noiseEnd',12);near(noiseSpan()[0],20);near(noiseSpan()[1],25);
// Recording endpoints and minimum selection length remain clamped.
setNoiseView(9,11);setNoiseBound('noiseEnd',500);near(p1,300);near(noiseSpan()[0],9);near(noiseSpan()[1],300);
setNoiseView(20,25);setNoiseBound('noiseStart',-1);near(p0,0);near(noiseSpan()[0],0);near(noiseSpan()[1],25);
setNoiseBound('noiseStart',500);near(p0,p1-N/sr);assert(p0<p1);near(noiseSpan()[1],300);
assert.equal(a,.1);assert.equal(b,.9);assert.equal(pos,.2);assert.equal(cursor,.3);assert.equal(v0,.2);assert.equal(v1,.4);return true;`)(assert);
assert(noiseGestureCheck);console.log('field noise navigation: pan, pinch, wheel, overview, boundary isolation, acceleration stride and anchored offscreen reveal passed');

// The graph is a .window, not a .popup: native touch handling needs a matching selector.
assert(/<div id="popup" class="window"/.test(html));assert(/#popup\[data-process=denoise\] #graph\{touch-action:none/.test(html));console.log('field noise touch: matching touch-action selector, 2D pinch and strip isolation passed');

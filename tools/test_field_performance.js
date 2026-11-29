// Node regression harness for the embedded pure DSP and invalidation helpers.
const fs=require('node:fs'),assert=require('node:assert/strict'),vm=require('node:vm');
const html=fs.readFileSync(require('node:path').join(__dirname,'../android/app/src/main/assets/field-recording.html'),'utf8');
const scripts=[...html.matchAll(/<script(?:\s[^>]*)?>([\s\S]*?)<\/script>/g)].map(x=>x[1]);
for(const script of scripts)new vm.Script(script);
const main=scripts[0],extract=(a,b)=>{const i=main.indexOf(a),j=main.indexOf(b,i);assert(i>=0&&j>i);return main.slice(i,j);};
const key=extract('function restorationKey(){','function process(){');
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

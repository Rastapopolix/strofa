// synth.c's knobs: they do what they say, whatever they are set to the sound stays whole, and a song keeps them (and an older song has none)
import assert from'node:assert';import{boot,V,P,TUNES,SR}from'./lib.mjs';
const N=32,b0=boot(),is=(i,w)=>b0.e.knob_is(i,w),NAME=Array.from({length:N},(_,i)=>b0.str(b0.e.knob_name(i)));assert.equal(NAME[1],'CUTOFF');assert.equal(NAME[21],'FEEDBK');
const at={TYPE:0,CUT:1,RES:2,ENV:3,ATK:4,DEC:5,SUS:6,REL:7,TO:8,RATE:9,DEP:10,WAVE:11,DRIVE:16,ECHO:17,VERB:18,PAN:19,TIME:20,FEED:21,TONE:22,LEVEL:23,DECAY:24,DAMP:25,SAT:28,PUMP:29,LOCUT:30,WOB:31};
const synth=(part,sound,ks,secs=2,tune=[[57,16]])=>{const b=boot(),{e}=b;e.set(V.PART,0,part);e.set(V.SOUND,0,sound);for(const[k,x]of Object.entries(ks))e.set(V.KNOB,at[k],x);const L=[],R=[];const run=s=>{for(const f of b.run(s))for(let i=0;i<512;i++){L.push(f[i]);R.push(f[512+i])}};run(.1);for(const[n,l]of tune){e.down(n,100);run(l*b.spb()*.9);e.up(n);run(l*b.spb()*.1)}run(Math.max(0,secs-L.length/SR));return[L,R]};
const rms=(a,s=0,z=a.length/SR)=>{let q=0,n=0;for(let i=s*SR|0;i<Math.min(a.length,z*SR|0);i++){q+=a[i]*a[i];n++}return Math.sqrt(q/n)},hum=(a,f,s=.2,z=1)=>{let c=0,d=0,n=0;for(let i=s*SR|0;i<(z*SR|0);i++){c+=a[i]*Math.cos(6.283185307*f*i/SR);d+=a[i]*Math.sin(6.283185307*f*i/SR);n++}return 2*Math.hypot(c,d)/n};
const DRY={ECHO:-50,VERB:-50},A=220;
{ // the filter: LOW takes the top off, HIGH the bottom; resonance lifts what is at the cutoff; also on an engine that has no filter of its own (4, PHASE)
 for(const s of[11,4]){const[x]=synth(3,s,DRY),[l]=synth(3,s,{...DRY,CUT:-35}),[h]=synth(3,s,{...DRY,TYPE:2,CUT:s===4?18:-30});assert(hum(l,A*6)/hum(l,A)<hum(x,A*6)/hum(x,A)*.3,'low-pass '+s);assert(hum(l,A)>hum(x,A)*.4,'  it leaves the note');assert(hum(h,A)<hum(x,A)*.35,'high-pass '+s);assert(hum(h,A*7)>hum(x,A*7)*.3)}
 const top=q=>{const[a]=synth(1,1,{...DRY,CUT:10,RES:q},1,[[33,16]]);let m=0;for(let k=4;k<40;k++)m=Math.max(m,hum(a,55*k)/hum(a,55));return m};assert(top(90)>top(0)*2,'resonance rings')}
{ // the envelope
 const[a]=synth(3,0,{...DRY,ATK:40}),[n]=synth(3,0,DRY);assert(rms(a,.1,.3)<rms(n,.1,.3)*.4,'a slow start');const[r]=synth(3,0,{...DRY,REL:40},3,[[57,4]]),[q]=synth(3,0,DRY,3,[[57,4]]);assert(rms(r,1.2,1.8)>rms(q,1.2,1.8)*5,'a long end');const[d]=synth(3,0,{...DRY,SUS:-50,DEC:-30});assert(rms(d,1,1.4)<rms(n,1,1.4)*.1,'a short one')}
{ // an LFO: level at 5 a second; the pitch by a semitone and more; the pan from side to side
 const env=a=>{const o=[];for(let i=0;i+441<a.length;i+=441)o.push(rms(a,i/SR,(i+441)/SR));return o};const[t]=synth(3,0,{...DRY,TO:5,RATE:17,DEP:75}),e=env(t).slice(40,140),lo=Math.min(...e),hi=Math.max(...e);assert(lo<hi*.2,'tremolo');let ups=0;const mid=(lo+hi)/2;for(let i=1;i<e.length;i++)if(e[i-1]<mid&&e[i]>=mid)ups++;assert(ups>=4&&ups<=6,'five a second: '+ups);
 const[l,r]=synth(3,0,{...DRY,TO:6,RATE:13,DEP:75}),bal=(s,z)=>rms(l,s,z)/rms(r,s,z),w=[];for(let i=2;i<14;i++)w.push(bal(i/10,i/10+.1));assert(Math.max(...w)>3*Math.min(...w),'it goes from side to side');
 const p=synth(3,0,{...DRY,TO:3,RATE:14,DEP:75})[0];assert(hum(p,A,.3,1.3)<hum(synth(3,0,DRY)[0],A,.3,1.3)*.6,'the pitch moves');}
{ // drive adds overtones, and is not simply louder
 const[x]=synth(3,0,{...DRY,CUT:-20}),[d]=synth(3,0,{...DRY,CUT:-20,DRIVE:80}),th=a=>hum(a,A*3)/hum(a,A);assert(th(d)>th(x)*2,'drive');assert(rms(d,.2,1)<rms(x,.2,1)*3)
 const[m]=synth(3,1,{SAT:80});assert(rms(m,.2,1)<.5)}
{ // the echo: longer with more feedback, later with a longer TIME; at its most it builds but never past full; the reverb: longer, shorter
 const T=[[69,1]],tail=(k,s,z)=>rms(synth(3,1,{VERB:-50,ECHO:30,...k},z,T)[0],s,z);assert(tail({FEED:30},4,6)>tail({},4,6)*3,'feedback');assert(tail({FEED:-42,FROM:-12},3,5)<tail({FROM:-12},3,5)*.5);const o=synth(3,1,{ECHO:50,VERB:50,FEED:63,TONE:50,DECAY:50,FROM:88},25,TUNES.riff);for(const x of o[0])assert(Number.isFinite(x)&&Math.abs(x)<=1);
 const v=(k,s,z)=>rms(synth(3,1,{VERB:50,ECHO:-50,REL:-50,DEC:-30,...k},z,T)[0],s,z);assert(v({DECAY:50},2,4)>v({},2,4)*3,'a long reverb');assert(v({DECAY:-50},.8,1.5)<v({},.8,1.5)*.5,'a short one')}
{ // whatever they are set to; undo; saving, and what an older song has
 let r=11;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);const b=boot(),{e}=b;new Uint8Array(e.memory.buffer,e.save_buf(),3840).fill(255);e.save_open(1);b.play(P.L,TUNES.riff);e.shape(4);e.go(1,1,0);
 for(let i=0;i<3000;i++){e.set(V.PART,0,rnd(5));const k=rnd(N),lo=e.knob_is(k,0),hi=e.knob_is(k,1);e.set(V.KNOB,k,rnd(5)?lo+rnd(hi-lo+1):[lo,hi,0,-128,127][rnd(5)]);if(!rnd(12))e.set(V.SOUND,0,rnd(13));if(!rnd(9)){const n=40+rnd(50);e.down(n,1+rnd(127));e.up(n)}if(!rnd(200))e.go(1,1,rnd(8));for(const f of b.run(.03))for(const x of f)assert(Number.isFinite(x)&&Math.abs(x)<=1,'whole: '+x)}
 for(let p=0;p<5;p++){e.set(V.PART,0,p);for(let k=0;k<N;k++)e.set(V.KNOB,k,e.knob_is(k,k&1)||1)}const all=()=>[0,1,2,3,4].map(p=>{e.set(V.PART,0,p);return Array.from({length:N},(_,k)=>e.get(V.KNOB,k))}),was=JSON.stringify(all());assert.equal(e.loaded(),1);assert(e.song_save(3),'every knob turned: it still fits');e.fresh();assert(all().flat().every(x=>x===0),'a new song: as the sounds come');assert.equal(e.song_load(3),1);assert.equal(JSON.stringify(all()),was,'saved, and back')}
{ // a string lets ring too: a short note, half a second and more after it is let go
 for(const p of[1,2,3,4]){const ring=k=>rms(synth(p,12,{...DRY,...k},1.2,[[p===1?40:60,1]])[0],.35,.6);const a=ring({}),z=ring({REL:50});assert(z>a*3&&z>.003,`release on a string, part ${p}: ${a} ${z}`)}}
console.log('knobs: ok');

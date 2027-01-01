// the drum kits: each sounds, ends, stays under full, and its snare is not another's
import assert from'node:assert';import{boot,V,SR}from'./lib.mjs';
const KEY={kick:0,snare:2,clap:9,rim:11,hat:4,open:5,tom:7,crash:10},hit=(k,key,vel=110,f=()=>{})=>{const{e,run}=boot();e.set(V.PART,0,0);e.set(V.SOUND,0,k);e.set(V.ROOM,0,-50);f(e);run(.05);e.down(48+key,vel);const o=[];for(const x of run(3))o.push(...x.subarray(0,512));return o};
// how loud it is in twelve bands, as it goes: four times, each half as long again
const like=o=>{const r=[];for(const[a,z]of[[0,600],[600,1800],[1800,4200],[4200,9000]])for(let b=0;b<12;b++){const f=90*2**(b*.62);let s=0;for(const q of[.8,1,1.25]){let x=0,y=0;for(let i=a;i<z;i++){const t=2*Math.PI*f*q*i/SR;x+=o[2205+i]*Math.cos(t);y+=o[2205+i]*Math.sin(t)}s+=x*x+y*y}r.push(Math.log10(s/(z-a)+1e-5))}return r};
const dist=(a,b)=>Math.sqrt(a.reduce((s,x,i)=>s+(x-b[i])**2,0)/a.length),sn=[];
for(let k=0;k<12;k++)for(const[n,key]of Object.entries(KEY)){const o=hit(k,key);let pk=0,late=0;o.forEach((x,i)=>{assert(Number.isFinite(x));pk=Math.max(pk,Math.abs(x));if(i>SR*2.9)late=Math.max(late,Math.abs(x))});assert(pk>.07&&pk<.95,`kit ${k} ${n}: ${pk}`);assert(late<.02||n==='crash',`kit ${k} ${n} goes on: ${late}`);if(n==='snare')sn.push(like(o))}
let near=9,who='';for(let a=0;a<12;a++)for(let b=0;b<a;b++){const d=dist(sn[a],sn[b]);if(d<near){near=d;who=a+' and '+b}}assert(near>.35,`snares ${who} are alike: ${near}`);
// TONE tunes the circuits and SHAPE makes them longer; soft is softer
const len=o=>{let t=0,s=0;for(const x of o)t+=x*x;for(let i=0;i<o.length;i++){s+=o[i]*o[i];if(s>t*.99)return i/SR}},sum=o=>o.reduce((s,x)=>s+x*x,0),cross=o=>{let n=0;for(let i=2205+2000;i<2205+8000;i++)n+=o[i-1]<0&&o[i]>=0;return n};
for(const k of[8,9]){assert(len(hit(k,0,110,e=>e.set(V.SHAPE,0,40)))>1.3*len(hit(k,0)),'longer');assert(cross(hit(k,0,110,e=>e.set(V.TONE,0,50)))>cross(hit(k,0)),'higher');assert(sum(hit(k,2,30))<.7*sum(hit(k,2)),'softer');
 // the closed hat shuts the open one, and all of it at once is under full
 const two=(()=>{const{e,run}=boot();e.set(V.PART,0,0);e.set(V.SOUND,0,k);e.down(53,110);run(.03);e.down(52,60);run(.08);let s=0;for(const x of run(.3))for(const y of x)s+=y*y;return s})(),one=(()=>{const{e,run}=boot();e.set(V.PART,0,0);e.set(V.SOUND,0,k);e.down(53,110);run(.11);let s=0;for(const x of run(.3))for(const y of x)s+=y*y;return s})();assert(two<one*.5,`the hats of ${k}`);
 const{e,run}=boot();e.set(V.PART,0,0);e.set(V.SOUND,0,k);e.set(V.LEVEL,0,100);for(let i=0;i<40;i++){for(const q of[0,2,4,5,7,9,10,11])e.down(48+q,127);for(const f of run(.05))for(const x of f)assert(Math.abs(x)<=1)}}
console.log('twelve kits: ok; the two snares nearest each other are',who,near.toFixed(2));

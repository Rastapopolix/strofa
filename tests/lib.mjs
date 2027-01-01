import fs from 'fs';
export const V=Object.fromEntries('KEY SCALE CUR PART BPM SWING SOUND LEVEL ON MINE STRAY BANK X Y DENS BARS KIND USED NCHAIN CHAIN HOW CHORD DIM HAS OWNKEY ITEM AT RUN SONG SEC LOOP TONE SHAPE ROOM ANS ABY AVARY ATIMES AWAIT ASTATE PLAYS CHAN TO CLOCK KEYS KCH USB SYNC CWCLK CWIN ZERO GLIDE TUNE KNOB LIVE PERC CSEED WAY BUSY REACH ENDS LOCK HELD PF HEAR HK QNT GRID RHYME MVCC MVCW CLICK GEAR LB NOTE OCT TIED PROG RIFF DRUM'.split(' ').map((k,i)=>[k,i]));
export const P={D:0,B:1,H:2,L:3,C:4},SR=44100;
const mod=new WebAssembly.Module(fs.readFileSync(new URL('../build/strofa.wasm',import.meta.url)));
// live: FEEL TOUCH LIFE DRIFT. At nought, as nearly every test wants them, Strofa plays what is written
export function boot(live=[0,0,0,0]){const e=new WebAssembly.Instance(mod).exports;e.init(SR);e.fresh();e.boot_at(9999);live.forEach((x,i)=>e.set(V.LIVE,i,x));
 const str=p=>{const m=new Uint8Array(e.memory.buffer);let s='';while(m[p])s+=String.fromCharCode(m[p++]);return s};
 const ev=(s,p)=>{const m=new Uint8Array(e.memory.buffer),a=e.notes(s,p),r=[];for(let i=0;i<e.count(s,p);i++)r.push({at:m[a+4*i]&127,len:m[a+4*i+1]&127,n:m[a+4*i+2]&127,off:((m[a+4*i]>>7<<3|m[a+4*i+1]>>7<<2|m[a+4*i+2]>>7<<1|m[a+4*i+3]&1)+8&15)-8,mine:m[a+4*i+3]>>7,vel:m[a+4*i+3]&127});return r};
 const run=secs=>{const o=[];for(let n=Math.round(secs*SR);n>0;n-=512){const p=e.mix(512);o.push(new Float32Array(e.memory.buffer,p,1024).slice())}return o};
 const spb=()=>60/e.get(V.BPM,0)/4;
 // play a tune while stopped: [midi, sixteenths]...
 const play=(part,tune)=>{e.set(V.PART,0,part);for(const[n,l]of tune){const ns=[].concat(n||[]);ns.forEach(x=>e.down(x,96));run(spb()*l*.9);ns.forEach(x=>e.up(x));run(spb()*l*.1)}return e.add()};
 const chords=s=>{const c=e.get(V.CUR,0);e.set(V.CUR,0,s);const r=[];for(let b=0;b<e.get(V.BARS,s);b++)r.push(str(e.chord_name(e.get(V.CHORD,b))));e.set(V.CUR,0,c);return r.join(' ')};
 return{e,str,ev,run,play,chords,spb}}
const N='C C#D D#E F F#G G#A A#B ';export const nm=n=>N.substr(n%12*2,2).trim()+(Math.floor(n/12)-1);
export const TUNES={
 twinkle:[[60,4],[60,4],[67,4],[67,4],[69,4],[69,4],[67,8]], joy:[[64,4],[64,4],[65,4],[67,4],[67,4],[65,4],[64,4],[62,4]],
 saints:[[0,4],[60,4],[64,4],[65,4],[67,16]], minor:[[69,3],[72,3],[76,2],[74,4],[72,4],[71,4],[69,8],[0,4]], riff:[[62,2],[65,2],[67,4],[65,2],[62,2],[60,4],[62,6],[69,2],[67,4],[65,4]],
 sakura:[[69,4],[69,4],[71,8],[69,4],[69,4],[71,8]]};

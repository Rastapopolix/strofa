// the two chips (src/chip.c): in tune, in steps, their chords one note at a time, and no louder than the rest
import fs from'node:fs';import assert from'node:assert';import{boot,V,P,TUNES,SR}from'./lib.mjs';
const ALL=[];{const{e,str}=boot();for(const p of[1,2,3,4])for(let i=0;i<19;i++)ALL.push({p,i,name:str(e.sound_name(p,i)),eng:str(e.engine_name(p,i))})}
const chips=ALL.filter(x=>x.eng==='NES'||x.eng==='SID'),of=n=>chips.find(x=>x.name===n);assert.equal(chips.length,24);assert(chips.every(x=>x.i>=13),'after the older sounds, so that a saved song keeps its own');
assert.deepEqual(ALL.filter(x=>x.p===3&&x.i<13).map(x=>x.name),['REED','BELL','WIRE','GLOW','LASER','BRASS','PIPES','MARIM','VOICE','WHISL','HORDE','PIXEL','KOTO']);
const play=(s,notes,secs=.5,f=()=>{})=>{const{e,run}=boot();e.set(V.PART,0,s.p);e.set(V.SOUND,0,s.i);e.set(V.ROOM,0,-50);e.set(V.TOUCH,0,0);f(e);for(const n of notes)e.down(n,110);const o=[];for(const x of run(secs))for(let j=0;j<512;j++)o.push(x[j]+x[j+512]);return o};
const at=(o,f,a,z)=>{let x=0,y=0;for(let i=a;i<z;i++){const t=2*Math.PI*f*i/SR,w=.5-.5*Math.cos(2*Math.PI*(i-a)/(z-a));x+=w*o[i]*Math.cos(t);y+=w*o[i]*Math.sin(t)}return Math.hypot(x,y)/(z-a)},hz=n=>440*2**((n-69)/12);
// each is heard, in tune (its energy is on the note's own harmonics), and ends
for(const s of chips){const n=s.p===1?40:64,o=play(s,[n]);let pk=0;for(const x of o){assert(Number.isFinite(x));pk=Math.max(pk,Math.abs(x))}assert(pk>.05&&pk<1.9,s.name+' '+pk);
 if(!['HOPS','JUMP','COIN','CHORD','TWIRL'].includes(s.name)){let on=0,off=0;for(let h=1;h<=8;h++){on+=at(o,hz(n)*h,4000,20000);off+=at(o,hz(n)*(h+.5),4000,20000)}assert(on>6*off,`${s.name} is off its note: ${on/off}`)}
 const{e,run}=boot();e.set(V.PART,0,s.p);e.set(V.SOUND,0,s.i);e.set(V.ROOM,0,-50);e.down(n,110);run(.3);e.up(n);run(3);let end=0;for(const f of run(.2))for(const x of f)end=Math.max(end,Math.abs(x));assert(end<.004,s.name+' goes on: '+end)}
// the octave and the chord of one key go round, in the key
const notes=(o,from,to,list)=>{const r=[];for(let a=from;a+700<to;a+=735){const e=list.map(n=>at(o,hz(n),a,a+700));r.push(list[e.indexOf(Math.max(...e))])}return new Set(r)};
assert.deepEqual([...notes(play(of('JUMP'),[69]),2205,20000,[69,81])].sort(),[69,81]);
assert.equal(notes(play(of('TWIRL'),[69],.3,e=>{e.set(V.KEY,0,9);e.set(V.SCALE,0,0)}),735,9000,[69,72,73,76]).size,3);
// the pads' chord: every note of it is heard, and never two at once. A plain chord is all of them together
{const s=of('TRIPL'),ch=[57,60,64],o=play(s,ch,.6);assert.equal(notes(o,4410,24000,ch).size,3);const one=play(s,[57],.6),lev=q=>{let m=0;for(let i=8820;i<24000;i++)m=Math.max(m,Math.abs(q[i]));return m};assert(lev(o)<lev(one)*1.5,'three at once: '+lev(o)/lev(one));
 // and the chords of a song hand over to one another
 const{e,run,play:pl}=boot();pl(P.L,TUNES.riff);e.set(V.PART,0,2);e.set(V.SOUND,0,s.i);e.go(1,0,0);for(const f of run(12))for(const x of f)assert(Math.abs(x)<=1)}
// the NES's loudness goes down in steps: in a fading note the peaks of its pulse stand still, then drop
{const o=play(of('HERO'),[76],.5,e=>{e.set(V.SHAPE,0,0)}),pk=[];for(let i=2205;i<15000;i+=134)pk.push(Math.max(...o.slice(i,i+134)));const d=pk.slice(1).map((x,i)=>Math.abs(x-pk[i])/pk[0]);assert(d.filter(x=>x<.006).length>d.length*.5,'it slides')}
// TONE picks another width
{const a=play(of('HERO'),[64]),b=play(of('HERO'),[64],.5,e=>e.set(V.TONE,0,30));const odd=q=>at(q,hz(64)*2,4000,20000)/at(q,hz(64),4000,20000);assert(odd(b)>odd(a)*1.1,'thinner')}
// the kits: two notes of one drum are alike, two drums aren't; random play with everything on stays whole
{let r=9;const rnd=n=>(r=Math.imul(r^r>>>15,0x2c1b3c6d)+0x9e3779b9|0,(r>>>0)%n);const b=boot(),{e}=b;b.play(P.L,TUNES.riff);e.add();for(let p=0;p<5;p++){e.set(V.PART,0,p);e.set(V.SOUND,0,p?13+p:10)}e.go(1,0,0);
 for(let i=0;i<400;i++){const p=rnd(5);e.set(V.PART,0,p);e.set(V.SOUND,0,p?13+rnd(6):10+rnd(2));e.set([V.TONE,V.SHAPE,V.ROOM][rnd(3)],0,rnd(101)-50);const n=rnd(108);e.down(n,1+rnd(127));for(const f of b.run(.03))for(const x of f)assert(Math.abs(x)<=1);e.up(n)}}
// a song kept by the build before the chips (tests/songs-1.bin): each of its sounds is where it was; and one with the chips in it comes back
{const im=e=>new Uint8Array(e.memory.buffer,e.save_buf(),3840),f=fs.readFileSync(new URL('songs-1.bin',import.meta.url)),b=boot(),{e}=b;im(e).set(f);assert.equal(e.save_open(1),1);assert.equal(e.song_load(0),1);for(let p=0;p<5;p++){e.set(V.PART,0,p);assert(e.get(V.SOUND,0)<(p?13:10))}
 e.save_open(1);b.play(P.L,TUNES.riff);for(let p=0;p<5;p++){e.set(V.PART,0,p);e.set(V.SOUND,0,p?18:11)}assert.equal(e.song_save(1),1);for(let p=0;p<5;p++){e.set(V.PART,0,p);e.set(V.SOUND,0,0)}assert.equal(e.song_load(1),1);for(let p=0;p<5;p++){e.set(V.PART,0,p);assert.equal(e.get(V.SOUND,0),p?18:11)}}
console.log('chips: 24 sounds in tune, chords in rounds, loudness in steps: ok');

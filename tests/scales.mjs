// every scale: what is made up stays in it, chords and all; what was played stays as it was. Every tuning: each key on a note of it, and as near as there is
import assert from'node:assert';import{boot,V,P,TUNES}from'./lib.mjs';
const b0=boot(),S=b0.e.scales(0),T=b0.e.scales(1);assert.equal(S,40);assert.equal(T,38);
const steps=(e,i)=>Array.from({length:e.scale_key(i,-1)},(_,k)=>e.scale_key(i,k));
for(let i=0;i<S;i++)for(const[k,t]of Object.values(TUNES).entries()){const b=boot(),{e}=b,key=(i*5+k)%12;b.play([P.L,P.B][k&1],t);e.set(V.SCALE,0,i);e.set(V.KEY,1,key);if(k===3)e.set(V.LOOP,0,4);while(e.grow());e.next(1+k%3);e.set(V.CUR,0,0);e.set(V.PART,0,1+k%4);e.other();if(k&2)e.rechord();
 const ks=steps(e,i);for(let s=0;s<2;s++)for(let p=1;p<5;p++){e.set(V.CUR,0,s);for(const x of b.ev(s,p)){assert(x.n>=24&&x.n<=115,`${i} part ${p} note ${x.n}`);if(p===((k&1)?1:3))continue;assert(ks.includes((x.n-key+120)%12),`${b.str(e.scale_title(i))}: part ${p}, ${x.n} is outside it`)}}
 e.set(V.CUR,0,0);for(let q=0;q<e.get(V.BARS,0);q++){const c=e.get(V.CHORD,q),n=b.str(e.chord_name(c));assert(c>=0&&c<ks.length&&n.length&&n.length<5,n)}
 for(const f of(e.go(1,0,0),b.run(.3)))for(const x of f)assert(Number.isFinite(x)&&Math.abs(x)<=1)}
{const b=boot(),{e}=b;const at=n=>e.pitch_at(n)/1000;for(let i=0;i<S;i++){e.set(V.KEY,0,(i*7)%12);e.set(V.SCALE,0,i);for(let n=20;n<108;n++){assert(Math.abs(at(n)-n)<=.5,'a key is tuned, not moved');assert(n<21||at(n)>at(n-1))}}
 e.set(V.KEY,0,0);e.set(V.SCALE,0,0);assert(Array.from({length:128},(_,n)=>at(n)).every((x,n)=>x===n),'major, as it is: a piano');const is=(s,n,x)=>{const i=Array.from({length:S},(_,i)=>b.str(e.scale_title(i))).indexOf(s);e.set(V.SCALE,0,i);assert(Math.abs(at(n)-x)<.006,`${s} ${n}: ${at(n)}`)};is('Rast',64,63.5);is('Rast',61,61);is('Bayati',50,49.5);is('Just major',64,63.86);is('Slendro',67,67.17);
 const N=Array.from({length:T},(_,i)=>b.str(e.tune_title(i))),tune=(s,n,x)=>{assert(N.includes(s),s);e.set(V.TUNE,0,N.indexOf(s));assert(Math.abs(at(n)-x)<.002,`${s} ${n}: ${at(n)}`)};e.set(V.SCALE,0,0);tune('Pythagorean',64,64.078);tune('1/4-comma meantone',64,63.863);tune('19 equal steps',64,60+12*6/19);tune('19 equal steps',52,48+12*6/19);tune('53 equal steps',67,60+12*31/53);tune('Bohlen-Pierce',79,60+1.90196*10);tune('Bohlen-Pierce',60,60);
 e.set(V.SCALE,0,21);tune('24 equal steps',64,63.5);e.set(V.SCALE,0,0);tune('24 equal steps',64,64);e.set(V.KEY,0,9);tune('Pythagorean',61,69-12+4.078);
 for(let t=1;t<T;t++){const m=/^(\d+) equal/.exec(N[t]);e.set(V.TUNE,0,t);for(let n=1;n<128;n++){assert(at(n)>=at(n-1));if(m){const q=(at(n)-69)*m[1]/12;assert(Math.abs(q-Math.round(q))<.01,N[t]);assert(Math.abs(at(n)-n)<=6/m[1]+.002)}}}
 // it is what is heard: A4 in 19 equal steps from C. And a song keeps both
 e.set(V.KEY,0,0);e.set(V.TUNE,0,N.indexOf('19 equal steps'));e.set(V.SCALE,0,9);b.play(P.L,TUNES.riff);const n0=b.ev(0,2);new Uint8Array(e.memory.buffer,e.save_buf(),3840).fill(255);e.save_open(1);assert(e.song_save(2));e.fresh();assert.equal(e.get(V.TUNE,0),0);assert.equal(at(69),69,'a new song: the usual tuning');assert.equal(e.song_load(2),1);assert.equal(e.get(V.TUNE,0),N.indexOf('19 equal steps'));assert.equal(e.get(V.SCALE,0),9);assert(Math.abs(at(69)-(60+12*14/19))<.002);assert.deepEqual(b.ev(0,2),n0);
 e.undo();}
console.log(`${S} scales, ${T-1} tunings: ok`);

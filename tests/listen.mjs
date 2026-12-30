// LISTEN: the song goes with what is played over it (src/listen.c)
import fs from'node:fs';import assert from'node:assert';import{boot,V,TUNES}from'./lib.mjs';
const B=Object.fromEntries('FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OD OU'.split(' ').map((k,i)=>[k,i])),im=e=>new Uint8Array(e.memory.buffer,e.save_buf(),3840);fs.mkdirSync('build/p',{recursive:true});
const DM=[[62,4],[65,4],[69,8]];
const song=(when,live,part=3)=>{const b=boot(live),{e}=b;b.play(3,TUNES.minor);while(e.grow());e.next(1);e.set(V.CUR,0,0);const pr=k=>{e.btn(B[k],1);e.btn(B[k],0)};while(e.page_now()!==29)pr('ARP');
 const at=()=>e.get(V.AT,0),step=(n=1)=>{for(let i=0;i<n;i++){b.run(b.spb());e.panel(.03)}},to=a=>{let n=0;do step(1);while(at()!==a&&n++<400);assert(n<400,'gets to '+a)},phrase=t=>{for(const[n,l]of t){if(n)e.down(n,96);step(l);if(n)e.up(n)}},sh=x=>fs.writeFileSync(`build/p/${x}.bin`,Buffer.from(new Uint8Array(e.memory.buffer,e.panel(.03),14400))),ch=()=>b.chords(0).split(' '),bytes=()=>new Uint8Array(e.memory.buffer,e.song(),e.song_size()).slice(),cn=()=>[...Array(8)].map((_,k)=>JSON.stringify(b.ev(0,4).filter(x=>x.at>>4===k)));
 e.set(V.HEAR,0,when);e.set(V.PART,0,part);return{b,e,pr,at,step,to,phrase,sh,ch,bytes,cn}};
// OFF, as a new song has it: playing changes nothing
{const x=song(0),{e}=x;assert.equal(e.get(V.HEAR,0),0);const c=x.ch(),s=x.bytes(),n=x.cn();x.pr('PLAY');x.to(15);x.phrase(DM);x.phrase(DM);x.step(200);assert.deepEqual(x.ch(),c);assert.deepEqual(x.cn(),n);assert.deepEqual(x.bytes(),s);assert.equal(e.get(V.HK,-1),0)}
// ROUND: nothing until it comes round; then the chords suit, COUNTER has the phrase, where it was played; it lasts HOLD rounds, and passes; the song itself is never changed
{const x=song(1),{e}=x;const c=x.ch(),n=x.cn();x.sh('hear0');x.pr('PLAY');x.sh('hear1');const s=x.bytes();x.to(15);x.phrase(DM);x.phrase(DM);x.sh('hear2');assert.deepEqual(x.ch(),c,'not yet');x.to(2);
 const d=x.ch(),m=x.cn();x.sh('hear3');assert.equal(e.get(V.HK,-1),1);assert(d[1]==='Dm'||d[2]==='Dm',`suits: ${c} -> ${d}`);for(const k of[1,2])assert.notEqual(m[k],n[k],'taken up in bar '+k);assert.deepEqual(JSON.parse(m[1]).map(q=>q.at&15),[0,4,8],'as it was played');
 x.to(127);x.to(2);assert.equal(e.get(V.HK,-1),1,'two rounds');x.to(127);x.to(2);assert.equal(e.get(V.HK,-1),0,'and it passes');assert.deepEqual(x.ch(),c);assert.deepEqual(x.cn(),n);assert.deepEqual(x.bytes(),s,'the song is as it was')}
// each time round a little further; STAY stays; turning it OFF puts it back
{const x=song(1),{e}=x;const c=x.ch(),n=x.cn();e.set(V.HEAR,3,4);x.pr('PLAY');x.to(15);x.phrase(DM);x.phrase(DM);const seen=new Set;for(let r=0;r<6;r++){x.to(2);seen.add(x.cn()[1]);assert.equal(e.get(V.HK,-1),1)}assert(seen.size>1,'it goes on from you');e.set(V.HEAR,0,0);assert.deepEqual(x.ch(),c);assert.deepEqual(x.cn(),n)}
// BAR: the very next bar
{const x=song(2),{e}=x;const c=x.ch();x.pr('PLAY');x.to(15);x.phrase(DM);x.step(2);assert.equal(x.at()>>4,2);assert.equal(x.ch()[2],'Dm',`${c} -> ${x.ch()}`);assert.equal(x.ch()[1],c[1],'what was, was');assert.equal(e.get(V.HK,2),3);x.sh('hear4')}
// PULL at 0 moves no chord; BY none takes nothing up; the drums give their beat to nobody unless BY is a part
for(const w of[1,2]){let x=song(w);let c=x.ch();x.e.set(V.HEAR,1,0);x.pr('PLAY');x.to(15);x.phrase(DM);x.phrase(DM);x.to(2);if(w===1)assert.deepEqual(x.ch(),c,'no pull');
 x=song(w);const n=x.cn();x.e.set(V.HEAR,2,0);x.e.set(V.HEAR,1,0);x.pr('PLAY');x.to(15);x.phrase(DM);x.to(2);assert.equal(x.e.get(V.HK,17),-1);if(w===1)assert.deepEqual(x.cn(),n);
 x=song(w,undefined,0);c=x.ch();x.pr('PLAY');x.to(15);x.phrase([[36,3],[38,3],[36,2],[38,4]]);x.to(2);assert.deepEqual(x.ch(),c,'a beat moves no chord');assert.equal(x.e.get(V.HK,17),0)}
// a locked bar and a locked chord stay; so does a part that is yours
for(const w of[1,2]){const x=song(w),{e}=x;e.set(V.HEAR,1,100);e.set(V.HEAR,3,4);e.set(V.PART,0,4);for(const b of[1,2])e.set(V.LOCK,b,1);e.set(V.PART,0,1);e.set(V.LOCK,2,1);e.set(V.PART,0,3);const n=x.cn(),bass=()=>JSON.stringify(x.b.ev(0,1).filter(q=>q.at>>4===2)),bb=bass();x.pr('PLAY');x.to(15);x.phrase(DM);x.phrase(DM);x.phrase(DM);x.to(2);assert.equal(e.get(V.HK,-1),1);const m=x.cn();for(const k of[1,2])assert.equal(m[k],n[k],`locked bar ${k} stays`);assert.notEqual(m[3],n[3],'the one beside them goes');assert.equal(bass(),bb,'the locked bass bar');x.pr('REC');const o=x.cn();for(const k of[1,2])assert.equal(o[k],n[k],'and when it is kept')}
{const x=song(1),{e}=x;e.set(V.PART,0,3);x.pr('PLAY');const l=JSON.stringify(x.b.ev(0,3));x.to(15);x.phrase(DM);x.to(2);e.set(V.HEAR,2,3);assert.equal(e.get(V.HK,17),-1,'the lead is yours');assert.equal(JSON.stringify(x.b.ev(0,3)),l)}
// a chord you chose stays: the first round kept, then something else played over it
{const x=song(1),{e}=x;e.set(V.HEAR,1,100);e.set(V.HEAR,3,4);x.pr('PLAY');x.to(15);x.phrase(DM);x.to(6);x.pr('REC');const c=x.ch();x.to(15);x.phrase([[59,4],[62,4],[67,8]]);x.to(2);assert.deepEqual(x.ch(),c,'chosen chords stay')}
// REC keeps it: chords, and the part; one step of undo; and a saved song has both that and LISTEN's four
for(const w of[1,2]){const x=song(w),{e}=x;x.e.set(V.HEAR,3,4);const s=x.bytes();x.pr('PLAY');x.to(15);x.phrase(DM);x.phrase(DM);x.to(6);const c=x.ch(),m=x.cn();assert.equal(e.get(V.HK,-1),1);x.pr('REC');x.sh('hear5');assert.equal(e.get(V.HK,-1),0,'kept');assert.deepEqual(x.ch(),c,'the chords, kept');for(const k of w===1?[1,2]:[2,3])assert.deepEqual(JSON.parse(x.cn()[k]).map(q=>[q.at,q.n]),JSON.parse(m[k]).map(q=>[q.at,q.n]),'the part, kept in bar '+k);
 x.to(3);x.to(3);assert.deepEqual(x.ch(),c,'and it stays');x.pr('PLAY');im(e).fill(255);e.save_open(1);assert.equal(e.song_save(0),1);const d=boot();im(d.e).set(im(e));assert.equal(d.e.save_open(1),1);assert.equal(d.e.get(V.HEAR,0),w);assert.equal(d.e.get(V.HEAR,3),4);assert.equal(d.chords(0),x.b.chords(0));assert.deepEqual(d.ev(0,4),x.b.ev(0,4));
 e.undo();assert.deepEqual(x.bytes().length,s.length);assert.notDeepEqual(x.ch(),c,'undone')}
// the whole song: what is heard in A comes back with A, and B leaves it be
{const x=song(1),{e}=x;e.set(V.HEAR,3,4);assert(e.get(V.NCHAIN,0)>0);e.btn(B.SAVE,1);x.pr('PLAY');e.btn(B.SAVE,0);x.step(20);x.phrase(DM);x.step(500);assert(e.get(V.HK,-1)===1||e.get(V.RUN,0)===0)}
// anything, at any time: never past full, never a bad song
for(const live of[undefined,[70,40,30,20]])for(const w of[1,2]){const x=song(w,live),{e,b}=x;let r=7+w;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);e.set(V.HEAR,1,100);x.pr('PLAY');const held=new Set;for(let i=0;i<1500;i++){const n=48+rnd(36);if(held.size<6&&!rnd(2)){held.add(n);e.down(n,40+rnd(80))}for(const h of held)if(!rnd(3)){held.delete(h);e.up(h)}if(!rnd(60))e.set(V.PART,0,rnd(5));if(!rnd(50))e.set(V.HEAR,rnd(4),rnd(101));if(!rnd(70))x.pr('REC');if(!rnd(90))e.undo();if(!rnd(120))e.set(V.CUR,0,rnd(2));if(!e.get(V.HEAR,0))e.set(V.HEAR,0,w);
 for(const f of b.run(.05))for(const q of f)assert(Number.isFinite(q)&&Math.abs(q)<=1);e.panel(.03);assert.equal(e.lint(),0)}for(let p=0;p<5;p++)for(const q of b.ev(e.get(V.CUR,0),p))assert(q.n<128&&q.at<128&&q.len>0)}
console.log('listen OK');

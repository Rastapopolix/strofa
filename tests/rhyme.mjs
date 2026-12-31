// RHYME (src/rhyme.c): the lead's four phrases as the lines of a verse. What rhymes ends with the same rhythm and shape on its own bar's chord; what you played and what is locked never change
import fs from'node:fs';import assert from'node:assert';import{boot,V,P,TUNES}from'./lib.mjs';
const J=JSON.stringify,all=b=>[0,1,2,3].map(s=>[0,1,2,3,4].map(p=>b.ev(s,p))),im=e=>new Uint8Array(e.memory.buffer,e.save_buf(),3840),RH=(b,x)=>b.e.set(V.RHYME,0,x),MIN=[0,2,3,5,7,8,10],MAJ=[0,2,4,5,7,9,11],SCH=['',[0,1,0,1],[0,0,1,1],[0,1,1,0]];
// a note as steps of the scale; a line's notes; its ending: the last bar with a note in it, from its last few
const deg=(b,n)=>{const S=b.e.get(V.SCALE,0)?MIN:MAJ,k=n-b.e.get(V.KEY,0)+120,o=Math.floor(k/12);let i=6;while(S[i]>k%12)i--;return o*7+i};
const line=(b,s,u,lb)=>b.ev(s,3).filter(x=>x.at>=u*lb*16&&x.at<(u+1)*lb*16).map(x=>({...x,at:x.at-u*lb*16}));
const ends=(b,s,u,lb)=>{const l=line(b,s,u,lb),z=l.at(-1);if(!z)return[];const r=[];for(let i=l.length-1;i>=0&&r.length<4&&r.length<Math.max(1,(l.length+1)>>1)&&l[i].at>>4===z.at>>4&&z.at-l[i].at<=8;i--)r.unshift(l[i]);return r};
const alike=(b,t,l)=>{const m=l.filter(x=>x.at>=t[0].at);return m.length===t.length&&m.every((x,i)=>x.at===t[i].at&&deg(b,x.n)-deg(b,t[i].n)===deg(b,m[0].n)-deg(b,t[0].n))};
const rhyme=(b,s,i,j,lb)=>alike(b,ends(b,s,i,lb),line(b,s,j,lb))||alike(b,ends(b,s,j,lb),line(b,s,i,lb));
const four=(tune,stray=50,part=3)=>{const b=boot();b.play(part,tune);while(b.e.grow());b.e.set(V.PART,0,3);b.e.set(V.STRAY,0,stray);return b};
let verses=0,differ=0,onchord=0,ended=0;
for(const[tn,t]of Object.entries(TUNES))for(const stray of[10,30,50,70,95])for(let k=0;k<4;k++){const b=four(t,stray),{e}=b,lb=2;for(let i=0;i<k;i++)e.other();if(k===3)e.set(V.LOOP,0,4);if(e.get(V.RHYME,1)!==4)continue;const was=all(b);assert.equal(e.get(V.RHYME,0),0);
 for(const w of[1,2,3]){RH(b,w);const now=all(b),q=`${tn} stray ${stray} way ${k} scheme ${w}`;for(const p of[0,1,2])assert.equal(J(now[0][p]),J(was[0][p]),q+': another part');
  assert.equal(J(now[0][3].filter(x=>x.at<32)),J(was[0][3].filter(x=>x.at<32)),q+': the first line is yours');assert(now[0][3].filter(x=>x.at<32).every(x=>x.mine));
  for(let i=0;i<4;i++)for(let j=i+1;j<4;j++){if(SCH[w][i]===SCH[w][j])assert(rhyme(b,0,i,j,lb),`${q}: ${i} and ${j}: ${J(line(b,0,i,lb).map(x=>[x.at,x.n]))} ${J(line(b,0,j,lb).map(x=>[x.at,x.n]))}`)}
  verses++;const a=SCH[w].indexOf(0),z=SCH[w].indexOf(1);differ+=!rhyme(b,0,a,z,lb);
  for(let u=1;u<4;u++){const z=ends(b,0,u,lb).at(-1);if(!z||z.mine)continue;ended++;const c=e.get(V.CHORD,u*2+(z.at>>4)),d=((deg(b,z.n)-c)%7+7)%7;onchord+=[0,2,4].includes(d)}
  const L=now[0][3];L.forEach((x,i)=>{assert(x.at+x.len<=128&&x.len>0);if(L[i+1]&&L[i+1].at>x.at)assert(x.at+x.len<=L[i+1].at,q+': one line')})}
 RH(b,0);assert.equal(J(all(b)),J(was),'OFF: as it was')}
assert.equal(onchord,ended,'every ending it made is on its chord');assert(differ/verses>.97,`${differ} of ${verses} have two different rhymes`);console.log(verses,'verses rhyme;',differ,'with two different endings;',ended,'made-up endings, all on their chords');
{ // it is not the same notes when the chord moves: somewhere among these the ending is moved
 let moved=0,n=0;for(const t of Object.values(TUNES))for(let k=0;k<4;k++){const b=four(t,60);for(let i=0;i<k;i++)b.e.rechord();for(const[w,i,j]of[[1,1,3],[2,0,1],[3,0,3],[3,1,2]]){RH(b,w);n++;moved+=J(ends(b,0,i,2).map(x=>x.n))!==J(ends(b,0,j,2).map(x=>x.n))}}assert(moved/n>.6,`${moved} of ${n} moved`);console.log(moved,'of',n,'endings are other notes')}
{ // too short: nothing changes, and it says so on the FM-1; grown, it is there
 const b=boot(),{e}=b;b.play(3,TUNES.riff);const was=J(all(b));RH(b,2);assert.equal(J(all(b)),was);assert.equal(e.get(V.RHYME,1),1);e.grow();e.grow();assert.equal(e.get(V.RHYME,1),4);const on=J(all(b));RH(b,0);assert.notEqual(J(all(b)),on)}
{ // STRAY at 0 is your phrase, note for note
 const b=four(TUNES.riff,0),was=J(all(b));for(const w of[1,2,3]){RH(b,w);assert.equal(J(all(b)),was)}}
// locked bars never change, whichever is locked and whenever; and locking changes nothing that is heard
{let n=0;for(const t of Object.values(TUNES))for(const w of[1,2,3])for(let q=0;q<8;q++){const b=four(t,60),{e}=b,bar=k=>J(b.ev(0,3).filter(x=>x.at>>4===k));if(e.get(V.RHYME,1)!==4)continue;RH(b,w);const h=J(all(b));e.set(V.LOCK,q,1);assert.equal(J(all(b)),h,`locking bar ${q+1} is not heard`);const c=bar(q);for(const x of[0,1,2,3]){RH(b,x);assert.equal(bar(q),c)}e.set(V.STRAY,0,90);e.other();assert.equal(bar(q),c);n++;
  const d=four(t,60);const was=J(d.ev(0,3).filter(x=>x.at>>4===q));d.e.set(V.LOCK,q,1);RH(d,w);assert.equal(J(d.ev(0,3).filter(x=>x.at>>4===q)),was,'locked first')}
 console.log(n,'locks: ok')}
{ // two pairs locked in turn, all eight in the end
 for(const w of[1,2,3]){const b=four(TUNES.minor,70),{e}=b;RH(b,w);const h=J(all(b));for(const q of[7,3,5,1,0,6,2,4]){e.set(V.LOCK,q,1);assert.equal(J(all(b)),h,'lock '+q)}}}
{ // a bar played over is yours too
 const b=four(TUNES.riff,60),{e}=b;e.sample(1,0,2,62);e.sample(0,4,4,74);e.sample(0,9,3,62);assert(e.add_bar(3)>0);const bar=()=>J(b.ev(0,3).filter(x=>x.at>>4===3)),was=bar();for(const w of[1,2,3]){RH(b,w);assert.equal(bar(),was)}}
{ // your rhythm (BEAT) stays, with notes that rhyme; a lead nobody played rhymes too; eight short phrases are two verses
 const b=four([[60,3],[60,3],[60,2],[60,4],[60,2],[60,2]],60);b.e.set(V.MINE,3,2);const at=()=>J(b.ev(0,3).filter(x=>x.at<32).map(x=>x.at)),was=at();for(const w of[1,2,3]){RH(b,w);assert.equal(at(),was)}
 const c=four([[33,8],[33,8],[29,8],[31,8]],50,1);assert.equal(c.e.get(V.HAS,3),0);assert.equal(c.e.get(V.RHYME,1),4);RH(c,2);assert(rhyme(c,0,0,1,2)&&rhyme(c,0,2,3,2));
 const d=boot();d.e.set(V.PART,0,3);[[0,3,69],[3,3,72],[6,2,76],[8,4,74]].forEach((x,i)=>d.e.sample(+!i,...x));d.e.add();while(d.e.grow());const u=d.e.get(V.RHYME,1);d.e.set(V.STRAY,0,60);RH(d,1);if(u===8)for(const o of[0,4])assert(rhyme(d,0,o,o+2,1)&&rhyme(d,0,o+1,o+3,1),'verse at '+o)}
{ // each section keeps its own; kept with the song, undone, redone; a new section starts OFF
 const b=four(TUNES.riff,60),{e}=b;RH(b,2);const i=e.next(2);assert.equal(e.get(V.RHYME,0),0);e.mark_();RH(b,3);e.set(V.CUR,0,0);assert.equal(e.get(V.RHYME,0),2);im(e).fill(255);e.save_open(1);assert.equal(e.song_save(0),1);
 const c=boot();im(c.e).set(im(e));assert.equal(c.e.save_open(1),1);assert.equal(J(all(c)),J(all(b)));c.e.set(V.CUR,0,i);assert.equal(c.e.get(V.RHYME,0),3);
 e.set(V.CUR,0,i);assert.equal(e.undo(),1);assert.equal(e.get(V.RHYME,0),0);assert.equal(e.redo(),1);assert.equal(e.get(V.RHYME,0),3);e.drop(i);assert.equal(e.next(2),i);assert.equal(e.get(V.RHYME,0),0);RH(b,99);assert.equal(e.get(V.RHYME,0),3);assert.equal(e.loaded(),1)}
{ // a file from before (tests/songs-1.bin, saved by 0d22cab): it opens, plays as it did, and has no rhyme
 const f=fs.readFileSync(new URL('songs-1.bin',import.meta.url)),want=JSON.parse(fs.readFileSync(new URL('songs-1.json',import.meta.url)));const b=boot();im(b.e).set(f);assert.equal(b.e.save_open(1),1);for(let i=0;i<want.length;i++){assert.equal(b.e.song_load(i),1);assert.equal(b.e.get(V.RHYME,0),0);assert.equal(J(all(b)),J(want[i]),'song '+(i+1)+' as it was')}
 assert.equal(b.e.song_save(0),1);assert(!im(b.e).slice(12).every(x=>x===255))}
{ // anything at all
 let r=5;const rnd=n=>{r=r+0x6D2B79F5|0;let t=Math.imul(r^r>>>15,1|r);t^=t+Math.imul(t^t>>>7,61|t);return((t^t>>>14)>>>0)%n};for(let i=0;i<600;i++){const b=boot(),{e}=b,t=[];let left=[16,32][rnd(2)];while(left>0){const l=1+rnd(7);t.push([rnd(5)?45+rnd(45):0,l]);left-=l}if(!t.some(x=>x[0]))continue;b.play(1+rnd(4),t);e.set(V.SCALE,0,rnd(40));if(rnd(2))e.set(V.LOOP,0,4);while(e.grow());if(rnd(2))e.next(1+rnd(3));e.set(V.PART,0,3);e.set(V.STRAY,0,rnd(101));for(let k=0;k<8;k++){if(!rnd(3))e.set(V.WAY,k,rnd(32));if(!rnd(3))e.set(V.BUSY,k,rnd(7)-3);if(!rnd(4))e.set(V.ENDS,k,rnd(3));if(!rnd(4))e.set(V.LOCK,k,1)}
  const locks=[0,1,2,3,4,5,6,7].filter(k=>e.get(V.LOCK,k)),s=e.get(V.CUR,0),bar=k=>J(b.ev(s,3).filter(x=>x.at>>4===k).map(x=>[x.at,x.len,x.n,x.vel])),was=locks.map(bar);for(const w of[1,2,3,0]){RH(b,w);assert.deepEqual(locks.map(bar),was,'locked bars '+i);for(const x of b.ev(s,3))assert(x.len>0&&x.at+x.len<=128&&x.n<128&&x.vel>0)}
  RH(b,1+rnd(3));const h=J(all(b)),k=rnd(8);e.set(V.LOCK,k,1);assert.equal(J(all(b)),h,`${i}: locking ${k+1}`);e.go(1,rnd(2),0);for(const f of b.run(.1))for(const x of f)assert(Math.abs(x)<=1);assert.equal(e.loaded(),1)}}
{ // on the FM-1: SEQ's fourth page, KNOB 1. Too short, it says so; one turn is one undo; the other knobs do nothing; every state's words fit
 const b=boot(),{e}=b,B={SAVE:7,SEQ:9,OD:12,HOME:6},pr=k=>{e.btn(B[k],1);e.btn(B[k],0)},sh=n=>{e.panel(.03);assert.equal(e.lint(),0,n);e.panel(3);assert.equal(e.lint(),0,n);assert.equal(e.boxes_bad(),0);fs.mkdirSync('build/p',{recursive:true});fs.writeFileSync(`build/p/${n}.bin`,Buffer.from(new Uint8Array(e.memory.buffer,e.panel(.03),14400)))};
 for(let i=0;i<4;i++)pr('SEQ');assert.equal(e.page_now(),32);sh('rhyme0');e.enc(3,1);sh('rhyme1');assert.equal(e.get(V.RHYME,2),1);for(let i=0;i<3;i++)e.enc(3,-1);b.play(3,TUNES.riff);e.enc(3,1);assert.equal(e.get(V.RHYME,0),1);assert.equal(e.get(V.RHYME,2),2);sh('rhyme2');e.grow();e.grow();sh('rhyme3');e.enc(3,1);sh('rhyme4');e.enc(3,1);sh('rhyme5');e.enc(4,1);e.enc(5,1);e.enc(6,1);assert.equal(e.get(V.RHYME,0),3);
 e.btn(7,1);pr('OD');e.btn(7,0);assert.equal(e.undos_left()>0,true);e.set(V.PART,0,3);e.set(V.STRAY,0,0);e.enc(3,-1);assert.equal(e.get(V.RHYME,2),3);sh('rhyme6');for(let i=0;i<32;i++)e.enc(2,1);assert.equal(e.lint(),0);
 const c=boot();[[0,3,69],[3,3,72],[6,2,76],[8,4,74]].forEach((x,i)=>c.e.sample(+!i,...x));c.e.set(V.PART,0,3);[[0,3,69],[3,3,72],[6,2,76],[8,4,74]].forEach((x,i)=>c.e.sample(+!i,...x));c.e.add();while(c.e.grow());RH(c,1);c.e.page_to(32);c.e.panel(3);assert.equal(c.e.lint(),0);fs.writeFileSync('build/p/rhyme7.bin',Buffer.from(new Uint8Array(c.e.memory.buffer,c.e.panel(.03),14400)));console.log('page: ok, lines',c.e.get(V.RHYME,1))}
console.log('rhyme: ok');

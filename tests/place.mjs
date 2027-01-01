// What you played, where: early and late takes (src/play.c, caught), and PLACE (src/place.c)
import assert from'node:assert';import{boot,V,P,SR}from'./lib.mjs';
const J=JSON.stringify,mine=(b,s=0,p=3)=>b.ev(s,p).filter(q=>q.mine),at=(b,p=3)=>mine(b,0,p).map(q=>q.at),im=z=>new Uint8Array(z.memory.buffer,z.save_buf(),3840);
// played over two bars, `lead` bars after PLAY: when, in sixteenths, and the note
const played=(notes,{part=3,lead=1,bars=2,swing=0}={})=>{const b=boot(),{e}=b;e.set(V.PART,0,part);e.keep(bars);e.set(V.SWING,0,swing);e.go(1,0,0);const s=b.spb()*SR;let t=0;const to=x=>{while(t<x*s){e.mix(16);t+=16}};for(const[x,n]of notes){to(lead*32+x);e.down(n,90);to(lead*32+x+.5);e.up(n)}to(lead*32+bars*16-.9);b.kept=e.add();return b};
const Q=[0,4,8,12,16,20,24,28],N=Q.map((_,i)=>60+i);
{ // a whole take early or late by more than half a sixteenth is on the beat, and nothing is lost: the first note too. When it was struck is kept
 for(const off of[-.7,-.6,-.4,-.2,0,.2,.4,.6,.7]){const b=played(Q.map((x,i)=>[x+off,N[i]]));assert.equal(b.kept,8,'all kept: '+off);assert.deepEqual(at(b),Q,'off by '+off);assert.deepEqual(mine(b).map(q=>q.n),N);const w=Math.max(-8,Math.min(7,Math.round(off*16)));mine(b).forEach(q=>assert(Math.abs(q.off-w)<=1,`${off}: ${q.off}`))}}
{ // only the first is early: on the one. One that is nearly on an empty beat goes there; if somebody is on it, it stays
 assert.deepEqual(at(played([[-.7,60],[4,62],[8,64],[12,65]])),[0,4,8,12]);assert.deepEqual(at(played([[0,60],[4,62],[15.4,64],[20,65]])),[0,4,16,20]);assert.deepEqual(at(played([[0,60],[4,62],[15.4,64],[16,65]])),[0,4,15,16])}
{ // what is meant to be off the beat stays there: an anticipation, offbeats, a run of sixteenths
 for(const t of[[0,3,6,10,15,19,22,26],[2,6,10,14,18,22,26,30],[1,3,5,7,9,11,13,15],[...Array(16).keys()]])assert.deepEqual(at(played(t.map((x,i)=>[x+.05*((i%3)-1),60+i]))),t,J(t))}
{ // in time with the swing is in time
 const b=played([[0,60],[4,62],[8,64],[12,65]],{swing:40});assert.deepEqual(at(b),[0,4,8,12]);assert(mine(b).every(q=>Math.abs(q.off)<=1),J(mine(b).map(q=>q.off)))}
{ // new songs are on the grid, and the timing comes back with FEEL
 const e=boot().e;e.fresh();assert.equal(e.get(V.LIVE,0),0)}
const B=Object.fromEntries('FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OD OU'.split(' ').map((k,i)=>[k,i])),pr=(e,k)=>{e.btn(B[k],1);e.btn(B[k],0)},bar=(e,d)=>{e.btn(B.SAVE,1);e.enc(0,d);e.btn(B.SAVE,0)};
const place=(...a)=>{const b=played(...a),{e}=b;e.go(0,0,0);for(let i=0;i<3;i++)pr(e,'ARP');assert.equal(e.page_now(),38);return b};
{ // MOVE: one note, and only that; there and back is as it was; over a line's other notes, never onto one
 const b=place(Q.map((x,i)=>[x,N[i]])),{e}=b,was=J(mine(b));e.enc(4,1);assert.deepEqual(at(b),[1,4,8,12,16,20,24,28]);e.enc(4,-1);assert.equal(J(mine(b)),was);
 e.enc(3,1);for(let i=0;i<4;i++)e.enc(4,1);assert.deepEqual(mine(b).map(q=>[q.at,q.n]).slice(0,3),[[0,60],[8,62],[9,61]].map(x=>x).sort((a,z)=>a[0]-z[0]));for(let i=0;i<4;i++)e.enc(4,-1);assert.equal(J(mine(b)),was,'and back');
 e.enc(3,-9);e.enc(4,-1);assert.deepEqual(at(b).at(-1),31,'before the start is the end');e.enc(4,1);assert.equal(J(mine(b)),was);e.panel(3);e.enc(4,1);e.enc(4,1);assert.equal(e.undo(),1);assert.equal(J(mine(b)),was,'a run of turns is one undo')}
{ // over a bar's line, and the bar chosen goes with it
 const b=place([[0,60],[15,64],[20,65]]),{e}=b;bar(e,1);e.enc(3,1);e.enc(4,1);assert.deepEqual(at(b),[0,16,20]);e.enc(4,1);assert.deepEqual(at(b),[0,17,20]);e.enc(4,-1);e.enc(4,-1);assert.deepEqual(at(b),[0,15,20])}
{ // SHIFT: all of them, round and round; a bar alone; lengths come back
 const b=place([[0,60],[6,64],[12,65],[28,67]]),{e}=b,was=J(mine(b));e.enc(5,1);assert.deepEqual(at(b),[1,7,13,29]);e.enc(5,-1);e.enc(5,-1);assert.deepEqual(at(b),[5,11,27,31]);for(let i=0;i<33;i++)e.enc(5,-1);for(let i=0;i<34;i++)e.enc(5,1);assert.equal(J(mine(b)),was);e.panel(3);
 bar(e,1);e.enc(5,1);assert.deepEqual(at(b),[1,7,13,28]);for(let i=0;i<3;i++)e.enc(5,1);assert.deepEqual(at(b),[0,4,10,28])}
{ // GRID: moved by its steps; and it stays for the next take
 const b=place([[0,60],[4,64],[8,65]]),{e}=b;e.enc(6,1);assert.equal(e.get(V.GRID,3),1);e.enc(3,1);e.enc(4,1);assert.deepEqual(at(b),[0,6,8]);e.enc(5,-1);assert.deepEqual(at(b),[4,6,30])}
{ // a bar that you played over can be moved too, and stays locked; one that is made up and locked too, and it stays locked
 const b=place([[0,60],[4,64],[8,65],[20,67]]),{e}=b;bar(e,1);e.sample(1,0,2,72);e.sample(0,6,2,74);pr(e,'REC');e.go(0,0,0);const f=()=>b.ev(0,3).filter(q=>q.at<16).map(q=>q.at);assert.deepEqual(f(),[0,6]);e.enc(5,1);assert.deepEqual(f(),[1,7]);assert(e.get(V.LOCK,0)&1);e.enc(4,1);assert.deepEqual(f(),[2,7]);
 bar(e,1);e.set(V.LOCK,1,1);const z=b.ev(0,3);e.enc(5,1);e.enc(5,-1);assert.deepEqual(b.ev(0,3).map(q=>[q.at,q.n,q.len]),z.map(q=>[q.at,q.n,q.len]));e.enc(5,1);assert.notEqual(J(b.ev(0,3)),J(z));assert(e.get(V.LOCK,1)&1)}
{ // chords and drums keep notes that share a place; anything at all, and what comes of it is whole, and can be saved
 let r=3;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);for(let k=0;k<30;k++){const part=rnd(5),t=[];for(let x=0;x<30;x+=rnd(4))t.push([x,48+rnd(24)]);const b=place(t,{part}),{e}=b;for(let i=0;i<120;i++){const q=rnd(9);if(q<2)e.enc(3,rnd(2)||-1);else if(q<4)e.enc(4,rnd(2)||-1);else if(q<6)e.enc(5,rnd(2)||-1);else if(q===6)e.enc(6,rnd(2)||-1);else if(q===7)bar(e,rnd(2)||-1);else e.undo();e.panel(.03);const v=b.ev(0,part),len=e.get(V.BARS,0)*16;v.forEach(x=>assert(x.len>0&&x.at+x.len<=len&&x.vel>0));if(part===1||part>2)mine(b,0,part).forEach((x,j,l)=>{if(l[j+1]&&l[j+1].at>x.at)assert(x.at+x.len<=l[j+1].at)})}
  im(e).fill(255);e.save_open(1);const a=J(b.ev(0,part));assert.equal(e.song_save(0),1);const c=boot();im(c.e).set(im(e));assert.equal(c.e.save_open(1),1);assert.equal(J(c.ev(0,part)),a)}}
// what Strofa made up: each note of each part, moved and changed; only its bar becomes yours, and nothing else is another; there and back is as it was
{const song=()=>{const b=boot(),{e}=b;b.play(P.L,[[62,2],[65,2],[67,4],[65,2],[62,2],[60,4],[62,6],[69,2],[67,4],[65,4]]);while(e.grow());return b},key=q=>[q.at,q.n,q.len].join(),all=(b,p)=>b.ev(0,p).map(key);
 for(const p of[0,1,2,4]){const b=song(),{e}=b,rest=[0,1,2,3,4].filter(x=>x!==p),was=all(b,p),o=rest.map(x=>J(b.ev(0,x)));e.set(V.PART,0,p);e.page_to(38);e.panel(3);assert.equal(J(all(b,p)),J(was),'looking changes nothing');
  let n=0;for(let i=0;i<300;i++){e.enc(3,1);e.panel(.03)}for(let i=0;i<300;i++)e.enc(3,-1);assert.equal(J(all(b,p)),J(was),'nor does choosing');
  for(let i=0;i<was.length+2;i++)e.enc(3,1);                 // the last one
  const bars=e.get(V.BARS,0),last=Math.floor(+was.at(-1).split(',')[0]/16);e.enc(6,1);const now=all(b,p);assert.equal(e.get(V.LOCK,last)&1,1,'yours, and locked');for(let k=0;k<last;k++)assert.equal(e.get(V.LOCK,k)&1,0);
  const inb=(l,k)=>l.filter(x=>Math.floor(+x.split(',')[0]/16)===k);assert.equal(inb(now,last).filter(x=>!inb(was,last).includes(x)).length,1,`part ${p}: one note is another`);for(let k=0;k<last-1;k++)assert.deepEqual(inb(now,k),inb(was,k));
  e.enc(6,-1);if(p)assert.deepEqual(inb(all(b,p),last),inb(was,last),'back');e.panel(3);rest.forEach((x,i)=>{if(!(p===0)||x)assert.equal(J(b.ev(0,x)),o[i],`part ${p}: ${x} stays`)});
  e.enc(3,-1);e.enc(4,1);assert.notEqual(J(inb(all(b,p),last)),J(inb(was,last)));e.undo();assert.deepEqual(inb(all(b,p),last),inb(was,last));assert(e.undo()||1);for(let i=0;i<300;i++)e.enc(3,-1);e.enc(4,1);assert(e.get(V.LOCK,0)&1,'the first bar')}
 // the scale's next note, and the one after
 {const b=song(),{e}=b;e.set(V.PART,0,1);e.page_to(38);const K=new Set;for(let i=0,n=e.scale_key(e.get(V.SCALE,0),-1);i<n;i++)K.add((e.get(V.KEY,0)+e.scale_key(e.get(V.SCALE,0),i))%12);let was=b.ev(0,1)[0].n;for(let i=0;i<7;i++){e.enc(6,1);const n=b.ev(0,1)[0].n;assert(n>was&&n-was<4&&K.has(n%12),`${was} ${n}`);was=n}}
 // your own phrase: SAVE held and KNOB 4 is the note, without it the GRID
 {const b=place(Q.map((x,i)=>[x,N[i]])),{e}=b,a=mine(b).map(q=>q.n);e.btn(B.SAVE,1);e.enc(6,1);e.btn(B.SAVE,0);const z=mine(b).map(q=>q.n);assert(z[0]>a[0]);assert.deepEqual(z.slice(1),a.slice(1));assert.equal(e.get(V.GRID,3),0);e.enc(6,1);assert.equal(e.get(V.GRID,3),1)}
 // anything at all, on any part, and it can be saved
 {let r=5;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);for(let k=0;k<40;k++){const b=song(),{e}=b;e.set(V.PART,0,rnd(5));if(rnd(2))e.set(V.RIFF,3,2);e.page_to(38);for(let i=0;i<150;i++){const q=rnd(12);if(q<9)e.enc(3+rnd(4),rnd(2)||-1);else if(q===9)bar(e,rnd(2)||-1);else if(q===10)e.undo();else e.enc(1,1);e.panel(.03);assert(!e.lint(),'the words fit')}for(let p=0;p<5;p++)for(const x of b.ev(0,p))assert(x.len>0&&x.at+x.len<=128&&x.n>0&&x.n<128);im(e).fill(255);e.save_open(1);const a=J([0,1,2,3,4].map(p=>b.ev(0,p)));if(e.song_save(0)!==1)continue;const c=boot();im(c.e).set(im(e));assert.equal(c.e.save_open(1),1);assert.equal(J([0,1,2,3,4].map(p=>c.ev(0,p))),a)}}}
console.log('place: ok');

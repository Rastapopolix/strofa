// GRID (src/feel.c, yours): the notes you played on sixteenths, eighths or the beat, after they were played; what you played is kept
import assert from'node:assert';import{boot,V,P,TUNES,SR}from'./lib.mjs';
const J=JSON.stringify,all=b=>J([0,1,2,3].map(s=>[0,1,2,3,4].map(p=>b.ev(s,p)))),im=z=>new Uint8Array(z.memory.buffer,z.save_buf(),3840);
// played to the drums: when, in sixteenths, and the note
const played=(part,notes,bars=2)=>{const b=boot([100,0,0,0]),{e}=b;e.set(V.PART,0,part);e.keep(bars);e.go(1,0,0);const s=60/e.get(V.BPM,0)/4*SR;let t=0;const to=x=>{while(t<x*s){e.mix(16);t+=16}};for(const[at,n]of notes){to(at);e.down(n,90);to(at+.5);e.up(n)}to(bars*16-.7);assert(e.add());e.go(0,0,0);return b};
const mine=(b,p)=>b.ev(0,p).filter(q=>q.mine).map(q=>[q.at,q.n]),G=(b,p,x)=>b.e.set(V.GRID,p,x);      // (of the section you are on: a new one is that)
{ // from when it was struck: 1.4 is on the sixteenth at 1, and nearer the eighth at 2; 6.4 is nearer the beat at 8. Back to 16: as it was
 const b=played(3,[[0,62],[1.4,65],[6.4,67],[8.6,69],[13.7,64]]),was=all(b),off=b.ev(0,3).map(q=>q.off);assert.deepEqual(mine(b,3).slice(0,5),[[0,62],[1,65],[6,67],[9,69],[14,64]]);assert(off.some(x=>x));
 G(b,3,1);assert.deepEqual(mine(b,3).slice(0,5),[[0,62],[2,65],[6,67],[8,69],[14,64]]);const q=b.ev(0,3);assert(!q[1].off&&q[2].off,'one that moved has no lean; one that stayed keeps its own');
 G(b,3,2);const m=mine(b,3);assert(m.every(x=>x[0]%4===0),J(m));assert(m.some(x=>x[0]===8));G(b,3,0);assert.equal(all(b),was)}
{ // just between two is the earlier; past the end is the start
 const b=boot(),{e}=b;e.set(V.PART,0,2);[[1,60],[7,64],[15,67]].forEach(([t,n])=>{e.sample(0,t,1,n)});assert(e.add());const at=()=>mine(b,2).filter(x=>x[0]<16);const a=at();G(b,2,1);const z=at();for(const[t,n]of a)assert(z.some(x=>x[1]===n&&x[0]===(t%2?t-1:t)),J([a,z]));
 const c=played(3,[[2,62],[31.2,70]]);G(c,3,2);assert(mine(c,3).some(x=>x[0]===0&&x[1]===70),J(mine(c,3)))}
{ // together: a bass keeps the lower, a lead the higher; drums and chords keep both
 const two=(p,a,z)=>{const b=played(p,[[0,a],[4,a],[4.9,z],[8,a]]);G(b,p,2);return mine(b,p).filter(x=>x[0]===4).map(x=>x[1])};
 assert.deepEqual(two(1,40,36),[36]);assert.deepEqual(two(3,62,65),[65]);assert.equal(two(2,60,64).length,2);assert.equal(two(0,36,38).length,2)}
{ // lines stay lines: no note sounds over the next, none past the end
 let r=9;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);for(let k=0;k<40;k++){const p=1+rnd(4),t=[];for(let x=0;x<30;x+=1+rnd(30)/10)t.push([x,48+rnd(24)]);const b=played(p,t);while(rnd(3)&&b.e.grow());if(rnd(2))b.e.next(1+rnd(3));b.e.set(V.CUR,0,0);const was=all(b);
  for(const g of[1,2]){G(b,p,g);for(let s=0;s<4;s++)if(b.e.get(V.USED,s))for(let q=0;q<5;q++){const v=b.ev(s,q),len=b.e.get(V.BARS,s)*16;v.forEach(x=>assert(x.len>0&&x.at+x.len<=len));if(s===0&&q===p&&q!==2)v.filter(x=>x.mine).forEach((x,i,l)=>{if(l[i+1]&&l[i+1].at>x.at)assert(x.at+x.len<=l[i+1].at)})}}G(b,p,0);assert.equal(all(b),was)}}
{ // a section made from it goes with it; the key doesn't move; the other parts' own notes don't either
 const b=played(3,[[0,62],[3.4,65],[6.6,67],[9,69],[12.7,64],[17,62],[21.4,60],[25,62]]),{e}=b;while(e.grow());e.next(2);G(b,3,2);assert.equal(e.get(V.GRID,3),2);G(b,3,0);e.set(V.CUR,0,0);const k=e.get(V.KEY,0),s1=J(b.ev(1,3));G(b,3,2);assert.notEqual(J(b.ev(1,3)),s1);assert.equal(e.get(V.KEY,0),k)}
{ // a locked bar stays
 const b=played(3,[[0,62],[1.4,65],[6.4,67],[17.4,69],[22.4,64]]),{e}=b;e.set(V.PART,0,3);e.set(V.LOCK,0,1);const bar=k=>J(b.ev(0,3).filter(q=>q.at>>4===k)),a=bar(0),z=bar(1);G(b,3,2);assert.equal(bar(0),a);assert.notEqual(bar(1),z)}
{ // undone, saved, opened; a new take starts on sixteenths
 const b=played(3,[[0,62],[1.4,65],[6.4,67]]),{e}=b,was=all(b);e.mark_();G(b,3,1);const g=all(b);assert.notEqual(g,was);assert.equal(e.undo(),1);assert.equal(e.get(V.GRID,3),0);assert.equal(all(b),was);G(b,3,1);im(e).fill(255);e.save_open(1);assert.equal(e.song_save(0),1);
 const c=boot();im(c.e).set(im(e));assert.equal(c.e.save_open(1),1);assert.equal(c.e.get(V.GRID,3),1);assert.equal(all(c),g);b.play(3,TUNES.riff);assert.equal(e.get(V.GRID,3),0);G(b,3,9);assert.equal(e.get(V.GRID,3),2)}
{ // only its beat: that is on the grid too. Only its notes: GRID has no say
 const b=played(1,[[0,40],[3.4,43],[6.6,45],[13.4,40]]);b.e.set(V.MINE,1,2);G(b,1,2);assert(b.ev(0,1).filter(q=>q.at<16).every(q=>q.at%4===0));b.e.set(V.MINE,1,3);const z=all(b);G(b,1,0);assert.equal(all(b),z)}
console.log('grid: ok');

// the travelling phrase in Strofa (src/travel.c, src/phrase.c): out and in, what isn't sound refused with nothing changed, one step of undo
import fs from'node:fs';import assert from'node:assert';import{boot,V,P,TUNES}from'./lib.mjs';import{TP,tpParts,tpPart,tpJoin}from'../web/travel.js';
const J=JSON.stringify,raw=b=>J([...new Uint8Array(b.e.memory.buffer,b.e.song(),b.e.song_size())]);let r0=7;const rnd=n=>{r0=r0+0x6D2B79F5|0;let t=Math.imul(r0^r0>>>15,1|r0);t^=t+Math.imul(t^t>>>7,61|t);return((t^t>>>14)>>>0)%n};
export const say=(e,m)=>{const M=()=>new Uint8Array(e.memory.buffer),at=e.travel_buf(),out=[];M().set(m.slice(4,-1),at);e.travel_in(at,m.length-5);for(let n;(n=e.travel_next(at));){assert(n<=79);out.push([...M().slice(at,at+n)])}for(const q of out)assert(q.slice(1,-1).every(x=>x<128)&&TP.every((x,i)=>q[i]===x)&&q.at(-1)===0xF7);return out};
export const get=e=>{const l=say(e,[...TP,1,0xF7]);return l[0][4]===0x10?null:tpJoin(l.map(tpPart))},give=(e,p)=>tpParts(p).flatMap(m=>say(e,m).map(q=>q.slice(4,-1)));
const MIN=[0,2,3,5,7,8,10].reduce((m,k)=>m|1<<k,0),PNMIN=[0,3,5,7,10].reduce((m,k)=>m|1<<k,0),ph=(notes,len,o={})=>({beat:0,len,root:9,scale:MIN,...o,notes:notes.map(([at,n,l=2,vel=90])=>({at,n,len:l,vel}))});
{ // nothing yet: there is none. Then it is what was played
 const b=boot(),{e}=b;assert.equal(get(e),null);b.play(P.L,TUNES.riff);const p=get(e);assert.deepEqual(p.notes.map(n=>[n.at,n.n]),b.ev(0,3).map(n=>[n.at,n.n]));assert.equal(p.len,32);assert.equal(p.root,e.get(V.KEY,0));assert.equal(p.scale,MIN);assert.equal(p.beat,0);e.set(V.MINE,3,2);assert.equal(get(e).beat,1);
 // and into another Strofa: the same notes, its key too, one step of undo
 e.set(V.MINE,3,1);const c=boot();c.e.set(V.PART,0,3);const was=raw(c),u=c.e.undos_left();assert.deepEqual(give(c.e,get(e)),[[0x12,0],[0x13,0]]);assert.deepEqual(c.ev(0,3).map(n=>[n.at,n.len,n.n,n.mine]),b.ev(0,3).map(n=>[n.at,n.len,n.n,n.mine]));assert.deepEqual([c.e.get(V.KEY,0),c.e.get(V.SCALE,0)],[e.get(V.KEY,0),e.get(V.SCALE,0)]);assert.equal(c.e.undos_left(),u+1);c.e.undo();assert.equal(raw(c),was);assert.deepEqual(get(c.e),null)}
{ // more than 16 notes: two parts; each is answered, the last with 13
 const b=boot(),{e}=b,p=ph(Array.from({length:32},(_,i)=>[i*2,60+i%12]),64);e.set(V.PART,0,3);assert.deepEqual(give(e,p),[[0x12,0],[0x12,1],[0x13,0]]);assert.equal(e.get(V.BARS,0),4,'the section is as long as it');const q=get(e);assert.deepEqual(q.notes,p.notes);assert.equal(q.len,64);
 // the second part alone, or of another phrase, or the first twice
 const [a,z]=tpParts(p),was=raw(b);assert.deepEqual(say(e,z).map(m=>m.slice(4,-1)),[[0x12,1],[0x13,1]]);say(e,a);const o=z.slice();o[8]=1;assert.deepEqual(say(e,o).at(-1).slice(4,6),[0x13,1]);assert.equal(raw(b),was);say(e,a);say(e,a);assert.deepEqual(say(e,z).at(-1).slice(4,6),[0x13,0])}
{ // more notes than a phrase holds: whole bars, and it is sound; eight bars: 124 sixteenths
 const b=boot(),{e}=b;e.set(V.PART,0,3);for(let i=0;i<60;i++)e.sample(+!i,i,1,60+i%9);e.add();const p=get(e);assert(p.notes.length<=32&&p.len%16===0&&p.notes.length>=16,J([p.len,p.notes.length]));const c=boot();c.e.set(V.PART,0,2);for(let i=0;i<16;i++)for(const n of[60,64,67])c.e.sample(+!(i+n-60),i,1,n);c.e.add();const q=get(c.e);assert(q.notes.length<=32&&q.len<16&&q.notes.length%3===0,'whole chords');
 const d=boot();d.e.set(V.PART,0,3);d.e.keep(8);[0,30,60,90,120,126].forEach((t,i)=>d.e.sample(+!i,t,4,60+i));d.e.add();const w=get(d.e);assert.equal(w.len,124);assert.equal(w.notes.length,5);assert(w.notes.every(n=>n.at+n.len<=124))}
{ // the key: taken with a five-note scale it knows; not when something else is yours, nor when you chose the key, nor from a rhythm
 const p=ph([[0,69,3],[3,72,3],[8,76,4]],36,{scale:PNMIN}),key=e=>[e.get(V.KEY,0),e.get(V.SCALE,0)];{const b=boot();b.e.set(V.PART,0,3);give(b.e,p);assert.deepEqual(key(b.e),[9,10]);assert.equal(b.e.get(V.BARS,0),4)}
 {const b=boot();b.play(P.B,[[36,4],[43,4],[36,8]]);const k=key(b.e);b.e.set(V.PART,0,3);b.e.set(V.OWNKEY,0,1);give(b.e,p);assert.deepEqual(key(b.e),k)}{const b=boot();b.e.set(V.PART,0,3);b.e.set(V.KEY,0,4);give(b.e,p);assert.equal(b.e.get(V.KEY,0),4)}{const b=boot(),k=key(b.e);b.e.set(V.PART,0,3);give(b.e,{...p,beat:1});assert.deepEqual(key(b.e),k);assert.equal(b.e.get(V.MINE,3),2)}}
{ // a line is one note at a time; pads keep chords; the drums' notes are drums
 const chord=ph([[0,60],[0,64],[0,67],[4,62]],16),at0=p=>{const b=boot();b.e.set(V.PART,0,p);give(b.e,chord);return get(b.e).notes.filter(n=>n.at===0).map(n=>n.n)};assert.deepEqual(at0(3),[67]);assert.deepEqual(at0(1),[60]);assert.deepEqual(at0(2),[60,64,67]);
 const b=boot();b.e.set(V.PART,0,0);give(b.e,ph([[0,36],[4,38],[6,46],[8,60]],16));assert.deepEqual(get(b.e).notes.map(n=>n.n),[36,38,46,36])}
{ // locked bars stay
 const b=boot(),{e}=b;b.play(P.L,TUNES.riff);while(e.grow());e.set(V.LOCK,2,1);const bar=()=>J(b.ev(0,3).filter(n=>n.at>>4===2)),was=bar();give(e,ph([[0,60],[5,62]],16));assert.equal(bar(),was)}
{ // recording a performance: busy, and nothing changes
 const b=boot(),{e}=b;b.play(P.L,TUNES.riff);e.page_to(28);e.btn(11,1);e.btn(11,0);const was=raw(b);assert.deepEqual(give(e,ph([[0,60]],16)).at(-1),[0x13,5]);assert.equal(raw(b),was)}
{ // every value out of its range, every length, and noise: refused, nothing changed, and what is sound still taken after it
 const b=boot(),{e}=b;e.set(V.PART,0,3);const good=tpParts(ph([[0,60],[4,64],[9,67,3]],16))[0],was=raw(b),no=m=>{const l=say(e,m).map(q=>q.slice(4,-1));assert.deepEqual(l.at(-1),[0x13,1],J([...m]));assert.equal(raw(b),was)};
 for(const[i,v]of[[5,1],[6,0],[6,3],[7,0],[7,2],[9,0],[9,125],[10,12],[12,32],[13,0],[13,2],[13,4],[13,17],[14,16],[16,0],[17,0]]){const m=good.slice();m[i]=v;no(m)}for(let n=6;n<good.length-1;n++)no(new Uint8Array([...good.slice(0,n),0xF7]));no(tpParts({...ph([],16)})[0]);
 const u0=e.undos_left();let ok=0;for(let i=0;i<20000;i++){const m=good.slice();for(let k=1+rnd(3);k--;)m[5+rnd(m.length-6)]=rnd(128);const l=say(e,m).map(q=>q.slice(4,-1));if(l.length&&l.at(-1)[0]===0x13&&!l.at(-1)[1]){ok++;assert.equal(e.loaded(),1);while(e.undos_left()>u0)e.undo()}else assert.equal(raw(b),was)}
 for(let i=0;i<3000;i++)say(e,[...TP,rnd(20),...Array.from({length:rnd(74)},()=>rnd(128)),0xF7]);while(e.undos_left()>u0)e.undo();assert.deepEqual(say(e,good).at(-1).slice(4,6),[0x13,0]);console.log('20000 damaged messages:',ok,'still sound, the rest refused')}
{ // a phrase grown in Achuma (tests/phrase-1.json, the messages its own test writes): it arrives note for note, and grows
 const f=JSON.parse(fs.readFileSync(new URL('phrase-1.json',import.meta.url)));const b=boot(),{e}=b;e.set(V.PART,0,3);let l;for(const m of f.sent)l=say(e,m.map((x,i)=>i===4?2:x));      // (11, what an FM-1 sends, given to another as 02)
 assert.deepEqual(l.at(-1).slice(4,6),[0x13,0]);assert.deepEqual(b.ev(0,3).filter(n=>n.at<f.len).map(n=>[n.at,n.n]),f.notes);while(e.grow());for(let p=0;p<5;p++)assert(b.ev(0,p).length);e.shape(1);assert.equal(e.loaded(),1)}
console.log('travel: ok');

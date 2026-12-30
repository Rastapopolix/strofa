// PERFORM: a song shaped as it plays (src/perform.c, src/ppage.c)
import fs from'node:fs';import assert from'node:assert';import{boot,V,TUNES}from'./lib.mjs';
const B=Object.fromEntries('FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OD OU'.split(' ').map((k,i)=>[k,i])),im=e=>new Uint8Array(e.memory.buffer,e.save_buf(),3840);
const W=[];for(let k=0;k<27;k++)if(![1,3,6,8,10].includes((53+k)%12))W.push(k);const K=[];for(let k=0;k<27;k++)if(!W.includes(k))K.push(k);
const song=(live)=>{const b=boot(live),{e}=b;b.play(3,TUNES.minor);while(e.grow());e.next(1);e.next(2);e.set(V.CUR,0,0);const pr=k=>{e.btn(B[k],1);e.btn(B[k],0)};pr('GLO');assert.equal(e.page_now(),28);
 // what is struck, by MIDI: the parts on channels 10 and 1 to 4
 for(let p=0;p<5;p++)e.set(V.PLAYS,p,1);const got=[];const take=()=>{const m=new Uint8Array(e.memory.buffer);void m};
 const step=(n=1)=>{for(let i=0;i<n;i++){b.run(b.spb());e.panel(.03)}},sum=n=>{let s=0;for(const f of b.run(b.spb()*n))for(const x of f)s+=x*x;e.panel(.03);return s},sh=x=>{e.panel(3);fs.writeFileSync(`build/p/${x}.bin`,Buffer.from(new Uint8Array(e.memory.buffer,e.panel(.03),14400)))},w=k=>{e.btn(B.SAVE,1);pr(k);e.btn(B.SAVE,0)};return{b,e,pr,w,step,sum,sh,got,take}};
const at=e=>e.get(V.AT,0),down=(e,k)=>e.key_(k,1),up=(e,k)=>e.key_(k,0),tap=(e,k)=>{down(e,k);up(e,k)},bars=(x,n=16)=>x.step(n);
{const x=song(),{e,pr,sum,step,sh}=x;pr('PLAY');step(1);sh('perf0');
 // the parts, out and back; one alone while its key is held
 for(let i=0;i<5;i++)tap(e,W[i]);assert.equal(e.get(V.PF,4),31);step(40);const hush=sum(16);tap(e,W[3]);step(4);const lead=sum(16);assert(lead>20*hush+.1,`the lead is back: ${lead} over ${hush}`);tap(e,K[5]);assert.equal(e.get(V.PF,4),0,'all back');step(4);const all=sum(32);down(e,K[1]);step(8);const bass=sum(32);up(e,K[1]);assert(bass<all*.9);
 // the next section: when this has been round; asked twice, at the bar
 const run=n=>{for(let i=0;i<n;i++)step(1)};while(at(e)%128!==20)step(1);tap(e,W[6]);assert.equal(e.get(V.PF,5),1);sh('perf1');let n=0;while(e.get(V.SEC,0)===0&&n++<200)step(1);assert(n>80,'it waits for the end: '+n);assert(at(e)<3,'from its beginning');run(5);tap(e,W[5]);tap(e,W[5]);n=0;while(e.get(V.SEC,0)===1&&n++<200)step(1);assert(n<=16,'at the bar: '+n);assert(at(e)<3);
 // a loop, and then where it would have been
 while(at(e)!==37)step(1);down(e,W[11]);const seen=new Set;for(let i=0;i<30;i++){step(1);seen.add(at(e))}up(e,W[11]);assert.deepEqual([...seen].sort((a,b)=>a-b),[36,37,38,39],'a beat of it');step(1);assert(Math.abs(at(e)-68)<2,'where it would be: '+at(e));
 // a build, let go: the drop comes at the bar, with every part back
 tap(e,W[1]);while(at(e)%16!==3)step(1);down(e,W[15]);step(20);sh('perf2');const quiet=e.get(V.PF,4);assert.equal(quiet,2);up(e,W[15]);step(1);assert.equal(e.get(V.PF,4),2,'not yet');n=0;while(e.get(V.PF,4)&&n++<20)step(1);assert(n<17);assert(at(e)%16<2,'on the bar');
 pr('PLAY');assert.equal(e.get(V.RUN,0),0)}
// ENERGY down: parts leave. The knobs are the hands': no step of undo, and the song is the same
{const x=song(),{e,pr,step,sum}=x;const u=e.undos_left();pr('PLAY');step(8);const a=sum(64);e.enc(3,-24);assert.equal(e.get(V.PF,0),-48);step(16);const q=sum(64);assert(q<a*.8,`${q} ${a}`);e.enc(3,24);for(const k of[4,5,6])e.enc(k,20);step(4);for(const f of x.b.run(6))for(const y of f)assert(Math.abs(y)<=1);assert.equal(e.undos_left(),u);tap(e,K[6]);assert.deepEqual([0,1,2,3].map(i=>e.get(V.PF,i)),[0,0,0,0])}
// REC keeps it as the song's order, and the song then plays it: the same parts in the same bars
for(const live of[undefined,[70,40,30,20]]){const x=song(live),{e,b,pr,w,step,sh}=x;const heard=[],each=(n,f)=>{for(let i=0;i<n;i++){step(1);f&&f(i)}};pr('PLAY');pr('REC');const plan=[[0,31],[1,30],[2,30],[3,26],[4,26]];
 while(at(e)!==0||!0){step(1);if(at(e)%16===15)break}tap(e,W[2]);each(16);tap(e,W[0]);each(32);tap(e,W[6]);tap(e,W[6]);each(16);tap(e,W[0]);tap(e,W[2]);each(24);down(e,W[13]);each(6);up(e,W[13]);step(2);assert(e.get(V.PF,7)>=4);sh('perf3');pr('PLAY');e.panel(.03);const n=e.get(V.NCHAIN,0);assert(n>=4&&n<=8,'blocks: '+n);assert.equal(e.get(V.PF,6),0);
 const it=[...Array(n)].map((_,i)=>({s:e.get(V.CHAIN,i),how:e.get(V.HOW,i),play:e.get(V.PF,32+i),from:e.get(V.PF,64+i)&7,len:(e.get(V.PF,64+i)>>3)+1}));assert(it.every(q=>q.how===10));assert(it.some(q=>q.s===1),'section B');assert(it.some(q=>!(q.play&1)&&!(q.play&4)),'no drums, no pads');assert(it.some(q=>q.play&4&&q.play&1));assert(it.some(q=>q.play&32),'the fill');
 // played: each block for as long as it is, from its own bar
 w('PLAY');step(1);let tot=0;for(let i=0;i<n;i++){assert.equal(e.get(V.ITEM,0),i,`block ${i}`);assert.equal(e.get(V.SEC,0),it[i].s);assert.equal(at(e)>>4,it[i].from);for(let k=0;k<it[i].len*16;k++){step(1);tot++;if(i===n-1&&k===it[i].len*16-1)break}}step(2);assert.equal(e.get(V.RUN,0),0,'and it ends');sh('perforder');pr('SEQ');pr('SEQ');pr('SEQ');sh('perforder');
 // kept with the song
 im(e).fill(255);e.save_open(1);assert.equal(e.song_save(0),1);const d=boot(live);im(d.e).set(im(e));assert.equal(d.e.save_open(1),1);assert.deepEqual(new Uint8Array(d.e.memory.buffer,d.e.song(),d.e.song_size()).slice(),new Uint8Array(e.memory.buffer,e.song(),e.song_size()).slice());w('OD');assert.equal(e.get(V.HOW,0),0,'undone')}
// a long, busy one: no more than 32 blocks, and never past full, whatever is pressed
{const x=song(),{e,b,pr,step}=x;pr('REC');let r=5;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);const held=new Set;for(let i=0;i<2400;i++){const k=rnd(27);if(held.has(k)){held.delete(k);up(e,k)}else if(rnd(3)===0){held.add(k);down(e,k)}if(!rnd(9))e.enc(3+rnd(4),rnd(21)-10);for(const f of b.run(b.spb()*1.02))for(const y of f)assert(Math.abs(y)<=1);e.panel(.03);e.lights()}for(const k of held)up(e,k);if(e.get(V.PF,6))pr('REC');e.panel(.03);const n=e.get(V.NCHAIN,0);assert(n>16&&n<=32,'blocks '+n);assert.equal(e.loaded(),1);e.go(1,1,0);b.run(20);console.log('2400 random steps:',n,'blocks kept')}
console.log('perform OK');

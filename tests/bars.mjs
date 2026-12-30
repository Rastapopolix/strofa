// a part's bars, one by one (src/bars.c), and their pages (src/bpage.c)
import fs from'node:fs';import assert from'node:assert';import{boot,V,P,TUNES}from'./lib.mjs';
const J=JSON.stringify,B=Object.fromEntries('FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OD OU'.split(' ').map((k,i)=>[k,i]));fs.mkdirSync('build/p',{recursive:true});
const all=b=>[0,1,2,3].map(s=>[0,1,2,3,4].map(p=>b.ev(s,p))),bar=(b,s,p,k)=>b.ev(s,p).filter(x=>x.at>>4===k).map(x=>[x.at&15,x.len,x.n,x.vel,x.mine,x.off]),im=e=>new Uint8Array(e.memory.buffer,e.save_buf(),3840);
// versions change their bar and nothing else (a lead's, the counter too); locking is exactly what was heard, and then nothing changes it
let n=0,alike=0,tries=0;for(const[tn,t]of Object.entries(TUNES))for(let k=0;k<12;k++){const b=boot(k%2?[70,0,0,0]:undefined),{e}=b;b.play([3,3,1,2,4][k%5],t);while(e.grow());if(k%3==1)e.set(V.LOOP,0,4);if(k%4==2)e.next(1+k%3);e.set(V.SCALE,0,k%4===3?9:1);const c=e.get(V.CUR,0);
 for(let p=0;p<5;p++){e.set(V.PART,0,p);for(let q=0;q<8;q++){const first=bar(b,c,p,q);let last=J(first);for(let w=1;w<8;w++){const was=all(b);e.set(V.WAY,q,w);const now=all(b);for(let pp=0;pp<5;pp++)if(pp!==p&&!(p===3&&pp===4))assert.equal(J(now[c][pp]),J(was[c][pp]),`${tn}: a version of part ${p} changes ${pp}`);
    // (a long note of a line may be cut short where the bar after it starts)
    for(let o=0;o<8;o++)if(o!==q)assert.deepEqual(now[c][p].filter(x=>x.at>>4===o).map(x=>[x.at,x.n]),was[c][p].filter(x=>x.at>>4===o).map(x=>[x.at,x.n]),'another bar');const x=J(bar(b,c,p,q).map(y=>[y[0],y[2]]));tries++;alike+=x===last;last=x}
   e.set(V.WAY,q,0);assert.equal(J(bar(b,c,p,q)),J(first),'back to the first');e.set(V.WAY,q,k%5);e.set(V.BUSY,q,q%7-3);e.set(V.REACH,q,q*3%7-3);e.set(V.ENDS,q,q%3)}
  for(const x of b.ev(c,p)){assert(x.n<128&&x.len>0&&x.at+x.len<=128);if(p===1)assert(x.n>=22&&x.n<=72,`bass ${x.n}`);if(p>1&&t!==TUNES.saints)assert(x.n>=36&&x.n<=100,`part ${p} at ${x.n}`)}}
 const was=J(all(b));for(let p=0;p<5;p++){e.set(V.PART,0,p);for(let q=0;q<8;q++){e.set(V.LOCK,q,1);assert.equal(e.get(V.LOCK,q),1,'there is room for a section')}}assert.equal(J(all(b)),was,'locked as it was heard');const kept=J(all(b)[c]);
 e.set(V.SCALE,0,3);e.set(V.KEY,0,7);e.rechord();e.set(V.LOOP,0,k%2?2:0);for(let p=0;p<5;p++){e.set(V.PART,0,p);e.other();e.set(V.STRAY,0,99);e.set(V.WAY,2,9);e.set(V.BUSY,2,3)}assert.equal(J(all(b)[c]),kept,'locked: nothing changes it');
 // kept with the song, byte for byte
 im(e).fill(255);e.save_open(1);assert.equal(e.song_save(0),1);const d=boot(k%2?[70,0,0,0]:undefined);im(d.e).set(im(e));assert.equal(d.e.save_open(1),1);assert.deepEqual(new Uint8Array(d.e.memory.buffer,d.e.song(),d.e.song_size()).slice(),new Uint8Array(e.memory.buffer,e.song(),e.song_size()).slice());assert.equal(J(all(d)[c]),kept);n++}
assert(alike/tries<.05,`${alike} of ${tries} versions the same as the one before`);console.log(n,'songs: versions, bends and locks;',tries,'versions,',alike,'like the one before');
// busier is more, simpler fewer
for(let p=0;p<5;p++){const b=boot(),{e}=b;b.play(3,TUNES.minor);while(e.grow());e.set(V.PART,0,p);for(let q=0;q<8;q++){let was=-1;for(let x=-3;x<4;x++){e.set(V.BUSY,q,x);const h=new Set(bar(b,0,p,q).map(y=>y[0]+(p?'':'.'+y[2]))).size;assert(h>=was,`part ${p} bar ${q}: ${x} has ${h}, less than ${was}`);was=h}}}
// the pages. A lock on some, then every part another way: only the rest moves; and back again
{const b=boot(),{e}=b,pr=k=>{e.btn(B[k],1);e.btn(B[k],0)},w=k=>{e.btn(B.SAVE,1);pr(k);e.btn(B.SAVE,0)},sh=x=>{e.panel(2);fs.writeFileSync(`build/p/${x}.bin`,Buffer.from(new Uint8Array(e.memory.buffer,e.panel(.03),14400)))};
 b.play(3,TUNES.riff);while(e.grow());const s0=J(all(b));pr('ARP');assert.equal(e.page_now(),23);sh('bars0');for(let i=0;i<3;i++)e.enc(0,1);e.enc(1,-1);e.enc(1,-1);assert.equal(e.get(V.PART,0),1);e.enc(6,1);assert.equal(e.get(V.LOCK,2),1,'KNOB 4: the bass of bar 3 is locked');sh('bars1');e.enc(3,1);assert.equal(e.get(V.WAY,2),0,'locked: WAY does nothing');
 for(let i=0;i<4;i++)e.enc(1,1);const one=all(b)[0];e.enc(3,1);e.enc(3,1);sh('bars2');const two=all(b)[0];assert.equal(J(two[1]),J(one[1]),'the bass stays');for(const p of[0,2,3])assert.notEqual(J(two[p].filter(x=>x.at>>4===2)),J(one[p].filter(x=>x.at>>4===2)),`part ${p} moves`);for(let p=0;p<5;p++)assert.deepEqual(two[p].filter(x=>x.at>>4!==2).map(x=>[x.at,x.n]),one[p].filter(x=>x.at>>4!==2).map(x=>[x.at,x.n]),'only that bar');
 e.enc(3,-1);e.enc(3,-1);assert.equal(J(all(b)[0]),J(one),'and back');e.enc(6,1);assert([0,1,2,3,4].every(p=>(e.set(V.PART,0,p),e.get(V.LOCK,2)===1)),'all five');e.enc(6,-1);assert.equal(J(all(b)),s0,'let go: as it was');
 // it goes round alone while it is chosen
 pr('PLAY');e.panel(.03);b.run(b.spb()*20);for(let i=0;i<40;i++){b.run(b.spb());e.panel(.03);assert.equal(e.get(V.AT,0)>>4,2,'bar 3 alone')}for(let i=0;i<9;i++)e.enc(0,-1);e.panel(.03);const seen=new Set;for(let i=0;i<130;i++){b.run(b.spb());e.panel(.03);seen.add(e.get(V.AT,0)>>4)}assert.equal(seen.size,8,'all of them');
 // played over, in time: bar 5 of the bass is yours, and locked, and no other
 e.enc(1,1);e.enc(1,1);assert.equal(e.get(V.PART,0),1);for(let i=0;i<5;i++)e.enc(0,1);e.panel(.03);const at=()=>e.get(V.AT,0)&15;for(let i=0;i<200&&at()!==0;i++)b.run(b.spb()/8);const s=b.spb(),was=all(b)[0];for(const k of[4,6,8]){e.key_(k,1);b.run(s*2);e.key_(k,0);b.run(s*2)}pr('REC');sh('bars3');const got=all(b)[0];assert.equal(e.get(V.LOCK,4),3);assert.equal(got[1].filter(x=>x.at>>4===4).length,3);assert(got[1].filter(x=>x.at>>4===4).every(x=>x.mine));for(const p of[0,2,3,4])assert.equal(J(got[p]),J(was[p]));assert.equal(e.get(V.HAS,1),0,'the phrase of the part is another thing');
 w('OD');assert.equal(J(all(b)[0]),J(was),'undone');
 // another bar, here: the bass of bar 1 in bar 5, on the chord there; then left again
 pr('ARP');assert.equal(e.page_now(),24);e.enc(4,1);sh('part');assert.equal(e.get(V.LOCK,4),2);assert.deepEqual(all(b)[0][1].filter(x=>x.at>>4===4).map(x=>x.at&15),was[1].filter(x=>x.at>>4===0).map(x=>x.at&15),'its rhythm');e.enc(4,1);e.enc(4,-1);e.enc(4,-1);assert.equal(J(all(b)[0]),J(was),'and as it was');
 // a chord of your own
 pr('SEL');pr('SEL');assert.equal(e.page_now(),25);e.enc(5,1);e.enc(6,3);sh('chord1');const c1=e.get(V.CHORD,1);e.enc(3,1);e.enc(3,1);assert.equal(e.get(V.CHORD,1),c1,'it stays while the others change');assert.equal(e.get(V.CSEED,0),2);e.enc(3,-1);e.enc(3,-1);for(let i=0;i<9;i++)e.enc(6,-1);assert.equal(J(all(b)[0]),J(was),'AUTO, and the first way: as it was');
 // the song's order
 pr('SEQ');pr('SEQ');e.key_(2,1);e.key_(2,0);pr('SEQ');pr('SEQ');pr('SEQ');assert.equal(e.page_now(),27);e.enc(6,1);assert.equal(e.get(V.NCHAIN,0),3);e.enc(4,-1);assert.equal(e.get(V.CHAIN,2),0);e.enc(5,1);assert.equal(e.get(V.HOW,2),1);sh('order1');e.enc(6,-1);assert.equal(e.get(V.NCHAIN,0),2);
 e.set(V.PART,0,3);w('ENV');assert.equal(e.get(V.ON,3),0,'SAVE + ENV: off');w('ENV');assert.equal(e.get(V.ON,3),1)}
// a song full of its own bars: it says so, and nothing is lost
{const b=boot(),{e}=b;b.play(3,TUNES.minor);while(e.grow());for(const k of[1,2,3]){e.next(k)}let no=0;for(let s=0;s<4;s++){e.set(V.CUR,0,s);for(let p=0;p<5;p++){e.set(V.PART,0,p);for(let q=0;q<8;q++){e.set(V.WAY,q,q+3*s);const was=J(b.ev(s,p));e.set(V.LOCK,q,1);assert.equal(J(b.ev(s,p)),was);no+=!e.get(V.LOCK,q)}}}console.log('four sections locked whole:',e.get(V.HELD,0),'of 800 used,',no,'of 160 bars had no room');
 e.set(V.CUR,0,1);const w0=J(b.ev(0,3));e.drop(1);assert.equal(J(b.ev(0,3)),w0);assert.equal(e.loaded(),1);im(e).fill(255);e.save_open(1);console.log('saved:',e.song_save(0),e.songs_full()+'% of the room')}
console.log('bars OK');

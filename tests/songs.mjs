import assert from'node:assert';import{boot,V,P,TUNES}from'./lib.mjs';
// the songs: kept, packed, and back the same
const img=(e)=>new Uint8Array(e.memory.buffer,e.save_buf(),3840),raw=e=>[...new Uint8Array(e.memory.buffer,e.song(),e.song_size())],fresh=()=>{const b=boot();img(b.e).fill(255);assert.equal(b.e.save_open(1),0);return b};
const lines=b=>[0,1,2,3,4,5,6,7].map(i=>b.str(b.e.song_line(i)));
// what is played in a section that was removed is not kept: compare after one round
const same=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
{const b=fresh(),{e}=b;let i=0;for(const[n,t]of Object.entries(TUNES)){if(i)assert.equal(e.song_load(i),0,'an empty place: a new song');b.play(P.L,t);if(i&1)b.play(P.B,[[33,8],[33,8],[29,8],[31,8]]);if(i===2)b.play(P.H,[[[57,60,64],16],[[53,57,60],16],[[48,52,55],16],[[55,59,62],16]]);e.shape(i);e.set(V.PART,0,1+i%4);e.set(V.SOUND,0,5+i);e.set(V.TONE,0,-7*i);e.set(V.BPM,0,90+i*9);assert.equal(e.song_save(-1),1);assert.equal(e.save_wants(),1);e.save_done(1);i++}
 console.log(lines(b).join(' | '),e.songs_full()+'% full');assert(e.songs_full()<60);
 const c=boot();img(c.e).set(img(e));assert.equal(c.e.save_open(1),1);assert(same(raw(c.e),raw(e)),'the last one open is back, byte for byte');for(let s=0;s<6;s++){e.song_load(s);c.e.song_load(s);assert(same(raw(c.e),raw(e)));for(let p=0;p<5;p++)assert(same(b.ev(0,p),c.ev(0,p)))}
 assert.equal(e.song_clear(2),1);assert.equal(b.str(e.song_line(2)),'');assert.equal(e.song_load(3),1);const id=()=>[raw(e).at(-114),e.get(V.BPM,0),e.get(V.NCHAIN,0),JSON.stringify(b.ev(0,3))],at=id();assert.equal(e.song_load(4),1);e.undo();assert(same(at,id()),'undo: the other song, in its own place');
 // damage of any kind: refused, or whole
 let r=3;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);for(let k=0;k<400;k++){const d=boot();img(d.e).set(img(e));img(d.e)[rnd(3000)]^=1<<rnd(8);assert.equal(d.e.save_open(1),0);assert.equal(d.e.song_save(-1),1,'it can save again')}
 // the packing itself, with the CRC made good: never a song out of range, never a crash
 const crc=p=>{let c=~0;for(let i=0;i<3840;i++){c^=i>=4&&i<8?0:p[i];for(let j=0;j<8;j++)c=c>>>1^(c&1?0xEDB88320:0)}return~c>>>0};let good=0;for(let k=0;k<3000;k++){const d=k%100?globalThis.dd:globalThis.dd=boot(),m=img(d.e);m.set(img(e));for(let j=0;j<1+rnd(4);j++)m[12+rnd(900)]=rnd(256);const c=crc(m);for(let j=0;j<4;j++)m[4+j]=c>>>8*j;good+=d.e.save_open(1);for(let i=0;i<8;i++)d.e.song_load(i);d.e.draw();d.e.go(1,1,0);for(const f of d.run(.05))for(const x of f)assert(Math.abs(x)<=1)}console.log('3000 damaged images with a good CRC: ok,',good,'still opened');assert(good>1000)}
// random songs, and full
{let r=11;const rnd=n=>(r=(r*1103515245+12345)&0x7fffffff,(r>>8)%n);const b=fresh(),{e}=b;let kept=0,no=0;for(let i=0;i<1500;i++){switch(rnd(9)){case 0:e.next(rnd(4));break;case 1:e.grow();break;case 2:e.shape(rnd(6));break;case 3:e.undo();break;case 4:e.set(rnd(40),rnd(5),rnd(130)-10);break;case 5:e.drop(rnd(4));break;default:{e.set(V.PART,0,rnd(5));if(rnd(2))e.set(V.CUR,0,rnd(4));e.keep(1<<rnd(4));const n=1+rnd(30);for(let k=0;k<n;k++)e.sample(+!k,k*(1+rnd(3)),1+rnd(8),40+rnd(50));e.add()}}
 const s=rnd(8);if(e.song_save(s)){kept++;const a=raw(e);const c=boot();img(c.e).set(img(e));assert.equal(c.e.save_open(1),1);const z=raw(c.e);
   // (a section that was removed, and a part's notes past its count, are not kept)
   c.e.song_save(s);for(let q=0;q<4;q++){c.e.set(V.CUR,0,q);e.set(V.CUR,0,q);assert.equal(c.e.get(V.USED,q),e.get(V.USED,q));if(e.get(V.USED,q))for(let p=0;p<5;p++)assert(same(b.ev(q,p),c.ev(q,p)),'the same music')}void a;void z}else{no++;e.song_clear(rnd(8))}}
 console.log('1500 random songs:',kept,'kept,',no,'did not fit; the rest untouched')}
// another program's data: only with a yes. Nowhere to save: it says so
{const b=boot(),{e}=b;const m=img(e);for(let i=0;i<3840;i++)m[i]=i*7+1;assert.equal(e.save_open(1),0);b.play(P.L,TUNES.riff);assert.equal(e.song_save(-1),2);assert.equal(img(e)[9],64);assert.equal(e.song_save(-1),1);assert.equal(b.str(e.song_line(0)).slice(0,2),'Dm');const c=boot();c.e.save_open(0);assert.equal(c.e.song_save(-1),0)}
console.log('songs OK');

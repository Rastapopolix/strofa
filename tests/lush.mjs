import assert from'node:assert';import{boot,V,P,TUNES,SR}from'./lib.mjs';
// the pads' four soft, wide sounds (src/bank.c), and the LFO that turns the other one faster and slower
const NEW=['HARMO','BOWED','CHANT','SHO'],K=V.KNOB;
const heard=(b,s)=>{let k=0,m=0,d=0,step=0,la=0;for(const f of b.run(s))for(let j=0;j<512;j++){const x=f[j],y=f[512+j];assert(x===x&&y===y);k=Math.max(k,Math.abs(x),Math.abs(y));step=Math.max(step,Math.abs(x-la));la=x;m+=((x+y)/2)**2;d+=((x-y)/2)**2}return{k,m:Math.sqrt(m/(s*SR)),w:Math.sqrt(d/(m||1)),step}};
const pad=s=>{const b=boot(),{e}=b;e.set(V.PART,0,2);e.set(V.SOUND,0,s);return b};
// only the pads have them, after the nineteen
{const{e,str}=boot();assert.deepEqual([19,20,21,22].map(i=>str(e.sound_name(2,i))),NEW);for(const p of[1,3,4])assert.equal(str(e.sound_name(p,19)),'');e.set(V.PART,0,2);e.set(V.SOUND,0,99);assert.equal(e.get(V.SOUND,0),22);e.set(V.PART,0,3);e.set(V.SOUND,0,99);assert.equal(e.get(V.SOUND,0),18)}
// about as loud as WARM, wider, still there in mono, not past full, gone after the key
{const ch=b=>{for(const n of[55,60,64,67])b.e.down(n,96);b.run(1.5);return heard(b,4)},w=ch(pad(0));for(let s=19;s<23;s++){const b=pad(s),r=ch(b);console.log(NEW[s-19],'loud',(r.m/w.m).toFixed(2),'wide',r.w.toFixed(2),'(WARM '+w.w.toFixed(2)+')');assert(r.m>w.m*.6&&r.m<w.m*1.5,'as loud as WARM');assert(r.w>w.w&&r.w<1.1,'wide, and there in mono');assert(r.k<.9);for(const n of[55,60,64,67])b.e.up(n);b.run(12);assert(heard(b,1).k<.003,'it ends')}}
// from one to another as it sounds: no click
{for(let s=19;s<23;s++){const b=pad(s),{e}=b;for(const n of[55,60,64,67])e.down(n,96);b.run(2);const a=heard(b,1).step;e.set(V.SOUND,0,s===22?19:s+1);const r=heard(b,1).step,c=heard(b,1).step;assert(r<Math.max(a,c)*2+.02,`${NEW[s-19]} on: ${r} after ${a}, ${c}`)}}
// kept in a song
{const b=pad(22),{e}=b;new Uint8Array(e.memory.buffer,e.save_buf(),3840).fill(255);e.save_open(1);b.play(P.L,TUNES.riff);e.set(V.PART,0,2);e.set(K,12,10);e.set(V.SOUND,0,22);assert.equal(e.song_save(0),1);e.set(V.SOUND,0,0);e.set(K,12,0);e.song_load(0);e.set(V.PART,0,2);assert.deepEqual([e.get(V.SOUND,0),e.get(K,12)],[22,10])}
// SPEED: LFO 1 swings the pan on a square, LFO 2 makes it fast, then slow; at no depth, or aimed at each other, as without it
{const turns=(to2,dep,to1=6)=>{const b=pad(0),{e}=b;e.set(V.BPM,0,120);e.set(K,8,to1);e.set(K,9,13);e.set(K,10,100);e.set(K,11,4);e.set(K,12,to2);e.set(K,13,-2);e.set(K,14,dep);e.set(K,15,4);e.down(60,100);b.run(.5);const n=[];let side=0,c=0;for(const f of b.run(24)){let l=0,r=0;for(let j=0;j<512;j++){l+=f[j]**2;r+=f[512+j]**2}const s=l>r*2?1:r>l*2?-1:side;if(s!==side)c++;side=s;n.push(c)}return n};
 const off=turns(0,100),none=turns(10,-25),up=turns(10,60),per=n=>{const q=n.length/8|0;let hi=0,lo=1e9;for(let i=0;i+q<n.length;i+=q){hi=Math.max(hi,n[i+q]-n[i]);lo=Math.min(lo,n[i+q]-n[i])}return[lo,hi]};
 assert.deepEqual(none,off,'no depth: as without');const o=per(off),u=per(up);console.log('turns in 3 s: without',o,'with SPEED',u);assert(u[1]>o[1]*1.7&&u[0]<o[0]*.7,'faster, and slower');turns(10,100,10)}
console.log('lush OK');

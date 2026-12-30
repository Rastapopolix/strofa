import assert from'node:assert';import{boot,V,P,TUNES,SR,nm}from'./lib.mjs';
// tracks: the chords go round, the parts come and go in layers, a build builds and stops for a breath, a drop drops
const HOW={W:0,BEATS:3,GROOVE:4,RIDE:5,BREAK:6,BUILD:7,DROP:8,OUT:9},NAMES=['layers','club','drops'];
const cs=(b,s)=>b.chords(s).split(' ');
for(const[n,t]of Object.entries(TUNES))for(const L of[1,2,4]){const b=boot(),{e}=b;b.play(P.L,t);while(e.grow());e.set(V.LOOP,0,L);const c=cs(b,0);c.forEach((x,i)=>assert.equal(x,c[i%L]));const m=b.ev(0,3).filter(x=>x.mine);assert(m.length);
 e.next(2);assert.deepEqual(cs(b,1).slice(0,2),c.slice(0,2),'the lift keeps the loop');e.set(V.CUR,0,1);e.rechord();const d=cs(b,1);d.forEach((x,i)=>assert.equal(x,d[i%L]));if(L===4)console.log(n.padEnd(8),c.slice(0,4).join(' '),'| other:',d.slice(0,4).join(' '));e.set(V.LOOP,0,0);e.undo()}
// played chords decide the loop
{const b=boot(),{e}=b;b.play(P.H,[[[57,60,64],16],[[53,57,60],16],[[48,52,55],16],[[55,59,62],16]]);e.set(V.LOOP,0,4);assert.equal(b.chords(0),'Am F C G')}
const lev=f=>{let q=0,n=0,pk=0;for(const a of f)for(const x of a){q+=x*x;n++;pk=Math.max(pk,Math.abs(x))}return[Math.sqrt(q/n),pk]};
for(let k=0;k<3;k++){const b=boot(),{e}=b;b.play(P.L,TUNES.minor);e.set(V.BPM,0,126);const u=e.undos_left();const N=e.shape(3+k);assert.equal(e.undos_left(),u+1,'one step of undo');assert.equal(N,e.get(V.NCHAIN,0));assert(N<=16);let hist=[],bars=0;e.go(1,1,0);
 for(let i=0;i<N;i++){assert.equal(e.get(V.ITEM,0),i,`${NAMES[k]} item ${i}`);const nb=e.get(V.BARS,e.get(V.CHAIN,i));bars+=nb;const s=b.spb()*16*nb,a=lev(b.run(s/2)),z=lev(b.run(s/2-(i===0?.02:0)));assert(a[1]<=1&&z[1]<=1);hist.push([Object.keys(HOW)[Object.values(HOW).indexOf(e.get(V.HOW,i))]??'?',a[0],z[0]]);b.run(.012)}
 b.run(.3);assert.equal(e.get(V.RUN,0),0,'it ends');const by=h=>hist.filter(x=>x[0]===h).map(x=>(x[1]+x[2])/2),mean=a=>a.reduce((x,y)=>x+y,0)/a.length;console.log(NAMES[k],bars,'bars',(bars*240/126)|0,'s:',hist.map(x=>x[0].toLowerCase()+' '+x[1].toFixed(2)+'>'+x[2].toFixed(2)).join(', '));
 assert(mean(by('DROP'))>mean(by('BREAK'))*1.3,'a drop is louder than a break');b.run(9);assert(lev(b.run(1))[1]<.003,'silent after')}
// the house bank under CLUB has its kick on the beat
{const b=boot(),{e}=b;b.play(P.L,TUNES.riff);e.shape(4);const kick=b.ev(0,0).filter(x=>x.n===36&&x.at<16).map(x=>x.at);console.log('club kick',kick.join(' '));for(const a of[0,4,8,12])assert(kick.includes(a))}
// what you played stays yours through all of it; a song shape puts the chords back to going home; an older song, without the new last byte, still opens
{const b=boot(),{e}=b;b.play(P.L,TUNES.riff);const m=b.ev(0,3).filter(x=>x.mine&&x.at<32);e.shape(4);for(const x of m)assert(b.ev(0,3).some(y=>y.at===x.at&&y.n===x.n&&y.mine));assert.equal(e.get(V.LOOP,0),4);e.shape(1);assert.equal(e.get(V.LOOP,0),0);const im=()=>new Uint8Array(e.memory.buffer,e.song(),e.song_size()).slice(),x0=im();e.set(V.LOOP,0,1);const z=e.song()+im().findIndex((y,i)=>y!==x0[i]);new Uint8Array(e.memory.buffer)[z]=3;assert.equal(e.loaded(),0,'a loop of three is no song of ours')}
console.log('tracks OK');

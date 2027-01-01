// the power-on: 2.3 s, by day as by night; the five lanes come in as they are; any touch ends it, and is heard; and the mark is on ABOUT, dot for dot
import assert from'node:assert';import{boot,V,TUNES}from'./lib.mjs';
const px=(e,dt=.04)=>new Uint8Array(e.memory.buffer,e.panel(dt),14400).slice(),same=(a,b)=>a.every((x,i)=>x===b[i]);
for(const d of[0,1])for(const played of[0,1]){const b=boot(),{e}=b;e.set_day(d);if(played)b.play(3,TUNES.riff);e.go(0,0,0);e.panel(3);const home=px(e,0);e.boot_at(0);let n=0,p=px(e);const dots=[];while(!same(p,home)){dots.push(p.reduce((s,x)=>s+!!x,0));assert(p.every(x=>x<32));p=px(e);assert(++n<70,'it ends')}assert(n>=54&&n<=58,`${n} frames of .04 s`);assert(dots[30]>900)}
for(const t of[e=>e.key_(9,1),e=>e.btn(5,1),e=>e.enc(1,1)]){const{e}=boot();e.panel(3);e.boot_at(500);const a=px(e);t(e);const p=px(e);assert(!same(a,p));e.boot_at(9999);assert(same(p,px(e)),'a touch ends it')}
{const{e}=boot();e.boot_at(500);e.go(1,0,0);e.panel(.03);e.go(0,0,0);const a=px(e);e.boot_at(9999);assert(same(a,px(e)),'a clock that starts it ends it too')}
const{e}=boot();e.btn(6,1);e.panel(.5);e.btn(6,0);for(let i=0;i<14;i++)e.enc(3,1);e.btn(13,1);e.btn(13,0);assert.equal(e.page_now(),300);e.panel(.03);assert.equal(e.lint(),0);assert.equal(e.card_fits(0),1);e.enc(3,1);assert.equal(e.page_now(),400);assert.equal(e.card_fits(0),1);{const m=boot().e;m.page_to(37);m.panel(.03);assert.equal(m.lint(),0,'MONITOR')}
const m=px(e);assert.deepEqual([...new Set(m)].sort((a,b)=>a-b),[0,3,6,11]);e.enc(0,-1);assert.equal(e.page_now(),300);e.enc(0,1);e.btn(12,1);e.btn(12,0);assert.equal(e.page_now(),100,'OCT-: back');
console.log('boot: ok');

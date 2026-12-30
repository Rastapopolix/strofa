// every page, every value of every knob, every part, night and day and every colour: no word leaves the screen or touches another; every help card fits; and only Tessera's colours
import fs from'fs';import assert from'node:assert';import{boot,V,TUNES}from'./lib.mjs';
const PAGES=19,NAME='HOME MAP KEY NEW SOUND ANSWER SONGS MIDI TUNING FILTER ENV LFO1 LFO2 SENDS ECHO VERB MIX FEEL LAND'.split(' ');
const b=boot(),{e}=b;b.play(3,TUNES.riff);while(e.grow());let n=0;const bad=new Set,look=w=>{e.panel(.03);n++;const l=e.lint();if(l)bad.add(w+': '+l)};
for(const p of[0,1,2,3,4]){e.set(V.PART,0,p);for(let g=0;g<PAGES;g++){if((g===1&&p)||(g===10&&!p))continue;e.page_to(g);e.panel(3);look(NAME[g]+' '+p);for(let k=3;k<7;k++){for(let i=0;i<24;i++)e.enc(k,-9);for(let i=0;i<48;i++){e.enc(k,i<30?1:7);look(`${NAME[g]} part ${p} knob ${k-2}`)}e.panel(3)}}}
e.page_to(0);e.panel(3);e.btn(6,1);e.panel(.5);e.btn(6,0);for(let r=0;r<11;r++){for(let i=0;i<14;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);assert.equal(e.row_now(),r);look('row '+r);if(r<9)for(let i=0;i<70;i++){e.enc(4,i<35?-1:1);look('row '+r)}}
for(const r of[9,10]){for(let i=0;i<14;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);e.btn(13,1);e.btn(13,0);look('in '+r);if(r===9)for(let k=3;k<7;k++)for(let i=0;i<220;i++){e.enc(k,k===3&&i>110?-1:1);look('faders')}for(let id=0;id<24;id++)if(!e.card_fits(id)||e.lint())bad.add('card '+r+' '+id);e.btn(12,1);e.btn(12,0)}
for(let r=0;r<11;r++){for(let i=0;i<14;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);if(!e.card_fits(0)||e.lint())bad.add('card row '+r)}e.btn(6,1);e.btn(6,0);
for(const p of[0,3]){e.set(V.PART,0,p);for(let g=0;g<PAGES;g++){e.page_to(g);for(let id=0;id<24;id++)if(!e.card_fits(id)||e.lint())bad.add(`card ${NAME[g]} ${id}`)}}if(!e.ask_fits()||e.lint())bad.add('ask');
assert.deepEqual([...bad],[]);
const T=[[240,240,240],[96,255,128],[255,208,32],[136,192,255],[255,112,100],[255,144,40],[255,176,216],[255,88,176],[192,150,255],[64,224,208],[0,230,255],[255,90,230],[180,255,0],[255,140,0]].join('|'),L=[[34,34,34],[100,60,8],[16,84,34],[30,50,140],[140,16,46],[100,40,130],[0,80,84],[0,0,0]].join('|');
for(const d of[0,1])for(let l=0;l<13;l++){e.set_day(d);e.set_look(l);const c=new Uint8Array(e.memory.buffer,e.colours(),96),at=i=>[...c.slice(3*i,3*i+3)].join();assert.equal(at(0),d?'236,232,220':'0,0,0');for(let i=l<4?1:6;i<7;i++)assert((d?L:T).split('|').includes(at(i)),`look ${l} day ${d} ink ${i}: ${at(i)}`);if(l<4)assert.equal(new Set([1,2,3,4,5].map(at)).size,5,'five parts, five colours')
 const lum=i=>[0,1,2].reduce((s,k)=>{const v=c[3*i+k]/255;return s+[.2126,.7152,.0722][k]*(v<=.03928?v/12.92:((v+.055)/1.055)**2.4)},0),con=i=>{const a=lum(i),z=lum(0);return(Math.max(a,z)+.05)/(Math.min(a,z)+.05)};assert(con(22)>=4.5&&con(6)>=7,`a label is readable: ${l} ${d} ${con(22)}`)}
// kept with the songs, and an older file has none
{const im=x=>new Uint8Array(x.memory.buffer,x.save_buf(),3840);im(e).fill(255);e.save_open(1);e.set_look(2);e.set_day(1);assert.equal(e.song_save(0),1);const c=boot().e;im(c).set(im(e));c.save_open(1);assert.deepEqual([c.look_now(),c.is_day()],[2,1])}
console.log('ui:',n,'screens, every card: ok');

// every page, every value of every knob, every part, night and day and every colour: no word leaves the screen or touches another; every help card fits; and only Tessera's colours
import fs from'fs';import assert from'node:assert';import{boot,V,TUNES}from'./lib.mjs';
const PAGES=45,NAME='HOME MAP KEY NEW SOUND ANSWER SONGS MIDI TUNING FILTER ENV LFO1 LFO2 SENDS ECHO VERB MIX FEEL LAND LAY1 LAY2 LAY3 LAYS BARS PART CHORDS SECT ORDER PERF HEAR MIXER SCALE RHYME DEVICES LANES MIDIIN CROW MONITOR PLACE GEAR BUILD PROG RIFF KIT FILL'.split(' ');
const b=boot(),{e}=b;b.play(3,TUNES.riff);while(e.grow());e.shape(4);e.shape(1);e.next(1);e.set(V.CUR,0,0);let n=0;const bad=new Set,look=w=>{e.panel(.03);n++;const l=e.lint();if(l)bad.add(w+': '+l);if(e.boxes_bad())bad.add(w+': a box too tight')};
for(const p of[0,1,2,3,4]){e.set(V.PART,0,p);for(let g=0;g<PAGES;g++){if(((g===1||(g>18&&g<23)||g>42)&&p)||((g===10||g===42)&&!p))continue;e.page_to(g);e.panel(3);look(NAME[g]+' '+p);const sc=e.get(V.SCALE,0);for(let k=3;k<7;k++){for(let i=0;i<24;i++)e.enc(k,-9);for(let i=0;i<48;i++){e.enc(k,i<30?1:7);look(`${NAME[g]} part ${p} knob ${k-2}`)}e.panel(3)}if(g===31)e.set(V.SCALE,0,sc)}}
// PART's pages: each bar, all of them, each part and all five
for(const g of[23,24,38]){e.page_to(g);const sel=d=>{e.btn(7,1);e.enc(0,d);e.btn(7,0)};for(let i=0;i<9;i++)sel(-1);for(let q=0;q<9;q++){for(let a=0;a<6;a++){look(`${NAME[g]} bar ${q} +${a}`);for(let k=3;k<7;k++)for(const d of[1,1,1,-1,-1,-1,-1,-1,1,1]){e.enc(k,d);look(`${NAME[g]} bar ${q} +${a} knob ${k-2}`)}e.enc(1,1)}sel(1)}}
// NOTE, on GEAR and in MIDI OUT's list, and its card
for(let p=0;p<5;p++){e.set(V.PART,0,p);for(const o of[4,5])for(let h=0;h<4;h++)for(const q of[0,2]){e.set(V.PLAYS,p,o);e.set(V.NOTE,p,h);e.set(V.PLAYS,(p+1)%5,5);e.set(V.NOTE,(p+1)%5,q);for(const g of[39,7]){e.page_to(g);e.panel(3);look(`note ${p} ${o} ${h} ${q}`);if(!e.card_fits(4)||e.lint())bad.add('card NOTE')}}e.set(V.PLAYS,p,0);e.set(V.PLAYS,(p+1)%5,0);e.set(V.NOTE,p,0);e.set(V.NOTE,(p+1)%5,0)}
// GEAR: every part, every gear, wherever the part plays
for(let p=0;p<5;p++){e.set(V.PART,0,p);const was=e.get(V.PLAYS,p);for(let o=0;o<6;o++)for(let k=0;k<7;k++){e.set(V.PLAYS,p,o);e.set(V.GEAR,p,k);e.page_to(39);e.panel(3);look(`gear ${k} part ${p} plays ${o}`);e.enc(3,0);e.panel(3)}e.set(V.GEAR,p,0);e.set(V.PLAYS,p,was)}
// HOME in every key and scale: its name, and the chords, the last bar's too; still, and as it plays
{const k=e.get(V.KEY,0),s=e.get(V.SCALE,0),o=e.get(V.OWNKEY,0);e.page_to(0);for(const a of[0,1]){if(a)e.go(1,0,0);for(let i=0;i<12;i++)for(let j=0;j<40;j++){e.set(V.KEY,0,i);e.set(V.SCALE,0,j);e.panel(.03);n++;if(e.lint()&1)bad.add(`home key ${i} scale ${j} ${a}: off the screen`)}}e.go(0,0,0);e.set(V.KEY,0,k);e.set(V.SCALE,0,s);e.set(V.OWNKEY,0,o)}
// MIXER with SAVE held: the counter
e.page_to(30);e.panel(3);e.btn(7,1);for(let i=0;i<60;i++){e.enc(6,i<30?-9:9);look('mixer, SAVE')}e.btn(7,0);
// PERFORM: every key, and what it says
e.page_to(28);e.panel(3);for(let k=0;k<27;k++){e.key_(k,1);look('perform key '+k);e.key_(k,0);look('perform key '+k)}e.set(V.PF,0,0);
// PROGRESSION: every root and type in every key and a few scales, on and off, still and as it goes
{const k=e.get(V.KEY,0),s=e.get(V.SCALE,0),l=e.get(V.LOOP,0);e.page_to(41);for(const sc of[0,1,5,12,20,31])for(let key=0;key<12;key++){e.set(V.KEY,0,key);e.set(V.SCALE,0,sc);for(let t=0;t<6;t++){for(let i=0;i<8;i++)e.set(V.PROG,i,i|t<<4|(1+i)<<8);if(t===3)e.go(1,0,0);look(`prog ${key} ${sc} ${t}`);if(t===4)e.go(0,0,0)}}e.set(V.LOOP,0,4);look('prog off');while(e.get(V.PROG,24)>1)e.set(V.PROG,1,-1);e.panel(3);look('prog one');e.set(V.LOOP,0,l>4?0:l);e.set(V.KEY,0,k);e.set(V.SCALE,0,s)}
// BUILD: every length with every part out, and PERFORM's foot while it goes
for(let m=0;m<32;m++){e.set(V.PF,0,0);e.page_to(28);for(let p=0;p<5;p++)if(m>>p&1)e.key_([0,2,4,6,7][p],1),e.key_([0,2,4,6,7][p],0);e.page_to(40);for(let l=0;l<5;l++){e.set(V.LB,0,l);look(`build ${m} ${4<<l}`)}e.page_to(28);e.key_(15,1);e.key_(15,0)}
e.go(1,0,0);e.set(V.LB,0,4);e.key_(17,1);e.key_(17,0);e.panel(3);for(let i=0;i<300;i++){b.run(.5);look('a build goes')}assert.equal(e.get(V.LB,4),0);e.go(0,0,0);
e.page_to(0);e.panel(3);e.btn(6,1);e.panel(.5);e.btn(6,0);for(let r=0;r<14;r++){for(let i=0;i<18;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);assert.equal(e.row_now(),r);look('row '+r);if(r&&r<12)for(let i=0;i<70;i++){e.enc(4,i<35?-1:1);look('row '+r)}}
for(const r of[12,13]){for(let i=0;i<16;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);e.btn(13,1);e.btn(13,0);look('in '+r);if(r===12)for(let k=3;k<7;k++)for(let i=0;i<220;i++){e.enc(k,k===3&&i>110?-1:1);look('faders')}for(let id=0;id<24;id++)if(!e.card_fits(id)||e.lint())bad.add('card '+r+' '+id);e.btn(12,1);e.btn(12,0)}
for(let r=0;r<14;r++){for(let i=0;i<16;i++)e.enc(3,-1);for(let i=0;i<r;i++)e.enc(3,1);if(!e.card_fits(0)||e.lint())bad.add('card row '+r)}e.btn(6,1);e.btn(6,0);
for(const p of[0,3]){e.set(V.PART,0,p);for(let g=0;g<PAGES;g++){e.page_to(g);for(let id=0;id<24;id++)if(!e.card_fits(id)||e.lint())bad.add(`card ${NAME[g]} ${id}`)}}if(!e.ask_fits()||e.lint())bad.add('ask');
assert.deepEqual([...bad],[]);
const T=[[240,240,240],[96,255,128],[255,208,32],[136,192,255],[255,112,100],[255,144,40],[255,176,216],[255,88,176],[192,150,255],[64,224,208],[0,230,255],[255,90,230],[180,255,0],[255,140,0]].join('|'),L=[[34,34,34],[100,60,8],[16,84,34],[30,50,140],[140,16,46],[100,40,130],[0,80,84],[0,0,0]].join('|');
for(const d of[0,1])for(let l=0;l<13;l++){e.set_day(d);e.set_look(l);const c=new Uint8Array(e.memory.buffer,e.colours(),96),at=i=>[...c.slice(3*i,3*i+3)].join();assert.equal(at(0),d?'236,232,220':'0,0,0');for(let i=l<4?1:6;i<7;i++)assert((d?L:T).split('|').includes(at(i)),`look ${l} day ${d} ink ${i}: ${at(i)}`);if(l<4)assert.equal(new Set([1,2,3,4,5].map(at)).size,5,'five parts, five colours')
 const lum=i=>[0,1,2].reduce((s,k)=>{const v=c[3*i+k]/255;return s+[.2126,.7152,.0722][k]*(v<=.03928?v/12.92:((v+.055)/1.055)**2.4)},0),con=i=>{const a=lum(i),z=lum(0);return(Math.max(a,z)+.05)/(Math.min(a,z)+.05)};assert(con(22)>=4.5&&con(6)>=7,`a label is readable: ${l} ${d} ${con(22)}`)}
// kept with the songs, and an older file has none
{const im=x=>new Uint8Array(x.memory.buffer,x.save_buf(),3840);im(e).fill(255);e.save_open(1);e.set_look(2);e.set_day(1);assert.equal(e.song_save(0),1);const c=boot().e;im(c).set(im(e));c.save_open(1);assert.deepEqual([c.look_now(),c.is_day()],[2,1])}
console.log('ui:',n,'screens, every card: ok');

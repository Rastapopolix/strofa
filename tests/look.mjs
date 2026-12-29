import{boot,V,P,TUNES,nm}from'./lib.mjs';
for(const[k,t]of Object.entries(TUNES)){const b=boot(),{e}=b;const n=b.play(P.L,t);console.log(`\n== ${k}: kept ${n}, key ${b.str(e.key_name())} scale ${e.get(V.SCALE,0)} bars ${e.get(V.BARS,0)} chords ${b.chords(0)}`);
 while(e.get(V.BARS,0)<8&&e.grow());console.log('8 bars:',b.chords(0));
 const L=b.ev(0,3);for(let u=0;u<8;u+=2)console.log('  ',u,L.filter(x=>x.at>>4>=u&&x.at>>4<u+2).map(x=>nm(x.n)+(x.mine?'':"'")+x.len).join(' '));
 console.log('   bass',b.ev(0,1).filter(x=>x.at<48).map(x=>nm(x.n)).join(' '));console.log('   pads',b.ev(0,2).filter(x=>x.at<64).map(x=>nm(x.n)+(x.at%16?'.':'')).join(' '));console.log('   cntr',b.ev(0,4).filter(x=>x.at<64).map(x=>x.at+':'+nm(x.n)).join(' '));
 for(const[kn,name]of[[1,'contrast'],[2,'lift'],[3,'break']]){const s=e.next(kn);const q=b.ev(s,3);console.log('  '+name,b.chords(s),'|',q.filter(x=>x.at<48).map(x=>nm(x.n)+'/'+x.len).join(' '))}}

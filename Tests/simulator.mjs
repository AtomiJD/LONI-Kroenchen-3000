// Prüft den Sprachkern aus LONI-Pico.html. Aufruf im Projektordner: node Tests/simulator.mjs [Bildordner]
import fs from 'node:fs'; import vm from 'node:vm'; import zlib from 'node:zlib'; import path from 'node:path';
const root=path.resolve(import.meta.dirname,'..'), read=f=>fs.readFileSync(path.resolve(root,f),'utf8').replace(/\r\n/g,'\n');
const html=read(process.env.LONI_HTML||'LONI-Pico.html');
const block=id=>{const m=html.match(new RegExp('<script id="'+id+'"[^>]*>\\n([\\s\\S]*?)</script>'));if(!m)throw new Error('Block '+id+' fehlt');return m[1]};
const L=vm.runInNewContext(block('kern')+'\n;({interpret,compile,parseSource,split,Picture,makeRandom,PALETTE,W,H,FIELD})');
let bad=0,count=0;
const check=(ok,name,info='')=>{count++;if(!ok){bad++;console.log('FEHLER',name,info)}};
const board=(seed=1)=>({led:false,out:false,pressed:false,edges:0,picture:new L.Picture(),field:new Int32Array(L.FIELD),
  held:()=>false,tapped:()=>false,now:()=>1234,random:L.makeRandom(seed),note(){}});
function run(code,io=board(),max=5000){
  const g=L.interpret(code,io);
  for(let k=0;k<max;k++){const r=g.next();if(r.done)return r.value}
  throw new Error('läuft zu lange');
}
for(const line of read('Tests/sprache.txt').split('\n')){
  if(!line||line[0]==='#')continue;
  const [name,code,want]=line.split(' | '); let got;
  try{got='= '+run(code.replace(/ /g,'')).replace(/\n/g,'\\n')}catch(e){got='! '+(e.ip===undefined?e.message:e.ip+1)}
  check(got===want,name,`erwartet ${want}, bekommen ${got}`);
}
// Die 15 Beispiele: Code wie in der Firmware, Ausgabe wie in Beispiele.md
const md=read('Beispiele.md'), codes=[...read('LoniPico/Beispiele.h').matchAll(/", "([LONI]+)"/g)].map(m=>m[1]);
check(codes.length===15,'15 Beispiele gefunden',codes.length);
codes.forEach((code,i)=>{
  const nr=String(i+1).padStart(2,'0'), part=md.split('\n## ').find(p=>p.startsWith(nr+' -')).split('```');
  let want=part[3].replace(/^text\n/,''); if(i===14)want=want.replace('3','0');
  const got=run(code); check(got.replace(/\n?$/,'\n')===want,'Beispiel '+nr,JSON.stringify(got));
  check(L.parseSource(part[1].replace(/^text\n/,'')).code===code,'Beispiel '+nr+' aus Beispiele.md eingelesen');
  check(html.includes('"'+code+'"'),'Beispiel '+nr+' steht im Simulator');
});
// Quelltext
check(L.parseSource('; LLL\nLLN LLI   LOL ist Kommentar\nOOLONLIII').code==='LLNLLIOOLONLIII','Kommentare');
for(const t of ['LLN LL','lln','LLN zwei','LLX   x','nur Text']){let e;try{L.parseSource(t)}catch(x){e=x}check(e&&e.line===0,'Quelltextfehler '+t)}
// Grafik
{
  const io=board(), p=io.picture, at=(x,y)=>p.px[y*320+x], c=s=>L.parseSource(s).code;
  run(c('LLN ONI ONI NOO LLL LOL OOO LLL LNN LNN ONI ONI ILO III'),io);
  check(at(0,0)===2&&at(5,9)===2&&at(6,0)===0&&at(0,10)===0,'Rechteck wird links abgeschnitten');
  const q=board(); run(c('ONI ONI NIL LLL LNL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLL LLO LLN ONI ONI INO LLL LNN LNN ONI ONI ILN III'),q);
  const px=[...q.picture.px].map((v,i)=>v?i:-1).filter(i=>i>=0);
  check(px.join()===[10*320+10,10*320+11,11*320+10,11*320+11,24*320+24,24*320+25,25*320+24,25*320+25].join(),'Muster mit Zoom 2',px.join());
}
// Pong
const pong=read('Spiele/Pong.loni'), src=L.parseSource(pong);
check(block('pong').trim()===pong.trim(),'Pong im Simulator ist gleich Spiele/Pong.loni');
console.log('Pong:',src.code.length/3,'Wörter');
function png(p){
  const crcT=[...Array(256)].map((_,n)=>{for(let k=0;k<8;k++)n=n&1?0xedb88320^(n>>>1):n>>>1;return n>>>0});
  const chunk=(t,d)=>{const b=Buffer.concat([Buffer.from(t),d]);let c=~0>>>0;for(const x of b)c=(crcT[(c^x)&255]^(c>>>8))>>>0;
    const l=Buffer.alloc(4),e=Buffer.alloc(4);l.writeUInt32BE(d.length);e.writeUInt32BE(~c>>>0);return Buffer.concat([l,b,e])};
  const h=Buffer.alloc(13);h.writeUInt32BE(320,0);h.writeUInt32BE(240,4);h[8]=8;h[9]=3;
  const raw=Buffer.alloc(240*321);for(let y=0;y<240;y++)raw.set(p.px.subarray(y*320,y*320+320),y*321+1);
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',h),chunk('PLTE',Buffer.from(L.PALETTE.map(c=>c.slice(1)).join(''),'hex')),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
}
function play(name,{players,player,seed,frames,shots=[]}){
  const io=board(seed); let f=0, first=true, held=[0,0,0,0];
  io.held=n=>held[n]; io.tapped=n=>first&&f>2&&n===players-1&&!(first=false);
  const g=L.interpret(src.code,io), out=process.argv[2];
  for(;f<frames;f++){
    const r=g.next();
    if(out&&(shots.includes(f)||r.done))fs.writeFileSync(path.join(out,`${name}-${r.done?'ende':f}.png`),png(io.picture));
    if(r.done){const g=[...io.picture.px].map((c,i)=>c===3?i%320:-1);return {f,done:true,left:Math.max(...g)<245?5:0}}
    // Ball und Schläger aus dem Bild ablesen: Ball Weiß unter der Kopfzeile, links Pink, rechts Himmelblau
    const px=io.picture.px, find=c=>{const i=px.indexOf(c,24*320);return i<0?null:{x:i%320,y:i/320|0}};
    held=player(find(1),find(2),find(6),f);
  }
  return {f,done:false};
}
const chase=(b,s)=>b&&s?[Number(b.y+4<s.y+16),Number(b.y+4>s.y+28)]:[0,0];
// Ein Spieler, der mit der Kante trifft, spielt steile Bälle und muss den Computer schlagen können.
const edge=(b,s)=>b&&s?[Number(b.y+4<s.y+4),Number(b.y+4>s.y+12)]:[0,0];
const a=play('gegen-computer',{players:1,seed:7,frames:20000,shots:[1,60,400],player:(b,l)=>[...edge(b,l),0,0]});
check(a.done&&a.left===5,'Pong: ein guter Spieler schlägt den Computer',JSON.stringify(a)); console.log('Pong, guter Spieler gegen Computer:',JSON.stringify(a));
const b=play('ohne-spieler',{players:1,seed:3,frames:20000,player:()=>[0,0,0,0]});
check(b.done,'Pong ohne Gegenwehr endet',JSON.stringify(b)); console.log('Pong, niemand spielt links: Ende nach',b.f,'Bildern');
const d=play('zu-zweit',{players:2,seed:5,frames:900,shots:[300],player:(b,l,r)=>[...chase(b,l),...chase(b,r)]});
check(d.f>300,'Pong zu zweit läuft',JSON.stringify(d));
// Space Invaders mit einem Spieler, der zielt und Bomben ausweicht. Er liest nur Bild und Feld.
const inv=read('Spiele/Invaders.loni'), invCode=L.parseSource(inv).code;
check(block('invaders').trim()===inv.trim(),'Invaders im Simulator ist gleich Spiele/Invaders.loni');
console.log('Invaders:',invCode.length/3,'Wörter');
function invade(name,{seed,frames,plays,shots=[]}){
  const io=board(seed), out=process.argv[2], F=io.field; let first=true, held=[0,0,0,0], alive=0, waves=0, most=0, deaths=0, over=0, f=0;
  io.held=n=>held[n]; io.tapped=n=>first&&f>2&&n===3&&!(first=false);
  const g=L.interpret(invCode,io);
  for(;f<frames&&!over;f++){
    const r=g.next(); if(r.done)throw new Error('Invaders darf nicht enden');
    if(r.value.ms===1000)deaths++; if(r.value.ms===2000)over=f;
    if(r.value.steps>most)most=r.value.steps;
    if(out&&(shots.includes(f)||over))fs.writeFileSync(path.join(out,`${name}-${over?'ende':f}.png`),png(io.picture));
    let n=0;for(let i=0;i<55;i++)n+=F[i]; if(n===55&&alive<55)waves++; alive=n;
    if(!plays||first)continue;
    const px=io.picture.px; let ship=-1;for(let x=0;x<320&&ship<0;x++)if(px[222*320+x]===9)ship=x;
    if(ship<0)continue;
    const bomb=[60,62,64].map(i=>[F[i],F[i+1]]).filter(([x,y])=>y>130&&x>ship-10&&x<ship+24).sort((a,b)=>b[1]-a[1])[0];
    let goal=0,best=999;                                   // nächster Gegner von unten
    for(let y=205;y>16&&best===999;y--)for(let x=0;x<320;x++){const c=px[y*320+x];if((c===4||c===5||c===6)&&Math.abs(x-ship-8)<Math.abs(best)){best=x-ship-8}}
    goal=best===999?0:best;
    if(bomb)goal=bomb[0]+1>ship+8?(ship<8?30:-30):(ship>290?-30:30);
    held=[Number(goal<-3),Number(goal>3),0,1];
  }
  return {f,over,waves,deaths,most,rekord:F[511],alive};
}
{
  const idle=invade('invaders-ohne',{seed:2,frames:9000,plays:false,shots:[1]});
  check(idle.over>0,'Invaders ohne Gegenwehr endet',JSON.stringify(idle));
  const good=[1,2,3].map(seed=>invade('invaders-'+seed,{seed,frames:9000,plays:true,shots:[200,700]}));
  check(good.some(g=>g.waves>=2),'Invaders: eine Welle ist zu schaffen',JSON.stringify(good));
  check(good.filter(g=>g.over).every(g=>g.rekord>0&&g.rekord%10===0),'Invaders: Rekord wird gespeichert',JSON.stringify(good));
  console.log('Invaders ohne Spieler:',JSON.stringify(idle));good.forEach(g=>console.log('Invaders mit Spieler:',JSON.stringify(g)));
}
console.log(`${count} Prüfungen, ${bad} Fehler`); process.exit(bad?1:0);

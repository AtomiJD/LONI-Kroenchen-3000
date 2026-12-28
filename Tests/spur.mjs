// Erzeugt Vergleichsdaten aus dem Simulator für die Firmware. Aufruf: node Tests/spur.mjs bilder|zufall
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path';
const root=path.resolve(import.meta.dirname,'..'), read=f=>fs.readFileSync(path.join(root,f),'utf8').replace(/\r\n/g,'\n');
const kern=read('LONI-Pico.html').match(/<script id="kern">\n([\s\S]*?)<\/script>/)[1];
const L=vm.runInNewContext(kern+'\n;({interpret,parseSource,Picture,makeRandom,FIELD,encode})');
const board=seed=>({led:false,out:false,pressed:false,edges:0,picture:new L.Picture(),field:new Int32Array(L.FIELD),
  held:()=>false,tapped:()=>false,now:()=>1234,random:L.makeRandom(seed),note(){}});
const hash=px=>{let h=2166136261;for(const b of px)h=Math.imul(h^b,16777619)>>>0;return h};
const out=[];
if(process.argv[2]==='bilder')for(const name of ['Pong','Invaders']){
  const code=L.parseSource(read(`Spiele/${name}.loni`)).code, io=board(5), rnd=L.makeRandom(99);
  let held=0,taps=0,frame=0;
  io.held=n=>held>>n&1; io.tapped=n=>{const t=taps>>n&1;taps&=~(1<<n);return t}; io.now=()=>frame*33;
  const g=L.interpret(code,io);
  out.push(name+' '+code);
  for(;frame<4000;frame++){
    const r=g.next(); if(r.done){out.push('ende '+frame+' '+hash(io.picture.px));break}
    if(frame%20===0||r.value.ms)out.push(frame+' '+(r.value.ms||0)+' '+(r.value.steps||0)+' '+hash(io.picture.px));
    if(rnd()%8===0){const next=rnd()>>>8&15;taps|=next&~held;held=next}
  }
  out.push('schluss');
}else{
  const rnd=L.makeRandom(4711), pick=a=>a[rnd()%a.length], w=n=>L.encode(n);
  const num=()=>w(rnd()%16), letter=()=>w(32+rnd()%4), ext=l=>'ONIONI'+w(32+l.charCodeAt(0)-97);
  const simple=[16,17,18,19,20,21,22,23,24,25,26,58,59].map(w);
  const block=d=>{let s='';for(let k=rnd()%7;k>=0;k--)s+=word(d);return s};
  function word(d){
    const r=rnd()%40;
    if(r<13)return num();
    if(r<21)return pick(simple);
    if(r===21)return letter(); if(r===22)return 'ONI'+letter();
    if(r===23)return 'ONI'+w(rnd()%4); if(r===24)return num()+'ONIONL'+w(rnd()%4);
    if(r===25)return 'ONIONO'+w(rnd()%10)+w(rnd()%10)+w(rnd()%10);
    if(r===26)return 'ONI'+pick([20,21,22,23].map(w));
    if(r===27)return num()+num()+ext('a'); if(r===28)return num()+ext('h');
    if(r===29)return 'ONI'+w(59)+letter();
    if(r===30)return pick(['ONIOII','ONIOIO','ONIONN','ONIOLL','ONIOLO','ONIOLI','LLOONIOIL']);
    if(r===31)return w(rnd()%64);                          // irgendein Wort, auch ungültige
    if(d>4)return num();
    if(r<35)return num()+'OIL'+block(d+1)+'OIO';
    if(r<37)return num()+'OIN'+block(d+1)+(rnd()%2?'OII'+block(d+1):'')+'OIO';
    return 'ONIOIN'+block(d+1)+num()+'ONIOII'+block(d+1)+'OIO';
  }
  // Die Originaldateien der Beispiele, Ausgabe aus dem Simulator. kern.cpp vergleicht sie auch mit pico/spiele.h.
  for(const f of fs.readdirSync(path.join(root,'Beispiele')).filter(f=>f.endsWith('.loni')).sort()){
    const code=L.parseSource(read('Beispiele/'+f)).code, g=L.interpret(code,board(1)); let r; do r=g.next(); while(!r.done);
    out.push(`Beispiel ${f.slice(0,2)} | ${code} | = ${r.value.replace(/\n/g,'\\n')}`);
  }
  for(let k=0;k<6000;k++){
    let code='';
    for(let j=0;j<4;j++)if(rnd()%3)code+='ONIINN'+w(32+j)+block(1)+'OIO';
    for(let j=rnd()%6;j>=0;j--)code+=num();
    code+=block(0)+block(0)+(rnd()%50?'III':'');
    const io=board(1); let got;
    try{const g=L.interpret(code,io);let r;do r=g.next();while(!r.done);got='= '+r.value.replace(/\n/g,'\\n')}
    catch(e){got='! '+(e.ip===undefined?'?':e.ip+1)}
    out.push(`Zufall ${k} | ${code} | ${got}`);
  }
}
process.stdout.write(out.join('\n')+'\n');

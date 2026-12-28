// Bedient LONI-Pico.html in einem unsichtbaren Chrome. Aufruf: node Tests/oberflaeche.mjs [Bildordner]
import {spawn} from 'node:child_process'; import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import {pathToFileURL} from 'node:url';
const shots=process.argv[2], url=pathToFileURL(path.resolve(import.meta.dirname,'../LONI-Pico.html')).href, prof=fs.mkdtempSync(path.join(os.tmpdir(),'loni-'));
const ch=spawn('C:/Program Files/Google/Chrome/Application/chrome.exe',['--headless=new','--remote-debugging-port=0','--user-data-dir='+prof,'--window-size=1000,1300','--no-first-run',url]);
const kill=setTimeout(()=>{console.log('TIMEOUT');ch.kill();process.exit(2)},55000);
const port=await new Promise(r=>{let s='';ch.stderr.on('data',d=>{s+=d;const m=s.match(/127\.0\.0\.1:(\d+)/);if(m)r(m[1])})});
let t;while(!t){t=(await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find(x=>x.type==='page'&&x.url.startsWith('file'))}
const ws=new WebSocket(t.webSocketDebuggerUrl);await new Promise(r=>ws.onopen=r);
let id=0;const wait={},errs=[];ws.onmessage=e=>{const m=JSON.parse(e.data);if(m.id)wait[m.id](m);else if(m.method==='Runtime.exceptionThrown')errs.push(m.params.exceptionDetails.exception?.description)};
const cmd=(method,params={})=>new Promise(r=>{wait[++id]=r;ws.send(JSON.stringify({id,method,params}))});
const ev=async x=>{const r=await cmd('Runtime.evaluate',{expression:x,returnByValue:true});if(r.result.exceptionDetails)console.log('EVAL',x,r.result.exceptionDetails.exception?.description);return r.result.result?.value};
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const down=k=>cmd('Input.dispatchKeyEvent',{type:'keyDown',key:k,text:k.length===1?k:undefined}), up=k=>cmd('Input.dispatchKeyEvent',{type:'keyUp',key:k});
const type=async s=>{for(const k of s){await down(k);await up(k)}};
const shot=async(n)=>{if(!shots)return;const r=await cmd('Page.captureScreenshot',{format:'png'});fs.writeFileSync(path.join(shots,n+".png"),Buffer.from(r.result.data,'base64'))};
const res=()=>ev("el('result').textContent"); let bad=0;const ok=(c,n,i='')=>{if(!c)bad++;console.log(c?'ok    ':'FEHLER',n,c?'':JSON.stringify(i))};
await cmd('Runtime.enable');await cmd('Page.enable');await sleep(500);
ok((await res()).includes('##Loni##'),'Start zeigt das Herz');
await type('iio');await type('LLNLLIOOLONLIII');ok(await res()==='5','2 + 3 getippt',await res());
await type('III');ok(await res()==='5','III startet nach dem Lauf neu',await res());
await type('LLO');ok(await ev('src')==='LLO','Neues Wort ersetzt fertiges Programm',await ev('src'));
await type('IIO');await type('LLNLLIONLIII');await down('ArrowLeft');await sleep(20);
await type('IIO');await type('LLNLLIONL');await down('ArrowLeft');await type('OOLIII');ok(await res()==='5','Wort am Cursor eingefügt',await res());
await type('IIO');await type('LLIIILIII');ok(await res()==='5','Kurzstart Beispiel 3',await res());await type('IILIII');ok(await res()==='Hello World!','IIL nach einem Lauf beginnt vorn',await res());
await type('IIO');await type('ONI');await shot('hinweise');ok((await ev("buttons[0].querySelector('small').textContent"))==='Variable','Hinweis nach ONI');
// waiting program stops with IIO and keeps code
await type('IIO');await type('LNNONIOILIII');await sleep(50);ok(await ev('!!runner'),'Pause läuft');await type('IIO');ok(await ev("!runner&&src==='LNNONIOIL'"),'IIO stoppt und behält das Programm',await ev('src'));
// Pong
await ev("document.querySelector('[data-example=\"15\"]').click()");await sleep(300);ok(await ev("!el('bild').hidden&&!!runner"),'Pong Titelbild');
await type('L');await sleep(1200);const before=await ev("pins.picture.px.indexOf(2,24*320)/320|0");
await down('L');await sleep(400);await up('L');const after=await ev("pins.picture.px.indexOf(2,24*320)/320|0");ok(after<before-20,'L bewegt den Schläger hoch',[before,after]);
await shot('pong');
await ev("window.n0=0;{const p=paint;paint=()=>{n0++;p()}}");await sleep(2000);const n=await ev('n0');ok(n>=55&&n<=63,'30 Bilder pro Sekunde',n);
await type('IIO');ok(await ev('!!runner'),'IIO stoppt Pong nicht');
await down('L');await down('O');await sleep(1200);await up('L');await up('O');ok(await ev('!runner&&src.length>2000'),'L + O halten stoppt, Programm bleibt');
// source panel
await ev("el('holen').click()");ok((await ev('area.value')).startsWith('; PONG'),'Pong-Quelltext geholt');
await ev("nameBox.value='MeinPong';el('speichern').click()");ok((await ev("el('meldung').textContent")).includes('gespeichert'),'gespeichert');
await ev("area.value='; Test\\nLLO\\nLLL   0\\nOOI   teilen\\nIII';el('speichern').click()");ok(await ev("el('speichern').textContent")==='Überschreiben?','Überschreiben fragt nach');
await ev("nameBox.value='Fehler';delete el('speichern').dataset.sure;el('starten').click()");ok((await ev("el('meldung').textContent")).startsWith('Zeile 4 '),'Laufzeitfehler nennt Zeile',await ev("el('meldung').textContent"));
await ev("area.value='LLO\\nLLX   x\\nONI ONL';area.oninput();el('starten').click()");ok((await ev("el('meldung').textContent")).startsWith('Zeile 2'),'Tippfehler nennt Zeile',await ev("el('meldung').textContent"));
// commenter round trip for every example
ok(await ev("programs.every(p=>parseSource(commented(p.code)).code===p.code)"),'Kommentierter Quelltext ergibt wieder denselben Code');
// persistence of field and library
await ev("area.value='ONI ONO LLO LLL LLL OLL OLL OOL OLL ONI ONO LLI LLO LLO OOL OLI OLI OLI   ;egal\\nONI ONO LOO LLO LLO ONI ONI NOI ONL   ;alter Wert\\nLLO OOL ONI ONO LOO LLO LLO ONI ONI NLL   ;plus 1\\nIII';nameBox.value='Zaehler';area.oninput();el('starten').click()");const z1=await res();
await ev("el('starten').click()");ok(z1==='0'&&await res()==='1','Feldplatz 511 bleibt erhalten',[z1,await res(),await ev("el('meldung').textContent")]);
await cmd('Page.reload');await sleep(700);ok(await ev("nameBox.value==='Zaehler'&&Object.keys(library()).join()==='MeinPong'"),'Nach Neuladen: Entwurf und Programm noch da',await ev("nameBox.value+Object.keys(library())"));
await ev("el('starten').click()");ok(await res()==='2','Feldplatz überlebt Neuladen',await res());
await ev("el('eigene').value='MeinPong';el('laden').click();el('laden').click()");ok((await ev('area.value')).startsWith('; PONG'),'Laden nach Rückfrage');
// Strg + Enter im Quelltext: Die Spieltasten müssen danach im Spiel ankommen, nicht im Text
await ev("setArea(programs[15].source,'Pong');area.focus()");
await cmd('Input.dispatchKeyEvent',{type:'keyDown',key:'Enter',code:'Enter',windowsVirtualKeyCode:13,modifiers:2});await cmd('Input.dispatchKeyEvent',{type:'keyUp',key:'Enter',code:'Enter',windowsVirtualKeyCode:13,modifiers:2});
await sleep(200);await type('L');await sleep(1200);{const y1=await ev("pins.picture.px.indexOf(2,24*320)/320|0");await down('L');await sleep(400);await up('L');const y2=await ev("pins.picture.px.indexOf(2,24*320)/320|0");
ok(y2<y1-20&&await ev("area.value===programs[15].source"),'Strg + Enter startet und die Tasten steuern das Spiel',[y1,y2]);}
await ev('stop()');
// Space Invaders: starten, fahren, schießen, Bildtakt halten
await ev("document.querySelector('[data-example=\"16\"]').click()");await sleep(300);await type('I');await sleep(300);
{const ship="pins.picture.px.indexOf(9,222*320)%320";const x1=await ev(ship);await down('O');await down('I');await sleep(500);const shot1=await ev("pins.picture.px.includes(1,20*320)");await up('O');await up('I');const x2=await ev(ship);
ok(x2>x1+30,'Invaders: O fährt nach rechts',[x1,x2]);ok(shot1,'Invaders: I schießt');
// Mittlerer Abstand zweier Bilder. Zählen wäre falsch, denn nach einem Treffer pausiert das Spiel eine Sekunde.
await ev("window.T1=[];{const p=paint;paint=()=>{T1.push(performance.now());p()}}");await sleep(2000);const n=await ev('T1.slice(1).map((t,i)=>t-T1[i]).sort((a,b)=>a-b)[T1.length>>1]');ok(n>=30&&n<=37,'Invaders: 30 Bilder pro Sekunde',n);
await shot('invaders');await ev('stop()');}
// Ein Dauerläufer behält sein Feld auch, wenn die Seite mitten im Lauf geschlossen wird
await ev("put(parseSource('LOI ONI ONO LOO LLO LLO ONI ONI NLL ONI OIN ONI ONI NLO OIO III').code.slice(0,-3),'Dauer');run()");await sleep(200);
await cmd('Page.reload');await sleep(700);ok(await ev("(store.get('felder',{}).Dauer||[])[15]")===7,'Rekord bleibt beim Schließen mitten im Spiel');
await cmd('Emulation.setDeviceMetricsOverride',{width:1000,height:2300,deviceScaleFactor:1,mobile:false});await ev("window.scrollTo(0,0);el('more').open=true;loadExample(15,true)");await sleep(400);await shot('seite');
await cmd('Emulation.setDeviceMetricsOverride',{width:390,height:844,deviceScaleFactor:1,mobile:true});await ev('window.scrollTo(0,0)');await sleep(200);await shot('handy');ok(await ev('document.documentElement.scrollWidth<=390'),'Handybreite passt',await ev('document.documentElement.scrollWidth'));
ok(!errs.length,'keine JavaScript-Fehler',errs);console.log(bad,'Fehler');clearTimeout(kill);ch.kill();process.exit(bad?1:0);

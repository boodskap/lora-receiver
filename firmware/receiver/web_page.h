// The receiver's web page. It reads /api/sensors every 10 seconds.
#pragma once
#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sensors</title><style>
:root{--ink:#17323b;--soft:#5b7078;--water:#2f8fa8;--button:#1f7389;--line:#d5dfe2;--bg:#f4f7f7;--card:#fff;--warn:#a8440f}
@media(prefers-color-scheme:dark){:root{--ink:#e6eff1;--soft:#9db1b8;--water:#48abc4;--line:#2f434a;--bg:#10191c;--card:#18252a;--warn:#f0a070}}
*{box-sizing:border-box}[hidden]{display:none!important}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
main{max-width:1000px;margin:auto;padding:20px 16px 40px}h1{font-size:20px;margin:0 0 14px}h2{font-size:17px;margin:0 0 12px;overflow-wrap:anywhere}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr));gap:14px;align-items:start}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:18px;margin-bottom:14px}.grid .card{margin:0}
.level{display:flex;gap:18px;align-items:center;margin-bottom:12px}
.tank{width:76px;height:108px;border:3px solid var(--ink);border-radius:10px;position:relative;overflow:hidden;flex:none}
.tank i{position:absolute;left:0;right:0;bottom:0;height:0;background:var(--water);transition:height .8s}
.big{font-size:46px;font-weight:650;line-height:1}.soft{color:var(--soft)}.small{font-size:14px;margin-top:4px}
.values{margin:12px 0 0;display:grid;grid-template-columns:1fr auto;gap:3px 12px}.values dd{margin:0;text-align:right;font-variant-numeric:tabular-nums}.values dt{color:var(--soft)}
.note{font-weight:600;color:var(--warn);margin-top:6px}svg{width:100%;height:64px;display:block;margin:0 0 6px}
label{display:block;margin:12px 0 4px;color:var(--soft);font-size:14px}label.row{display:flex;gap:9px;align-items:center;color:var(--ink);font-size:16px}label.row input{width:20px;height:20px;flex:none}
input,select{width:100%;padding:11px;font-size:16px;border:1px solid var(--line);border-radius:9px;background:var(--bg);color:var(--ink)}
button{width:100%;margin-top:16px;padding:13px;font-size:16px;font-weight:600;border:0;border-radius:9px;background:var(--button);color:#fff;cursor:pointer}
button:disabled{opacity:.45;cursor:default}button.plain{background:none;color:var(--ink);border:1px solid var(--line)}
.keyline{font:15px/1.5 ui-monospace,monospace;overflow-wrap:anywhere;user-select:all;padding:9px;margin:8px 0 0;border:1px solid var(--line);border-radius:9px;background:var(--bg)}ol{padding-left:22px;margin:10px 0}li{margin:8px 0}a{color:var(--button)}@media(prefers-color-scheme:dark){a{color:var(--water)}}.first{margin:12px 0 0}
.orders{margin-bottom:12px}.orders div:first-child{display:flex;gap:10px}.orders button{margin:0}button.stop{background:#b3261e}
.use{width:auto;padding:7px 11px;margin:8px 8px 0 0;font-size:14px}details{border-top:1px solid var(--line);margin-top:12px;padding-top:12px}summary{font-weight:600;cursor:pointer}.card.top{border-color:var(--warn)}
:focus-visible{outline:3px solid var(--water);outline-offset:2px}
</style></head><body><main><h1>Sensors</h1>
<div class="card top" id="alert" hidden></div>
<div class="card soft" id="empty">Waiting for the first sensor. Each one appears here by itself when it reports. "Add a sensor" below has the steps.</div>
<div class="grid" id="sensors"></div>
<form class="card" id="receiver" style="margin-top:14px"><h2>Receiver</h2>
<label for="ssid">Home Wi-Fi name</label><input id="ssid" name="ssid" maxlength="32" autocomplete="off">
<label for="pass">Home Wi-Fi password (blank keeps the saved one)</label><input id="pass" name="pass" type="password" maxlength="63" autocomplete="new-password">
<div class="soft small" id="home"></div>
<label class="row" style="margin-top:20px"><input type="checkbox" id="boodskap" name="boodskap" value="1">Send readings to Boodskap</label>
<label for="space">Space address</label><input id="space" name="space" type="url" maxlength="200" placeholder="https://" autocomplete="off" spellcheck="false">
<div class="soft small">Needs the home Wi-Fi. In Boodskap, make one Thing for each sensor and open "Show the code" on its page: the Space address is the same for all of them, and each has its own Thing token. The token goes into that sensor's settings above.</div>
<button>Save</button><div class="soft" data-said role="status"></div></form>
<form class="card" id="homekey"><details style="border:0;margin:0;padding:0"><summary>Add a sensor</summary>
<ol><li>Switch it on near the receiver. It appears on this page by itself, usually within a minute.</li>
<li>Give it the key of your home, so that nobody else can pose as it. Connect it to a computer by USB, open the Arduino IDE's Serial Monitor, set to "New Line", and send this line:
<div class="keyline" id="keyline" hidden></div><button type="button" class="use plain" id="showkey">Show the line</button></li>
<li>Close the Serial Monitor. The sensor starts again and reports with its new key.</li>
<li>Open its settings on this page. The first line there says what to fill in first.</li></ol>
<div class="soft small">Keep a copy of the line in a safe place: a new receiver needs it if this one breaks. You can do step 2 for all your sensors in one go, before you put them up. The line also takes the place of the key from another receiver. Motor units and motor buttons are added further down.</div>
<label class="row"><input type="checkbox" id="homeonly">Take new sensors only with the home key</label>
<details><summary>Use the key of another receiver</summary><div class="soft small">For a receiver that replaces an old one. Do it before you give the key to any sensor.</div>
<label for="otherkey">Its home key</label><input id="otherkey" maxlength="60" autocomplete="off" spellcheck="false"><button>Use this key</button></details>
<div class="soft" data-said role="status"></div></details></form>
<form class="card" id="unit"><details style="border:0;margin:0;padding:0"><summary>Add a motor unit or button</summary>
<div class="soft small">A unit that can start and stop something, and a wireless button for one, have a key of their own. Connect it by USB, open the serial port and type <b>key</b>. Do this on the receiver's own Wi-Fi.</div>
<label for="unitid">Number</label><input id="unitid" name="id" type="number" min="1" max="65535" required>
<label for="unitkey">Key</label><input id="unitkey" name="key" maxlength="60" required autocomplete="off" spellcheck="false">
<button>Add</button><div class="soft" data-said role="status"></div></details></form></main>
<template id="card"><section class="card"><h2></h2>
<div class="level"><div class="tank"><i></i></div><div><div class="big"></div><div class="soft what"></div><div class="note"></div></div></div>
<div class="orders" hidden><div><button type="button" class="stop">Stop</button><button type="button" class="start">Start</button></div>
<label class="speedrow" hidden>Speed for the next start (%)<input class="speed" type="number" min="0" max="100" step="0.1"></label>
<label class="wayrow" hidden>Direction for the next start<select class="way"><option value="1">Forward</option><option value="-1">Backward</option></select></label>
<div class="small orderstate" role="status"></div>
<div class="small rulestate"></div><button type="button" class="use plain go" hidden>Continue the automatic rule</button></div>
<svg viewBox="0 0 300 64" preserveAspectRatio="none" role="img"></svg>
<div class="soft small chartnote"></div><dl class="values"></dl><div class="soft small detail" style="margin-top:10px"></div><div class="soft small cloud"></div>
<div class="small keynote"></div>
<details class="setup"><summary>Settings</summary><form>
<div class="first" hidden></div>
<label>Name<input name="name" maxlength="32" required></label>
<div class="own"></div>
<label><span class="belowlabel"></span><input name="below" type="number" step="any"></label>
<label><span class="abovelabel"></span><input name="above" type="number" step="any"></label>
<label>The sensor sends to<select name="link"><option value="receiver">This receiver</option><option value="lorawan">A LoRaWAN gateway</option></select></label>
<div class="soft small linknote"></div>
<label>Thing token in Boodskap<input name="token" type="password" maxlength="256" autocomplete="new-password"></label>
<label class="cloudorders" hidden>Orders from Boodskap<select name="cloudorders"><option value="0">None</option><option value="1">Only a stop</option><option value="2">Start and stop</option></select>
<span class="small">Anybody who can use the motor's Board in Boodskap can then give these orders, from anywhere. Name the Board's buttons <b>start</b> and <b>stop</b>.</span></label>
<label class="row forgettoken" hidden><input type="checkbox" name="notoken" value="1">Remove the saved token</label>
<button>Save</button><div class="soft" data-said role="status"></div>
<button class="plain forget" type="button">Forget this sensor</button></form></details>
<details class="auto" hidden><summary>Automatic</summary><form>
<div class="soft small">Lets a sensor start and stop this motor, such as a pump by the level in a tank.</div>
<label>Go by<select name="reading" required></select></label>
<label>Start at<input name="start" type="number" step="any" required></label>
<label>Stop at<input name="stop" type="number" step="any" required></label>
<div class="soft small">To fill a tank: start at 30, stop at 90. To empty a pit, the other way round. The receiver only learns of a new level with each report of the sensor, so stop well before the tank is full.</div>
<div class="note late"></div>
<label class="row"><input type="checkbox" name="agree" value="1" required>I know that the motor then starts by itself at any time, and a sign at the motor says so</label>
<button>Switch on</button><button type="button" class="plain off" hidden>Switch off</button><div class="soft" data-ruled role="status"></div></form></details></section></template>
<script>
const $=i=>document.getElementById(i),cards={};let filled=false;
const ago=s=>s<90?s+' s ago':s<5400?Math.round(s/60)+' min ago':Math.round(s/3600)+' h ago';
async function post(url,form,extra){const body=new URLSearchParams(form?new FormData(form):'');for(const k in extra)body.set(k,extra[k]);
try{const r=await fetch(url,{method:'POST',headers:{'X-Receiver':'1'},body});return[r.ok,r.status==401?'The password is the one on the receiver\'s display, the user name is receiver.':await r.text()]}
catch(e){return[false,'The receiver is not answering.']}}
function cloudText(t,d){if(!d.boodskapOn)return'';const c=t.cloud;if(!t.tokenSet)return'Boodskap: no Thing token yet.';
if(c.planLimit)return'Boodskap: your plan\'s limit is reached.';
if(!c.tried)return'Boodskap: waiting for the next report.';
if(c.code>=200&&c.code<300)return'Boodskap: last report accepted.';
if(c.code==401||c.code==403)return'Boodskap refused the Thing token ('+c.code+').';
if(c.code==404)return'Boodskap does not know this Space address (404).';
if(c.code<=0)return'Boodskap cannot be reached now. '+c.waiting+' waiting.';
return'Boodskap answered '+c.code+'. '+c.waiting+' waiting.'}
const text=v=>v.said?v.said:v.value===true?'Yes':v.value===false?'No':v.value+(v.unit=='%'?'%':v.unit?' '+v.unit:'');
function make(t){const el=$('card').content.firstElementChild.cloneNode(true),q=s=>el.querySelector(s),f=q('form');
const c={el,q,f,t};
f.onsubmit=async e=>{e.preventDefault();const own={id:c.t.id};f.querySelectorAll('.own [name]').forEach(i=>own[i.name]=Math.round(i.value*i.dataset.per));
const[ok,said]=await post('/api/sensor',f,own);q('[data-said]').textContent=said;if(ok){c.filled=false;tick()}};
let sure=false;q('.forget').onclick=async e=>{if(!sure){sure=true;e.target.textContent='Press again to forget its settings';return}
const[ok,said]=await post('/api/forget',f,{id:c.t.id});if(ok)tick();else q('[data-said]').textContent=said};
const order=async(action,extra)=>{q('.orderstate').textContent='Sending...';const[ok,said]=await post('/api/order',null,{id:c.t.id,action,...extra});c.refusal=ok?'':said;c.refusedAt=Date.now();q('.orderstate').textContent=said;if(ok)watch()};
let armed=0;const start=q('.start');q('.stop').onclick=()=>{armed=0;start.textContent='Start';order('stop')};
// A start is asked twice, so that a slip of the finger starts nothing
start.onclick=()=>{if(Date.now()-armed>5000){armed=Date.now();start.textContent='Press again to start';setTimeout(()=>{if(Date.now()-armed>=5000)start.textContent='Start'},5100);return}
armed=0;start.textContent='Start';const x={};
if(!q('.speedrow').hidden&&q('.speed').value!=='')x.speed_set=Math.round(q('.speed').value*10);if(!q('.wayrow').hidden)x.direction_set=q('.way').value;order('start',x)};
const rf=q('.auto form'),ruled=async(action,extra)=>{const[ok,said]=await post('/api/rule',null,{id:c.t.id,action,...extra});q('[data-ruled]').textContent=said;c.ruleSaid=said;c.ruleFilled=false;if(ok)tick()};
rf.onsubmit=e=>{e.preventDefault();const[source,code]=rf.reading.value.split(':');ruled('save',{source,code,start:rf.start.value,stop:rf.stop.value,agree:rf.agree.checked?1:0})};
rf.reading.onchange=()=>late(c);q('.off').onclick=()=>ruled('off');q('.go').onclick=()=>ruled('continue');
$('sensors').append(el);return c}
// A sensor that seldom reports is a poor guide for a pump
let all=[];function late(c){const t=all.find(t=>t.id==c.q('.auto form').reading.value.split(':')[0]),p=t&&t.settings.find(s=>s.code==1);
c.q('.late').textContent=p&&p.value>600?'This sensor reports only every '+Math.round(p.value/60)+' minutes. Set it to 10 minutes or less, or the tank can run over before the receiver knows.':''}
function rule(c,t){const r=t.rule,q=c.q,f=q('.auto form'),src=all.find(s=>s.id==r.source),v=src&&src.values.find(v=>v.code==r.code),u=v&&v.unit?(v.unit=='%'?'%':' '+v.unit):'';
q('.rulestate').textContent=!r.on?'':r.held?'The automatic rule waits, because somebody pressed Stop.':'Automatic: '+(src?src.name:'the sensor')+(v?', '+v.label.toLowerCase()+' '+text(v):' has no reading now')+'. Starts at '+r.startAt+u+', stops at '+r.stopAt+u+'.';
q('.go').hidden=!r.on||!r.held;q('.off').hidden=!r.on;
if(f.contains(document.activeElement))return;
const o=[];all.filter(s=>!s.order).forEach(s=>s.values.forEach(v=>{if(typeof v.value=='number'&&!v.said)o.push([s.id+':'+v.code,s.name+': '+v.label+(v.unit?' ('+v.unit+')':'')])}));
if(r.on&&!o.some(x=>x[0]==r.source+':'+r.code))o.unshift([r.source+':'+r.code,(src?src.name:'Sensor '+r.source)+', no reading now']);
const key=o.join();if(key!=c.readings){const was=f.reading.value;f.reading.textContent='';o.forEach(x=>f.reading.add(new Option(x[1],x[0])));if(was)f.reading.value=was;c.readings=key}
if(!c.ruleFilled){if(r.on){f.reading.value=r.source+':'+r.code;f.start.value=r.startAt;f.stop.value=r.stopAt}f.agree.checked=false;c.ruleFilled=true}
late(c)}
let watching=0;function watch(){clearInterval(watching);let n=0;watching=setInterval(()=>{tick();if(++n>=20)clearInterval(watching)},1000)}
function orderText(o){const what=(o.action=='start'?'Start':'Stop')+({button:' by a button',rule:' by the automatic rule',boodskap:' from Boodskap'}[o.by]||''),when=' ('+ago(o.ageS)+')';
if(o.state=='sending')return what+' is being sent...';
if(o.state=='taken'&&o.runsOnLocal)return'THE MOTOR RUNS ON'+when+'. Its selector is not on Remote, so stop it at the motor.';
if(o.state=='taken')return what+' was taken'+when+'. Whether the motor obeyed is in its next report.';
if(o.state=='refused')return what+' was refused'+when+'. '+o.why+'.'+(o.waitS?' Possible in '+(o.waitS<90?o.waitS+' s':Math.ceil(o.waitS/60)+' min')+'.':'');
if(o.state=='no_answer')return o.action=='start'?'No answer to the start'+when+'. It is not sent again. Watch the next report, as it may still have started.':'NO ANSWER TO THE STOP'+when+'. The motor may still be running. Stop it at the motor.';return''}
// One field for each setting that the sensor says it has. What they mean is asked once.
async function fields(c,kinds){let g;try{const r=await fetch('/api/guide?id='+c.t.id);if(!r.ok)throw 0;g=await r.json()}catch(e){c.kinds='';return}
if(c.kinds!=kinds)return;const own=c.q('.own'),first=c.q('.first');own.textContent='';
first.hidden=!g.first&&!g.repository;first.textContent=g.first?g.first+' ':'';
if(g.repository){const a=document.createElement('a');a.href='https://github.com/boodskap/'+g.repository;a.target='_blank';a.rel='noopener';a.textContent='Guide for this sensor';first.append(a)}
c.t.settings.forEach(v=>{const s=g.settings.find(s=>s.code==v.code);if(!s)return;const l=document.createElement('label'),k=s.per;let i;
l.textContent=s.label+(s.unit?' ('+s.unit+')':'');
if(s.choices){i=document.createElement('select');s.choices.split('|').forEach(x=>{const[n,said]=x.split('=');i.add(new Option(said||n,n))});
if(![...i.options].some(o=>o.value==v.value))i.add(new Option(v.value,v.value));i.value=v.value}
else{i=document.createElement('input');Object.assign(i,{type:'number',required:true,min:Math.min(s.lowest,v.value)/k,max:Math.max(s.highest,v.value)/k,step:k==1?1:'any',value:v.value/k})}
i.name='setting_'+s.code;i.dataset.per=k;l.append(i);if(s.hint){const h=document.createElement('span');h.className='small';h.textContent=s.hint;l.append(h)}own.append(l);
if(s.sameAsValue){const b=document.createElement('button');b.type='button';b.className='use plain';b.textContent='Use the reading of now';b.onclick=()=>{const v=c.t.values.find(v=>v.code==s.sameAsValue);if(v)i.value=v.value;else c.q('[data-said]').textContent='No reading to use yet.'};own.append(b)}})}
function show(t,d){const c=cards[t.id]||(cards[t.id]=make(t)),{q,f}=c,e=f.elements,m=t.values.find(v=>v.code==t.mainCode),part=m&&m.unit=='%';c.t=t;
q('h2').textContent=t.name;q('.big').textContent=!m?'–':part?Math.round(m.value)+'%':text(m);q('.big').style.fontSize=m&&text(m).length>7&&!part?'34px':'';
q('.tank').style.display=part?'':'none';q('.tank i').style.height=(part?Math.max(0,Math.min(100,m.value)):0)+'%';q('.what').textContent=m?m.label:'';
q('.note').textContent=t.refused>2?'Old messages were refused. If you replaced or wiped this sensor, forget it here.':!t.heard?(t.stale?'No report yet':''):t.stale?(t.askedLorawan?'Moved to the LoRaWAN gateway':'No recent report'+(t.alarm?'. Last heard: '+t.alarm:'')):t.alarm?t.alarm:!m?(t.order?'The unit cannot see whether the motor runs':'It could not measure'):t.low?'Low':t.high?'High':t.batteryLow?'Battery low. Charge it soon.':'';
const has=k=>t.settings.some(s=>s.code==k)||t.values.some(v=>v.code==k);q('.orders').hidden=!t.order;
if(t.order){q('.speedrow').hidden=!has(179)&&!has(117);q('.wayrow').hidden=!has(180)&&!has(118);
q('.orderstate').textContent=c.refusal&&Date.now()-c.refusedAt<15000?c.refusal:orderText(t.order);q('.orderstate').style.color=t.order.state=='no_answer'||t.order.runsOnLocal&&t.order.state=='taken'?'var(--warn)':'';q('.start').disabled=!t.heard||t.stale;rule(c,t)}q('.auto').hidden=q('.cloudorders').hidden=!t.order;
const dl=q('.values');dl.textContent='';t.values.filter(v=>v!==m).forEach(v=>{const a=document.createElement('dt'),b=document.createElement('dd');a.textContent=v.label;b.textContent=text(v);dl.append(a,b)});
q('.detail').textContent=t.heard?'Heard '+ago(t.ageS)+'.'+(t.batteryMv?' Battery '+(t.batteryMv/1000).toFixed(2)+' V'+(t.charging?', charging':'')+(t.batteryLow?', low':'')+'.':'')+' Signal '+t.rssiDbm+' dBm, sent at '+t.powerDbm+' dBm.':'Not heard since the receiver started.';
q('.cloud').textContent=cloudText(t,d);
const h=t.history,s=q('svg');s.style.display=h.length>1?'':'none';s.setAttribute('aria-label',t.name+' over time');
if(h.length>1){const lo=part?0:Math.min(...h),hi=part?100:Math.max(...h),n=hi-lo||1;s.innerHTML='<polyline fill="none" stroke="var(--water)" stroke-width="2" vector-effect="non-scaling-stroke" points="'+h.map((p,i)=>(i/(h.length-1)*300).toFixed(1)+','+(hi==lo?32:62-(Math.max(lo,Math.min(hi,p))-lo)/n*60).toFixed(1)).join(' ')+'"/>';
q('.chartnote').textContent='Last '+h.length+' reports, scale '+lo+' to '+hi+(m&&m.unit?(part?'':' ')+m.unit:'')+'.'}else q('.chartnote').textContent='';
const l=e.link.options[1];l.disabled=!t.lorawanReady;const waiting=t.settings.some(s=>s.onItsWay);
q('.linknote').textContent=t.lorawanReady?'After the switch its reports no longer come here. It returns by itself if it cannot join, and later by a downlink or over USB.':'To use a gateway, first give the sensor its LoRaWAN keys over USB.';
if(t.settingsRefused)q('[data-said]').textContent='The sensor did not take one of these settings.';else if(waiting){q('[data-said]').textContent='New settings wait for its next report.';c.waited=true}else if(c.waited){q('[data-said]').textContent='The sensor has its new settings.';c.waited=false}
const kinds=t.settings.map(s=>s.code).join();
q('.keynote').textContent=t.fellBack?'Something speaks in its name with the published key, and is not believed. If you wiped this sensor, give it the home key again.':t.key=='shared'&&d.publicKey?'It still has the published key. See "Add a sensor" below.':'';q('.keynote').style.color=t.fellBack?'var(--warn)':'';
if(!c.filled||c.kinds!=kinds){c.kinds=kinds;fields(c,kinds);e.name.value=t.name;e.below.value=t.warnBelow??'';e.above.value=t.warnAbove??'';e.link.value=t.wantLorawan?'lorawan':'receiver';e.token.value='';e.notoken.checked=false;e.cloudorders.value=t.cloudOrders;c.filled=true}
const u=m?m.label+(m.unit?' ('+m.unit+')':''):'the main value';q('.belowlabel').textContent='Warn below: '+u+', blank for never';q('.abovelabel').textContent='Warn above: '+u+', blank for never';
e.token.placeholder=t.tokenSet?'Saved. Blank keeps it.':'';q('.forgettoken').hidden=!t.tokenSet}
async function tick(){let d;try{d=await(await fetch('/api/sensors')).json()}catch(e){$('alert').hidden=false;$('alert').textContent='The receiver is not answering.';return}
const a=[];const open=d.publicKey?d.sensors.filter(t=>t.key=='shared').length:0;
if(open)a.push((open==1?'One sensor still has':open+' sensors still have')+' the key that everybody can read on the internet, so anybody nearby could pose as '+(open==1?'it':'them')+'. "Add a sensor" below says how to give '+(open==1?'it':'each')+' the key of your home.');
if(d.stranger)a.push('A new sensor, number '+d.stranger+', was turned away because it does not have the home key.');
if(!d.hasRoom)a.push('The receiver was loaded without its partitions.csv, so its memory is too small for many sensors. Load the program again from its own folder.');
if(d.turnedAway)a.push('All '+d.places+' places are taken. Forget a sensor that you no longer use, or add a second receiver with a home key of its own.');
$('alert').hidden=!a.length;$('alert').textContent=a.join(' ');
if(!filled){$('ssid').value=d.homeWifi;$('space').value=d.spaceAddress;$('boodskap').checked=d.boodskapOn;filled=true}
if(document.activeElement!=$('homeonly'))$('homeonly').checked=d.homeOnly;
$('home').textContent=d.homeAddress?'Connected. This page is also at http://'+d.homeAddress:d.homeWifi?'Not connected now.':'';
$('empty').hidden=d.sensors.length>0;
for(const id in cards)if(!d.sensors.some(t=>t.id==id)){cards[id].el.remove();delete cards[id]}
all=d.sensors;d.sensors.forEach(t=>show(t,d))}
$('receiver').onsubmit=async e=>{e.preventDefault();const f=e.target,[ok,said]=await post('/api/receiver',f);f.querySelector('[data-said]').textContent=said;if(ok){$('pass').value='';filled=false;tick()}};
const keySaid=t=>$('homekey').querySelector(':scope>details>[data-said]').textContent=t,line=k=>{$('keyline').textContent='key '+k;$('keyline').hidden=false;$('showkey').hidden=true};
$('showkey').onclick=async()=>{const[ok,said]=await post('/api/homekey',null,{action:'show'});if(ok)line(said);else keySaid(said)};
$('homeonly').onchange=async e=>{const[ok,said]=await post('/api/homekey',null,{action:e.target.checked?'only':'any'});keySaid(said);e.target.blur();if(!ok)e.target.checked=!e.target.checked};
$('homekey').onsubmit=async e=>{e.preventDefault();const[ok,said]=await post('/api/homekey',null,{action:'use',key:$('otherkey').value});if(ok){line(said);$('otherkey').value=''}keySaid(ok?'The receiver uses this key now.':said)};
$('unit').onsubmit=async e=>{e.preventDefault();const f=e.target,[ok,said]=await post('/api/unit',f);f.querySelector('[data-said]').textContent=said;if(ok){f.reset();tick()}};
tick();setInterval(tick,10000);
</script></body></html>)HTML";

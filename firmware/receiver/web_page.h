// The receiver's web page. It reads /api/sensors every 10 seconds.
#pragma once
#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sensors</title><style>
:root{--ink:#17323b;--soft:#5b7078;--water:#2f8fa8;--button:#1f7389;--line:#d5dfe2;--bg:#f4f7f7;--card:#fff;--warn:#a8440f}
@media(prefers-color-scheme:dark){:root{--ink:#e6eff1;--soft:#9db1b8;--water:#48abc4;--line:#2f434a;--bg:#10191c;--card:#18252a;--warn:#f0a070}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
main{max-width:1000px;margin:auto;padding:20px 16px 40px}h1{font-size:20px;margin:0 0 14px}h2{font-size:17px;margin:0 0 12px;overflow-wrap:anywhere}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr));gap:14px;align-items:start}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:18px;margin-bottom:14px}.grid .card{margin:0}
.level{display:flex;gap:18px;align-items:center;margin-bottom:12px}
.tank{width:76px;height:108px;border:3px solid var(--ink);border-radius:10px;position:relative;overflow:hidden;flex:none}
.tank i{position:absolute;left:0;right:0;bottom:0;height:0;background:var(--water);transition:height .8s}
.big{font-size:46px;font-weight:650;line-height:1}.soft{color:var(--soft)}.small{font-size:14px;margin-top:4px}
.values{margin:12px 0 0;display:grid;grid-template-columns:1fr auto;gap:3px 12px}.values dd{margin:0;text-align:right;font-variant-numeric:tabular-nums}.values dt{color:var(--soft)}
.note{font-weight:600;color:var(--warn);margin-top:6px}svg{width:100%;height:64px;display:block;margin:0 0 6px}
label{display:block;margin:12px 0 4px;color:var(--soft);font-size:14px}label.row{display:flex;gap:9px;align-items:center;color:var(--ink);font-size:16px}label.row input{width:20px;height:20px}
input,select{width:100%;padding:11px;font-size:16px;border:1px solid var(--line);border-radius:9px;background:var(--bg);color:var(--ink)}
button{width:100%;margin-top:16px;padding:13px;font-size:16px;font-weight:600;border:0;border-radius:9px;background:var(--button);color:#fff;cursor:pointer}
button.plain{background:none;color:var(--ink);border:1px solid var(--line)}
.use{width:auto;padding:7px 11px;margin:8px 8px 0 0;font-size:14px}details{border-top:1px solid var(--line);margin-top:12px;padding-top:12px}summary{font-weight:600;cursor:pointer}.card.top{border-color:var(--warn)}
:focus-visible{outline:3px solid var(--water);outline-offset:2px}
</style></head><body><main><h1>Sensors</h1>
<div class="card top" id="alert" hidden></div>
<div class="card soft" id="empty">Waiting for the first sensor. Each one appears here by itself when it reports.</div>
<div class="grid" id="sensors"></div>
<form class="card" id="receiver" style="margin-top:14px"><h2>Receiver</h2>
<label for="ssid">Home Wi-Fi name</label><input id="ssid" name="ssid" maxlength="32" autocomplete="off">
<label for="pass">Home Wi-Fi password (blank keeps the saved one)</label><input id="pass" name="pass" type="password" maxlength="63" autocomplete="new-password">
<div class="soft small" id="home"></div>
<label class="row" style="margin-top:20px"><input type="checkbox" id="boodskap" name="boodskap" value="1">Send readings to Boodskap</label>
<label for="space">Space address</label><input id="space" name="space" type="url" maxlength="200" placeholder="https://" autocomplete="off" spellcheck="false">
<div class="soft small">Needs the home Wi-Fi. In Boodskap, make one Thing for each sensor and open "Show the code" on its page: the Space address is the same for all of them, and each has its own Thing token. The token goes into that sensor's settings above.</div>
<button>Save</button><div class="soft" data-said role="status"></div></form></main>
<template id="card"><section class="card"><h2></h2>
<div class="level"><div class="tank"><i></i></div><div><div class="big"></div><div class="soft what"></div><div class="note"></div></div></div>
<svg viewBox="0 0 300 64" preserveAspectRatio="none" role="img"></svg>
<div class="soft small chartnote"></div><dl class="values"></dl><div class="soft small detail" style="margin-top:10px"></div><div class="soft small cloud"></div>
<details><summary>Settings</summary><form>
<label>Name<input name="name" maxlength="32" required></label>
<div class="own"></div>
<label><span class="belowlabel"></span><input name="below" type="number" step="any"></label>
<label><span class="abovelabel"></span><input name="above" type="number" step="any"></label>
<label>The sensor sends to<select name="link"><option value="receiver">This receiver</option><option value="lorawan">A LoRaWAN gateway</option></select></label>
<div class="soft small linknote"></div>
<label>Thing token in Boodskap<input name="token" type="password" maxlength="256" autocomplete="new-password"></label>
<label class="row forgettoken" hidden><input type="checkbox" name="notoken" value="1">Remove the saved token</label>
<button>Save</button><div class="soft" data-said role="status"></div>
<button class="plain forget" type="button">Forget this sensor</button></form></details></section></template>
<script>
const $=i=>document.getElementById(i),cards={};let filled=false;
const ago=s=>s<90?s+' s ago':s<5400?Math.round(s/60)+' min ago':Math.round(s/3600)+' h ago';
async function post(url,form,extra){const body=new URLSearchParams(new FormData(form));for(const k in extra)body.set(k,extra[k]);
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
const text=v=>v.value===true?'Yes':v.value===false?'No':v.value+(v.unit=='%'?'%':v.unit?' '+v.unit:'');
function make(t){const el=$('card').content.firstElementChild.cloneNode(true),q=s=>el.querySelector(s),f=q('form');
const c={el,q,f,t};
f.onsubmit=async e=>{e.preventDefault();const own={id:c.t.id};f.querySelectorAll('.own input').forEach(i=>own[i.name]=Math.round(i.value*i.dataset.factor));
const[ok,said]=await post('/api/sensor',f,own);q('[data-said]').textContent=said;if(ok){c.filled=false;tick()}};
let sure=false;q('.forget').onclick=async e=>{if(!sure){sure=true;e.target.textContent='Press again to forget its settings';return}
const[ok,said]=await post('/api/forget',f,{id:c.t.id});if(ok)tick();else q('[data-said]').textContent=said};
$('sensors').append(el);return c}
// One field for each setting that the sensor says it has
function fields(c){const own=c.q('.own');own.textContent='';
c.t.settings.forEach(s=>{const minutes=s.code==1,l=document.createElement('label'),i=document.createElement('input'),k=minutes?60:1;
l.textContent=s.label+(minutes?' (minutes)':s.unit?' ('+s.unit+')':'');Object.assign(i,{name:'setting_'+s.code,type:'number',required:true,min:Math.ceil(s.lowest/k),max:Math.floor(s.highest/k),value:s.value/k,step:minutes?'any':1});i.dataset.factor=k;l.append(i);own.append(l);
if(s.sameAsValue){const b=document.createElement('button');b.type='button';b.className='use plain';b.textContent='Use the reading of now';b.onclick=()=>{const v=c.t.values.find(v=>v.code==s.sameAsValue);if(v)i.value=v.value;else c.q('[data-said]').textContent='No reading to use yet.'};own.append(b)}})}
function show(t,d){const c=cards[t.id]||(cards[t.id]=make(t)),{q,f}=c,e=f.elements,m=t.values.find(v=>v.code==t.mainCode),part=m&&m.unit=='%';c.t=t;
q('h2').textContent=t.name;q('.big').textContent=!m?'–':part?Math.round(m.value)+'%':text(m);q('.big').style.fontSize=m&&text(m).length>7&&!part?'34px':'';
q('.tank').style.display=part?'':'none';q('.tank i').style.height=(part?Math.max(0,Math.min(100,m.value)):0)+'%';q('.what').textContent=m?m.label:'';
q('.note').textContent=t.refused>2?'Old messages were refused. If you replaced or wiped this sensor, forget it here.':!t.heard?(t.stale?'No report yet':''):t.stale?(t.askedLorawan?'Moved to the LoRaWAN gateway':'No recent report'+(t.alarm?'. Last heard: '+t.alarm:'')):t.alarm?t.alarm:!m?'It could not measure':t.low?'Low':t.high?'High':t.batteryLow?'Battery low. Charge it soon.':'';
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
if(!c.filled||c.kinds!=kinds){fields(c);c.kinds=kinds;e.name.value=t.name;e.below.value=t.warnBelow??'';e.above.value=t.warnAbove??'';e.link.value=t.wantLorawan?'lorawan':'receiver';e.token.value='';e.notoken.checked=false;c.filled=true}
const u=m?m.label+(m.unit?' ('+m.unit+')':''):'the main value';q('.belowlabel').textContent='Warn below: '+u+', blank for never';q('.abovelabel').textContent='Warn above: '+u+', blank for never';
e.token.placeholder=t.tokenSet?'Saved. Blank keeps it.':'';q('.forgettoken').hidden=!t.tokenSet}
async function tick(){let d;try{d=await(await fetch('/api/sensors')).json()}catch(e){$('alert').hidden=false;$('alert').textContent='The receiver is not answering.';return}
const a=[];if(d.publicKey)a.push('This receiver still uses the published link key, so anybody can pose as one of your sensors. Change LINK_KEY in the receiver and in every sensor.');
if(d.turnedAway)a.push('There is no room for another sensor. Forget one that you no longer use.');
$('alert').hidden=!a.length;$('alert').textContent=a.join(' ');
if(!filled){$('ssid').value=d.homeWifi;$('space').value=d.spaceAddress;$('boodskap').checked=d.boodskapOn;filled=true}
$('home').textContent=d.homeAddress?'Connected. This page is also at http://'+d.homeAddress:d.homeWifi?'Not connected now.':'';
$('empty').hidden=d.sensors.length>0;
for(const id in cards)if(!d.sensors.some(t=>t.id==id)){cards[id].el.remove();delete cards[id]}
d.sensors.forEach(t=>show(t,d))}
$('receiver').onsubmit=async e=>{e.preventDefault();const f=e.target,[ok,said]=await post('/api/receiver',f);f.querySelector('[data-said]').textContent=said;if(ok){$('pass').value='';filled=false;tick()}};
tick();setInterval(tick,10000);
</script></body></html>)HTML";

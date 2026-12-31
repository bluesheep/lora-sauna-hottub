// The hub's two pages, served from flash. Self-contained: no CDN, so they work
// with the internet down. Preview them on a computer without the hub:
// python3 tools/hub_preview/serve.py
#pragma once

const char STATUS_HTML[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LoRa hub</title>
<style>
:root{--bg:#f5f3ef;--card:#fff;--ink:#1c1b19;--muted:#6d6a63;--line:#e3dfd7;--grid:#eeebe5;
--hottub:#1f78b4;--sauna:#d4541c;--display:#7b7b7b;--ok:#2d7d3f;--warn:#a86b12;--bad:#bb3326}
@media (prefers-color-scheme:dark){:root{--bg:#131312;--card:#1d1d1b;--ink:#efede8;--muted:#a19e96;
--line:#33312d;--grid:#272623;--hottub:#55aee8;--sauna:#f0804d;--display:#a0a0a0;--ok:#5cb46d;--warn:#e0a548;--bad:#ec6b5b}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
main{max-width:880px;margin:0 auto;padding:16px}
header{display:flex;align-items:baseline;justify-content:space-between;gap:12px;margin:4px 0 14px}
h1{font-size:20px;margin:0;letter-spacing:-.01em}
h2{font-size:13px;font-weight:600;text-transform:uppercase;letter-spacing:.06em;color:var(--muted);margin:22px 0 8px}
a{color:inherit}
.muted{color:var(--muted)}
.banner{background:var(--card);border:1px solid var(--warn);border-radius:10px;padding:10px 14px;margin-bottom:12px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px 16px;border-top:4px solid var(--c)}
.card .top{display:flex;justify-content:space-between;align-items:center;gap:8px}
.card .name{font-weight:600}
.temp{font-size:46px;font-weight:650;line-height:1.1;margin:8px 0 4px;font-variant-numeric:tabular-nums}
.temp small{font-size:22px;font-weight:500;color:var(--muted)}
.pill{font-size:12px;font-weight:600;padding:2px 9px;border-radius:99px;background:var(--grid);color:var(--muted);white-space:nowrap}
.pill.ready{background:var(--ok);color:#fff}.pill.heating{background:var(--warn);color:#fff}.pill.bad{background:var(--bad);color:#fff}
dl{display:grid;grid-template-columns:auto 1fr;gap:3px 12px;margin:8px 0 0;font-size:13.5px}
dt{color:var(--muted)}dd{margin:0;font-variant-numeric:tabular-nums}
.low{color:var(--bad);font-weight:600}
.small{display:flex;flex-wrap:wrap;gap:4px 18px;font-size:13.5px;margin-top:6px}
.panel{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px 14px}
.tabs{display:flex;gap:6px;margin-bottom:6px;flex-wrap:wrap}
.tabs button{font:inherit;font-size:13px;border:1px solid var(--line);background:none;color:var(--ink);border-radius:99px;padding:3px 12px;cursor:pointer}
.tabs button.on{background:var(--ink);color:var(--bg);border-color:var(--ink)}
.chart{position:relative}
.chart svg{display:block;width:100%;overflow:visible}
.chart text{fill:var(--muted);font-size:11px}
.legend{display:flex;gap:14px;font-size:13px;margin:4px 0 2px;flex-wrap:wrap}
.legend i{display:inline-block;width:12px;height:3px;border-radius:2px;vertical-align:middle;margin-right:5px;background:var(--c)}
.tip{position:absolute;top:0;pointer-events:none;background:var(--card);border:1px solid var(--line);border-radius:8px;padding:5px 8px;font-size:12.5px;white-space:nowrap;box-shadow:0 2px 8px #0002;display:none}
.empty{padding:30px 0;text-align:center;color:var(--muted)}
.scroll{overflow-x:auto}
table{border-collapse:collapse;width:100%;font-size:13.5px;font-variant-numeric:tabular-nums}
th,td{text-align:left;padding:6px 10px 6px 0;border-bottom:1px solid var(--line);white-space:nowrap}
th{font-weight:600;color:var(--muted);font-size:12px}
.more{font:inherit;font-size:13px;border:1px solid var(--line);background:none;color:var(--ink);border-radius:99px;padding:3px 12px;margin-top:10px;cursor:pointer}
@media (max-width:560px){.opt{display:none}}
footer{margin:22px 0 8px;font-size:13px;color:var(--muted);display:flex;flex-wrap:wrap;gap:4px 16px}
</style>
</head>
<body>
<main>
<header><h1>LoRa hub</h1><span><span id="clock" class="muted"></span> · <a href="/settings">Settings</a></span></header>
<div id="banners"></div>
<div class="cards" id="cards"></div>
<div class="small" id="displayRow"></div>

<h2>Temperature</h2>
<div class="panel">
  <div class="tabs" id="tabs"></div>
  <div class="legend" id="tempLegend"></div>
  <div class="chart" id="tempChart"></div>
</div>

<h2>Battery</h2>
<div class="panel">
  <div class="legend" id="battLegend"></div>
  <div class="chart" id="battChart"></div>
</div>

<h2>Sessions</h2>
<div class="panel scroll"><table id="sessions"></table><button class="more" id="more" hidden></button></div>

<footer id="footer"></footer>
</main>
<script>
const NAMES={1:'Hot tub',2:'Sauna',3:'Display'};
const COLOURS={1:'var(--hottub)',2:'var(--sauna)',3:'var(--display)'};
const RANGES=[[12,'12 h'],[24,'24 h'],[168,'7 days'],[720,'30 days']];
let hours=+(localStorage.getItem('hours')||24);
const $=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const pad=n=>String(n).padStart(2,'0');
const hm=t=>{const d=new Date(t*1000);return pad(d.getHours())+':'+pad(d.getMinutes())};
const day=t=>new Date(t*1000).toLocaleDateString(undefined,{weekday:'short',day:'numeric',month:'short'});
function ago(s){if(s<60)return 'just now';if(s<3600)return Math.floor(s/60)+' min ago';if(s<172800)return Math.floor(s/3600)+' h ago';return Math.floor(s/86400)+' days ago'}
function dur(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.round(s%3600/60);
  return d>=2?d+' days '+h+' h':d?(24+h)+' h '+m+' min':h?h+' h '+m+' min':m+' min'}
// Rough LiPo charge from resting voltage.
function pct(v){const c=[[4.2,100],[4.1,90],[4.0,78],[3.9,64],[3.8,50],[3.75,40],[3.7,30],[3.65,20],[3.6,12],[3.5,5],[3.3,0]];
  if(v>=4.2)return 100;for(let i=1;i<c.length;i++)if(v>=c[i][0]){const[a,pa]=c[i-1],[b,pb]=c[i];return Math.round(pb+(v-b)/(a-b)*(pa-pb))}return 0}
function battery(n){if(n.flags&16)return 'USB power';const p=pct(n.batt);
  return (n.flags&8?'<span class="low">':'<span>')+n.batt.toFixed(2)+' V · about '+p+'%'+(n.flags&8?' · low':'')+'</span>'}
function signal(n){const total=n.frames+n.missed;let s=n.rssi+' dBm';if(n.on&&total>1)s+=' · '+Math.round(100*n.frames/total)+'% heard';return s}

// Rounded to 5 min when far off: the prediction is no better than that.
function readyRow(n,now){
  if(n.predict!='ok')return `<dt>Ready about</dt><dd>${n.predict=='flat'?'Not warming enough to tell':'Working it out'}</dd>`;
  const r=n.eta>1800?300:60,m=Math.round(n.eta/r)*r;
  if(m<60)return '<dt>Ready about</dt><dd>Any minute</dd>';
  return `<dt>Ready about</dt><dd>${now?hm(Math.round((now+n.eta)/r)*r)+' · ':''}in ${dur(m)}</dd>`}

function loggerCard(n,now){
  const live=n.heard&&n.on&&n.ago<210;
  let pill='Not heard',cls='';
  if(n.heard&&!n.on)pill='Off';
  else if(n.heard&&!live){pill='Quiet '+Math.floor(n.ago/60)+' min';cls='bad'}
  else if(live&&n.temp==null){pill=n.flags&4?'Wrong sensor':'Sensor fault';cls='bad'}
  else if(live&&n.temp>=n.readyC){pill='Ready';cls='ready'}
  else if(live){pill=(n.readyAt?'Under ':'Heating to ')+n.readyC+'°';cls='heating'}
  const t=live&&n.temp!=null?n.temp.toFixed(1)+'<small>°C</small>':'--';
  let rows='';
  if(live&&n.temp!=null&&n.temp<n.readyC)rows+=readyRow(n,now);
  if(n.heard){
    if(!live&&n.temp!=null)rows+=`<dt>Last</dt><dd>${n.temp.toFixed(1)} °C</dd>`;
    rows+=`<dt>Battery</dt><dd>${battery(n)}</dd>`;
    if(n.on&&n.since){rows+=`<dt>On since</dt><dd>${hm(n.since)} · ${n.hoursLeft} h left</dd>`;
      if(n.readyAt)rows+=`<dt>Ready at</dt><dd>${hm(n.readyAt)} · took ${dur(n.readyAt-n.since)}</dd>`;
      if(n.peak!=null)rows+=`<dt>Peak</dt><dd>${n.peak.toFixed(1)} °C</dd>`}
    rows+=`<dt>Signal</dt><dd>${signal(n)}</dd><dt>Updated</dt><dd>${ago(n.ago)}</dd>`}
  return `<div class="card" style="--c:${COLOURS[n.id]}"><div class="top"><span class="name">${n.name}</span><span class="pill ${cls}">${pill}</span></div>
<div class="temp">${t}</div><dl>${rows}</dl></div>`}

async function refresh(){
  let s;try{s=await (await fetch('/api/status')).json()}catch(e){$('clock').textContent='hub not answering';return}
  $('clock').textContent=s.time?hm(s.time):'clock not set';
  const b=[];
  if(s.wifi.setup)b.push('Wi-Fi setup network is open. <a href="/settings">Settings</a>');
  if(!s.telegram.set)b.push('Telegram is not set up, so no alerts are sent. <a href="/settings">Settings</a>');
  if(!s.time)b.push('The clock is not set yet (needs internet), so nothing is being recorded.');
  $('banners').innerHTML=b.map(x=>`<div class="banner">${x}</div>`).join('');
  const loggers=s.nodes.filter(n=>n.id!=3).sort((a,b)=>b.id-a.id);
  $('cards').innerHTML=loggers.map(n=>loggerCard(n,s.time)).join('');
  const d=s.nodes.find(n=>n.id==3);
  $('displayRow').innerHTML=`<span><b>Portable display</b> ${!d.heard?'not heard':(d.on?'on':'off')}</span>`+
    (d.heard?`<span>Battery ${battery(d)}</span><span>Signal ${d.rssi} dBm</span><span>Updated ${ago(d.ago)}</span>`:'');
  const used=s.storage.total?Math.round(100*s.storage.used/s.storage.total):0;
  $('footer').innerHTML=`<span>Wi-Fi ${esc(s.wifi.ssid)||'none'}${s.wifi.ip?' · '+s.wifi.rssi+' dBm':''}</span>
<span>Telegram: ${esc(s.telegram.status)}</span><span>Storage ${used}% used</span><span>Up ${dur(s.uptime)}</span>
<span><a href="/history.csv">Download all readings (CSV)</a></span>`}

// A line chart into el. series: [{id,pts:[[t,v]...]}]. Gaps longer than gap break the line.
function chart(el,series,from,to,o){
  const W=el.clientWidth||600,H=o.h,L=34,R=8,T=8,B=22;
  const all=series.flatMap(s=>s.pts.map(p=>p[1]));
  if(!all.length){el.innerHTML='<div class="empty">No readings in this period</div>';return}
  let lo=Math.min(...all,...(o.refs||[])),hi=Math.max(...all,...(o.refs||[]));
  if(o.minSpan&&hi-lo<o.minSpan){const m=(hi+lo)/2;lo=m-o.minSpan/2;hi=m+o.minSpan/2}
  const st=[.05,.1,.2,.25,.5,1,2,5,10,20,25,50].find(x=>(hi-lo)/x<=6)||100;
  lo=Math.floor(lo/st)*st;hi=Math.ceil(hi/st)*st;if(hi==lo)hi=lo+st;
  const x=t=>L+(t-from)/(to-from)*(W-L-R),y=v=>T+(hi-v)/(hi-lo)*(H-T-B);
  let g='';
  for(let v=lo;v<=hi+st/2;v+=st)g+=`<line x1="${L}" x2="${W-R}" y1="${y(v)}" y2="${y(v)}" stroke="var(--grid)"/><text x="${L-5}" y="${y(v)+4}" text-anchor="end">${+v.toFixed(2)}</text>`;
  const span=to-from,tick=[[43200,7200],[86400,14400],[604800,86400],[1e9,432000]].find(a=>span<=a[0])[1];
  const off=new Date().getTimezoneOffset()*60;
  for(let t=Math.ceil((from-off)/tick)*tick+off;t<=to;t+=tick)
    g+=`<line x1="${x(t)}" x2="${x(t)}" y1="${T}" y2="${H-B}" stroke="var(--grid)"/><text x="${x(t)}" y="${H-6}" text-anchor="middle">${tick>=86400?day(t):hm(t)}</text>`;
  for(const r of o.refs||[])g+=`<line x1="${L}" x2="${W-R}" y1="${y(r)}" y2="${y(r)}" stroke="var(--muted)" stroke-dasharray="4 4" opacity=".6"/>`;
  for(const s of series){let d='',prev=0;
    for(const[t,v]of s.pts){d+=(t-prev>o.gap?'M':'L')+x(t).toFixed(1)+' '+y(v).toFixed(1);prev=t}
    g+=`<path d="${d}" fill="none" stroke="${COLOURS[s.id]}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>`;
    if(s.pts.length<3)for(const[t,v]of s.pts)g+=`<circle cx="${x(t)}" cy="${y(v)}" r="2.5" fill="${COLOURS[s.id]}"/>`}
  el.innerHTML=`<svg viewBox="0 0 ${W} ${H}" height="${H}">${g}<line class="cur" y1="${T}" y2="${H-B}" stroke="var(--muted)" visibility="hidden"/></svg><div class="tip"></div>`;
  const svg=el.querySelector('svg'),cur=svg.querySelector('.cur'),tip=el.querySelector('.tip');
  svg.onpointermove=e=>{const px=e.offsetX*W/svg.clientWidth,t=from+(px-L)/(W-L-R)*(to-from);
    const near=series.map(s=>{let best=null;for(const p of s.pts)if(!best||Math.abs(p[0]-t)<Math.abs(best[0]-t))best=p;
      return best&&Math.abs(best[0]-t)<o.gap?[s.id,best]:null}).filter(Boolean);
    if(!near.length||px<L){cur.setAttribute('visibility','hidden');tip.style.display='none';return}
    cur.setAttribute('x1',x(near[0][1][0]));cur.setAttribute('x2',x(near[0][1][0]));cur.setAttribute('visibility','visible');
    tip.innerHTML=`<b>${tick>=86400?day(near[0][1][0])+' ':''}${hm(near[0][1][0])}</b><br>`+near.map(([id,p])=>`${NAMES[id]} ${p[1].toFixed(o.dp)}${o.unit}`).join('<br>');
    tip.style.display='block';const left=e.offsetX+12;tip.style.left=Math.min(left,el.clientWidth-tip.offsetWidth)+'px'};
  svg.onpointerleave=()=>{cur.setAttribute('visibility','hidden');tip.style.display='none'}}

function legend(el,ids){el.innerHTML=ids.map(id=>`<span style="--c:${COLOURS[id]}"><i></i>${NAMES[id]}</span>`).join('')}

let lastStatus=null;
async function loadHistory(){
  $('tabs').innerHTML=RANGES.map(([h,l])=>`<button class="${h==hours?'on':''}" data-h="${h}">${l}</button>`).join('');
  let r,st;try{[r,st]=await Promise.all([fetch('/api/history?hours='+hours).then(x=>x.json()),fetch('/api/status').then(x=>x.json())])}catch(e){return}
  const to=r.now||Date.now()/1000,from=to-hours*3600,gap=Math.max(3*r.step,300);
  const pick=(id,f)=>r.rows.filter(x=>x[1]==id&&f(x)!=null).map(x=>[x[0],f(x)]);
  const temp=[2,1].map(id=>({id,pts:pick(id,x=>x[2]==null?null:x[2]/100)})).filter(s=>s.pts.length);
  const batt=[2,1,3].map(id=>({id,pts:pick(id,x=>x[4]&16||x[3]<2500?null:x[3]/1000)})).filter(s=>s.pts.length);
  legend($('tempLegend'),temp.map(s=>s.id));legend($('battLegend'),batt.map(s=>s.id));
  const refs=temp.map(s=>st.nodes.find(n=>n.id==s.id).readyC);
  chart($('tempChart'),temp,from,to,{h:220,gap,refs,unit:' °C',dp:1,minSpan:5});
  chart($('battChart'),batt,from,to,{h:140,gap:Math.max(gap,900),unit:' V',dp:2,minSpan:.3});
  lastStatus=st}

let allSessions=false;
async function loadSessions(){
  let r;try{r=await (await fetch('/api/sessions')).json()}catch(e){return}
  if(!r.length){$('sessions').innerHTML='<tr><td class="empty">No finished sessions yet</td></tr>';return}
  const shown=allSessions?r:r.slice(0,10);
  $('more').hidden=allSessions||r.length<=10;$('more').textContent='Show all '+r.length;
  $('sessions').innerHTML='<tr><th>Started</th><th>Unit</th><th>Length</th><th class="opt">Start</th><th>Peak</th><th>Ready after</th><th class="opt">Battery</th><th class="opt">Heard</th></tr>'+
    shown.map(x=>{const tot=x.frames+x.missed;return `<tr><td>${day(x.start)} ${hm(x.start)}</td><td>${NAMES[x.node]}</td><td>${dur(x.end-x.start)}${x.reason=='lost'?' <span class="muted">(went quiet)</span>':''}</td>
<td class="opt">${x.startC==null?'--':x.startC.toFixed(1)+' °C'}</td><td>${x.peak==null?'--':x.peak.toFixed(1)+' °C'}</td><td>${x.readyAt?dur(x.readyAt-x.start):'--'}</td>
<td class="opt">${x.startV.toFixed(2)} → ${x.endV.toFixed(2)} V</td><td class="opt">${tot?Math.round(100*x.frames/tot)+'%':'--'}</td></tr>`}).join('')}
$('more').onclick=()=>{allSessions=true;loadSessions()};

$('tabs').onclick=e=>{const h=e.target.dataset.h;if(!h)return;hours=+h;try{localStorage.setItem('hours',h)}catch(e){}loadHistory()};
addEventListener('resize',()=>{clearTimeout(window.rs);window.rs=setTimeout(loadHistory,200)});
refresh();loadHistory();loadSessions();
setInterval(refresh,15000);setInterval(loadHistory,60000);setInterval(loadSessions,300000);
</script>
</body>
</html>
)HTML";

const char SETTINGS_HTML[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Hub settings</title>
<style>
:root{--bg:#f5f3ef;--card:#fff;--ink:#1c1b19;--muted:#6d6a63;--line:#e3dfd7;--accent:#1f78b4;--ok:#2d7d3f;--bad:#bb3326}
@media (prefers-color-scheme:dark){:root{--bg:#131312;--card:#1d1d1b;--ink:#efede8;--muted:#a19e96;--line:#33312d;--accent:#55aee8;--ok:#5cb46d;--bad:#ec6b5b}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
main{max-width:560px;margin:0 auto;padding:16px}
header{display:flex;align-items:baseline;justify-content:space-between;margin:4px 0 14px}
h1{font-size:20px;margin:0}
a{color:inherit}
section{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px 16px 16px;margin-bottom:12px}
h2{font-size:15px;margin:2px 0 8px}
label{display:block;margin:10px 0 0;font-size:13.5px;color:var(--muted)}
input[type=text],input[type=password],input[type=number]{display:block;width:100%;margin-top:3px;font:inherit;color:var(--ink);background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:8px 10px}
input:focus{outline:2px solid var(--accent);outline-offset:-1px}
.row{display:flex;gap:10px;align-items:end}.row>*{flex:1}
.check{display:flex;gap:8px;align-items:center;color:var(--ink);margin-top:8px}
button{font:inherit;border:1px solid var(--line);background:var(--bg);color:var(--ink);border-radius:8px;padding:7px 12px;cursor:pointer;margin-top:10px}
button.primary{background:var(--accent);border-color:var(--accent);color:#fff;font-weight:600;padding:10px 18px}
button:disabled{opacity:.6}
.hint{font-size:13px;color:var(--muted);margin:4px 0 0}
ol.hint{padding-left:18px}
.msg{display:block;font-size:13.5px;margin-top:6px}
.msg.ok{color:var(--ok)}.msg.bad{color:var(--bad)}
.chat{display:block;margin-top:6px}
.save{position:sticky;bottom:0;background:var(--bg);padding:6px 0 12px}
</style>
</head>
<body>
<main>
<header><h1>Hub settings</h1><a href="/" id="back">Status</a></header>
<form id="f" autocomplete="off">
<section>
  <h2>Wi-Fi</h2>
  <div class="row"><label>Network<input type="text" name="ssid" list="nets"></label><button type="button" id="scan" style="flex:0">Scan</button></div>
  <datalist id="nets"></datalist>
  <label>Password<input type="password" name="wifiPass" autocomplete="new-password"></label>
  <p class="hint" id="wifiHint"></p>
</section>
<section>
  <h2>Admin password</h2>
  <p class="hint">Protects this page. User name: <b>admin</b>.</p>
  <label>New password<input type="password" name="adminPass" autocomplete="new-password"></label>
  <p class="hint" id="adminHint"></p>
</section>
<section>
  <h2>Telegram</h2>
  <ol class="hint">
    <li>In Telegram, message <b>@BotFather</b>, send <b>/newbot</b> and copy the token it gives you.</li>
    <li>Paste the token below, then send your new bot any message.</li>
    <li>Press <b>Find my chat ID</b>, then <b>Send test message</b>.</li>
  </ol>
  <label>Bot token<input type="text" name="botToken" spellcheck="false"></label>
  <div class="row"><label>Chat ID<input type="text" name="chatId" spellcheck="false"></label><button type="button" id="find" style="flex:0;white-space:nowrap">Find my chat ID</button></div>
  <span id="chats" class="msg"></span>
  <button type="button" id="test">Send test message</button>
  <span id="testMsg" class="msg"></span>
</section>
<section>
  <h2>Ready temperatures</h2>
  <div class="row">
    <label>Hot tub °C<input type="number" name="hottubC" step="0.5" min="10" max="45"></label>
    <label>Sauna °C<input type="number" name="saunaC" step="1" min="10" max="110"></label>
  </div>
  <label>Alert again after it drops by °C<input type="number" name="rearmC" step="0.5" min="0.5" max="20"></label>
  <p class="hint">The sauna logger's own screen uses 80 °C for "Ready"; it does not read this setting.</p>
</section>
<section>
  <h2>Telegram alerts</h2>
  <label class="check"><input type="checkbox" name="aReady"> Ready</label>
  <label class="check"><input type="checkbox" name="aStart"> Logger switched on</label>
  <label class="check"><input type="checkbox" name="aEnd"> Logger switched off</label>
  <label class="check"><input type="checkbox" name="aBatt"> Low battery (loggers and portable display)</label>
</section>
<section>
  <h2>Firmware</h2>
  <p class="hint">Running: <span id="build"></span>. Choose the hub's <b>firmware.bin</b>. The hub restarts, which takes a few seconds; running sessions carry on.</p>
  <label>New firmware<input type="file" id="fw" accept=".bin" style="display:block;margin-top:5px"></label>
  <button type="button" id="update">Install</button>
  <button type="button" id="allow">Allow updates for 10 min</button>
  <p class="hint">Allowing updates lets anything on this Wi-Fi install hub firmware without the password. A double press of PRG on the hub does the same.</p>
  <span id="updateMsg" class="msg"></span>
</section>
<div class="save"><button class="primary" id="save">Save</button><span id="saveMsg" class="msg"></span></div>
</form>
</main>
<script>
const $=id=>document.getElementById(id),f=$('f');
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function say(el,ok,text){el.className='msg '+(ok?'ok':'bad');el.textContent=text}
function form(){const p=new URLSearchParams();for(const el of f.elements){if(!el.name)continue;p.set(el.name,el.type=='checkbox'?(el.checked?'1':'0'):el.value)}return p}
async function post(url){const r=await fetch(url,{method:'POST',body:form()});return r.json()}
async function load(){
  const s=await (await fetch('/api/settings')).json();
  for(const k of['ssid','chatId','hottubC','saunaC','rearmC'])f.elements[k].value=s[k];
  for(const k of['aStart','aReady','aEnd','aBatt'])f.elements[k].checked=s[k];
  f.elements.wifiPass.placeholder=s.wifiPassSet?'(saved, leave blank to keep)':'';
  f.elements.adminPass.placeholder=s.adminPassSet?'(saved, leave blank to keep)':'required';
  f.elements.botToken.placeholder=s.botTokenSet?'(saved '+s.tokenHint+', leave blank to keep)':'123456789:AA...';
  $('adminHint').textContent=s.adminPassSet?'':'Choose one now. The browser will ask for it next time.';
  $('wifiHint').textContent=s.setup?'You are on the hub\'s setup network. After saving, the hub joins your Wi-Fi and this network closes.':'';
  if(s.setup&&!s.ssid)scan();
  fetch('/api/status').then(x=>x.json()).then(s=>$('build').textContent=s.build)}
async function scan(){
  $('scan').disabled=true;$('scan').textContent='…';
  try{const n=await (await fetch('/api/scan')).json();$('nets').innerHTML=n.map(x=>`<option value="${esc(x)}">`).join('')}catch(e){}
  $('scan').disabled=false;$('scan').textContent='Scan'}
$('scan').onclick=scan;
$('find').onclick=async()=>{
  say($('chats'),true,'Asking Telegram…');
  try{const r=await post('/api/chats');
    if(r.error)return say($('chats'),false,'Telegram said: '+r.error);
    if(r.msg)return say($('chats'),false,r.msg);
    if(!r.chats.length)return say($('chats'),false,'No messages yet. Send your bot a message in Telegram, then try again.');
    $('chats').className='msg';$('chats').innerHTML='Tap your name: '+r.chats.map(c=>`<button type="button" class="chat" data-id="${esc(c.id)}">${esc(c.name||c.id)} (${esc(c.id)})</button>`).join('')
  }catch(e){say($('chats'),false,'The hub did not answer.')}};
$('chats').onclick=e=>{const id=e.target.dataset.id;if(id){f.elements.chatId.value=id;say($('chats'),true,'Chat ID filled in. Now send a test message, then Save.')}};
$('test').onclick=async()=>{
  $('test').disabled=true;say($('testMsg'),true,'Sending…');
  try{const r=await post('/api/test');say($('testMsg'),r.ok,r.msg)}catch(e){say($('testMsg'),false,'The hub did not answer.')}
  $('test').disabled=false};
f.onsubmit=async e=>{
  e.preventDefault();$('save').disabled=true;
  const wifi=f.elements.ssid.value;
  try{const r=await post('/api/settings');say($('saveMsg'),r.ok,r.msg);
    if(r.ok){for(const k of['wifiPass','adminPass','botToken'])f.elements[k].value='';
      if(/Joining/.test(r.msg))watchJoin(wifi);else load()}
  }catch(e){say($('saveMsg'),false,'The hub did not answer.')}
  $('save').disabled=false};
$('allow').onclick=async()=>{
  try{const r=await (await fetch('/api/allow-update',{method:'POST',headers:{'X-Hub':'1'}})).json();say($('updateMsg'),r.ok,r.msg)}
  catch(e){say($('updateMsg'),false,'The hub did not answer.')}};
$('update').onclick=()=>{
  const file=$('fw').files[0],m=$('updateMsg');
  if(!file)return say(m,false,'Choose a file first.');
  const d=new FormData(),x=new XMLHttpRequest();d.append('firmware',file);
  $('update').disabled=true;say(m,true,'Sending…');
  x.upload.onprogress=e=>say(m,true,e.loaded<e.total?`Sending… ${Math.round(100*e.loaded/e.total)}%`:'Checking…');
  x.onerror=()=>{$('update').disabled=false;say(m,false,'The connection dropped. The hub keeps its old firmware unless it restarts.')};
  x.onload=()=>{let r;try{r=JSON.parse(x.responseText)}catch(e){r={ok:false,msg:'The hub did not accept it.'}}
    say(m,r.ok,r.msg);if(r.ok)watchUpdate();else $('update').disabled=false};
  x.open('POST','/api/update');x.setRequestHeader('X-Hub','1');x.send(d)};
// Waits for the restarted hub to answer, then shows which build it runs.
function watchUpdate(){let n=0;const m=$('updateMsg'),t=setInterval(async()=>{n++;
  try{const s=await (await fetch('/api/status',{signal:AbortSignal.timeout(2500)})).json();
    if(s.uptime<120){clearInterval(t);$('build').textContent=s.build;$('update').disabled=false;say(m,true,'Updated. Now running '+s.build+'.');return}}catch(e){}
  if(n>30){clearInterval(t);$('update').disabled=false;say(m,false,'The hub has not come back yet. Check its screen.')}},3000)}
// After a Wi-Fi change, report where the hub went. On the setup network this
// page stays reachable until the hub closes it.
function watchJoin(ssid){let n=0;const t=setInterval(async()=>{n++;
  try{const s=await (await fetch('/api/status')).json();
    if(s.wifi.ip&&s.wifi.ssid==ssid){clearInterval(t);say($('saveMsg'),true,`Joined ${ssid}. The hub is at http://lora-hub.local or http://${s.wifi.ip}. Switch your phone back to your home Wi-Fi.`);return}}catch(e){}
  if(n>45){clearInterval(t);say($('saveMsg'),false,`Could not join ${ssid} yet. Check the password. The setup network reopens 2 min after a failed join.`)}},2000)}
load();
</script>
</body>
</html>
)HTML";

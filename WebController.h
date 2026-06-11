#pragma once
// [FIX #5] File ini di-rename dari WebServer.h -> WebController.h
// untuk menghindari konflik nama dengan library ESP32 bawaan.

#include <WebServer.h>
#include <ArduinoJson.h>
#include "Config.h"

WebServer server(80);

// ---------- HTML Web UI (Redesigned HUD) ----------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no,viewport-fit=cover">
<title>HEXAPOD</title>
<link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@400;600;900&family=Share+Tech+Mono&display=swap" rel="stylesheet">
<style>
:root {
  --bg:      #05070f;
  --panel:   #0b0f1a;
  --border:  #1a2535;
  --accent:  #00e5ff;
  --purple:  #7c3aed;
  --green:   #00ff9d;
  --red:     #ff3b5c;
  --text:    #c8d6e5;
  --dim:     #3d5068;
}
* { box-sizing:border-box; margin:0; padding:0; -webkit-tap-highlight-color:transparent; }
html, body { height:100%; }
body {
  background:var(--bg);
  color:var(--text);
  font-family:'Share Tech Mono','Courier New',monospace;
  min-height:100dvh;
  display:flex;
  flex-direction:column;
  align-items:center;
  padding:10px 10px env(safe-area-inset-bottom,10px);
  gap:8px;
  overflow-x:hidden;
}
/* scanline */
body::before {
  content:'';
  position:fixed; inset:0; pointer-events:none; z-index:0;
  background:repeating-linear-gradient(0deg,transparent,transparent 3px,rgba(0,229,255,.012) 3px,rgba(0,229,255,.012) 4px);
}
/* corner decoration */
.corner-tl,.corner-br {
  position:fixed; width:60px; height:60px; pointer-events:none; z-index:0;
}
.corner-tl { top:0; left:0;
  border-top:1px solid rgba(0,229,255,.2); border-left:1px solid rgba(0,229,255,.2); }
.corner-br { bottom:0; right:0;
  border-bottom:1px solid rgba(0,229,255,.2); border-right:1px solid rgba(0,229,255,.2); }

/* ── HEADER ── */
.header {
  width:100%; max-width:420px;
  display:flex; align-items:center; justify-content:space-between;
  position:relative; z-index:1;
}
.title {
  font-family:'Orbitron',monospace; font-weight:900;
  font-size:1.15rem; letter-spacing:5px;
  color:var(--accent);
  text-shadow:0 0 18px rgba(0,229,255,.55),0 0 40px rgba(0,229,255,.2);
}
.conn-row { display:flex; align-items:center; gap:6px; }
.conn-label { font-size:.55rem; letter-spacing:2px; color:var(--dim); }
.dot {
  width:7px; height:7px; border-radius:50%;
  background:var(--green); box-shadow:0 0 7px var(--green);
  animation:blink 2s ease-in-out infinite;
}
.dot.off { background:var(--red); box-shadow:0 0 7px var(--red); animation:none; }
@keyframes blink { 0%,100%{opacity:1} 50%{opacity:.35} }

/* ── MODE BADGE ── */
.mode-badge {
  width:100%; max-width:420px; z-index:1;
  text-align:center;
  font-family:'Orbitron',monospace; font-size:.65rem; font-weight:600;
  letter-spacing:3px;
  padding:5px 0;
  border:1px solid var(--border); border-radius:5px;
  background:rgba(0,229,255,.05);
  color:var(--dim);
  transition:color .25s,border-color .25s,background .25s,box-shadow .25s;
}
.mode-badge.live {
  color:var(--accent); border-color:var(--accent);
  background:rgba(0,229,255,.08);
  box-shadow:0 0 12px rgba(0,229,255,.15);
}

/* ── PANEL ── */
.panel {
  width:100%; max-width:420px; z-index:1;
  background:var(--panel);
  border:1px solid var(--border); border-radius:10px;
  padding:12px;
}
.panel-label {
  font-size:.55rem; letter-spacing:3px; color:var(--dim);
  margin-bottom:10px; text-transform:uppercase;
}

/* ── D-PAD ── */
.dpad-wrap {
  display:flex; align-items:center; justify-content:center; gap:8px;
}
.dpad {
  display:grid;
  grid-template-columns:repeat(3,64px);
  grid-template-rows:repeat(3,64px);
  gap:5px;
}
.db {
  background:rgba(255,255,255,.04);
  border:1px solid var(--border); border-radius:10px;
  color:var(--text); font-size:1.2rem;
  display:flex; align-items:center; justify-content:center;
  cursor:pointer; transition:all .1s;
  user-select:none; touch-action:none;
}
.db:active, .db.on {
  background:rgba(0,229,255,.18);
  border-color:var(--accent); color:var(--accent);
  box-shadow:0 0 14px rgba(0,229,255,.3);
  transform:scale(.94);
}
.db.stop {
  font-family:'Orbitron',monospace; font-size:.65rem; font-weight:700;
  letter-spacing:1px;
  background:rgba(255,59,92,.07); border-color:rgba(255,59,92,.35); color:var(--red);
}
.db.stop:active {
  background:rgba(255,59,92,.22); border-color:var(--red);
  box-shadow:0 0 14px rgba(255,59,92,.35);
}
.db.empty { background:transparent; border-color:transparent; cursor:default; }

/* rotate column */
.rot-col { display:flex; flex-direction:column; gap:5px; }
.rb {
  width:52px; height:52px;
  background:rgba(255,255,255,.04);
  border:1px solid var(--border); border-radius:10px;
  color:var(--text); font-size:1rem;
  display:flex; flex-direction:column; align-items:center; justify-content:center;
  gap:2px; cursor:pointer; transition:all .1s;
  user-select:none; touch-action:none;
}
.rb .rl { font-size:.48rem; letter-spacing:1px; color:var(--dim); }
.rb:active, .rb.on {
  background:rgba(124,58,237,.22);
  border-color:var(--purple); color:var(--purple);
  box-shadow:0 0 14px rgba(124,58,237,.3);
  transform:scale(.94);
}

/* ── ACTIONS ── */
.act-grid {
  display:grid; grid-template-columns:repeat(5,1fr); gap:7px;
}
.ab {
  padding:10px 4px 8px;
  background:rgba(255,255,255,.04);
  border:1px solid var(--border); border-radius:8px;
  color:var(--text); cursor:pointer;
  display:flex; flex-direction:column; align-items:center; gap:4px;
  transition:all .15s; user-select:none; touch-action:manipulation;
}
.ab .ai { font-size:1.05rem; }
.ab .al { font-size:.52rem; letter-spacing:1.5px; color:var(--dim); }
.ab:active { transform:scale(.93); background:rgba(0,229,255,.1); border-color:var(--accent); }
.ab.on {
  background:rgba(0,255,157,.1); border-color:var(--green);
  color:var(--green); box-shadow:0 0 10px rgba(0,255,157,.2);
}
.ab.on .al { color:var(--green); }

/* ── IMU ── */
.imu-wrap { display:flex; align-items:center; gap:12px; }
.imu-side { flex:1; display:flex; flex-direction:column; gap:8px; }
.imu-field {}
.imu-key { font-size:.52rem; letter-spacing:3px; color:var(--dim); margin-bottom:3px; }
.imu-val { font-family:'Orbitron',monospace; font-size:.95rem; color:var(--accent); }
.bar-track { height:3px; background:var(--border); border-radius:2px; margin-top:5px; overflow:hidden; }
.bar-fill { height:100%; width:50%; border-radius:2px;
            background:linear-gradient(90deg,var(--accent),var(--green));
            transition:width .15s; }

/* ── LOG ── */
#log { height:56px; overflow-y:auto; font-size:.62rem; line-height:1.7;
        scrollbar-width:thin; scrollbar-color:var(--border) transparent; }
.le { padding-left:6px; border-left:2px solid var(--border); color:rgba(200,214,229,.5); }
.le.ok { border-left-color:rgba(0,255,157,.5); color:rgba(0,255,157,.7); }
.le.er { border-left-color:var(--red); color:rgba(255,59,92,.8); }
</style>
</head>
<body>
<div class="corner-tl"></div>
<div class="corner-br"></div>

<!-- header -->
<div class="header">
  <div class="title">&#11042; HEXAPOD</div>
  <div class="conn-row">
    <span class="conn-label" id="cl">ONLINE</span>
    <div class="dot" id="cd"></div>
  </div>
</div>

<!-- mode -->
<div class="mode-badge" id="mb">MODE&nbsp;:&nbsp;STOP</div>

<!-- movement -->
<div class="panel">
  <div class="panel-label">// MOVEMENT</div>
  <div class="dpad-wrap">

    <div class="rot-col">
      <div class="rb" id="btn-Q"
           ontouchstart="hold('Q')" ontouchend="rel()"
           onmousedown="hold('Q')" onmouseup="rel()">
        &#8634;<span class="rl">KIRI</span>
      </div>
      <div class="rb" id="btn-E"
           ontouchstart="hold('E')" ontouchend="rel()"
           onmousedown="hold('E')" onmouseup="rel()">
        &#8635;<span class="rl">KANAN</span>
      </div>
    </div>

    <div class="dpad">
      <div class="db empty"></div>
      <div class="db" id="btn-F"
           ontouchstart="hold('F')" ontouchend="rel()"
           onmousedown="hold('F')" onmouseup="rel()">&#9650;</div>
      <div class="db empty"></div>
      <div class="db" id="btn-L"
           ontouchstart="hold('L')" ontouchend="rel()"
           onmousedown="hold('L')" onmouseup="rel()">&#9664;</div>
      <div class="db stop" onclick="send('S')">STOP</div>
      <div class="db" id="btn-R"
           ontouchstart="hold('R')" ontouchend="rel()"
           onmousedown="hold('R')" onmouseup="rel()">&#9654;</div>
      <div class="db empty"></div>
      <div class="db" id="btn-B"
           ontouchstart="hold('B')" ontouchend="rel()"
           onmousedown="hold('B')" onmouseup="rel()">&#9660;</div>
      <div class="db empty"></div>
    </div>

  </div>
</div>

<!-- actions -->
<div class="panel">
  <div class="panel-label">// ACTIONS</div>
  <div class="act-grid">
    <div class="ab" id="btn-bal" onclick="togBal()">
      <span class="ai">&#9878;</span><span class="al">BALANCE</span>
    </div>
    <div class="ab" id="btn-ter" onclick="togTer()">
      <span class="ai">&#9968;</span><span class="al">TERRAIN</span>
    </div>
    <div class="ab" onclick="send('D')">
      <span class="ai">&#128131;</span><span class="al">DANCE</span>
    </div>
    <div class="ab" onclick="send('A')">
      <span class="ai">&#129302;</span><span class="al">AUTO</span>
    </div>
    <div class="ab" onclick="send('C')">
      <span class="ai">&#128295;</span><span class="al">CALIB</span>
    </div>
  </div>
</div>

<!-- IMU -->
<div class="panel">
  <div class="panel-label">// IMU &middot; ORIENTATION</div>
  <div class="imu-wrap">
    <div class="imu-side">
      <div class="imu-field">
        <div class="imu-key">PITCH</div>
        <div class="imu-val"><span id="ip">0.0</span>&deg;</div>
        <div class="bar-track"><div class="bar-fill" id="bp"></div></div>
      </div>
      <div class="imu-field">
        <div class="imu-key">ROLL</div>
        <div class="imu-val"><span id="ir">0.0</span>&deg;</div>
        <div class="bar-track"><div class="bar-fill" id="br2"></div></div>
      </div>
    </div>
    <canvas id="hz" width="86" height="86"></canvas>
  </div>
</div>

<!-- log -->
<div class="panel">
  <div class="panel-label">// LOG</div>
  <div id="log"></div>
</div>

<script>
var balOn=false,terOn=false,holdCmd=null,holdTmr=null;

function ts(){
  var d=new Date();
  return ('0'+d.getHours()).slice(-2)+':'+('0'+d.getMinutes()).slice(-2)+':'+('0'+d.getSeconds()).slice(-2);
}
function addLog(msg,cls){
  var el=document.getElementById('log');
  var d=document.createElement('div');
  d.className='le '+(cls||'');
  d.textContent=ts()+'  '+msg;
  el.appendChild(d);
  while(el.children.length>22)el.removeChild(el.firstChild);
  el.scrollTop=el.scrollHeight;
}
function setMode(m){
  var b=document.getElementById('mb');
  b.textContent='MODE : '+m;
  b.className='mode-badge'+(m==='STOP'?'':' live');
}
function setOnline(v){
  document.getElementById('cd').className='dot'+(v?'':' off');
  document.getElementById('cl').textContent=v?'ONLINE':'OFFLINE';
}
function send(c){
  fetch('/cmd?c='+c)
    .then(function(r){return r.json();})
    .then(function(d){setMode(d.mode);addLog(c+' ['+d.mode+']','ok');setOnline(true);})
    .catch(function(){addLog('gagal: '+c,'er');setOnline(false);});
}
function hold(c){
  btnOn(c,true);
  send(c);
  clearInterval(holdTmr);
  holdCmd=c;
  holdTmr=setInterval(function(){send(holdCmd);},160);
}
function rel(){
  clearInterval(holdTmr);
  holdCmd=null;
  send('S');
  ['F','B','L','R','Q','E'].forEach(function(x){btnOn(x,false);});
}
function btnOn(c,v){
  var el=document.getElementById('btn-'+c);
  if(el)el.classList.toggle('on',v);
}
function togBal(){
  balOn=!balOn;
  document.getElementById('btn-bal').classList.toggle('on',balOn);
  send(balOn?'V':'v');
}
function togTer(){
  terOn=!terOn;
  document.getElementById('btn-ter').classList.toggle('on',terOn);
  send(terOn?'T':'t');
}

// Horizon canvas
var cv=document.getElementById('hz');
var cx=cv.getContext('2d');
function drawHz(pitch,roll){
  var w=cv.width,h=cv.height,mx=w/2,my=h/2,r=36;
  cx.clearRect(0,0,w,h);
  cx.save();
  cx.beginPath();cx.arc(mx,my,r,0,Math.PI*2);cx.clip();
  var dy=pitch/30*r,ang=-roll*Math.PI/180;
  cx.save();
  cx.translate(mx,my+dy);cx.rotate(ang);
  cx.fillStyle='#08112a';cx.fillRect(-60,-60,120,60);
  cx.fillStyle='#120a05';cx.fillRect(-60,0,120,60);
  cx.strokeStyle='rgba(0,229,255,.45)';cx.lineWidth=1;
  cx.beginPath();cx.moveTo(-60,0);cx.lineTo(60,0);cx.stroke();
  // degree tick marks
  cx.strokeStyle='rgba(0,229,255,.2)';cx.lineWidth=.5;
  [-20,-10,10,20].forEach(function(deg){
    var py=deg/30*r;
    cx.beginPath();cx.moveTo(-14,py);cx.lineTo(14,py);cx.stroke();
  });
  cx.restore();cx.restore();
  // ring
  cx.beginPath();cx.arc(mx,my,r,0,Math.PI*2);
  cx.strokeStyle='#1e2d3d';cx.lineWidth=2;cx.stroke();
  // crosshair
  cx.strokeStyle='rgba(0,229,255,.75)';cx.lineWidth=1;
  cx.beginPath();
  cx.moveTo(mx-10,my);cx.lineTo(mx-4,my);
  cx.moveTo(mx+4,my);cx.lineTo(mx+10,my);
  cx.moveTo(mx,my-10);cx.lineTo(mx,my-4);
  cx.moveTo(mx,my+4);cx.lineTo(mx,my+10);
  cx.stroke();
  // center dot
  cx.beginPath();cx.arc(mx,my,2,0,Math.PI*2);
  cx.fillStyle='var(--accent)';cx.fill();
}
drawHz(0,0);

function setBar(id,val,range){
  var pct=50+(val/range)*50;
  document.getElementById(id).style.width=Math.max(0,Math.min(100,pct))+'%';
}

// Poll
setInterval(function(){
  fetch('/status')
    .then(function(r){return r.json();})
    .then(function(d){
      document.getElementById('ip').textContent=d.pitch.toFixed(1);
      document.getElementById('ir').textContent=d.roll.toFixed(1);
      setBar('bp',d.pitch,30);
      setBar('br2',d.roll,30);
      drawHz(d.pitch,d.roll);
      setMode(d.mode);
      setOnline(true);
    })
    .catch(function(){setOnline(false);});
},300);
</script>
</body>
</html>
)rawliteral";

// ---------- Handler ----------
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCmd() {
  if (!server.hasArg("c")) { server.send(400, "text/plain", "Missing cmd"); return; }
  char c = server.arg("c")[0];
  processCommand(c);

  StaticJsonDocument<64> doc;
  switch (currentMode) {
    case STOP:         doc["mode"] = "STOP";         break;
    case FORWARD:      doc["mode"] = "MAJU";          break;
    case BACKWARD:     doc["mode"] = "MUNDUR";        break;
    case ROTATE_LEFT:  doc["mode"] = "ROTATE KIRI";  break;
    case ROTATE_RIGHT: doc["mode"] = "ROTATE KANAN"; break;
    case TURN_LEFT:    doc["mode"] = "BELOK KIRI";   break;
    case TURN_RIGHT:   doc["mode"] = "BELOK KANAN";  break;
    case DANCE:        doc["mode"] = "DANCE";         break;
    case CALIBRATE:    doc["mode"] = "KALIBRASI";    break;
    case AUTO:         doc["mode"] = "AUTO";          break;
    default:           doc["mode"] = "?";             break;
  }
  String resp;
  serializeJson(doc, resp);
  server.send(200, "application/json", resp);
}

void handleStatus() {
  StaticJsonDocument<128> doc;
  doc["pitch"] = pitchFiltered;
  doc["roll"]  = rollFiltered;
  switch (currentMode) {
    case STOP:         doc["mode"] = "STOP";         break;
    case FORWARD:      doc["mode"] = "MAJU";          break;
    case BACKWARD:     doc["mode"] = "MUNDUR";        break;
    case ROTATE_LEFT:  doc["mode"] = "ROTATE KIRI";  break;
    case ROTATE_RIGHT: doc["mode"] = "ROTATE KANAN"; break;
    case TURN_LEFT:    doc["mode"] = "BELOK KIRI";   break;
    case TURN_RIGHT:   doc["mode"] = "BELOK KANAN";  break;
    case DANCE:        doc["mode"] = "DANCE";         break;
    case CALIBRATE:    doc["mode"] = "KALIBRASI";    break;
    case AUTO:         doc["mode"] = "AUTO";          break;
    default:           doc["mode"] = "?";             break;
  }
  String resp;
  serializeJson(doc, resp);
  server.send(200, "application/json", resp);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void initWebServer() {
  server.on("/",       handleRoot);
  server.on("/cmd",    handleCmd);
  server.on("/status", handleStatus);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server aktif.");
}

// [FIX #6] handleWebServer() dipanggil SETIAP loop()
void handleWebServer() {
  server.handleClient();
}

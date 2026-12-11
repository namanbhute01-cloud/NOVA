#include "Dashboard.h"

// This is an additive ESP8266 feature. It is not part of the supplied NWatch
// 6.7.2 source and never alters the original built-in watch faces/assets.
const char DASHBOARD_HTML[] PROGMEM = R"NWHTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#080b0e">
<title>N-WATCH ESP8266</title>
<style>
:root{
  color-scheme:dark;
  --bg:#080b0e;--panel:#111821;--panel2:#16202b;--line:#2a3644;
  --fg:#e8eef6;--muted:#8fa3b8;--accent:#5be3b0;--accent2:#8cc8ff;
  --warn:#ffbf66;--bad:#ff7373;--radius:16px;
}
*{box-sizing:border-box}
html,body{margin:0;padding:0;background:var(--bg);color:var(--fg)}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;line-height:1.45;
  padding-bottom:calc(28px + env(safe-area-inset-bottom));}
header{position:sticky;top:0;z-index:20;background:rgba(8,11,14,.94);
  backdrop-filter:blur(10px);border-bottom:1px solid var(--line);}
.bar{max-width:760px;margin:0 auto;padding:12px 16px;display:flex;align-items:center;gap:10px;}
.brand{font-weight:800;letter-spacing:.14em;font-size:15px;color:var(--accent);}
.sub{color:var(--muted);font-size:12px;margin-left:auto;}
.dot{width:8px;height:8px;border-radius:50%;background:var(--bad);display:inline-block;margin-right:6px}
.dot.on{background:var(--accent);box-shadow:0 0 10px var(--accent)}
nav{max-width:760px;margin:0 auto;display:flex;gap:6px;overflow-x:auto;
  padding:0 12px 10px;scrollbar-width:none;}
nav::-webkit-scrollbar{display:none}
nav button{flex:0 0 auto;background:var(--panel);border:1px solid var(--line);color:var(--muted);
  border-radius:999px;padding:8px 14px;font-size:13px;font-weight:600;cursor:pointer;}
nav button.on{background:var(--accent);color:#04110c;border-color:var(--accent);}
main{max-width:760px;margin:0 auto;padding:16px;}
section{display:none;animation:fade .18s ease}
section.active{display:block}
@keyframes fade{from{opacity:.3;transform:translateY(4px)}to{opacity:1;transform:none}}
h1,h2,h3{margin:0 0 8px;line-height:1.2}
h1{font-size:18px}
h2{font-size:15px;color:var(--accent2);letter-spacing:.04em;text-transform:uppercase}
p{margin:8px 0;color:var(--muted);font-size:13px}
.clockcard{background:linear-gradient(150deg,#14202b,#0c131a 65%);
  border:1px solid var(--line);border-radius:var(--radius);padding:22px 18px;margin-bottom:14px;}
#bigTime{font-size:64px;font-weight:800;letter-spacing:-.04em;line-height:1;
  font-variant-numeric:tabular-nums;color:#fff;}
#bigDate{color:var(--muted);font-size:14px;margin-top:8px;font-variant-numeric:tabular-nums;}
.pills{display:flex;gap:8px;flex-wrap:wrap;margin-top:14px}
.pill{font-size:12px;font-weight:700;border:1px solid var(--line);border-radius:999px;
  padding:5px 10px;color:var(--accent);background:#0b1218}
.pill.alt{color:var(--accent2)}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;}
.card{background:var(--panel);border:1px solid var(--line);border-radius:13px;padding:12px 13px;min-width:0}
.card .k{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.08em}
.card .v{display:block;margin-top:4px;font-size:14px;font-weight:650;overflow-wrap:anywhere}
.card .v.small{font-size:12px;font-weight:500;color:#c6d3e1}
.panel{background:var(--panel);border:1px solid var(--line);border-radius:var(--radius);
  padding:16px;margin-bottom:14px}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;
  padding:10px 0;border-bottom:1px solid #1c2530}
.row:last-child{border-bottom:0}
.row label,.row .lab{font-size:14px;font-weight:600}
.hint{color:var(--muted);font-size:12px}
button.btn{background:var(--panel2);border:1px solid var(--line);color:var(--fg);
  border-radius:11px;padding:11px 14px;font-size:14px;font-weight:700;cursor:pointer;}
button.btn:active{transform:scale(.98)}
button.btn.primary{background:var(--accent);color:#04110c;border-color:var(--accent)}
button.btn.danger{background:#2b171a;color:var(--bad);border-color:#542a30}
button.btn.ghost{background:transparent}
button.btn:disabled{opacity:.45}
input,select{background:#0c131a;border:1px solid var(--line);color:var(--fg);
  border-radius:10px;padding:10px 11px;font-size:16px;min-width:0;max-width:100%;}
input[type=checkbox]{width:22px;height:22px;accent-color:var(--accent)}
input[type=range]{padding:0;accent-color:var(--accent);width:100%}
.actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
.actions .btn{flex:1 1 130px}
.faces{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}
.face{display:flex;align-items:center;gap:10px;background:var(--panel);
  border:1px solid var(--line);border-radius:12px;padding:12px;color:var(--fg);
  font-weight:700;font-size:14px;cursor:pointer;text-align:left}
.face span{display:grid;place-items:center;width:26px;height:26px;border-radius:8px;
  background:#0c131a;color:var(--muted);font-size:11px;flex:0 0 26px}
.face.on{border-color:var(--accent);background:#0e211b;color:var(--accent)}
.face.on span{background:var(--accent);color:#04110c}
.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:9px;margin-top:8px}
.pad .btn{min-height:58px;font-size:16px}
.pad .wide{grid-column:span 3}
.arrowrow{display:flex;justify-content:space-between;margin-top:6px}
.split{display:grid;grid-template-columns:1fr 1fr;gap:10px}
@media(max-width:420px){
  #bigTime{font-size:54px}
  .grid{grid-template-columns:1fr 1fr}
  .split{grid-template-columns:1fr}
  .faces{grid-template-columns:1fr}
}
.note{border-left:3px solid var(--warn);background:#1a1510;color:#e8d7bd;
  border-radius:8px;padding:10px 12px;font-size:12px;margin:12px 0}
.tag{font-size:10px;text-transform:uppercase;letter-spacing:.09em;color:var(--muted);
  border:1px solid var(--line);border-radius:6px;padding:2px 6px;margin-left:6px}
#wpCanvas{width:100%;max-width:320px;image-rendering:pixelated;background:#000;
  border:1px solid var(--line);border-radius:10px;display:block;margin:12px auto;}
#toast{position:fixed;left:50%;bottom:calc(18px + env(safe-area-inset-bottom));
  transform:translate(-50%,20px);background:#e8eef6;color:#04110c;font-weight:700;
  font-size:13px;padding:10px 16px;border-radius:999px;opacity:0;pointer-events:none;
  transition:.2s;z-index:50;max-width:90vw;text-align:center;}
#toast.show{opacity:1;transform:translate(-50%,0)}
#toast.bad{background:var(--bad);color:#180607}
.sw{font-variant-numeric:tabular-nums;font-size:26px;font-weight:800;letter-spacing:.02em}
footer{max-width:760px;margin:20px auto 0;padding:0 16px;color:#5e7084;font-size:11px;text-align:center}
a{color:var(--accent2)}
</style>
</head>
<body>
<header>
  <div class="bar">
    <span class="brand">N-WATCH</span>
    <span class="sub" id="conn"><span class="dot" id="dot"></span><span id="connText">offline</span></span>
  </div>
  <nav id="tabs">
    <button data-tab="home" class="on">Home</button>
    <button data-tab="faces">Watch Faces</button>
    <button data-tab="controls">Controls</button>
    <button data-tab="settings">Settings</button>
    <button data-tab="apps">Apps</button>
    <button data-tab="wallpapers">Wallpapers</button>
  </nav>
</header>
<main>
  <section id="tab-home" class="active">
    <div class="clockcard">
      <div id="bigTime">--:--:--</div>
      <div id="bigDate">waiting for watch...</div>
      <div class="pills">
        <span class="pill" id="pillFace">Face -</span>
        <span class="pill alt" id="pillScreen">Screen -</span>
        <span class="pill alt" id="pillSleep">Display -</span>
      </div>
    </div>
    <div class="grid">
      <div class="card"><span class="k">AP status</span><span class="v" id="statAp">-</span><span class="v small" id="statApIp">-</span></div>
      <div class="card"><span class="k">Home Wi-Fi</span><span class="v" id="statSta">-</span><span class="v small" id="statStaIp">-</span></div>
      <div class="card"><span class="k">Free heap</span><span class="v" id="statHeap">-</span><span class="v small" id="statFps">-</span></div>
      <div class="card"><span class="k">RTC</span><span class="v" id="statRtc">-</span><span class="v small" id="statUp">-</span></div>
      <div class="card"><span class="k">Wallpaper</span><span class="v" id="statWp">-</span><span class="v small">Additive feature</span></div>
      <div class="card"><span class="k">Stopwatch</span><span class="v" id="statSw">-</span><span class="v small">Original app</span></div>
    </div>
    <div class="actions">
      <button class="btn primary" id="homeSync">Sync phone time</button>
      <button class="btn" id="homeNextFace">Next face</button>
    </div>
    <p>Dashboard and watch controls use the same navigation state machine. Pull status every few seconds; the AP stays on even when home Wi-Fi is absent.</p>
  </section>

  <section id="tab-faces">
    <h1>11 original watch faces</h1>
    <p>Source order from NWatch 6.7.2. Tapping a face changes the physical OLED immediately and plays the original face selector transition.</p>
    <div class="faces" id="faceGrid">
      <button class="face" data-face="0"><span>01</span>NORMAL</button>
      <button class="face" data-face="1"><span>02</span>SCAN</button>
      <button class="face" data-face="2"><span>03</span>ANALOG</button>
      <button class="face" data-face="3"><span>04</span>PIXEL</button>
      <button class="face" data-face="4"><span>05</span>MINIMAL</button>
      <button class="face" data-face="5"><span>06</span>DATA</button>
      <button class="face" data-face="6"><span>07</span>RAIN</button>
      <button class="face" data-face="7"><span>08</span>MATRIX</button>
      <button class="face" data-face="8"><span>09</span>CLOCK</button>
      <button class="face" data-face="9"><span>10</span>BIGTIME</button>
      <button class="face" data-face="10"><span>11</span>CUBE</button>
    </div>
    <div class="panel" style="margin-top:14px">
      <h2>Selection</h2>
      <p id="faceNow">Current: -</p>
      <div class="actions">
        <button class="btn" id="facePrev">LEFT / previous</button>
        <button class="btn" id="faceNext">RIGHT / next</button>
      </div>
    </div>
  </section>

  <section id="tab-controls">
    <h1>Virtual controls</h1>
    <p>These call the same dispatcher as the original buttons would. SELECT opens menus, RIGHT/LEFT move, BACK goes up one level, HOME returns to the watch.</p>
    <div class="panel">
      <div class="pad">
        <button class="btn" data-nav="LEFT">LEFT</button>
        <button class="btn primary" data-nav="SELECT">SELECT</button>
        <button class="btn" data-nav="RIGHT">RIGHT</button>
        <button class="btn" data-nav="BACK">BACK</button>
        <button class="btn" data-nav="LONG_BACK" data-wide="1">HOME</button>
      </div>
    </div>
    <div class="panel">
      <h2>On-device menus</h2>
      <p>SETTINGS, STOPWATCH, GAMES, ALARMS, CONNECT, APPS and EXIT are reachable by moving the cursor and pressing SELECT. CONNECT is now a Wi-Fi/connection status screen.</p>
      <div class="actions">
        <button class="btn" data-open="MENU">Open main menu</button>
        <button class="btn" data-open="APPS">Open apps</button>
        <button class="btn" data-open="GAMES">Open games</button>
        <button class="btn" data-open="SETTINGS">Open settings</button>
        <button class="btn" data-open="ALARMS">Open alarms</button>
        <button class="btn" data-open="CONNECTION">Connection status</button>
      </div>
    </div>
    <p class="hint">Large controls are intentional for phone use. No physical button is required for this build.</p>
  </section>

  <section id="tab-settings">
    <h1>Settings</h1>
    <div class="panel">
      <h2>Time</h2>
      <p id="deviceTime">Device time: -</p>
      <div class="actions">
        <button class="btn primary" id="syncTime">Sync phone time now</button>
        <button class="btn" id="syncTz">Sync timezone only</button>
      </div>
      <div class="row" style="margin-top:10px;border-top:1px solid #1c2530;padding-top:14px">
        <label for="manualTime">Manual local time</label>
        <input type="datetime-local" id="manualTime" step="60">
      </div>
      <div class="actions"><button class="btn" id="setManualTime">Set manual time</button></div>
    </div>
    <div class="panel">
      <h2>Display</h2>
      <div class="row"><label for="brightness">Brightness</label>
        <select id="brightness"><option value="0">Dim</option><option value="1">Low</option><option value="2">Medium</option><option value="3">High</option></select></div>
      <div class="row"><label for="invert">Invert display</label><input type="checkbox" id="invert"></div>
      <div class="row"><label for="fps">Show FPS overlay</label><input type="checkbox" id="fps"></div>
      <div class="row"><label for="sleepMode">Sleep timeout</label>
        <select id="sleepMode"><option value="0">5 seconds</option><option value="1">10 seconds</option><option value="2">20 seconds</option><option value="3">5 minutes</option><option value="4">10 minutes</option><option value="5">Always on</option></select></div>
      <p class="hint">Sleep turns the OLED panel off only. The AP, web server and clock continue running.</p>
    </div>
    <div class="panel">
      <h2>Alarm</h2>
      <div class="row"><label for="alarmEnabled">Alarm enabled</label><input type="checkbox" id="alarmEnabled"></div>
      <div class="row"><label for="alarmTime">Alarm time</label><input type="time" id="alarmTime"></div>
      <p class="hint">Visual only: the original firmware has no buzzer. This port flashes/inverts the OLED at the alarm minute.</p>
    </div>
    <div class="actions"><button class="btn primary" id="saveSettings">Apply display + alarm</button></div>
    <div class="panel" style="margin-top:14px">
      <h2>Home Wi-Fi (STA)</h2>
      <p>Optional. The N-WATCH AP stays available whether these credentials are blank, wrong or the router is offline.</p>
      <label for="wifiSsid">SSID</label>
      <input id="wifiSsid" maxlength="32" autocomplete="off" style="width:100%;margin:6px 0 12px">
      <label for="wifiPass">Password</label>
      <input id="wifiPass" type="password" maxlength="64" autocomplete="new-password" style="width:100%;margin:6px 0 4px">
      <p class="hint">Password is stored on the watch, never returned by status JSON and never printed to Serial.</p>
      <div class="row"><span class="lab">STA status</span><span id="wifiStaState" class="hint">-</span></div>
      <div class="actions">
        <button class="btn" id="saveWifi">Save Wi-Fi</button>
        <button class="btn danger" id="clearWifi">Forget Wi-Fi</button>
      </div>
    </div>
    <p class="hint">The N-WATCH AP password is used as the local write token on this prototype. It protects write requests from cross-origin pages, but it is not strong security. Never expose this device to the public internet.</p>
  </section>

  <section id="tab-apps">
    <h1>Apps and alarm</h1>
    <p>Open the original app screens through the on-device state machine.</p>
    <div class="panel">
      <div class="actions">
        <button class="btn" data-open="STOPWATCH">Stopwatch</button>
        <button class="btn" data-open="CALC">Calculator</button>
        <button class="btn" data-open="TORCH">OLED torch</button>
        <button class="btn" data-open="BREAKOUT">Breakout</button>
        <button class="btn" data-open="CARDODGE">Car Dodge</button>
        <button class="btn" data-open="ALARMS">Alarm</button>
      </div>
    </div>
    <div class="panel">
      <h2>Stopwatch</h2>
      <div class="sw" id="swView">00:00.00</div>
      <div class="actions">
        <button class="btn" data-sw="start">Start</button>
        <button class="btn" data-sw="stop">Stop</button>
        <button class="btn danger" data-sw="reset">Reset</button>
      </div>
    </div>
    <div class="panel">
      <h2>Game pad</h2>
      <p>Breakout and Car Dodge use LEFT/RIGHT. SELECT or BACK leaves a game.</p>
      <div class="pad">
        <button class="btn" data-nav="LEFT">LEFT</button>
        <button class="btn primary" data-nav="SELECT">SELECT</button>
        <button class="btn" data-nav="RIGHT">RIGHT</button>
        <button class="btn wide" data-nav="BACK">BACK</button>
      </div>
    </div>
    <div class="note"><strong>Torch:</strong> this is the OLED full-white/strobe app from upstream. There is no external flashlight LED or buzzer on this hardware, and this port does not pretend otherwise.</div>
  </section>

  <section id="tab-wallpapers">
    <h1>Wallpapers <span class="tag">ESP8266 addition</span></h1>
    <p>Upload an image, convert it in your phone browser to a 128x64 one-bit bitmap, and show it from the optional wallpaper screen. Built-in faces, icons and assets are never overwritten.</p>
    <div class="panel">
      <label for="wpFile">Choose image</label>
      <input type="file" id="wpFile" accept="image/*" style="width:100%;margin:8px 0 12px">
      <div class="row"><label for="wpThreshold">Threshold</label><input type="range" id="wpThreshold" min="8" max="248" value="128" style="max-width:220px"></div>
      <div class="row"><label for="wpInvert">Invert pixels</label><input type="checkbox" id="wpInvert"></div>
      <canvas id="wpCanvas" width="128" height="64"></canvas>
      <div class="actions">
        <button class="btn primary" id="wpUpload" disabled>Upload 1024-byte bitmap</button>
        <button class="btn" id="wpApply">Show on watch</button>
        <button class="btn danger" id="wpRemove">Remove wallpaper</button>
      </div>
      <p class="hint">The firmware accepts one fixed-size 128x64 1-bit image in LittleFS at /wallpaper.bin. Upload does not replace or erase original face artwork.</p>
    </div>
    <div class="note">This tab is a new ESP8266-side feature. It is kept separate from the GPLv3 upstream resources and is not part of NWatch 6.7.2.</div>
  </section>
</main>
<footer>N-WATCH ESP8266 1.0.0 &middot; original NWatch by Zak Kemble &middot; ESP32-C3 rebuild by Huy Vector &middot; GPLv3</footer>
<div id="toast" role="status" aria-live="polite"></div>
<noscript><p style="padding:16px">JavaScript is required for the control dashboard.</p></noscript>
<script>
(function(){
  "use strict";
  var TOKEN = "watch1234";
  var statusData = null;
  var settingsDirty = false;
  var wpImage = null;
  var wpPacked = null;
  var refreshTimer = null;

  function $(id){ return document.getElementById(id); }
  function pad(n){ return String(n).padStart(2,"0"); }
  function toast(message, bad){
    var el = $("toast");
    el.textContent = message;
    el.className = "show" + (bad ? " bad" : "");
    clearTimeout(el._timer);
    el._timer = setTimeout(function(){ el.className = ""; }, 2800);
  }
  async function api(path, body, method){
    var init = { method: method || "POST", headers: { "X-NWATCH-Token": TOKEN } };
    if(body instanceof Uint8Array){
      init.body = body;
      init.headers["Content-Type"] = "application/octet-stream";
    } else if(body !== undefined){
      init.headers["Content-Type"] = "application/json";
      init.body = JSON.stringify(body);
    }
    var res = await fetch(path, init);
    var data = null;
    try { data = await res.json(); } catch(e) {}
    if(!res.ok || !data || data.ok === false){
      throw new Error(data && data.error ? data.error : ("HTTP " + res.status));
    }
    return data;
  }
  async function guarded(fn){
    try { await fn(); }
    catch(e){ toast(e.message || "Request failed", true); }
  }
  function fmtUptime(seconds){
    seconds = Number(seconds) || 0;
    var d = Math.floor(seconds / 86400);
    var h = Math.floor((seconds % 86400) / 3600);
    var m = Math.floor((seconds % 3600) / 60);
    if(d) return d + "d " + h + "h";
    if(h) return h + "h " + m + "m";
    return m + "m";
  }
  function fmtSw(ms){
    ms = Number(ms) || 0;
    var sec = Math.floor(ms / 1000);
    var frac = Math.floor((ms % 1000) / 10);
    var mins = Math.floor(sec / 60);
    var hours = Math.floor(mins / 60);
    if(hours) return pad(hours) + ":" + pad(mins % 60) + ":" + pad(sec % 60);
    return pad(mins % 60) + ":" + pad(sec % 60) + "." + pad(frac);
  }
  function localInputValue(local){
    if(!local || local.length < 16) return "";
    return local.substring(0,10) + "T" + local.substring(11,16);
  }
  function renderStatus(s){
    statusData = s;
    var online = true;
    $("connText").textContent = online ? "online" : "offline";
    $("dot").className = "dot" + (online ? " on" : "");
    var local = (s.time && s.time.local) ? s.time.local : "";
    $("bigTime").textContent = local.length >= 19 ? local.substring(11,19) : "--:--:--";
    $("bigDate").textContent = local.length >= 10 ? local.substring(0,10) : "clock not set";
    $("pillFace").textContent = "Face " + (s.ui.face + 1) + "/11 · " + s.ui.faceName;
    $("pillScreen").textContent = s.ui.screen;
    $("pillSleep").textContent = s.ui.asleep ? "Display asleep" : "Display on";
    $("statAp").textContent = s.network.ap.ssid + (s.network.ap.up ? " up" : " down");
    $("statApIp").textContent = s.network.ap.ip + " · " + s.network.ap.clients + " client(s)";
    $("statSta").textContent = s.network.sta.connected ? "Connected" : (s.network.sta.configured ? "Configured, " + s.network.sta.status : "Not configured");
    $("statStaIp").textContent = s.network.sta.connected ? (s.network.sta.ip + " · " + s.network.sta.rssi + " dBm") : "AP remains active";
    $("statHeap").textContent = Math.round(s.device.heap / 1024) + " KB free";
    $("statFps").textContent = s.device.fps + " render FPS · " + s.device.version;
    $("statRtc").textContent = s.rtc.present ? (s.rtc.valid ? "DS3231 OK" : "DS3231 invalid") : "Not fitted";
    $("statUp").textContent = "Uptime " + fmtUptime(s.device.uptime);
    $("statWp").textContent = s.storage.wallpaper ? "Stored" : "None";
    $("statSw").textContent = s.stopwatch.running ? ("Running " + fmtSw(s.stopwatch.elapsedMs)) : "Idle";
    $("swView").textContent = fmtSw(s.stopwatch.elapsedMs);
    $("deviceTime").textContent = "Device time: " + (local || "-") + " (UTC" + (s.time.tzOffsetMinutes >= 0 ? "+" : "") + (s.time.tzOffsetMinutes / 60) + ")";
    $("wifiStaState").textContent = (s.network.sta.configured ? "configured · " : "not configured · ") + s.network.sta.status;
    $("faceNow").textContent = "Current: " + (s.ui.face + 1) + "/11 · " + s.ui.faceName;
    document.querySelectorAll("[data-face]").forEach(function(b){
      b.classList.toggle("on", Number(b.getAttribute("data-face")) === s.ui.face);
    });
    if(!settingsDirty) hydrateSettings();
    if(!$("manualTime").value) $("manualTime").value = localInputValue(local);
  }
  function hydrateSettings(){
    if(!statusData) return;
    $("brightness").value = String(statusData.ui.brightness);
    $("invert").checked = !!statusData.ui.invert;
    $("fps").checked = !!statusData.ui.fps;
    $("sleepMode").value = String(statusData.ui.sleepMode);
    $("alarmEnabled").checked = !!statusData.alarm.enabled;
    $("alarmTime").value = pad(statusData.alarm.hour) + ":" + pad(statusData.alarm.minute);
  }
  async function refresh(){
    try {
      var res = await fetch("/api/status", { cache: "no-store" });
      if(!res.ok) throw new Error("status " + res.status);
      var data = await res.json();
      renderStatus(data);
    } catch(e) {
      $("connText").textContent = "offline";
      $("dot").className = "dot";
    }
  }
  function showTab(name){
    var valid = ["home","faces","controls","settings","apps","wallpapers"];
    if(valid.indexOf(name) < 0) name = "home";
    document.querySelectorAll("main section").forEach(function(sec){
      sec.classList.toggle("active", sec.id === "tab-" + name);
    });
    document.querySelectorAll("#tabs button").forEach(function(b){
      b.classList.toggle("on", b.getAttribute("data-tab") === name);
    });
    if(name === "settings" && !settingsDirty) hydrateSettings();
    if(location.hash !== "#" + name) history.replaceState(null, "", "#" + name);
  }
  async function nav(command){
    await guarded(async function(){
      await api("/api/navigation", { command: command });
      await refresh();
    });
  }
  async function setFace(index){
    await guarded(async function(){
      await api("/api/watchface", { index: index });
      await refresh();
    });
  }
  async function openScreen(screen){
    await guarded(async function(){
      await api("/api/open", { screen: screen });
      await refresh();
    });
  }
  async function setTimeFromDate(date){
    if(!(date instanceof Date) || isNaN(date.getTime())) throw new Error("Invalid date/time");
    await api("/api/time", {
      epoch: Math.floor(date.getTime() / 1000),
      tzOffsetMinutes: -date.getTimezoneOffset()
    });
    await refresh();
    toast("Watch time synchronised");
  }
  async function saveSettings(){
    await guarded(async function(){
      var time = ($("alarmTime").value || "07:00").split(":");
      await api("/api/settings", {
        brightness: Number($("brightness").value),
        invert: $("invert").checked,
        fps: $("fps").checked,
        sleepMode: Number($("sleepMode").value),
        alarmEnabled: $("alarmEnabled").checked,
        alarmHour: Number(time[0]),
        alarmMinute: Number(time[1])
      });
      settingsDirty = false;
      await refresh();
      toast("Display and alarm settings applied");
    });
  }
  async function saveWifi(){
    await guarded(async function(){
      var ssid = $("wifiSsid").value.trim();
      var pass = $("wifiPass").value;
      if(ssid && pass && pass.length < 8) throw new Error("Wi-Fi password must be at least 8 characters");
      await api("/api/wifi", { ssid: ssid, password: pass });
      $("wifiPass").value = "";
      await refresh();
      toast(ssid ? "Home Wi-Fi saved; AP remains active" : "Home Wi-Fi cleared; AP remains active");
    });
  }
  async function stopwatch(action){
    await guarded(async function(){
      await api("/api/stopwatch", { action: action });
      await refresh();
    });
  }
  function drawWallpaperPreview(){
    var canvas = $("wpCanvas");
    var ctx = canvas.getContext("2d", { willReadFrequently: true });
    ctx.fillStyle = "#000";
    ctx.fillRect(0, 0, 128, 64);
    if(wpImage){
      var scale = Math.max(128 / wpImage.width, 64 / wpImage.height);
      var w = wpImage.width * scale;
      var h = wpImage.height * scale;
      ctx.drawImage(wpImage, (128 - w) / 2, (64 - h) / 2, w, h);
    }
    var threshold = Number($("wpThreshold").value);
    var invert = $("wpInvert").checked;
    var src = ctx.getImageData(0, 0, 128, 64);
    var out = ctx.createImageData(128, 64);
    var packed = new Uint8Array(1024);
    for(var y = 0; y < 64; y++){
      for(var x = 0; x < 128; x++){
        var i = (y * 128 + x) * 4;
        var lum = 0.299 * src.data[i] + 0.587 * src.data[i+1] + 0.114 * src.data[i+2];
        var on = invert ? (lum < threshold) : (lum >= threshold);
        out.data[i] = out.data[i+1] = out.data[i+2] = on ? 255 : 0;
        out.data[i+3] = 255;
        if(on) packed[x + (y >> 3) * 128] |= (1 << (y & 7));
      }
    }
    ctx.putImageData(out, 0, 0);
    wpPacked = packed;
    $("wpUpload").disabled = !wpImage;
  }
  function loadWallpaperFile(file){
    if(!file) return;
    var reader = new FileReader();
    reader.onload = function(){
      var img = new Image();
      img.onload = function(){ wpImage = img; drawWallpaperPreview(); };
      img.onerror = function(){ toast("Could not decode image", true); };
      img.src = reader.result;
    };
    reader.onerror = function(){ toast("Could not read file", true); };
    reader.readAsDataURL(file);
  }
  async function uploadWallpaper(){
    await guarded(async function(){
      if(!wpImage || !wpPacked) throw new Error("Choose an image first");
      await api("/api/wallpaper", wpPacked);
      toast("Wallpaper uploaded (1024 bytes)");
      await refresh();
    });
  }
  function bind(){
    $("tabs").addEventListener("click", function(ev){
      var b = ev.target.closest("button[data-tab]");
      if(b) showTab(b.getAttribute("data-tab"));
    });
    document.querySelectorAll("[data-nav]").forEach(function(b){
      b.addEventListener("click", function(){
        if(navigator.vibrate) navigator.vibrate(8);
        nav(b.getAttribute("data-nav"));
      });
    });
    document.querySelectorAll("[data-face]").forEach(function(b){
      b.addEventListener("click", function(){ setFace(Number(b.getAttribute("data-face"))); });
    });
    document.querySelectorAll("[data-open]").forEach(function(b){
      b.addEventListener("click", function(){ openScreen(b.getAttribute("data-open")); });
    });
    document.querySelectorAll("[data-sw]").forEach(function(b){
      b.addEventListener("click", function(){ stopwatch(b.getAttribute("data-sw")); });
    });
    $("homeSync").addEventListener("click", function(){ guarded(function(){ return setTimeFromDate(new Date()); }); });
    $("homeNextFace").addEventListener("click", function(){ guarded(async function(){
      var next = statusData ? (statusData.ui.face + 1) % 11 : 0;
      await setFace(next);
    }); });
    $("facePrev").addEventListener("click", function(){ guarded(async function(){
      if(statusData) await setFace((statusData.ui.face + 10) % 11); else nav("LEFT");
    }); });
    $("faceNext").addEventListener("click", function(){ guarded(async function(){
      if(statusData) await setFace((statusData.ui.face + 1) % 11); else nav("RIGHT");
    }); });
    $("syncTime").addEventListener("click", function(){ guarded(function(){ return setTimeFromDate(new Date()); }); });
    $("syncTz").addEventListener("click", function(){ guarded(async function(){
      await api("/api/time", { epoch: Math.floor(Date.now() / 1000), tzOffsetMinutes: -new Date().getTimezoneOffset() });
      await refresh(); toast("Timezone updated");
    }); });
    $("setManualTime").addEventListener("click", function(){ guarded(async function(){
      var v = $("manualTime").value;
      if(!v) throw new Error("Pick a local date and time");
      await setTimeFromDate(new Date(v));
    }); });
    $("saveSettings").addEventListener("click", saveSettings);
    $("saveWifi").addEventListener("click", saveWifi);
    $("clearWifi").addEventListener("click", function(){ guarded(async function(){
      await api("/api/wifi", { ssid: "", password: "" });
      $("wifiPass").value = "";
      await refresh(); toast("Home Wi-Fi credentials cleared; AP remains on");
    }); });
    ["brightness","invert","fps","sleepMode","alarmEnabled","alarmTime"].forEach(function(id){
      $(id).addEventListener("change", function(){ settingsDirty = true; });
    });
    $("wpFile").addEventListener("change", function(){ loadWallpaperFile(this.files[0]); });
    $("wpThreshold").addEventListener("input", drawWallpaperPreview);
    $("wpInvert").addEventListener("change", drawWallpaperPreview);
    $("wpUpload").addEventListener("click", uploadWallpaper);
    $("wpApply").addEventListener("click", function(){ openScreen("WALLPAPER"); });
    $("wpRemove").addEventListener("click", function(){ guarded(async function(){
      await api("/api/wallpaper", undefined, "DELETE");
      await refresh(); toast("Wallpaper removed; built-in faces are untouched");
    }); });
    document.addEventListener("visibilitychange", function(){
      if(!document.hidden) refresh();
    });
  }
  bind();
  var start = (location.hash || "#home").substring(1);
  showTab(start);
  drawWallpaperPreview();
  refresh();
  refreshTimer = setInterval(function(){ if(!document.hidden) refresh(); }, 3000);
})();
</script>
</body>
</html>
)NWHTML";

const size_t DASHBOARD_HTML_LEN = sizeof(DASHBOARD_HTML) - 1;

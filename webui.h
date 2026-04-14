#ifndef WEBUI_H
#define WEBUI_H

const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="sk">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Car Lights</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
:root{
  --bg:#080810;--card:#111128;--border:#1c1c3c;
  --accent:#00b4d8;--accent2:#7c3aed;--glow:rgba(0,180,216,0.25);
  --txt:#e0e0ee;--dim:#6666aa;--muted:#44446a;
  --ok:#00e676;--danger:#ff4444;--radius:14px;
}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;
  background:var(--bg);color:var(--txt);min-height:100vh;
  -webkit-font-smoothing:antialiased;overflow-x:hidden}
.app{max-width:480px;margin:0 auto;padding:16px 16px 40px}

/* ===== HEADER ===== */
header{display:flex;align-items:center;justify-content:space-between;padding:12px 0 20px}
.logo{display:flex;align-items:center;gap:10px}
.logo svg{color:var(--accent);flex-shrink:0}
.logo h1{font-size:1.35rem;font-weight:700;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  -webkit-background-clip:text;-webkit-text-fill-color:transparent}
.sensor{display:flex;align-items:center;gap:6px;font-size:.75rem;color:var(--dim)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted);transition:.3s}
.dot.on{background:var(--ok);box-shadow:0 0 8px var(--ok)}
.dot.locked{background:var(--danger);box-shadow:0 0 8px var(--danger)}

/* ===== CARD ===== */
.card{background:var(--card);border:1px solid var(--border);
  border-radius:var(--radius);padding:20px;margin-bottom:14px}
.card h2{font-size:.78rem;text-transform:uppercase;letter-spacing:1.6px;
  color:var(--dim);margin-bottom:14px}
.card h3{font-size:.72rem;text-transform:uppercase;letter-spacing:1.2px;
  color:var(--muted);margin:14px 0 10px}
.sep{height:1px;background:var(--border);margin:16px 0}

/* ===== ROW ===== */
.row{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px}
.row:last-child{margin-bottom:0}
.row label{font-size:.9rem}

/* ===== PILL RADIO GROUP ===== */
.pills{display:flex;gap:6px;flex-wrap:wrap}
.pill{cursor:pointer}
.pill input{display:none}
.pill span{display:block;padding:8px 14px;border-radius:8px;font-size:.82rem;
  background:#1a1a3a;border:1px solid #2a2a50;transition:all .2s;text-align:center;
  user-select:none;white-space:nowrap}
.pill input:checked+span{background:var(--accent);color:#000;font-weight:600;
  border-color:var(--accent);box-shadow:0 0 14px var(--glow)}
.pill span:active{transform:scale(.96)}

/* ===== TOGGLE ===== */
.toggle{position:relative;width:50px;height:28px;flex-shrink:0}
.toggle input{opacity:0;width:0;height:0;position:absolute}
.toggle-sl{position:absolute;cursor:pointer;inset:0;background:#1a1a3a;
  border-radius:14px;transition:.3s;border:1px solid #2a2a50}
.toggle-sl::before{content:"";position:absolute;height:22px;width:22px;
  left:2px;bottom:2px;background:#fff;border-radius:50%;transition:.3s}
.toggle input:checked+.toggle-sl{background:var(--accent);border-color:var(--accent)}
.toggle input:checked+.toggle-sl::before{transform:translateX(22px)}

/* ===== SLIDER ===== */
.slider-grp{margin-bottom:14px}
.slider-grp:last-child{margin-bottom:0}
.slider-grp .lbl{display:flex;justify-content:space-between;margin-bottom:6px;font-size:.85rem}
.slider-grp .val{color:var(--accent);font-weight:600;font-variant-numeric:tabular-nums}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:6px;
  border-radius:3px;background:#1a1a3a;outline:none;transition:background .2s}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;
  border-radius:50%;background:#fff;cursor:pointer;
  box-shadow:0 0 10px rgba(0,180,216,0.35);transition:box-shadow .2s}
input[type=range]::-webkit-slider-thumb:active{box-shadow:0 0 16px var(--accent)}
input[type=range]::-moz-range-thumb{width:24px;height:24px;border:none;
  border-radius:50%;background:#fff;cursor:pointer}
.cct-track{background:linear-gradient(to right,#ff8c00,#ffc855,#fff5e0,#f0f0ff,#c8d8ff)!important}

/* ===== COLOR ===== */
.tabs{display:flex;gap:6px;margin-bottom:14px}
.tab{flex:1;padding:10px;text-align:center;border:1px solid #2a2a50;
  border-radius:8px;background:#1a1a3a;color:var(--txt);font-size:.82rem;
  cursor:pointer;transition:all .2s}
.tab.active{background:var(--accent);color:#000;font-weight:600;border-color:var(--accent)}
.color-row{display:flex;align-items:center;gap:14px}
.color-row input[type=color]{-webkit-appearance:none;appearance:none;
  width:56px;height:56px;border:2px solid #2a2a50;border-radius:12px;
  background:none;cursor:pointer;padding:2px}
.color-row input[type=color]::-webkit-color-swatch-wrapper{padding:0}
.color-row input[type=color]::-webkit-color-swatch{border-radius:9px;border:none}
.color-preview{flex:1;height:56px;border-radius:12px;border:1px solid #2a2a50;
  transition:background .2s}
#cctSection .color-preview{margin-top:10px;height:40px}

/* ===== EFFECT GRID ===== */
.eff-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(95px,1fr));gap:6px}
.eff-grid .pill span{padding:10px 8px}

/* ===== PREVIEW BTN ===== */
.btn{display:inline-flex;align-items:center;justify-content:center;
  padding:10px 20px;border-radius:8px;font-size:.85rem;font-weight:600;
  cursor:pointer;border:none;transition:all .2s;user-select:none}
.btn-accent{background:var(--accent);color:#000}
.btn-accent:active{transform:scale(.96);filter:brightness(1.1)}
.btn-outline{background:transparent;color:var(--accent);border:1px solid var(--accent)}
.btn-danger{background:transparent;color:var(--danger);border:1px solid rgba(255,68,68,.3);
  font-size:.75rem;padding:6px 10px}
.btn-danger:active{background:var(--danger);color:#fff}
.btn-full{width:100%;margin-top:10px}

/* ===== PROFILES ===== */
.prof-grid{display:flex;flex-wrap:wrap;gap:8px;margin-bottom:14px}
.prof-chip{display:flex;align-items:center;gap:8px;padding:8px 14px;
  background:#1a1a3a;border:1px solid #2a2a50;border-radius:22px;
  cursor:pointer;transition:all .2s;font-size:.85rem}
.prof-chip:hover{border-color:var(--accent);background:#1a1a44}
.prof-chip:active{transform:scale(.96)}
.prof-chip .x{color:var(--danger);opacity:.4;font-weight:700;margin-left:2px;
  cursor:pointer;transition:opacity .2s;font-size:.9rem}
.prof-chip .x:hover{opacity:1}
.save-row{display:flex;gap:8px}
.save-row input[type=text]{flex:1;padding:10px 14px;border-radius:8px;
  border:1px solid #2a2a50;background:#0a0a1a;color:var(--txt);
  font-size:.9rem;outline:none;transition:border-color .2s}
.save-row input[type=text]:focus{border-color:var(--accent)}
.save-row input[type=text]::placeholder{color:var(--muted)}

/* ===== FOOTER ===== */
footer{text-align:center;padding:16px 0;font-size:.7rem;color:var(--muted)}

/* ===== LOADING ===== */
.loading{text-align:center;padding:40px 0;color:var(--dim)}
.spin{display:inline-block;width:24px;height:24px;border:3px solid var(--border);
  border-top-color:var(--accent);border-radius:50%;
  animation:spin .8s linear infinite;margin-bottom:8px}
@keyframes spin{to{transform:rotate(360deg)}}

/* ===== SCROLLBAR ===== */
::-webkit-scrollbar{width:6px}
::-webkit-scrollbar-track{background:var(--bg)}
::-webkit-scrollbar-thumb{background:var(--border);border-radius:3px}
</style>
</head>
<body>
<div class="app" id="app">

<!-- HEADER -->
<header>
  <div class="logo">
    <svg width="28" height="28" viewBox="0 0 24 24" fill="none"
         stroke="currentColor" stroke-width="2" stroke-linecap="round">
      <path d="M5 17h14"/>
      <path d="M6 17l1.5-6h9l1.5 6"/>
      <path d="M7.5 11l1-3h7l1 3"/>
      <circle cx="9" cy="17" r="0.5"/><circle cx="15" cy="17" r="0.5"/>
    </svg>
    <h1>CarLights</h1>
  </div>
  <div style="display:flex;align-items:center;gap:14px">
    <div class="sensor">
      <span class="dot" id="lockDot"></span>
      <span id="lockTxt">Unlocked</span>
    </div>
    <div class="sensor">
      <span class="dot" id="sensorDot"></span>
      <span id="sensorTxt">Interior</span>
    </div>
  </div>
</header>

<!-- LOADING -->
<div class="loading" id="loader"><div class="spin"></div><br>Connecting...</div>

<!-- MAIN CONTENT (hidden until loaded) -->
<div id="main" style="display:none">

<!-- ===== POWER & MODE ===== -->
<div class="card">
  <h2>Power &amp; Mode</h2>
  <div class="row">
    <label>Dashboard</label>
    <div class="pills" id="dashPills">
      <label class="pill"><input type="radio" name="dashMode" value="0"><span>Off</span></label>
      <label class="pill"><input type="radio" name="dashMode" value="1"><span>On</span></label>
      <label class="pill"><input type="radio" name="dashMode" value="2"><span>Auto</span></label>
    </div>
  </div>
  <div class="row">
    <label>Undercar</label>
    <label class="toggle">
      <input type="checkbox" id="underOn">
      <span class="toggle-sl"></span>
    </label>
  </div>
</div>

<!-- ===== BRIGHTNESS ===== -->
<div class="card">
  <h2>Brightness</h2>
  <div class="slider-grp">
    <div class="lbl"><span>Ambient</span><span class="val" id="ambVal">100</span></div>
    <input type="range" id="ambientBri" min="0" max="255" value="100">
  </div>
  <div class="slider-grp">
    <div class="lbl"><span>Interior Light</span><span class="val" id="intVal">200</span></div>
    <input type="range" id="interiorBri" min="0" max="255" value="200">
  </div>
</div>

<!-- ===== COLOR ===== -->
<div class="card">
  <h2>Color</h2>
  <div class="tabs">
    <div class="tab active" id="tabRgb" data-mode="rgb">RGB</div>
    <div class="tab" id="tabCct" data-mode="cct">White (CCT)</div>
  </div>
  <div id="rgbSection">
    <div class="color-row">
      <input type="color" id="colorPicker" value="#0078ff">
      <div class="color-preview" id="colorPreview" style="background:#0078ff"></div>
    </div>
  </div>
  <div id="cctSection" style="display:none">
    <div class="slider-grp">
      <div class="lbl"><span>Temperature</span><span class="val" id="cctVal">4500 K</span></div>
      <input type="range" id="cctSlider" class="cct-track" min="1800" max="7600" step="100" value="4500">
    </div>
    <div class="color-preview" id="cctPreview" style="background:#fff5e0"></div>
  </div>
</div>

<!-- ===== EFFECTS ===== -->
<div class="card">
  <h2>Turn-on Effect</h2>
  <div class="eff-grid" id="effGrid">
    <label class="pill"><input type="radio" name="eff" value="0"><span>Instant</span></label>
    <label class="pill"><input type="radio" name="eff" value="1"><span>Linear</span></label>
    <label class="pill"><input type="radio" name="eff" value="2"><span>Center</span></label>
    <label class="pill"><input type="radio" name="eff" value="3"><span>Edges</span></label>
    <label class="pill"><input type="radio" name="eff" value="4"><span>Wave</span></label>
  </div>
  <div class="slider-grp" style="margin-top:14px">
    <div class="lbl"><span>Duration</span><span class="val" id="durVal">800 ms</span></div>
    <input type="range" id="duration" min="100" max="5000" step="50" value="800">
  </div>
  <button class="btn btn-outline btn-full" id="previewBtn">Preview Effect</button>
  <div class="sep"></div>
  <h3>Continuous Effect</h3>
  <div class="eff-grid" id="contGrid">
    <label class="pill"><input type="radio" name="cont" value="0"><span>None</span></label>
    <label class="pill"><input type="radio" name="cont" value="1"><span>Breathing</span></label>
    <label class="pill"><input type="radio" name="cont" value="2"><span>Rainbow</span></label>
    <label class="pill"><input type="radio" name="cont" value="3"><span>Color Cycle</span></label>
  </div>
  <div class="slider-grp" id="contSpeedRow" style="display:none;margin-top:14px">
    <div class="lbl"><span>Speed</span><span class="val" id="contSpeedVal">5</span></div>
    <input type="range" id="contSpeed" min="1" max="10" step="1" value="5">
  </div>
  <div class="slider-grp" id="rainbowRangeRow" style="display:none;margin-top:14px">
    <div class="lbl"><span>Hue Range</span><span class="val" id="rainbowRangeVal">100 %</span></div>
    <input type="range" id="rainbowRange" min="5" max="100" step="5" value="100">
  </div>
</div>

<!-- ===== PROFILES ===== -->
<div class="card">
  <h2>Profiles</h2>
  <div class="prof-grid" id="profList"></div>
  <div class="save-row">
    <input type="text" id="profName" placeholder="Profile name..." maxlength="20">
    <button class="btn btn-accent" id="saveProf">Save</button>
  </div>
</div>

</div><!-- /main -->

<footer>CarLights v1.0 &middot; ESP32</footer>
</div>

<script>
// ======================= STATE =======================
let S = {};          // current settings from ESP
let profiles = [];   // profile list
const timers = {};   // debounce timers per param

// ======================= API =======================
const API = '/api';

async function fetchStatus() {
  try {
    const r = await fetch(API+'/status');
    const d = await r.json();
    S = d.settings;
    profiles = d.profiles || [];
    return true;
  } catch(e) { console.error('Fetch error',e); return false; }
}

function sendParam(key, value) {
  fetch(API+'/set?'+key+'='+encodeURIComponent(value)).catch(()=>{});
}
function sendDebounced(key, value, delay) {
  delay = delay || 80;
  clearTimeout(timers[key]);
  timers[key] = setTimeout(()=> sendParam(key,value), delay);
}
function sendMulti(params) {
  const qs = Object.entries(params).map(([k,v])=>k+'='+encodeURIComponent(v)).join('&');
  fetch(API+'/set?'+qs).catch(()=>{});
}

// ======================= UI UPDATE =======================
function updateUI() {
  // Dash mode pills
  const dm = document.querySelector('input[name="dashMode"][value="'+S.dashMode+'"]');
  if(dm) dm.checked = true;

  // Under toggle
  document.getElementById('underOn').checked = !!S.underOn;

  // Brightness
  const ab = document.getElementById('ambientBri');
  ab.value = S.ambientBri; document.getElementById('ambVal').textContent = S.ambientBri;
  const ib = document.getElementById('interiorBri');
  ib.value = S.interiorBri; document.getElementById('intVal').textContent = S.interiorBri;

  // Color mode tabs
  const isRgb = !S.cctMode;
  document.getElementById('tabRgb').classList.toggle('active', isRgb);
  document.getElementById('tabCct').classList.toggle('active', !isRgb);
  document.getElementById('rgbSection').style.display = isRgb ? '' : 'none';
  document.getElementById('cctSection').style.display = isRgb ? 'none' : '';

  // Color picker
  const hex = '#'+[S.colorR,S.colorG,S.colorB].map(c=>c.toString(16).padStart(2,'0')).join('');
  document.getElementById('colorPicker').value = hex;
  document.getElementById('colorPreview').style.background = hex;

  // CCT
  document.getElementById('cctSlider').value = S.cctK;
  document.getElementById('cctVal').textContent = S.cctK+' K';
  updateCctPreview(S.cctK);

  // Transition effect
  const ef = document.querySelector('input[name="eff"][value="'+S.effect+'"]');
  if(ef) ef.checked = true;

  // Duration
  document.getElementById('duration').value = S.duration;
  document.getElementById('durVal').textContent = S.duration+' ms';

  // Continuous effect
  const ce = document.querySelector('input[name="cont"][value="'+S.contEffect+'"]');
  if(ce) ce.checked = true;

  // Continuous speed
  document.getElementById('contSpeed').value = S.contSpeed || 5;
  document.getElementById('contSpeedVal').textContent = S.contSpeed || 5;

  // Rainbow hue range
  document.getElementById('rainbowRange').value = S.rainbowRange || 100;
  document.getElementById('rainbowRangeVal').textContent = (S.rainbowRange || 100)+' %';

  updateContRows(S.contEffect || 0);

  // Sensor indicator
  updateSensor();
  updateLockStatus();

  // Profiles
  renderProfiles();
}

function updateSensor() {
  const d = document.getElementById('sensorDot');
  const t = document.getElementById('sensorTxt');
  const on = !!S.interiorLight;
  d.classList.toggle('on', on);
  t.textContent = on ? 'Interior ON' : 'Interior';
}

function updateLockStatus() {
  const d = document.getElementById('lockDot');
  const t = document.getElementById('lockTxt');
  const locked = !!S.lockedCar;
  d.classList.toggle('locked', locked);
  t.textContent = locked ? 'Locked' : 'Unlocked';
}

function updateCctPreview(k) {
  // Approximate CCT to CSS color
  const t = k / 100;
  let r,g,b;
  if(t<=66) r=255; else r=329.7*Math.pow(t-60,-0.133);
  if(t<=66) g=99.47*Math.log(t)-161.12; else g=288.12*Math.pow(t-60,-0.0755);
  if(t>=66) b=255; else if(t<=19) b=0; else b=138.52*Math.log(t-10)-305.04;
  r=Math.round(Math.max(0,Math.min(255,r)));
  g=Math.round(Math.max(0,Math.min(255,g)));
  b=Math.round(Math.max(0,Math.min(255,b)));
  document.getElementById('cctPreview').style.background='rgb('+r+','+g+','+b+')';
}

function renderProfiles() {
  const el = document.getElementById('profList');
  if(!profiles.length) { el.innerHTML='<span style="color:var(--muted);font-size:.82rem">No profiles yet</span>'; return; }
  el.innerHTML = profiles.map(p =>
    '<div class="prof-chip" data-name="'+p.name+'">' +
    '<span class="name">'+p.name+'</span>' +
    '<span class="x" data-del="'+p.name+'">&times;</span></div>'
  ).join('');
}

// ======================= EVENT LISTENERS =======================
function updateContRows(val) {
  const v = parseInt(val);
  document.getElementById('contSpeedRow').style.display    = v > 0  ? '' : 'none';
  document.getElementById('rainbowRangeRow').style.display = v === 2 ? '' : 'none';
}

function bindEvents() {
  // Dash mode
  document.querySelectorAll('input[name="dashMode"]').forEach(r => {
    r.addEventListener('change', ()=> sendParam('dashMode', r.value));
  });

  // Under toggle
  document.getElementById('underOn').addEventListener('change', function(){
    sendParam('underOn', this.checked?1:0);
  });

  // Ambient brightness
  const ab = document.getElementById('ambientBri');
  ab.addEventListener('input', function(){
    document.getElementById('ambVal').textContent = this.value;
    sendDebounced('ambientBri', this.value);
  });

  // Interior brightness
  const ib = document.getElementById('interiorBri');
  ib.addEventListener('input', function(){
    document.getElementById('intVal').textContent = this.value;
    sendDebounced('interiorBri', this.value);
  });

  // Color tabs
  document.getElementById('tabRgb').addEventListener('click', ()=>{
    document.getElementById('tabRgb').classList.add('active');
    document.getElementById('tabCct').classList.remove('active');
    document.getElementById('rgbSection').style.display='';
    document.getElementById('cctSection').style.display='none';
    sendParam('cctMode',0);
  });
  document.getElementById('tabCct').addEventListener('click', ()=>{
    document.getElementById('tabCct').classList.add('active');
    document.getElementById('tabRgb').classList.remove('active');
    document.getElementById('cctSection').style.display='';
    document.getElementById('rgbSection').style.display='none';
    sendParam('cctMode',1);
  });

  // Color picker
  document.getElementById('colorPicker').addEventListener('input', function(){
    const hex = this.value;
    document.getElementById('colorPreview').style.background = hex;
    const r = parseInt(hex.substr(1,2),16);
    const g = parseInt(hex.substr(3,2),16);
    const b = parseInt(hex.substr(5,2),16);
    clearTimeout(timers['color']);
    timers['color'] = setTimeout(()=> sendMulti({colorR:r,colorG:g,colorB:b}), 80);
  });

  // CCT slider
  const cs = document.getElementById('cctSlider');
  cs.addEventListener('input', function(){
    document.getElementById('cctVal').textContent = this.value+' K';
    updateCctPreview(parseInt(this.value));
    sendDebounced('cctK', this.value);
  });

  // Transition effect
  document.querySelectorAll('input[name="eff"]').forEach(r => {
    r.addEventListener('change', ()=> sendParam('effect', r.value));
  });

  // Duration
  const dur = document.getElementById('duration');
  dur.addEventListener('input', function(){
    document.getElementById('durVal').textContent = this.value+' ms';
    sendDebounced('duration', this.value);
  });

  // Continuous effect
  document.querySelectorAll('input[name="cont"]').forEach(r => {
    r.addEventListener('change', ()=> {
      updateContRows(r.value);
      sendParam('contEffect', r.value);
    });
  });

  // Continuous speed
  const cspd = document.getElementById('contSpeed');
  cspd.addEventListener('input', function(){
    document.getElementById('contSpeedVal').textContent = this.value;
    sendDebounced('contSpeed', this.value);
  });

  // Rainbow hue range
  const rrng = document.getElementById('rainbowRange');
  rrng.addEventListener('input', function(){
    document.getElementById('rainbowRangeVal').textContent = this.value+' %';
    sendDebounced('rainbowRange', this.value);
  });

  // Preview button
  document.getElementById('previewBtn').addEventListener('click', ()=>{
    fetch(API+'/preview').catch(()=>{});
  });

  // Save profile
  document.getElementById('saveProf').addEventListener('click', async ()=>{
    const name = document.getElementById('profName').value.trim();
    if(!name) return;
    try {
      const r = await fetch(API+'/profile/save?name='+encodeURIComponent(name));
      profiles = await r.json();
      renderProfiles();
      document.getElementById('profName').value='';
    } catch(e){}
  });

  // Profile click (load) and delete
  document.getElementById('profList').addEventListener('click', async (e)=>{
    const del = e.target.dataset.del;
    if(del) {
      e.stopPropagation();
      if(!confirm('Delete profile "'+del+'"?')) return;
      try {
        const r = await fetch(API+'/profile/delete?name='+encodeURIComponent(del));
        profiles = await r.json();
        renderProfiles();
      } catch(e){}
      return;
    }
    const chip = e.target.closest('.prof-chip');
    if(!chip) return;
    const name = chip.dataset.name;
    try {
      const r = await fetch(API+'/profile/load?name='+encodeURIComponent(name));
      S = await r.json();
      updateUI();
    } catch(e){}
  });
}

// ======================= INIT =======================
async function init() {
  const ok = await fetchStatus();
  if(ok) {
    document.getElementById('loader').style.display = 'none';
    document.getElementById('main').style.display = '';
    updateUI();
    bindEvents();
    // Poll for status updates (sensor, etc.) every 2s
    setInterval(async ()=>{
      const ok = await fetchStatus();
      if(ok) { updateSensor(); updateLockStatus(); }
    }, 2000);
  } else {
    document.getElementById('loader').innerHTML =
      '<div style="color:var(--danger)">Connection failed<br><small>Check WiFi</small></div>';
    setTimeout(init, 3000);
  }
}
init();
</script>
</body>
</html>
)rawliteral";

const char HTML_DEBUG[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="sk">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CarLights Debug</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
:root{--bg:#080810;--card:#111128;--border:#1c1c3c;--accent:#00b4d8;
  --txt:#e0e0ee;--dim:#6666aa;--muted:#44446a;
  --ok:#00e676;--danger:#ff4444;--warn:#ffaa00}
body{font-family:monospace;background:var(--bg);color:var(--txt);
  padding:16px;font-size:.85rem;max-width:520px;margin:0 auto}
.hdr{display:flex;align-items:center;gap:10px;margin-bottom:14px}
.hdr a{color:var(--dim);text-decoration:none;font-size:.8rem;
  border:1px solid var(--border);padding:5px 10px;border-radius:6px}
.hdr a:active{background:var(--card)}
.hdr h1{color:var(--accent);font-size:.95rem;flex:1}
.ts{font-size:.7rem;color:var(--muted)}
.card{background:var(--card);border:1px solid var(--border);
  border-radius:10px;padding:14px;margin-bottom:10px}
.card h2{font-size:.62rem;text-transform:uppercase;letter-spacing:1.6px;
  color:var(--dim);margin-bottom:8px}
.row{display:flex;justify-content:space-between;align-items:center;
  padding:5px 0;border-bottom:1px solid #0d0d20;font-size:.82rem}
.row:last-child{border-bottom:none}
.k{color:var(--dim);margin-right:8px}
.v{font-weight:600;text-align:right}
.ok{color:var(--ok)}.danger{color:var(--danger)}.warn{color:var(--warn)}
.dot{display:inline-block;width:7px;height:7px;border-radius:50%;
  background:var(--muted);margin-left:6px;vertical-align:middle;transition:.3s}
.dot.ok{background:var(--ok);box-shadow:0 0 6px var(--ok)}
.dot.danger{background:var(--danger);box-shadow:0 0 6px var(--danger)}
.dot.warn{background:var(--warn);box-shadow:0 0 6px var(--warn)}
#err{color:var(--danger);font-size:.75rem;margin-bottom:8px;min-height:16px}
.bar{height:4px;border-radius:2px;background:#1a1a3a;margin-top:5px}
.bar-fill{height:100%;border-radius:2px;background:var(--accent);transition:width .3s}
</style>
</head>
<body>
<div class="hdr">
  <a href="/">&#8592; Back</a>
  <h1>Debug Console</h1>
  <span class="ts" id="ts">&#8212;</span>
</div>
<div id="err"></div>
<div id="dbg"><div style="color:var(--dim);padding:20px 0;text-align:center">Loading...</div></div>

<script>
const FSM=['IDLE','WAIT_RELAY_OFF','LOCKED','WAIT_RESTORE'];
const DASH=['OFF','ON','AUTO'];
const CONT=['None','Breathing','Rainbow','Color Cycle'];
const EFF=['Instant','Linear','Center','Edges','Wave'];

function ftime(ms){
  if(ms<0)return'never';
  if(ms<1000)return ms+' ms';
  if(ms<60000)return(ms/1000).toFixed(1)+' s';
  return Math.floor(ms/60000)+'m '+Math.floor((ms%60000)/1000)+'s';
}
function upfmt(ms){
  const s=Math.floor(ms/1000),m=Math.floor(s/60),h=Math.floor(m/60),d=Math.floor(h/24);
  if(d>0)return d+'d '+h%24+'h '+(m%60+'').padStart(2,'0')+'m';
  if(h>0)return h+'h '+(m%60+'').padStart(2,'0')+'m '+(s%60+'').padStart(2,'0')+'s';
  return m+'m '+(s%60+'').padStart(2,'0')+'s';
}

function r(k,v,vcls,dotcls){
  return'<div class="row"><span class="k">'+k+'</span>'
    +'<span class="v'+(vcls?' '+vcls:'')+'">'
    +v+(dotcls!==undefined?'<span class="dot '+dotcls+'"></span>':'')
    +'</span></div>';
}
function progr(pct){
  return'<div class="bar"><div class="bar-fill" style="width:'+Math.round(pct*100)+'%"></div></div>';
}
function card(t,rows){return'<div class="card"><h2>'+t+'</h2>'+rows+'</div>'}

async function poll(){
  try{
    const d=await(await fetch('/api/debug')).json();
    document.getElementById('err').textContent='';
    document.getElementById('ts').textContent=new Date().toLocaleTimeString();

    const since=d.msSinceLastPulse;
    const sinceOk=since>=0&&since<4000;
    const heapKb=(d.freeHeap/1024).toFixed(1);

    document.getElementById('dbg').innerHTML=
      card('System',
        r('Uptime',         upfmt(d.uptime))+
        r('CPU Frequency',  d.cpuMhz+' MHz', d.cpuMhz<240?'warn':'')+
        r('Free Heap',      heapKb+' kB',
          d.freeHeap<50000?'danger':d.freeHeap<100000?'warn':'')+
        r('WiFi Clients',   d.wifiClients,
          d.wifiClients>0?'ok':'', d.wifiClients>0?'ok':'')
      )+
      card('Lock',
        r('locked_car',
          d.lockedCar?'LOCKED':'Unlocked',
          d.lockedCar?'danger':'ok',
          d.lockedCar?'danger':'ok')+
        r('Lock FSM State',
          FSM[d.lockFsmState]||d.lockFsmState,
          d.lockFsmState===2?'danger':d.lockFsmState>0?'warn':'')+
        r('Posledný impulz',
          since<0?'žiadny':ftime(since)+' ago',
          sinceOk?'ok':since<0?'':'warn',
          sinceOk?'ok':since<0?'':'warn')+
        r('Timeout (5 s)',   '5 000 ms')
      )+
      card('GPIO Piny',
        r('GPIO32  Interior ADC',
          String(d.pin32adc),
          d.pin32adc<=2000?'ok':'warn')+
        r('GPIO33  BackLight ADC',
          String(d.pin33adc),
          d.pin33adc<=2000?'ok':'warn')+
        r('GPIO34  Button',
          d.pin34dig?'HIGH':'LOW','',
          d.pin34dig?'ok':'')+
        r('GPIO35  Lock Diode',
          d.pin35dig?'HIGH':'LOW','',
          d.pin35dig?'ok':'')+
        r('GPIO22  Relay',
          d.relayOut?'HIGH – zapnutý':'LOW – vypnutý',
          d.relayOut?'ok':'danger',
          d.relayOut?'ok':'danger')
      )+
      card('LED Pásy',
        r('Dashboard',
          (d.dashShouldBeOn?'ON':'OFF')+' | bri: '+d.dashActiveBri,
          d.dashShouldBeOn?'ok':'',
          d.dashShouldBeOn?'ok':'')+
        (d.dashAnimActive
          ?'<div class="row"><span class="k">Dash Animácia</span>'
            +'<span class="v warn">'+Math.round(d.dashAnimProgress*100)+'%</span></div>'
            +progr(d.dashAnimProgress)
          :r('Dash Animácia','idle'))+
        r('Dash Fade',
          d.dashFadeActive?'prebieha':'idle',
          d.dashFadeActive?'warn':'')+
        r('Undercar',
          (d.underShouldBeOn?'ON':'OFF')+' | bri: '+d.underActiveBri,
          d.underShouldBeOn?'ok':'',
          d.underShouldBeOn?'ok':'')+
        (d.underAnimActive
          ?'<div class="row"><span class="k">Under Animácia</span>'
            +'<span class="v warn">'+Math.round(d.underAnimProgress*100)+'%</span></div>'
            +progr(d.underAnimProgress)
          :r('Under Animácia','idle'))
      )+
      card('Nastavenia &amp; Senzor',
        r('Dash Mode',      DASH[d.dashMode]||d.dashMode)+
        r('Underglow',      d.underOn?'ON':'OFF', d.underOn?'ok':'')+
        r('Interior Light', d.interiorLight?'detekované':'nie',
          d.interiorLight?'ok':'',
          d.interiorLight?'ok':'')+
        r('Continuous Eff', CONT[d.contEffect]||'?')+
        r('NVS Dirty',
          d.settingsDirty?'pending save':'clean',
          d.settingsDirty?'warn':'')
      );
  }catch(e){
    document.getElementById('err').textContent='Chyba: '+e.message;
  }
}
poll();
setInterval(poll,1000);
</script>
</body>
</html>
)rawliteral";

#endif // WEBUI_H

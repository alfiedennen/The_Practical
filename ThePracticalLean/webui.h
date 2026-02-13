#ifndef WEBUI_H
#define WEBUI_H

const char WEBUI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black">
<meta name="apple-mobile-web-app-title" content="The Practical">
<meta name="mobile-web-app-capable" content="yes">
<title>The Practical</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#111;color:#e8dcc8;font-family:'Courier New',monospace;
  padding:0 0 24px;max-width:420px;margin:0 auto;
  -webkit-user-select:none;user-select:none}
.hdr{padding:20px 20px 0}
h1{color:#ffb347;font-size:1.4em;letter-spacing:2px;display:inline}
.dot{width:8px;height:8px;border-radius:50%;display:inline-block;
  margin-left:8px;vertical-align:middle;background:#333}
.dot.ok{background:#4a7}
.dot.err{background:#a44}
.sub{color:#444;font-size:.7em;margin:4px 0 16px}

.tabs{display:flex;border-bottom:1px solid #222;margin-bottom:20px}
.tab{flex:1;text-align:center;padding:12px 0;font-size:.75em;
  text-transform:uppercase;letter-spacing:1px;color:#444;cursor:pointer;
  border-bottom:2px solid transparent;transition:all .15s}
.tab.on{color:#ffb347;border-bottom-color:#ffb347}

.page{display:none;padding:0 20px}
.page.on{display:block}

.ctrl{margin-bottom:22px}
.ctrl label{display:block;color:#666;font-size:.75em;margin-bottom:8px;
  text-transform:uppercase;letter-spacing:1px}
.val{color:#ffb347;float:right;font-weight:bold}
input[type=range]{width:100%;height:6px;-webkit-appearance:none;
  background:#1a1a1a;border-radius:3px;outline:none;margin:4px 0}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;
  width:32px;height:32px;background:#ffb347;border-radius:50%;
  cursor:pointer;border:2px solid #111}
input[type=range]::-moz-range-thumb{width:28px;height:28px;background:#ffb347;
  border-radius:50%;cursor:pointer;border:2px solid #111}
input[type=range]::-moz-range-track{height:6px;background:#1a1a1a;border-radius:3px}
.cct-track{background:linear-gradient(to right,
  #ff8833,#ffc87a,#fff5e6,#e8eeff,#c4d4ff)!important}
.hue-track{background:linear-gradient(to right,
  #f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)!important}

.qp{display:flex;gap:6px;margin-top:6px}
.qp button{flex:1;background:#1a1a1a;border:1px solid #222;color:#555;
  padding:8px 2px;border-radius:4px;cursor:pointer;font-family:inherit;
  font-size:.65em;text-transform:uppercase;letter-spacing:.5px;transition:all .15s}
.qp button:active{transform:scale(.95)}
.qp button.on{border-color:#ffb347;color:#ffb347;background:#1f1a12}

.modes{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:8px}
.mbtn{background:#1a1a1a;border:1px solid #222;color:#555;
  padding:14px 4px;border-radius:6px;cursor:pointer;
  font-family:inherit;font-size:.75em;text-transform:uppercase;
  letter-spacing:.5px;transition:all .15s}
.mbtn:active{transform:scale(.95)}
.mbtn.on{border-color:#ffb347;color:#ffb347;background:#1f1a12}

.pwr{width:100%;margin-bottom:20px;padding:16px;font-size:1em;
  font-family:inherit;font-weight:bold;border-radius:6px;cursor:pointer;
  text-transform:uppercase;letter-spacing:1px;transition:all .15s;border:1px solid}
.pwr.on{background:#1f1a12;color:#ffb347;border-color:#ffb347}
.pwr.off{background:#1f1212;color:#a44;border-color:#a44}
.pwr:active{transform:scale(.97)}

.gel{background:#141414;border:1px solid #1e1e1e;
  padding:16px;border-radius:8px;margin-top:24px}
.gel-name{color:#ffb347;font-size:1.1em;font-weight:bold}
.gel-code{color:#ffb347;font-size:1.4em;font-weight:bold;margin-top:2px}
.gel-cct{color:#555;font-size:.75em;margin-top:4px}
.gel-cri{color:#333;font-size:.65em;margin-top:10px;font-style:italic}

.divider{border:none;border-top:1px solid #1e1e1e;margin:24px 0 20px}
.section-label{color:#444;font-size:.7em;text-transform:uppercase;
  letter-spacing:1px;margin-bottom:16px}

.foot{color:#1a1a1a;font-size:.55em;margin-top:24px;text-align:center;padding:0 20px}

/* Presets tab */
.save-row{display:flex;gap:8px;margin-bottom:20px}
.save-row input{flex:1;background:#1a1a1a;border:1px solid #333;color:#e8dcc8;
  font-family:inherit;font-size:.85em;padding:12px;border-radius:6px;outline:none}
.save-row input:focus{border-color:#ffb347}
.save-row button{background:#ffb347;color:#111;border:none;font-family:inherit;
  font-size:.75em;font-weight:bold;padding:12px 16px;border-radius:6px;
  cursor:pointer;text-transform:uppercase;letter-spacing:.5px;white-space:nowrap}
.save-row button:active{transform:scale(.95)}

.preset{background:#141414;border:1px solid #1e1e1e;padding:14px 16px;
  border-radius:8px;margin-bottom:8px;display:flex;align-items:center;
  cursor:pointer;transition:all .15s}
.preset:active{transform:scale(.98);border-color:#ffb347}
.preset-info{flex:1}
.preset-name{color:#ffb347;font-size:.95em;font-weight:bold}
.preset-detail{color:#555;font-size:.7em;margin-top:4px}
.preset-fx{color:#444;font-size:.6em;margin-top:2px;font-style:italic}
.preset-del{color:#333;font-size:1.2em;padding:4px 8px;cursor:pointer}
.preset-del:hover{color:#a44}

.empty{color:#333;font-size:.8em;text-align:center;padding:40px 0;font-style:italic}
</style>
</head>
<body>

<div class="hdr">
  <h1>THE PRACTICAL</h1><span class="dot" id="dot"></span>
  <div class="sub">a hackable light &middot; for a gaffer</div>
</div>

<div class="tabs">
  <div class="tab on" onclick="stab(0)">Controls</div>
  <div class="tab" onclick="stab(1)">Presets</div>
</div>

<!-- CONTROLS TAB -->
<div class="page on" id="pg0">

<button class="pwr on" id="pwrBtn" onclick="tp()">POWER ON</button>

<div class="ctrl">
  <label>Intensity <span class="val" id="vInt">70%</span></label>
  <input type="range" id="sInt" min="0" max="255" value="180" oninput="tx()">
</div>

<div class="ctrl">
  <label>Colour Temp <span class="val" id="vCCT">3200K</span></label>
  <input type="range" id="sCCT" min="2700" max="6500" value="3200"
    step="25" class="cct-track" oninput="tx()">
  <div class="qp">
    <button onclick="qcct(2900)">Tungsten</button>
    <button onclick="qcct(4300)">Fluoro</button>
    <button onclick="qcct(5600)">Daylight</button>
  </div>
</div>

<div class="ctrl">
  <label>Hue <span class="val" id="vHue">0&deg;</span></label>
  <input type="range" id="sHue" min="0" max="360" value="0" class="hue-track" oninput="tx()">
</div>

<div class="ctrl">
  <label>Saturation <span class="val" id="vSat">0%</span></label>
  <input type="range" id="sSat" min="0" max="255" value="0" oninput="tx()">
</div>

<div class="ctrl">
  <label>Presets <span class="val" id="modeLabel" style="color:#555">manual</span></label>
  <div class="modes" id="modes">
    <button class="mbtn" onclick="sm(1)">Candle</button>
    <button class="mbtn" onclick="sm(2)">Golden Hr</button>
    <button class="mbtn" onclick="sm(3)">Sunrise</button>
    <button class="mbtn" onclick="sm(4)">Storm</button>
    <button class="mbtn" onclick="sm(5)">Breathe</button>
  </div>
</div>

<div id="fxPanel">
  <hr class="divider">
  <div class="section-label">Effect Controls</div>

  <div class="ctrl">
    <label>Flicker <span class="val" id="vFl">0%</span></label>
    <input type="range" id="sFl" min="0" max="255" value="0" oninput="tx()">
  </div>
  <div class="ctrl">
    <label>Strobe <span class="val" id="vSt">0%</span></label>
    <input type="range" id="sSt" min="0" max="255" value="0" oninput="tx()">
  </div>
  <div class="ctrl">
    <label>Breathe <span class="val" id="vBr">0%</span></label>
    <input type="range" id="sBr" min="0" max="255" value="0" oninput="tx()">
  </div>
  <div class="ctrl">
    <label>Drift <span class="val" id="vDr">0%</span></label>
    <input type="range" id="sDr" min="0" max="255" value="0" oninput="tx()">
  </div>
  <div class="ctrl">
    <label>Speed <span class="val" id="vSpd">50%</span></label>
    <input type="range" id="sSpd" min="0" max="255" value="128" oninput="tx()">
  </div>
</div>

<div class="gel" id="gelBox">
  <div class="gel-code" id="gelCode"></div>
  <div class="gel-name" id="gelName">Tungsten</div>
  <div class="gel-cct" id="gelCCT">3200K</div>
  <div class="gel-cri">CRI: ~80 &middot; she deserves better and she knows it</div>
</div>

</div>

<!-- PRESETS TAB -->
<div class="page" id="pg1">

<div class="save-row">
  <input type="text" id="presetName" placeholder="Preset name..." maxlength="20">
  <button onclick="savePreset()">Save</button>
</div>

<div id="presetList"></div>

</div>

<div class="foot">the platform awaits &middot; DMX &middot; HA &middot; whatever she wants</div>

<script>
var M=0,P=true,db,fails=0,lastTouch=0;
function d(v,fb){return v!=null?v:fb}

/* Tabs */
function stab(n){
  var tabs=document.querySelectorAll('.tab');
  var pages=document.querySelectorAll('.page');
  for(var i=0;i<tabs.length;i++){
    tabs[i].className='tab'+(i===n?' on':'');
    pages[i].className='page'+(i===n?' on':'');
  }
  if(n===1)renderPresets();
}

/* Connection dot */
function setDot(ok){
  var d=document.getElementById('dot');
  if(ok){fails=0;d.className='dot ok';}
  else{fails++;if(fails>2)d.className='dot err';}
}

/* Power */
function tp(){
  P=!P;
  fetch('/api/set',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({power:P})}).then(function(r){return r.json()}).then(function(s){setDot(true);ug(s)}).catch(function(){setDot(false)});
  updPwr();
}
function updPwr(){
  var b=document.getElementById('pwrBtn');
  b.textContent=P?'POWER ON':'POWER OFF';
  b.className=P?'pwr on':'pwr off';
}

/* Send all values */
function tx(){
  lastTouch=Date.now();
  clearTimeout(db);
  db=setTimeout(function(){
    var i=+document.getElementById('sInt').value;
    var c=+document.getElementById('sCCT').value;
    var s=+document.getElementById('sSpd').value;
    var fl=+document.getElementById('sFl').value;
    var st=+document.getElementById('sSt').value;
    var br=+document.getElementById('sBr').value;
    var dr=+document.getElementById('sDr').value;
    var hu=+document.getElementById('sHue').value;
    var sa=+document.getElementById('sSat').value;
    updLabels(i,c,s,fl,st,br,dr,hu,sa);
    updQP(c);
    var body={intensity:i,cct:c,mode:M,speed:s,flicker:fl,strobe:st,breathe:br,drift:dr,hue:hu,sat:sa};
    fetch('/api/set',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify(body)
    }).then(function(r){return r.json()}).then(function(s){setDot(true);ug(s)}).catch(function(){setDot(false)});
  },50);
}
function updLabels(i,c,s,fl,st,br,dr,hu,sa){
  document.getElementById('vInt').textContent=Math.round(i/255*100)+'%';
  document.getElementById('vCCT').textContent=c+'K';
  document.getElementById('vSpd').textContent=Math.round(s/255*100)+'%';
  document.getElementById('vFl').textContent=Math.round(fl/255*100)+'%';
  document.getElementById('vSt').textContent=Math.round(st/255*100)+'%';
  document.getElementById('vBr').textContent=Math.round(br/255*100)+'%';
  document.getElementById('vDr').textContent=Math.round(dr/255*100)+'%';
  document.getElementById('vHue').textContent=hu+'\u00b0';
  document.getElementById('vSat').textContent=Math.round(sa/255*100)+'%';
}

/* CCT quick presets */
function qcct(k){document.getElementById('sCCT').value=k;tx()}
function updQP(c){
  var btns=document.querySelectorAll('.qp button');
  var vals=[2900,4300,5600];
  for(var i=0;i<btns.length;i++)btns[i].className=(Math.abs(c-vals[i])<150)?'on':'';
}

/* Mode: toggle on/off. Off = manual (mode 0) */
function sm(m){
  if(M===m){M=0;}else{M=m;}
  updModes();updFxPanel();tx();
}
function updModes(){
  var b=document.querySelectorAll('#modes .mbtn');
  var names=['','Candle','Golden Hr','Sunrise','Storm','Breathe'];
  for(var i=0;i<b.length;i++)b[i].className='mbtn'+((i+1)===M?' on':'');
  document.getElementById('modeLabel').textContent=(M===0)?'manual':names[M];
}
function updFxPanel(){
  document.getElementById('fxPanel').style.display=(M===0)?'block':'none';
}

/* Update gel display */
function ug(s){
  if(s.gel_name){
    document.getElementById('gelName').textContent=s.gel_name;
    var code=s.gel_code||'';
    document.getElementById('gelCode').textContent=(code&&code!=='\u2014')?code:'';
    document.getElementById('gelCCT').textContent=document.getElementById('sCCT').value+'K';
  }
}

/* Poll */
function poll(){
  fetch('/api/state').then(function(r){return r.json()}).then(function(s){
    setDot(true);
    if(Date.now()-lastTouch>1000){
      document.getElementById('sInt').value=s.intensity;
      document.getElementById('sCCT').value=s.cct;
      document.getElementById('sSpd').value=d(s.speed,128);
      document.getElementById('sFl').value=d(s.flicker,0);
      document.getElementById('sSt').value=d(s.strobe,0);
      document.getElementById('sBr').value=d(s.breathe,0);
      document.getElementById('sDr').value=d(s.drift,0);
      document.getElementById('sHue').value=d(s.hue,0);
      document.getElementById('sSat').value=d(s.sat,0);
      updLabels(s.intensity,s.cct,d(s.speed,128),d(s.flicker,0),d(s.strobe,0),d(s.breathe,0),d(s.drift,0),d(s.hue,0),d(s.sat,0));
    }
    M=s.mode;P=s.power!==false;updModes();updPwr();updFxPanel();updQP(s.cct);ug(s);
  }).catch(function(){setDot(false)});
}
setInterval(poll,2000);
poll();

/* ─── PRESETS (localStorage) ─── */
function getPresets(){
  try{return JSON.parse(localStorage.getItem('tp_presets'))||[];}catch(e){return [];}
}
function putPresets(p){localStorage.setItem('tp_presets',JSON.stringify(p))}
function savePreset(){
  var name=document.getElementById('presetName').value.trim();
  if(!name)return;
  var p=getPresets();
  p.push({
    name:name,
    intensity:+document.getElementById('sInt').value,
    cct:+document.getElementById('sCCT').value,
    mode:M,
    speed:+document.getElementById('sSpd').value,
    flicker:+document.getElementById('sFl').value,
    strobe:+document.getElementById('sSt').value,
    breathe:+document.getElementById('sBr').value,
    drift:+document.getElementById('sDr').value,
    hue:+document.getElementById('sHue').value,
    sat:+document.getElementById('sSat').value
  });
  putPresets(p);
  document.getElementById('presetName').value='';
  renderPresets();
}
function loadPreset(idx){
  var p=getPresets();if(!p[idx])return;
  var pr=p[idx];
  document.getElementById('sInt').value=pr.intensity;
  document.getElementById('sCCT').value=pr.cct;
  document.getElementById('sSpd').value=d(pr.speed,128);
  document.getElementById('sFl').value=d(pr.flicker,0);
  document.getElementById('sSt').value=d(pr.strobe,0);
  document.getElementById('sBr').value=d(pr.breathe,0);
  document.getElementById('sDr').value=d(pr.drift,0);
  document.getElementById('sHue').value=d(pr.hue,0);
  document.getElementById('sSat').value=d(pr.sat,0);
  M=pr.mode||0;
  updModes();updFxPanel();tx();
  stab(0);
}
function delPreset(idx,ev){
  ev.stopPropagation();
  var p=getPresets();p.splice(idx,1);putPresets(p);renderPresets();
}
var mNames=['Manual','Candle','Golden Hr','Sunrise','Storm','Breathe'];
function fxSummary(pr){
  var parts=[];
  if(pr.flicker>0)parts.push('flicker '+Math.round(pr.flicker/255*100)+'%');
  if(pr.strobe>0)parts.push('strobe '+Math.round(pr.strobe/255*100)+'%');
  if(pr.breathe>0)parts.push('breathe '+Math.round(pr.breathe/255*100)+'%');
  if(pr.drift>0)parts.push('drift '+Math.round(pr.drift/255*100)+'%');
  if(pr.sat>0)parts.push('hue '+pr.hue+'\u00b0 sat '+Math.round(pr.sat/255*100)+'%');
  return parts.length?parts.join(' \u00b7 '):'';
}
function renderPresets(){
  var p=getPresets();
  var el=document.getElementById('presetList');
  if(!p.length){el.innerHTML='<div class="empty">No saved presets yet.<br>Set the light how you want it, then save it here.</div>';return;}
  var h='';
  for(var i=0;i<p.length;i++){
    var mn=mNames[p[i].mode||0]||'Manual';
    var fx=fxSummary(p[i]);
    h+='<div class="preset" onclick="loadPreset('+i+')">'
      +'<div class="preset-info">'
      +'<div class="preset-name">'+p[i].name+'</div>'
      +'<div class="preset-detail">'+p[i].cct+'K \u00b7 '
      +Math.round(p[i].intensity/255*100)+'% \u00b7 '+mn+'</div>'
      +(fx?'<div class="preset-fx">'+fx+'</div>':'')
      +'</div>'
      +'<div class="preset-del" onclick="delPreset('+i+',event)">\u00d7</div>'
      +'</div>';
  }
  el.innerHTML=h;
}
</script>
</body>
</html>
)rawliteral";

#endif

// Page web du carrefour (servie par l'ESP32). Chaîne brute : le HTML et le JavaScript sont écrits tels quels.
#pragma once

const char PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Carrefour IoT</title>
<style>
:root{
  --asph:#26282c; --road:#34373d; --sign:#0b4ea2; --sign-d:#083b7c; --paper:#f4f2ea; --mark:#f5c518;
  --red:#ff4b3e; --org:#ffa726; --grn:#27dc6e; --mut:#b9c6dc; --c:#ff4b3e;
}
*{box-sizing:border-box}
html{color-scheme:dark}
body{margin:0;background:var(--asph);color:var(--paper);
  font:15px/1.45 "Bahnschrift","DIN Alternate","Segoe UI Variable Text","Segoe UI",system-ui,sans-serif}
:focus-visible{outline:3px solid var(--mark);outline-offset:2px}
.wrap{max-width:1120px;margin:0 auto;padding:18px 16px 40px}
.top{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap}
h1{font-size:clamp(24px,4.2vw,34px);line-height:1.1;margin:0;font-weight:700}
.sub{color:var(--mut);margin:4px 0 0}
.rule{height:3px;margin:14px 0 18px;background:repeating-linear-gradient(90deg,var(--mark) 0 18px,transparent 18px 32px)}
.link{display:inline-flex;align-items:center;gap:9px;padding:8px 14px;border-radius:999px;background:#1c1e22;border:1px solid #3b3e45;font-size:14px}
.dot{width:10px;height:10px;border-radius:50%;background:var(--red)}
.link.on .dot{background:var(--grn);animation:pulse 1.8s infinite}
.link.sumo{border-color:var(--mark)}
@keyframes pulse{0%{box-shadow:0 0 0 0 rgba(39,220,110,.55)}70%{box-shadow:0 0 0 9px rgba(39,220,110,0)}100%{box-shadow:0 0 0 0 rgba(39,220,110,0)}}

.grid{display:grid;gap:18px;grid-template-columns:minmax(0,1fr)}
@media(min-width:920px){
  .grid{grid-template-columns:minmax(0,1fr) minmax(0,1fr);align-items:start}
  .colL{position:sticky;top:14px}
}
.colR{display:grid;gap:16px}

/* ----- Scène ----- */
.scene{position:relative;border-radius:20px;overflow:hidden;box-shadow:0 0 0 4px #1a1c1f,0 10px 30px rgba(0,0,0,.35);background:#171b20}
.scene canvas{display:block;width:100%;aspect-ratio:1;transition:filter .6s}
.scene.night canvas{filter:brightness(.7) saturate(.8)}
.scene.stop{animation:alarm 1.3s ease-in-out infinite}
@keyframes alarm{50%{box-shadow:0 0 0 4px rgba(255,75,62,.85),0 10px 30px rgba(0,0,0,.35)}}
.chip{position:absolute;left:12px;top:12px;padding:6px 12px;border-radius:999px;background:rgba(18,20,24,.82);
  border:1px solid rgba(244,242,234,.25);font-weight:600;font-size:14px;transition:background .3s}
.anim{display:flex;gap:12px;align-items:center;margin:14px 2px 0;cursor:pointer}
.anim small{display:block;color:var(--mut);font-size:13px}

/* ----- Axes ----- */
.axes{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.axis{background:#1d1f23;border-radius:14px;padding:14px 16px;border-left:6px solid var(--c);transition:border-color .35s}
.an{font-weight:700;font-size:17px}
.ad{color:var(--mut);font-size:13px}
.state{margin-top:8px;font-size:22px;font-weight:700;color:var(--c);transition:color .35s}
.count{min-height:46px;display:flex;align-items:baseline;gap:2px}
.count b{font-size:42px;line-height:1.1;font-variant-numeric:tabular-nums}
.count span{font-size:18px;color:var(--mut)}
.as{color:var(--mut);font-size:13px;min-height:19px}
.bar{height:6px;background:#2d3036;border-radius:3px;overflow:hidden;margin-top:10px}
.bar i{display:block;height:100%;width:0;background:var(--c);transition:width .25s linear,background .35s}

/* ----- Panneaux ----- */
.sign{background:var(--sign);border-radius:18px;padding:22px 22px 20px;
  box-shadow:inset 0 0 0 3px var(--sign),inset 0 0 0 5px rgba(244,242,234,.9),0 6px 0 #062a57}
.sign h2{margin:0 0 12px;font-size:19px;font-weight:700}
.desc{margin:12px 0 0;color:#dbe6f7;min-height:22px}
.modes{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:9px}
.mode{display:flex;gap:8px;align-items:center;justify-content:center;padding:11px 10px;border-radius:12px;
  background:rgba(255,255,255,.08);border:1.5px solid rgba(244,242,234,.35);color:var(--paper);
  font:inherit;font-weight:600;cursor:pointer;transition:transform .12s,background .2s,color .2s}
.mode:hover{background:rgba(255,255,255,.16)}
.mode:active{transform:scale(.96)}
.mode.act{background:var(--paper);color:var(--sign-d);border-color:var(--paper)}
.mode:disabled{opacity:.45;cursor:not-allowed}
.manual{max-height:0;opacity:0;overflow:hidden;transition:max-height .35s ease,opacity .25s,margin .35s}
.manual.open{max-height:110px;opacity:1;margin-top:14px}
.manual .modes{grid-template-columns:1fr 1fr}
.q{margin-top:6px}
.qh{display:flex;justify-content:space-between;gap:8px;margin-top:12px}
.track{height:14px;border-radius:7px;background:rgba(0,0,0,.28);overflow:hidden;margin:6px 0 4px}
.track i{display:block;height:100%;width:0;background:var(--mark);border-radius:7px;transition:width .5s ease}
.est{font-size:14px;color:#dbe6f7}
input[type=range]{width:100%;accent-color:var(--mark)}
input[type=range]:disabled{opacity:.45}
.row{display:flex;gap:12px;align-items:center;justify-content:space-between;margin-top:16px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:16px}
.stat{background:rgba(0,0,0,.22);border-radius:10px;padding:8px 10px}
.stat b{display:block;font-size:22px;font-variant-numeric:tabular-nums}
.stat span{font-size:13px;color:#dbe6f7}
.note{margin-top:14px;padding:10px 12px;border-radius:10px;background:rgba(0,0,0,.25);display:none}
.note.show{display:block}
.btn{margin-top:8px;padding:9px 14px;border-radius:10px;border:0;background:var(--mark);color:#26282c;font:inherit;font-weight:700;cursor:pointer;transition:transform .12s}
.btn:active{transform:scale(.96)}
.set{display:grid;grid-template-columns:90px 1fr 56px;gap:10px;align-items:center;margin:8px 0}
.set b{text-align:right;font-variant-numeric:tabular-nums}
.sw{appearance:none;-webkit-appearance:none;flex:none;width:46px;height:26px;border-radius:13px;background:#1b3f77;position:relative;cursor:pointer;transition:background .2s;border:1.5px solid rgba(244,242,234,.4)}
.sw::after{content:"";position:absolute;top:2px;left:3px;width:19px;height:19px;border-radius:50%;background:var(--paper);transition:left .2s,background .2s}
.sw:checked{background:var(--mark);border-color:var(--mark)}
.sw:checked::after{left:22px;background:#26282c}
.sw:disabled{opacity:.45;cursor:not-allowed}

/* ----- Journal ----- */
.logbox{background:#1d1f23;border-radius:18px;padding:18px 20px}
.logbox h2{margin:0 0 8px;font-size:19px}
.log{list-style:none;margin:0;padding:0}
.log li{display:flex;gap:10px;align-items:center;padding:7px 0;border-top:1px solid #2d3036;animation:slot .3s ease-out}
.log li:first-child{border-top:0}
.log li i{width:10px;height:10px;border-radius:50%;flex:none}
.log li span{flex:1}
.log time{color:var(--mut);font-size:13px;font-variant-numeric:tabular-nums}
.log .empty{color:var(--mut);animation:none}
@keyframes slot{from{opacity:0;transform:translateY(-8px)}to{opacity:1;transform:none}}

.toast{position:fixed;left:50%;bottom:22px;transform:translate(-50%,30px);opacity:0;background:var(--paper);color:#1c1e22;
  padding:10px 18px;border-radius:12px;font-weight:600;box-shadow:0 8px 24px rgba(0,0,0,.4);transition:transform .25s,opacity .25s;pointer-events:none;z-index:9}
.toast.show{transform:translate(-50%,0);opacity:1}

@media(max-width:520px){.axes{grid-template-columns:1fr}.set{grid-template-columns:70px 1fr 50px}}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}

.top .right{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.tbtn{display:inline-flex;align-items:center;gap:8px;padding:8px 14px;border-radius:999px;border:1px solid var(--mark);background:transparent;color:var(--mark);font:inherit;font-size:14px;font-weight:700;cursor:pointer;transition:background .2s,color .2s,transform .12s}
.tbtn:hover{background:var(--mark);color:#26282c}
.tbtn:active{transform:scale(.96)}
.ov{position:fixed;inset:0;background:rgba(10,12,15,.8);display:none;justify-content:center;align-items:flex-start;padding:16px;overflow:auto;z-index:20}
.ov.open{display:flex}
.dlg{position:relative;background:var(--sign);width:min(780px,100%);margin:auto 0;border-radius:18px;padding:22px;
  box-shadow:inset 0 0 0 3px var(--sign),inset 0 0 0 5px rgba(244,242,234,.9),0 6px 0 #062a57}
.dh{display:flex;justify-content:space-between;align-items:flex-start;gap:12px}
.dh h2{margin:0;font-size:21px}
.x{flex:none;width:36px;height:36px;border-radius:50%;border:1.5px solid rgba(244,242,234,.5);background:rgba(255,255,255,.08);color:var(--paper);font:inherit;font-size:16px;cursor:pointer}
.x:hover{background:rgba(255,255,255,.2)}
.dlg h3{margin:20px 0 8px;font-size:16px}
.tabs{display:flex;gap:8px;flex-wrap:wrap;margin:14px 0 10px}
.tabs .mode{padding:8px 12px;font-size:14px}
.tcv{display:block;width:100%;aspect-ratio:680/300;border-radius:12px;background:rgba(0,0,0,.28)}
.tstat{display:flex;flex-wrap:wrap;gap:6px 18px;margin:10px 0 0;color:#dbe6f7;font-size:14px}
.tstat b{color:var(--paper);font-variant-numeric:tabular-nums}
.tctl{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:6px}
.res{display:grid;grid-template-columns:130px 1fr 130px;gap:6px 10px;align-items:center;font-size:14px}
.res .tr{height:12px;border-radius:6px;background:rgba(0,0,0,.28);overflow:hidden}
.res .tr i{display:block;height:100%;border-radius:6px;background:rgba(244,242,234,.55)}
.res .tr i.me{background:var(--mark)}
.res b{font-variant-numeric:tabular-nums;text-align:right;font-weight:600}
.facts{margin:6px 0 0;padding-left:20px;color:#dbe6f7;font-size:14px}
.facts li{margin:3px 0}
.fine{margin:12px 0 0;color:#dbe6f7;font-size:13px}
@media(max-width:520px){.res{grid-template-columns:100px 1fr 100px}.dlg{padding:18px 16px}}
</style>
</head>
<body>
<div class="wrap">
  <header class="top">
    <div>
      <h1>Carrefour à 4 feux</h1>
      <p class="sub">Axe 1 : feux A et C. Axe 2 : feux B et D.</p>
    </div>
    <div class="right">
      <button class="tbtn" id="dqnBtn" onclick="openDqn()" aria-haspopup="dialog">📈 Entraînement DQN</button>
      <div class="link" id="sumoLink" role="status"><span class="dot"></span><span id="sumoTxt">SUMO non connecté</span></div>
      <div class="link" id="link" role="status"><span class="dot"></span><span id="linkTxt">Connexion…</span></div>
    </div>
  </header>
  <div class="rule"></div>

  <div class="grid">
    <section class="colL">
      <div class="scene" id="scene">
        <canvas id="cv" width="400" height="400" aria-label="Plan animé du carrefour"></canvas>
        <iframe id="sumoFrame" title="Simulation SUMO en direct" style="display:none;width:100%;aspect-ratio:4/3;border:0;background:#12161a" loading="lazy"></iframe>
        <div class="chip" id="chip">Mode …</div>
      </div>
      <label class="anim" id="animLbl">
        <input type="checkbox" class="sw" id="anim" checked>
        <span>Animer les voitures<small>Elles s'arrêtent et repartent selon les feux réels de l'ESP32.</small></span>
      </label>
    </section>

    <section class="colR">
      <div class="axes">
        <div class="axis" id="ax0">
          <div class="an">Axe 1</div><div class="ad">Feux A et C</div>
          <div class="state" id="st0">–</div>
          <div class="count"><b id="n0">–</b><span id="u0"></span></div>
          <div class="as" id="as0"></div>
          <div class="bar"><i id="b0"></i></div>
        </div>
        <div class="axis" id="ax1">
          <div class="an">Axe 2</div><div class="ad">Feux B et D</div>
          <div class="state" id="st1">–</div>
          <div class="count"><b id="n1">–</b><span id="u1"></span></div>
          <div class="as" id="as1"></div>
          <div class="bar"><i id="b1"></i></div>
        </div>
      </div>

      <div class="sign">
        <h2>Mode de fonctionnement</h2>
        <div class="modes" role="group" aria-label="Mode de fonctionnement">
          <button class="mode" data-m="auto" onclick="setMode('auto')"><span>🔁</span>Automatique</button>
          <button class="mode" data-m="smart" onclick="setMode('smart')"><span>🧠</span>Intelligent</button>
          <button class="mode" data-m="dqn" id="mDqn" onclick="setMode('dqn')"><span>🤖</span>DQN (SUMO)</button>
          <button class="mode" data-m="manual" onclick="setMode('manual')"><span>✋</span>Manuel</button>
          <button class="mode" data-m="night" onclick="setMode('night')"><span>🌙</span>Nuit</button>
          <button class="mode" data-m="stop" onclick="setMode('stop')"><span>⛔</span>Stop</button>
        </div>
        <p class="desc" id="desc"></p>
        <div class="manual" id="manual">
          <div class="modes">
            <button class="mode" id="mb0" onclick="manual(0)">Vert pour l'axe 1</button>
            <button class="mode" id="mb1" onclick="manual(1)">Vert pour l'axe 2</button>
          </div>
        </div>
      </div>

      <div class="sign">
        <h2>Module intelligent</h2>
        <div class="q">
          <div class="qh"><span>Axe 1 en attente</span><b><span id="c0">0</span> véhicules</b></div>
          <div class="track"><i id="f0"></i></div>
          <input type="range" min="0" max="30" value="0" id="q0" oninput="traffic(0,this.value)" aria-label="Véhicules en attente sur l'axe 1">
          <div class="est">Vert prévu : <b id="e0">5 s</b></div>
        </div>
        <div class="q">
          <div class="qh"><span>Axe 2 en attente</span><b><span id="c1">0</span> véhicules</b></div>
          <div class="track"><i id="f1"></i></div>
          <input type="range" min="0" max="30" value="0" id="q1" oninput="traffic(1,this.value)" aria-label="Véhicules en attente sur l'axe 2">
          <div class="est">Vert prévu : <b id="e1">5 s</b></div>
        </div>
        <label class="row">
          <span>Générer du trafic automatiquement</span>
          <input type="checkbox" class="sw" id="simSw" onchange="sim(this.checked)">
        </label>
        <div class="stats">
          <div class="stat"><b id="p0">0</b><span>Passés axe 1</span></div>
          <div class="stat"><b id="p1">0</b><span>Passés axe 2</span></div>
          <div class="stat"><b id="cy">0</b><span>Cycles</span></div>
        </div>
        <div class="note" id="sumoNote">SUMO est connecté : les véhicules en attente viennent de la simulation. Les curseurs sont verrouillés.</div>
        <div class="note" id="smartNote">Le mode Intelligent n'est pas actif. Les durées de vert ne s'adaptent pas au trafic.
          <br><button class="btn" onclick="setMode('smart')">Activer le mode Intelligent</button></div>
      </div>

      <div class="sign">
        <h2>Durées des feux</h2>
        <div class="set"><label for="sg">Vert</label><input type="range" id="sg" min="3" max="30" value="5" oninput="$('vg').textContent=this.value"><b><span id="vg">5</span> s</b></div>
        <div class="set"><label for="sy">Orange</label><input type="range" id="sy" min="1" max="5" value="2" oninput="$('vy').textContent=this.value"><b><span id="vy">2</span> s</b></div>
        <div class="set"><label for="sr">Tout rouge</label><input type="range" id="sr" min="0" max="3" value="1" oninput="$('vr').textContent=this.value"><b><span id="vr">1</span> s</b></div>
        <button class="btn" onclick="saveCfg()">Enregistrer les durées</button>
      </div>

      <div class="logbox">
        <h2>Journal</h2>
        <ol class="log" id="log"><li class="empty">Les changements de feux et de mode apparaîtront ici.</li></ol>
      </div>
    </section>
  </div>
</div>
<div class="toast" id="toast" role="status"></div>
<div class="ov" id="ov" onclick="if(event.target===this)closeDqn()">
  <div class="dlg" role="dialog" aria-modal="true" aria-labelledby="dt">
    <div class="dh">
      <h2 id="dt">Entraînement de l'agent DQN</h2>
      <button class="x" id="dx" onclick="closeDqn()" aria-label="Fermer">✕</button>
    </div>
    <p class="desc">Un agent apprend, par essais dans le simulateur SUMO, quel axe mettre au vert toutes les 5 secondes. À chaque épisode (30 minutes de trafic simulé, avec une heure de pointe), il reçoit une récompense négative proportionnelle à l'attente des voitures arrêtées. Au fil des épisodes, il cherche à la réduire.</p>
    <div class="tabs" role="group" aria-label="Courbe affichée">
      <button class="mode act" data-t="w" onclick="dqnTab('w')">Attente moyenne</button>
      <button class="mode" data-t="r" onclick="dqnTab('r')">Récompense</button>
      <button class="mode" data-t="e" onclick="dqnTab('e')">Exploration ε</button>
    </div>
    <canvas class="tcv" id="tc" width="680" height="300" role="img" aria-label="Courbe d'apprentissage du DQN"></canvas>
    <div class="tstat" aria-live="polite">
      <span>Épisode <b id="te">100</b> / 100</span>
      <span>ε = <b id="tep">0.05</b></span>
      <span id="tph"></span>
    </div>
    <div class="tctl"><button class="btn" id="tplay" onclick="playDqn()">▶ Rejouer l'entraînement</button></div>
    <p class="fine" id="tnote"></p>
    <h3>Résultat après entraînement</h3>
    <div class="res" id="res"></div>
    <p class="fine">Attente moyenne par véhicule, mesurée dans SUMO sur 3 essais de 30 minutes que l'agent n'a jamais vus. Ce sont des résultats de simulation, pas des mesures sur le montage.</p>
    <h3>Comment l'agent est construit</h3>
    <ul class="facts">
      <li><b>Ce qu'il voit :</b> voitures arrêtées et présentes sur chaque axe, axe au vert, durée du vert (7 nombres).</li>
      <li><b>Ce qu'il choisit :</b> l'axe 1 (feux A et C) ou l'axe 2 (feux B et D) au vert.</li>
      <li><b>Son cerveau :</b> réseau de neurones 7 → 64 → 64 → 2, mémoire d'expériences, réseau cible.</li>
      <li><b>Son entraînement :</b> 100 épisodes avec un trafic différent à chaque fois.</li>
    </ul>
  </div>
</div>

<script>
const $=id=>document.getElementById(id);
const MODES={auto:"Automatique",smart:"Intelligent",manual:"Manuel",night:"Nuit",stop:"Stop",dqn:"DQN"};
const DESC={
  auto:"Cycle fixe : vert, orange, puis rouge, avec les durées réglées plus bas.",
  smart:"Le vert s'adapte au nombre de véhicules en attente sur chaque axe.",
  manual:"Vous choisissez l'axe qui passe au vert.",
  night:"Orange clignotant sur les quatre feux.",
  stop:"Les quatre feux restent au rouge.",
  dqn:"L'agent DQN, qui tourne avec SUMO sur le PC, choisit l'axe au vert. L'ESP32 gère l'orange et le tout-rouge."};
const NOM=["Rouge","Orange","Vert","Éteint"];
const PASSE=["passe au rouge","passe à l'orange","passe au vert"];
const COL=["#ff4b3e","#ffa726","#27dc6e","#6b7280"];
let showingSumo=false;
let S=null,tPoll=0,busy=false,grab=0,cfgInit=false,prevL=null,prevMode=null,prevSumo=null;

/* ---------- Messages ---------- */
let tt;
function toast(m){const e=$("toast");e.textContent=m;e.classList.add("show");clearTimeout(tt);tt=setTimeout(()=>e.classList.remove("show"),2200);}
function set(id,t){const e=$(id);t=String(t);if(e.textContent!==t)e.textContent=t;}

/* ---------- Ordres vers l'ESP32 ---------- */
function api(url,msg){
  return fetch(url,{cache:"no-store"}).then(r=>{if(!r.ok)throw r.status;if(msg)toast(msg);setTimeout(poll,80);return true;})
    .catch(c=>{toast(c===409?"Le mode DQN demande que SUMO soit connecté":"L'ESP32 ne répond pas");return false;});
}
function setMode(m){api("/api/mode?m="+m,"Mode "+MODES[m]+" activé");}
function manual(g){
  api("/api/manual?g="+g,"Vert demandé pour l'axe "+(g+1)).then(ok=>{
    if(ok&&(!S||S.mode!=="manual"))api("/api/mode?m=manual","Mode Manuel activé");
  });
}
function sim(on){api("/api/sim?on="+(on?1:0),on?"Trafic automatique activé":"Trafic automatique arrêté");}
function saveCfg(){api(`/api/config?green=${$("sg").value}&yellow=${$("sy").value}&allred=${$("sr").value}`,"Durées enregistrées");}
const pend={};
function traffic(g,n){
  setQueue(g,n);grab=performance.now();
  clearTimeout(pend[g]);
  pend[g]=setTimeout(()=>fetch(`/api/traffic?g=${g}&n=${n}`).catch(()=>{}),120);
}
function setQueue(g,n){set("c"+g,n);$("f"+g).style.width=(n/30*100)+"%";set("e"+g,Math.min(20,5+Number(n))+" s");}

/* ---------- Journal ---------- */
function logAdd(txt,color){
  const ol=$("log"),em=ol.querySelector(".empty");if(em)em.remove();
  const li=document.createElement("li");
  li.innerHTML=`<i style="background:${color}"></i><span>${txt}</span><time>${new Date().toLocaleTimeString("fr-FR")}</time>`;
  ol.prepend(li);
  while(ol.children.length>7)ol.lastChild.remove();
}

/* ---------- Lecture de l'état ---------- */
function setLink(ok){$("link").classList.toggle("on",ok);set("linkTxt",ok?"Connecté à l'ESP32":"ESP32 injoignable");}
async function poll(){
  if(busy)return;busy=true;
  try{
    const r=await fetch("/api/status",{cache:"no-store"});if(!r.ok)throw 0;
    S=await r.json();tPoll=performance.now();setLink(true);onStatus();
  }catch(e){setLink(false);}
  busy=false;
}
function onStatus(){
  const m=S.mode,sumo=!!S.sumo;
  document.querySelectorAll(".modes .mode[data-m]").forEach(b=>{
    const a=b.dataset.m===m;b.classList.toggle("act",a);b.setAttribute("aria-pressed",a);
  });
  $("mDqn").disabled=!sumo&&m!=="dqn";
  $("mDqn").title=sumo?"":"Disponible quand SUMO est connecté";
  set("desc",DESC[m]);set("chip","Mode "+MODES[m]);
  // SUMO connecté : la simulation SUMO remplace l'animation de la page
  showingSumo=sumo&&!!S.url;
  const sf=$("sumoFrame");
  if(showingSumo&&sf.dataset.u!==S.url){sf.src=S.url+"/?embed=1";sf.dataset.u=S.url;}
  sf.style.display=showingSumo?"block":"none";
  cv.style.display=showingSumo?"none":"block";
  $("animLbl").style.display=showingSumo?"none":"flex";
  $("sumoLink").classList.toggle("on",sumo);$("sumoLink").classList.toggle("sumo",sumo);
  set("sumoTxt",sumo?"SUMO connecté":"SUMO non connecté");
  $("scene").classList.toggle("night",m==="night");
  $("scene").classList.toggle("stop",m==="stop");
  $("manual").classList.toggle("open",m==="manual");
  const cible=(S.l[0]===2||S.l[0]===1)?0:((S.l[1]===2||S.l[1]===1)?1:-1);
  $("mb0").classList.toggle("act",cible===0);$("mb1").classList.toggle("act",cible===1);
  $("smartNote").classList.toggle("show",m!=="smart"&&!sumo);
  $("sumoNote").classList.toggle("show",sumo);
  $("simSw").checked=S.sim;
  $("simSw").disabled=sumo;$("q0").disabled=sumo;$("q1").disabled=sumo;
  if(sumo||performance.now()-grab>1500){
    for(let g=0;g<2;g++){$("q"+g).value=S.c[g];setQueue(g,S.c[g]);}
  }
  set("p0",S.passed[0]);set("p1",S.passed[1]);set("cy",S.cycles);
  if(!cfgInit){
    $("sg").value=S.cfg.g;$("sy").value=S.cfg.y;$("sr").value=S.cfg.r;
    set("vg",S.cfg.g);set("vy",S.cfg.y);set("vr",S.cfg.r);cfgInit=true;
  }
  // journal
  if(prevMode!==null&&prevMode!==m)logAdd("Mode "+MODES[m],"#f4f2ea");
  if(prevSumo!==null&&prevSumo!==sumo)logAdd(sumo?"SUMO connecté":"SUMO déconnecté","#f5c518");
  if(prevL&&m!=="night"&&m!=="stop"&&prevMode!=="night"&&prevMode!=="stop"){
    for(let a=0;a<2;a++){
      if(prevL[a]!==S.l[a]&&S.l[a]!==3)logAdd("Axe "+(a+1)+" "+PASSE[S.l[a]],COL[S.l[a]]);
    }
  }
  prevL=S.l.slice();prevMode=m;prevSumo=sumo;
  renderAxes();
}

/* ---------- Comptes à rebours ---------- */
function remNow(){return S&&S.rem>=0?Math.max(0,S.rem-(performance.now()-tPoll)):-1;}
const sec=ms=>Math.ceil(ms/1000);
function renderAxes(){
  if(!S)return;
  const p=S.phase,rem=remNow(),o=S.cfg.y*1000,r=S.cfg.r*1000,m=S.mode;
  for(let a=0;a<2;a++){
    const l=S.l[a];
    let big="–",unit="",sub="",frac=0,txt=NOM[l],color=COL[l];
    if(m==="night"){txt="Clignotant";color=COL[1];big="";sub="Orange clignotant";}
    else if(m==="stop"){sub="Arrêt général";}
    else if(l===2){
      if(rem<0){big="∞";sub=m==="dqn"?"Décidé par l'agent DQN":"Maintenu au vert";frac=1;}
      else{big=sec(rem);unit=" s";sub="avant l'orange";frac=1-rem/Math.max(1,S.green);}
    }else if(l===1){big=sec(rem);unit=" s";sub="avant le rouge";frac=1-rem/Math.max(1,o);}
    else{
      let t=-1;
      if(rem>=0){
        if(a===0){if(p===3)t=rem+o+r;else if(p===4)t=rem+r;else if(p===5)t=rem;}
        else{if(p===0)t=rem+o+r;else if(p===1)t=rem+r;else if(p===2)t=rem;}
      }
      if(t>=0){big=sec(t);unit=" s";sub="avant le vert";}
      else sub=m==="manual"?"En attente de votre choix":(m==="dqn"?"En attente de l'agent DQN":"À l'arrêt");
    }
    set("st"+a,txt);set("n"+a,big);set("u"+a,unit);set("as"+a,sub);
    $("ax"+a).style.setProperty("--c",color);
    $("b"+a).style.width=(Math.max(0,Math.min(1,frac))*100)+"%";
  }
}

/* ---------- Carrefour animé ---------- */
const cv=$("cv"),ctx=cv.getContext("2d"),anim=$("anim"),W=400;
if(window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches)anim.checked=false;
function fit(){
  const dpr=window.devicePixelRatio||1,w=cv.clientWidth||400;
  cv.width=Math.round(w*dpr);cv.height=Math.round(w*dpr);
  ctx.setTransform(w*dpr/W,0,0,w*dpr/W,0,0);
}
window.addEventListener("resize",fit);fit();

function rr(x,y,w,h,r){ctx.beginPath();if(ctx.roundRect)ctx.roundRect(x,y,w,h,r);else ctx.rect(x,y,w,h);ctx.fill();}

const LIGHTS=[
  {n:"A",g:0,x:112,y:52, v:true, o:[2,1,0],lx:126,ly:44},
  {n:"B",g:1,x:262,y:112,v:false,o:[0,1,2],lx:307,ly:106},
  {n:"D",g:1,x:48, y:260,v:false,o:[2,1,0],lx:93, ly:304},
  {n:"C",g:0,x:260,y:258,v:true, o:[0,1,2],lx:274,ly:362}
];
const LC=["#ff4b3e","#ffa726","#27dc6e"];
const br=[[0,0,0],[0,0,0]];

function drawRoad(){
  ctx.fillStyle="#171b20";ctx.fillRect(0,0,W,W);
  ctx.fillStyle="#2a3037";
  rr(0,0,142,142,12);rr(258,0,142,142,12);rr(0,258,142,142,12);rr(258,258,142,142,12);
  ctx.fillStyle="#34373d";ctx.fillRect(150,0,100,W);ctx.fillRect(0,150,W,100);
  ctx.strokeStyle="rgba(245,197,24,.75)";ctx.lineWidth=2;ctx.setLineDash([12,10]);
  ctx.beginPath();
  ctx.moveTo(200,0);ctx.lineTo(200,150);ctx.moveTo(200,250);ctx.lineTo(200,W);
  ctx.moveTo(0,200);ctx.lineTo(150,200);ctx.moveTo(250,200);ctx.lineTo(W,200);
  ctx.stroke();ctx.setLineDash([]);
  ctx.fillStyle="rgba(244,242,234,.2)";
  for(let i=0;i<5;i++){
    ctx.fillRect(154+i*18,128,10,14);ctx.fillRect(154+i*18,258,10,14);
    ctx.fillRect(128,154+i*18,14,10);ctx.fillRect(258,154+i*18,14,10);
  }
  ctx.strokeStyle="#f4f2ea";ctx.lineWidth=3;
  ctx.beginPath();
  ctx.moveTo(150,148);ctx.lineTo(200,148);
  ctx.moveTo(200,252);ctx.lineTo(250,252);
  ctx.moveTo(148,200);ctx.lineTo(148,250);
  ctx.moveTo(252,150);ctx.lineTo(252,200);
  ctx.stroke();
}

function drawLight(L){
  const w=L.v?28:90,h=L.v?90:28;
  ctx.fillStyle="#0a0c10";rr(L.x,L.y,w,h,9);
  ctx.strokeStyle="#464a52";ctx.lineWidth=1.5;ctx.beginPath();
  if(ctx.roundRect)ctx.roundRect(L.x,L.y,w,h,9);else ctx.rect(L.x,L.y,w,h);ctx.stroke();
  for(let j=0;j<3;j++){
    const cx=L.v?L.x+14:L.x+17+j*28,cy=L.v?L.y+17+j*28:L.y+14,t=L.o[j],b=br[L.g][t];
    ctx.globalAlpha=.2;ctx.fillStyle=LC[t];ctx.beginPath();ctx.arc(cx,cy,9,0,7);ctx.fill();
    if(b>.02){
      ctx.globalAlpha=.12*b;ctx.beginPath();ctx.arc(cx,cy,30,0,7);ctx.fill();
      ctx.globalAlpha=b;ctx.shadowColor=LC[t];ctx.shadowBlur=20*b;
      ctx.beginPath();ctx.arc(cx,cy,9,0,7);ctx.fill();
      ctx.shadowBlur=0;ctx.globalAlpha=.35*b;ctx.fillStyle="#fff";
      ctx.beginPath();ctx.arc(cx-2.5,cy-2.5,3,0,7);ctx.fill();
    }
    ctx.globalAlpha=1;
  }
  ctx.fillStyle="#b9c6dc";ctx.font="bold 13px Bahnschrift,Segoe UI,sans-serif";ctx.textAlign="center";
  ctx.fillText(L.n,L.lx,L.ly);
}

/* Voitures : t = distance parcourue dans le sens de la marche (ligne d'arrêt à 148) */
const APP=[
  {g:0,x:t=>175,  y:t=>t,   a:Math.PI/2},
  {g:0,x:t=>225,  y:t=>W-t, a:-Math.PI/2},
  {g:1,x:t=>t,    y:t=>225, a:0},
  {g:1,x:t=>W-t,  y:t=>175, a:Math.PI}
];
const CARC=["#e8ecf3","#f5c518","#5aa9ff","#ff7a59","#9be564","#c7a4ff","#f2f2f2","#7de3d0"];
const cars=[[],[],[],[]];
const STOP=148,LEN=24,CW=13,GAP=7,VMAX=75,T0=-26;

function boxBusy(i,night){
  const g=APP[i].g,prio=Math.floor(performance.now()/4000)%2;
  for(let j=0;j<4;j++){
    if(APP[j].g===g)continue;
    for(const c of cars[j]){
      if(c.t+LEN/2>150&&c.t-LEN/2<250)return true;
      if(night&&g!==prio&&c.t+LEN/2>STOP-36&&c.t<150)return true;
    }
  }
  return false;
}
function stepCars(dt){
  const night=!!S&&S.mode==="night";
  for(let i=0;i<4;i++){
    const list=cars[i],ap=APP[i],L=S?S.l[ap.g]:0,c=S?S.c[ap.g]:0;
    const rate=Math.min(1.6,.22+.09*c);
    const tail=list.length?list[list.length-1]:null;
    if(Math.random()<rate*dt&&list.length<9&&(!tail||tail.t>T0+LEN+GAP))
      list.push({t:T0,v:VMAX*.6,c:CARC[Math.floor(Math.random()*CARC.length)],br:false});
    for(let k=0;k<list.length;k++){
      const car=list[k],lead=k?list[k-1]:null;
      let limit=lead?lead.t-LEN-GAP:Infinity;
      const front=car.t+LEN/2;
      let halt=false;
      if(front<=STOP+1){
        if(!night&&(L===0||L===3||(L===1&&STOP-front>26)))halt=true;
        if(!halt&&boxBusy(i,night))halt=true;
      }
      if(halt)limit=Math.min(limit,STOP-1-LEN/2);
      const vmax=night?40:VMAX,room=limit-car.t;
      let target=vmax;
      if(room<35)target=vmax*Math.max(0,room/35);
      car.v+=(target-car.v)*Math.min(1,dt*5);
      car.t=Math.max(car.t,Math.min(car.t+car.v*dt,limit));
      car.br=target<vmax*.98&&room<35;
    }
    while(list.length&&list[0].t>W+40)list.shift();
  }
}
function drawCar(car,ap){
  ctx.save();ctx.translate(ap.x(car.t),ap.y(car.t));ctx.rotate(ap.a);
  ctx.fillStyle="rgba(0,0,0,.35)";rr(-LEN/2+1,-CW/2+2,LEN,CW,4);
  ctx.fillStyle=car.c;rr(-LEN/2,-CW/2,LEN,CW,4);
  ctx.fillStyle="rgba(20,30,45,.85)";rr(-3,-CW/2+2,9,CW-4,2);
  ctx.fillStyle=car.br?"#ff3b3b":"#7a1d1d";
  ctx.fillRect(-LEN/2,-CW/2+1,2,3);ctx.fillRect(-LEN/2,CW/2-4,2,3);
  ctx.fillStyle="#fff6c9";
  ctx.fillRect(LEN/2-2,-CW/2+1,2,3);ctx.fillRect(LEN/2-2,CW/2-4,2,3);
  ctx.restore();
}
anim.addEventListener("change",()=>{if(!anim.checked)for(const l of cars)l.length=0;});

let last=performance.now();
function frame(now){
  const dt=Math.min(.05,(now-last)/1000);last=now;
  for(let g=0;g<2;g++)for(let t=0;t<3;t++){
    const tg=(S&&S.l[g]===t)?1:0;br[g][t]+=(tg-br[g][t])*Math.min(1,dt*9);
  }
  ctx.clearRect(0,0,W,W);
  drawRoad();
  if(anim.checked&&!showingSumo){stepCars(dt);for(let i=0;i<4;i++)for(const c of cars[i])drawCar(c,APP[i]);}
  LIGHTS.forEach(drawLight);
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);

/* ---------- Entraînement du DQN ---------- */
const TW=[11.89,35.07,13.26,11.08,8.89,7.57,9.92,7.56,9.22,10.03,16.21,12.27,12.14,8.0,10.42,6.72,14.39,9.39,10.32,11.63,8.36,7.26,8.3,6.92,11.79,16.57,8.35,11.66,8.27,11.85,7.3,11.22,6.79,9.65,11.01,9.94,12.41,7.34,6.85,7.47,5.18,10.91,10.24,5.74,7.67,7.56,9.94,5.58,5.97,7.32,4.8,11.25,8.03,9.39,6.46,5.2,7.42,12.28,7.8,5.63,5.82,7.35,10.69,10.13,6.27,9.45,8.89,6.12,10.76,5.26,8.13,7.07,12.3,8.73,5.67,10.21,6.07,5.72,8.67,6.69,8.34,10.19,8.04,11.88,8.4,6.4,7.2,5.33,7.55,10.49,8.16,6.9,9.28,4.81,9.54,6.99,7.57,8.77,13.4,7.65];
const TR=[-116.64,-213.51,-78.68,-117.65,-51.02,-41.87,-45.8,-38.6,-38.74,-96.65,-63.26,-47.01,-88.22,-31.86,-40.2,-45.44,-63.13,-29.93,-68.99,-2218.6,-41.86,-29.73,-26.77,-32.6,-2190.29,-185.84,-73.21,-99.38,-48.42,-38.2,-38.67,-41.66,-42.43,-44.23,-93.33,-24.88,-32.49,-31.53,-13.01,-45.4,-32.9,-844.4,-39.01,-22.61,-14.97,-21.89,-90.47,-28.12,-34.86,-25.32,-22.82,-114.42,-42.65,-29.21,-34.99,-23.33,-26.14,-215.12,-43.36,-31.98,-30.82,-39.42,-23.03,-81.76,-21.7,-49.46,-82.31,-36.33,-35.11,-29.98,-41.0,-11.47,-131.59,-26.03,-41.8,-26.06,-25.14,-28.34,-20.57,-12.22,-15.25,-57.14,-4608.38,-95.11,-38.17,-26.28,-18.47,-5067.05,-11.88,-44.71,-26.3,-49.83,-32.51,-19.08,-52.46,-16.62,-28.42,-67.8,-128.43,-11.8];
const TNOTE={
  w:"Chaque point est un épisode. Le trafic change à chaque épisode, les points sont donc dispersés. La ligne jaune est la moyenne sur 10 épisodes : l'attente baisse nettement.",
  r:"Récompense totale d'un épisode (plus proche de 0 = mieux). Elle dépend aussi du trafic de l'épisode, d'où la dispersion. La ligne jaune est la moyenne sur 10 épisodes.",
  e:"ε est la part des décisions prises au hasard. Elle baisse de 100 % à 5 % pendant les 60 premiers épisodes : l'agent explore d'abord, puis utilise ce qu'il a appris."};
const RES=[
  ["Carrefour réel d'El Jadida (OpenStreetMap), avec piétons et heure de pointe",[["Automatique",11.2,"référence"],["Intelligent (règle)",10.6,"-5 %"],["Aléatoire",14.9,"+34 %"],["DQN",11.1,"-1 %"]]]];
let tTab="w",tN=100,tTimer=0,tPrev=null;
const eps=n=>Math.max(.05,1-(n-1)/60);
function dqnSeries(){return tTab==="w"?TW:(tTab==="r"?TR:TW.map((_,i)=>eps(i+1)));}
function fmt(v){return tTab==="e"?Math.round(v*100)+" %":(tTab==="r"?Math.round(v):v.toFixed(1));}
function drawTrain(){
  const c=$("tc"),x=c.getContext("2d"),dpr=window.devicePixelRatio||1,w=c.clientWidth||680,h=c.clientHeight||300;
  c.width=Math.round(w*dpr);c.height=Math.round(h*dpr);x.setTransform(dpr,0,0,dpr,0,0);
  const S=dqnSeries(),L=44,Rr=w-12,T=14,B=h-46;
  let lo=Math.min(...S),hi=Math.max(...S);
  if(tTab==="e"){lo=0;hi=1;}else if(tTab==="w"){lo=0;hi=Math.ceil(hi);}else{hi=Math.min(0,Math.ceil(hi/10)*10);lo=Math.floor(lo/10)*10;}
  if(hi===lo)hi=lo+1;
  const px=i=>L+(Rr-L)*i/99,py=v=>B-(B-T)*(v-lo)/(hi-lo);
  x.font="12px Bahnschrift,Segoe UI,sans-serif";x.fillStyle="#dbe6f7";x.strokeStyle="rgba(244,242,234,.18)";x.lineWidth=1;
  x.textAlign="right";x.textBaseline="middle";
  for(let k=0;k<=4;k++){const v=lo+(hi-lo)*k/4,y=py(v);x.beginPath();x.moveTo(L,y);x.lineTo(Rr,y);x.stroke();x.fillText(fmt(v),L-6,y);}
  x.textAlign="center";x.textBaseline="top";
  for(const e of [1,25,50,75,100]){x.fillText(e,px(e-1),B+7);}
  x.fillText("épisode",(L+Rr)/2,B+26);
  x.textAlign="left";
  const n=tN;
  if(tTab!=="e"){
    x.fillStyle="rgba(244,242,234,.55)";
    for(let i=0;i<n;i++){x.beginPath();x.arc(px(i),py(S[i]),2.6,0,7);x.fill();}
  }
  x.strokeStyle="#f5c518";x.lineWidth=2.6;x.lineJoin="round";x.beginPath();
  for(let i=0;i<n;i++){
    let v=S[i];
    if(tTab!=="e"){let a=0,m=0;for(let k=Math.max(0,i-9);k<=i;k++){a+=S[k];m++;}v=a/m;}
    i?x.lineTo(px(i),py(v)):x.moveTo(px(i),py(v));
  }
  x.stroke();
  if(n>0){x.fillStyle="#f5c518";x.beginPath();x.arc(px(n-1),py(tTab==="e"?S[n-1]:avg(S,n-1)),4.5,0,7);x.fill();}
  const e=eps(n);
  set("te",n);set("tep",e.toFixed(2));
  set("tph",e>.6?"Phase : exploration (surtout au hasard)":(e>.2?"Phase : apprentissage (essais et expérience)":"Phase : il applique ce qu'il a appris"));
}
function avg(S,i){let a=0,m=0;for(let k=Math.max(0,i-9);k<=i;k++){a+=S[k];m++;}return a/m;}
function dqnTab(t){
  tTab=t;stopPlay();tN=100;
  document.querySelectorAll(".tabs .mode").forEach(b=>{const a=b.dataset.t===t;b.classList.toggle("act",a);b.setAttribute("aria-pressed",a);});
  set("tnote",TNOTE[t]);$("tc").setAttribute("aria-label","Courbe : "+({w:"attente moyenne",r:"récompense",e:"exploration"})[t]+" par épisode");
  drawTrain();
}
function stopPlay(){clearInterval(tTimer);tTimer=0;$("tplay").textContent="▶ Rejouer l'entraînement";}
function playDqn(){
  if(tTimer){stopPlay();tN=100;drawTrain();return;}
  if(window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches){tN=100;drawTrain();return;}
  tN=1;drawTrain();$("tplay").textContent="⏹ Arrêter";
  tTimer=setInterval(()=>{tN++;drawTrain();if(tN>=100)stopPlay();},70);
}
function buildRes(){
  let h="";
  for(const [titre,li] of RES){
    h+=`<div style="grid-column:1/-1;margin-top:6px;font-weight:700">${titre}</div>`;
    for(const [nom,v,d] of li){
      h+=`<span>${nom}</span><span class="tr"><i class="${nom==="DQN"?"me":""}" style="width:${Math.min(100,v/16*100)}%"></i></span><b>${v.toFixed(1).replace(".",",")} s · ${d}</b>`;
    }
  }
  $("res").innerHTML=h;
}
function openDqn(){
  $("ov").classList.add("open");document.body.style.overflow="hidden";
  buildRes();dqnTab(tTab);$("dx").focus();
}
function closeDqn(){
  stopPlay();$("ov").classList.remove("open");document.body.style.overflow="";$("dqnBtn").focus();
}
document.addEventListener("keydown",e=>{
  if(!$("ov").classList.contains("open"))return;
  if(e.key==="Escape"){closeDqn();return;}
  if(e.key==="Tab"){
    const f=[...$("ov").querySelectorAll("button")].filter(b=>b.offsetParent!==null);
    if(!f.length)return;
    const a=f[0],z=f[f.length-1];
    if(e.shiftKey&&document.activeElement===a){e.preventDefault();z.focus();}
    else if(!e.shiftKey&&document.activeElement===z){e.preventDefault();a.focus();}
  }
});
window.addEventListener("resize",()=>{if($("ov").classList.contains("open"))drawTrain();});

setInterval(poll,600);
setInterval(renderAxes,100);
poll();
</script>
</body>
</html>
)rawliteral";

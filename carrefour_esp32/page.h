// Page web du carrefour (servie par l'ESP32). Chaîne brute : le HTML et le JavaScript sont écrits tels quels.
#pragma once

const char PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Carrefour intelligent</title>
<link rel="icon" type="image/svg+xml" href="data:image/svg+xml,%3Csvg xmlns=%22http://www.w3.org/2000/svg%22 viewBox=%220 0 64 64%22 role=%22img%22 aria-label=%22Carrefour intelligent%22%3E%3Cdefs%3E%3ClinearGradient id=%22fond%22 x1=%220%22 y1=%220%22 x2=%221%22 y2=%221%22%3E%3Cstop offset=%220%22 stop-color=%22#3b2f29%22/%3E%3Cstop offset=%221%22 stop-color=%22#15100e%22/%3E%3C/linearGradient%3E%3CradialGradient id=%22halo%22 cx=%22.5%22 cy=%22.5%22 r=%22.5%22%3E%3Cstop offset=%220%22 stop-color=%22#27dc6e%22 stop-opacity=%22.55%22/%3E%3Cstop offset=%221%22 stop-color=%22#27dc6e%22 stop-opacity=%220%22/%3E%3C/radialGradient%3E%3C/defs%3E%3Crect width=%2264%22 height=%2264%22 rx=%2216%22 fill=%22url(#fond)%22/%3E%3Crect x=%22.75%22 y=%22.75%22 width=%2262.5%22 height=%2262.5%22 rx=%2215.25%22 fill=%22none%22 stroke=%22#fff6e9%22 stroke-opacity=%22.16%22 stroke-width=%221.5%22/%3E%3Cpath d=%22M0 45 L64 31 M14 64 L38 0%22 stroke=%22#fff6e9%22 stroke-opacity=%22.07%22 stroke-width=%229%22/%3E%3Crect x=%2215%22 y=%2211%22 width=%2219%22 height=%2243%22 rx=%229.5%22 fill=%22#0d0a09%22 stroke=%22#fff6e9%22 stroke-opacity=%22.28%22 stroke-width=%221.2%22/%3E%3Ccircle cx=%2224.5%22 cy=%2221%22 r=%225%22 fill=%22#ff4b3e%22 opacity=%22.42%22/%3E%3Ccircle cx=%2224.5%22 cy=%2232.5%22 r=%225%22 fill=%22#ffa726%22 opacity=%22.42%22/%3E%3Ccircle cx=%2224.5%22 cy=%2244%22 r=%2210%22 fill=%22url(#halo)%22/%3E%3Ccircle cx=%2224.5%22 cy=%2244%22 r=%225%22 fill=%22#27dc6e%22/%3E%3Ccircle cx=%2223%22 cy=%2242.5%22 r=%221.4%22 fill=%22#fff%22 opacity=%22.7%22/%3E%3Cg fill=%22none%22 stroke=%22#75dac0%22 stroke-width=%223.2%22 stroke-linecap=%22round%22%3E%3Cpath d=%22M40 22.5a6 6 0 0 1 6 6%22/%3E%3Cpath d=%22M40 14.5a14 14 0 0 1 14 14%22/%3E%3C/g%3E%3Ccircle cx=%2240.5%22 cy=%2228%22 r=%222.6%22 fill=%22#75dac0%22/%3E%3C/svg%3E">
<style>
:root{
  --asph:#0b0f14; --road:#34373d; --sign:#121820; --sign-d:#0b0f14; --paper:#e8edf4; --mark:#f5c518;
  --red:#ff4b3e; --org:#ffa726; --grn:#27dc6e; --mut:#8994a6; --mut2:#a9b4c4; --c:#ff4b3e;
  --card:#121820; --card2:#18202a; --line:#232c38; --line2:#2e3947;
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
.desc{margin:12px 0 0;color:var(--mut2);min-height:22px}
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
.est{font-size:14px;color:var(--mut2)}
input[type=range]{width:100%;accent-color:var(--mark)}
input[type=range]:disabled{opacity:.45}
.row{display:flex;gap:12px;align-items:center;justify-content:space-between;margin-top:16px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:16px}
.stat{background:rgba(0,0,0,.22);border-radius:10px;padding:8px 10px}
.stat b{display:block;font-size:22px;font-variant-numeric:tabular-nums}
.stat span{font-size:13px;color:var(--mut2)}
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

/* ----- Tableau de bord ----- */
.dash{background:#1d1f23;border-radius:18px;padding:18px 20px}
.dash h2{margin:0;font-size:19px}
.dhead{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap}
.ghost{padding:7px 12px;border-radius:10px;border:1px solid #3b3e45;background:transparent;color:var(--paper);font:inherit;font-size:13px;font-weight:600;cursor:pointer}
.ghost:hover{background:#2a2d33}
.kpis{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-top:12px}
.kpi{background:#25282d;border-radius:12px;padding:9px 11px;min-width:0}
.kpi span{display:block;font-size:12px;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.kpi b{display:block;font-size:21px;line-height:1.25;font-variant-numeric:tabular-nums;white-space:nowrap}
.kpi small{font-size:12px;color:var(--mut)}
.leg{display:flex;gap:14px;flex-wrap:wrap;margin:14px 0 6px;font-size:13px;color:var(--mut)}
.leg i{display:inline-block;width:14px;height:4px;border-radius:2px;margin-right:6px;vertical-align:middle}
.dcv{display:block;width:100%;aspect-ratio:680/250;border-radius:12px;background:#17191d}
.share{display:flex;height:10px;border-radius:5px;overflow:hidden;background:#2d3036;margin-top:6px}
.share i{display:block;height:100%;transition:width .5s}
.shl{display:flex;justify-content:space-between;font-size:13px;color:var(--mut);margin-top:10px}
.agent{margin-top:14px;padding:12px 14px;border-radius:12px;background:#25282d;display:none}
.agent.show{display:block}
.agent h3{margin:0 0 6px;font-size:15px}
.qrow{display:grid;grid-template-columns:110px 1fr 64px;gap:8px;align-items:center;font-size:13px;margin:5px 0}
.qrow .tr{height:10px;border-radius:5px;background:#17191d;overflow:hidden}
.qrow .tr i{display:block;height:100%;background:rgba(244,242,234,.45);border-radius:5px;transition:width .4s}
.qrow.win .tr i{background:var(--mark)}
.qrow b{text-align:right;font-variant-numeric:tabular-nums;font-weight:600}
.agent p{margin:8px 0 0;font-size:13px;color:var(--mut)}
@media(max-width:520px){.kpis{grid-template-columns:repeat(2,minmax(0,1fr))}}

.top .right{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.tbtn{display:inline-flex;align-items:center;gap:8px;padding:8px 14px;border-radius:999px;border:1px solid var(--mark);background:transparent;color:var(--mark);font:inherit;font-size:14px;font-weight:700;cursor:pointer;transition:background .2s,color .2s,transform .12s}
.tbtn:hover{background:var(--mark);color:#26282c}
.tbtn:active{transform:scale(.96)}
.ov{position:fixed;inset:0;background:rgba(10,12,15,.8);display:none;justify-content:center;align-items:flex-start;padding:16px;overflow:auto;z-index:100}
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
.tstat{display:flex;flex-wrap:wrap;gap:6px 18px;margin:10px 0 0;color:var(--mut2);font-size:14px}
.tstat b{color:var(--paper);font-variant-numeric:tabular-nums}
.tctl{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:6px}
.res{display:grid;grid-template-columns:130px 1fr 130px;gap:6px 10px;align-items:center;font-size:14px}
.res .tr{height:12px;border-radius:6px;background:rgba(0,0,0,.28);overflow:hidden}
.res .tr i{display:block;height:100%;border-radius:6px;background:rgba(244,242,234,.55)}
.res .tr i.me{background:var(--mark)}
.res b{font-variant-numeric:tabular-nums;text-align:right;font-weight:600}
.facts{margin:6px 0 0;padding-left:20px;color:var(--mut2);font-size:14px}
.facts li{margin:3px 0}
.fine{margin:12px 0 0;color:var(--mut2);font-size:13px}
@media(max-width:520px){.res{grid-template-columns:100px 1fr 100px}.dlg{padding:18px 16px}}

/* ===== Thème « verre dépoli » (inspiré d'un tableau de bord en verre ; CSS pur, sans bibliothèque) ===== */
:root{
  --ink:#221c19; --mut:#4a3c33; --mut2:#382d27; --line:rgb(74 49 33/15%); --rim:rgb(255 253 246/52%);
  --edge-l:rgb(255 254 247/84%); --edge-s:rgb(57 40 28/18%); --gloss:rgb(255 251 242/45%);
  --rail:rgb(241 222 206/50%); --card:rgb(250 242 232/50%); --card-l:rgb(255 251 245/36%); --raised:rgb(255 249 243/82%);
  --inner:rgb(255 250 245/40%); --surface:#f6ece2; --track:rgb(81 49 32/14%); --primary:#261e1b; --primary-ink:#fffaf5;
  --pick:#fff9f3; --coral:#a43c27; --teal:#09644f; --ochre:#996300; --focus:#194b48; --shadow:35 21 14;
  --s1:#2f62c8; --s2:#8a4fd0; --grid:rgb(74 49 33/16%); --plot:rgb(255 250 245/42%);
  --paper:var(--ink); --mark:#261e1b; --card2:var(--inner); --line2:var(--line);
  color-scheme:light;
}
:root[data-theme=dark]{
  --ink:#fff6e9; --mut:#ddcdbf; --mut2:#efe2d6; --line:rgb(243 221 198/19%); --rim:rgb(255 236 212/30%);
  --edge-l:rgb(255 242 225/45%); --edge-s:rgb(11 6 5/30%); --gloss:rgb(255 237 213/12%);
  --rail:rgb(45 32 30/62%); --card:rgb(47 36 34/58%); --card-l:rgb(106 88 81/28%); --raised:rgb(80 67 61/85%);
  --inner:rgb(78 61 56/50%); --surface:#3b302c; --track:rgb(245 226 212/16%); --primary:#f3ddca; --primary-ink:#231a16;
  --pick:#f9eee0; --coral:#ff9177; --teal:#75dac0; --ochre:#f1be58; --focus:#f9bf9b; --shadow:10 4 3;
  --s1:#8db6ff; --s2:#cba6ff; --grid:rgb(243 221 198/16%); --plot:rgb(30 22 20/45%);
  --mark:#f3ddca;
  color-scheme:dark;
}
body{color:var(--ink);font:14px/1.5 "Segoe UI Variable Text","Segoe UI",Manrope,Inter,system-ui,sans-serif;font-weight:520;
  font-variant-numeric:tabular-nums;min-height:100vh;
  background:
    radial-gradient(900px 520px at 12% 8%,rgb(255 214 170/55%),transparent 60%),
    radial-gradient(800px 600px at 92% 18%,rgb(160 196 180/45%),transparent 62%),
    radial-gradient(1000px 700px at 60% 110%,rgb(178 110 70/45%),transparent 60%),
    linear-gradient(160deg,#c9ab92,#a8876e 55%,#8f735f);
  background-attachment:fixed}
html[data-theme=dark] body{background:
    radial-gradient(900px 520px at 12% 8%,rgb(150 90 55/40%),transparent 60%),
    radial-gradient(800px 600px at 92% 18%,rgb(40 90 80/40%),transparent 62%),
    linear-gradient(160deg,#3d2f29,#2a201c 60%,#1d1614);background-attachment:fixed}
:focus-visible{outline:2px solid var(--focus);outline-offset:3px}
.wrap{max-width:1360px;padding:22px 26px 44px}
.rule{display:none}
/* surfaces en verre */
.top,.sign,.dash,.logbox,.axis,.dlg,.scene{
  border:1px solid var(--rim);
  background:linear-gradient(150deg,var(--gloss),transparent 30% 75%,var(--gloss)),var(--card);
  box-shadow:inset 1px 1px 1px var(--edge-l),inset -1px -1px 1px var(--edge-s),0 10px 30px rgb(var(--shadow)/16%);
  -webkit-backdrop-filter:blur(14px) saturate(1.3);backdrop-filter:blur(14px) saturate(1.3)}
.top{border-radius:999px;padding:8px 10px 8px 14px;background:linear-gradient(165deg,var(--gloss),transparent 32% 73%,var(--gloss)),var(--rail)}
h1{font-size:15px;font-weight:850;letter-spacing:.14em;text-transform:uppercase;display:flex;align-items:center;gap:10px}
h1 .logo{width:40px;height:40px;flex:none;border-radius:11px;box-shadow:0 3px 10px rgb(var(--shadow)/28%)}
.sub{font-size:11.5px;color:var(--mut);margin:2px 0 0 50px}
.link,.tbtn,.clock{border-radius:999px;font-size:12px;font-weight:700}
.link{background:var(--inner);border:1px solid var(--line);color:var(--ink)}
.tbtn{background:var(--primary);color:var(--primary-ink);border-color:transparent}
.tbtn:hover{background:var(--primary);color:var(--primary-ink);filter:brightness(1.15)}
.theme{width:40px;height:40px;border-radius:50%;border:1px solid var(--line);background:var(--inner);color:var(--ink);
  font-size:17px;cursor:pointer;display:inline-grid;place-items:center}
.theme:hover{background:var(--raised)}
.clock{color:var(--mut2);padding:7px 6px}
.grid{gap:18px;margin-top:16px}
@media(min-width:1040px){.grid{grid-template-columns:minmax(0,1.1fr) minmax(0,1fr)}}
.scene{border-radius:28px;padding:10px;overflow:hidden}
.scene canvas,.scene iframe{border-radius:20px}
.chip{left:22px;top:22px;background:var(--raised);color:var(--ink);border:1px solid var(--rim);font-size:12px}
.anim{color:var(--ink)}.anim small{color:var(--mut)}
/* cartes */
.sign,.dash,.logbox{border-radius:24px;padding:18px 20px}
.sign h2,.dash h2,.logbox h2{font-size:14px;font-weight:810;letter-spacing:-.02em;text-transform:none;color:var(--ink);margin:0 0 12px}
.dash h2{margin:0}
.axis{border-radius:22px;border-left:1px solid var(--rim);position:relative;overflow:hidden;padding:15px 16px}
.axis::before{content:"";position:absolute;left:0;top:14px;bottom:14px;width:4px;border-radius:0 4px 4px 0;background:var(--c)}
.an{font-size:14px;font-weight:810}.ad{color:var(--mut)}
.state{font-size:17px;font-weight:800}
.count b{font-size:44px;font-weight:820;letter-spacing:-.06em}
.count span,.as{color:var(--mut)}
.bar{background:var(--track)}
.kpis{gap:8px}
.kpi{border-radius:16px;background:linear-gradient(144deg,var(--card-l),transparent 66%),var(--inner);border:1px solid var(--rim);
  box-shadow:inset 0 1px 1px var(--edge-l)}
.kpi:first-child{color:var(--primary-ink);border-color:var(--primary);
  background:radial-gradient(ellipse at 5% -20%,rgb(255 255 255/14%),transparent 65%),var(--primary)}
.kpi:first-child span,.kpi:first-child small{color:var(--primary-ink);opacity:.8}
.kpi span,.kpi small{color:var(--mut)}
.kpi b{font-size:24px;font-weight:820;letter-spacing:-.04em}
.leg{color:var(--mut)}
.dcv,.tcv{background:var(--plot);border:1px solid var(--line)}
.share,.track,.res .tr,.qrow .tr{background:var(--track)}
.shl{color:var(--mut)}.shl b{color:var(--ink)}
.agent{border-radius:16px;background:var(--inner);border:1px solid var(--line)}
.agent p{color:var(--mut)}
.qrow .tr i{background:var(--mut)}.qrow.win .tr i{background:var(--primary)}
/* ===== Mise en page : en-tête fixe, dock des modes à gauche, simulation pleine largeur ===== */
.wrap{max-width:1500px;padding:16px 104px 44px 26px}
.top{position:sticky;top:12px;z-index:30;display:flex;justify-content:space-between;align-items:center}
.hero{margin-top:16px}
.hero .scene{height:clamp(420px,66vh,820px);display:flex;justify-content:center;align-items:center}
.hero .scene canvas{height:100%;width:auto;aspect-ratio:1;max-width:100%}
.hero .scene iframe{width:100%;height:100%}
.herobar{display:flex;justify-content:space-between;align-items:center;gap:12px 24px;flex-wrap:wrap;margin:12px 6px 0}
.herobar .desc{margin:0;font-size:14px;font-weight:650;color:var(--ink)}
.herobar .anim{margin:0}
.row1,.row2,.row3{display:grid;gap:16px;margin-top:16px}
.row0{margin-top:16px}
.row0 .axes{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}
.row0 .axis{display:grid;grid-template-columns:auto 1fr auto;grid-template-areas:"an st count" "ad as count" "bar bar bar";align-items:center;gap:2px 18px;padding:14px 20px}
.row0 .an{grid-area:an}.row0 .ad{grid-area:ad}.row0 .state{grid-area:st;margin:0}.row0 .as{grid-area:as;min-height:0}
.row0 .count{grid-area:count;min-height:0;justify-content:flex-end}.row0 .bar{grid-area:bar;margin-top:10px}
.row1{grid-template-columns:minmax(0,1fr)}
.kbox .kpis{grid-template-columns:repeat(6,minmax(0,1fr));margin-top:10px}
.row2{grid-template-columns:minmax(0,1.8fr) minmax(0,1fr);align-items:start}
.row2 .col{display:grid;gap:16px}
.row2 .dhead{margin-bottom:2px}
.agentbox{display:none}.agentbox.show{display:block}
.agentbox .agent{margin:0;padding:0;border:0;background:transparent}
.row3{grid-template-columns:minmax(0,1fr) minmax(0,1fr);align-items:start}
/* dock vertical des modes, au milieu à droite */
.dock{position:fixed;right:18px;top:50%;transform:translateY(-50%);z-index:40;display:flex;flex-direction:column;gap:4px;padding:6px;
  border-radius:999px;border:1px solid var(--rim);
  background:linear-gradient(165deg,var(--gloss),transparent 32% 73%,var(--gloss)),var(--rail);
  box-shadow:inset 1px 1px 1px var(--edge-l),inset -1px -1px 1px var(--edge-s),0 10px 30px rgb(var(--shadow)/20%);
  -webkit-backdrop-filter:blur(16px) saturate(1.35);backdrop-filter:blur(16px) saturate(1.35)}
.dock .mode{position:relative;width:48px;height:48px;padding:0;border-radius:50%;display:grid;place-items:center;font-weight:800}
.dock .mode .ic{width:19px;height:19px}
.dock .lbl{position:absolute;right:calc(100% + 12px);top:50%;transform:translateY(-50%);white-space:nowrap;pointer-events:none;
  padding:6px 10px;border-radius:9px;background:var(--surface);color:var(--ink);border:1px solid var(--rim);font-size:12px;font-weight:750;
  box-shadow:0 4px 12px rgb(var(--shadow)/20%);opacity:0;transition:opacity .15s}
.dock .mode:is(:hover,:focus-visible) .lbl{opacity:1}
.dock .mode:disabled{opacity:.35}
.dock .manual{max-height:0;overflow:hidden;opacity:0;display:grid;gap:4px;transition:max-height .3s,opacity .2s,margin .3s}
.dock .manual.open{max-height:110px;opacity:1;margin-top:4px;padding-top:6px;border-top:1px solid var(--line)}
.dock .axb{font-size:16px}
@media(max-width:1100px){.kbox .kpis{grid-template-columns:repeat(3,minmax(0,1fr))}.row2,.row3{grid-template-columns:minmax(0,1fr)}}
@media(max-width:760px){
  .wrap{padding:10px 10px 96px}
  .top{top:6px;flex-wrap:wrap;gap:8px}
  .top .right{width:100%;justify-content:flex-start}
  .hero .scene{height:auto}.hero .scene canvas{width:100%;height:auto}.hero .scene iframe{aspect-ratio:1;height:auto}
  .row0 .axes{grid-template-columns:minmax(0,1fr)}.kbox .kpis{grid-template-columns:repeat(2,minmax(0,1fr))}
  .dock{top:auto;bottom:10px;right:auto;left:50%;transform:translateX(-50%);flex-direction:row;padding:5px}
  .dock .mode{width:44px;height:44px}
  .dock .lbl{display:none}
  .dock .manual{max-height:none;max-width:0;display:flex}
  .dock .manual.open{max-width:110px;margin:0 0 0 4px;padding:0 0 0 6px;border-top:0;border-left:1px solid var(--line)}
}
/* pastille de connexion unique */
.conn{position:relative;display:inline-flex;align-items:center;gap:8px;padding:8px 13px;border-radius:999px;cursor:default;
  background:var(--inner);border:1px solid var(--line);font-size:12px;font-weight:750;color:var(--ink)}
.conn .dot{width:9px;height:9px}
.conn[data-s=ok]>.dot{background:var(--grn);animation:pulse 1.8s infinite}
.conn[data-s=warn]>.dot{background:var(--org)}
.conn[data-s=bad]>.dot{background:var(--red)}
.connpop{position:absolute;right:0;top:calc(100% + 8px);display:none;gap:6px;padding:8px;border-radius:16px;background:var(--surface);
  border:1px solid var(--rim);box-shadow:0 10px 26px rgb(var(--shadow)/25%);min-width:230px;z-index:50}
.conn:is(:hover,:focus-within) .connpop{display:grid}
.connpop .link{display:flex}
/* 5. cadre de la carte en verre clair, comme les autres panneaux */
.hero .scene{background:linear-gradient(150deg,var(--gloss),transparent 30% 75%,var(--gloss)),var(--card)!important;padding:10px}
.hero .scene iframe{background:var(--plot)!important}
/* icônes au trait */
.ic{width:17px;height:17px;flex:none;vertical-align:-3px}
.mode .ic{width:16px;height:16px;opacity:.9}
.tbtn,.ghost,.btn{display:inline-flex;align-items:center;gap:7px}
.tbtn .ic,.ghost .ic,.btn .ic{width:15px;height:15px}
.theme .ic,.x .ic{width:18px;height:18px}
.x{display:inline-grid;place-items:center}
/* boutons : pilules, action principale foncée */
.modes{gap:6px;padding:4px;border-radius:20px;background:var(--inner);border:1px solid var(--rim);box-shadow:inset 0 1px 0 var(--gloss)}
.mode{border-radius:999px;background:transparent;border:1px solid transparent;color:var(--ink);font-size:12.5px;font-weight:750;padding:9px 10px}
.mode:hover{background:var(--raised)}
.mode.act{background:var(--primary);color:var(--primary-ink);border-color:var(--primary)}
.mode[data-m=stop]{color:var(--coral)}
.mode[data-m=stop].act{background:var(--coral);border-color:var(--coral);color:#fff}
.manual .modes{background:transparent;border:0;box-shadow:none;padding:0}
.btn{border-radius:999px;background:var(--primary);color:var(--primary-ink);font-size:12.5px;font-weight:790;padding:9px 16px}
.ghost{border-radius:999px;background:var(--raised);border:1px solid var(--rim);color:var(--ink);font-weight:790}
.ghost:hover{background:var(--surface)}
.desc,.est,.stat span,.tstat,.facts,.fine,.qh{color:var(--mut2)}
.tstat b{color:var(--ink)}
.stat,.note{border-radius:14px;background:var(--inner);border:1px solid var(--line)}
input[type=range]{accent-color:var(--primary)}
#f0{background:var(--s1)}#f1{background:var(--s2)}.track i{background:var(--s1)}
.sw{background:var(--track);border-color:var(--line)}
.sw::after{background:var(--raised)}
.sw:checked{background:var(--teal);border-color:var(--teal)}
.sw:checked::after{background:#fff}
.log li{border-top-color:var(--line)}.log time,.log .empty{color:var(--mut)}
.toast{background:var(--primary);color:var(--primary-ink)}
.ov{background:rgb(30 21 17/45%);-webkit-backdrop-filter:blur(5px);backdrop-filter:blur(5px)}
.dlg{border-radius:26px;background:var(--surface)}
.x{border:1px solid var(--line);background:var(--inner);color:var(--ink)}
.tabs .mode{border:1px solid var(--line)}
.res .tr i{background:var(--mut)}.res .tr i.me{background:var(--primary)}
.sub{font-size:12.5px}
.kpi span,.kpi small,.leg,.shl,.ad,.as,.log time{font-size:12.5px}
.chip{font-size:12.5px}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){
  .top,.sign,.dash,.logbox,.axis,.scene{background:var(--surface)}}
@media(prefers-reduced-transparency:reduce){.top,.sign,.dash,.logbox,.axis,.dlg,.scene{background:var(--surface);backdrop-filter:none;-webkit-backdrop-filter:none}}
@media(max-width:760px){.top{border-radius:24px}.sub{margin-left:0}.wrap{padding:12px 12px 30px}}
</style>
</head>
<body>
<div class="wrap">
  <header class="top">
    <div>
      <h1><svg class="logo" xmlns="http://www.w3.org/2000/svg" aria-hidden="true" viewBox="0 0 64 64"><defs><linearGradient id="lgF" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#3b2f29"/><stop offset="1" stop-color="#15100e"/></linearGradient><radialGradient id="lgH" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#27dc6e" stop-opacity=".55"/><stop offset="1" stop-color="#27dc6e" stop-opacity="0"/></radialGradient></defs><rect width="64" height="64" rx="16" fill="url(#lgF)"/><rect x=".75" y=".75" width="62.5" height="62.5" rx="15.25" fill="none" stroke="#fff6e9" stroke-opacity=".16" stroke-width="1.5"/><path d="M0 45 L64 31 M14 64 L38 0" stroke="#fff6e9" stroke-opacity=".07" stroke-width="9"/><rect x="15" y="11" width="19" height="43" rx="9.5" fill="#0d0a09" stroke="#fff6e9" stroke-opacity=".28" stroke-width="1.2"/><circle cx="24.5" cy="21" r="5" fill="#ff4b3e" opacity=".42"/><circle cx="24.5" cy="32.5" r="5" fill="#ffa726" opacity=".42"/><circle cx="24.5" cy="44" r="10" fill="url(#lgH)"/><circle cx="24.5" cy="44" r="5" fill="#27dc6e"/><circle cx="23" cy="42.5" r="1.4" fill="#fff" opacity=".7"/><g fill="none" stroke="#75dac0" stroke-width="3.2" stroke-linecap="round"><path d="M40 22.5a6 6 0 0 1 6 6"/><path d="M40 14.5a14 14 0 0 1 14 14"/></g><circle cx="40.5" cy="28" r="2.6" fill="#75dac0"/></svg>Carrefour intelligent</h1>
      <p class="sub">Av. Ben Badis × Rue Brahim Roudani, El Jadida · Axe 1 : feux A et C · Axe 2 : feux B et D</p>
    </div>
    <div class="right">
      <span class="clock" id="clock" aria-hidden="true"></span>
      <button class="theme" id="themeBtn" onclick="toggleTheme()" aria-label="Changer de thème"></button>
      <button class="tbtn" id="dqnBtn" onclick="openDqn()" aria-haspopup="dialog"><i class="ic" data-ic="courbe"></i>Entraînement DQN</button>
      <div class="conn" id="conn" tabindex="0" role="status" aria-describedby="connPop">
        <span class="dot"></span><span id="connTxt">Connexion…</span>
        <div class="connpop" id="connPop" role="tooltip">
          <div class="link" id="link"><span class="dot"></span><span id="linkTxt">Connexion…</span></div>
          <div class="link" id="sumoLink"><span class="dot"></span><span id="sumoTxt">SUMO non connecté</span></div>
          <div class="link" id="mqttLink" style="display:none"><span class="dot"></span><span id="mqttTxt">MQTT</span></div>
        </div>
      </div>
    </div>
  </header>
  <div class="rule"></div>

  <!-- 1. État des deux axes, en haut -->
  <section class="row0">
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
  </section>

  <!-- 2. Simulation : toute la largeur -->
  <section class="hero">
    <div class="scene" id="scene">
      <canvas id="cv" width="400" height="400" aria-label="Plan animé du carrefour"></canvas>
      <iframe id="sumoFrame" title="Simulation SUMO en direct" style="display:none;border:0;background:#0e1319" loading="lazy"></iframe>
      <div class="chip" id="chip">Mode …</div>
    </div>
    <div class="herobar">
      <p class="desc" id="desc"></p>
      <label class="anim" id="animLbl">
        <input type="checkbox" class="sw" id="anim" checked>
        <span>Animer les voitures<small>Elles s'arrêtent et repartent selon les feux réels de l'ESP32.</small></span>
      </label>
    </div>
  </section>

  <!-- 3. Indicateurs -->
  <section class="row1">
    <div class="dash kbox">
      <div class="dhead">
        <h2>Indicateurs</h2>
        <button class="ghost" onclick="exportCsv()" title="Les 10 dernières minutes, une ligne par seconde"><i class="ic" data-ic="export"></i>Exporter CSV</button>
      </div>
        <div class="kpis">
          <div class="kpi"><span id="kAttL">Attente moyenne</span><b id="kAtt">–</b><small id="kAttS"></small></div>
          <div class="kpi"><span id="kDebitL">Débit</span><b id="kDebit">–</b><small>véhicules / min</small></div>
          <div class="kpi"><span>File la plus longue</span><b id="kMax">–</b><small id="kMaxS">sur 3 min</small></div>
          <div class="kpi"><span>Cycles</span><b id="kCy">–</b><small id="kCyS">durée moy. –</small></div>
          <div class="kpi"><span>Signal Wi-Fi</span><b id="kRssi">–</b><small id="kRssiS"></small></div>
          <div class="kpi"><span>En service depuis</span><b id="kUp">–</b><small id="kHeap"></small></div>
        </div>
    </div>
  </section>

  <!-- 3. Files d'attente, agent DQN et journal -->
  <section class="row2">
    <div class="dash chart">
      <div class="dhead"><h2>Files d'attente · 3 dernières minutes</h2></div>
        <div class="leg" aria-hidden="true">
          <span><i style="background:var(--s1)"></i>File axe 1</span>
          <span><i style="background:var(--s2)"></i>File axe 2</span>
          <span><i style="background:linear-gradient(90deg,var(--s1) 50%,var(--s2) 50%);height:8px"></i>Bande du bas : axe au vert</span>
        </div>
        <canvas class="dcv" id="dcv" width="680" height="250" role="img" aria-label="Véhicules en attente sur chaque axe pendant les 3 dernières minutes"></canvas>
        <div class="shl"><span>Part du vert, axe 1 : <b id="sh0">–</b></span><span>axe 2 : <b id="sh1">–</b></span></div>
        <div class="share" aria-hidden="true"><i id="shb0" style="background:var(--s1);width:50%"></i><i id="shb1" style="background:var(--s2);width:50%"></i></div>
    </div>
    <div class="col">
      <div class="dash agentbox">
        <div class="agent" id="agent" aria-live="polite">
          <h3>Agent DQN : dernière décision</h3>
          <div class="qrow" id="qr0"><span>Axe 1 au vert</span><span class="tr"><i id="qb0"></i></span><b id="qv0">–</b></div>
          <div class="qrow" id="qr1"><span>Axe 2 au vert</span><span class="tr"><i id="qb1"></i></span><b id="qv1">–</b></div>
          <p id="agentTxt"></p>
        </div>
      </div>
      <div class="logbox">
        <h2>Journal</h2>
        <ol class="log" id="log"><li class="empty">Les changements de feux et de mode apparaîtront ici.</li></ol>
      </div>
    </div>
  </section>

  <!-- 4. Réglages -->
  <section class="row3">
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
        <div class="set"><label for="sg">Vert</label><input type="range" id="sg" min="5" max="60" value="10" oninput="$('vg').textContent=this.value"><b><span id="vg">10</span> s</b></div>
        <div class="set"><label for="sy">Orange</label><input type="range" id="sy" min="3" max="5" value="3" oninput="$('vy').textContent=this.value"><b><span id="vy">3</span> s</b></div>
        <div class="set"><label for="sr">Tout rouge</label><input type="range" id="sr" min="2" max="4" value="2" oninput="$('vr').textContent=this.value"><b><span id="vr">2</span> s</b></div>
        <button class="btn" onclick="saveCfg()">Enregistrer les durées</button>
      </div>
  </section>
</div>
<nav class="dock" aria-label="Mode de fonctionnement">
  <button class="mode" data-m="auto" onclick="setMode('auto')" aria-label="Automatique"><i class="ic" data-ic="auto"></i><span class="lbl">Automatique</span></button>
  <button class="mode" data-m="smart" onclick="setMode('smart')" aria-label="Intelligent"><i class="ic" data-ic="smart"></i><span class="lbl">Intelligent</span></button>
  <button class="mode" data-m="dqn" id="mDqn" onclick="setMode('dqn')" aria-label="DQN (SUMO)"><i class="ic" data-ic="dqn"></i><span class="lbl">DQN (SUMO)</span></button>
  <button class="mode" data-m="manual" onclick="setMode('manual')" aria-label="Manuel"><i class="ic" data-ic="manual"></i><span class="lbl">Manuel</span></button>
  <button class="mode" data-m="night" onclick="setMode('night')" aria-label="Nuit"><i class="ic" data-ic="night"></i><span class="lbl">Nuit</span></button>
  <button class="mode" data-m="stop" onclick="setMode('stop')" aria-label="Stop"><i class="ic" data-ic="stop"></i><span class="lbl">Stop</span></button>
  <div class="manual" id="manual">
    <button class="mode axb" id="mb0" onclick="manual(0)" aria-label="Vert pour l'axe 1">1<span class="lbl">Vert pour l'axe 1</span></button>
    <button class="mode axb" id="mb1" onclick="manual(1)" aria-label="Vert pour l'axe 2">2<span class="lbl">Vert pour l'axe 2</span></button>
  </div>
</nav>
<div class="toast" id="toast" role="status"></div>
<div class="ov" id="ov" onclick="if(event.target===this)closeDqn()">
  <div class="dlg" role="dialog" aria-modal="true" aria-labelledby="dt">
    <div class="dh">
      <h2 id="dt">Entraînement de l'agent DQN</h2>
      <button class="x" id="dx" onclick="closeDqn()" aria-label="Fermer"><i class="ic" data-ic="fermer"></i></button>
    </div>
    <p class="desc">Un agent apprend, par essais dans le simulateur SUMO, quel axe mettre au vert toutes les 5 secondes. À chaque épisode (30 minutes de trafic simulé, plus ou moins dense d'un épisode à l'autre), il perd des points à chaque seconde passée à l'arrêt par une voiture. Au fil des épisodes, il cherche à la réduire.</p>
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
    <div class="tctl"><button class="btn" id="tplay" onclick="playDqn()"><i class="ic" data-ic="lecture"></i>Rejouer l'entraînement</button></div>
    <p class="fine" id="tnote"></p>
    <h3>Résultat après entraînement</h3>
    <div class="res" id="res"></div>
    <p class="fine">Attente moyenne par véhicule, mesurée dans SUMO sur <span id="nEssais"></span> essais de 30 minutes que l'agent n'a jamais vus, en comptant aussi les voitures encore bloquées à la fin. Ce sont des résultats de simulation, pas des mesures sur le montage.</p>
    <h3>Comment l'agent est construit</h3>
    <ul class="facts">
      <li><b>Ce qu'il voit :</b> près de la ligne d'arrêt, comme des capteurs : voitures arrêtées à moins de 100 m, voitures présentes à moins de 150 m et attente la plus longue sur chaque axe, plus l'axe au vert et la durée du vert (9 nombres).</li>
      <li><b>Ce qu'il choisit :</b> l'axe 1 (feux A et C) ou l'axe 2 (feux B et D) au vert.</li>
      <li><b>Sa récompense :</b> moins le temps passé à l'arrêt par toutes les voitures depuis sa dernière décision.</li>
      <li><b>Son cerveau :</b> réseau de neurones 9 → 64 → 64 → 2, mémoire d'expériences, réseau cible, Double DQN.</li>
      <li><b>Son entraînement :</b> 100 épisodes avec un trafic différent à chaque fois.</li>
    </ul>
  </div>
</div>

<script>
const $=id=>document.getElementById(id);
/* Icônes au trait, dessinées en SVG (inspirées de Lucide, licence ISC) : nettes à toutes les tailles, sans emoji */
const IC={
  auto:'<path d="m17 2 4 4-4 4"/><path d="M3 11v-1a4 4 0 0 1 4-4h14"/><path d="m7 22-4-4 4-4"/><path d="M21 13v1a4 4 0 0 1-4 4H3"/>',
  smart:'<path d="m12 14 4-4"/><path d="M3.34 19a10 10 0 1 1 17.32 0"/>',
  dqn:'<path d="M12 8V4H8"/><rect width="16" height="12" x="4" y="8" rx="2"/><path d="M2 14h2M20 14h2M15 13v2M9 13v2"/>',
  manual:'<path d="M18 11V6a2 2 0 0 0-4 0"/><path d="M14 10V4a2 2 0 0 0-4 0v2"/><path d="M10 10.5V6a2 2 0 0 0-4 0v8"/><path d="M18 8a2 2 0 1 1 4 0v6a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-6-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15"/>',
  night:'<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>',
  stop:'<path d="M7.86 2h8.28L22 7.86v8.28L16.14 22H7.86L2 16.14V7.86z"/><path d="m15 9-6 6M9 9l6 6"/>',
  courbe:'<path d="M22 7 13.5 15.5 8.5 10.5 2 17"/><path d="M16 7h6v6"/>',
  export:'<path d="M12 15V3"/><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><path d="m7 10 5 5 5-5"/>',
  fermer:'<path d="M18 6 6 18M6 6l12 12"/>',
  lune:'<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>',
  soleil:'<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/>',
  lecture:'<path d="M6 3l14 9-14 9z"/>',
  arret:'<rect x="5" y="5" width="14" height="14" rx="2"/>'
};
const icone=n=>'<svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+IC[n]+'</svg>';
document.querySelectorAll("i[data-ic]").forEach(e=>{e.outerHTML=icone(e.dataset.ic);});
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
function setLink(ok){$("link").classList.toggle("on",ok);set("linkTxt",ok?"Connecté à l'ESP32":"ESP32 injoignable");majConn();}
// Une seule pastille : vert = tout va bien, orange = un service manque, rouge = carte injoignable
function majConn(){
  const esp=$("link").classList.contains("on"),sumo=$("sumoLink").classList.contains("on");
  const mqOn=$("mqttLink").style.display!=="none",mq=$("mqttLink").classList.contains("on");
  let t,c;
  if(!esp){t="ESP32 injoignable";c="bad";}
  else if(mqOn&&!mq){t="MQTT déconnecté";c="warn";}
  else if(!sumo){t="ESP32 connecté · sans SUMO";c="ok";}
  else{t="Tout est connecté";c="ok";}
  set("connTxt",t);$("conn").dataset.s=c;
}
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
  document.querySelectorAll(".dock .mode[data-m]").forEach(b=>{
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
  $("chip").style.display=showingSumo?"none":"";      // la vue SUMO affiche déjà le mode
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
  const mq=S.sys?S.sys.mqtt:null;
  $("mqttLink").style.display=(mq===null||mq===undefined)?"none":"inline-flex";
  $("mqttLink").classList.toggle("on",mq===true);
  set("mqttTxt",mq?"MQTT connecté":"MQTT déconnecté");
  majConn();
  renderAxes();
}

/* ---------- Tableau de bord ---------- */
const H=[],HMAX=600,VUE=180;
const cssv=n=>getComputedStyle(document.documentElement).getPropertyValue(n).trim();
function setTheme(t){document.documentElement.dataset.theme=t;$("themeBtn").innerHTML=icone(t==="dark"?"soleil":"lune");
  $("themeBtn").title=t==="dark"?"Thème clair":"Thème sombre";try{localStorage.setItem("theme",t);}catch(e){}drawDash();if($("ov").classList.contains("open"))drawTrain();}
function toggleTheme(){setTheme(document.documentElement.dataset.theme==="dark"?"light":"dark");}
let R=null,rBusy=false,cycT=[];
async function pollSumo(){   // statistiques et agent DQN, lus sur le PC qui fait tourner SUMO
  if(!S||!S.sumo||!S.url){R=null;return;}
  if(rBusy)return;rBusy=true;
  try{const r=await fetch(S.url+"/api/resume",{cache:"no-store"});R=r.ok?await r.json():null;}catch(e){R=null;}
  rBusy=false;
}
function record(){
  if(!S)return;
  const g=S.l[0]===2?0:(S.l[1]===2?1:-1);
  if(H.length&&S.cycles>H[H.length-1].cy)cycT.push(Date.now());
  while(cycT.length>11)cycT.shift();
  H.push({t:Date.now(),c:[S.c[0],S.c[1]],g,m:S.mode,cy:S.cycles,p:S.passed[0]+S.passed[1],
         s:R&&R.stats?R.stats.sortis:null,a:R&&R.stats?R.stats.attente_moy:null});
  while(H.length>HMAX)H.shift();
  renderDash();
}
function fmtDuree(s){s=Math.floor(s);const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?h+" h "+String(m).padStart(2,"0"):(m?m+" min "+String(s%60).padStart(2,"0"):s+" s");}
function renderDash(){
  const n=H.length;if(!n)return;
  const last=H[n-1],ago=H[Math.max(0,n-61)],dt=(last.t-ago.t)/60000;
  // débit : véhicules sortis de SUMO si connecté, sinon véhicules passés comptés par l'ESP32
  let deb="–";
  if(dt>0.05){
    if(last.s!==null&&ago.s!==null)deb=((last.s-ago.s)/dt).toFixed(1);
    else if(last.s===null&&ago.s===null)deb=((last.p-ago.p)/dt).toFixed(1);
  }
  set("kDebit",deb.replace(".",","));set("kDebitL",last.s!==null?"Débit (SUMO)":"Débit");
  // avec SUMO : attente moyenne mesurée ; sans SUMO : véhicules en attente maintenant (toujours rempli)
  if(R&&R.stats){set("kAttL","Attente moyenne");set("kAtt",R.stats.attente_moy.toFixed(1).replace(".",",")+" s");set("kAttS",R.stats.sortis+" véhicules arrivés (SUMO)");}
  else{set("kAttL","En attente maintenant");set("kAtt",S.c[0]+S.c[1]);set("kAttS","véhicules, axes 1 et 2");}
  const w=H.slice(-VUE);let mx=0,ax=0;
  for(const h of w)for(let a=0;a<2;a++)if(h.c[a]>mx){mx=h.c[a];ax=a;}
  set("kMax",mx);set("kMaxS",mx?"axe "+(ax+1)+", sur 3 min":"sur 3 min");
  set("kCy",S.cycles);
  set("kCyS",cycT.length>1?"cycle moy. "+Math.round((cycT[cycT.length-1]-cycT[0])/(cycT.length-1)/1000)+" s":"cycle moy. –");
  const sy=S.sys||{};
  if(sy.rssi){const q=sy.rssi>-60?"excellent":(sy.rssi>-70?"bon":(sy.rssi>-80?"faible":"très faible"));set("kRssi",sy.rssi+" dBm");set("kRssiS",q);}
  else{set("kRssi","Point d'accès");set("kRssiS","réseau Carrefour-ESP32");}
  set("kUp",sy.up!==undefined?fmtDuree(sy.up):"–");
  set("kHeap",sy.heap?"mémoire libre "+Math.round(sy.heap/1024)+" Ko":"");
  let g0=0,g1=0;for(const h of w){if(h.g===0)g0++;else if(h.g===1)g1++;}
  const tg=g0+g1;
  set("sh0",tg?Math.round(g0/tg*100)+" %":"–");set("sh1",tg?Math.round(g1/tg*100)+" %":"–");
  $("shb0").style.width=(tg?g0/tg*100:50)+"%";$("shb1").style.width=(tg?g1/tg*100:50)+"%";
  // agent DQN
  const d=R&&R.dqn;
  $("agent").classList.toggle("show",!!(d&&S.mode==="dqn"));
  document.querySelector(".agentbox").classList.toggle("show",!!(d&&S.mode==="dqn"));
  if(d&&d.q){
    const lo=Math.min(...d.q),hi=Math.max(...d.q),span=Math.max(1e-6,hi-lo);
    for(let a=0;a<2;a++){
      $("qr"+a).classList.toggle("win",a===d.axe);
      $("qb"+a).style.width=(25+75*(d.q[a]-lo)/span)+"%";
      set("qv"+a,d.q[a].toFixed(2).replace(".",","));
    }
    set("agentTxt",`À t = ${Math.round(d.t)} s de simulation, l'agent a choisi l'axe ${d.axe+1}. Voitures arrêtées à moins de 100 m : ${d.arretes[0]} (axe 1), ${d.arretes[1]} (axe 2). Attente la plus longue : ${Math.round(d.attente_max[0])} s et ${Math.round(d.attente_max[1])} s. La barre la plus longue est l'action que l'agent juge la meilleure (valeur Q).`);
  }
  drawDash();
}
function drawDash(){
  const c=$("dcv"),x=c.getContext("2d"),dpr=window.devicePixelRatio||1,w=c.clientWidth||680,h=c.clientHeight||250;
  if(c.width!==Math.round(w*dpr)){c.width=Math.round(w*dpr);c.height=Math.round(h*dpr);}
  x.setTransform(dpr,0,0,dpr,0,0);x.clearRect(0,0,w,h);
  const L=34,Rr=w-10,T=12,B=h-44,BAND=B+12,now=H.length?H[H.length-1].t:Date.now();
  const pts=H.filter(p=>now-p.t<=VUE*1000);
  let hi=4;for(const p of pts)hi=Math.max(hi,p.c[0],p.c[1]);hi=Math.ceil(hi/4)*4;   // multiple de 4 : graduations entières
  const px=t=>Rr-(Rr-L)*(now-t)/(VUE*1000),py=v=>B-(B-T)*v/hi;
  const AX=[cssv("--s1"),cssv("--s2")],MUT=cssv("--mut");
  x.font="12px 'Segoe UI',sans-serif";x.fillStyle=MUT;x.strokeStyle=cssv("--grid");x.lineWidth=1;
  x.textAlign="right";x.textBaseline="middle";
  for(let k=0;k<=4;k++){const v=hi*k/4,y=py(v);x.beginPath();x.moveTo(L,y);x.lineTo(Rr,y);x.stroke();x.fillText(Math.round(v),L-6,y);}
  x.textAlign="center";x.textBaseline="top";
  for(const s of [180,120,60,0])x.fillText(s?"-"+(s/60)+" min":"maintenant",Math.min(Rr-30,Math.max(L+20,px(now-s*1000))),BAND+14);
  // bande : quel axe est au vert
  for(let i=0;i<pts.length;i++){
    const p=pts[i],x0=px(p.t),x1=i+1<pts.length?px(pts[i+1].t):Rr;
    x.fillStyle=p.g<0?cssv("--track"):AX[p.g];x.fillRect(x0,BAND,Math.max(1,x1-x0),8);
  }
  for(let a=0;a<2;a++){
    x.strokeStyle=AX[a];x.lineWidth=2.4;x.lineJoin="round";x.beginPath();
    pts.forEach((p,i)=>i?x.lineTo(px(p.t),py(p.c[a])):x.moveTo(px(p.t),py(p.c[a])));
    x.stroke();
    if(pts.length){const p=pts[pts.length-1];x.fillStyle=AX[a];x.beginPath();x.arc(px(p.t),py(p.c[a]),3.5,0,7);x.fill();}
  }
  if(!pts.length){x.fillStyle=MUT;x.textAlign="center";x.textBaseline="middle";x.fillText("En attente des premières mesures…",(L+Rr)/2,(T+B)/2);}
}
function exportCsv(){
  if(!H.length){toast("Pas encore de mesures");return;}
  const l=["heure;mode;file_axe1;file_axe2;axe_au_vert;cycles;vehicules_passes_esp32;vehicules_arrives_sumo;attente_moy_sumo_s"];
  for(const h of H)l.push([new Date(h.t).toLocaleTimeString("fr-FR"),h.m,h.c[0],h.c[1],h.g<0?"":h.g+1,h.cy,h.p,h.s??"",h.a??""].join(";"));
  const a=document.createElement("a");
  a.href=URL.createObjectURL(new Blob(["\ufeff"+l.join("\n")],{type:"text/csv"}));
  a.download="carrefour_"+new Date().toISOString().slice(0,19).replace(/[:T]/g,"-")+".csv";
  document.body.appendChild(a);a.click();a.remove();
  toast("Fichier CSV téléchargé");
}
window.addEventListener("resize",drawDash);

/* ---------- Comptes à rebours ---------- */
function remNow(){return S&&S.rem>=0?Math.max(0,S.rem-(performance.now()-tPoll)):-1;}
const sec=ms=>Math.ceil(ms/1000);
function renderAxes(){
  if(!S)return;
  const p=S.phase,rem=remNow(),o=S.cfg.y*1000,r=S.cfg.r*1000,m=S.mode;
  for(let a=0;a<2;a++){
    const l=S.l[a];
    let big="–",unit="",sub="",frac=0,txt=NOM[l],color=COL[l];
    if(m==="night"&&l!==0&&S.l[0]===S.l[1]){txt="Clignotant";color=COL[1];big="";sub="Orange clignotant";}
    else if(m==="stop"&&l===0){sub="Arrêt général";}
    else if(m==="night"&&l===0){sub="Avant le clignotant";}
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
const TW=[25.4,12.68,17.11,9.44,8.88,20.94,10.07,23.93,10.49,15.08,9.16,10.1,20.41,13.58,26.39,11.82,14.04,10.13,11.48,10.12,12.04,8.62,20.08,11.68,22.6,8.42,14.29,9.24,8.96,12.59,12.29,7.36,8.31,12.59,9.94,7.59,13.03,7.33,10.98,7.04,6.5,15.28,10.42,11.43,17.6,7.67,5.71,11.57,7.18,10.33,11.55,6.98,7.62,12.51,7.59,7.75,10.95,9.04,9.56,12.75,5.61,7.12,9.93,13.99,8.78,5.24,11.18,10.49,12.18,13.9,11.88,8.02,6.34,12.96,7.4,5.92,9.87,7.04,6.35,10.33,18.58,12.13,10.11,7.71,10.3,12.03,17.85,7.8,10.83,13.55,10.15,14.41,15.29,8.39,21.2,9.4,13.6,10.25,7.59,12.88];
const TR=[-319.13,-38.58,-168.26,-43.42,-53.63,-202.65,-66.19,-272.88,-70.01,-112.02,-55.61,-34.05,-276.49,-143.75,-278.05,-93.99,-62.7,-71.29,-112.63,-82.23,-59.17,-46.02,-220.06,-109.88,-264.72,-41.45,-145.36,-68.1,-68.48,-46.54,-87.99,-49.93,-30.25,-78.1,-25.88,-46.17,-38.51,-29.22,-91.66,-30.6,-19.55,-165.75,-46.1,-66.69,-203.1,-39.08,-43.6,-77.41,-32.25,-45.14,-91.54,-41.46,-19.8,-82.51,-64.29,-19.04,-91.75,-37.55,-27.77,-44.44,-14.15,-19.63,-56.99,-62.37,-60.99,-26.53,-99.22,-73.31,-88.11,-83.48,-54.08,-20.05,-36.46,-81.12,-11.4,-45.8,-40.93,-43.51,-27.82,-29.84,-170.12,-31.21,-80.11,-66.58,-41.38,-99.99,-205.16,-30.51,-74.98,-113.67,-26.34,-161.38,-150.26,-22.72,-195.51,-52.14,-54.92,-27.35,-21.67,-77.55];
const TNOTE={
  w:"Chaque point est un épisode. Le trafic change à chaque épisode, les points sont donc dispersés. La ligne est la moyenne sur 10 épisodes : l'attente baisse pendant l'exploration, puis se stabilise.",
  r:"Récompense totale d'un épisode : moins le temps passé à l'arrêt par toutes les voitures (plus haut = mieux). Elle dépend aussi du trafic de l'épisode, d'où la dispersion. La ligne est la moyenne sur 10 épisodes.",
  e:"ε est la part des décisions prises au hasard. Elle baisse de 100 % à 5 % pendant les 60 premiers épisodes : l'agent explore d'abord, puis utilise ce qu'il a appris."};
const N_ESSAIS=10;
const RES=[["Carrefour réel d'El Jadida (OpenStreetMap), avec piétons et heure de pointe",[["Automatique",14.6,"référence"],["Intelligent (règle)",16.8,"+15 %"],["Aléatoire",22.5,"+55 %"],["DQN",14.5,"à égalité"]]]];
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
  x.font="12px 'Segoe UI',sans-serif";x.fillStyle=cssv("--mut");x.strokeStyle=cssv("--grid");x.lineWidth=1;
  x.textAlign="right";x.textBaseline="middle";
  for(let k=0;k<=4;k++){const v=lo+(hi-lo)*k/4,y=py(v);x.beginPath();x.moveTo(L,y);x.lineTo(Rr,y);x.stroke();x.fillText(fmt(v),L-6,y);}
  x.textAlign="center";x.textBaseline="top";
  for(const e of [1,25,50,75,100]){x.fillText(e,px(e-1),B+7);}
  x.fillText("épisode",(L+Rr)/2,B+26);
  x.textAlign="left";
  const n=tN;
  if(tTab!=="e"){
    x.fillStyle=cssv("--mut");
    for(let i=0;i<n;i++){x.beginPath();x.arc(px(i),py(S[i]),2.6,0,7);x.fill();}
  }
  x.strokeStyle=cssv("--coral");x.lineWidth=2.6;x.lineJoin="round";x.beginPath();
  for(let i=0;i<n;i++){
    let v=S[i];
    if(tTab!=="e"){let a=0,m=0;for(let k=Math.max(0,i-9);k<=i;k++){a+=S[k];m++;}v=a/m;}
    i?x.lineTo(px(i),py(v)):x.moveTo(px(i),py(v));
  }
  x.stroke();
  if(n>0){x.fillStyle=cssv("--coral");x.beginPath();x.arc(px(n-1),py(tTab==="e"?S[n-1]:avg(S,n-1)),4.5,0,7);x.fill();}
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
function stopPlay(){clearInterval(tTimer);tTimer=0;$("tplay").innerHTML=icone("lecture")+"Rejouer l'entraînement";}
function playDqn(){
  if(tTimer){stopPlay();tN=100;drawTrain();return;}
  if(window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches){tN=100;drawTrain();return;}
  tN=1;drawTrain();$("tplay").innerHTML=icone("arret")+"Arrêter";
  tTimer=setInterval(()=>{tN++;drawTrain();if(tN>=100)stopPlay();},70);
}
function buildRes(){
  let h="";
  for(const [titre,li] of RES){
    h+=`<div style="grid-column:1/-1;margin-top:6px;font-weight:700">${titre}</div>`;
    for(const [nom,v,d] of li){
      h+=`<span>${nom}</span><span class="tr"><i class="${nom==="DQN"?"me":""}" style="width:${Math.min(100,v/Math.max(...RES[0][1].map(x=>x[1]))*100)}%"></i></span><b>${v.toFixed(1).replace(".",",")} s · ${d}</b>`;
    }
  }
  $("res").innerHTML=h;set("nEssais",N_ESSAIS);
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
let th0="light";try{th0=localStorage.getItem("theme")||(matchMedia("(prefers-color-scheme: dark)").matches?"dark":"light");}catch(e){}
setTheme(th0);
setInterval(record,1000);
setInterval(()=>set("clock",new Date().toLocaleTimeString("fr-FR")),1000);
setInterval(pollSumo,1000);
poll();
</script>
</body>
</html>
)rawliteral";

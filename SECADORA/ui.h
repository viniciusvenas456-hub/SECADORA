const char UI_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="pt-BR" data-theme="dark"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>Filament Care C3</title>
<style>
:root{--bg0:#040a1e;--bg1:#0a1a44;--card:rgba(14,30,70,.58);--card2:rgba(20,42,92,.55);--line:rgba(70,130,255,.32);--t:#f1f6ff;--m:#9db3d8;--blue:#2f7bff;--cyan:#22d3ee;--green:#34d399;--orange:#fb923c;--purple:#a78bfa;--red:#ef4444;--yellow:#fbbf24;--glow:0 0 22px rgba(47,123,255,.28);--side:rgba(8,20,52,.75);--chip:rgba(10,24,60,.7)}
[data-theme=light]{--bg0:#e8effb;--bg1:#f6f9ff;--card:rgba(255,255,255,.82);--card2:rgba(235,242,255,.9);--line:rgba(60,110,220,.3);--t:#0f1d3a;--m:#5b6f94;--glow:0 4px 18px rgba(47,123,255,.15);--side:rgba(255,255,255,.8);--chip:rgba(255,255,255,.85)}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;min-height:100%}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;color:var(--t);background:radial-gradient(1200px 700px at 78% -10%,var(--bg1),var(--bg0) 70%) fixed;overflow-x:hidden}
svg{display:block}
#app{display:grid;grid-template-columns:196px 1fr;min-height:100vh}
.side{position:sticky;top:0;height:100vh;padding:16px 12px;background:var(--side);border-right:1px solid var(--line);backdrop-filter:blur(14px);display:flex;flex-direction:column;gap:6px}
.logo{display:flex;justify-content:center;padding:6px 0 14px;color:var(--cyan);filter:drop-shadow(0 0 10px rgba(34,211,238,.7))}
.nav{display:flex;flex-direction:column;gap:6px}
.nav button{all:unset;cursor:pointer;display:flex;align-items:center;gap:10px;padding:11px 12px;border-radius:12px;border:1px solid var(--line);background:var(--chip);color:var(--t);font-size:14px;position:relative;transition:.15s}
.nav button:hover{border-color:var(--blue);box-shadow:var(--glow)}
.nav button.on{background:linear-gradient(90deg,#1d6bff,#2d8cff);border-color:#5aa2ff;color:#fff;box-shadow:0 0 18px rgba(47,123,255,.55)}
.nav button svg{width:20px;height:20px;flex:none}
.badge{position:absolute;right:8px;top:6px;background:var(--red);color:#fff;font-size:10px;font-weight:700;border-radius:99px;min-width:16px;height:16px;display:none;align-items:center;justify-content:center;padding:0 4px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--green);box-shadow:0 0 8px var(--green);margin-left:auto}
.promo{margin-top:auto;border:1px solid var(--line);border-radius:16px;padding:12px;background:linear-gradient(160deg,rgba(47,123,255,.25),rgba(10,24,60,.6));text-align:center;font-style:italic;font-weight:700;font-size:13px}
main{padding:18px 20px 28px;min-width:0}
header{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin-bottom:16px}
header .ttl{flex:1;min-width:220px}
h1{margin:0;font-size:28px;letter-spacing:-.3px}
.sub{color:var(--cyan);font-size:15px;margin-top:2px}
.chip{display:flex;align-items:center;gap:9px;padding:9px 16px;border:1px solid var(--line);background:var(--chip);border-radius:99px;font-size:15px;box-shadow:var(--glow)}
.chip svg{width:22px;height:22px;color:var(--cyan)}
.chip .led{width:14px;height:14px;border-radius:50%;background:var(--green);box-shadow:0 0 10px var(--green)}
.chip.off .led{background:var(--red);box-shadow:0 0 10px var(--red)}
.chip.clock{font-weight:600;line-height:1.15;font-size:14px}
.theme{display:flex;border:1px solid var(--line);border-radius:99px;background:var(--chip);overflow:hidden}
.theme button{all:unset;cursor:pointer;padding:9px 12px;color:var(--m)}
.theme button.on{background:rgba(255,255,255,.12);color:var(--yellow)}
.theme svg{width:20px;height:20px}
.card{background:var(--card);border:1px solid var(--line);border-radius:20px;padding:16px;box-shadow:var(--glow),inset 0 1px 0 rgba(255,255,255,.06);backdrop-filter:blur(10px);min-width:0}
.card h3{margin:0 0 10px;font-size:16px;display:flex;align-items:center;gap:8px}
.card h3 svg{width:22px;height:22px;color:var(--cyan)}
.page{display:none}.page.on{display:block}
.row1{display:grid;grid-template-columns:1.45fr repeat(4,1fr);gap:14px;margin-bottom:14px}
.main2{display:grid;grid-template-columns:minmax(0,1fr) 330px;gap:14px}
.stack{display:flex;flex-direction:column;gap:14px;min-width:0}
.two{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.gauge{display:flex;align-items:center;justify-content:center;position:relative;min-height:230px}
.gauge .g{position:relative;width:230px;height:230px}
.gauge svg.arc{width:100%;height:100%}
.gauge .mid{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center}
.gauge .mid .ic{color:var(--cyan);width:38px;height:38px;filter:drop-shadow(0 0 8px var(--cyan))}
.gauge .big{font-size:46px;font-weight:700;line-height:1}
.gauge .big small{font-size:24px;font-weight:500}
.gauge .alvo{color:var(--m);margin-top:6px;font-size:16px}
.state{position:absolute;bottom:2px;left:50%;transform:translateX(-50%);display:flex;align-items:center;gap:8px;padding:6px 16px;border-radius:99px;background:rgba(5,40,40,.85);border:1px solid var(--green);font-weight:700;color:#dffcf0;white-space:nowrap}
.state svg{width:20px;height:20px;color:var(--green)}
.state.warn{border-color:var(--orange);background:rgba(60,30,5,.85)}.state.warn svg{color:var(--orange)}
.state.err{border-color:var(--red);background:rgba(70,10,15,.9)}.state.err svg{color:var(--red)}
.state.idle{border-color:var(--line);background:var(--chip);color:var(--t)}.state.idle svg{color:var(--m)}
.stat{display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center;gap:4px;padding-top:12px}
.stat .ic{width:38px;height:38px}
.stat .lbl{font-size:18px;font-weight:600}
.stat .v{font-size:36px;font-weight:700;line-height:1.1}.stat .v small{font-size:20px;font-weight:500}
.stat .d{font-size:16px;font-weight:600;color:var(--green)}.stat .d.dn{color:var(--orange)}.stat .d.nil{color:var(--m)}
.bar{height:10px;border-radius:99px;background:rgba(255,255,255,.1);overflow:hidden;width:100%;margin-top:6px}
.bar i{display:block;height:100%;border-radius:99px;transition:width .6s}
.s-heat{background:linear-gradient(90deg,#f59e0b,#fb923c)}.s-fan{background:linear-gradient(90deg,#8b5cf6,#d946ef)}.s-prog{background:linear-gradient(90deg,#22c55e,#4ade80)}
.stat.heat{background:linear-gradient(180deg,rgba(251,146,60,.12),transparent)}.stat.hum{background:linear-gradient(180deg,rgba(34,211,238,.12),transparent)}.stat.fan{background:linear-gradient(180deg,rgba(167,139,250,.16),transparent)}
.chart-h{display:flex;align-items:center;gap:14px;flex-wrap:wrap;margin-bottom:6px}
.chart-h h3{margin:0}
.leg{display:flex;gap:14px;align-items:center;flex-wrap:wrap;margin-left:auto;font-size:13px;color:var(--m)}
.leg span{display:flex;align-items:center;gap:6px}.leg i{width:12px;height:12px;border-radius:50%;display:inline-block}
.live{border:1px solid var(--green);color:var(--green);border-radius:99px;padding:3px 12px;font-weight:600;display:flex;align-items:center;gap:6px}
.live:before{content:"";width:10px;height:10px;border-radius:50%;background:var(--green);box-shadow:0 0 8px var(--green);animation:pl 1.6s infinite}
@keyframes pl{50%{opacity:.35}}
canvas{width:100%;display:block;touch-action:pan-y}
#c1{height:236px}#c2{height:440px}#c3{height:260px}
.ai{display:flex;gap:10px;position:relative;overflow:hidden}
.ai .l{flex:1;min-width:0}
.pill{display:inline-flex;align-items:center;gap:6px;border:1px solid var(--green);color:#cffbe9;background:rgba(5,60,45,.6);padding:5px 13px;border-radius:99px;font-weight:700;cursor:pointer;float:right}
.pill.off{border-color:var(--m);color:var(--m);background:transparent}
.pill svg{width:16px;height:16px}
.chk{list-style:none;margin:10px 0 0;padding:0;display:flex;flex-direction:column;gap:9px}
.chk li{display:flex;align-items:center;gap:10px;font-size:15px}
.chk .ok{width:26px;height:26px;border-radius:50%;background:var(--green);color:#052;display:flex;align-items:center;justify-content:center;flex:none}
.chk .ok.wait{background:transparent;border:2px dashed var(--m);color:var(--m)}
.chk .ok svg{width:16px;height:16px;stroke-width:3}
.chk small{color:var(--m);display:block;font-size:12px}
.chipart{width:96px;flex:none;color:var(--cyan);align-self:center;filter:drop-shadow(0 0 8px rgba(34,211,238,.6))}
.prof{position:relative;overflow:hidden;cursor:pointer}
.prof .box{background:var(--card2);border:1px solid var(--line);border-radius:14px;padding:10px 14px;max-width:62%}
.prof .nm{font-size:24px;font-weight:700}
.prof .tm{display:flex;align-items:center;gap:10px;margin-top:12px}
.prof .tm svg{width:34px;height:34px;color:var(--blue)}
.prof .spool{position:absolute;right:6px;top:6px;width:140px;opacity:.95}
.prof .pr{display:flex;align-items:center;gap:12px;margin-top:12px}
.pct{border:1px solid var(--line);background:var(--chip);border-radius:99px;padding:4px 14px;font-weight:700}
.list{display:flex;flex-direction:column;gap:8px}
.ev{display:flex;gap:10px;align-items:center;border:1px solid var(--line);background:var(--card2);border-radius:12px;padding:8px 10px}
.ev .i{width:30px;height:30px;border-radius:50%;display:flex;align-items:center;justify-content:center;flex:none;color:#fff}
.ev .i svg{width:18px;height:18px}
.ev .i.l0{background:#2b7bff}.ev .i.l1{background:#22c55e}.ev .i.l2{background:#f59e0b}.ev .i.l3{background:#ef4444}
.ev .x{flex:1;min-width:0;font-size:14px;font-weight:600;overflow-wrap:anywhere}.ev .x small{display:block;color:var(--m);font-weight:400;font-size:12px}
.ev time{color:var(--m);font-size:13px}
.empty{color:var(--m);text-align:center;padding:14px;font-size:14px}
.sys .li{display:flex;align-items:center;gap:10px;padding:5px 0;font-size:14px}
.sys .li svg{width:22px;height:22px;color:var(--green)}
.sys .li.bad svg{color:var(--orange)}
.sys .li .d2{width:8px;height:8px;border-radius:50%;background:var(--green);box-shadow:0 0 8px var(--green)}
.sys .li.bad .d2{background:var(--orange);box-shadow:0 0 8px var(--orange)}
.sys .li.dim .d2{background:var(--m);box-shadow:none}.sys .li.dim svg{color:var(--m)}
.actions{display:grid;grid-template-columns:1.4fr 1fr 1fr 1.3fr 1.2fr 1.9fr;gap:14px;margin-top:14px}
.btn{all:unset;box-sizing:border-box;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:12px;padding:14px;border-radius:18px;border:1px solid var(--line);background:var(--card2);font-weight:700;font-size:17px;text-align:center;min-height:66px;line-height:1.15;transition:.15s;box-shadow:var(--glow)}
.btn svg{width:30px;height:30px;flex:none}
.btn:hover{transform:translateY(-1px);filter:brightness(1.12)}
.btn:active{transform:scale(.98)}
.btn[disabled]{opacity:.45;cursor:not-allowed}
.btn.go{background:linear-gradient(180deg,#2a8cff,#1257d6);border-color:#6db0ff;color:#fff;box-shadow:0 0 22px rgba(47,123,255,.6)}
.btn.stop{background:linear-gradient(180deg,#f23b3b,#b50f0f);border-color:#ff8a8a;color:#fff;box-shadow:0 0 22px rgba(239,68,68,.5)}
.btn.sm{font-size:14px;flex-direction:column;gap:2px}.btn.sm svg{color:var(--orange)}
.wa{display:flex;align-items:center;gap:12px;border:1px solid #1f9d55;background:linear-gradient(120deg,rgba(15,80,45,.55),rgba(10,24,60,.6));border-radius:18px;padding:12px 16px;cursor:pointer;box-shadow:0 0 20px rgba(34,197,94,.25)}
.wa svg{width:44px;height:44px;color:#25d366;flex:none}
.wa b{display:block;color:#7df0a8;font-size:14px}
.wa span.c{display:inline-block;margin-top:6px;background:var(--cyan);color:#022;border-radius:99px;padding:4px 14px;font-weight:700;font-size:14px}
.tbl{width:100%;border-collapse:collapse;font-size:14px}.tbl td{padding:9px 6px;border-bottom:1px solid var(--line)}.tbl td:last-child{text-align:right;color:var(--cyan);font-weight:600}
.stp{display:grid;grid-template-columns:24px 1fr 1fr 1.6fr 44px;gap:10px;align-items:end;margin:10px 0}.stp label{display:flex;flex-direction:column;gap:4px;font-size:12px;color:var(--m)}.stp label small{opacity:.8}.stp b{align-self:center;color:var(--cyan)}@media(max-width:760px){.stp{grid-template-columns:20px 1fr 1fr 44px}.stp label:nth-of-type(3){grid-column:2/4}}
.pgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:14px}
.pc{cursor:pointer;position:relative;overflow:hidden}.pc.sel{border-color:#6db0ff;box-shadow:0 0 22px rgba(47,123,255,.55)}
.pc .nm{font-size:22px;font-weight:700}.pc .sp{width:84px;position:absolute;right:8px;top:8px}
.pc ul{margin:10px 0 0;padding:0;list-style:none;color:var(--m);font-size:13px;line-height:1.7}
.kpis{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin:12px 0}
.kpi{background:var(--card2);border:1px solid var(--line);border-radius:14px;padding:12px}.kpi b{display:block;font-size:24px;color:var(--cyan)}.kpi span{color:var(--m);font-size:13px}
p.t{color:var(--m);line-height:1.6;font-size:14px;margin:8px 0}
.fld{display:flex;flex-direction:column;gap:4px;margin:8px 0;font-size:13px;color:var(--m)}
input{background:var(--chip);border:1px solid var(--line);color:var(--t);border-radius:10px;padding:10px;font-size:15px;width:100%}
.ov{position:fixed;inset:0;background:rgba(2,6,20,.7);backdrop-filter:blur(4px);display:none;align-items:center;justify-content:center;z-index:50;padding:16px}
.ov.on{display:flex}
.md{background:var(--bg1);border:1px solid var(--line);border-radius:20px;padding:20px;max-width:420px;width:100%;box-shadow:0 0 40px rgba(47,123,255,.4)}
.md h3{margin:0 0 10px}
.adj{display:flex;align-items:center;justify-content:center;gap:18px;margin:16px 0}
.adj .btn{min-height:56px;width:70px;font-size:26px}
.adj b{font-size:36px;min-width:130px;text-align:center}
.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%);background:#0b2a66;color:#fff;border:1px solid var(--blue);padding:10px 18px;border-radius:99px;z-index:60;font-size:14px;opacity:0;transition:.3s;pointer-events:none;max-width:92vw}
.toast.on{opacity:1}.toast.err{background:#5b0f14;border-color:var(--red)}
@media(max-width:1180px){.row1{grid-template-columns:repeat(4,1fr)}.row1 .gauge{grid-column:1/-1}.main2{grid-template-columns:1fr}.actions{grid-template-columns:repeat(3,1fr)}}
@media(max-width:760px){
 #app{grid-template-columns:1fr}
 .side{position:fixed;top:auto;bottom:0;left:0;right:0;height:auto;flex-direction:row;padding:6px;z-index:40;border-right:0;border-top:1px solid var(--line);overflow-x:auto}
 .logo,.promo{display:none}.nav{flex-direction:row;gap:6px}.nav button{flex-direction:column;gap:2px;font-size:11px;padding:8px 10px;min-width:74px;align-items:center}.nav .dot{display:none}
 main{padding:12px 12px 96px}h1{font-size:22px}
 .row1{grid-template-columns:1fr 1fr}.two{grid-template-columns:1fr}.actions{grid-template-columns:1fr 1fr}.actions .wa{grid-column:1/-1}
 .stat .v{font-size:30px}.prof .box{max-width:70%}
 header .chip{padding:7px 12px;font-size:13px}
}
</style></head><body>
<div id="app">
<aside class="side">
 <div class="logo" id="logo"></div>
 <nav class="nav" id="nav"></nav>
 <div class="promo">Filamento sempre perfeito!<div id="promoSpool" style="margin-top:6px"></div></div>
</aside>
<main>
<header>
 <div class="ttl"><h1>Filament Care C3</h1><div class="sub">Secagem Inteligente de Filamentos</div></div>
 <div class="chip" id="chIp"></div>
 <div class="chip" id="chOn"><span class="led"></span><span id="onTxt">Online</span></div>
 <div class="chip clock" id="chClk"></div>
 <div class="theme"><button id="thL" title="Tema claro"></button><button id="thD" title="Tema escuro"></button></div>
</header>

<section class="page on" id="pg-dash">
 <div class="row1">
  <div class="card gauge"><div class="g"><svg class="arc" viewBox="0 0 230 230" id="gauge"></svg><div class="mid"><div class="ic" id="gIc"></div><div class="big" id="gT">--<small>°C</small></div><div class="alvo" id="gA">Alvo: --</div></div></div><div class="state" id="gS"></div></div>
  <div class="card stat"><div class="ic" style="color:var(--cyan)" id="i1"></div><div class="lbl">Câmara</div><div class="v" id="v1">--</div><div class="d nil" id="d1">&nbsp;</div></div>
  <div class="card stat heat"><div class="ic" style="color:var(--orange)" id="i2"></div><div class="lbl">Aquecedor</div><div class="v" id="v2">--</div><div style="display:flex;align-items:center;gap:8px;width:100%"><div class="bar"><i class="s-heat" id="b2" style="width:0"></i></div><span id="p2" style="font-size:14px;white-space:nowrap">0%</span></div></div>
  <div class="card stat hum"><div class="ic" style="color:var(--cyan)" id="i3"></div><div class="lbl">Umidade</div><div class="v" id="v3">--</div><div class="d nil" id="d3">&nbsp;</div></div>
  <div class="card stat fan"><div class="ic" style="color:#e879f9" id="i4"></div><div class="lbl">Fan</div><div class="v" id="v4">--</div><div class="bar"><i class="s-fan" id="b4" style="width:0"></i></div></div>
 </div>
 <div class="main2">
  <div class="stack">
   <div class="card"><div class="chart-h"><h3 id="hChart"></h3>
     <div class="leg"><span><i style="background:var(--cyan)"></i>Temperatura</span><span><i style="background:var(--orange)"></i>Setpoint</span><span><i style="background:var(--purple)"></i>Umidade</span><span class="live">Ao Vivo</span></div></div>
     <canvas id="c1"></canvas></div>
   <div class="two">
    <div class="card ai"><div class="l"><h3 id="hAi"></h3><span class="pill" id="aiPill"></span>
      <p class="t" id="aiTxt" style="margin:0"></p><ul class="chk" id="aiChk"></ul></div><div class="chipart" id="chipArt"></div></div>
    <div class="card prof" id="profCard"><h3 id="hProf"></h3><div class="box"><div class="nm" id="pNm">--</div><div id="pSub" style="color:var(--m)">--</div></div>
      <div id="spoolBig" class="spool"></div>
      <div class="tm" id="pTm"></div><div class="pr"><div class="bar"><i class="s-prog" id="bP" style="width:0"></i></div><span class="pct" id="pPct">0%</span></div></div>
   </div>
  </div>
  <div class="stack">
   <div class="card" style="flex:1"><div style="display:flex;justify-content:space-between;align-items:center"><h3 id="hNot" style="margin:0"></h3><a href="#" id="allNot" style="color:var(--cyan);font-size:13px;text-decoration:none">Ver todas →</a></div>
    <div class="list" id="evMini" style="margin-top:10px"></div></div>
   <div class="card sys"><h3 id="hSys"></h3><div id="sysList"></div></div>
  </div>
 </div>
 <div class="actions">
  <button class="btn go" id="bGo"></button>
  <button class="btn" id="bPause"></button>
  <button class="btn stop" id="bStop"></button>
  <button class="btn sm" id="bAdj"></button>
  <button class="btn" id="bMore"></button>
  <div class="wa" id="waCard"></div>
 </div>
</section>

<section class="page" id="pg-graf"><div class="card"><div class="chart-h"><h3 id="hGraf"></h3><div class="leg"><span><i style="background:var(--cyan)"></i>Temperatura</span><span><i style="background:var(--orange)"></i>Setpoint</span><span><i style="background:var(--purple)"></i>Umidade</span><span class="live">Ao Vivo</span></div></div><canvas id="c2"></canvas></div></section>
<section class="page" id="pg-perf"><div class="pgrid" id="pGrid"></div><p class="t">Toque num perfil para selecioná-lo, edite abaixo e use <b>Iniciar Secagem</b>. Tudo fica salvo na placa.</p>
 <div style="max-width:320px;margin-bottom:14px"><button class="btn go" id="bGo2" style="width:100%"></button></div><div id="edBox"></div></section>
<section class="page" id="pg-ia"><div class="card" id="iaBox"></div></section>
<section class="page" id="pg-pid">
 <div class="card"><h3 id="hPid"></h3>
  <p class="t">Escolha quem controla o aquecedor. Em <b>PID manual</b> você ajusta os ganhos abaixo e vê o efeito ao vivo. Em <b>IA adaptativa</b> a placa calcula sozinha.</p>
  <div style="display:flex;gap:10px;flex-wrap:wrap"><button class="btn" id="mIA" style="min-height:48px;font-size:15px">IA adaptativa</button><button class="btn" id="mPID" style="min-height:48px;font-size:15px">PID manual</button></div></div>
 <div class="main2" style="margin-top:14px"><div class="stack">
  <div class="card"><h3>Ganhos do PID</h3>
   <div class="kpis" style="grid-template-columns:repeat(auto-fit,minmax(150px,1fr))">
    <div class="fld">Kp (proporcional)<input id="pKp" type="number" step="0.01" min="0" max="5" inputmode="decimal"></div>
    <div class="fld">Ki (integral)<input id="pKi" type="number" step="0.0001" min="0" max="0.05" inputmode="decimal"></div>
    <div class="fld">Kd (derivativo)<input id="pKd" type="number" step="1" min="0" max="2000" inputmode="decimal"></div></div>
   <div style="display:flex;gap:10px;flex-wrap:wrap"><button class="btn go" id="pApply" style="min-height:48px;font-size:15px">Aplicar</button><button class="btn" id="pDef" style="min-height:48px;font-size:15px">Valores padrão</button></div>
   <p class="t"><b>Como ajustar:</b> sobe devagar demais → aumente Kp. Oscila em torno do alvo → reduza Kp (ou aumente um pouco Kd). Fica sempre abaixo do alvo → aumente Ki. Ultrapassa o alvo ao aquecer → reduza Ki. Mude um valor por vez e espere alguns minutos.</p></div>
  <div class="card"><div class="chart-h"><h3 style="margin:0">Resposta ao vivo</h3><div class="leg"><span><i style="background:var(--cyan)"></i>Temperatura</span><span><i style="background:var(--orange)"></i>Setpoint</span></div></div><canvas id="c3"></canvas></div>
 </div><div class="stack">
  <div class="card"><h3>Ao vivo</h3><div class="kpis" style="grid-template-columns:1fr 1fr"><div class="kpi"><b id="lT">--</b><span>temperatura</span></div><div class="kpi"><b id="lS">--</b><span>alvo</span></div><div class="kpi"><b id="lE">--</b><span>erro</span></div><div class="kpi"><b id="lU">--</b><span>saída do aquecedor</span></div></div>
   <table class="tbl"><tr><td>Parcela P</td><td id="lP">--</td></tr><tr><td>Parcela I</td><td id="lI">--</td></tr><tr><td>Parcela D</td><td id="lD">--</td></tr></table>
   <p class="t" id="lMode"></p></div>
  <div class="card"><h3>Calibração automática</h3><p class="t">Informe a temperatura (ex.: 60 °C). A placa aquece sozinha até ela, liga e desliga o aquecedor em torno do alvo, mede a oscilação e calcula Kp, Ki e Kd. Não precisa de perfil, mas a secagem tem que estar parada. Depois você inicia o perfil e ele já usa esses ganhos (modo PID).</p>
   <div class="fld">Temperatura da calibração (30 a 80 °C)<input id="tTemp" type="number" min="30" max="80" value="60"></div>
   <div style="display:flex;gap:10px;flex-wrap:wrap"><button class="btn go" id="tGo" style="min-height:48px;font-size:15px">Iniciar calibração</button><button class="btn stop" id="tStop" style="min-height:48px;font-size:15px">Cancelar</button></div>
   <p class="t" id="tSt"></p></div>
 </div></div></section>
<section class="page" id="pg-diag"><div class="card"><h3 id="hDiag"></h3><table class="tbl" id="diagT"></table></div></section>
<section class="page" id="pg-not"><div class="card"><h3 id="hNot2"></h3><div class="list" id="evAll"></div></div></section>
<section class="page" id="pg-hist"><div class="card"><h3 id="hHist"></h3><div class="list" id="logL"></div></div></section>
<section class="page" id="pg-conf"><div class="card" id="confBox"></div></section>
</main></div>
<div class="ov" id="ov"><div class="md" id="md"></div></div>
<div class="toast" id="toast"></div>

<script>
const $=s=>document.querySelector(s);
const IC={
cube:'<path d="M12 2l9 5v10l-9 5-9-5V7z"/><path d="M3 7l9 5 9-5M12 12v10"/>',
home:'<path d="M3 11l9-8 9 8v10a1 1 0 0 1-1 1h-5v-7H9v7H4a1 1 0 0 1-1-1z"/>',
chart:'<path d="M3 3v18h18"/><path d="M7 15l4-5 3 3 5-7"/>',
layers:'<path d="M12 3l9 5-9 5-9-5z"/><path d="M3 13l9 5 9-5"/>',
brain:'<path d="M9 4a3 3 0 0 0-3 3 3 3 0 0 0-2 5 3 3 0 0 0 2 5 3 3 0 0 0 6 1V4a3 3 0 0 0-3 0z"/><path d="M15 4a3 3 0 0 1 3 3 3 3 0 0 1 2 5 3 3 0 0 1-2 5 3 3 0 0 1-6 1"/>',
pulse:'<path d="M3 12h4l3-8 4 16 3-8h4"/>',
bell:'<path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9"/><path d="M10 21a2 2 0 0 0 4 0"/>',
chat:'<path d="M21 12a8 8 0 0 1-12 7l-5 1 1.5-4.5A8 8 0 1 1 21 12z"/><path d="M9 9c0 3 3 6 6 6l1-2-2-1-1 1c-1-.5-2-1.5-2.5-2.5l1-1-1-2z"/>',
clock:'<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
gear:'<circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1"/>',
wifi:'<path d="M2 9a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0"/><circle cx="12" cy="19.5" r="1" fill="currentColor"/>',
thermo:'<path d="M14 14.8V5a2 2 0 0 0-4 0v9.8a4 4 0 1 0 4 0z"/><path d="M12 9v7"/>',
heat:'<path d="M8 2c-2 2 2 3 0 6M12 2c-2 2 2 3 0 6M16 2c-2 2 2 3 0 6"/><path d="M4 13h16M6 17h12M8 21h8"/>',
drop:'<path d="M12 3s7 7.5 7 12a7 7 0 0 1-14 0c0-4.5 7-12 7-12z"/>',
fan:'<circle cx="12" cy="12" r="2"/><path d="M12 10C12 4 17 3 17 6s-3 4-5 4zM14 12c6 0 7 5 4 5s-4-3-4-5zM12 14c0 6-5 7-5 4s3-4 5-4zM10 12C4 12 3 7 6 7s4 3 4 5z"/>',
play:'<path d="M6 4l14 8-14 8z" fill="currentColor"/>',pause:'<path d="M7 4h4v16H7zM13 4h4v16h-4z" fill="currentColor"/>',stop:'<rect x="5" y="5" width="14" height="14" rx="2" fill="currentColor"/>',
check:'<path d="M5 12l5 5 9-10"/>',info:'<circle cx="12" cy="12" r="9"/><path d="M12 11v6M12 7.5v.1"/>',warn:'<path d="M12 3l10 18H2z"/><path d="M12 10v5M12 18v.1"/>',x:'<path d="M6 6l12 12M18 6L6 18"/>',
shield:'<path d="M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6z"/><path d="M8.5 12l2.5 2.5 4.5-5"/>',
chip:'<rect x="6" y="6" width="12" height="12" rx="2"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/>',
sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.5 1.5M17.5 17.5L19 19M5 19l1.5-1.5M17.5 6.5L19 5"/>',
moon:'<path d="M20 14A8 8 0 1 1 10 4a6.5 6.5 0 0 0 10 10z"/>',
cal:'<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M3 10h18M8 3v4M16 3v4"/>'};
const ic=(n,sw,full)=>`<svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="${sw||1.8}" stroke-linecap="round" stroke-linejoin="round"${full?' style="width:100%;height:100%"':''}>${IC[n]}</svg>`;
const COL={PLA:'#34d399',PETG:'#3b82f6',ASA:'#f59e0b',ABS:'#ef4444',TPU:'#a78bfa',Nylon:'#22d3ee'};
let spN=0;function spool(c,w){const id='sg'+(spN++);return `<svg viewBox="0 0 120 120" width="${w||120}" height="${w||120}"><defs><linearGradient id="${id}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${c}"/><stop offset="1" stop-color="#0a1230"/></linearGradient></defs><ellipse cx="60" cy="62" rx="40" ry="46" fill="#0d1a3d" stroke="#6ea0ff" stroke-opacity=".5"/><ellipse cx="54" cy="60" rx="34" ry="42" fill="url(#${id})"/><ellipse cx="54" cy="60" rx="30" ry="38" fill="none" stroke="#fff" stroke-opacity=".18"/><ellipse cx="54" cy="60" rx="22" ry="28" fill="none" stroke="#fff" stroke-opacity=".18"/><ellipse cx="54" cy="60" rx="14" ry="18" fill="#08122e" stroke="#6ea0ff" stroke-opacity=".6"/><ellipse cx="54" cy="60" rx="5" ry="7" fill="#020617"/></svg>`}
const NAV=[['dash','home','Dashboard'],['graf','chart','Gráficos'],['perf','layers','Perfis'],['ia','brain','Inteligência'],['pid','gear','Calibração PID'],['diag','pulse','Diagnóstico'],['not','bell','Notificações'],['wa','chat','Avisos'],['hist','clock','Histórico'],['conf','gear','Configurações']];
const pTot=p=>(p.s.reduce((a,e)=>a+e[1],0)+p.c)*60;
const pTemps=p=>p.s.map(e=>e[0]).join(' → ')+'°C';
const pMaxT=p=>Math.max(...p.s.map(e=>e[0]));
let S=null,H=null,PR=[],sel=2,page='dash',LOG=[],lastOk=0,hov=-1,hovCv=null,upAtRx=0,rxAt=0;

const redraw=()=>['#c1','#c2','#c3'].forEach(q=>draw($(q)));
function init(){
 $('#logo').innerHTML='<div style="width:62px;height:62px">'+ic('cube',1.4,1)+'</div>';
 $('#nav').innerHTML=NAV.map(n=>`<button data-p="${n[0]}" class="${n[0]=='dash'?'on':''}">${ic(n[1])}<span>${n[2]}</span>${n[0]=='wa'?'<i class="dot" id="waDot" style="display:none"></i>':''}${n[0]=='not'?'<i class="badge" id="nBadge"></i>':''}</button>`).join('');
 document.querySelectorAll('#nav button').forEach(b=>b.onclick=()=>go(b.dataset.p));
 $('#promoSpool').innerHTML=spool('#2f7bff',90);
 $('#chIp').innerHTML=ic('wifi')+'<span id="ipTxt">--</span>';
 $('#chClk').innerHTML=ic('cal')+'<div><span id="clD"></span><br><span id="clT"></span></div>';
 $('#thL').innerHTML=ic('sun');$('#thD').innerHTML=ic('moon');
 $('#thL').onclick=()=>theme('light');$('#thD').onclick=()=>theme('dark');
 let th='dark';try{th=localStorage.getItem('fcTheme')||'dark'}catch(e){}
 theme(th);
 $('#gIc').innerHTML=ic('heat',1.6,1);$('#i1').innerHTML=ic('thermo',1.8,1);$('#i2').innerHTML=ic('heat',1.8,1);$('#i3').innerHTML=ic('drop',1.8,1);$('#i4').innerHTML=ic('fan',1.8,1);
 $('#hChart').innerHTML=ic('chart')+'Curva Térmica em Tempo Real';$('#hAi').innerHTML=ic('brain')+'Inteligência Adaptativa';
 $('#hProf').innerHTML=ic('layers')+'Perfil Atual';$('#hNot').innerHTML=ic('bell')+'Notificações';$('#hSys').innerHTML=ic('shield')+'Status do Sistema';
 $('#hGraf').innerHTML=ic('chart')+'Curva Térmica';$('#hDiag').innerHTML=ic('pulse')+'Diagnóstico';$('#hNot2').innerHTML=ic('bell')+'Notificações';$('#hHist').innerHTML=ic('clock')+'Últimas secagens';
 $('#chipArt').innerHTML=`<svg viewBox="0 0 100 100" fill="none" stroke="currentColor" stroke-width="2"><rect x="28" y="28" width="44" height="44" rx="8"/><path d="M38 12v16M50 12v16M62 12v16M38 72v16M50 72v16M62 72v16M12 38h16M12 50h16M12 62h16M72 38h16M72 50h16M72 62h16"/><text x="50" y="58" text-anchor="middle" font-size="22" font-weight="700" fill="currentColor" stroke="none" font-family="system-ui">IA</text></svg>`;
 $('#bGo').innerHTML=ic('play')+'<span>Iniciar<br>Secagem</span>';$('#bGo2').innerHTML=ic('play')+'<span>Iniciar Secagem</span>';
 $('#bPause').innerHTML=ic('pause')+'<span id="pauseT">Pausar</span>';$('#bStop').innerHTML=ic('stop')+'<span>Parar</span>';
 $('#bAdj').innerHTML=ic('heat')+'<span>Ajustes<br>de Temperatura</span>';$('#bMore').innerHTML=ic('gear')+'<span>Mais Opções</span>';
 $('#bGo').onclick=$('#bGo2').onclick=startSel;$('#bPause').onclick=()=>cmd(S&&S.pz?'resume':'pause');
 $('#bStop').onclick=()=>{if(confirm('Parar a secagem? O aquecedor desliga e a ventoinha resfria a câmara.'))cmd('stop')};
 $('#bAdj').onclick=adjModal;$('#bMore').onclick=moreModal;$('#aiPill').onclick=()=>cmd('ai','v='+(S&&S.ai.on?0:1));
 $('#profCard').onclick=()=>go('perf');$('#allNot').onclick=e=>{e.preventDefault();go('not')};
 $('#waCard').onclick=()=>go('conf');
 $('#ov').onclick=e=>{if(e.target.id=='ov')closeM()};
 [ $('#c1'),$('#c2'),$('#c3') ].forEach(cv=>{cv.addEventListener('pointermove',e=>{hovCv=cv;const r=cv.getBoundingClientRect();hov=e.clientX-r.left;draw(cv)});cv.addEventListener('pointerleave',()=>{hov=-1;draw(cv)})});
 addEventListener('resize',()=>{redraw()});
 setInterval(clock,1000);clock();
 fetch('/profiles').then(r=>r.json()).then(p=>{PR=p;if(S&&S.pid>0)sel=S.pid;buildPerf()}).catch(()=>{});
 pidInit();poll();setInterval(poll,2000);loadHist();setInterval(loadHist,20000);
}

function pidFill(){if(!S)return;$('#pKp').value=S.pid.kp;$('#pKi').value=S.pid.ki;$('#pKd').value=S.pid.kd}
function pidLive(){const s=S,q=s.pid,ai=s.ai.on;
 $('#hPid').innerHTML=ic('gear')+'Calibração do PID';
 $('#mIA').className='btn'+(ai?' go':'');$('#mPID').className='btn'+(ai?'':' go');
 $('#lT').textContent=f1(s.t1)+'°C';$('#lS').textContent=s.sp>0?f1(s.sp)+'°C':'--';$('#lE').textContent=s.sp>0?(s.sp-s.t1).toFixed(2)+'°C':'--';$('#lU').textContent=Math.round(s.u)+'%';
 const on=!ai&&s.sp>0&&!q.at&&s.ph>0;$('#lP').textContent=on?q.p+'%':'--';$('#lI').textContent=on?q.i+'%':'--';$('#lD').textContent=on?q.d+'%':'--';
 $('#lMode').textContent=q.at?'Calibração em andamento: o aquecedor liga e desliga em torno de '+q.att+'°C.':(ai?'IA adaptativa controlando: as parcelas P/I/D só aparecem em modo PID manual.':(s.sp>0?'PID manual controlando.':'Sem secagem em andamento.'));
 $('#tSt').textContent=q.at?(q.atp?'Medindo a oscilação: '+q.atc+' de '+q.atn+' ciclos. Isso leva de 20 min a 2 h.':'Aquecendo até '+q.att+'°C…'):(q.atf?'A última calibração falhou. Tente de novo.':'Pronto para calibrar.');
 $('#tGo').disabled=!!q.at;$('#tStop').disabled=!q.at}
function pidInit(){$('#mIA').onclick=()=>cmd('ai','v=1');$('#mPID').onclick=()=>cmd('ai','v=0');
 $('#pApply').onclick=async()=>{const a=$('#pKp').value,b=$('#pKi').value,c=$('#pKd').value;if(await cmd('pid','kp='+a+'&ki='+b+'&kd='+c))pidFill()};
 $('#pDef').onclick=async()=>{if(await cmd('pidreset'))setTimeout(pidFill,700)};
 $('#tGo').onclick=()=>cmd('tune','t='+(+$('#tTemp').value||0));$('#tStop').onclick=()=>cmd('tuneoff')}
function theme(t){document.documentElement.dataset.theme=t;$('#thL').classList.toggle('on',t=='light');$('#thD').classList.toggle('on',t=='dark');try{localStorage.setItem('fcTheme',t)}catch(e){};redraw()}
function clock(){const d=new Date();$('#clD').textContent=d.toLocaleDateString('pt-BR');$('#clT').textContent=d.toLocaleTimeString('pt-BR');
 if(Date.now()-lastOk>7000){$('#chOn').classList.add('off');$('#onTxt').textContent='Offline'}}
function go(p){page=p;if(p=='wa'){page='conf'}
 document.querySelectorAll('.page').forEach(s=>s.classList.toggle('on',s.id=='pg-'+page));
 document.querySelectorAll('#nav button').forEach(b=>b.classList.toggle('on',b.dataset.p==p));
 if(page=='pid')pidFill();if(page=='conf')buildConf();if(page=='ia')buildIA();if(page=='diag')buildDiag();if(page=='hist')loadLog();if(page=='perf')buildPerf();
 requestAnimationFrame(()=>{redraw()});scrollTo(0,0)}
function toast(m,err){const t=$('#toast');t.textContent=m;t.className='toast on'+(err?' err':'');clearTimeout(toast.h);toast.h=setTimeout(()=>t.className='toast',2800)}
function modal(h){$('#md').innerHTML=h;$('#ov').classList.add('on')}function closeM(){$('#ov').classList.remove('on')}
async function cmd(a,q){try{const r=await fetch('/cmd?a='+a+(q?'&'+q:''),{headers:{'X-FC':'1'}});const j=await r.json();if(!r.ok||j.err){toast(j.err||'Erro',1);return false}toast('Ok');poll();setTimeout(loadHist,600);return true}catch(e){toast('Sem resposta da placa',1);return false}}
function startSel(){if(!PR.length)return;const p=PR.find(x=>x.id==sel)||PR[0];if(S&&S.ph>0&&S.ph<4&&!confirm('Já existe uma secagem em andamento. Reiniciar com '+p.n+'?'))return;cmd('start','p='+p.id)}
const fd=s=>{if(s==null||s<0)return '--';s=Math.round(s/60);const h=Math.floor(s/60),m=s%60;return h?h+'h '+String(m).padStart(2,'0')+'min':m+' min'};
const f1=v=>v==null?'--':v.toFixed(1);
async function poll(){try{const r=await fetch('/status',{cache:'no-store'});S=await r.json();lastOk=Date.now();rxAt=Date.now();render()}catch(e){}}
function stateOf(){const s=S;if(s.fl)return['Falha no sensor','err','warn'];
 if(s.ph==0)return['Parado','idle','info'];if(s.pz)return['Pausado','warn','pause'];
 if(s.ph==1)return['Aquecendo','warn','heat'];if(s.ph==2)return Math.abs(s.t1-s.sp)<=1.5?['Estável','','check']:['Ajustando','warn','heat'];
 if(s.ph==3)return['Resfriando','warn','fan'];return['Concluído','','check']}
function gauge(f,tf){const L=2*Math.PI*92,a=L*.75;const el=$('#gauge');
 const ang=(135+270*tf)*Math.PI/180,tx=115+92*Math.cos(ang),ty=115+92*Math.sin(ang);
 el.innerHTML=`<defs><linearGradient id="gg" x1="0" y1="1" x2="1" y2="0"><stop offset="0" stop-color="#34d399"/><stop offset="1" stop-color="#22d3ee"/></linearGradient></defs>
 <circle cx="115" cy="115" r="92" fill="none" stroke="rgba(120,160,255,.18)" stroke-width="14" stroke-linecap="round" stroke-dasharray="${a} ${L}" transform="rotate(135 115 115)"/>
 <circle cx="115" cy="115" r="92" fill="none" stroke="url(#gg)" stroke-width="14" stroke-linecap="round" stroke-dasharray="${Math.max(.1,a*f)} ${L}" transform="rotate(135 115 115)" style="filter:drop-shadow(0 0 8px rgba(52,211,153,.8));transition:stroke-dasharray .8s"/>
 ${tf>0?`<circle cx="${tx}" cy="${ty}" r="6" fill="#fb923c" stroke="#fff" stroke-width="2"/>`:''}`}
function render(){const s=S;
 $('#chOn').classList.remove('off');$('#onTxt').textContent='Online';$('#ipTxt').textContent=s.ip||location.hostname;
 $('#gT').innerHTML=f1(s.t1)+'<small>°C</small>';
 $('#gA').textContent=s.ph==1||s.ph==2?'Alvo: '+Math.round(s.tgt)+'°C':(s.ph==0?'Aguardando início':'Alvo: --');
 gauge(Math.min(1,Math.max(0,s.t1/100)),s.ph==1||s.ph==2?s.tgt/100:0);
 const st=stateOf();$('#gS').className='state '+st[1];$('#gS').innerHTML=ic(st[2])+st[0];
 $('#v1').innerHTML=f1(s.t1)+'<small>°C</small>';
 const d1=$('#d1');if(s.dt==null||Math.abs(s.dt)<0.05){d1.className='d nil';d1.textContent='estável'}else{d1.className='d'+(s.dt<0?' dn':'');d1.textContent=(s.dt>0?'▲ +':'▼ ')+s.dt.toFixed(1)+'°C/min'}
 $('#v2').innerHTML=f1(s.t2)+'<small>°C</small>';$('#b2').style.width=s.u+'%';$('#p2').textContent=Math.round(s.u)+'%';
 const hv=$('#v3'),d3=$('#d3');
 if(s.hum==null){hv.innerHTML='--<small>%</small>';d3.className='d nil';d3.textContent='sem sensor'}
 else{hv.innerHTML=Math.round(s.hum)+'<small>%</small>';if(s.dh==null){d3.className='d nil';d3.textContent=s.dew!=null?'orvalho '+s.dew.toFixed(0)+'°C':''}else{d3.className='d'+(s.dh>0?' dn':'');d3.textContent=(s.dh>0?'▲ +':(s.dh<0?'▼ ':'')) +s.dh.toFixed(0)+'% /10min'}}
 $('#v4').innerHTML=Math.round(s.fan)+'<small>%</small>';$('#b4').style.width=s.fan+'%';
 const pl=PR.find(x=>x.id==(s.pid||sel));
 $('#pNm').textContent=s.pid>0?s.nome:(pl?pl.n:'--');
 const p2=s.pid>0?PR.find(x=>x.id==s.pid):pl;
 $('#pSub').textContent=p2?(s.pid>0&&s.sn>1?'Etapa '+s.st+'/'+s.sn+' · '+Math.round(s.tgt)+'°C'+(s.hl?' · até '+s.hl+'% UR':''):pTemps(p2)+' · '+fd(pTot(p2))):'--';
 const colr=COL[(p2&&p2.n)||'PETG']||'#3b82f6';$('#spoolBig').innerHTML=spool(colr,140);
 const run=s.ph>0;
 $('#pTm').innerHTML=ic('clock')+`<div><div style="font-weight:700">${run?'Tempo Decorrido':'Tempo previsto'}</div><div style="font-size:19px">${run?fd(s.el)+' / '+fd(s.tot):fd(p2?pTot(p2):0)}${run&&s.eta>=0&&s.ph<4?` <small style="color:var(--m)">· restam ${fd(s.eta)}</small>`:''}</div></div>`;
 $('#bP').style.width=s.prog+'%';$('#pPct').textContent=Math.round(s.prog)+'%';
 const ai=s.ai,pill=$('#aiPill');pill.className='pill'+(ai.on?'':' off');pill.innerHTML=(ai.on?ic('check',3)+'Ativa':'Desligada');
 $('#aiTxt').textContent=ai.on?(ai.conf<60?'Aprendendo a resposta térmica da sua secadora…':'Analisando a resposta térmica e ajustando o processo…'):'Modo clássico: controle proporcional simples.';
 const li=(ok,t,sm)=>`<li><span class="ok${ok?'':' wait'}">${ok?ic('check',3):'…'}</span><div>${t}${sm?`<small>${sm}</small>`:''}</div></li>`;
 $('#aiChk').innerHTML=li(ai.conf>=60,'Modelo térmico','aprendido '+ai.conf+'%')+li(s.amb!=null,'Ambiente analisado',s.hum!=null?'ref. '+s.amb.toFixed(0)+'°C · umidade ativa':'ref. '+(s.amb!=null?s.amb.toFixed(0)+'°C · ':'')+'umidade: aguardando sensor')+li(ai.conf>=60&&ai.on,'Curva adaptada',ai.conf>=15?'τ '+fd(ai.tau)+' · ganho '+ai.k.toFixed(0)+'°C':'');
 const ev=s.ev||[];const evh=n=>ev.length?ev.slice(0,n).map(e=>{const d=new Date(Date.now()-e[0]*1000);const hh=d.toLocaleTimeString('pt-BR',{hour:'2-digit',minute:'2-digit'});const ico=['info','check','warn','x'][e[1]];return `<div class="ev"><div class="i l${e[1]}">${ic(ico)}</div><div class="x">${e[2]}</div><time>${hh}</time></div>`}).join(''):'<div class="empty">Nenhum evento ainda.</div>';
 $('#evMini').innerHTML=evh(4);$('#evAll').innerHTML=evh(20);
 const bad=ev.filter(e=>e[1]>=2&&e[0]<3600).length;const nb=$('#nBadge');nb.style.display=bad?'flex':'none';nb.textContent=bad;
 const row=(ok,t,dim)=>`<div class="li ${ok?'':'bad'} ${dim?'dim':''}">${ic(ok?'check':'warn')}<span>${t}</span><i class="d2"></i></div>`;
 const tOk=!s.fl&&s.t1<92&&s.t2<105;
 $('#sysList').innerHTML=row(tOk,'Temperaturas '+(tOk?'OK':'FORA DO LIMITE'))+row(s.s1&&s.s2,'Sensores '+(s.s1&&s.s2?'OK':'COM FALHA'))+row(true,s.hum!=null?'Umidade ('+(s.hsrc==1?'BME280':'AHT20')+') OK':'Umidade: sem módulo',s.hum==null)+row(s.rssi>-80,'Wi-Fi '+s.rssi+' dBm')+row(!s.stall&&!s.cut,s.stall?'Não atinge a temperatura':(s.cut?'Corte de segurança':'Sistema Estável'));
 $('#pauseT').textContent=s.pz?'Retomar':'Pausar';$('#bPause').disabled=!(s.ph>0&&s.ph<4);$('#bStop').disabled=!(s.ph>0);
 const w=$('#waCard');w.innerHTML=ic('chat',1.6)+`<div><b>${s.wa?'Avisos no celular ativos':'Receba avisos no seu celular!'}</b><span class="c">${s.wa?'Gerenciar':'Configurar'} →</span></div>`;
 $('#waDot').style.display=s.wa?'block':'none';
 if(page=='ia')buildIA();if(page=='diag')buildDiag();
 pidLive();if(page=='dash'||page=='graf'||page=='pid'){redraw()}}
let ED=null;
function buildPerf(){const g=$('#pGrid');if(!PR.length)return;
 g.innerHTML=PR.map(p=>`<div class="card pc ${p.id==sel?'sel':''}" data-i="${p.id}"><div class="sp">${spool(COL[p.n]||'#3b82f6',84)}</div><div class="nm">${p.n}</div><ul><li><b>${pTemps(p)}</b></li><li>${p.s.length} etapa${p.s.length>1?'s':''} · ${fd(pTot(p))}</li><li>Resfriar: ${p.c} min</li></ul></div>`).join('')+`<div class="card pc" id="pNew" style="display:flex;align-items:center;justify-content:center;min-height:120px;font-weight:700;color:var(--cyan)">+ Novo perfil</div>`;
 g.querySelectorAll('.pc[data-i]').forEach(c=>c.onclick=()=>{sel=+c.dataset.i;const p=PR.find(x=>x.id==sel);ED=JSON.parse(JSON.stringify(p));buildPerf();buildEd();if(S)render()});
 $('#pNew').onclick=()=>{ED={id:0,n:'Meu perfil',c:15,s:[[40,60,0],[60,180,0]]};buildPerf();buildEd()};
 if(!ED){const p=PR.find(x=>x.id==sel)||PR[0];if(p){ED=JSON.parse(JSON.stringify(p))}}buildEd()}
function buildEd(){const box=$('#edBox');if(!ED){box.innerHTML='';return}
 const rows=ED.s.map((e,i)=>`<div class="stp"><b>${i+1}</b><label>Temperatura (°C)<input type="number" min="20" max="85" value="${e[0]}" data-i="${i}" data-k="0"></label><label>Tempo (min)<input type="number" min="1" max="1440" value="${e[1]}" data-i="${i}" data-k="1"></label><label>Passar à próxima quando UR ≤ (%) <small>0 = só pelo tempo</small><input type="number" min="0" max="95" value="${e[2]}" data-i="${i}" data-k="2"></label><button class="btn" style="min-height:40px;width:44px;font-size:18px" data-del="${i}" ${ED.s.length<2?'disabled':''}>×</button></div>`).join('');
 box.innerHTML=`<div class="card"><h3>${ic('layers')}${ED.id?'Editar perfil':'Novo perfil'}</h3>
  <div class="fld">Nome (até 13 caracteres, sem acento)<input id="edN" maxlength="13" value="${ED.n}"></div>
  <p class="t">Cada etapa sobe (ou desce) até a temperatura, e <b>o tempo só conta depois de chegar nela</b>. Se você definir uma umidade, a etapa termina antes quando a umidade ficar nesse valor ou menos (precisa do sensor de umidade; o tempo vira o limite máximo).</p>
  ${rows}
  <div style="display:flex;gap:10px;flex-wrap:wrap;margin:8px 0"><button class="btn" id="edAdd" style="min-height:44px;font-size:14px" ${ED.s.length>=6?'disabled':''}>+ Etapa</button><div class="fld" style="flex-direction:row;align-items:center;gap:8px;margin:0">Resfriamento final (min)<input id="edC" type="number" min="0" max="120" value="${ED.c}" style="width:90px"></div></div>
  <p class="t">Resumo: ${pTemps(ED)} · ${fd(pTot(ED))} no máximo (sem contar o tempo de subir a temperatura).</p>
  <div style="display:flex;gap:10px;flex-wrap:wrap"><button class="btn go" id="edSave" style="min-height:48px;font-size:15px">Salvar perfil</button>${ED.id?'<button class="btn stop" id="edDel" style="min-height:48px;font-size:15px">Apagar</button>':''}<button class="btn" id="edRst" style="min-height:48px;font-size:15px">Restaurar padrões</button></div></div>`;
 box.querySelectorAll('input[data-k]').forEach(i=>i.oninput=()=>{ED.s[+i.dataset.i][+i.dataset.k]=Math.round(+i.value||0)});
 box.querySelectorAll('[data-del]').forEach(b=>b.onclick=()=>{ED.s.splice(+b.dataset.del,1);buildEd()});
 $('#edAdd').onclick=()=>{const l=ED.s[ED.s.length-1];ED.s.push([l[0],60,0]);buildEd()};
 $('#edN').oninput=e=>ED.n=e.target.value;$('#edC').oninput=e=>ED.c=Math.round(+e.target.value||0);
 $('#edSave').onclick=async()=>{const q='id='+ED.id+'&name='+encodeURIComponent(ED.n)+'&cool='+ED.c+'&s='+encodeURIComponent(ED.s.map(e=>e.join(',')).join(';'));
  if(await cmd('prof',q)){await reloadProf(ED.id?ED.id:-1)}};
 if($('#edDel'))$('#edDel').onclick=async()=>{if(confirm('Apagar o perfil '+ED.n+'?')&&await cmd('profdel','id='+ED.id)){ED=null;sel=1;await reloadProf(1)}};
 $('#edRst').onclick=async()=>{if(confirm('Voltar aos 6 perfis padrão? Seus perfis personalizados serão apagados.')&&await cmd('profreset')){ED=null;sel=1;await reloadProf(1)}}}
async function reloadProf(want){try{const r=await fetch('/profiles');PR=await r.json();if(want==-1)want=PR[PR.length-1].id;sel=want;const p=PR.find(x=>x.id==sel)||PR[0];sel=p.id;ED=JSON.parse(JSON.stringify(p));buildPerf();render()}catch(e){}}
function buildIA(){if(!S)return;const a=S.ai;
 $('#iaBox').innerHTML=`<h3>${ic('brain')}Inteligência Adaptativa</h3>
 <p class="t">Não é um chatbot: é um <b>controle adaptativo</b> que roda dentro da própria placa. Ele aprende a física da <i>sua</i> secadora (quanto ela perde calor, quanto o aquecedor entrega) e usa isso para chegar na temperatura sem ultrapassar, segurar o alvo com o mínimo de oscilação e estimar o tempo restante.</p>
 <div class="kpis"><div class="kpi"><b>${a.conf}%</b><span>confiança do modelo</span></div><div class="kpi"><b>${fd(a.tau)}</b><span>constante de tempo (perda de calor)</span></div><div class="kpi"><b>${a.k.toFixed(0)}°C</b><span>elevação máx. sobre o ambiente</span></div><div class="kpi"><b>${a.cyc}</b><span>secagens aprendidas</span></div></div>
 <p class="t"><b>O que ela faz hoje</b></p><ul class="t" style="line-height:1.8"><li>Controle por modelo (alimentação direta + integral): curva de subida suave, sem overshoot.</li><li>O tempo do patamar só começa quando a câmara chega na temperatura (o tempo de aquecimento não “come” a secagem).</li><li>Detecta aquecedor sem efeito, tampa aberta e alvo inalcançável e avisa nas notificações.</li><li>Guarda o aprendizado na memória da placa: cada secagem começa melhor que a anterior.</li></ul>
 <p class="t"><b>Com o sensor de umidade (${S.hum!=null?'<span style="color:var(--green)">detectado</span>':'<span style="color:var(--orange)">aguardando módulo</span>'})</b></p><ul class="t" style="line-height:1.8"><li>Calcula umidade absoluta e ponto de orvalho a partir de temperatura + umidade relativa.</li><li>Encerra o patamar antes quando a umidade absoluta para de cair por 15 min (filamento seco).</li><li>Estende o patamar em até +1 h se ainda estiver úmido ao fim do tempo do perfil.</li></ul>
 <div style="margin-top:12px;display:flex;gap:10px;flex-wrap:wrap"><button class="btn" style="min-height:48px;font-size:15px" onclick="cmd('ai','v=${a.on?0:1}')">${a.on?'Desligar IA (modo clássico)':'Ligar IA'}</button><button class="btn" style="min-height:48px;font-size:15px" onclick="if(confirm('Apagar o que a placa aprendeu?'))cmd('resetai')">Zerar aprendizado</button></div>`}
function buildDiag(){if(!S)return;const s=S,r=(a,b)=>`<tr><td>${a}</td><td>${b}</td></tr>`;
 $('#diagT').innerHTML=r('DS18B20 câmara',s.s1?'OK '+f1(s.t1)+'°C':'sem leitura')+r('DS18B20 aquecedor',s.s2?'OK '+f1(s.t2)+'°C':'sem leitura')+r('Sensor de umidade',s.hum!=null?(s.hsrc==1?'BME280':'AHT20')+' · '+f1(s.hum)+'%':'não detectado')+r('Ponto de orvalho',s.dew!=null?s.dew.toFixed(1)+'°C':'--')+r('Umidade absoluta',s.ah!=null?s.ah.toFixed(1)+' g/m³':'--')+r('Saída do aquecedor',Math.round(s.u)+'%')+r('Ventoinha',Math.round(s.fan)+'%')+r('Corte de segurança',s.cut?'ATIVO':'normal')+r('Wi-Fi',s.rssi+' dBm')+r('IP',s.ip)+r('Ligada há',fd(s.up))+r('Memória livre',Math.round(s.heap/1024)+' kB')+r('Último reinício',s.rst)}
async function loadLog(){try{const r=await fetch('/log');LOG=await r.json();const R=['tempo','umidade estável','parada manual'];
 $('#logL').innerHTML=LOG.length?LOG.map(l=>{const p=PR.find(x=>x.id==l[0]);return `<div class="ev"><div class="i l${l[1]==2?2:1}">${ic(l[1]==2?'stop':'check')}</div><div class="x">${p?p.n:'Perfil '+l[0]}<small>${fd(l[2]*60)} · máx ${(l[3]/10).toFixed(1)}°C · fim por ${R[l[1]]||'?'}</small></div></div>`}).join(''):'<div class="empty">Nenhuma secagem concluída ainda.</div>'}catch(e){}}
function adjModal(){if(!S||S.ph==0||S.ph>3){toast('Inicie uma secagem para ajustar',1);return}
 let off=S.off||0;const base=S.tgt-(S.off||0);
 modal(`<h3>Ajustes de Temperatura</h3><p class="t">Ajuste fino de todas as etapas desta secagem (−10 a +10 °C).</p><div class="adj"><button class="btn" id="aM">−</button><b id="aV"></b><button class="btn" id="aP">+</button></div><div style="display:flex;gap:10px"><button class="btn" style="flex:1;min-height:50px" onclick="closeM()">Cancelar</button><button class="btn go" style="flex:1;min-height:50px" id="aOk">Aplicar</button></div>`);
 const upd=()=>$('#aV').textContent=(off>0?'+':'')+off+'°C';upd();
 $('#aM').onclick=()=>{off=Math.max(-10,off-1);upd()};$('#aP').onclick=()=>{off=Math.min(10,off+1);upd()};
 $('#aOk').onclick=async()=>{if(await cmd('adj','v='+off))closeM()}}
function moreModal(){modal(`<h3>Mais Opções</h3><p class="t">Wi-Fi é configurado pela porta USB no site de instalação.</p><div class="list"><button class="btn" style="min-height:50px;font-size:15px" onclick="closeM();go('ia')">Inteligência e aprendizado</button><button class="btn" style="min-height:50px;font-size:15px" onclick="closeM();go('diag')">Diagnóstico</button><button class="btn" style="min-height:50px;font-size:15px" onclick="closeM();go('conf')">Configurações / WhatsApp</button><button class="btn" style="min-height:50px;font-size:15px" onclick="if(confirm('Reiniciar a placa?')){cmd('reboot');closeM()}">Reiniciar placa</button><button class="btn" style="min-height:50px;font-size:15px" onclick="closeM()">Fechar</button></div>`)}
function buildConf(){if(!S)return;const s=S;
 const INF={1:['WhatsApp (CallMeBot)','Telefone com DDI (ex.: +5571999999999)','Chave (apikey)','Serviço gratuito e às vezes lento. Ative seu número em callmebot.com/blog/free-api-whatsapp-messages e receba a chave no WhatsApp.'],
 2:['Telegram (recomendado)','Chat ID (número)','Token do bot','Instantâneo e confiável. No Telegram: fale com @BotFather, envie /newbot e copie o token. Depois mande uma mensagem qualquer ao seu bot e abra api.telegram.org/bot SEU_TOKEN /getUpdates (sem espaços) para ver o "chat":{"id":NÚMERO}.'],
 3:['ntfy (mais simples)','Nome do tópico (invente um bem difícil)','',"Sem conta e sem chave. Instale o app ntfy (Android/iPhone), toque em + e assine o mesmo tópico que escrever aqui. Quem souber o nome do tópico lê os avisos, então use algo aleatório, ex.: secadora-k8f3q9x2."]};
 let md=s.wm||3;
 const draw=()=>{const f=INF[md];
  $('#confBox').innerHTML=`<h3>${ic('bell')}Avisos no celular</h3><p class="t">A placa envia aviso de secagem concluída, falha de sensor, corte de segurança e aquecedor sem efeito. Precisa de internet na placa.</p>
  <div class="fld">Serviço<div style="display:flex;gap:8px;flex-wrap:wrap">${[3,2,1].map(k=>`<button class="btn ${md==k?'go':''}" style="min-height:44px;font-size:14px;padding:8px 14px" data-m="${k}">${INF[k][0]}</button>`).join('')}</div></div>
  <p class="t">${f[3]}</p>
  <div class="fld">${f[1]}<input id="waP" autocomplete="off"></div>${md!=3?`<div class="fld">${f[2]}<input id="waK" autocomplete="off"></div>`:''}
  <div style="display:flex;gap:10px;flex-wrap:wrap;margin-top:10px"><button class="btn go" style="min-height:48px;font-size:15px" id="waS">Salvar</button><button class="btn" style="min-height:48px;font-size:15px" id="waT">Enviar teste</button>${s.wa?'<button class="btn stop" style="min-height:48px;font-size:15px" id="waD">Remover</button>':''}</div>
  <p class="t">${s.wa?'Ativo ('+INF[s.wm||1][0]+') · final '+s.wat+'.':'Ainda não configurado.'}</p>
  <h3 style="margin-top:22px">${ic('gear')}Geral</h3><p class="t">IP da placa: <b>${s.ip}</b> · Wi-Fi: ${s.rssi} dBm. Para trocar de rede Wi-Fi, use o site de instalação pela USB.</p>`;
  document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>{md=+b.dataset.m;draw()});
  $('#waS').onclick=()=>{const p=$('#waP').value.trim(),k=md==3?'':$('#waK').value.trim();if(!p||(md!=3&&!k)){toast('Preencha os campos',1);return}cmd('wa','mode='+md+'&phone='+encodeURIComponent(p)+'&key='+encodeURIComponent(k)).then(()=>setTimeout(()=>{poll().then(draw)},900))};
  $('#waT').onclick=()=>cmd('watest');if($('#waD'))$('#waD').onclick=()=>cmd('wadel').then(()=>setTimeout(()=>{poll().then(draw)},900))};
 draw()}
async function loadHist(){try{const r=await fetch('/history',{cache:'no-store'});H=await r.json();redraw()}catch(e){}}
function draw(cv){if(!cv||!cv.offsetParent)return;const dpr=devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;if(!w||!h)return;
 if(cv.width!=Math.round(w*dpr)||cv.height!=Math.round(h*dpr)){cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr)}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,w,h);
 const cs=getComputedStyle(document.documentElement),C=n=>cs.getPropertyValue(n).trim();
 const L=44,R=H&&H.hasH?34:10,T=14,B=26,pw=w-L-R,ph=h-T-B;
 const n=H?H.n:0,step=H?H.step:30;let maxT=60;
 if(H){for(let i=0;i<n;i++){maxT=Math.max(maxT,H.t[i]/10,H.s[i]/10)}}
 const ymax=Math.ceil((maxT+5)/25)*25;
 let span=n*step;if(S&&S.tot>0)span=Math.max(span,S.tot);span=Math.max(span,3600);
 const X=s=>L+pw*s/span,Y=v=>T+ph*(1-v/ymax);
 g.font='12px system-ui';g.textBaseline='middle';
 g.strokeStyle='rgba(120,160,255,.16)';g.fillStyle=C('--m');g.lineWidth=1;
 for(let v=0;v<=ymax;v+=25){g.beginPath();g.moveTo(L,Y(v));g.lineTo(L+pw,Y(v));g.stroke();g.textAlign='right';g.fillText(v+'°C',L-6,Y(v))}
 if(H&&H.hasH){g.fillStyle=C('--purple');g.textAlign='left';for(let v=0;v<=100;v+=50)g.fillText(v+'%',L+pw+4,T+ph*(1-v/100))}
 g.fillStyle=C('--m');g.textAlign='center';const hs=span/3600,hstep=hs>8?2:1;
 for(let k=0;k<=hs;k+=hstep){g.fillText(k+'h',X(k*3600),h-10)}
 if(!n){g.fillStyle=C('--m');g.textAlign='center';g.fillText('Aguardando dados… inicie uma secagem para ver a curva',L+pw/2,T+ph/2);return}
 // setpoint (so onde > 0)
 g.save();g.beginPath();g.strokeStyle=C('--orange');g.lineWidth=2;g.setLineDash([7,5]);let on=false;for(let i=0;i<n;i++){if(H.s[i]<=0){on=false;continue}const x=X(i*step),y=Y(H.s[i]/10);if(!on){g.moveTo(x,y);on=true}else g.lineTo(x,y)}g.stroke();g.restore();
 if(H.hasH){g.save();g.beginPath();g.strokeStyle=C('--purple');g.lineWidth=2;g.setLineDash([3,4]);on=false;for(let i=0;i<n;i++){if(H.h[i]<0){on=false;continue}const x=X(i*step),y=T+ph*(1-H.h[i]/1000);if(!on){g.moveTo(x,y);on=true}else g.lineTo(x,y)}g.stroke();g.restore()}
 g.save();g.beginPath();g.strokeStyle=C('--cyan');g.lineWidth=3;g.shadowColor=C('--cyan');g.shadowBlur=12;g.lineJoin='round';for(let i=0;i<n;i++){const x=X(i*step),y=Y(H.t[i]/10);i?g.lineTo(x,y):g.moveTo(x,y)}g.stroke();g.restore();
 let i=n-1;if(hov>=0&&hovCv===cv){i=Math.max(0,Math.min(n-1,Math.round((hov-L)/pw*span/step)))}
 const px=X(i*step),py=Y(H.t[i]/10);
 g.save();g.setLineDash([4,4]);g.strokeStyle=C('--cyan');g.globalAlpha=.7;g.beginPath();g.moveTo(px,T);g.lineTo(px,T+ph);g.stroke();g.restore();
 g.beginPath();g.arc(px,py,6,0,7);g.fillStyle=C('--cyan');g.fill();g.lineWidth=2;g.strokeStyle='#fff';g.stroke();
 const tx=(H.t[i]/10).toFixed(1)+'°C'+(H.hasH&&H.h[i]>=0?'  ·  '+(H.h[i]/10).toFixed(0)+'%':'');g.font='bold 14px system-ui';const tw=g.measureText(tx).width+18;let bx=Math.min(Math.max(px-tw/2,L),L+pw-tw);
 g.fillStyle='rgba(8,20,52,.92)';g.strokeStyle=C('--line');g.beginPath();g.roundRect?g.roundRect(bx,Math.max(2,py-40),tw,26,8):g.rect(bx,Math.max(2,py-40),tw,26);g.fill();g.stroke();
 g.fillStyle='#fff';g.textAlign='center';g.fillText(tx,bx+tw/2,Math.max(2,py-40)+13)}
init();
</script></body></html>
)rawliteral";

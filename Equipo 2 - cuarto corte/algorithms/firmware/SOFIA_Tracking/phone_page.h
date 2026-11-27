// Generado por embed_phone.py a partir de phone.html. No editar a mano.
#pragma once
const char PHONE_PAGE[] PROGMEM = R"SOFIA_PAGE(<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="theme-color" content="#10151e">
<title>SOFIA · Mando</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Cpath fill='%2376e0db' d='M16 2 29 9v14l-13 7L3 23V9z'/%3E%3C/svg%3E">
<!--
  SOFIA · página del teléfono. La sirve el ESP32 en http://192.168.4.1/
  (red SOFIA-Maestro). Tras editar este archivo: python embed_phone.py y
  volver a cargar SOFIA_Tracking.ino.

  El teléfono calcula los ángulos de las N unidades conectadas (N = units= de
  STATUS) con la cinemática real (z12 = 22 mm, separación 150 mm, filas
  3-4-5-4) y los envía como "TRACKALL u1q1 u1q2 ... uNq1 uNq2" por WebSocket,
  igual que el HTML por USB.
  Para probar desde una PC: phone.html?esp=192.168.4.1
-->
<style>
:root{
 --page:#10151e;--panel:#171e29;--line:#2c3544;--muted:#9caabc;--ink:#eef4f9;
 --accent:#7fe3d9;--warn:#ffbd88;--control:#202937;--control-hover:#344454;
 --stop:#ff6b4a;--stop-bg:#5a1f1a;--stop-hover:#7a2a22;--stop-ink:#ffd9cf;
 color-scheme:dark;
}
*{box-sizing:border-box;margin:0}
html,body{height:100%;overflow:auto;overscroll-behavior:none}
body{
 background:var(--page);color:var(--ink);
 font:15px/1.4 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;
 user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;
 -webkit-tap-highlight-color:transparent;touch-action:manipulation;
}
.mono{font-family:ui-monospace,monospace}
.muted{color:var(--muted)}
main{
 min-height:100%;display:grid;gap:12px 20px;
 grid-template:"status" auto "pad" minmax(220px,1fr) "controls" auto/1fr;
 padding:max(12px,env(safe-area-inset-top)) max(16px,env(safe-area-inset-right))
  max(16px,env(safe-area-inset-bottom)) max(16px,env(safe-area-inset-left));
}
@media (orientation:landscape){
 main{grid-template:"pad status" auto "pad ." 1fr "pad controls" auto/1fr minmax(240px,20rem)}
}
header{grid-area:status}
.title{display:flex;align-items:baseline;justify-content:space-between;gap:12px}
h1{font-size:17px;font-weight:600;letter-spacing:.06em}
#latency{font-size:11px}
.state{margin-top:4px;display:flex;align-items:center;gap:8px;font-size:14px}
#dot-state{width:10px;height:10px;border-radius:50%;flex:none;background:var(--muted)}
#dot-state[data-tone=ok]{background:var(--accent)}
#dot-state[data-tone=warn]{background:var(--warn)}
#dot-state[data-tone=bad]{background:var(--stop)}
/* Altura fija: un estado que cambia de largo no debe mover el pad bajo el dedo */
#detail{margin-top:2px;font-size:13px;height:2.8em;overflow:hidden}
@media (orientation:landscape){#detail{height:auto}}
#angles{font-size:11px;min-height:1.4em;margin-top:2px}
.pad-area{grid-area:pad;min-height:0;display:flex;align-items:center;justify-content:center;container-type:size}
#pad{
 position:relative;overflow:hidden;width:min(100cqw,100cqh);aspect-ratio:1;
 border:1px solid var(--line);border-radius:16px;background:var(--panel);touch-action:none;
}
#pad[aria-disabled=true]{opacity:.6}
.axis{position:absolute;pointer-events:none;border:0 dashed var(--line)}
.axis.h{top:50%;left:0;right:0;border-top-width:1px}
.axis.v{left:50%;top:0;bottom:0;border-left-width:1px}
#trail{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}
#finger{
 position:absolute;width:24px;height:24px;border-radius:50%;border:2px solid var(--accent);
 transform:translate(-50%,-50%);pointer-events:none;
}
#finger[data-active=true]{background:var(--accent)}
#hint{position:absolute;left:12px;right:12px;bottom:10px;text-align:center;font-size:13px;pointer-events:none}
.controls{grid-area:controls;display:grid;gap:10px}
.row{display:grid;grid-template-columns:1fr auto;gap:10px}
button{
 font:inherit;border:1px solid var(--line);border-radius:12px;color:var(--ink);
 background:var(--control);cursor:pointer;min-height:52px;padding:0 16px;font-size:16px;
 transition:background .15s,opacity .15s;
}
@media (hover:hover){button:hover:not(:disabled){background:var(--control-hover)}}
button:active:not(:disabled){background:var(--control-hover)}
button:disabled{opacity:.45;cursor:default}
button:focus-visible{outline:2px solid var(--accent);outline-offset:3px}
#off{font-size:14px}
#stop{
 min-height:64px;font-size:20px;font-weight:600;letter-spacing:.1em;
 border-color:var(--stop);background:var(--stop-bg);color:var(--stop-ink);
}
@media (hover:hover){#stop:hover:not(:disabled){background:var(--stop-hover)}}
#stop:active:not(:disabled){background:var(--stop-hover)}
#toasts{
 position:fixed;z-index:10;top:max(12px,env(safe-area-inset-top));left:16px;right:16px;
 display:flex;flex-direction:column;align-items:center;gap:8px;pointer-events:none;
}
@media (orientation:landscape){#toasts{left:auto;width:min(20rem,45vw)}}
.toast{
 width:100%;max-width:28rem;padding:10px 14px;font-size:13px;border-radius:12px;
 border:1px solid var(--accent);background:var(--panel);box-shadow:0 8px 24px #0008;
}
.toast.warn{border-color:var(--warn)}
.toast.bad{border-color:var(--stop)}
select,input{font:inherit;color:var(--ink);background:var(--control);border:1px solid var(--line);border-radius:8px;min-height:40px;width:100%} .settings{display:grid;gap:6px}.settings label{font-size:13px}.settings small{color:var(--muted)} #filterParams{max-height:150px;overflow:auto} .range-label{display:flex;justify-content:space-between} .pad-area{min-height:220px} #pad{min-width:200px;min-height:200px;max-width:100%}
</style>
</head>
<body>
<main>
 <header>
  <div class="title"><h1>SOFIA</h1><span id="latency" class="mono muted"></span></div>
  <p class="state"><span id="dot-state"></span><span id="state">Conectando…</span></p>
  <p id="detail" class="muted"></p>
  <p id="angles" class="mono muted"></p>
 </header>
 <div class="pad-area">
  <div id="pad" role="application" aria-label="Área para apuntar las unidades" aria-disabled="true">
   <div class="axis h"></div><div class="axis v"></div>
   <canvas id="trail"></canvas>
   <div id="finger" hidden></div>
   <span id="hint" class="muted"></span>
  </div>
 </div>
 <div class="controls">
  <div class="settings">
   <label for="unitMode">Unidades que siguen el dedo</label>
   <select id="unitMode"><option value="all">Todas las unidades</option></select>
   <small id="modeHint">Todas siguen el objetivo.</small>
   <label for="filter">Filtro de los ángulos</label>
   <select id="filter"></select>
   <small id="filterHint"></small><div id="filterParams"></div>
  </div>
  <div class="row"><button id="arm" disabled>Armar</button><button id="off" disabled>Apagar servos</button></div>
  <!-- Siempre activo: sin conexión queda pendiente y se envía al reconectar -->
  <button id="stop">STOP</button>
 </div>
</main>
<div id="toasts" aria-live="polite"></div>
<script>
'use strict';
const SOFIA_F = (() => {
const clamp=(x,a,b)=>Math.min(Math.max(x,a),b);
const filterInfo={none:['Sin filtro','Seguimiento cinemático ideal e instantáneo.'],ema:['Exponencial · EMA','Suaviza la referencia. Mayor τ produce más retraso.'],mean:['Media móvil','Promedio de las últimas N muestras a 120 Hz.'],butter:['Butterworth','Paso bajo de segundo orden. Puede presentar sobreimpulso.'],median:['Mediana','Elimina picos. Ante escalones produce retardo, no una rampa suave.'],rate:['Límite de velocidad','Limita la velocidad angular del comando.'],trapezoid:['Perfil trapezoidal','Segmentos de reposo a reposo. El objetivo se toma al iniciar cada segmento.'],scurve:['Perfil en S','Transición quíntica de reposo a reposo. El objetivo se toma al iniciar cada segmento.'],spring:['Resorte amortiguado','Sistema de segundo orden. ζ controla el amortiguamiento.'],pd:['PD como suavizador','Equivalente al resorte: Kp = ωn² y Kd = 2ζωn. No usa mediciones del servo.']};
class JointFilter{
 constructor(value=0){this.reset(value);}
 reset(value){this.y=value;this.v=0;this.history=[];this.x1=this.x2=this.y1=this.y2=value;this.segment=null;}
 step(r,dt,type,p,limits){let y=this.y;
 switch(type){
 case 'none':y=r;break;
 case 'ema':y+=(1-Math.exp(-dt/p.tau))*(r-y);break;
 case 'mean':case 'median':{const N=type==='median'?(p.window%2?p.window:p.window+1):p.window;if(!this.history.length)this.history=Array(N).fill(y);this.history.push(r);while(this.history.length>N)this.history.shift();y=type==='mean'?this.history.reduce((a,b)=>a+b,0)/this.history.length:[...this.history].sort((a,b)=>a-b)[Math.floor(this.history.length/2)];break;}
 case 'butter':{const w=2*Math.PI*p.cutoff*dt,c=Math.cos(w),s=Math.sin(w),alpha=s/Math.sqrt(2),a0=1+alpha,b0=(1-c)/2/a0,b1=(1-c)/a0,a1=-2*c/a0,a2=(1-alpha)/a0;y=b0*r+b1*this.x1+b0*this.x2-a1*this.y1-a2*this.y2;this.x2=this.x1;this.x1=r;this.y2=this.y1;this.y1=clamp(y,...limits);break;}
 case 'rate':y+=clamp(r-y,-p.velocity*dt,p.velocity*dt);break;
 case 'trapezoid':case 'scurve':{
 if(!this.segment){const D=r-y,d=Math.abs(D);if(d<1e-9){y=r;break;}const ta=Math.min(p.velocity/p.acceleration,Math.sqrt(d/p.acceleration)),v=p.acceleration*ta,tc=Math.max(0,(d-p.acceleration*ta*ta)/v);this.segment={start:y,D,d,ta,v,tc,total:type==='scurve'?p.duration:2*ta+tc,t:0};}
 const g=this.segment;g.t=Math.min(g.total,g.t+dt);
 if(type==='scurve'){const u=g.t/g.total;y=g.start+g.D*(10*u**3-15*u**4+6*u**5);}
 else {const t=g.t,x=t<g.ta?.5*p.acceleration*t*t:t<g.ta+g.tc?.5*p.acceleration*g.ta*g.ta+g.v*(t-g.ta):g.d-.5*p.acceleration*(g.total-t)**2;y=g.start+Math.sign(g.D)*x;}
 if(g.t>=g.total)this.segment=null;break;}
 case 'spring':case 'pd':{const a=p.omega*p.omega*(r-y)-2*p.zeta*p.omega*this.v;this.v+=a*dt;y+=this.v*dt;break;}
 }
 const bounded=clamp(y,...limits);if(bounded!==y){this.v=0;this.segment=null;}this.y=bounded;return bounded;
 }
}

return {filterInfo,JointFilter};
})();

// ---------------------------------------------------------------------------
// Geometría real (mm). Misma cinemática que el HTML de la PC (inverse()),
// con las medidas reales del panel.
// ---------------------------------------------------------------------------
const Z12=22;               // base -> pivote
const PITCH=150;            // separación entre bases
const ROWS=[3,4,5,4];       // unidades por fila, de arriba abajo
// Las unidades físicas U1..UN ocupan las primeras N posiciones del panel en
// este orden (de arriba abajo, de izquierda a derecha), como en el HTML.
// N lo informa el firmware (STATUS units=N).
const LIMIT_DEG=15;         // rango si un servo no tiene límites calibrados
const DEPTH=800;            // plano al que se apunta, delante del panel
const SPAN_MIN=215;         // bordes del pad = ±SPAN mm desde el centro de U1..UN
// Límites calibrados por servo (grados), pedidos al ESP32 con LIMITS:
// LIM[u] = [[q1min,q1max],[q2min,q2max]]. Sin calibrar: ±LIMIT_DEG.
let LIM=[],SPAN=SPAN_MIN,limitsAt=0;
const LIMITS_MS=3000;
// Envío TRACKALL a 20 Hz; filtros de ángulo del HTML de PC a 120 Hz (6 pasos/envío).
// Al soltar se sigue enviando SETTLE_MS para llegar al último punto; después
// el firmware retiene la consigna (500 ms sin TRACKALL).
const SEND_MS=50,SETTLE_MS=400;
const STATUS_MS=500,SLOW_MS=1500,DEAD_MS=5000,RETRY_MS=2000;

function layout(){
 const out=[];
 ROWS.forEach((n,row)=>{for(let k=0;k<n;k++)out.push([(k-(n-1)/2)*PITCH,(1.5-row)*PITCH*Math.sqrt(3)/2]);});
 const cy=out.reduce((s,b)=>s+b[1],0)/out.length;
 return out.map(([x,y])=>[x,y-cy]);
}
// Bases de U1..UN y su centro; se recalculan cuando STATUS informa otra N.
let BASES=[],CENTER=[0,0];
function setUnits(n){
 if(n===BASES.length)return;
 BASES=layout().slice(0,n);
 CENTER=[0,1].map(k=>BASES.reduce((s,b)=>s+b[k],0)/n);
 refreshUnits(n);resetFilters(true);
}
const clamp=(x,a,b)=>Math.min(Math.max(x,a),b);
const DEG=180/Math.PI;
const limOf=(u,j)=>(LIM[u]&&LIM[u][j])||[-LIMIT_DEG,LIMIT_DEG];
function readLimits(text){
 const n=Number((/units=(\d+)/.exec(text)||[])[1]);
 const g=k=>((new RegExp(' '+k+'=([^ ]+)').exec(text)||[])[1]||'').split(',').map(Number);
 const lo=g('lo'),hi=g('hi');
 if(!(n>=1&&n<=16&&lo.length===2*n&&hi.length===2*n&&[...lo,...hi].every(Number.isFinite)))return;
 LIM=Array.from({length:n},(_,u)=>[[lo[2*u],hi[2*u]],[lo[2*u+1],hi[2*u+1]]]);
 // El pad crece si algún límite permite más de lo que alcanza ±SPAN_MIN.
 const widest=Math.max(LIMIT_DEG,...lo.map(Math.abs),...hi.map(Math.abs));
 SPAN=Math.max(SPAN_MIN,DEPTH*Math.tan(widest/DEG));
 limitsAt=performance.now();
}

// Punto del pad (0-1, y hacia abajo) -> punto en el plano DEPTH (mm).
function padToTarget(x,y){return [CENTER[0]+(x-.5)*2*SPAN,CENTER[1]+(.5-y)*2*SPAN,DEPTH];}
// q1 sobre x, q2 sobre y (grados), como inverse() del HTML con montaje identidad.
function anglesFor(target){
 return BASES.map(([bx,by])=>{
  const d=[target[0]-bx,target[1]-by,target[2]-Z12],n=Math.hypot(...d);
  const q2=Math.asin(clamp(d[0]/n,-1,1)),q1=Math.atan2(-d[1]/n,d[2]/n);
  return [q1*DEG,q2*DEG];
 }).map((q,u)=>q.map((x,j)=>{const r=limOf(u,j);return clamp(x,r[0],r[1]);}));
}

// ---------------------------------------------------------------------------
// Enlace: una línea de texto por mensaje WebSocket. Una orden pendiente a la
// vez (las respuestas llegan en orden); STOP y OFF se envían de inmediato y,
// sin conexión, se reenvían al reconectar.
// ---------------------------------------------------------------------------
const params=new URLSearchParams(location.search);
const HOST=params.get('esp')||location.hostname||'192.168.4.1';
const WS_URL=/:\d+$/.test(HOST)?`ws://${HOST}/`:`ws://${HOST}:81/`;

let socket=null,linkState='connecting',pending=[],urgent=null,retryTimer=null;
let status=null,lastStatusAt=0,rtts=[];
let streaming=false,holding=false,settleUntil=0,finger=null,lastSent=null;
const {JointFilter,filterInfo}=SOFIA_F;
const rad=Math.PI/180,DT=1/120;
const filterParams={tau:.35,window:15,cutoff:.6,velocity:90*rad,acceleration:6,duration:1,omega:6,zeta:1};
let filterType='ema',selectedUnit=0,filters=[],controlEpoch=0,changingMode=false;
function resetFilters(center=false){filters=BASES.map((b,i)=>[0,1].map(j=>new JointFilter(center?0:(lastSent?.[i]?.[j]||0)*rad)));}
function filteredFrame(raw){
 if(filters.length!==raw.length)resetFilters();
 return raw.map((q,i)=>q.map((v,j)=>{
  const f=filters[i][j];
  if(selectedUnit&&i!==selectedUnit-1){f.reset(0);return 0;}
  const lim=limOf(i,j).map(x=>x*rad);  // rango calibrado de este servo
  for(let k=0;k<6;k++)f.step(v*rad,DT,filterType,filterParams,lim);
  return f.y/rad;
 }));
}
function refreshUnits(n){
 const sel=document.getElementById('unitMode');sel.replaceChildren();
 const option=(v,t)=>{const o=document.createElement('option');o.value=v;o.textContent=t;sel.append(o);};
 option('all','Todas las unidades');for(let i=1;i<=n;i++)option(String(i),'Solo unidad '+i);
 if(selectedUnit>n)selectedUnit=0;sel.value=selectedUnit?String(selectedUnit):'all';
}


function connect(){
 clearTimeout(retryTimer);
 let s;
 try{s=new WebSocket(WS_URL);}catch(e){scheduleRetry();return;}
 socket=s;
 s.onopen=()=>{
  if(socket!==s)return;
  setLink('online');
  if(urgent){const c=urgent;urgent=null;send(c).then(r=>urgentDone(c,r),()=>{});}
  send('STATUS');send('LIMITS').catch(()=>{});
 };
 s.onmessage=e=>{if(socket===s)receive(String(e.data).trim());};
 s.onclose=()=>{if(socket===s)lost();};
}
function scheduleRetry(){setLink('reconnecting');clearTimeout(retryTimer);retryTimer=setTimeout(connect,RETRY_MS);}
function lost(){
 const s=socket;socket=null;
 try{s&&s.close();}catch{}
 for(const p of pending)p.reject(Error('sin conexión'));
 pending=[];streaming=false;status=null;
 pad.release();scheduleRetry();
}
function send(command){
 return new Promise((resolve,reject)=>{
  if(!socket||socket.readyState!==WebSocket.OPEN){reject(Error('sin conexión'));return;}
  pending.push({command,at:performance.now(),resolve,reject});
  socket.send(command);
 });
}
function busy(){return pending.length>0;}
function receive(text){
 if(!text)return;
 if(text.startsWith('EVENT ')){
  if(text==='EVENT TRACK_TIMEOUT HOLD'){streaming=false;send('STATUS').catch(()=>{});}
  return;
 }
 if(!(text.startsWith('OK ')||text.startsWith('ERR ')))return;
 const p=pending.shift();if(!p)return;
 rtts.push(performance.now()-p.at);if(rtts.length>100)rtts.shift();
 if(linkState!=='online')setLink('online');
 if(p.command==='STATUS')readStatus(text);
 if(p.command==='LIMITS'&&text.startsWith('OK LIMITS'))readLimits(text);
 p.resolve(text);
}
function readStatus(text){
 const m=/^OK health=([01]) armed=([01]) busy=([01]) q1=\S+ q2=\S+ proto=SOFIA_TRACKALL stream=([01]) units=(\d+)(?: owner=(\w+))?/.exec(text);
 const units=m?Number(m[5]):0;
 if(!m||units<1||units>16){toast('Firmware incompatible: carga el SOFIA_Tracking.ino de esta carpeta.','bad');return;}
 setUnits(units);
 status={health:m[1]==='1',armed:m[2]==='1',busy:m[3]==='1',stream:m[4]==='1',units,owner:m[6]||'none'};
 lastStatusAt=performance.now();
 if(status.owner!=='you'&&streaming){streaming=false;pad.release();}
 render();
}

// STOP y OFF: prioridad. Sin conexión quedan pendientes (OFF reemplaza a STOP).
function urgentCommand(command){
 controlEpoch++;streaming=false;holding=false;settleUntil=0;pad.release();
 if(socket&&socket.readyState===WebSocket.OPEN){
  send(command).then(r=>urgentDone(command,r),()=>{urgent=command;});
 }else{
  if(urgent!=='OFF')urgent=command;
  toast(`${command} pendiente: se enviará al reconectar.`,'warn');
 }
}
function urgentDone(command,reply){
 if(reply.startsWith('OK '))toast(command==='STOP'?'STOP confirmado: retiene la última posición.':'Servos apagados (PWM). La fuente sigue conectada.');
 else if(reply==='ERR enviar ARM primero')toast('Los servos no están armados: no hay nada que detener.');
 else toast(`${command}: ${reply.slice(4)}`,'bad');
 send('STATUS').catch(()=>{});
}

// Bucle: STATUS periódico, TRACKALL mientras se arrastra, detección de cortes.
setInterval(()=>{
 const now=performance.now();
 if(socket&&pending.length){
  const age=now-pending[0].at;
  if(age>DEAD_MS){toast('El ESP32 no responde; reconectando.','bad');lost();return;}
  if(age>SLOW_MS&&linkState==='online')setLink('unresponsive');
 }
 if(!socket||socket.readyState!==WebSocket.OPEN)return;
 const sending=streaming&&(holding||now<settleUntil);
 if(sending&&finger){
  if(!busy()){
   const q=filteredFrame(anglesFor(padToTarget(finger[0],finger[1])));lastSent=q;
   send('TRACKALL '+q.flat().map(x=>x.toFixed(2)).join(' ')).then(r=>{
    if(r.startsWith('ERR ')&&streaming){streaming=false;pad.release();toast(r==='ERR enviar STREAM primero'?'Se detuvo desde otro origen (STOP). Vuelve a tocar el pad para seguir.':r.slice(4),'bad');send('STATUS').catch(()=>{});}
   },()=>{});
   renderAngles();
  }
 }else if(!busy()&&now-limitsAt>LIMITS_MS){limitsAt=now;send('LIMITS').catch(()=>{});  // por si se recalibró desde la PC
 }else if(!busy()&&now-lastStatusAt>STATUS_MS){lastStatusAt=now;send('STATUS').catch(()=>{});}
},SEND_MS);

// ---------------------------------------------------------------------------
// Pad: un dedo (o el ratón) presionado da el punto al que miran las unidades.
// ---------------------------------------------------------------------------
const $=id=>document.getElementById(id);
const pad=(()=>{
 const el=$('pad'),canvas=$('trail'),dot=$('finger'),ctx=canvas.getContext('2d');
 const TRAIL_MS=900;let pointer=null,enabled=false,trail=[],frame=null;
 function point(e){const r=el.getBoundingClientRect();return [clamp((e.clientX-r.left)/r.width,0,1),clamp((e.clientY-r.top)/r.height,0,1)];}
 function move(e,start){
  const [x,y]=point(e);dot.hidden=false;dot.style.left=x*100+'%';dot.style.top=y*100+'%';
  trail.push({x,y,t:performance.now(),start});draw();aim(x,y,start);
 }
 function draw(){if(frame===null)frame=requestAnimationFrame(paint);}
 function paint(){
  frame=null;const w=canvas.width,h=canvas.height,now=performance.now();
  while(trail.length&&now-trail[0].t>TRAIL_MS)trail.shift();
  ctx.clearRect(0,0,w,h);ctx.lineCap='round';ctx.lineWidth=6*(devicePixelRatio||1);ctx.strokeStyle='#7fe3d9';
  for(let i=1;i<trail.length;i++){
   const a=trail[i-1],b=trail[i];if(b.start)continue;
   ctx.globalAlpha=.6*(1-(now-b.t)/TRAIL_MS);ctx.beginPath();ctx.moveTo(a.x*w,a.y*h);ctx.lineTo(b.x*w,b.y*h);ctx.stroke();
  }
  ctx.globalAlpha=1;if(trail.length)draw();
 }
 function resize(){const s=devicePixelRatio||1;canvas.width=Math.round(canvas.clientWidth*s);canvas.height=Math.round(canvas.clientHeight*s);draw();}
 el.addEventListener('pointerdown',e=>{
  if(!enabled||pointer!==null||(e.pointerType==='mouse'&&e.button!==0))return;
  e.preventDefault();pointer=e.pointerId;el.setPointerCapture(pointer);dot.dataset.active='true';move(e,true);
 });
 el.addEventListener('pointermove',e=>{if(e.pointerId===pointer)move(e,false);});
 for(const t of ['pointerup','pointercancel','lostpointercapture'])el.addEventListener(t,e=>{if(e.pointerId===pointer)release();});
 el.addEventListener('contextmenu',e=>e.preventDefault());
 new ResizeObserver(resize).observe(canvas);resize();
 function release(){
  if(pointer===null)return;
  if(el.hasPointerCapture(pointer))el.releasePointerCapture(pointer);
  pointer=null;dot.dataset.active='false';letGo();
 }
 return {
  release,
  setEnabled(on){if(on===enabled)return;enabled=on;el.setAttribute('aria-disabled',String(!on));if(!on)release();},
 };
})();

function aim(x,y,start){
 finger=[x,y];
 if(!start)return;
 holding=true;
 // Aún dentro del STREAM anterior (soltó hace < 0.5 s): seguir sin pedirlo.
 if(streaming||!status)return;
 const epoch=controlEpoch;
 send('STREAM').then(r=>{
  if(epoch!==controlEpoch)return;
  if(r.startsWith('OK ')){if(holding||performance.now()<settleUntil)streaming=true;}
  else{pad.release();toast(r==='ERR STREAM de otro origen; STOP primero'?'Otro origen controla el panel. Pulsa STOP para tomar el control.':r.slice(4),'bad');}
  send('STATUS').catch(()=>{});
 },()=>{});
}
function letGo(){if(holding){holding=false;settleUntil=performance.now()+SETTLE_MS;}}

// ---------------------------------------------------------------------------
// Interfaz
// ---------------------------------------------------------------------------
const LINK_LABELS={connecting:'Conectando…',online:'En línea',unresponsive:'Sin respuesta',reconnecting:'Reconectando…'};
const OWNER_LABELS={you:'este teléfono',usb:'la PC (USB)',wifi:'otro teléfono',none:'nadie'};
function setLink(state){linkState=state;render();}
function vibrate(p){try{navigator.vibrate&&navigator.vibrate(p);}catch{}}
function toast(text,tone){
 const box=$('toasts');
 for(const c of [...box.children])if(c.textContent===text)c.remove();
 const t=document.createElement('div');t.className='toast'+(tone?' '+tone:'');t.textContent=text;
 box.prepend(t);while(box.children.length>2)box.lastElementChild.remove();
 setTimeout(()=>t.remove(),5000);
}
function p95(){
 if(rtts.length<5)return null;
 const s=[...rtts].sort((a,b)=>a-b);return s[Math.min(s.length-1,Math.ceil(.95*s.length)-1)];
}
// Resumen de lo enviado: rango de q1 y q2 y cuántas unidades tocan el límite.
function renderAngles(){
 if(!lastSent||!streaming){$('angles').textContent='';return;}
 const range=j=>{const v=lastSent.map(q=>q[j]);return `${Math.min(...v).toFixed(0)}…${Math.max(...v).toFixed(0)}°`;};
 const atLimit=lastSent.filter((q,u)=>q.some((x,j)=>{const r=limOf(u,j);return x<=r[0]+1e-6||x>=r[1]-1e-6;})).length;
 $('angles').textContent=`${selectedUnit?'Solo U'+selectedUnit:lastSent.length+' unidades'} · q1 ${range(0)} · q2 ${range(1)}`+(atLimit?` · ${atLimit} en el límite`:'');
}
function render(){
 const online=linkState==='online'&&status;
 $('state').textContent=LINK_LABELS[linkState];
 $('dot-state').dataset.tone=online?'ok':linkState==='connecting'?'':linkState==='unresponsive'?'warn':'bad';
 const d=[];
 if(online){
  if(!status.health)d.push('⚠ Placas PWM sin respuesta: revisar I2C y reiniciar');
  else{
   d.push(status.armed?'Servos armados':'Servos sin armar');
   d.push('Controla: '+OWNER_LABELS[status.owner]);
   if(status.busy)d.push('movimiento de la PC en curso');
  }
 }else if(linkState==='reconnecting')d.push('¿Sigue el teléfono en la red SOFIA-Maestro?');
 $('detail').textContent=d.join(' · ');
 const v=p95();$('latency').textContent=v===null?'':`p95 ${Math.round(v)} ms`;

 const other=online&&(status.owner==='usb'||status.owner==='wifi');
 const canAim=online&&status.health&&status.armed&&!status.busy&&!other&&!changingMode;
 $('unitMode').disabled=!online||other||changingMode||status.busy;
 pad.setEnabled(canAim);
 $('hint').textContent=!online?'Sin conexión con el ESP32'
  :!status.health?'Hardware con falla'
  :!status.armed?'Pulsa Armar para apuntar'
  :other?`Controla ${OWNER_LABELS[status.owner]}: pulsa STOP para tomar el control`
  :status.busy?'Espera a que termine el movimiento'
  :'Mantén el dedo y arrastra: las unidades miran hacia ahí';
 $('arm').disabled=!online||!status.health||status.armed;
 $('arm').textContent=online&&status.armed?'Armado':'Armar';
 $('off').disabled=!online;
 renderAngles();
}

$('arm').onclick=()=>{
 vibrate(30);
 send('ARM').then(r=>{if(r.startsWith('ERR '))toast(r.slice(4),'bad');else{lastSent=null;resetFilters(true);toast('Servos armados: se energizan uno a uno y van al centro.');}send('STATUS').catch(()=>{});},()=>{});
};
$('stop').onclick=()=>{vibrate([60,40,60]);urgentCommand('STOP');};
$('off').onclick=()=>{vibrate(30);urgentCommand('OFF');};
// Pantalla bloqueada u otra app: dejar de enviar (el ESP32 retiene en 500 ms).
document.addEventListener('visibilitychange',()=>{if(document.hidden){pad.release();settleUntil=0;}});

const definitions={tau:['Constante τ',.03,2,.01,' s'],window:['Ventana N',3,61,2,' muestras'],cutoff:['Frecuencia de corte',.1,5,.1,' Hz'],velocity:['Velocidad máxima',10,360,5,' °/s'],acceleration:['Aceleración máxima',.5,15,.5,' rad/s²'],duration:['Duración del segmento',.2,3,.1,' s'],omega:['Frecuencia natural',1,15,.5,' rad/s'],zeta:['Amortiguamiento ζ',.2,2,.1,'']};
const controlsByFilter={none:[],ema:['tau'],mean:['window'],median:['window'],butter:['cutoff'],rate:['velocity'],trapezoid:['velocity','acceleration'],scurve:['duration'],spring:['omega','zeta'],pd:['omega','zeta']};
function filterControls(){const host=$('filterParams');host.replaceChildren();$('filterHint').textContent=filterInfo[filterType][1];for(const key of controlsByFilter[filterType]){const [name,min,max,step,suffix]=definitions[key],label=document.createElement('label'),out=document.createElement('output'),input=document.createElement('input');label.className='range-label';input.type='range';input.id='param-'+key;label.htmlFor=input.id;input.min=min;input.max=max;input.step=step;input.value=key==='velocity'?filterParams[key]/rad:filterParams[key];const update=()=>out.textContent=Number(input.value).toFixed(key==='window'||key==='velocity'?0:2)+suffix;label.append(name,out);host.append(label,input);input.addEventListener('input',()=>{filterParams[key]=Number(input.value)*(key==='velocity'?rad:1);update();resetFilters();});update();}}

for(const [value,info] of Object.entries(filterInfo)){const o=document.createElement('option');o.value=value;o.textContent=info[0];$('filter').append(o);}
$('filter').value=filterType;
$('filter').onchange=()=>{filterType=$('filter').value;resetFilters();filterControls();};
$('unitMode').onchange=async()=>{
 const value=$('unitMode').value;selectedUnit=value==='all'?0:Number(value);
 $('modeHint').textContent=selectedUnit?'Solo U'+selectedUnit+' sigue el dedo; las demás quedan en su centro.':'Todas siguen el objetivo.';
 controlEpoch++;streaming=false;holding=false;pad.release();settleUntil=0;
 if(!status?.armed){resetFilters(true);return;}
 changingMode=true;render();
 try{
  // MOVEUNIT centra todas al entrar en modo individual, usando el perfil del firmware.
  // En modo todas, STOP conserva las últimas posiciones hasta tocar el mando.
  const r=await send(selectedUnit?'MOVEUNIT '+selectedUnit+' 0 0':'STOP');
  if(r.startsWith('ERR ')){toast(r.slice(4),'bad');return;}
  if(selectedUnit){lastSent=null;resetFilters(true);toast('Centrando unidades. Al terminar, arrastra para mover solo U'+selectedUnit+'.');}
  else resetFilters();
  await send('STATUS');
 }catch{}finally{changingMode=false;render();}
};
filterControls();render();connect();
</script>
</body>
</html>
)SOFIA_PAGE";

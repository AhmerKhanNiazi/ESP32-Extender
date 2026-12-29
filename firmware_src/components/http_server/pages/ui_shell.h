#pragma once
/* Shared Minimal Black & White Desktop+Mobile UI Shell + 3D Wireless Backdrop */

#define UI_SHELL_CSS "\
<style>\
*{box-sizing:border-box;margin:0;padding:0;}\
html,body{min-height:100vh;background:#09090B;color:#FAFAFA;font-family:Inter,'Plus Jakarta Sans',-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;font-size:14px;line-height:1.5;font-variant-numeric:tabular-nums;-webkit-font-smoothing:antialiased;}\
#rfBg{position:fixed;inset:0;width:100%;height:100%;pointer-events:none;z-index:0;opacity:0.32;}\
.app{position:relative;z-index:1;display:grid;grid-template-columns:232px minmax(0,1fr);min-height:100vh;width:100%;}\
.sidebar{background:rgba(17,17,20,0.94);backdrop-filter:blur(12px);border-right:1px solid rgba(255,255,255,0.09);padding:24px 16px;display:flex;flex-direction:column;gap:20px;position:sticky;top:0;height:100vh;}\
.sb-brand{display:flex;align-items:center;gap:12px;padding:0 8px;}\
.sb-mark{width:32px;height:32px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.12);display:grid;place-items:center;flex-shrink:0;}\
.sb-title{font-size:14px;font-weight:600;letter-spacing:-0.02em;color:#FAFAFA;}\
.sb-sub{font-size:11.5px;color:#94A3B8;}\
.sb-nav{display:flex;flex-direction:column;gap:4px;}\
.sb-link{display:flex;align-items:center;gap:10px;min-height:40px;padding:8px 12px;border-radius:8px;color:#CBD5E1;text-decoration:none;font-size:13.5px;font-weight:500;border:1px solid transparent;transition:background 180ms ease,color 180ms ease,border-color 180ms ease,transform 180ms ease;}\
.sb-link:hover{background:#18181B;color:#FAFAFA;}\
.sb-link.active{background:#18181B;color:#FAFAFA;border-color:rgba(255,255,255,0.14);}\
.sb-link:active{transform:scale(0.98);}\
.sb-foot{margin-top:auto;padding:12px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.08);font-size:12px;color:#94A3B8;display:flex;align-items:center;justify-content:space-between;gap:8px;}\
.main-wrap{min-width:0;display:flex;flex-direction:column;width:100%;}\
.mobile-bar{display:none;align-items:center;justify-content:space-between;padding:12px 16px;background:rgba(17,17,20,0.95);backdrop-filter:blur(12px);border-bottom:1px solid rgba(255,255,255,0.09);position:sticky;top:0;z-index:20;gap:12px;}\
.menu-btn{min-width:44px;min-height:40px;padding:8px 12px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.14);color:#FAFAFA;font-size:13px;font-weight:600;cursor:pointer;display:inline-flex;align-items:center;gap:8px;}\
.drawer-bg{display:none;position:fixed;inset:0;background:rgba(0,0,0,0.68);z-index:40;}\
.drawer-bg.open{display:block;}\
.main{padding:24px;max-width:920px;width:100%;margin:0 auto;min-width:0;}\
#container{background:rgba(17,17,20,0.93);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.10);border-radius:16px;padding:24px;box-shadow:none;min-width:0;}\
.hdr-row{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:12px;flex-wrap:wrap;}\
.logout-btn{min-height:40px;padding:8px 14px;background:rgba(239,68,68,0.14);color:#F87171;border:1px solid rgba(239,68,68,0.35);border-radius:8px;text-decoration:none;font-size:13px;font-weight:600;display:inline-flex;align-items:center;justify-content:center;}\
.logout-btn:hover{background:rgba(239,68,68,0.24);color:#FCA5A5;}\
h1{color:#FAFAFA;font-size:20px;font-weight:600;letter-spacing:-0.02em;margin:0 0 8px 0;}\
h2{color:#FAFAFA;font-size:15px;font-weight:600;letter-spacing:-0.02em;margin:24px 0 12px 0;padding-bottom:8px;border-bottom:1px solid rgba(255,255,255,0.08);}\
h3{color:#CBD5E1;font-size:13px;font-weight:600;margin:16px 0 8px 0;}\
table{width:100%;border-collapse:collapse;}\
td{padding:8px 6px;vertical-align:middle;border-bottom:1px solid rgba(255,255,255,0.06);}\
tr:last-child td{border-bottom:none;}\
td:first-child{color:#CBD5E1;font-size:13px;padding-right:12px;width:34%;text-align:right;}\
.table-scroll{width:100%;overflow-x:auto;-webkit-overflow-scrolling:touch;}\
.status-table,.info-box,.form-section,.rule-list,.table-wrap{background:#18181B;border:1px solid rgba(255,255,255,0.08);border-radius:8px;padding:16px;margin:12px 0;}\
.data-table{width:100%;min-width:480px;border-collapse:collapse;margin:12px 0;background:#18181B;border-radius:8px;overflow:hidden;border:1px solid rgba(255,255,255,0.08);}\
.data-table thead{background:#111114;}\
.data-table th{padding:10px 8px;text-align:left;font-weight:600;color:#CBD5E1;font-size:12px;border-bottom:1px solid rgba(255,255,255,0.08);}\
.data-table td{padding:10px 8px;font-size:13px;color:#FAFAFA;text-align:left;width:auto;}\
.data-table tbody tr:hover{background:rgba(255,255,255,0.03);}\
input[type=text],input[type=password],input[type=number],select,textarea{width:100%;background:#0D0D10;color:#FAFAFA;border:1px solid rgba(255,255,255,0.12);border-radius:8px;padding:8px 12px;min-height:40px;font-size:13.5px;font-variant-numeric:tabular-nums;transition:border-color 180ms ease;}\
input:focus-visible,select:focus-visible,textarea:focus-visible,button:focus-visible,a:focus-visible,summary:focus-visible{outline:2px solid #3B82F6;outline-offset:2px;}\
input::placeholder,textarea::placeholder{color:#8B98AA;}\
select option{background:#111114;color:#FAFAFA;}\
input[type=checkbox]{-webkit-appearance:none;appearance:none;width:40px;height:22px;border:1px solid rgba(255,255,255,0.22);border-radius:999px;background:#18181B;cursor:pointer;vertical-align:middle;position:relative;flex-shrink:0;transition:background 180ms ease,border-color 180ms ease;}\
input[type=checkbox]::after{content:'';position:absolute;left:2px;top:2px;width:16px;height:16px;border-radius:50%;background:#94A3B8;transition:transform 180ms ease,background 180ms ease;}\
input[type=checkbox]:checked{background:#FAFAFA;border-color:#FAFAFA;}\
input[type=checkbox]:checked::after{transform:translateX(18px);background:#09090B;}\
input[type=radio]{-webkit-appearance:none;appearance:none;width:18px;height:18px;border:2px solid rgba(255,255,255,0.34);border-radius:50%;background:#0D0D10;cursor:pointer;vertical-align:middle;position:relative;}\
input[type=radio]:checked{background:#FAFAFA;border-color:#FAFAFA;}\
button,input[type=submit],.ok-button,.btn,a.btn,a.button{background:#FAFAFA;color:#09090B;font-weight:600;font-size:13.5px;border:1px solid #FAFAFA;border-radius:8px;min-height:40px;padding:8px 16px;cursor:pointer;display:inline-flex;align-items:center;justify-content:center;gap:8px;text-decoration:none;transition:background 180ms ease,transform 180ms ease;}\
button:hover:not(:disabled),input[type=submit]:hover:not(:disabled),.ok-button:hover,.btn:hover,a.btn:hover{background:#E4E4E7;border-color:#E4E4E7;}\
button:disabled,input[type=submit]:disabled{opacity:0.62;cursor:not-allowed;}\
button:active:not(:disabled),input[type=submit]:active:not(:disabled),.ok-button:active,.btn:active{transform:scale(0.98);}\
.red-button{background:rgba(239,68,68,0.14);color:#F87171;border:1px solid rgba(239,68,68,0.35);border-radius:8px;min-height:40px;padding:8px 16px;font-weight:600;cursor:pointer;text-decoration:none;display:inline-flex;align-items:center;justify-content:center;transition:background 180ms ease,transform 180ms ease;}\
.red-button:hover{background:rgba(239,68,68,0.24);color:#FCA5A5;}\
.btn-secondary,.secondary,a.nav-link,.nav-button{background:#18181B;color:#FAFAFA;border:1px solid rgba(255,255,255,0.14);border-radius:8px;min-height:40px;padding:8px 16px;font-weight:600;font-size:13.5px;text-decoration:none;display:inline-flex;align-items:center;justify-content:center;gap:8px;cursor:pointer;transition:background 180ms ease,border-color 180ms ease,transform 180ms ease;}\
.btn-secondary:hover,.secondary:hover,a.nav-link:hover,.nav-button:hover{background:#27272A;border-color:rgba(255,255,255,0.22);}\
.file-btn{display:inline-flex;align-items:center;min-height:40px;padding:8px 14px;background:#18181B;border:1px solid rgba(255,255,255,0.14);border-radius:8px;color:#FAFAFA;font-size:13px;cursor:pointer;margin-bottom:8px;}\
.file-btn:focus-within{outline:2px solid #3B82F6;outline-offset:2px;}\
.button-container{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin:20px 0 8px 0;}\
.nav-button{min-height:44px;width:auto;}\
small{display:block;color:#94A3B8;font-size:12.5px;margin-top:4px;line-height:1.4;}\
a{color:#CBD5E1;text-decoration:none;transition:color 180ms ease;}\
a:hover{color:#FAFAFA;}\
details.acc{background:#18181B;border:1px solid rgba(255,255,255,0.09);border-radius:10px;padding:12px 16px;margin:14px 0;}\
details.acc summary{cursor:pointer;font-weight:600;font-size:14px;color:#FAFAFA;list-style:none;display:flex;align-items:center;justify-content:space-between;min-height:36px;}\
details.acc summary::-webkit-details-marker{display:none;}\
details.acc summary::after{content:'+';color:#94A3B8;font-size:16px;font-weight:500;}\
details.acc[open] summary::after{content:'-';}\
details.acc[open] summary{margin-bottom:12px;padding-bottom:8px;border-bottom:1px solid rgba(255,255,255,0.08);}\
.help-pop{position:relative;display:inline-flex;align-items:center;margin-left:6px;vertical-align:middle;}\
.help-q{width:20px;height:20px;min-height:20px;padding:0;border-radius:999px;background:#18181B;border:1px solid rgba(255,255,255,0.22);color:#CBD5E1;font-size:11px;font-weight:600;}\
.help-tip{display:none;position:absolute;left:0;top:26px;width:240px;max-width:72vw;padding:10px 12px;background:#111114;border:1px solid rgba(255,255,255,0.18);border-radius:8px;color:#E2E8F0;font-size:12px;line-height:1.45;z-index:35;text-align:left;}\
.help-pop:hover .help-tip,.help-pop.open .help-tip{display:block;}\
.pw-wrap{position:relative;display:flex;align-items:center;width:100%;}\
.pw-wrap input{padding-right:52px;}\
.pw-eye{position:absolute;right:6px;min-height:28px;height:28px;padding:0 8px;border-radius:6px;background:#18181B;border:1px solid rgba(255,255,255,0.14);color:#CBD5E1;font-size:11.5px;font-weight:600;cursor:pointer;}\
.pw-eye:hover{background:#27272A;color:#FAFAFA;}\
.cm-bg{display:none;position:fixed;inset:0;background:rgba(0,0,0,0.72);z-index:1200;align-items:center;justify-content:center;padding:16px;}\
.cm-bg.open{display:flex;}\
.cm-box{background:#111114;border:1px solid rgba(255,255,255,0.16);border-radius:16px;padding:24px;max-width:400px;width:100%;}\
.cm-box h3{margin:0 0 8px 0;color:#FAFAFA;font-size:16px;}\
.cm-box p{color:#CBD5E1;font-size:13.5px;margin:0 0 20px 0;line-height:1.5;}\
.cm-act{display:flex;justify-content:flex-end;gap:10px;}\
@media (max-width:768px){\
.app{grid-template-columns:minmax(0,1fr);}\
.mobile-bar{display:flex;}\
.sidebar{position:fixed;left:0;top:0;bottom:0;width:248px;z-index:50;transform:translateX(-100%);visibility:hidden;transition:transform 200ms ease,visibility 200ms ease;}\
.sidebar.open{transform:translateX(0);visibility:visible;}\
.main{padding:16px 12px;}\
#container{padding:16px;}\
.button-container{grid-template-columns:repeat(2,minmax(0,1fr));}\
td:first-child{width:38%;font-size:12.5px;text-align:left;padding-right:8px;}\
.help-tip{left:auto;right:0;}\
}\
@media (prefers-reduced-motion:reduce){*{transition:none!important;animation:none!important;}}\
</style>"

#define UI_SHELL_BODY_START "\
<canvas id='rfBg' aria-hidden='true'></canvas>\
<div class='drawer-bg' id='drawerBg'></div>\
<div class='app'>\
<aside class='sidebar' id='sbDrawer' aria-label='Navigation'>\
<div class='sb-brand'>\
<div class='sb-mark'><svg width='16' height='16' viewBox='0 0 24 24' fill='none' stroke='#FAFAFA' stroke-width='2'><path d='M5 12.55a11 11 0 0 1 14.08 0'/><path d='M1.42 9a16 16 0 0 1 21.16 0'/><path d='M8.53 16.11a6 6 0 0 1 6.95 0'/><circle cx='12' cy='20' r='1'/></svg></div>\
<div><div class='sb-title'>TeamESP 32</div><div class='sb-sub'>Wi-Fi Extender</div></div>\
</div>\
<nav class='sb-nav'>\
<a href='/' class='sb-link'>Overview</a>\
<a href='/setup' class='sb-link'>Quick Setup</a>\
<a href='/scan' class='sb-link'>WiFi Scan</a>\
<a href='/config' class='sb-link'>Configuration</a>\
<a href='/mappings' class='sb-link'>Port Mappings</a>\
<a href='/firewall' class='sb-link'>Firewall &amp; ACL</a>\
<a href='/vpn' class='sb-link'>VPN Tunnel</a>\
</nav>\
<div class='sb-foot'><span>192.168.4.1</span><span id='sbVer'>Admin</span></div>\
</aside>\
<div class='main-wrap'>\
<header class='mobile-bar'>\
<button type='button' class='menu-btn' id='menuBtn' aria-label='Open Menu' aria-expanded='false' aria-controls='sbDrawer'>Menu</button>\
<span id='mobTitle' style='font-weight:600;font-size:14px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;'>TeamESP 32</span>\
<a href='/' class='btn-secondary' style='min-height:40px;padding:6px 12px;font-size:12.5px;'>Home</a>\
</header>\
<main class='main'>\
<div id='container'>"

#define UI_SHELL_BODY_END "\
</div>\
</main>\
</div>\
</div>\
<div class='cm-bg' id='cmBg' role='dialog' aria-modal='true' aria-labelledby='cmT'>\
<div class='cm-box'><h3 id='cmT'>Confirm Action</h3><p id='cmP'></p>\
<div class='cm-act'><button type='button' class='btn-secondary' id='cmNo'>Cancel</button><button type='button' class='red-button' id='cmOk'>Confirm</button></div></div></div>\
<script>\
(function(){\
var p=location.pathname,mt=document.getElementById('mobTitle');\
document.querySelectorAll('.sb-link').forEach(function(a){if(a.getAttribute('href')===p){a.classList.add('active');if(mt&&p!=='/')mt.textContent=a.textContent;}});\
var sb=document.getElementById('sbDrawer'),bg=document.getElementById('drawerBg'),mb=document.getElementById('menuBtn');\
var cm=document.getElementById('cmBg'),cmP=document.getElementById('cmP'),cmOk=document.getElementById('cmOk'),cmNo=document.getElementById('cmNo'),cmFn=null,cmPrev=null;\
function closeCm(){if(cm)cm.classList.remove('open');cmFn=null;if(cmPrev)cmPrev.focus();}\
window.uiConfirm=function(msg,fn,title){if(!cm){if(fn)fn();return;}cmPrev=document.activeElement;document.getElementById('cmT').textContent=title||'Confirm Action';cmP.textContent=msg;cmFn=fn;cm.classList.add('open');cmNo.focus();};\
if(cmNo)cmNo.onclick=closeCm;\
if(cmOk)cmOk.onclick=function(){var f=cmFn;closeCm();if(f)f();};\
document.querySelectorAll('input[type=password]').forEach(function(inp){if(inp.parentElement&&inp.parentElement.classList.contains('pw-wrap'))return;var w=document.createElement('span');w.className='pw-wrap';inp.parentNode.insertBefore(w,inp);w.appendChild(inp);var b=document.createElement('button');b.type='button';b.className='pw-eye';b.setAttribute('aria-label','Show password');b.textContent='Show';b.onclick=function(){var s=inp.type==='password';inp.type=s?'text':'password';b.textContent=s?'Hide':'Show';};w.appendChild(b);});\
function isOpen(){return sb&&sb.classList.contains('open');}\
function closeD(){if(!isOpen())return;sb.classList.remove('open');bg.classList.remove('open');if(mb){mb.setAttribute('aria-expanded','false');mb.focus();}}\
function openD(){if(!sb)return;sb.classList.add('open');bg.classList.add('open');if(mb)mb.setAttribute('aria-expanded','true');var fl=sb.querySelector('.sb-link');if(fl)fl.focus();}\
if(mb)mb.onclick=function(){if(isOpen())closeD();else openD();};\
if(bg)bg.onclick=closeD;\
document.querySelectorAll('.help-q').forEach(function(q){q.setAttribute('aria-expanded','false');q.onclick=function(e){e.stopPropagation();var w=q.parentElement,o=w.classList.contains('open');document.querySelectorAll('.help-pop.open').forEach(function(x){x.classList.remove('open');var b=x.querySelector('.help-q');if(b)b.setAttribute('aria-expanded','false');});if(!o){w.classList.add('open');q.setAttribute('aria-expanded','true');}};});\
document.addEventListener('click',function(){document.querySelectorAll('.help-pop.open').forEach(function(x){x.classList.remove('open');var b=x.querySelector('.help-q');if(b)b.setAttribute('aria-expanded','false');});});\
document.addEventListener('keydown',function(e){\
if(e.key==='Escape'){closeCm();closeD();document.querySelectorAll('.help-pop.open').forEach(function(x){x.classList.remove('open');});}\
if(e.key==='Tab'&&cm&&cm.classList.contains('open')){if(e.shiftKey&&document.activeElement===cmNo){e.preventDefault();cmOk.focus();}else if(!e.shiftKey&&document.activeElement===cmOk){e.preventDefault();cmNo.focus();}return;}\
if(e.key==='Tab'&&isOpen()){var links=sb.querySelectorAll('a');if(links.length){var f=links[0],l=links[links.length-1];if(e.shiftKey&&document.activeElement===f){e.preventDefault();l.focus();}else if(!e.shiftKey&&document.activeElement===l){e.preventDefault();f.focus();}}}\
});\
if(window.matchMedia('(prefers-reduced-motion:reduce)').matches)return;\
var c=document.getElementById('rfBg');if(!c||!c.getContext)return;\
var x=c.getContext('2d'),w=0,h=0,t=0,raf=0;\
function rs(){w=c.width=innerWidth;h=c.height=innerHeight;}\
rs();addEventListener('resize',rs);\
function draw(){if(document.hidden){raf=0;return;}t+=0.012;x.clearRect(0,0,w,h);\
var cx=w*0.56,cy=h*0.44;\
for(var i=0;i<6;i++){var v=t*36+i*56;var r=v-Math.floor(v/336)*336;var al=Math.max(0,0.20*(1-r/336));\
x.beginPath();x.ellipse(cx,cy,r*1.35,r*0.52,-0.16,0,6.283);x.strokeStyle='rgba(255,255,255,'+al.toFixed(3)+')';x.lineWidth=1;x.stroke();}\
for(var j=0;j<10;j++){var a=t*0.32+j*0.628;var px=cx+Math.cos(a)*(120+j*14)*1.2;var py=cy+Math.sin(a)*(48+j*6);\
x.beginPath();x.arc(px,py,1.6,0,6.283);x.fillStyle='rgba(255,255,255,0.22)';x.fill();}\
raf=requestAnimationFrame(draw);}\
document.addEventListener('visibilitychange',function(){if(!document.hidden&&!raf)draw();});\
draw();\
})();\
</script>"

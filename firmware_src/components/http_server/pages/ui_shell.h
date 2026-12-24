#pragma once
/* Shared Minimal Black & White Desktop+Mobile UI Shell + 3D Wireless Backdrop */

#define UI_SHELL_CSS "\
<style>\
*{box-sizing:border-box;margin:0;padding:0;}\
html,body{min-height:100vh;background:#09090B;color:#FAFAFA;font-family:Inter,'Plus Jakarta Sans',-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;font-size:14px;line-height:1.5;font-variant-numeric:tabular-nums;-webkit-font-smoothing:antialiased;}\
#rfBg{position:fixed;inset:0;width:100vw;height:100vh;pointer-events:none;z-index:0;opacity:0.42;}\
.app{position:relative;z-index:1;display:grid;grid-template-columns:232px 1fr;min-height:100vh;}\
.sidebar{background:rgba(17,17,20,0.92);backdrop-filter:blur(12px);border-right:1px solid rgba(255,255,255,0.09);padding:24px 16px;display:flex;flex-direction:column;gap:20px;position:sticky;top:0;height:100vh;}\
.sb-brand{display:flex;align-items:center;gap:12px;padding:0 8px;}\
.sb-mark{width:32px;height:32px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.12);display:grid;place-items:center;flex-shrink:0;}\
.sb-title{font-size:14px;font-weight:600;letter-spacing:-0.02em;color:#FAFAFA;}\
.sb-sub{font-size:11.5px;color:#64748B;}\
.sb-nav{display:flex;flex-direction:column;gap:4px;}\
.sb-link{display:flex;align-items:center;gap:10px;min-height:40px;padding:8px 12px;border-radius:8px;color:#94A3B8;text-decoration:none;font-size:13.5px;font-weight:500;border:1px solid transparent;transition:background 200ms ease,color 200ms ease,border-color 200ms ease,transform 200ms ease;}\
.sb-link:hover{background:#18181B;color:#FAFAFA;}\
.sb-link.active{background:#18181B;color:#FAFAFA;border-color:rgba(255,255,255,0.12);}\
.sb-link:active{transform:scale(0.98);}\
.sb-foot{margin-top:auto;padding:12px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.08);font-size:12px;color:#94A3B8;}\
.main-wrap{min-width:0;display:flex;flex-direction:column;}\
.mobile-bar{display:none;align-items:center;justify-content:space-between;padding:12px 16px;background:rgba(17,17,20,0.92);backdrop-filter:blur(12px);border-bottom:1px solid rgba(255,255,255,0.09);position:sticky;top:0;z-index:20;}\
.menu-btn{min-width:40px;min-height:40px;padding:8px 12px;border-radius:8px;background:#18181B;border:1px solid rgba(255,255,255,0.12);color:#FAFAFA;font-size:13px;font-weight:600;cursor:pointer;display:inline-flex;align-items:center;gap:8px;}\
.drawer-bg{display:none;position:fixed;inset:0;background:rgba(0,0,0,0.65);z-index:40;}\
.drawer-bg.open{display:block;}\
.main{padding:24px;max-width:920px;width:100vw;margin:0 auto;}\
#container{background:rgba(17,17,20,0.92);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.10);border-radius:16px;padding:24px;box-shadow:none;}\
h1{color:#FAFAFA;font-size:20px;font-weight:600;letter-spacing:-0.02em;margin:0 0 8px 0;}\
h2{color:#FAFAFA;font-size:15px;font-weight:600;letter-spacing:-0.02em;margin:24px 0 12px 0;padding-bottom:8px;border-bottom:1px solid rgba(255,255,255,0.08);}\
h3{color:#94A3B8;font-size:13px;font-weight:600;margin:16px 0 8px 0;}\
table{width:100%;border-collapse:collapse;}\
td{padding:8px 6px;vertical-align:middle;border-bottom:1px solid rgba(255,255,255,0.06);}\
tr:last-child td{border-bottom:none;}\
td:first-child{color:#94A3B8;font-size:13px;padding-right:12px;width:36%;text-align:right;}\
.status-table,.info-box,.form-section,.rule-list,.table-wrap{background:#18181B;border:1px solid rgba(255,255,255,0.08);border-radius:8px;padding:16px;margin:12px 0;}\
.data-table{width:100%;border-collapse:collapse;margin:12px 0;background:#18181B;border-radius:8px;overflow:hidden;border:1px solid rgba(255,255,255,0.08);}\
.data-table thead{background:#111114;}\
.data-table th{padding:10px 8px;text-align:left;font-weight:600;color:#94A3B8;font-size:12px;border-bottom:1px solid rgba(255,255,255,0.08);}\
.data-table td{padding:10px 8px;font-size:13px;color:#FAFAFA;text-align:left;width:auto;}\
.data-table tbody tr:hover{background:rgba(255,255,255,0.03);}\
input[type=text],input[type=password],input[type=number],select,textarea{width:100%;background:#0D0D10;color:#FAFAFA;border:1px solid rgba(255,255,255,0.10);border-radius:8px;padding:8px 12px;min-height:40px;font-size:13.5px;font-variant-numeric:tabular-nums;transition:border-color 200ms ease;}\
input:focus-visible,select:focus-visible,textarea:focus-visible,button:focus-visible,a:focus-visible{outline:2px solid #3B82F6;outline-offset:2px;}\
input::placeholder,textarea::placeholder{color:#64748B;}\
select option{background:#111114;color:#FAFAFA;}\
input[type=checkbox]{-webkit-appearance:none;appearance:none;width:38px;height:22px;border:1px solid rgba(255,255,255,0.18);border-radius:999px;background:#18181B;cursor:pointer;vertical-align:middle;position:relative;flex-shrink:0;transition:background 200ms ease,border-color 200ms ease;}\
input[type=checkbox]::after{content:'';position:absolute;left:2px;top:2px;width:16px;height:16px;border-radius:50%;background:#94A3B8;transition:transform 200ms ease,background 200ms ease;}\
input[type=checkbox]:checked{background:#FAFAFA;border-color:#FAFAFA;}\
input[type=checkbox]:checked::after{transform:translateX(16px);background:#09090B;}\
input[type=radio]{-webkit-appearance:none;appearance:none;width:18px;height:18px;border:2px solid rgba(255,255,255,0.28);border-radius:50%;background:#0D0D10;cursor:pointer;vertical-align:middle;position:relative;}\
input[type=radio]:checked{background:#FAFAFA;border-color:#FAFAFA;}\
button,input[type=submit],.ok-button,.btn,a.btn,a.button{background:#FAFAFA;color:#09090B;font-weight:600;font-size:13.5px;border:1px solid #FAFAFA;border-radius:8px;min-height:40px;padding:8px 16px;cursor:pointer;display:inline-flex;align-items:center;justify-content:center;gap:8px;text-decoration:none;transition:background 200ms ease,transform 200ms ease;}\
button:hover,input[type=submit]:hover,.ok-button:hover,.btn:hover,a.btn:hover{background:#E4E4E7;border-color:#E4E4E7;}\
button:active,input[type=submit]:active,.ok-button:active,.btn:active{transform:scale(0.98);}\
.red-button{background:rgba(239,68,68,0.14);color:#F87171;border:1px solid rgba(239,68,68,0.35);border-radius:8px;min-height:40px;padding:8px 16px;font-weight:600;cursor:pointer;text-decoration:none;display:inline-flex;align-items:center;justify-content:center;transition:background 200ms ease,transform 200ms ease;}\
.red-button:hover{background:rgba(239,68,68,0.24);}\
.btn-secondary,.secondary,a.nav-link,.nav-button{background:#18181B;color:#FAFAFA;border:1px solid rgba(255,255,255,0.12);border-radius:8px;min-height:40px;padding:8px 16px;font-weight:600;font-size:13.5px;text-decoration:none;display:inline-flex;align-items:center;justify-content:center;gap:8px;cursor:pointer;transition:background 200ms ease,border-color 200ms ease,transform 200ms ease;}\
.btn-secondary:hover,.secondary:hover,a.nav-link:hover,.nav-button:hover{background:#27272A;border-color:rgba(255,255,255,0.20);}\
.button-container{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin:20px 0 8px 0;}\
.nav-button{min-height:44px;width:auto;}\
small{display:block;color:#64748B;font-size:12.5px;margin-top:4px;line-height:1.4;}\
a{color:#94A3B8;text-decoration:none;transition:color 200ms ease;}\
a:hover{color:#FAFAFA;}\
details.acc{background:#18181B;border:1px solid rgba(255,255,255,0.08);border-radius:8px;padding:12px 16px;margin:12px 0;}\
details.acc summary{cursor:pointer;font-weight:600;font-size:13.5px;color:#FAFAFA;list-style:none;display:flex;align-items:center;justify-content:space-between;min-height:28px;}\
details.acc summary::-webkit-details-marker{display:none;}\
.help-pop{position:relative;display:inline-block;margin-left:6px;}\
.help-q{width:20px;height:20px;min-height:20px;padding:0;border-radius:999px;background:#18181B;border:1px solid rgba(255,255,255,0.16);color:#94A3B8;font-size:11px;font-weight:600;}\
.help-tip{display:none;position:absolute;left:0;top:26px;width:240px;padding:10px 12px;background:#111114;border:1px solid rgba(255,255,255,0.14);border-radius:8px;color:#CBD5E1;font-size:12px;line-height:1.45;z-index:30;text-align:left;}\
.help-pop.open .help-tip{display:block;}\
@media (max-width:768px){\
.app{grid-template-columns:1fr;}\
.mobile-bar{display:flex;}\
.sidebar{position:fixed;left:0;top:0;bottom:0;width:248px;z-index:50;transform:translateX(-100%);transition:transform 200ms ease;}\
.sidebar.open{transform:translateX(0);}\
.main{padding:16px 12px;}\
#container{padding:16px;}\
.button-container{grid-template-columns:repeat(2,minmax(0,1fr));}\
td:first-child{width:42%;font-size:12px;}\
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
<div class='sb-foot'>Minimal 8pt UI · Monochrome RF</div>\
</aside>\
<div class='main-wrap'>\
<header class='mobile-bar'>\
<button type='button' class='menu-btn' id='menuBtn' aria-label='Open Menu'>Menu</button>\
<span style='font-weight:600;font-size:14px;'>TeamESP 32</span>\
<a href='/config' class='btn-secondary' style='min-height:36px;padding:6px 10px;font-size:12px;'>Config</a>\
</header>\
<main class='main'>\
<div id='container'>"

#define UI_SHELL_BODY_END "\
</div>\
</main>\
</div>\
</div>\
<script>\
(function(){\
var p=location.pathname;\
document.querySelectorAll('.sb-link').forEach(function(a){if(a.getAttribute('href')===p)a.classList.add('active');});\
var sb=document.getElementById('sbDrawer'),bg=document.getElementById('drawerBg'),mb=document.getElementById('menuBtn');\
function closeD(){if(sb)sb.classList.remove('open');if(bg)bg.classList.remove('open');}\
if(mb)mb.onclick=function(){sb.classList.toggle('open');bg.classList.toggle('open');};\
if(bg)bg.onclick=closeD;\
document.addEventListener('keydown',function(e){if(e.key==='Escape')closeD();});\
if(window.matchMedia('(prefers-reduced-motion:reduce)').matches)return;\
var c=document.getElementById('rfBg');if(!c||!c.getContext)return;\
var x=c.getContext('2d'),w=0,h=0,t=0;\
function rs(){w=c.width=innerWidth;h=c.height=innerHeight;}\
rs();addEventListener('resize',rs);\
function draw(){t+=0.014;x.clearRect(0,0,w,h);\
var cx=w*0.56,cy=h*0.44;\
for(var i=0;i<6;i++){var v=t*36+i*56;var r=v-Math.floor(v/336)*336;var al=Math.max(0,0.22*(1-r/336));\
x.beginPath();x.ellipse(cx,cy,r*1.35,r*0.52,-0.16,0,6.283);x.strokeStyle='rgba(255,255,255,'+al.toFixed(3)+')';x.lineWidth=1;x.stroke();}\
for(var j=0;j<10;j++){var a=t*0.35+j*0.628;var px=cx+Math.cos(a)*(120+j*14)*1.2;var py=cy+Math.sin(a)*(48+j*6);\
x.beginPath();x.arc(px,py,1.6,0,6.283);x.fillStyle='rgba(255,255,255,0.22)';x.fill();}\
requestAnimationFrame(draw);}draw();\
})();\
</script>"

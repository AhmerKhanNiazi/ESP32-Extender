/* VPN page templates */
#include "ui_shell.h"
#define VPN_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>WireGuard VPN</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "\
<body>" UI_SHELL_BODY_START "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;'><h1 style='margin:0;'>WireGuard VPN</h1>"

#define VPN_CHUNK_MID "\
</div>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('vpn_enabled=') !== -1 || qs.indexOf('vpn_privkey=') !== -1) {\
var c=document.getElementById('container');if(c){c.textContent='';c.style.maxWidth='440px';c.style.margin='48px auto';c.style.textAlign='center';var h=document.createElement('h1');h.textContent='Applying VPN';var p=document.createElement('p');p.style.margin='16px 0';p.style.color='#94A3B8';p.textContent='Device is rebooting. Waiting for reconnect...';c.appendChild(h);c.appendChild(p);}\
setTimeout(function(){var pt=setInterval(function(){fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(pt);location.href='/';}}).catch(function(){});},1200);},2500);\
}\
</script>"

/* Import section - paste a standard WireGuard .conf */
#define VPN_CHUNK_IMPORT "\
<h2>Import Config</h2>\
<p style='color:#94A3B8; font-size:0.85rem; margin-bottom:0.5rem;'>Paste a WireGuard .conf. The fields below are filled and the device reboots.</p>\
<textarea id='wgconf' rows='9' placeholder='[Interface]&#10;PrivateKey = ...&#10;Address = 10.2.0.2/32&#10;DNS = 10.2.0.1&#10;&#10;[Peer]&#10;PublicKey = ...&#10;Endpoint = host:51820&#10;AllowedIPs = 0.0.0.0/0'></textarea>\
<button type='button' class='ok-button' onclick='importWg()'>Import &amp; Reboot</button>\
<div id='wgmsg' style='margin-top:0.5rem; font-size:0.9rem;'></div>\
<script>\
function importWg(){\
var t=document.getElementById('wgconf').value;\
var m=document.getElementById('wgmsg');\
if(!t.trim()){m.style.color='#F87171';m.textContent='Paste a config first.';return;}\
m.style.color='#94A3B8';m.textContent='Importing...';\
fetch('/api/vpn-import',{method:'POST',body:t}).then(function(r){if(r.status===403)throw new Error('Session expired');return r.json();}).then(function(d){\
if(d.ok){m.style.color='#4ADE80';m.textContent=d.msg+' Waiting for reconnect...';setTimeout(function(){var pt=setInterval(function(){fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(pt);location.href='/';}}).catch(function(){});},1200);},2500);}\
else{m.style.color='#F87171';m.textContent=d.msg||'Import failed';}\
}).catch(function(e){m.style.color='#F87171';m.textContent=(e&&e.message==='Session expired')?'Session expired - sign in again at /':'Request failed';});\
}\
</script>"

/* VPN form - static wrapper (no format strings) */
#define VPN_CHUNK_FORM_OPEN "\
<h2>Configuration</h2>\
<form action='/vpn' method='POST'>\
<table>"

#define VPN_CHUNK_FORM_CLOSE "\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>"

/* Page footer - emitted after the import section */
#define VPN_CHUNK_PAGE_END "<div style='margin-top:24px;text-align:center;'><a href='/' class='btn-secondary' style='padding:8px 20px;display:inline-flex;align-items:center;text-decoration:none;'>Back to Overview</a></div>" UI_SHELL_BODY_END "\
</body>\
</html>"


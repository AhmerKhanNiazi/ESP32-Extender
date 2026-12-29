/* Index page templates */
#include "router_config.h"
#include "ui_shell.h"

#if CONFIG_ETH_UPLINK
#define INDEX_TITLE "TeamESP 32 Extender (LAN)"
#else
#define INDEX_TITLE "TeamESP 32 Extender"
#endif

/* Index Page - Chunked for streaming */
#define INDEX_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>" INDEX_TITLE "</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "\
<body>" UI_SHELL_BODY_START "\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px;'>\
<div>\
<h1 style='margin: 0;'>" INDEX_TITLE "</h1>\
<p style='color:#94A3B8;font-size:13px;margin:2px 0 0 0;'>Real-time Wi-Fi Extender &amp; NAT Gateway</p>\
</div>"
/* Logout button streamed here */

#define INDEX_CHUNK_STATUS_OPEN "\
</div>\
<h2>System Status</h2>\
<div class='status-table'>\
<table>"
/* Status rows streamed here */

#define INDEX_CHUNK_STATUS_CLOSE "\
</table>\
</div>\
<h2>Security &amp; Attack Monitor</h2>\
<div class='status-table'>\
<table>\
<tr><td>OTA Signature:</td><td id='secOta'>ECDSA P-256 Active</td></tr>\
<tr><td>Tamper Blocked:</td><td id='secTamper'>0</td></tr>\
<tr><td>Login Rate Limit:</td><td id='secLogin'>Ready (0/3 fails)</td></tr>\
<tr><td>Wi-Fi Auth Guard:</td><td id='secWifi'>0 fails &middot; 0 banned</td></tr>\
<tr id='canaryRow' style='display:none;'><td>Canary Health Check:</td><td id='secCanary' style='color:#FBBF24;'>Running...</td></tr>\
</table>\
</div>\
<div id='secLogWrap' style='display:none;'>\
<h3>Recent Security Events</h3>\
<div class='table-scroll'><table class='data-table'><thead><tr><th>Uptime</th><th>Event</th><th>Details</th></tr></thead><tbody id='secLogBody'></tbody></table></div>\
</div>"

#if !CONFIG_ETH_UPLINK
#define INDEX_CHUNK_BUTTONS "\
<div class='button-container'>\
<a href='/setup' class='nav-button'>Quick Setup</a>\
<a href='/scan' class='nav-button'>WiFi Scan</a>\
<a href='/config' class='nav-button'>Configuration</a>\
<a href='/mappings' class='nav-button'>Port Mappings</a>\
<a href='/firewall' class='nav-button'>Firewall &amp; ACL</a>\
<a href='/vpn' class='nav-button'>VPN Tunnel</a>\
</div>"
#else
#define INDEX_CHUNK_BUTTONS "\
<div class='button-container'>\
<a href='/config' class='nav-button'>Configuration</a>\
<a href='/mappings' class='nav-button'>Port Mappings</a>\
<a href='/firewall' class='nav-button'>Firewall &amp; ACL</a>\
<a href='/vpn' class='nav-button'>VPN Tunnel</a>\
</div>"
#endif
/* Auth UI streamed here */

#define INDEX_CHUNK_TAIL "\
<div style='margin-top: 24px; padding-top: 16px; border-top: 1px solid rgba(255, 255, 255, 0.08); text-align: center;'>\
<span id='liveFooter' style='color: #94A3B8; font-size: 12px; font-family: monospace;'>v%s | Build: %s %s | ESP-IDF: "\
IDF_VER\
" | <a href='https://github.com/AhmerKhanNiazi/ESP32-Extender' target='_blank' rel='noopener' style='color: #CBD5E1; text-decoration: none;'>Source</a></span>\
<script>(function(){var lk=0;function uL(){var e=document.getElementById('secLogin'),er=document.querySelector('.error-msg,.login-err');if(lk>0){var m='LOCKED ('+lk+'s remaining)';if(e)e.textContent=m;if(er&&er.textContent.indexOf('locked')!==-1)er.textContent='ERROR: 3 failed attempts. Account locked for '+lk+' s.';lk--;}}function p(){fetch('/api/status',{cache:'no-store'}).then(function(r){return r.ok?r.json():null;}).then(function(d){if(!d||!d.ok)return;var rs=document.querySelectorAll('.status-table tr');rs.forEach(function(tr){var k=tr.cells[0]?tr.cells[0].textContent:'';if(k.indexOf('Uplink:')===0&&tr.cells[1]){tr.cells[1].textContent='';var s=document.createElement('strong');s.textContent=d.uplink_connected?('Connected ('+d.rssi+' dBm)'):'Disconnected';tr.cells[1].appendChild(s);}if(k.indexOf('AP Clients:')===0&&tr.cells[1]){tr.cells[1].textContent=d.clients;}});var o=document.getElementById('secOta');if(o)o.textContent='ECDSA P-256 · '+(d.ota_partition||'ota')+' ('+(d.ota_state||'valid')+')';var t=document.getElementById('secTamper');if(t)t.textContent=(d.ota_sig_rejects||0)+' blocked';var cr=document.getElementById('canaryRow'),sc=document.getElementById('secCanary');if(cr&&sc){if(d.ota_canary_rem_s>0){cr.style.display='';sc.textContent='Verifying ('+d.ota_canary_rem_s+'s left)';}else{cr.style.display='none';}}lk=d.login_lock_s||0;var l=document.getElementById('secLogin');if(l)l.textContent=(lk>0)?('LOCKED ('+lk+'s remaining)'):('Active ('+(d.login_fails||0)+'/3 fails · '+(d.login_lockouts||0)+' locks)');var w=document.getElementById('secWifi');if(w)w.textContent=(d.wifi_auth_fails||0)+' fails · '+(d.wifi_active_bans||0)+' banned ('+(d.wifi_total_bans||0)+' total)';var slw=document.getElementById('secLogWrap'),slb=document.getElementById('secLogBody');if(slw&&slb&&Array.isArray(d.sec_events)&&d.sec_events.length){slw.style.display='';slb.textContent='';d.sec_events.forEach(function(ev){var tr=document.createElement('tr');[ev.t+'s',ev.type,ev.detail].forEach(function(v){var td=document.createElement('td');td.textContent=v;tr.appendChild(td);});slb.appendChild(tr);});}}).catch(function(){});}p();setInterval(p,4000);setInterval(uL,1000);})();</script>\
</div>"


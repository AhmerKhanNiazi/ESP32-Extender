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
<p style='color:#64748B;font-size:13px;margin:2px 0 0 0;'>Real-time Wi-Fi Extender &amp; NAT Gateway</p>\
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
<span id='liveFooter' style='color: #64748B; font-size: 12px; font-family: monospace;'>v%s | Build: %s %s | ESP-IDF: "\
IDF_VER\
" | <a href='https://github.com/AhmerKhanNiazi/ESP32-Extender' target='_blank' rel='noopener' style='color: #94A3B8; text-decoration: none;'>Source</a></span>\
<script>(function(){function p(){fetch('/api/status',{cache:'no-store'}).then(function(r){return r.ok?r.json():null;}).then(function(d){if(!d||!d.ok)return;var rows=document.querySelectorAll('.status-table tr');rows.forEach(function(tr){var k=tr.cells[0]?tr.cells[0].textContent:'';if(k.indexOf('Uplink:')===0&&tr.cells[1]){tr.cells[1].innerHTML=d.uplink_connected?('<strong>Connected ('+d.rssi+' dBm)</strong>'):'<strong>Disconnected</strong>';}if(k.indexOf('AP Clients:')===0&&tr.cells[1]){tr.cells[1].textContent=d.clients;}});}).catch(function(){});}setInterval(p,5000);})();</script>\
</div>" UI_SHELL_BODY_END "\
</body>\
</html>"


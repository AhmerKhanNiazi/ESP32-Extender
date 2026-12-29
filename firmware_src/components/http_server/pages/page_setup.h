/* Getting Started page templates */
#include "router_config.h"
#include "ui_shell.h"

#if !CONFIG_ETH_UPLINK
/* Getting Started Page */
#define SETUP_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Quick Setup</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "\
<body>" UI_SHELL_BODY_START "\
<h1>Quick Setup</h1>\
<p style='color:#94A3B8;font-size:13px;margin-bottom:16px;'>Connect to an uplink Wi-Fi network and configure your hotspot.</p>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('ap_ssid=') !== -1 || (qs.indexOf('ssid=') !== -1 && qs.indexOf('password=') !== -1)) {\
var c=document.getElementById('container');if(c){c.textContent='';c.style.maxWidth='440px';c.style.margin='48px auto';c.style.textAlign='center';var h=document.createElement('h1');h.textContent='Applying Setup';var p=document.createElement('p');p.style.margin='16px 0';p.style.color='#94A3B8';p.textContent='Device is rebooting. Waiting for reconnect...';c.appendChild(h);c.appendChild(p);}\
setTimeout(function(){ var pt=setInterval(function(){ fetch('/api/status',{cache:'no-store'}).then(function(r){ if(r.ok){ clearInterval(pt); location.href='/'; } }).catch(function(){}); }, 1200); }, 2500);\
}\
</script>"

/* Setup form - uses: safe_ap_ssid, safe_ssid, sta_open checked */
#define SETUP_CHUNK_FORM "\
<form action='/setup' method='POST'>\
<h2>Access Point</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ap_ssid' value='%s' placeholder='Hotspot name'/></td></tr>\
<tr><td>Password</td><td><input type='password' name='ap_password' placeholder='unchanged'/></td></tr>\
</table>\
<h2>Uplink (Internet)</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ssid' value='%s' placeholder='WiFi network'/></td></tr>\
<tr><td>Password</td><td><input type='password' id='sta_pw' name='password' placeholder='unchanged' oninput=\"document.getElementById('sta_op').checked=false;\"/></td></tr>\
<tr><td></td><td><input type='checkbox' id='sta_op' name='sta_open' value='1' %s onchange=\"if(this.checked)document.getElementById('sta_pw').value='';\"> <span style='color:#94A3B8;font-size:0.85rem;'>Open network (no password)</span></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>\
<div style='margin-top: 24px; display: flex; gap: 12px; justify-content: center;'>\
<a href='/scan' class='nav-link' style='padding: 8px 16px; display: inline-flex; align-items: center;'>WiFi Scan</a>\
<a href='/' class='nav-link' style='padding: 8px 16px; display: inline-flex; align-items: center;'>Overview</a>\
</div>"
#endif /* !CONFIG_ETH_UPLINK */

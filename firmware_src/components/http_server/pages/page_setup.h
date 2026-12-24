/* Getting Started page templates */
#include "router_config.h"

#if !CONFIG_ETH_UPLINK
/* Getting Started Page */
#define SETUP_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Getting Started</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif; background: linear-gradient(135deg, #05070A 0%, #0E131B 100%); color: #e0e0e0; padding: 1rem; min-height: 100vh; line-height: 1.6; }\
h1 { font-size: 1.5rem; font-weight: 600; color: #3B82F6; margin-bottom: 1rem; text-shadow: none; }\
h2 { font-size: 1.15rem; font-weight: 500; color: #3B82F6; margin: 1.5rem 0 0.75rem 0; padding-bottom: 0.5rem; border-bottom: 1px solid rgba(255,255,255,0.10); }\
#container { max-width: 500px; margin: 0 auto; padding: 1.5rem; background: rgba(14, 19, 27, 0.92); border-radius: 16px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4); backdrop-filter: blur(10px); }\
table { width: 100%; border-collapse: collapse; }\
td { padding: 0.5rem 0; vertical-align: top; }\
td:first-child { color: #888; font-size: 0.9rem; padding-right: 0.75rem; width: 35%; text-align: right; }\
input[type='text'], input[type='password'] { width: 100%; background: rgba(21, 28, 39, 0.72); border: 1px solid rgba(255,255,255,0.10); border-radius: 8px; color: #e0e0e0; padding: 0.75rem; font-size: 0.95rem; }\
input[type='text']:focus, input[type='password']:focus { outline: none; border-color: #3B82F6; box-shadow: 0 0 0 3px rgba(59,130,246,0.12); background: rgba(22, 33, 62, 0.8); }\
input::placeholder { color: #666; }\
input[type='checkbox'] { -webkit-appearance: none; -moz-appearance: none; appearance: none; width: 18px; height: 18px; border: 2px solid rgba(56, 189, 248, 0.3); border-radius: 4px; background: rgba(21, 28, 39, 0.72); cursor: pointer; vertical-align: middle; position: relative; flex-shrink: 0; }\
input[type='checkbox']:checked { background: #3B82F6; border-color: #3B82F6; }\
input[type='checkbox']:checked::after { content: ''; position: absolute; left: 4px; top: 1px; width: 6px; height: 10px; border: solid #05070A; border-width: 0 2px 2px 0; transform: rotate(45deg); }\
input[type='checkbox']:focus { outline: none; border-color: #3B82F6; box-shadow: 0 0 0 3px rgba(59,130,246,0.12); }\
.ok-button { border: none; border-radius: 8px; padding: 0.75rem 1.5rem; font-size: 0.95rem; font-weight: 600; cursor: pointer; width: 100%; margin-top: 0.5rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4); }\
.nav-link { display: inline-block; padding: 0.6rem 1.5rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.9rem; font-weight: 600; margin-right: 0.5rem; }\
@media (max-width: 600px) { body { padding: 0.5rem; } #container { padding: 1rem; } h1 { font-size: 1.25rem; } h2 { font-size: 1rem; } td:first-child { font-size: 0.8rem; width: 40%; } input[type='text'], input[type='password'] { font-size: 0.9rem; padding: 0.65rem; } .ok-button { font-size: 0.9rem; padding: 0.65rem 1.25rem; } }\
\\
body{background:#09090B;color:#FAFAFA;font-family:Inter,'Plus Jakarta Sans',-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;font-size:14px;line-height:1.5;font-variant-numeric:tabular-nums;padding:24px 16px;}\
h1{color:#FAFAFA;font-size:1.4rem;font-weight:600;letter-spacing:-0.02em;text-shadow:none;margin-bottom:8px;}\
h2{color:#FAFAFA;font-size:1.05rem;font-weight:600;letter-spacing:-0.02em;margin:24px 0 12px 0;}\
h3{color:#64748B;font-size:0.85rem;font-weight:600;letter-spacing:-0.01em;}\
#container,.card,.section{background:#111114;border:1px solid rgba(255,255,255,0.10);border-radius:16px;padding:24px;box-shadow:none;}\
.status-table,.info-box,.form-section,.rule-list,.table-wrap{background:#18181B;border:1px solid rgba(255,255,255,0.08);border-radius:8px;padding:16px;}\
.status-table td:first-child{color:#64748B;font-weight:500;}\
.status-table td{border-bottom:1px solid rgba(255,255,255,0.08);padding:10px 8px;}\
input[type=text],input[type=password],input[type=number],select,textarea{background:#0D0D10;color:#FAFAFA;border:1px solid rgba(255,255,255,0.10);border-radius:8px;padding:8px 12px;min-height:40px;font-variant-numeric:tabular-nums;transition:border-color 200ms ease;}\
input:focus,select:focus,textarea:focus{outline:2px solid #3B82F6;outline-offset:2px;border-color:#3B82F6;box-shadow:none;}\
button,input[type=submit],.ok-button,.btn,a.btn,a.button{background:#FAFAFA;color:#09090B;font-weight:600;border:1px solid #FAFAFA;border-radius:8px;box-shadow:none;min-height:40px;padding:8px 16px;transition:background 200ms ease,transform 200ms ease;}\
button:hover,input[type=submit]:hover,.ok-button:hover,.btn:hover,a.btn:hover{background:#E4E4E7;border-color:#E4E4E7;transform:none;}\
button:active,input[type=submit]:active,.ok-button:active,.btn:active{transform:scale(0.98);}\
.red-button{background:rgba(239,68,68,0.14);color:#F87171;border:1px solid rgba(239,68,68,0.35);border-radius:8px;box-shadow:none;min-height:40px;transition:background 200ms ease,transform 200ms ease;}\
.red-button:hover{background:rgba(239,68,68,0.24);}\
.red-button:active{transform:scale(0.98);}\
.btn-secondary,.secondary,a.nav-link{background:#18181B;color:#FAFAFA;border:1px solid rgba(255,255,255,0.12);border-radius:8px;min-height:40px;transition:background 200ms ease,transform 200ms ease;}\
.btn-secondary:hover,.secondary:hover,a.nav-link:hover{background:#27272A;}\
a{color:#94A3B8;text-decoration:none;transition:color 200ms ease;}\
a:hover{color:#FAFAFA;}\
</style>\
<body>\
<div id='container'>\
<div style='display: flex; align-items: center; margin-bottom: 0.5rem;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>Getting Started</h1>\
</div>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('ap_ssid=') !== -1 || (qs.indexOf('ssid=') !== -1 && qs.indexOf('password=') !== -1)) {\
document.getElementById('container').style.display = 'none';\
document.body.innerHTML ='<div id=\"container\"><h1>Getting Started</h1><p style=\"text-align:center; margin: 2rem 0; color: #3B82F6;\">Settings saved! Rebooting...</p></div>';\
setTimeout(\"location.href = '/'\", 10000);\
}\
</script>"

/* Setup form - uses: safe_ap_ssid, safe_ssid, sta_open checked */
#define SETUP_CHUNK_FORM "\
<form action='/setup' method='GET'>\
<h2>Access Point</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ap_ssid' value='%s' placeholder='Hotspot name'/></td></tr>\
<tr><td>Password</td><td><input type='password' name='ap_password' placeholder='unchanged'/></td></tr>\
</table>\
<h2>Uplink (Internet)</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ssid' value='%s' placeholder='WiFi network'/></td></tr>\
<tr><td>Password</td><td><input type='password' id='sta_pw' name='password' placeholder='unchanged' oninput=\"document.getElementById('sta_op').checked=false;\"/></td></tr>\
<tr><td></td><td><input type='checkbox' id='sta_op' name='sta_open' value='1' %s onchange=\"if(this.checked)document.getElementById('sta_pw').value='';\"> <span style='color:#888;font-size:0.85rem;'>Open network (no password)</span></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>\
<div style='margin-top: 1.5rem; text-align: center;'>\
<a href='/scan' class='nav-link'>📡 WiFi Scan</a>\
<a href='/' class='nav-link'>🏠 Home</a>\
</div>\
</div>\
</body>\
</html>"
#endif /* !CONFIG_ETH_UPLINK */

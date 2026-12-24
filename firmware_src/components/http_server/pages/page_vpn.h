/* VPN page templates */
/* VPN Page - Chunked for streaming */
#define VPN_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>WireGuard VPN</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif; background: linear-gradient(135deg, #05070A 0%, #0E131B 100%); color: #e0e0e0; padding: 1rem; min-height: 100vh; line-height: 1.6; }\
h1 { font-size: 1.5rem; font-weight: 600; color: #38BDF8; margin-bottom: 1rem; text-shadow: none; }\
h2 { font-size: 1.15rem; font-weight: 500; color: #38BDF8; margin: 1.5rem 0 0.75rem 0; padding-bottom: 0.5rem; border-bottom: 1px solid rgba(56, 189, 248, 0.2); }\
#container { max-width: 500px; margin: 0 auto; padding: 1.5rem; background: rgba(14, 19, 27, 0.92); border-radius: 16px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4); backdrop-filter: blur(10px); }\
table { width: 100%; border-collapse: collapse; }\
td { padding: 0.5rem 0; vertical-align: top; }\
td:first-child { color: #888; font-size: 0.9rem; padding-right: 0.75rem; width: 35%; text-align: right; }\
input[type='text'], input[type='number'], input[type='password'] { width: 100%; background: rgba(21, 28, 39, 0.72); border: 1px solid rgba(56, 189, 248, 0.2); border-radius: 8px; color: #e0e0e0; padding: 0.75rem; font-size: 0.95rem; }\
input[type='text']:focus, input[type='number']:focus, input[type='password']:focus, select:focus { outline: none; border-color: #38BDF8; box-shadow: 0 0 0 3px rgba(56, 189, 248, 0.1); background: rgba(22, 33, 62, 0.8); }\
input::placeholder { color: #666; }\
textarea { width: 100%; background: rgba(21, 28, 39, 0.72); border: 1px solid rgba(56, 189, 248, 0.2); border-radius: 8px; color: #e0e0e0; padding: 0.75rem; font-size: 0.85rem; font-family: monospace; resize: vertical; }\
textarea:focus { outline: none; border-color: #38BDF8; box-shadow: 0 0 0 3px rgba(56, 189, 248, 0.1); }\
textarea::placeholder { color: #666; }\
select { width: 100%; background: rgba(21, 28, 39, 0.72); border: 1px solid rgba(56, 189, 248, 0.2); border-radius: 8px; color: #e0e0e0; padding: 0.75rem; font-size: 0.95rem; cursor: pointer; -webkit-appearance: none; -moz-appearance: none; appearance: none; background-image: url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='8'%3E%3Cpath d='M1 1l5 5 5-5' stroke='%2300d9ff' stroke-width='1.5' fill='none'/%3E%3C/svg%3E\"); background-repeat: no-repeat; background-position: right 0.75rem center; padding-right: 2rem; }\
select option { background: #0E131B; color: #e0e0e0; }\
.ok-button { border: none; border-radius: 8px; padding: 0.75rem 1.5rem; font-size: 0.95rem; font-weight: 600; cursor: pointer; width: 100%; margin-top: 0.5rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4); }\
.status-table { background: rgba(21, 28, 39, 0.72); border-radius: 12px; padding: 1rem; margin: 1rem 0; border: 1px solid rgba(56, 189, 248, 0.1); }\
.status-table table { width: 100%; }\
.status-table td { padding: 0.75rem 0.5rem; font-size: 0.95rem; border-bottom: 1px solid rgba(255, 255, 255, 0.05); }\
.status-table tr:last-child td { border-bottom: none; }\
.status-table td:first-child { color: #888; text-align: right; padding-right: 1rem; width: 45%; font-size: 0.9rem; }\
.status-table td:last-child { color: #e0e0e0; font-weight: 500; }\
small { display: block; color: #888; font-size: 0.85rem; margin-top: 0.5rem; line-height: 1.4; }\
@media (max-width: 600px) { body { padding: 0.5rem; } #container { padding: 1rem; } h1 { font-size: 1.25rem; } h2 { font-size: 1rem; } td:first-child { font-size: 0.8rem; width: 40%; } input[type='text'], input[type='number'], input[type='password'], select { font-size: 0.9rem; padding: 0.65rem; } .ok-button { font-size: 0.9rem; padding: 0.65rem 1.25rem; } }\
\
body{background:#05070A;background-image:radial-gradient(ellipse 80vh 45vh at 50vw 0vh,rgba(56,189,248,0.14),transparent);color:#F1F5F9;font-family:Inter,-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;font-variant-numeric:tabular-nums;}\
h1{color:#F8FAFC;font-size:1.55rem;font-weight:700;letter-spacing:-0.025em;text-shadow:none;}\
h2{color:#E2E8F0;font-weight:600;letter-spacing:-0.015em;}\
#container,.card,.section{background:rgba(14,19,27,0.92);border:1px solid rgba(255,255,255,0.08);border-radius:16px;box-shadow:0 20px 48px rgba(0,0,0,0.48);backdrop-filter:blur(16px);}\
.status-table,.info-box,.form-section,.rule-list,.table-wrap{background:rgba(21,28,39,0.72);border:1px solid rgba(255,255,255,0.07);border-radius:12px;}\
.status-table td:first-child{color:#94A3B8;}\
.status-table td{border-bottom:1px solid rgba(255,255,255,0.06);}\
input[type=text],input[type=password],input[type=number],select,textarea{background:#090D13;color:#F1F5F9;border:1px solid rgba(255,255,255,0.10);border-radius:10px;padding:0.62rem 0.85rem;font-variant-numeric:tabular-nums;}\
input:focus,select:focus,textarea:focus{outline:2px solid #38BDF8;outline-offset:1px;border-color:#38BDF8;}\
button,input[type=submit],.btn,a.btn,a.button{background:#38BDF8;color:#05070A;font-weight:600;border:none;border-radius:9999px;box-shadow:none;letter-spacing:-0.01em;transition:background 140ms ease,transform 80ms ease;}\
button:hover,input[type=submit]:hover,.btn:hover,a.btn:hover{background:#0EA5E9;transform:translateY(-1px);}\
.btn-secondary,.secondary,a.nav-link{background:#151C27;color:#E2E8F0;border:1px solid rgba(255,255,255,0.12);border-radius:9999px;}\
a{color:#38BDF8;text-decoration:none;}\
a:hover{color:#7DD3FC;}\
</style>\
<body>\
<div id='container'>\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;'>\
<div style='display: flex; align-items: center;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>WireGuard VPN</h1>\
</div>"

#define VPN_CHUNK_MID "\
</div>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('vpn_enabled=') !== -1 || qs.indexOf('vpn_privkey=') !== -1) {\
document.getElementById('container').style.display = 'none';\
document.body.innerHTML ='<div id=\"container\"><h1>WireGuard VPN</h1><p style=\"text-align:center; margin: 2rem 0; color: #38BDF8;\">Settings saved! Rebooting...</p></div>';\
setTimeout(\"location.href = '/'\", 10000);\
}\
</script>"

/* Import section - paste a standard WireGuard .conf */
#define VPN_CHUNK_IMPORT "\
<h2>Import Config</h2>\
<p style='color:#888; font-size:0.85rem; margin-bottom:0.5rem;'>Paste a WireGuard .conf. The fields below are filled and the device reboots.</p>\
<textarea id='wgconf' rows='9' placeholder='[Interface]&#10;PrivateKey = ...&#10;Address = 10.2.0.2/32&#10;DNS = 10.2.0.1&#10;&#10;[Peer]&#10;PublicKey = ...&#10;Endpoint = host:51820&#10;AllowedIPs = 0.0.0.0/0'></textarea>\
<button type='button' class='ok-button' onclick='importWg()'>Import &amp; Reboot</button>\
<div id='wgmsg' style='margin-top:0.5rem; font-size:0.9rem;'></div>\
<script>\
function importWg(){\
var t=document.getElementById('wgconf').value;\
var m=document.getElementById('wgmsg');\
if(!t.trim()){m.style.color='#ff5252';m.textContent='Paste a config first.';return;}\
m.style.color='#38BDF8';m.textContent='Importing...';\
fetch('/api/vpn-import',{method:'POST',body:t}).then(function(r){return r.json();}).then(function(d){\
if(d.ok){m.style.color='#4caf50';m.textContent=d.msg;setTimeout(function(){location.href='/';},10000);}\
else{m.style.color='#ff5252';m.textContent=d.msg||'Import failed';}\
}).catch(function(){m.style.color='#ff5252';m.textContent='Request failed';});\
}\
</script>"

/* VPN form - static wrapper (no format strings) */
#define VPN_CHUNK_FORM_OPEN "\
<h2>Configuration</h2>\
<form action='/vpn' method='GET'>\
<table>"

#define VPN_CHUNK_FORM_CLOSE "\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>"

/* Page footer - emitted after the import section */
#define VPN_CHUNK_PAGE_END "\
<div style='margin-top: 1.5rem; text-align: center;'>\
<a href='/' style='padding: 0.6rem 1.5rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.9rem; font-weight: 600;'>Home</a>\
</div>\
</div>\
</body>\
</html>"


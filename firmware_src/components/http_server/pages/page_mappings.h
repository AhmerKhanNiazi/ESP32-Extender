/* Mappings page templates */
#include "router_config.h"

/* Mappings Page (DHCP Reservations + Port Forwarding) */
/* Mappings Page - Chunked for streaming */
#define MAPPINGS_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Mappings</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif; background: linear-gradient(135deg, #05070A 0%, #0E131B 100%); color: #e0e0e0; padding: 1rem; min-height: 100vh; line-height: 1.6; }\
h1 { font-size: 1.5rem; font-weight: 600; color: #3B82F6; margin-bottom: 1rem; text-shadow: none; }\
h2 { font-size: 1.15rem; font-weight: 500; color: #3B82F6; margin: 1.5rem 0 0.75rem 0; padding-bottom: 0.5rem; border-bottom: 1px solid rgba(255,255,255,0.10); }\
#container { max-width: 800px; margin: 0 auto; padding: 1.5rem; background: rgba(14, 19, 27, 0.92); border-radius: 16px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4); backdrop-filter: blur(10px); }\
.nav-link { color: #3B82F6; text-decoration: none; font-size: 0.9rem; display: inline-block; margin-bottom: 1rem; transition: all 0.2s; }\
.nav-link:hover { color: #33e0ff; transform: translateX(-3px); }\
.data-table { width: 100%; border-collapse: collapse; margin: 1rem 0; background: rgba(21, 28, 39, 0.72); border-radius: 12px; overflow: hidden; border: 1px solid rgba(59,130,246,0.12); }\
.data-table thead { background: rgba(59,130,246,0.12); }\
.data-table th { padding: 0.75rem 0.5rem; text-align: left; font-weight: 600; color: #3B82F6; font-size: 0.9rem; }\
.data-table td { padding: 0.75rem 0.5rem; border-bottom: 1px solid rgba(255, 255, 255, 0.05); font-size: 0.9rem; }\
.data-table td:first-child { color: #e0e0e0; text-align: left; width: auto; }\
.data-table tbody tr:last-child td { border-bottom: none; }\
.data-table tbody tr:hover { background: rgba(56, 189, 248, 0.05); }\
table { width: 100%; border-collapse: collapse; }\
td { padding: 0.5rem 0; vertical-align: top; }\
td:first-child { color: #888; font-size: 0.9rem; padding-right: 0.75rem; width: 30%; text-align: right; }\
input[type='text'], input[type='number'], select { width: 100%; background: rgba(21, 28, 39, 0.72); border: 1px solid rgba(255,255,255,0.10); border-radius: 8px; color: #e0e0e0; padding: 0.75rem; font-size: 0.95rem; transition: all 0.3s; }\
input[type='checkbox'] { -webkit-appearance: none; -moz-appearance: none; appearance: none; width: 18px; height: 18px; border: 2px solid rgba(56, 189, 248, 0.3); border-radius: 4px; background: rgba(21, 28, 39, 0.72); cursor: pointer; vertical-align: middle; position: relative; flex-shrink: 0; }\
input[type='checkbox']:checked { background: #3B82F6; border-color: #3B82F6; }\
input[type='checkbox']:checked::after { content: ''; position: absolute; left: 4px; top: 1px; width: 6px; height: 10px; border: solid #05070A; border-width: 0 2px 2px 0; transform: rotate(45deg); }\
input[type='checkbox']:focus { outline: none; border-color: #3B82F6; box-shadow: 0 0 0 3px rgba(59,130,246,0.12); }\
input:focus, select:focus { outline: none; border-color: #3B82F6; box-shadow: 0 0 0 3px rgba(59,130,246,0.12); background: rgba(22, 33, 62, 0.8); }\
input::placeholder { color: #666; }\
select { cursor: pointer; }\
.ok-button { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; padding: 0.75rem 1.5rem; font-size: 0.95rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4); width: 100%; margin-top: 0.5rem; }\
.ok-button:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(102, 126, 234, 0.6); }\
.red-button { background: linear-gradient(135deg, #f093fb 0%, #f5576c 100%); color: #fff; border: none; border-radius: 6px; padding: 0.4rem 0.8rem; font-size: 0.8rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 2px 8px rgba(245, 87, 108, 0.4); text-decoration: none; display: inline-block; }\
.red-button:hover { transform: translateY(-1px); box-shadow: 0 4px 12px rgba(245, 87, 108, 0.6); }\
.section { margin-bottom: 2rem; }\
@media (max-width: 768px) { body { padding: 0.5rem; } #container { padding: 1rem; border-radius: 12px; } h1 { font-size: 1.25rem; } h2 { font-size: 1rem; } .data-table { font-size: 0.8rem; display: block; overflow-x: auto; } .data-table th, .data-table td { padding: 0.5rem 0.25rem; font-size: 0.8rem; } td:first-child { font-size: 0.8rem; width: 35%; } input[type='text'], input[type='number'], select { font-size: 0.9rem; padding: 0.65rem; } }\
.modal-overlay { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.7); z-index: 1000; justify-content: center; align-items: center; }\
.modal-overlay.show { display: flex; }\
.modal-box { background: rgba(30, 30, 46, 0.98); border: 2px solid #f5576c; border-radius: 12px; padding: 1.5rem; max-width: 400px; text-align: center; box-shadow: 0 8px 32px rgba(245, 87, 108, 0.3); }\
.modal-box h3 { color: #f5576c; margin-bottom: 1rem; }\
.modal-box p { color: #e0e0e0; margin-bottom: 1.5rem; }\
.modal-box button { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; padding: 0.75rem 2rem; font-size: 1rem; cursor: pointer; }\
.green-button { background: linear-gradient(135deg, #4caf50 0%, #2e7d32 100%); color: #fff; border: none; border-radius: 6px; padding: 0.4rem 0.8rem; font-size: 0.8rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 2px 8px rgba(76, 175, 80, 0.4); text-decoration: none; display: inline-block; }\
.select-button { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 6px; padding: 0.4rem 0.8rem; font-size: 0.8rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 2px 8px rgba(102, 126, 234, 0.4); text-decoration: none; display: inline-block; }\
.select-button:hover { transform: translateY(-1px); box-shadow: 0 4px 12px rgba(102, 126, 234, 0.6); }\
.green-button:hover { transform: translateY(-1px); box-shadow: 0 4px 12px rgba(76, 175, 80, 0.6); }\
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
<script>\
function fillDhcpForm(mac, ip, name) {\
document.getElementById('dhcp_mac').value = mac;\
document.getElementById('dhcp_ip').value = ip;\
document.getElementById('dhcp_name').value = name;\
document.getElementById('dhcp_mac').scrollIntoView({behavior: 'smooth', block: 'center'});\
}\
</script>\
<body>"

/* After error modal, before logout section */
#define MAPPINGS_CHUNK_MID1 "\
<div id='container'>\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;'>\
<div style='display: flex; align-items: center;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>Mappings</h1>\
</div>"

/* After logout section, before clients tbody */
#define MAPPINGS_CHUNK_MID2 "\
</div>\
<div class='section'>\
<h2>Connected Clients</h2>\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Device Name</th>\
<th>Traffic (TX / RX)</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* Same header without the Traffic column (used when per-client stats are disabled) */
#define MAPPINGS_CHUNK_MID2_NOSTATS "\
</div>\
<div class='section'>\
<h2>Connected Clients</h2>\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Device Name</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* After clients tbody, before dhcp tbody */
#define MAPPINGS_CHUNK_MID3 "\
</tbody>\
</table>\
</div>\
<div class='section'>\
<h2>DHCP Reservations</h2>"

/* DHCP pool info streamed here */

/* "Allow only known clients" switch, streamed after the pool info:
   MAPPINGS_CHUNK_KNOWN_PRE + ("checked" or "") + MAPPINGS_CHUNK_KNOWN_POST */
#define MAPPINGS_CHUNK_KNOWN_PRE "\
<form action='/mappings' method='GET' style='margin:0.75rem 0;'>\
<input type='hidden' name='set_known' value='1'/>\
<label style='cursor:pointer;'><input type='checkbox' name='known_only' value='1' "

#define MAPPINGS_CHUNK_KNOWN_POST " \
onchange=\"if(!this.checked||confirm('Only clients with a fixed-IP reservation below will be able to connect. Make sure your own device is listed.'))this.form.submit();else this.checked=false;\"> \
Allow only known clients</label> \
<small style='color:#888;'>(MACs with a fixed-IP reservation below; applies to new connections)</small>\
</form>"

#define MAPPINGS_CHUNK_MID3B "\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Name</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* After dhcp tbody, before portmap tbody */
#define MAPPINGS_CHUNK_MID4 "\
</tbody>\
</table>\
<h2>Add DHCP Reservation</h2>\
<form action='/mappings' method='GET'>\
<table>\
<tr><td>MAC Address</td><td><input type='text' name='dhcp_mac' id='dhcp_mac' placeholder='AA:BB:CC:DD:EE:FF'/></td></tr>\
<tr><td>IP Address</td><td><input type='text' name='dhcp_ip' id='dhcp_ip' placeholder='192.168.4.100'/></td></tr>\
<tr><td>Name (optional)</td><td><input type='text' name='dhcp_name' id='dhcp_name' placeholder='My Device'/></td></tr>\
<tr><td></td><td><input type='submit' name='dhcp_action' value='Add Reservation' class='ok-button'/>\
<input type='submit' name='dhcp_action' value='Block' class='red-button' style='width:100%;padding:0.75rem 1.5rem;font-size:0.95rem;border-radius:8px;margin-top:0.5rem;' onclick=\"document.getElementById('dhcp_ip').value='0.0.0.0';\"/></td></tr>\
</table>\
</form>\
</div>"

#define MAPPINGS_CHUNK_PORTFWD_HEAD "\
<div class='section'>\
<h2>Port Forwarding</h2>\
<table class='data-table' style='table-layout:fixed;'>\
<thead>\
<tr>\
<th>Interface</th>\
<th>Protocol</th>\
<th>Ext. Port</th>\
<th>Internal IP</th>\
<th>Int. Port</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

#if CONFIG_ETH_UPLINK
#define PORTMAP_IFACE_OPTIONS "<option value='STA'>ETH (Ethernet)</option><option value='VPN'>VPN</option>"
#else
#define PORTMAP_IFACE_OPTIONS "<option value='STA'>STA (WiFi)</option><option value='VPN'>VPN</option>"
#endif

/* After portmap tbody to end */
#define MAPPINGS_CHUNK_PORTFWD_TAIL "\
</tbody>\
</table>\
<h2>Add Port Forwards</h2>\
<form action='/mappings' method='GET'>\
<table>\
<tr><td>Interface</td><td><select name='iface'>" PORTMAP_IFACE_OPTIONS "</select></td></tr>\
<tr><td>Protocol</td><td><select name='proto'><option value='TCP'>TCP</option><option value='UDP'>UDP</option></select></td></tr>\
<tr><td>External Port</td><td><input type='number' name='ext_port' min='1' max='65535' placeholder='8080'/></td></tr>\
<tr><td>Internal IP</td><td><input type='text' name='int_ip' placeholder='IP or device name'/></td></tr>\
<tr><td>Internal Port</td><td><input type='number' name='int_port' min='1' max='65535' placeholder='80'/></td></tr>\
<tr><td></td><td><input type='submit' name='port_action' value='Add Forward' class='ok-button'/></td></tr>\
</table>\
</form>\
</div>"

#define MAPPINGS_CHUNK_PAGE_FOOTER "\
<div style='margin-top: 2rem; text-align: center;'>\
<a href='/' style='padding: 0.75rem 2rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.95rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4); display: inline-block;'>&#127968; Home</a>\
</div>\
</div>\
</body>\
</html>"


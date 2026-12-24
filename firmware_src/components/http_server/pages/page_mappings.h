/* Mappings page templates */
#include "router_config.h"
#include "ui_shell.h"

/* Mappings Page (DHCP Reservations + Port Forwarding) */
/* Mappings Page - Chunked for streaming */
#define MAPPINGS_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Mappings</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "<style>\
.modal-overlay { display: none; position: fixed; inset: 0; background: rgba(0,0,0,0.72); z-index: 1000; justify-content: center; align-items: center; }\
.modal-overlay.show { display: flex; }\
.modal-box { background: #111114; border: 1px solid rgba(239,68,68,0.4); border-radius: 16px; padding: 24px; max-width: 400px; text-align: center; }\
.modal-box h3 { color: #F87171; margin-bottom: 8px; }\
.modal-box p { color: #94A3B8; margin-bottom: 16px; }\
.green-button, .select-button { background: #18181B; color: #FAFAFA; border: 1px solid rgba(255,255,255,0.16); border-radius: 6px; padding: 6px 12px; font-size: 12.5px; font-weight: 600; cursor: pointer; text-decoration: none; display: inline-block; }\
</style>\
<script>\
function fillDhcpForm(mac, ip, name) {\
document.getElementById('dhcp_mac').value = mac;\
document.getElementById('dhcp_ip').value = ip;\
document.getElementById('dhcp_name').value = name;\
document.getElementById('dhcp_mac').scrollIntoView({behavior: 'smooth', block: 'center'});\
}\
</script>\
<body>" UI_SHELL_BODY_START "\
<h1>Port Mappings &amp; DHCP</h1>"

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
<div style='margin-top: 24px; text-align: center;'>\
<a href='/' class='btn-secondary' style='padding: 8px 20px; display: inline-flex; align-items: center; text-decoration: none;'>Back to Overview</a>\
</div>" UI_SHELL_BODY_END "\
</body>\
</html>"


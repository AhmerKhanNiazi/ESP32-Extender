/* Firewall page templates */
#include "ui_shell.h"
#define FIREWALL_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Firewall</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "<style>.allow-badge{color:#22C55E;font-weight:600;}.deny-badge{color:#F87171;font-weight:600;}.monitor-badge{color:#F59E0B;font-weight:600;}.acl-section{margin-bottom:16px;padding:16px;background:#18181B;border-radius:8px;border:1px solid rgba(255,255,255,0.08);}.stats{font-size:12px;color:#94A3B8;margin-bottom:8px;}.stats span{margin-right:12px;}.modal-overlay{display:none;position:fixed;inset:0;background:rgba(0,0,0,0.72);z-index:1000;justify-content:center;align-items:center;}.modal-overlay.show{display:flex;}.modal-box{background:#111114;border:1px solid rgba(239,68,68,0.4);border-radius:16px;padding:24px;max-width:400px;text-align:center;}</style>\
<body>"

/* After error modal, before logout section */
#define FIREWALL_CHUNK_MID1 UI_SHELL_BODY_START "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;'><h1 style='margin:0;'>Firewall &amp; ACL</h1>"

/* After logout section, before ACL sections */
#define FIREWALL_CHUNK_MID2 "\
</div>\
<p style='color: #94A3B8; font-size: 0.8rem; margin-bottom: 0.8rem;'>Rules processed top-down. First match wins. No match = allow (permissive).</p>"

/* After ACL sections (add form and footer) */
#define FIREWALL_CHUNK_TAIL "\
<h2>Add ACL Rule</h2>\
<form action='/firewall' method='GET'>\
<table class='form-table'>\
<tr><td>Direction <span class='help-pop'><button type='button' class='help-q' aria-label='Help'>?</button><span class='help-tip'>to_ap filters traffic from connected clients toward the ESP32 or LAN. from_ap filters traffic sent by ESP32 out to clients (keep clear for DHCP).</span></span></td><td><select name='acl_list'>\
<option value='0'>Internet to ESP (to_esp)</option>\
<option value='1'>ESP to Internet (from_esp)</option>\
<option value='2'>Clients to ESP (to_ap)</option>\
<option value='3'>ESP to Clients (from_ap)</option>\
</select></td></tr>\
<tr><td>Protocol</td><td><select name='proto'>\
<option value='0'>IP (Any)</option>\
<option value='6'>TCP</option>\
<option value='17'>UDP</option>\
<option value='1'>ICMP</option>\
</select></td></tr>\
<tr><td>Source IP</td><td><input type='text' name='src_ip' placeholder='any, IP/CIDR, or device name'/></td></tr>\
<tr><td>Source Port</td><td><input type='text' name='src_port' placeholder='* or port (TCP/UDP)'/></td></tr>\
<tr><td>Dest IP</td><td><input type='text' name='dst_ip' placeholder='any, IP/CIDR, or device name'/></td></tr>\
<tr><td>Dest Port</td><td><input type='text' name='dst_port' placeholder='* or port (TCP/UDP)'/></td></tr>\
<tr><td>Action</td><td><select name='action'>\
<option value='1'>Allow</option>\
<option value='0'>Deny</option>\
<option value='3'>Allow+Monitor</option>\
<option value='2'>Deny+Monitor</option>\
</select></td></tr>\
<tr><td></td><td><input type='submit' name='acl_action' value='Add Rule' class='ok-button'/></td></tr>\
</table>\
</form>\
<div style='margin-top: 24px; text-align: center;'>\
<a href='/' class='btn-secondary' style='padding: 8px 20px; display: inline-flex; align-items: center; text-decoration: none;'>Back to Overview</a>\
</div>" UI_SHELL_BODY_END "\
</body>\
</html>"


/* Configuration page templates */
#include "router_config.h"
#include "wifi_config.h"
#include "ui_shell.h"

/* Configuration Page - WiFi settings and MAC addresses */
/* Config Page - Chunked for streaming */
#define CONFIG_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>Configuration</title>\
<link rel='icon' href='favicon.png'>\
</head>" UI_SHELL_CSS "\
<body>" UI_SHELL_BODY_START "\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px;'>\
<div>\
<h1 style='margin: 0;'>Configuration</h1>\
<p style='color:#94A3B8;font-size:13px;margin:2px 0 0 0;'>Wi-Fi, Security, and Firmware OTA</p>\
</div>"

/* After logout section */
#define CONFIG_CHUNK_SCRIPT "\
</div>\
<script>\
var qs = window.location.search.substr(1);\
var formSubmitted = qs.indexOf('ap_ssid=') !== -1 || (qs.indexOf('ssid=') !== -1 && qs.indexOf('password=') !== -1) || qs.indexOf('staticip=') !== -1 || qs.indexOf('reset=') !== -1 || qs.indexOf('disable_interface=') !== -1;\
if (formSubmitted) {\
var c=document.getElementById('container');if(c){c.textContent='';c.style.maxWidth='440px';c.style.margin='48px auto';c.style.textAlign='center';var h=document.createElement('h1');h.textContent='Applying Settings';var p=document.createElement('p');p.id='rbMsg';p.style.margin='16px 0';p.style.color='#94A3B8';p.textContent='Device is rebooting. Waiting for reconnect...';c.appendChild(h);c.appendChild(p);}\
setTimeout(function(){ var pt=setInterval(function(){ fetch('/api/status',{cache:'no-store'}).then(function(r){ if(r.ok){ clearInterval(pt); location.href='/'; } }).catch(function(){}); }, 1200); }, 2500);\
}\
</script>"

/* AP Settings section - uses %s for: ap_ssid, ap_ip, ap_hostname, ap_dns, ap_mac, ap_en_checked, open_checked, hidden_checked */
/* ETH_UPLINK builds add an extra %d for ap_channel */
#if CONFIG_ETH_UPLINK
#define CONFIG_CHUNK_AP_CHANNEL_ROW \
"<tr><td>Channel</td><td><input type='number' name='ap_channel' min='0' max='13' value='%d' style='width:4em'/> <span style='color:#94A3B8;font-size:0.85rem;'>(0 = auto)</span></td></tr>"
#else
#define CONFIG_CHUNK_AP_CHANNEL_ROW ""
#endif
#define CONFIG_CHUNK_AP "\
<h2>Access Point Settings</h2>\
<form action='/config' method='POST'>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ap_ssid' value='%s' placeholder='Network name'/></td></tr>\
<tr><td>Password</td><td><input type='password' id='ap_pw' name='ap_password' placeholder='unchanged' oninput=\"document.getElementById('ap_op').checked=false;\"/></td></tr>\
<tr><td>AP IP Address</td><td><input type='text' name='ap_ip_addr' value='%s' placeholder='192.168.4.1'/></td></tr>\
<tr><td>Hostname</td><td><input type='text' name='ap_hostname' value='%s' placeholder='esp32-nat-router' maxlength='32' pattern='[A-Za-z0-9-]*'/></td></tr>\
<tr><td>DNS Server</td><td><input type='text' name='ap_dns' value='%s' placeholder='empty = use upstream DNS'/></td></tr>\
<tr><td>MAC Address</td><td><input type='text' name='ap_mac' value='%s' placeholder='AA:BB:CC:DD:EE:FF'/></td></tr>\
" CONFIG_CHUNK_AP_CHANNEL_ROW "\
<tr><td>Security</td><td><select name='ap_auth'><option value='0' %s>WPA2/WPA3</option><option value='1' %s>WPA2 only</option><option value='2' %s>WPA3 only</option></select></td></tr>\
<tr><td>NAT</td><td><input type='checkbox' name='ap_nat' value='1' %s> <span style='color:#94A3B8;font-size:0.85rem;'>Enabled (uncheck for routed mode)</span></td></tr>\
<tr><td>Enabled</td><td><input type='checkbox' name='ap_enabled' value='1' %s> <span style='color:#94A3B8;font-size:0.85rem;'>AP interface active</span></td></tr>\
<tr><td>Options</td><td><input type='checkbox' id='ap_op' name='ap_open' value='1' %s onchange=\"if(this.checked)document.getElementById('ap_pw').value='';\"> <span style='color:#94A3B8;font-size:0.85rem;'>Open (no password)</span> &nbsp; <input type='checkbox' name='ap_hidden' value='1' %s> <span style='color:#94A3B8;font-size:0.85rem;'>Hidden SSID</span></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>"

#if !CONFIG_ETH_UPLINK
/* STA band preference row (5 GHz capable targets only) */
/* Uses %s x3 for: auto_selected, 2.4_selected, 5_selected */
#if WIFI_HAS_5GHZ
#define CONFIG_CHUNK_STA_BAND_ROW \
"<tr><td>Band</td><td><select name='sta_band'>\
<option value='0' %s>Auto (strongest signal)</option>\
<option value='1' %s>2.4 GHz only</option>\
<option value='2' %s>5 GHz only</option>\
</select></td></tr>"
#else
#define CONFIG_CHUNK_STA_BAND_ROW ""
#endif

/* STA Settings section - uses %s for: ssid, sta_open checked, ent_username, ent_identity,
   eap_method selected x4, ttls_phase2 selected x4, cert_bundle checked, no_time_chk checked,
   [if WIFI_HAS_5GHZ: band_auto_sel, band_2g_sel, band_5g_sel,]
   sta_mac */
#define CONFIG_CHUNK_STA "\
<h2>Station Settings (Uplink)</h2>\
<form action='/config' method='POST'>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ssid' value='%s' placeholder='Uplink network'/></td></tr>\
<tr><td>Password</td><td><input type='password' id='sta_pw' name='password' placeholder='unchanged' oninput=\"document.getElementById('sta_op').checked=false;\"/></td></tr>\
<tr><td></td><td><input type='checkbox' id='sta_op' name='sta_open' value='1' %s onchange=\"if(this.checked)document.getElementById('sta_pw').value='';\"> <span style='color:#94A3B8;font-size:0.85rem;'>Open network (no password)</span></td></tr>\
" CONFIG_CHUNK_STA_BAND_ROW "\
<tr><td colspan='2' style='padding-top: 1rem; color: #94A3B8; font-size: 0.85rem;'>WPA2 Enterprise (optional)</td></tr>\
<tr><td>Username</td><td><input type='text' name='ent_username' value='%s' placeholder='Enterprise username'/></td></tr>\
<tr><td>Identity</td><td><input type='text' name='ent_identity' value='%s' placeholder='Optional (defaults to username)'/></td></tr>\
<tr><td>EAP Method</td><td><select name='eap_method'>\
<option value='0' %s>Auto</option>\
<option value='1' %s>PEAP</option>\
<option value='2' %s>TTLS</option>\
<option value='3' %s>TLS</option>\
</select></td></tr>\
<tr><td>TTLS Phase 2</td><td><select name='ttls_phase2'>\
<option value='0' %s>MSCHAPv2</option>\
<option value='1' %s>MSCHAP</option>\
<option value='2' %s>PAP</option>\
<option value='3' %s>CHAP</option>\
</select></td></tr>\
<tr><td>Options</td><td>\
<input type='checkbox' name='cert_bundle' value='1' %s> <span style='color:#94A3B8;font-size:0.85rem;'>Use CA cert bundle</span><br>\
<input type='checkbox' name='no_time_chk' value='1' %s> <span style='color:#94A3B8;font-size:0.85rem;'>Skip cert time check</span>\
</td></tr>\
<tr><td>MAC Address</td><td><input type='text' name='sta_mac' value='%s' placeholder='AA:BB:CC:DD:EE:FF'/></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>"
#endif

/* Static IP section - uses %s for: static_ip, subnet_mask, gateway */
#define CONFIG_CHUNK_STATIC "\
<details class='acc'><summary>Static IP Settings (Optional)</summary>\
<form action='' method='GET'>\
<table>\
<tr><td>Static IP</td><td><input type='text' name='staticip' value='%s' placeholder='192.168.1.100'/></td></tr>\
<tr><td>Subnet Mask</td><td><input type='text' name='subnetmask' value='%s' placeholder='255.255.255.0'/></td></tr>\
<tr><td>Gateway</td><td><input type='text' name='gateway' value='%s' placeholder='192.168.1.1'/></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
<small>Leave empty for DHCP</small>\
</form></details>"

/* Remote Console section (SSH) - uses: rc_en_chk, rc_dis_chk, rc_color, rc_status, rc_kick, rc_port, rc_ap_chk, rc_sta_chk, rc_vpn_chk, rc_timeout, rc_fp */
#define CONFIG_CHUNK_RC "\
<details class='acc'><summary>Remote Console (SSH)</summary>\
<form action='' method='GET'>\
<input type='hidden' name='rc_save' value='1'/>\
<table>\
<tr><td>Service</td><td>\
<label style='margin-right: 1rem;'><input type='radio' name='rc_enabled' value='1' %s> Enabled</label>\
<label><input type='radio' name='rc_enabled' value='0' %s> Disabled</label>\
</td></tr>\
<tr><td>Status</td><td><strong style='color: %s;'>%s</strong>%s</td></tr>\
<tr><td>Port</td><td><input type='number' name='rc_port' value='%d' min='1' max='65535' style='width: 100px;'/></td></tr>\
<tr><td>Bind Interfaces</td><td>\
<label style='margin-right: 0.8rem;'><input type='checkbox' name='rc_bind_ap' value='1' %s> AP</label>\
<label style='margin-right: 0.8rem;'><input type='checkbox' name='rc_bind_sta' value='1' %s> STA</label>\
<label><input type='checkbox' name='rc_bind_vpn' value='1' %s> VPN</label>\
</td></tr>\
<tr><td>Idle Timeout</td><td><input type='number' name='rc_timeout' value='%lu' min='0' max='86400' style='width: 100px;'/> sec (0 = no)</td></tr>\
<tr><td>SSH Host Key</td><td><code style='font-size: 0.8rem; word-break: break-all;'>%s</code></td></tr>\
<tr><td></td><td><input type='submit' value='Save' class='ok-button'/></td></tr>\
</table>\
</form></details>"

/* PCAP section - uses: pcap_off/acl/promisc_sel, pcap_color, pcap_status, captured, dropped, snaplen, sta_ip */
#define CONFIG_CHUNK_PCAP "\
<details class='acc'><summary>PCAP Packet Capture</summary>\
<form action='' method='GET'>\
<input type='hidden' name='pcap_save' value='1'/>\
<table>\
<tr><td>Mode</td><td>\
<select name='pcap_mode'>\
<option value='off' %s>Off</option>\
<option value='acl' %s>ACL Monitor</option>\
<option value='promisc' %s>Promiscuous</option>\
</select>\
</td></tr>\
<tr><td>Client</td><td><strong style='color: %s;'>%s</strong></td></tr>\
<tr><td>Stats</td><td>%lu captured, %lu dropped</td></tr>\
<tr><td>Snaplen</td><td><input type='text' name='pcap_snaplen' value='%d' placeholder='64-1600'/></td></tr>\
<tr><td></td><td><input type='submit' value='Save' class='ok-button'/></td></tr>\
</table>\
<small>Connect using: nc %s 19000 | wireshark -k -i -</small>\
</form></details>"

/* Antenna switch section - uses: ant_gpio, ant_en, sel_onboard, sel_external,
   status_color, status_text */
#define CONFIG_CHUNK_ANT "\
<details class='acc'><summary>Antenna Switch (Advanced)</summary>\
<form action='' method='GET'>\
<input type='hidden' name='ant_save' value='1'/>\
<table>\
<tr><td>Control GPIO</td><td><input type='number' name='ant_gpio' value='%d' min='-1' max='63' style='width: 100px;'/> <span style='color:#94A3B8;font-size:12.5px;'>-1 = disabled</span></td></tr>\
<tr><td>Enable GPIO</td><td><input type='number' name='ant_en' value='%d' min='-1' max='63' style='width: 100px;'/> <span style='color:#94A3B8;font-size:12.5px;'>optional, held low (-1 = none)</span></td></tr>\
<tr><td>Antenna</td><td><select name='ant_sel'>\
<option value='0' %s>On-board</option>\
<option value='1' %s>External</option>\
</select></td></tr>\
<tr><td>Status</td><td><strong style='color: %s;'>%s</strong></td></tr>\
<tr><td></td><td><input type='submit' value='Save' class='ok-button'/></td></tr>\
</table>\
<small>" ANTENNA_BOARD_HINT " Applied immediately, no reboot needed.</small>\
</form></details>"

/* Device management and footer */
#define CONFIG_CHUNK_TAIL "\
<h2>Device Management</h2>\
<div id='mainContent'>\
<h3 style='font-size:1rem;color:#aaa;margin:1rem 0 0.5rem;'>Firmware Update (OTA)</h3>"

/* OTA info (running partition, version) is streamed dynamically here */
#define CONFIG_CHUNK_TAIL2 "\
<table>\
<tr><td>Online OTA</td><td>\
<div id='onlineOtaInfo' style='font-size:0.85rem;color:#94A3B8;margin-bottom:0.5rem;'>Select a signed release version to upgrade or downgrade (ECDSA P-256 verified).</div>\
<select id='onlineOtaTag' style='margin-bottom:8px;max-width:260px;'>\
<option value='latest-ota'>Latest (latest-ota)</option>\
<option value='v2.8.3'>v2.8.3</option>\
<option value='v2.8.2'>v2.8.2</option>\
<option value='v2.8.1'>v2.8.1</option>\
<option value='v2.8.0'>v2.8.0</option>\
<option value='v2.7.2'>v2.7.2</option>\
</select>\
<div style='display:flex;gap:8px;flex-wrap:wrap;'>\
<button type='button' onclick='checkOnlineOTA()' class='btn-secondary' style='padding:0.55rem 1rem;cursor:pointer;'>Check Version</button>\
<button type='button' id='btnOnlineUpd' onclick='startOnlineOTA()' class='ok-button' style='width:auto;margin-top:0;'>Install Selected</button>\
</div>\
<div id='onlineOtaBar' style='display:none;height:6px;background:rgba(255,255,255,0.10);border-radius:9999px;overflow:hidden;margin-top:10px;'>\
<div id='onlineOtaFill' style='height:100%;width:0;background:#3B82F6;transition:width 200ms ease;'></div>\
</div>\
<div id='onlineOtaStatus' style='margin-top:0.5rem;font-size:0.88rem;'></div>\
</td></tr>\
<tr><td>Upload</td><td>\
<label class='file-btn'>\
<input type='file' id='otaFile' accept='.bin' style='position:absolute;width:1px;height:1px;opacity:0;'/>\
<span id='otaFileName'>Choose .bin file...</span>\
</label><br/>\
<label class='file-btn'>\
<input type='file' id='otaSigFile' accept='.sig,.txt' style='position:absolute;width:1px;height:1px;opacity:0;'/>\
<span id='otaSigName'>Choose .sig file (required)...</span>\
</label><br/>\
<button type='button' onclick='uploadOTA()' class='ok-button'>Verify &amp; Upload Firmware</button>\
<div id='otaProgress' style='margin-top:0.5rem;'>\
<div id='otaBar' style='display:none;height:6px;background:rgba(255,255,255,0.10);border-radius:3px;overflow:hidden;'>\
<div id='otaBarFill' style='height:100%;width:0;background:#3B82F6;transition:width 0.3s;'></div>\
</div>\
</div>\
<div id='otaStatus' style='margin-top:0.5rem;font-size:0.9rem;'></div>\
</td></tr>\
<tr><td>Rollback</td><td>\
<button type='button' class='red-button' onclick='confirmRollback()'>Roll Back Previous Slot</button>\
<div id='rbStatus' style='margin-top:0.5rem;font-size:0.85rem;color:#94A3B8;'>Switches back to the standby OTA partition if valid.</div>\
</td></tr>\
</table>\
<h3 style='font-size:1rem;color:#aaa;margin:1.5rem 0 0.5rem;'>Config Backup / Restore</h3>\
<table>\
<tr><td>Export</td><td>\
<input type='password' id='expPass' placeholder='Passphrase (leave empty for plain)' style='width:100%;margin-bottom:0.4rem;background:#171A1F;border:1px solid rgba(255,255,255,0.10);border-radius:8px;color:#e0e0e0;padding:0.6rem;font-size:0.9rem;box-sizing:border-box;'/><br/>\
<button type='button' onclick='downloadConfig()' class='ok-button'>Write Config</button>\
<div id='exportStatus' style='margin-top:0.5rem;font-size:0.9rem;'></div>\
</td></tr>\
<tr><td>Import</td><td>\
<input type='password' id='impPass' placeholder='Passphrase (if encrypted)' style='width:100%;margin-bottom:0.4rem;background:#171A1F;border:1px solid rgba(255,255,255,0.10);border-radius:8px;color:#e0e0e0;padding:0.6rem;font-size:0.9rem;box-sizing:border-box;'/><br/>\
<label class='file-btn'>\
<input type='file' id='cfgFile' accept='.json' style='position:absolute;width:1px;height:1px;opacity:0;'/>\
<span id='cfgFileName'>Choose file...</span>\
</label><br/>\
<button type='button' onclick='uploadConfig()' class='ok-button'>Read Config</button>\
<div id='importStatus' style='margin-top:0.5rem;font-size:0.9rem;'></div>\
</td></tr>\
</table>\
<h3 style='font-size:1rem;color:#aaa;margin:1.5rem 0 0.5rem;'>Reboot</h3>\
<form action='/config' method='GET' id='rebootForm'>\
<table>\
<tr><td>Device</td><td><input type='hidden' name='reset' value='1'/><button type='button' class='red-button' onclick='uiConfirm(\"Reboot the ESP32 now? Connected clients will briefly disconnect.\",function(){document.getElementById(\"rebootForm\").submit();},\"Reboot Device\");'>Reboot Now</button></td></tr>\
</table>\
</form>\
</div>\
<div id='rebootScreen' style='display:none;text-align:center;padding:2rem 0;'>\
<h2 style='color:#4ADE80;margin-bottom:1rem;border:none;' id='rebootTitle'>Success</h2>\
<p style='font-size:1.05rem;margin-bottom:0.5rem;' id='rebootMsg'>The device is rebooting...</p>\
<p style='font-size:1.5rem;font-weight:bold;color:#FAFAFA;' id='countdown'></p>\
<p style='color:#94A3B8;font-size:0.9rem;'>Waiting for device to reconnect...</p>\
</div>\
<script>\
function setSt(id,col,msg){var el=document.getElementById(id);if(!el)return;el.style.color=col;el.textContent=msg;}\
document.getElementById('otaFile').addEventListener('change',function(){document.getElementById('otaFileName').textContent=this.files[0]?this.files[0].name:'Choose .bin file...';});\
document.getElementById('otaSigFile').addEventListener('change',function(){document.getElementById('otaSigName').textContent=this.files[0]?this.files[0].name:'Choose .sig file (required)...';});\
function abToB64(buf){var b=new Uint8Array(buf),s='';for(var i=0;i<b.length;i++)s+=String.fromCharCode(b[i]);return btoa(s);}\
function sendOtaBin(f,sigB64){\
setSt('otaStatus','#94A3B8','Uploading & verifying ECDSA P-256...');\
document.getElementById('otaBar').style.display='block';\
var xhr=new XMLHttpRequest();\
xhr.open('POST','/api/ota-upload',true);\
xhr.setRequestHeader('X-OTA-Signature',sigB64);\
xhr.upload.onprogress=function(e){if(e.lengthComputable){var pct=Math.round(e.loaded/e.total*100);document.getElementById('otaBarFill').style.width=pct+'%';setSt('otaStatus','#CBD5E1','Uploading... '+pct+'%');}};\
xhr.onload=function(){\
if(xhr.status===403){document.getElementById('otaBar').style.display='none';try{var ej=JSON.parse(xhr.responseText);setSt('otaStatus','#F87171',ej.msg||'Rejected (signature/auth)');return;}catch(e){setSt('otaStatus','#F87171','Session expired or signature rejected');return;}}\
try{var d=JSON.parse(xhr.responseText);\
if(d.ok){\
document.getElementById('mainContent').style.display='none';\
document.getElementById('rebootScreen').style.display='block';\
document.getElementById('rebootTitle').textContent='Firmware Updated';\
document.getElementById('rebootMsg').textContent='ECDSA P-256 verified. Rebooting...';\
var c=18;var el=document.getElementById('countdown');\
var t=setInterval(function(){c--;if(c>0){el.textContent=c;}else{el.textContent='...';fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(t);window.location.href='/';}}).catch(function(){});}},1000);\
}else{\
document.getElementById('otaBarFill').style.width='0';document.getElementById('otaBar').style.display='none';\
setSt('otaStatus','#F87171',d.msg||'Upload failed');\
}}catch(e){setSt('otaStatus','#F87171','Upload failed');}\
};\
xhr.onerror=function(){setSt('otaStatus','#F87171','Connection error');};\
xhr.send(f);\
}\
function uploadOTA(){\
var f=document.getElementById('otaFile').files[0];\
var sf=document.getElementById('otaSigFile').files[0];\
if(!f){setSt('otaStatus','#94A3B8','Select a .bin firmware file first.');return;}\
if(!f.name.endsWith('.bin')){setSt('otaStatus','#F87171','Please select a .bin file');return;}\
if(!sf){setSt('otaStatus','#F87171','Select the matching .sig signature file (ECDSA P-256 required).');return;}\
var r=new FileReader();\
if(sf.name.endsWith('.txt')){r.onload=function(){var m=(r.result||'').match(/^Signature:\\s*(.+)$/mi);if(!m){setSt('otaStatus','#F87171','No Signature: line found in file.');return;}sendOtaBin(f,m[1].trim());};r.readAsText(sf);}\
else{r.onload=function(){sendOtaBin(f,abToB64(r.result));};r.readAsArrayBuffer(sf);}\
}\
function confirmRollback(){\
uiConfirm('Switch boot slot to the previous standby firmware and reboot now?',function(){\
setSt('rbStatus','#94A3B8','Requesting rollback...');\
fetch('/api/ota-rollback',{method:'POST'}).then(function(r){return r.json();}).then(function(d){\
if(d.ok){document.getElementById('mainContent').style.display='none';document.getElementById('rebootScreen').style.display='block';document.getElementById('rebootTitle').textContent='Rolling Back';document.getElementById('rebootMsg').textContent=d.msg||'Rebooting to previous slot...';var c=10,el=document.getElementById('countdown'),t=setInterval(function(){c--;if(c>0){el.textContent=c;}else{el.textContent='...';fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(t);location.href='/';}}).catch(function(){});}},1000);}\
else{setSt('rbStatus','#F87171',d.msg||'Rollback unavailable');}\
}).catch(function(){setSt('rbStatus','#F87171','Rollback request failed');});\
},'Confirm Rollback');\
}\
function checkOnlineOTA(){\
var inf=document.getElementById('onlineOtaInfo'),tag=document.getElementById('onlineOtaTag').value;\
setSt('onlineOtaStatus','#94A3B8','Checking '+tag+'...');\
fetch('/api/ota-online-check?tag='+encodeURIComponent(tag)).then(function(r){if(r.status===403)throw new Error('AUTH');return r.json();}).then(function(d){\
if(!d.ok){setSt('onlineOtaStatus','#F87171',d.msg||'Check failed');return;}\
inf.textContent='Current: '+d.current_version+' | Selected: '+d.online_version+' ('+d.git_hash+') · '+(d.signed?'ECDSA P-256 Signed':'UNSIGNED')+' · Blocked: '+(d.sig_rejects||0);\
setSt('onlineOtaStatus',d.signed?(d.update_available?'#60A5FA':'#4ADE80'):'#FBBF24',d.signed?(d.update_available?('Ready to install '+d.online_version+' (current '+d.current_version+')'):('Already on '+d.current_version)):'Warning: release is unsigned (will be rejected)');\
}).catch(function(e){setSt('onlineOtaStatus','#F87171',(e&&e.message==='AUTH')?'Session expired - sign in again at /':'Check failed');});\
}\
function startOnlineOTA(){\
var btn=document.getElementById('btnOnlineUpd');\
var bar=document.getElementById('onlineOtaBar');\
var fill=document.getElementById('onlineOtaFill');\
var tag=document.getElementById('onlineOtaTag').value;\
btn.disabled=true;\
bar.style.display='block';fill.style.width='6px';\
setSt('onlineOtaStatus','#94A3B8','Starting Online OTA ('+tag+')...');\
fetch('/api/ota-online-update?tag='+encodeURIComponent(tag),{method:'POST'}).then(function(r){if(r.status===403)throw new Error('AUTH');return r.json();}).then(function(d){\
if(!d.ok){btn.disabled=false;bar.style.display='none';setSt('onlineOtaStatus','#F87171',d.msg||'Failed to start');return;}\
var poller=setInterval(function(){\
fetch('/api/ota-online-status',{cache:'no-store'}).then(function(r){if(r.status===403){clearInterval(poller);throw new Error('AUTH');}return r.json();}).then(function(p){\
if(!p.ok)return;\
var pct=p.pct||0;\
fill.style.width=Math.max(4,pct)+'px';\
if(p.total>0){fill.style.width=pct+'\\x25';setSt('onlineOtaStatus','#CBD5E1',p.msg+' ('+pct+'\\x25 · '+Math.round(p.written/1024)+'/'+Math.round(p.total/1024)+' KB)');}else{setSt('onlineOtaStatus','#CBD5E1',p.msg);}\
if(p.done){\
clearInterval(poller);\
if(p.success){\
fill.style.width='100\\x25';\
document.getElementById('mainContent').style.display='none';\
document.getElementById('rebootScreen').style.display='block';\
document.getElementById('rebootTitle').textContent='Online OTA Complete';\
document.getElementById('rebootMsg').textContent='Verified & installed. Rebooting...';\
var c=18;var el=document.getElementById('countdown');\
var t=setInterval(function(){c--;if(c>0){el.textContent=c;}else{el.textContent='...';fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(t);window.location.href='/';}}).catch(function(){});}},1000);\
}else{\
btn.disabled=false;bar.style.display='none';setSt('onlineOtaStatus','#F87171',p.msg||'Online OTA failed');\
}\
}\
}).catch(function(e){if(e&&e.message==='AUTH'){btn.disabled=false;bar.style.display='none';setSt('onlineOtaStatus','#F87171','Session expired — sign in again at /');}});\
},600);\
}).catch(function(e){btn.disabled=false;bar.style.display='none';setSt('onlineOtaStatus','#F87171',(e&&e.message==='AUTH')?'Session expired — sign in again at /':'Online OTA error');});\
}\
document.getElementById('cfgFile').addEventListener('change',function(){document.getElementById('cfgFileName').textContent=this.files[0]?this.files[0].name:'Choose file...';});\
function downloadConfig(){\
var pass=document.getElementById('expPass').value;\
setSt('exportStatus','#94A3B8','Downloading...');\
fetch('/api/config-export',{method:'POST',body:JSON.stringify({pass:pass}),headers:{'Content-Type':'application/json'}})\
.then(function(res){\
if(res.status===403)throw new Error('AUTH');\
if(!res.ok){return res.text().then(function(t){throw new Error(t);});}\
var cd=res.headers.get('Content-Disposition')||'';\
var fn='esp32_nat_config.json';\
var m=cd.match(/filename=\"([^\"]+)\"/);\
if(m)fn=m[1];\
return res.blob().then(function(b){return{blob:b,fn:fn};});\
})\
.then(function(obj){\
var url=URL.createObjectURL(obj.blob);\
var a=document.createElement('a');\
a.href=url;a.download=obj.fn;\
document.body.appendChild(a);a.click();\
setTimeout(function(){URL.revokeObjectURL(url);a.remove();},100);\
setSt('exportStatus','#4ADE80',pass?'Downloaded (encrypted).':'Downloaded (plain).');\
})\
.catch(function(e){setSt('exportStatus','#F87171',(e&&e.message==='AUTH')?'Session expired — sign in again at /':'Export failed');});\
}\
function uploadConfig(){\
var f=document.getElementById('cfgFile').files[0];\
var pass=document.getElementById('impPass').value;\
if(!f){setSt('importStatus','#94A3B8','Select a file first.');return;}\
var r=new FileReader();\
r.onload=function(){\
setSt('importStatus','#94A3B8','Uploading...');\
var hdrs={'Content-Type':'application/json'};\
if(pass)hdrs['X-Config-Pass']=pass;\
fetch('/api/config-import',{method:'POST',body:r.result,headers:hdrs})\
.then(function(res){if(res.status===403)throw new Error('AUTH');return res.json();})\
.then(function(d){\
if(d.ok){\
document.getElementById('mainContent').style.display='none';\
document.getElementById('rebootScreen').style.display='block';\
document.getElementById('rebootTitle').textContent='Config Imported';\
document.getElementById('rebootMsg').textContent='The device is rebooting to apply the new configuration.';\
var c=5;var el=document.getElementById('countdown');\
var t=setInterval(function(){c--;if(c>0){el.textContent=c;}else{el.textContent='...';fetch('/api/status',{cache:'no-store'}).then(function(r){if(r.ok){clearInterval(t);window.location.href='/';}}).catch(function(){});}},1000);\
}else{\
setSt('importStatus','#F87171',d.msg||'Import failed');\
}\
}).catch(function(e){setSt('importStatus','#F87171',(e&&e.message==='AUTH')?'Session expired — sign in again at /':'Import failed');});\
};\
r.readAsText(f);\
}\
</script>\
"

/* Danger Zone section - uses %s for: web_bind_ap_chk, web_bind_sta_chk, web_bind_vpn_chk.
 * ETH_UPLINK variant labels the uplink checkbox "ETH" instead of "STA". */
#define CONFIG_CHUNK_DANGER_COMMON_HEAD "\
<div style='margin-top: 24px; padding: 16px; background: rgba(245,158,11,0.08); border: 1px solid rgba(245,158,11,0.32); border-radius: 12px;'>\
<h2 style='color: #FBBF24; margin: 0 0 8px 0; border: none; padding: 0;'>Danger Zone</h2>\
<h3 style='font-size:13px;color:#FAFAFA;margin:8px 0 6px;'>Web UI Access</h3>\
<p style='margin-bottom:12px;color:#94A3B8;font-size:12.5px;'>Restrict which network interface can reach the web UI. Unchecking the interface you are currently using will lock you out (re-enable via console: <code>web_ui bind all</code>).</p>\
<form action='' method='GET'>\
<input type='hidden' name='web_bind_save' value='1'/>\
<table>\
<tr><td style='color:#F87171;font-weight:600;'>Interfaces</td><td>\
<label style='margin-right:12px;color:#FAFAFA;'><input type='checkbox' name='web_bind_ap' value='1' %s> AP</label>"

#define CONFIG_CHUNK_DANGER_COMMON_TAIL "\
<label style='color:#FAFAFA;'><input type='checkbox' name='web_bind_vpn' value='1' %s> VPN</label>\
</td></tr>\
<tr><td></td><td><button type='button' class='red-button' onclick='var f=this.form;uiConfirm(\"Restricting access may lock you out. Continue?\",function(){f.submit();},\"Web UI Access\");'>Save</button></td></tr>\
</table>\
</form>\
<h3 style='font-size:13px;color:#FBBF24;margin:20px 0 6px;'>Disable Web Interface</h3>\
<p style='margin-bottom:12px;color:#CBD5E1;font-size:12.5px;'>Disables the web interface completely. Re-enable via console: <code>web_ui enable</code>.</p>\
<form action='/config' method='GET' id='disForm'>\
<table>\
<tr><td style='color:#F87171;font-weight:600;'>Disable</td>\
<td><input type='hidden' name='disable_interface' value='Disable'/><button type='button' class='red-button' onclick='uiConfirm(\"Disable the web interface? Re-enable only via USB serial console.\",function(){document.getElementById(\"disForm\").submit();},\"Disable Web UI\");'>Disable</button></td></tr>\
</table>\
</form>\
</div>\
<div style='margin-top: 24px; text-align: center;'>\
<a href='/' class='btn-secondary' style='padding: 8px 20px; display: inline-flex; align-items: center; text-decoration: none;'>Back to Overview</a>\
</div>"

#if CONFIG_ETH_UPLINK
/* ETH_UPLINK: uplink checkbox labeled "ETH" (maps to RC_BIND_STA / web_bind_sta) */
#define CONFIG_CHUNK_DANGER \
    CONFIG_CHUNK_DANGER_COMMON_HEAD \
    "<label style='margin-right:12px;color:#FAFAFA;'><input type='checkbox' name='web_bind_sta' value='1' %s> ETH</label>" \
    CONFIG_CHUNK_DANGER_COMMON_TAIL
#else
/* STA variant */
#define CONFIG_CHUNK_DANGER \
    CONFIG_CHUNK_DANGER_COMMON_HEAD \
    "<label style='margin-right:12px;color:#FAFAFA;'><input type='checkbox' name='web_bind_sta' value='1' %s> STA</label>" \
    CONFIG_CHUNK_DANGER_COMMON_TAIL
#endif


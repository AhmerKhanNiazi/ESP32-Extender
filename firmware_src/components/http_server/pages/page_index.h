/* Index page templates */
#include "router_config.h"

#if CONFIG_ETH_UPLINK
#define INDEX_TITLE "ESP32 NAT Router (LAN)"
#else
#define INDEX_TITLE "ESP32 NAT Router"
#endif

/* Index Page - Chunked for streaming */
#define INDEX_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>" INDEX_TITLE "</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* {\
box-sizing: border-box;\
margin: 0;\
padding: 0;\
}\
\
body {\
font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;\
background: linear-gradient(135deg, #05070A 0%, #0E131B 100%);\
color: #e0e0e0;\
padding: 1rem;\
min-height: 100vh;\
line-height: 1.6;\
}\
\
h1 {\
font-size: 1.75rem;\
font-weight: 600;\
color: #3B82F6;\
margin-bottom: 0.5rem;\
text-align: center;\
text-shadow: none;\
}\
\
h2 {\
font-size: 1.25rem;\
font-weight: 500;\
color: #3B82F6;\
margin: 1.5rem 0 1rem 0;\
}\
\
#container {\
max-width: 600px;\
margin: 0 auto;\
padding: 1.5rem;\
background: rgba(14, 19, 27, 0.92);\
border-radius: 16px;\
box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4);\
backdrop-filter: blur(10px);\
}\
\
.status-table {\
background: rgba(21, 28, 39, 0.72);\
border-radius: 12px;\
padding: 1rem;\
margin: 1rem 0;\
border: 1px solid rgba(59,130,246,0.12);\
}\
\
.status-table table {\
width: 100%;\
border-collapse: collapse;\
}\
\
.status-table td {\
padding: 0.75rem 0.5rem;\
font-size: 0.95rem;\
border-bottom: 1px solid rgba(255, 255, 255, 0.05);\
}\
\
.status-table tr:last-child td {\
border-bottom: none;\
}\
\
.status-table td:first-child {\
color: #888;\
text-align: right;\
padding-right: 1rem;\
width: 45%;\
font-size: 0.9rem;\
}\
\
.status-table td:last-child {\
color: #e0e0e0;\
font-weight: 500;\
}\
\
.button-container {\
display: grid;\
grid-template-columns: 1fr 1fr;\
gap: 1rem;\
margin: 2rem 0 1rem 0;\
}\
\
.nav-button {\
background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);\
color: #fff;\
border: none;\
border-radius: 12px;\
padding: 1.25rem 1rem;\
font-size: 1rem;\
font-weight: 600;\
text-decoration: none;\
display: flex;\
align-items: center;\
justify-content: center;\
cursor: pointer;\
transition: all 0.3s ease;\
box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4);\
text-align: center;\
}\
\
.nav-button:hover {\
transform: translateY(-2px);\
box-shadow: 0 6px 20px rgba(102, 126, 234, 0.6);\
}\
\
.nav-button:active {\
transform: translateY(0);\
}\
\
@media (max-width: 600px) {\
body {\
padding: 0.5rem;\
}\
\
#container {\
padding: 1rem;\
border-radius: 12px;\
}\
\
h1 {\
font-size: 1.5rem;\
}\
\
h2 {\
font-size: 1.1rem;\
}\
\
.button-container {\
grid-template-columns: 1fr;\
gap: 0.75rem;\
}\
\
.status-table td {\
padding: 0.5rem 0.25rem;\
font-size: 0.85rem;\
}\
\
.status-table td:first-child {\
width: 50%;\
font-size: 0.8rem;\
}\
}\
\\
body{background:#08090A;background-image:none;color:#E6EAF0;font-family:Inter,-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;font-size:14px;line-height:1.5;font-variant-numeric:tabular-nums;}\
h1{color:#E6EAF0;font-size:1.35rem;font-weight:600;letter-spacing:-0.02em;text-shadow:none;margin-bottom:0.35rem;}\
h2{color:#E6EAF0;font-size:1.05rem;font-weight:600;letter-spacing:-0.01em;margin:1.25rem 0 0.65rem 0;}\
h3{color:#9CA3AF;font-size:0.85rem;font-weight:600;}\
#container,.card,.section{background:#101215;border:1px solid rgba(255,255,255,0.07);border-radius:10px;box-shadow:0 8px 28px rgba(0,0,0,0.4);backdrop-filter:none;}\
.status-table,.info-box,.form-section,.rule-list,.table-wrap{background:#171A1F;border:1px solid rgba(255,255,255,0.06);border-radius:8px;}\
.status-table td:first-child{color:#9CA3AF;font-weight:500;}\
.status-table td{border-bottom:1px solid rgba(255,255,255,0.06);padding:0.6rem 0.5rem;}\
input[type=text],input[type=password],input[type=number],select,textarea{background:#0C0E11;color:#E6EAF0;border:1px solid rgba(255,255,255,0.10);border-radius:6px;padding:0.55rem 0.75rem;min-height:40px;font-variant-numeric:tabular-nums;}\
input:focus,select:focus,textarea:focus{outline:2px solid #3B82F6;outline-offset:1px;border-color:#3B82F6;box-shadow:none;}\
button,input[type=submit],.ok-button,.btn,a.btn,a.button{background:#3B82F6;color:#FFFFFF;font-weight:500;border:1px solid #3B82F6;border-radius:6px;box-shadow:none;min-height:40px;padding:0.55rem 1rem;transition:background 120ms ease;}\
button:hover,input[type=submit]:hover,.ok-button:hover,.btn:hover,a.btn:hover{background:#2563EB;border-color:#2563EB;transform:none;opacity:1;}\
.red-button{background:rgba(239,68,68,0.14);color:#F87171;border:1px solid rgba(239,68,68,0.35);border-radius:6px;box-shadow:none;min-height:40px;}\
.red-button:hover{background:rgba(239,68,68,0.24);}\
.btn-secondary,.secondary,a.nav-link{background:#171A1F;color:#E6EAF0;border:1px solid rgba(255,255,255,0.12);border-radius:6px;}\
.btn-secondary:hover,.secondary:hover,a.nav-link:hover{background:#1F242B;}\
a{color:#60A5FA;text-decoration:none;}\
a:hover{color:#93C5FD;}\
</style>\
<body>\
<div id='container'>\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;'>\
<div style='display: flex; align-items: center;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>" INDEX_TITLE "</h1>\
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
<a href='/setup' class='nav-button'>🚀 Getting Started</a>\
<a href='/scan' class='nav-button'>📡 WiFi Scan</a>\
<a href='/config' class='nav-button'>⚙️ Configuration</a>\
<a href='/mappings' class='nav-button'>🔀 Mappings</a>\
<a href='/firewall' class='nav-button'>🛡️ Firewall</a>\
<a href='/vpn' class='nav-button'>🔒 VPN</a>\
</div>"
#else
#define INDEX_CHUNK_BUTTONS "\
<div class='button-container'>\
<a href='/config' class='nav-button'>⚙️ Configuration</a>\
<a href='/mappings' class='nav-button'>🔀 Mappings</a>\
<a href='/firewall' class='nav-button'>🛡️ Firewall</a>\
<a href='/vpn' class='nav-button'>🔒 VPN</a>\
</div>"
#endif
/* Auth UI streamed here */

#define INDEX_CHUNK_TAIL "\
<div style='margin-top: 2rem; padding-top: 1rem; border-top: 1px solid rgba(255, 255, 255, 0.1); text-align: center;'>\
<span style='color: #666; font-size: 0.75rem; font-family: monospace;'>v%s | Build: %s %s | ESP-IDF: "\
IDF_VER\
" | <a href='https://github.com/martin-ger/esp32_nat_router' target='_blank' rel='noopener' style='color: #3B82F6; text-decoration: none;'>Source</a></span>\
</div>\
</div>\
</body>\
</html>"


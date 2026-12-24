/* WiFi Scan page templates */
#include "router_config.h"

#if !CONFIG_ETH_UPLINK
/* WiFi Scan Page */
#define SCAN_PAGE "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<meta http-equiv='refresh' content='%d'>\
<title>WiFi Scan</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body {\
font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;\
background: linear-gradient(135deg, #05070A 0%%, #0E131B 100%%);\
color: #e0e0e0; padding: 1rem; min-height: 100vh; line-height: 1.6;\
}\
h1 { font-size: 1.5rem; font-weight: 600; color: #3B82F6; margin-bottom: 1rem; text-shadow: none; }\
#container { max-width: 700px; margin: 0 auto; padding: 1.5rem; background: rgba(14, 19, 27, 0.92); border-radius: 16px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4); }\
.data-table { width: 100%%; border-collapse: collapse; margin: 1rem 0; background: rgba(21, 28, 39, 0.72); border-radius: 12px; overflow: hidden; border: 1px solid rgba(59,130,246,0.12); }\
.data-table thead { background: rgba(59,130,246,0.12); }\
.data-table th { padding: 0.75rem 0.5rem; text-align: left; font-weight: 600; color: #3B82F6; font-size: 0.9rem; }\
.data-table td { padding: 0.75rem 0.5rem; border-bottom: 1px solid rgba(255, 255, 255, 0.05); font-size: 0.9rem; }\
.data-table tbody tr:last-child td { border-bottom: none; }\
.data-table tbody tr:hover { background: rgba(56, 189, 248, 0.05); }\
.signal-bars { display: inline-flex; align-items: flex-end; gap: 2px; height: 16px; vertical-align: middle; }\
.signal-bars .bar { width: 4px; border-radius: 1px; background: #444; }\
.signal-bars .bar.active.signal-excellent { background: #4caf50; }\
.signal-bars .bar.active.signal-good { background: #8bc34a; }\
.signal-bars .bar.active.signal-fair { background: #ffc107; }\
.signal-bars .bar.active.signal-weak { background: #ff9800; }\
.signal-bars .bar.active.signal-poor { background: #f44336; }\
.connect-button { background: linear-gradient(135deg, #667eea 0%%, #764ba2 100%%); color: #fff; border: none; border-radius: 6px; padding: 0.4rem 0.8rem; font-size: 0.8rem; font-weight: 600; cursor: pointer; text-decoration: none; display: inline-block; }\
.connect-button:hover { transform: translateY(-1px); box-shadow: 0 4px 12px rgba(102, 126, 234, 0.4); }\
.refresh-note { color: #888; font-size: 0.8rem; margin-bottom: 1rem; }\
@keyframes pulse { 0%%, 100%% { opacity: 1; } 50%% { opacity: 0.5; } }\
@media (max-width: 600px) { body { padding: 0.5rem; } #container { padding: 1rem; } .data-table th, .data-table td { padding: 0.5rem 0.25rem; font-size: 0.8rem; } }\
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
<h1 style='margin: 0;'>WiFi Scan</h1>\
</div>\
</div>\
<p class='refresh-note'>Auto-refreshes every 15 seconds. Found %d networks.</p>\
<table class='data-table'>\
<thead>\
<tr>\
<th>SSID</th>\
<th>Signal</th>\
<th>Ch</th>\
<th>Security</th>\
%s\
</tr>\
</thead>\
<tbody>\
%s\
</tbody>\
</table>\
<div style='margin-top: 2rem; text-align: center;'>\
<a href='/' style='padding: 0.75rem 2rem; background: linear-gradient(135deg, #667eea 0%%, #764ba2 100%%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.95rem; font-weight: 600;'>🏠 Home</a>\
</div>\
</div>\
</body>\
</html>\
"
#endif /* !CONFIG_ETH_UPLINK */

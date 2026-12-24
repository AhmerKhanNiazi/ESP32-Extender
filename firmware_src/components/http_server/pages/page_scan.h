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

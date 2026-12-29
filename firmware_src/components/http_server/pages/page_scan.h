/* WiFi Scan page templates */
#include "router_config.h"
#include "ui_shell.h"

#if !CONFIG_ETH_UPLINK
/* WiFi Scan Page */
#define SCAN_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=5'>\
<meta charset='UTF-8'>\
<title>WiFi Scan</title>\
<link rel='icon' href='favicon.png'>\
</head>"

#define SCAN_STYLE "<style>.signal-bars{display:inline-flex;align-items:flex-end;gap:2px;height:16px;vertical-align:middle;}.signal-bars .bar{width:4px;border-radius:1px;background:#27272A;}.signal-bars .bar.active.signal-excellent{background:#22C55E;}.signal-bars .bar.active.signal-good{background:#4ADE80;}.signal-bars .bar.active.signal-fair{background:#F59E0B;}.signal-bars .bar.active.signal-weak{background:#FB923C;}.signal-bars .bar.active.signal-poor{background:#EF4444;}.connect-button{background:#FAFAFA;color:#09090B;border:1px solid #FAFAFA;border-radius:6px;padding:6px 12px;font-size:12.5px;font-weight:600;cursor:pointer;text-decoration:none;display:inline-block;}.refresh-note{color:#94A3B8;font-size:12.5px;margin-bottom:0;}.scan-bar{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap;margin:8px 0 12px;}.ch-pill{display:inline-flex;align-items:center;padding:4px 10px;border-radius:999px;background:rgba(34,197,94,0.12);border:1px solid rgba(34,197,94,0.32);color:#4ADE80;font-size:12px;font-weight:600;}</style>\
<body>" UI_SHELL_BODY_START "<h1>WiFi Scan</h1>"

#define SCAN_BODY "\
<div id='scanLive'>\
<div class='scan-bar'>\
<p class='refresh-note'>Found %d networks.</p>\
<span class='ch-pill'>Best 2.4 GHz: Ch %d</span>\
<div style='display:flex;gap:8px;'><button type='button' class='btn-secondary' onclick='scanNow()' style='min-height:36px;padding:6px 12px;font-size:12.5px;'>Refresh</button><button type='button' class='btn-secondary' id='scanPauseBtn' onclick='toggleScan()' style='min-height:36px;padding:6px 12px;font-size:12.5px;'>Pause</button></div>\
</div>\
<div class='table-scroll'><table class='data-table'>\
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
</table></div>\
</div>\
<script>var sPaused=false,sTimer=null;function scanNow(){if(document.hidden)return;fetch('/scan',{cache:'no-store'}).then(function(r){return r.ok?r.text():'';}).then(function(h){if(!h)return;var doc=new DOMParser().parseFromString(h,'text/html');var n=doc.getElementById('scanLive'),o=document.getElementById('scanLive');if(n&&o){o.replaceWith(n);var b=document.getElementById('scanPauseBtn');if(b)b.textContent=sPaused?'Resume':'Pause';}}).catch(function(){});}function toggleScan(){sPaused=!sPaused;var b=document.getElementById('scanPauseBtn');if(b)b.textContent=sPaused?'Resume':'Pause';}sTimer=setInterval(function(){if(!sPaused)scanNow();},%d*1000);</script>\
<div style='margin-top: 24px; text-align: center;'>\
<a href='/' class='btn-secondary' style='padding: 8px 20px; display: inline-flex; align-items: center; text-decoration: none;'>Back to Overview</a>\
</div>" UI_SHELL_BODY_END "\
</body>\
</html>\
"
#endif /* !CONFIG_ETH_UPLINK */

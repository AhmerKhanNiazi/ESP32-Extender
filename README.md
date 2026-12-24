# ESP32 Wi-Fi Extender (NAT Router + Online OTA Workbench)

Standalone ESP32 Wi-Fi Repeater / NAT Router toolkit using prebuilt `esp32_nat_router` firmware (`v2.5.0`) with a hardened local Web Workbench, **Online OTA updates**, firewall/ACL isolation, and 1-click USB flashing.

## Quick Start
1. Install Silicon Labs **CP210x** (or **CH340**) USB-to-UART driver if no ESP32 COM port appears.
2. Run **`setup.bat`** once to create `.venv` and install `requirements.txt` (`esptool`, `pyserial`, `fastapi`, `uvicorn`, `httpx`).
3. Run **`start_ui.bat`** to launch the local Web Workbench at `http://127.0.0.1:8787` (strictly localhost).

### CLI Launchers (Optional)
- **`flash_extender.bat`** — flash firmware & configure over USB (`--erase`, `--default-only`).
- **`configure_wifi.bat`** — update Wi-Fi credentials & hardening over USB (`--hostname`, `--ap-ip`, `--ap-auth`, `--watchdog`, `--led-gpio`, `--dns`, `--web-bind`, `--no-isolate-lan`, `--lockdown-web-ui`).

## Online OTA Update Flow (Wireless, No USB Needed)
1. Open the **Online OTA** tab in the Workbench.
2. Click **Check Online Updates** to compare local `firmware/build_info.txt` against the allowlisted upstream repo (`martin-ger/esp32_nat_router`).
3. Click **Download & Verify** to fetch the latest binary, verify ESP32 magic byte (`0xE9`), size bounds, and SHA-256 checksum, and atomically update `firmware/` (with `.bak` backup).
4. Connect to the ESP32 Extender Wi-Fi, enter the ESP32 LAN IP (`192.168.4.1` or `192.168.5.1`) + Admin Password, and click **Push Wireless OTA**.

## Security & Performance Defaults
| Setting | CLI Command | Purpose |
|---------|-------------|---------|
| Reconnect Watchdog | `set_watchdog 120` | Auto-reboots if upstream Wi-Fi drops for 120s |
| Blue Status LED | `set_led_gpio 2` | Visual Wi-Fi link indicator on GPIO2 |
| Fast DNS | `set_ap_dns 1.1.1.1` | Lower DNS latency for AP clients |
| Wi-Fi Auth | `set_ap_auth wpa2wpa3` | WPA2/WPA3 mixed security (`wpa3` recommended for SAE + PMF) |
| Remote Console | `remote_console disable` | Disables network SSH CLI by default |
| Web UI Hardening | `web_ui bind ap` | Restricts admin UI strictly to AP interface (blocks STA side) |
| LAN Isolation ACL | `acl to_ap ... deny` | Blocks AP clients from scanning/reaching RFC1918 LAN (`192.168.x`, `10.x`, `172.16.x`); keeps `from_ap` clear so DHCP/replies work |
| Exam Lockdown | `web_ui disable` | Optional mode: closes HTTP port 80 & SSH completely (zero open admin ports) |

### Workbench AppSec Hardening
- Per-process CSPRNG `X-Workbench-Token` CSRF protection (constant-time `hmac.compare_digest`) + strict `Origin` check on all mutating endpoints.
- Strict `Host` header allowlist (anti-DNS-rebinding).
- SSRF protection on `/api/esp/probe` & `/api/ota/push` (RFC1918 private LAN & `*.local` only).
- Serial CLI control-character rejection (anti-command-injection).
- Allowlisted OTA upstream repo & branch.
- Strict `Content-Security-Policy`, `X-Frame-Options: DENY`, `X-Content-Type-Options: nosniff`, `Referrer-Policy: no-referrer`, and `Cache-Control: no-store`.

### Honest Hardware Limits (Important)
- ESP32's built-in `esp32_nat_router` Web UI runs over plain **HTTP** (no TLS). Always use **Exam Lockdown** (`web_ui disable`) during untrusted demos/exams, and re-enable via USB when needed.
- Physical USB access can dump flash unless irreversible ESP32 **Flash Encryption + Secure Boot eFuses** are burned.

## Running Tests & Security Audit Suite
```bat
.venv\Scripts\python.exe -m unittest discover -s tests -v
```

## Credits
- Upstream firmware: [martin-ger/esp32_nat_router](https://github.com/martin-ger/esp32_nat_router)

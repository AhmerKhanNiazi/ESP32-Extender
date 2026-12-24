# ESP32 Wi-Fi Extender (NAT Router + Online OTA Workbench)

Standalone ESP32 Wi-Fi Repeater / NAT Router toolkit using prebuilt `esp32_nat_router` firmware (`v2.5.0`) with a local Web Workbench, **Online OTA updates**, security hardening, and 1-click USB flashing.

## Quick Start
1. Install Silicon Labs **CP210x** (or **CH340**) USB-to-UART driver if no ESP32 COM port appears.
2. Run **`setup.bat`** once to create `.venv` and install `requirements.txt` (`esptool`, `pyserial`, `fastapi`, `uvicorn`, `httpx`).
3. Run **`start_ui.bat`** to launch the local Web Workbench at `http://127.0.0.1:8787` (bound strictly to localhost — never exposed to LAN).

### CLI Launchers (Optional)
- **`flash_extender.bat`** — flash firmware & configure over USB (`--erase`, `--default-only`).
- **`configure_wifi.bat`** — update Wi-Fi credentials & optimizations over USB (`--hostname`, `--ap-ip`, `--ap-auth`, `--watchdog`, `--led-gpio`, `--dns`, `--web-bind`).

## Online OTA Update Flow (Wireless, No USB Needed)
1. Open the **Online OTA** tab in the Workbench.
2. Click **Check Online Updates** to compare local `firmware/build_info.txt` against `martin-ger/esp32_nat_router` on GitHub.
3. Click **Download & Verify** to fetch the latest binary, verify ESP32 magic byte (`0xE9`), size bounds, and SHA-256 checksum, and atomically update `firmware/` (with `.bak` backup).
4. Connect to the ESP32 Extender Wi-Fi, enter the ESP32 IP (`192.168.4.1` or `192.168.5.1`) + Admin Password, and click **Push Wireless OTA**.

## Security & Performance Defaults
| Setting | CLI Command | Purpose |
|---------|-------------|---------|
| Reconnect Watchdog | `set_watchdog 120` | Auto-reboots if upstream Wi-Fi drops for 120s |
| Blue Status LED | `set_led_gpio 2` | Visual Wi-Fi link indicator on GPIO2 |
| Fast DNS | `set_ap_dns 1.1.1.1` | Lower DNS latency for AP clients |
| Wi-Fi Auth | `set_ap_auth wpa2wpa3` | WPA2/WPA3 mixed security (`wpa2`, `wpa3`, `wpa2wpa3`) |
| Web UI Hardening | `web_ui bind ap` | Restricts admin UI strictly to AP interface (blocks STA side) |

## Multiple ESP32 Extenders
Use the **Extender 1** / **Extender 2** preset toggle in the Workbench (or `--hostname` / `--ap-ip` in CLI):
- **Extender 1:** `ESP32 Extender` · `esp32-extender-1` · `192.168.4.1`
- **Extender 2:** `ESP32 Extender 2` · `esp32-extender-2` · `192.168.5.1`

## Security Notes
- `.env`, `.env.*`, keys, certs, logs, and `.bak` files are excluded via `.gitignore`.
- Passwords use hidden input (`getpass` / masked Web inputs) and are redacted from all logs.
- Run unit tests anytime with: `.venv\Scripts\python.exe -m unittest discover -s tests -v`

## Credits
- Upstream firmware: [martin-ger/esp32_nat_router](https://github.com/martin-ger/esp32_nat_router)

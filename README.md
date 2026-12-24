# ESP32 Wi-Fi Extender (NAT Router)

Standalone ESP32 Wi-Fi Repeater / NAT Router setup using prebuilt `esp32_nat_router` firmware (`v2.5.0`) with 1-click flashing, secure serial configuration, and reliability optimizations.

## Quick Setup
1. Install Silicon Labs **CP210x** (or **CH340**) USB-to-UART driver if no ESP32 COM port appears.
2. Run **`setup.bat`** once to create `.venv` and install `esptool` + `pyserial`.
3. Run **`flash_extender.bat`** to flash firmware and configure Wi-Fi + optimizations (passwords are entered hidden via `getpass`).
   - Add `--erase` for a clean full flash erase before flashing.
   - Add `--default-only` to flash unconfigured default firmware (`ESP32_NAT_Router` open AP at `http://192.168.4.1`).

## Reconfigure & Optimize Over USB Serial
Run **`configure_wifi.bat`** anytime (auto-detects the ESP32 COM port) to update Wi-Fi credentials and apply optimizations:
```bat
configure_wifi.bat
```
Or pass options directly (no passwords on command line):
```bat
configure_wifi.bat --hostname esp32-extender-2 --ap-ip 192.168.5.1 --ap-ssid "ESP32 Extender 2"
```

### Optimizations Enabled by Default
| Setting | CLI Command | Purpose |
|---------|-------------|---------|
| Reconnect Watchdog | `set_watchdog 120` | Auto-reboots if upstream Wi-Fi drops for 120s |
| Blue Status LED | `set_led_gpio 2` | Visual Wi-Fi link indicator on GPIO2 |
| Fast DNS | `set_ap_dns 1.1.1.1` | Lower DNS latency for connected clients |
| Web UI Hardening | `web_ui bind ap` | Restricts admin UI strictly to AP interface (blocks STA side) |

Use `--no-optimize` to skip these defaults, or customize via `--watchdog`, `--led-gpio`, `--dns`, and `--web-bind`.

## Multiple ESP32 Extenders (Avoid Conflicts)
When running more than one ESP32 extender in the same area, give each board a unique AP SSID (or matching password), unique hostname (`--hostname`), and unique AP subnet IP (`--ap-ip`, e.g. `192.168.4.1` and `192.168.5.1`).

## Security Notes
- Never commit `.env`, Wi-Fi credentials, keys, or serial logs (protected by `.gitignore`).
- Both scripts prompt passwords via hidden input (`getpass`) and redact secrets from terminal output.
- Always set a strong Web UI password and keep `web_ui bind ap` enabled so upstream network devices cannot reach the admin panel.

## Credits
- Upstream firmware: [martin-ger/esp32_nat_router](https://github.com/martin-ger/esp32_nat_router)

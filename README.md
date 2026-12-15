# ESP32 Wi-Fi Extender (NAT Router)

Standalone ESP32 Wi-Fi Repeater / NAT Router setup using prebuilt `esp32_nat_router` firmware (`v2.5.0`) with 1-click flashing and serial configuration scripts.

## Quick Setup
1. Install Silicon Labs CP210x (or CH340) USB-to-UART driver if needed.
2. Create a Python venv and install dependencies:
   ```bat
   python -m venv .venv
   .venv\Scripts\pip install esptool pyserial
   ```
3. Run `flash_extender.bat` (or `.venv\Scripts\python.exe flash_extender.py`) and enter your Main Wi-Fi + Extender AP credentials.
4. Connect to the ESP32 AP and open `http://192.168.4.1` (or `http://esp32-nat-router.local`) anytime to switch upstream Wi-Fi networks.

## Reconfigure Wi-Fi Over USB Serial
```bat
.venv\Scripts\python.exe configure_wifi.py COM4 "<STA_SSID>" "<STA_PASS>" "<AP_SSID>" "<AP_PASS>" "<WEB_PASS>"
```

## Credits
- Upstream firmware: [martin-ger/esp32_nat_router](https://github.com/martin-ger/esp32_nat_router)

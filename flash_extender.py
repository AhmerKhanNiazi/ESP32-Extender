import os
import sys
import time
import subprocess
import serial
import serial.tools.list_ports

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FW_DIR = os.path.join(BASE_DIR, "firmware")

DEFAULT_STA_SSID = os.environ.get("STA_SSID", "")
DEFAULT_STA_PASS = os.environ.get("STA_PASS", "")
DEFAULT_AP_SSID = os.environ.get("AP_SSID", "ESP32 Extender")
DEFAULT_AP_PASS = os.environ.get("AP_PASS", "")


def find_esp32_port():
    ports = list(serial.tools.list_ports.comports())
    candidates = []
    for p in ports:
        desc = (p.description or "").lower()
        if "cp210" in desc or "ch340" in desc or "ch341" in desc or "uart" in desc or "usb" in desc:
            candidates.append(p.device)
    if not candidates:
        candidates = [p.device for p in ports if p.device not in ("COM1", "COM3")]
    return candidates[0] if candidates else None


def flash_firmware(port: str):
    cmd = [
        sys.executable, "-m", "esptool",
        "--chip", "esp32",
        "--port", port,
        "--baud", "460800",
        "--before", "default-reset",
        "--after", "hard-reset",
        "write-flash",
        "-z",
        "--flash-mode", "dio",
        "--flash-freq", "40m",
        "--flash-size", "detect",
        "0x1000", os.path.join(FW_DIR, "bootloader.bin"),
        "0x8000", os.path.join(FW_DIR, "partition-table.bin"),
        "0xf000", os.path.join(FW_DIR, "ota_data_initial.bin"),
        "0x20000", os.path.join(FW_DIR, "esp32_nat_router.bin"),
    ]
    print("Flashing ESP32 NAT Router on", port)
    res = subprocess.run(cmd)
    if res.returncode != 0:
        raise RuntimeError(f"esptool failed with exit code {res.returncode}")


def configure_wifi_serial(port: str, sta_ssid: str, sta_pass: str, ap_ssid: str, ap_pass: str):
    print(f"\nWaiting for ESP32 boot on {port}...")
    time.sleep(3)
    with serial.Serial(port, 115200, timeout=1) as ser:
        ser.reset_input_buffer()
        ser.write(b"\r\n")
        time.sleep(0.5)
        for cmd in (
            f'set_sta "{sta_ssid}" "{sta_pass}"\r\n',
            f'set_ap "{ap_ssid}" "{ap_pass}"\r\n',
        ):
            ser.write(cmd.encode("utf-8"))
            time.sleep(1.2)
        out = ser.read_all().decode("utf-8", errors="replace")
        print(out.strip())
        ser.write(b"show\r\n")
        time.sleep(0.8)
        print(ser.read_all().decode("utf-8", errors="replace").strip())


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else find_esp32_port()
    if not port:
        print("ERROR: Koi ESP32 COM port nahi mila!")
        print("Check karein ke Silicon Labs CP210x driver install hai aur ESP32 USB se connected hai.")
        sys.exit(1)

    flash_firmware(port)
    sta_ssid = DEFAULT_STA_SSID or input("Main Wi-Fi SSID: ").strip()
    sta_pass = DEFAULT_STA_PASS or input("Main Wi-Fi Password: ").strip()
    ap_ssid = DEFAULT_AP_SSID or input("Extender AP SSID [ESP32 Extender]: ").strip() or "ESP32 Extender"
    ap_pass = DEFAULT_AP_PASS or input("Extender AP Password (min 8 chars): ").strip()
    configure_wifi_serial(port, sta_ssid, sta_pass, ap_ssid, ap_pass)
    print("\n=== DONE! ===")
    print(f"1. Phone/Laptop se Wi-Fi '{ap_ssid}' connect karein.")
    print("2. Browser mein http://192.168.4.1 (ya http://esp32-nat-router.local) kholein.")
    print("3. Wahan se aap kabhi bhi kisi bhi naye Wi-Fi ko extend kar sakte hain.")


if __name__ == "__main__":
    main()

import argparse
import os
import subprocess
import sys

from configure_wifi import (
    DEFAULT_AP_DNS,
    DEFAULT_LED_GPIO,
    DEFAULT_WATCHDOG_S,
    DEFAULT_WEB_BIND,
    configure_device,
    find_esp32_port,
    prompt_credentials,
)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FW_DIR = os.path.join(BASE_DIR, "firmware")


def erase_flash(port: str):
    cmd = [
        sys.executable, "-m", "esptool",
        "--chip", "esp32",
        "--port", port,
        "--baud", "460800",
        "--before", "default-reset",
        "--after", "no-reset",
        "erase-flash",
    ]
    print(f"Erasing ESP32 flash on {port}...")
    res = subprocess.run(cmd)
    if res.returncode != 0:
        raise RuntimeError(f"esptool erase-flash fail hua (exit code {res.returncode}).")


def flash_firmware(port: str):
    from ota_manager import validate_firmware_binary

    required = ("bootloader.bin", "partition-table.bin", "ota_data_initial.bin", "esp32_nat_router.bin")
    missing = [name for name in required if not os.path.isfile(os.path.join(FW_DIR, name))]
    if missing:
        raise RuntimeError(f"Firmware files missing in firmware/: {', '.join(missing)}")

    bin_path = os.path.join(FW_DIR, "esp32_nat_router.bin")
    with open(bin_path, "rb") as f:
        validate_firmware_binary(f.read())

    last_rc = 1
    for baud in ("460800", "115200"):
        cmd = [
            sys.executable, "-m", "esptool",
            "--chip", "esp32",
            "--port", port,
            "--baud", baud,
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
            "0x20000", bin_path,
        ]
        print(f"Flashing ESP32 NAT Router on {port} (baud {baud})...")
        res = subprocess.run(cmd)
        if res.returncode == 0:
            return
        last_rc = res.returncode
        if baud == "460800":
            print("Retrying flash at safer 115200 baud...")
    raise RuntimeError(f"esptool write-flash fail hua (exit code {last_rc}).")


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Flash prebuilt esp32_nat_router firmware and optionally configure Wi-Fi + optimizations."
    )
    parser.add_argument("-p", "--port", help="Serial port (auto-detected if omitted).")
    parser.add_argument("--erase", action="store_true", help="Erase entire flash before writing firmware.")
    parser.add_argument(
        "--default-only",
        action="store_true",
        help="Flash default unconfigured firmware (skip Wi-Fi serial configuration).",
    )
    parser.add_argument("--sta-ssid", help="Main upstream Wi-Fi SSID.")
    parser.add_argument("--ap-ssid", help="Extender SoftAP SSID (default: ESP32 Extender).")
    parser.add_argument("--hostname", default="", help="Unique mDNS/DHCP hostname.")
    parser.add_argument("--ap-ip", default="", help="Custom AP IP (e.g. 192.168.5.1).")
    parser.add_argument("--watchdog", type=int, default=DEFAULT_WATCHDOG_S)
    parser.add_argument("--led-gpio", default=DEFAULT_LED_GPIO)
    parser.add_argument("--dns", default=DEFAULT_AP_DNS)
    parser.add_argument("--web-bind", default=DEFAULT_WEB_BIND, choices=["ap", "sta", "vpn", "all", "ap,sta"])
    parser.add_argument("--no-optimize", action="store_true")
    return parser.parse_args(argv)


def main():
    args = parse_args()
    try:
        port = args.port or find_esp32_port()
        if not port:
            print("ERROR: Koi ESP32 COM port nahi mila!")
            print("Check karein ke Silicon Labs CP210x / CH340 driver install hai aur ESP32 USB se connected hai.")
            sys.exit(1)

        if args.erase:
            erase_flash(port)
        flash_firmware(port)

        if args.default_only:
            print("\n=== DONE (DEFAULT MODE)! ===")
            print("1. Phone/Laptop se open Wi-Fi 'ESP32_NAT_Router' connect karein.")
            print("2. Browser mein http://192.168.4.1 (ya http://esp32-nat-router.local) kholein.")
            print("3. Wahan se apna Main Wi-Fi, Extender AP password aur Web UI settings save karein.")
            return

        if args.watchdog < 0 or args.watchdog > 65535:
            raise ValueError("Watchdog timeout 0 se 65535 seconds ke darmiyan hona chahiye.")

        sta_ssid, sta_pass, ap_ssid, ap_pass, web_pass = prompt_credentials(args.sta_ssid, args.ap_ssid)
        configure_device(
            port=port,
            sta_ssid=sta_ssid,
            sta_pass=sta_pass,
            ap_ssid=ap_ssid,
            ap_pass=ap_pass,
            web_pass=web_pass,
            watchdog_s=args.watchdog,
            led_gpio=args.led_gpio,
            ap_dns=args.dns,
            web_bind=args.web_bind,
            hostname=args.hostname,
            ap_ip=args.ap_ip,
            apply_optimizations=not args.no_optimize,
            restart_after=True,
        )
        ap_host = args.ap_ip or "192.168.4.1"
        print("\n=== DONE! ===")
        print(f"1. Phone/Laptop se Wi-Fi '{ap_ssid}' connect karein.")
        print(f"2. Browser mein http://{ap_host} kholein.")
        print("3. Wahan se aap kabhi bhi kisi bhi naye Wi-Fi ko extend kar sakte hain.")
    except (ValueError, RuntimeError) as exc:
        print(f"ERROR: {exc}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nCancelled.")
        sys.exit(130)


if __name__ == "__main__":
    main()

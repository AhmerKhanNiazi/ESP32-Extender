import argparse
import getpass
import re
import sys
import time
import serial
import serial.tools.list_ports

PROMPT = b"esp32>"
DEFAULT_WATCHDOG_S = 120
DEFAULT_LED_GPIO = "2"
DEFAULT_AP_DNS = "1.1.1.1"
DEFAULT_WEB_BIND = "ap"


def find_esp32_port():
    ports = list(serial.tools.list_ports.comports())
    candidates = []
    for p in ports:
        desc = (p.description or "").lower()
        if any(k in desc for k in ("cp210", "ch340", "ch341", "uart", "usb")):
            candidates.append(p.device)
    if not candidates:
        candidates = [p.device for p in ports if p.device not in ("COM1", "COM3")]
    return candidates[0] if candidates else None


def quote_arg(value: str) -> str:
    escaped = value.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{escaped}"'


def redact_output(text: str, secrets) -> str:
    out = text
    for secret in secrets:
        if secret:
            out = out.replace(secret, "<REDACTED>")
    out = re.sub(r"(?i)(Password:\s*).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(passwd\s+).+", r"\1<REDACTED>", out)
    return out


def wait_for_prompt(ser: serial.Serial, timeout: float = 10.0) -> bool:
    deadline = time.time() + timeout
    buf = b""
    ser.reset_input_buffer()
    ser.write(b"\r\n")
    last_ping = time.time()
    while time.time() < deadline:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            buf += chunk
            if PROMPT in buf:
                return True
        if time.time() - last_ping >= 1.5:
            ser.write(b"\r\n")
            last_ping = time.time()
    return False


def send_cli(ser: serial.Serial, cmd: str, wait_s: float = 1.5) -> str:
    ser.reset_input_buffer()
    ser.write((cmd + "\r\n").encode("utf-8"))
    deadline = time.time() + wait_s
    buf = b""
    while time.time() < deadline:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            buf += chunk
            if PROMPT in buf:
                break
    return buf.decode("utf-8", errors="replace").strip()


def validate_ap_password(ap_pass: str) -> str:
    if len(ap_pass) < 8:
        raise ValueError("Extender AP password kam az kam 8 characters ka hona chahiye (WPA2 requirement).")
    return ap_pass


def configure_device(
    port: str,
    sta_ssid: str,
    sta_pass: str,
    ap_ssid: str,
    ap_pass: str,
    web_pass: str = "",
    watchdog_s: int = DEFAULT_WATCHDOG_S,
    led_gpio: str = DEFAULT_LED_GPIO,
    ap_dns: str = DEFAULT_AP_DNS,
    web_bind: str = DEFAULT_WEB_BIND,
    hostname: str = "",
    ap_ip: str = "",
    apply_optimizations: bool = True,
    restart_after: bool = True,
):
    secrets = [sta_pass, ap_pass, web_pass]
    commands = [
        (f"set_sta {quote_arg(sta_ssid)} {quote_arg(sta_pass)}", f'set_sta "{sta_ssid}" "<REDACTED>"'),
        (f"set_ap {quote_arg(ap_ssid)} {quote_arg(ap_pass)}", f'set_ap "{ap_ssid}" "<REDACTED>"'),
    ]
    if web_pass:
        commands.append(
            (f"set_router_password {quote_arg(web_pass)}", 'set_router_password "<REDACTED>"')
        )
    if hostname:
        commands.append((f"set_hostname {quote_arg(hostname)}", f'set_hostname "{hostname}"'))
    if ap_ip:
        commands.append((f"set_ap_ip {ap_ip}", f"set_ap_ip {ap_ip}"))
    if apply_optimizations:
        commands.append((f"set_watchdog {watchdog_s}", f"set_watchdog {watchdog_s}"))
        commands.append((f"set_led_gpio {led_gpio}", f"set_led_gpio {led_gpio}"))
        if ap_dns:
            commands.append((f"set_ap_dns {ap_dns}", f"set_ap_dns {ap_dns}"))
        commands.append((f"web_ui bind {web_bind}", f"web_ui bind {web_bind}"))

    print(f"\nConnecting to ESP32 CLI on {port} (115200 baud)...")
    try:
        with serial.Serial(port, 115200, timeout=0.5) as ser:
            if not wait_for_prompt(ser, timeout=12.0):
                raise RuntimeError(
                    "ESP32 prompt (esp32>) nahi mila. Check karein ke esp32_nat_router firmware flash hai aur koi aur app COM port use nahi kar rahi."
                )

            for raw_cmd, safe_label in commands:
                print(f">>> {safe_label}")
                out = send_cli(ser, raw_cmd, wait_s=2.0)
                if out:
                    print(redact_output(out, secrets))

            print(">>> show config")
            cfg_out = send_cli(ser, "show config", wait_s=2.0)
            if cfg_out:
                print(redact_output(cfg_out, secrets))

            if restart_after:
                print(">>> restart (waiting for boot & Wi-Fi link...)")
                ser.reset_input_buffer()
                ser.write(b"restart\r\n")
                time.sleep(5.5)
                boot_out = ser.read_all().decode("utf-8", errors="replace").strip()
                if boot_out:
                    print(redact_output(boot_out, secrets))
    except serial.SerialException:
        raise RuntimeError(
            f"COM port {port} open nahi ho saka. USB cable, CP210x/CH340 driver check karein aur serial monitor band karein."
        )


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Configure ESP32 NAT Router (Wi-Fi Extender) securely over USB serial."
    )
    parser.add_argument("-p", "--port", help="Serial port (auto-detected if omitted).")
    parser.add_argument("--sta-ssid", help="Main upstream Wi-Fi SSID.")
    parser.add_argument("--ap-ssid", help="Extender SoftAP SSID (default: ESP32 Extender).")
    parser.add_argument("--hostname", default="", help="Unique mDNS/DHCP hostname (e.g. esp32-extender-2).")
    parser.add_argument("--ap-ip", default="", help="Custom AP IP (e.g. 192.168.5.1 for 2nd extender).")
    parser.add_argument(
        "--watchdog",
        type=int,
        default=DEFAULT_WATCHDOG_S,
        help=f"Reconnect watchdog timeout in seconds, 0=off (default: {DEFAULT_WATCHDOG_S}).",
    )
    parser.add_argument(
        "--led-gpio",
        default=DEFAULT_LED_GPIO,
        help=f"Status LED GPIO or 'none' (default: {DEFAULT_LED_GPIO}).",
    )
    parser.add_argument(
        "--dns",
        default=DEFAULT_AP_DNS,
        help=f"DNS server for AP clients, empty for upstream (default: {DEFAULT_AP_DNS}).",
    )
    parser.add_argument(
        "--web-bind",
        default=DEFAULT_WEB_BIND,
        choices=["ap", "sta", "vpn", "all", "ap,sta"],
        help=f"Interfaces allowed to access Web UI (default: {DEFAULT_WEB_BIND}).",
    )
    parser.add_argument(
        "--no-optimize",
        action="store_true",
        help="Skip watchdog, LED, DNS, and Web UI bind hardening commands.",
    )
    parser.add_argument(
        "--no-restart",
        action="store_true",
        help="Do not reboot ESP32 after saving config.",
    )
    return parser.parse_args(argv)


def prompt_credentials(sta_ssid=None, ap_ssid=None):
    sta_ssid = (sta_ssid or input("Main Wi-Fi SSID: ")).strip()
    if not sta_ssid:
        raise ValueError("Main Wi-Fi SSID khaali nahi ho sakta.")
    sta_pass = getpass.getpass("Main Wi-Fi Password (hidden): ")
    ap_ssid = (ap_ssid or input("Extender AP SSID [ESP32 Extender]: ")).strip() or "ESP32 Extender"
    ap_pass = validate_ap_password(getpass.getpass("Extender AP Password (hidden, min 8 chars): "))
    web_pass = getpass.getpass("Web UI Password (hidden, Enter to skip): ")
    return sta_ssid, sta_pass, ap_ssid, ap_pass, web_pass


def main():
    args = parse_args()
    try:
        port = args.port or find_esp32_port()
        if not port:
            print("ERROR: Koi ESP32 COM port nahi mila!")
            print("Check karein ke Silicon Labs CP210x / CH340 driver install hai aur ESP32 USB se connected hai.")
            sys.exit(1)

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
            restart_after=not args.no_restart,
        )
        ap_host = args.ap_ip or "192.168.4.1"
        print("\n=== DONE! ===")
        print(f"1. Phone/Laptop se Wi-Fi '{ap_ssid}' connect karein.")
        print(f"2. Browser mein http://{ap_host} kholein (Web UI sirf '{args.web_bind}' par allowed hai).")
        if not args.no_optimize:
            print(f"3. Optimizations: watchdog={args.watchdog}s, led_gpio={args.led_gpio}, dns={args.dns or 'upstream'}.")
    except (ValueError, RuntimeError) as exc:
        print(f"ERROR: {exc}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nCancelled.")
        sys.exit(130)


if __name__ == "__main__":
    main()

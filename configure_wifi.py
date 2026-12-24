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
DEFAULT_AP_AUTH = "wpa2wpa3"
VALID_AP_AUTH = ("wpa2", "wpa3", "wpa2wpa3")
VALID_WEB_BIND = ("ap", "sta", "vpn", "all", "ap,sta")


def list_serial_ports():
    ports = list(serial.tools.list_ports.comports())
    result = []
    for p in ports:
        desc = p.description or ""
        low = desc.lower()
        likely = any(k in low for k in ("cp210", "ch340", "ch341", "uart", "usb", "ftdi"))
        if not likely and p.device not in ("COM1", "COM3"):
            likely = False
        result.append({
            "device": p.device,
            "description": desc,
            "likely_esp32": likely,
        })
    return result


def find_esp32_port():
    ports = list_serial_ports()
    candidates = [p["device"] for p in ports if p["likely_esp32"]]
    if not candidates:
        candidates = [p["device"] for p in ports if p["device"] not in ("COM1", "COM3")]
    return candidates[0] if candidates else None


def sanitize_cli_value(value: str, field_name: str = "input") -> str:
    if any(ord(ch) < 32 or ord(ch) == 127 for ch in value):
        raise ValueError(f"Control characters (newline/null) are not allowed in {field_name}.")
    return value


def quote_arg(value: str) -> str:
    sanitize_cli_value(value, "CLI argument")
    escaped = value.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{escaped}"'


def redact_output(text: str, secrets=()) -> str:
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
        raise ValueError("Extender AP password must be at least 8 characters (WPA2/WPA3 requirement).")
    return ap_pass


def parse_serial_telemetry(raw_status: str, raw_config: str = "", raw_ota: str = "") -> dict:
    info = {
        "uplink_connected": False,
        "rssi": 0,
        "uplink_ip": "",
        "clients": 0,
        "free_heap": 0,
        "uptime": "",
        "ap_ssid": "",
        "ap_ip": "192.168.4.1",
        "version": "",
    }
    for line in (raw_status or "").splitlines():
        s = line.strip()
        if s.startswith("Uplink AP:"):
            info["uplink_connected"] = "connected" in s.lower() and "not connected" not in s.lower()
            m = re.search(r"(-?\d+)\s*dBm", s)
            if m:
                info["rssi"] = int(m.group(1))
        elif s.startswith("Uplink IP:"):
            ip = s.split(":", 1)[1].strip()
            if ip.lower() != "none":
                info["uplink_ip"] = ip
        elif s.startswith("Connected clients:"):
            m = re.search(r"(\d+)", s)
            if m:
                info["clients"] = int(m.group(1))
        elif s.startswith("Free heap:"):
            m = re.search(r"(\d+)", s)
            if m:
                info["free_heap"] = int(m.group(1))
        elif s.startswith("Uptime:"):
            info["uptime"] = s.split(":", 1)[1].strip().split(" ")[0]
    for line in (raw_config or "").splitlines():
        s = line.strip()
        if "ap_ssid " in s:
            info["ap_ssid"] = s.split("ap_ssid ", 1)[1].strip()
        elif s.startswith("IP Address:"):
            info["ap_ip"] = s.split(":", 1)[1].strip()
    for line in (raw_ota or "").splitlines():
        s = line.strip()
        if s.startswith("Firmware version:"):
            info["version"] = s.split(":", 1)[1].strip()
    return info


def read_device_status(port: str) -> dict:
    try:
        ser = serial.Serial()
        ser.port = port
        ser.baudrate = 115200
        ser.timeout = 0.5
        ser.dtr = False
        ser.rts = False
        ser.open()
        try:
            if not wait_for_prompt(ser, timeout=10.0):
                raise RuntimeError(
                    "ESP32 CLI prompt (esp32>) not detected. Verify firmware is flashed and close any other serial monitor."
                )
            raw_status = redact_output(send_cli(ser, "show status", wait_s=2.0))
            raw_config = redact_output(send_cli(ser, "show config", wait_s=2.0))
            raw_ota = redact_output(send_cli(ser, "show ota", wait_s=2.0))
            telemetry = parse_serial_telemetry(raw_status, raw_config, raw_ota)
            return {
                "port": port,
                "raw_status": raw_status,
                "raw_config": raw_config,
                "raw_ota": raw_ota,
                "telemetry": telemetry,
            }
        finally:
            ser.close()
    except serial.SerialException:
        raise RuntimeError(
            f"Unable to open {port}. Check USB cable, CP210x/CH340 driver, and ensure no other app holds the port."
        )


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
    ap_auth: str = DEFAULT_AP_AUTH,
    hostname: str = "",
    ap_ip: str = "",
    apply_optimizations: bool = True,
    isolate_lan: bool = True,
    lockdown_web_ui: bool = False,
    disable_remote_console: bool = True,
    restart_after: bool = True,
) -> str:
    if ap_auth not in VALID_AP_AUTH:
        raise ValueError(f"Invalid AP auth mode '{ap_auth}'. Use one of: {', '.join(VALID_AP_AUTH)}.")
    if web_bind not in VALID_WEB_BIND:
        raise ValueError(f"Invalid web_bind '{web_bind}'. Use one of: {', '.join(VALID_WEB_BIND)}.")
    if watchdog_s < 0 or watchdog_s > 65535:
        raise ValueError("Watchdog timeout must be between 0 and 65535 seconds.")

    sanitize_cli_value(sta_ssid, "sta_ssid")
    sanitize_cli_value(sta_pass, "sta_pass")
    sanitize_cli_value(ap_ssid, "ap_ssid")
    sanitize_cli_value(ap_pass, "ap_pass")
    sanitize_cli_value(web_pass, "web_pass")
    sanitize_cli_value(hostname, "hostname")
    sanitize_cli_value(ap_ip, "ap_ip")
    sanitize_cli_value(led_gpio, "led_gpio")
    sanitize_cli_value(ap_dns, "ap_dns")

    target_ap_ip = ap_ip or "192.168.4.1"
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
        commands.append((f"set_ap_auth {ap_auth}", f"set_ap_auth {ap_auth}"))
        commands.append((f"set_watchdog {watchdog_s}", f"set_watchdog {watchdog_s}"))
        commands.append((f"set_led_gpio {led_gpio}", f"set_led_gpio {led_gpio}"))
        if ap_dns:
            commands.append((f"set_ap_dns {ap_dns}", f"set_ap_dns {ap_dns}"))
        if disable_remote_console:
            commands.append(("remote_console disable", "remote_console disable"))
        if lockdown_web_ui:
            commands.append(("web_ui disable", "web_ui disable"))
        else:
            commands.append(("web_ui enable", "web_ui enable"))
            commands.append((f"web_ui bind {web_bind}", f"web_ui bind {web_bind}"))
        if isolate_lan:
            # IMPORTANT (per netif_hooks.c):
            #   from_ap = ESP32 -> Clients (MUST stay clear so DHCP/replies to 192.168.4.x work!)
            #   to_ap   = Clients -> ESP32/LAN (filter client-initiated access to RFC1918 LAN)
            commands.append(("acl from_ap clear", "acl from_ap clear"))
            commands.append(("acl to_ap clear", "acl to_ap clear"))
            if not lockdown_web_ui:
                acl_allow_ap = f"acl to_ap IP any {target_ap_ip}/32 allow"
                commands.append((acl_allow_ap, acl_allow_ap))
            for cidr in ("192.168.0.0/16", "10.0.0.0/8", "172.16.0.0/12"):
                rule = f"acl to_ap IP any {cidr} deny"
                commands.append((rule, rule))
            commands.append(("acl to_ap IP any any allow", "acl to_ap IP any any allow"))

    logs = []

    def emit(line: str):
        print(line)
        logs.append(line)

    emit(f"Connecting to ESP32 CLI on {port} (115200 baud)...")
    try:
        with serial.Serial(port, 115200, timeout=0.5) as ser:
            if not wait_for_prompt(ser, timeout=12.0):
                raise RuntimeError(
                    "ESP32 CLI prompt (esp32>) not detected. Verify firmware is flashed and close any other serial monitor."
                )

            for raw_cmd, safe_label in commands:
                emit(f">>> {safe_label}")
                out = send_cli(ser, raw_cmd, wait_s=2.0)
                if out:
                    emit(redact_output(out, secrets))

            emit(">>> show config")
            cfg_out = send_cli(ser, "show config", wait_s=2.0)
            if cfg_out:
                emit(redact_output(cfg_out, secrets))

            if restart_after:
                emit(">>> restart (waiting for boot & Wi-Fi link...)")
                ser.reset_input_buffer()
                ser.write(b"restart\r\n")
                time.sleep(5.5)
                boot_out = ser.read_all().decode("utf-8", errors="replace").strip()
                if boot_out:
                    emit(redact_output(boot_out, secrets))
    except serial.SerialException:
        raise RuntimeError(
            f"Unable to open {port}. Check USB cable, CP210x/CH340 driver, and ensure no other app holds the port."
        )
    return "\n".join(logs)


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
        "--ap-auth",
        default=DEFAULT_AP_AUTH,
        choices=list(VALID_AP_AUTH),
        help=f"SoftAP Wi-Fi security mode (default: {DEFAULT_AP_AUTH}).",
    )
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
        choices=["ap", "sta", "vpn", "all"],
        help=f"Interfaces allowed to access Web UI (default: {DEFAULT_WEB_BIND}; ap,sta also accepted).",
    )
    parser.add_argument(
        "--isolate-lan",
        dest="isolate_lan",
        action="store_true",
        default=True,
        help="Block AP clients from reaching private RFC1918 LAN subnets via ACL (default: enabled).",
    )
    parser.add_argument(
        "--no-isolate-lan",
        dest="isolate_lan",
        action="store_false",
        help="Disable LAN isolation ACL firewall rules.",
    )
    parser.add_argument(
        "--lockdown-web-ui",
        action="store_true",
        help="Exam Lockdown: disable ESP32 HTTP Web UI & SSH remote console completely.",
    )
    parser.add_argument(
        "--no-optimize",
        action="store_true",
        help="Skip watchdog, LED, DNS, WPA2/WPA3, ACL, and Web UI bind hardening commands.",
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
        raise ValueError("Main Wi-Fi SSID cannot be empty.")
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
            print("ERROR: No ESP32 COM port detected. Check USB cable and CP210x/CH340 driver.")
            sys.exit(1)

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
            ap_auth=args.ap_auth,
            hostname=args.hostname,
            ap_ip=args.ap_ip,
            apply_optimizations=not args.no_optimize,
            isolate_lan=args.isolate_lan,
            lockdown_web_ui=args.lockdown_web_ui,
            restart_after=not args.no_restart,
        )
        ap_host = args.ap_ip or "192.168.4.1"
        print("\n=== DONE! ===")
        print(f"1. Phone/Laptop se Wi-Fi '{ap_ssid}' connect karein.")
        print(f"2. Browser mein http://{ap_host} kholein (Web UI sirf '{args.web_bind}' par allowed hai).")
        if not args.no_optimize:
            print(
                f"3. Optimizations: auth={args.ap_auth}, watchdog={args.watchdog}s, "
                f"led_gpio={args.led_gpio}, dns={args.dns or 'upstream'}."
            )
    except (ValueError, RuntimeError) as exc:
        print(f"ERROR: {exc}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nCancelled.")
        sys.exit(130)


if __name__ == "__main__":
    main()

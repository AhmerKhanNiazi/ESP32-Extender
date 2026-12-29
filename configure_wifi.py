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
DEFAULT_WEB_BIND = "ap,sta"
DEFAULT_WEB_PASS = "admin"
DEFAULT_AP_AUTH = "wpa2"
VALID_AP_AUTH = ("wpa2", "wpa3", "wpa2wpa3")
VALID_WEB_BIND = ("ap", "sta", "vpn", "all", "ap,sta")


def list_serial_ports():
    ports = list(serial.tools.list_ports.comports())
    result = []
    for p in ports:
        desc = p.description or ""
        low = desc.lower()
        likely = any(
            k in low
            for k in ("cp210", "ch340", "ch341", "ch910", "uart", "usb", "ftdi", "silicon labs", "jtag", "esp32")
        )
        result.append({
            "device": p.device,
            "description": desc,
            "likely_esp32": likely,
        })
    return result


def find_esp32_port():
    ports = list_serial_ports()
    if not ports:
        return None
    candidates = [p["device"] for p in ports if p["likely_esp32"]]
    if not candidates:
        candidates = [p["device"] for p in ports if p["device"] not in ("COM1",)]
    if not candidates:
        candidates = [p["device"] for p in ports]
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
    out = re.sub(r"(?i)(ap_passwd\s+).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(web_password\s+).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(vpn_privkey\s+).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(vpn_psk\s+).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(rc_hostkey\s+).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(PrivateKey\s*=\s*).+", r"\1<REDACTED>", out)
    out = re.sub(r"(?i)(PresharedKey\s*=\s*).+", r"\1<REDACTED>", out)
    return out


def _open_serial(port: str, timeout: float = 0.25) -> serial.Serial:
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = 115200
    ser.timeout = timeout
    ser.dtr = False
    ser.rts = False
    ser.open()
    return ser


def _drain_serial(ser: serial.Serial, settle_s: float = 0.18):
    deadline = time.time() + settle_s
    while time.time() < deadline:
        waiting = ser.in_waiting
        if waiting:
            ser.read(waiting)
            deadline = time.time() + 0.08
        else:
            time.sleep(0.02)


def wait_for_prompt(ser: serial.Serial, timeout: float = 10.0) -> bool:
    deadline = time.time() + timeout
    buf = b""
    ser.reset_input_buffer()
    # Send single LF (NOT CRLF) so esp_console emits exactly one prompt.
    ser.write(b"\n")
    last_ping = time.time()
    while time.time() < deadline:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            buf += chunk
            if PROMPT in buf:
                _drain_serial(ser, 0.15)
                return True
        if time.time() - last_ping >= 1.8:
            ser.write(b"\n")
            last_ping = time.time()
    return False


def send_cli(ser: serial.Serial, cmd: str, wait_s: float = 2.0) -> str:
    _drain_serial(ser, 0.08)
    ser.write((cmd + "\n").encode("utf-8"))
    deadline = time.time() + wait_s
    buf = b""
    cmd_bytes = cmd.strip().encode("utf-8")
    seen_echo = False
    while time.time() < deadline:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            buf += chunk
            if cmd_bytes and cmd_bytes in buf:
                seen_echo = True
            tail = buf.rstrip(b" ")
            if tail.endswith(PROMPT) and (seen_echo or len(buf) > len(cmd_bytes) + 6):
                break
    _drain_serial(ser, 0.05)
    return buf.decode("utf-8", errors="replace").strip()


def validate_ap_password(ap_pass: str) -> str:
    if len(ap_pass) < 8:
        raise ValueError("Extender AP password must be at least 8 characters (WPA2/WPA3 requirement).")
    return ap_pass


def parse_serial_telemetry(
    raw_status: str,
    raw_config: str = "",
    raw_ota: str = "",
    raw_watchdog: str = "",
    raw_led: str = "",
    raw_acl: str = "",
) -> dict:
    info = {
        "uplink_connected": False,
        "rssi": 0,
        "uplink_ip": "",
        "clients": 0,
        "free_heap": 0,
        "uptime": "",
        "sta_ssid": "",
        "ap_ssid": "",
        "ap_ip": "192.168.4.1",
        "ap_dns": "",
        "ap_auth": "",
        "hostname": "",
        "web_enabled": True,
        "web_disabled": False,
        "web_port": 80,
        "web_bind": "",
        "web_bind_ap_only": None,
        "watchdog_s": None,
        "led_gpio": "",
        "acl_isolated": None,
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

    section = ""
    for line in (raw_config or "").splitlines():
        s = line.strip()
        if s.startswith("STA Settings:"):
            section = "sta"
        elif s.startswith("AP Settings:"):
            section = "ap"
        elif "ap_ssid " in s and not info["ap_ssid"]:
            info["ap_ssid"] = s.split("ap_ssid ", 1)[1].strip()
        elif s.startswith("SSID:"):
            val = s.split(":", 1)[1].strip()
            if section == "sta":
                info["sta_ssid"] = val
            elif section == "ap":
                info["ap_ssid"] = val
        elif s.startswith("Hostname:"):
            info["hostname"] = s.split(":", 1)[1].strip()
        elif s.startswith("IP Address:"):
            info["ap_ip"] = s.split(":", 1)[1].strip()
        elif s.startswith("DNS Server:"):
            dns = s.split(":", 1)[1].strip()
            info["ap_dns"] = "" if "upstream" in dns.lower() else dns
        elif s.startswith("Security:"):
            sec = s.split(":", 1)[1].strip().lower()
            if "wpa2/wpa3" in sec:
                info["ap_auth"] = "wpa2wpa3"
            elif "wpa3" in sec:
                info["ap_auth"] = "wpa3"
            elif "wpa2" in sec:
                info["ap_auth"] = "wpa2"
        elif s.startswith("Web Interface:"):
            low = s.lower()
            info["web_enabled"] = "enabled" in low
            info["web_disabled"] = "disabled" in low
            pm = re.search(r"port\s+(\d+)", low)
            if pm:
                info["web_port"] = int(pm.group(1))
            bm = re.search(r"bind:\s*([^)]+)\)", s, re.IGNORECASE)
            if bm:
                parts = [p.strip().lower() for p in re.split(r"[\s,]+", bm.group(1).strip()) if p.strip()]
                info["web_bind"] = ",".join(parts)
                info["web_bind_ap_only"] = (parts == ["ap"])

    for line in (raw_ota or "").splitlines():
        s = line.strip()
        if s.startswith("Firmware version:"):
            info["version"] = s.split(":", 1)[1].strip()

    if raw_watchdog:
        m = re.search(r"(\d+)\s*(?:s|sec|second)", raw_watchdog, re.IGNORECASE)
        if m:
            info["watchdog_s"] = int(m.group(1))
        elif "disabled" in raw_watchdog.lower():
            info["watchdog_s"] = 0

    if raw_led:
        if "none" in raw_led.lower() or "disabled" in raw_led.lower():
            info["led_gpio"] = "none"
        else:
            m = re.search(r"GPIO\s*(\d+)", raw_led, re.IGNORECASE)
            if m:
                info["led_gpio"] = m.group(1)

    if raw_acl:
        low_acl = raw_acl.lower()
        info["acl_isolated"] = ("192.168.0.0/16" in low_acl and "deny" in low_acl)
    return info


def read_device_status(port: str, include_extra: bool = False) -> dict:
    try:
        ser = _open_serial(port, timeout=0.25)
        try:
            if not wait_for_prompt(ser, timeout=10.0):
                raise RuntimeError(
                    "ESP32 CLI prompt (esp32>) not detected. Verify firmware is flashed and close any other serial monitor."
                )
            raw_status = redact_output(send_cli(ser, "show status", wait_s=2.0))
            raw_config = redact_output(send_cli(ser, "show config", wait_s=2.0))
            raw_ota = redact_output(send_cli(ser, "show ota", wait_s=2.0))
            raw_watchdog = ""
            raw_led = ""
            raw_acl = ""
            if include_extra:
                raw_watchdog = redact_output(send_cli(ser, "set_watchdog", wait_s=1.2))
                raw_led = redact_output(send_cli(ser, "set_led_gpio", wait_s=1.2))
                raw_acl = redact_output(send_cli(ser, "acl", wait_s=1.5))
            telemetry = parse_serial_telemetry(raw_status, raw_config, raw_ota, raw_watchdog, raw_led, raw_acl)
            return {
                "port": port,
                "raw_status": raw_status,
                "raw_config": raw_config,
                "raw_ota": raw_ota,
                "raw_watchdog": raw_watchdog,
                "raw_led": raw_led,
                "raw_acl": raw_acl,
                "telemetry": telemetry,
            }
        finally:
            ser.close()
    except serial.SerialException:
        raise RuntimeError(
            f"Unable to open {port}. Check USB cable, CP210x/CH340 driver, and ensure no other app holds the port."
        )


def apply_security_settings(
    port: str,
    web_pass: str = "",
    ap_auth: str = DEFAULT_AP_AUTH,
    isolate_lan: bool = False,
    ap_only_web: bool = False,
    watchdog_s: int = DEFAULT_WATCHDOG_S,
    status_led_dns: bool = True,
    lockdown_web_ui: bool = False,
    ap_ip: str = "192.168.4.1",
    reboot_if_needed: bool = True,
) -> dict:
    if ap_auth not in VALID_AP_AUTH:
        raise ValueError(f"Invalid AP auth mode '{ap_auth}'. Use one of: {', '.join(VALID_AP_AUTH)}.")
    if watchdog_s < 0 or watchdog_s > 65535:
        raise ValueError("Watchdog timeout must be between 0 and 65535 seconds.")
    sanitize_cli_value(web_pass, "web_pass")
    sanitize_cli_value(ap_ip, "ap_ip")

    web_bind = "ap" if ap_only_web else "ap,sta"
    led_gpio = "2" if status_led_dns else "none"
    ap_dns = "1.1.1.1" if status_led_dns else ""
    target_ip = ap_ip or "192.168.4.1"
    secrets = [web_pass]

    commands = []
    if web_pass:
        commands.append((f"set_router_password {quote_arg(web_pass)}", 'set_router_password "<REDACTED>"'))
    commands.append((f"set_ap_auth {ap_auth}", f"set_ap_auth {ap_auth}"))
    commands.append((f"set_watchdog {watchdog_s}", f"set_watchdog {watchdog_s}"))
    commands.append((f"set_led_gpio {led_gpio}", f"set_led_gpio {led_gpio}"))
    if ap_dns:
        commands.append((f"set_ap_dns {ap_dns}", f"set_ap_dns {ap_dns}"))
    else:
        commands.append(('set_ap_dns ""', 'set_ap_dns ""'))
    commands.append(("remote_console disable", "remote_console disable"))

    if lockdown_web_ui:
        commands.append(("web_ui disable", "web_ui disable"))
    else:
        commands.append(("web_ui enable", "web_ui enable"))
        commands.append((f"web_ui bind {web_bind}", f"web_ui bind {web_bind}"))

    commands.append(("acl from_ap clear", "acl from_ap clear"))
    commands.append(("acl to_ap clear", "acl to_ap clear"))
    if isolate_lan:
        if not lockdown_web_ui:
            acl_allow_ap = f"acl to_ap IP any {target_ip}/32 allow"
            commands.append((acl_allow_ap, acl_allow_ap))
        for cidr in ("192.168.0.0/16", "10.0.0.0/8", "172.16.0.0/12"):
            rule = f"acl to_ap IP any {cidr} deny"
            commands.append((rule, rule))
        commands.append(("acl to_ap IP any any allow", "acl to_ap IP any any allow"))

    logs = []
    try:
        ser = _open_serial(port, timeout=0.25)
        try:
            if not wait_for_prompt(ser, timeout=12.0):
                raise RuntimeError(
                    "ESP32 CLI prompt (esp32>) not detected. Verify firmware is flashed and close any other serial monitor."
                )
            raw_before = redact_output(send_cli(ser, "show config", wait_s=2.0), secrets)
            need_reboot = reboot_if_needed and (
                ("Web Interface: disabled" in raw_before and not lockdown_web_ui)
                or ("Web Interface: enabled" in raw_before and lockdown_web_ui)
            )
            for raw_cmd, safe_label in commands:
                logs.append(f">>> {safe_label}")
                out = send_cli(ser, raw_cmd, wait_s=2.0)
                if out:
                    logs.append(redact_output(out, secrets))

            if need_reboot:
                logs.append(">>> restart (applying Web UI enable/disable change...)")
                ser.write(b"restart\n")
                time.sleep(5.0)
                _drain_serial(ser, 0.25)
                if wait_for_prompt(ser, timeout=8.0):
                    logs.append("ESP32 restarted and CLI ready.")

            raw_status = redact_output(send_cli(ser, "show status", wait_s=2.0), secrets)
            raw_config = redact_output(send_cli(ser, "show config", wait_s=2.0), secrets)
            raw_ota = redact_output(send_cli(ser, "show ota", wait_s=2.0), secrets)
            raw_watchdog = redact_output(send_cli(ser, "set_watchdog", wait_s=1.2), secrets)
            raw_led = redact_output(send_cli(ser, "set_led_gpio", wait_s=1.2), secrets)
            raw_acl = redact_output(send_cli(ser, "acl", wait_s=1.5), secrets)
            telemetry = parse_serial_telemetry(raw_status, raw_config, raw_ota, raw_watchdog, raw_led, raw_acl)
            return {
                "port": port,
                "rebooted": need_reboot,
                "web_bind": web_bind,
                "telemetry": telemetry,
                "log": "\n".join(logs),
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
    isolate_lan: bool = False,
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
        ser = _open_serial(port, timeout=0.25)
        try:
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
                _drain_serial(ser, 0.1)
                ser.write(b"restart\n")
                time.sleep(5.5)
                boot_out = ser.read_all().decode("utf-8", errors="replace").strip()
                if boot_out:
                    emit(redact_output(boot_out, secrets))
        finally:
            ser.close()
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
        default=False,
        help="Block hotspot clients from reaching private LAN subnets (default: off).",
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

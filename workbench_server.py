import contextlib
import hmac
import io
import ipaddress
import os
import secrets
import threading
from typing import Literal, Optional

from fastapi import FastAPI, HTTPException, Query, Request
from fastapi.responses import HTMLResponse, JSONResponse
from pydantic import BaseModel, Field, field_validator

from configure_wifi import (
    DEFAULT_AP_AUTH,
    DEFAULT_AP_DNS,
    DEFAULT_LED_GPIO,
    DEFAULT_WATCHDOG_S,
    DEFAULT_WEB_BIND,
    apply_security_settings,
    configure_device,
    find_esp32_port,
    list_serial_ports,
    read_device_status,
)
from flash_extender import erase_flash, flash_firmware
from ota_manager import (
    DEFAULT_BRANCH,
    DEFAULT_RELEASE_TAG,
    DEFAULT_REPO,
    check_online_update,
    download_online_firmware,
    get_local_firmware_info,
    list_online_versions,
    probe_esp32_web,
    push_ota_over_wifi,
    run_local_tamper_self_test,
)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
UI_INDEX = os.path.join(BASE_DIR, "ui", "index.html")

PRESETS = [
    {
        "id": "extender1",
        "label": "Extender 1",
        "ap_ssid": "TeamESP 32",
        "hostname": "esp32-extender-1",
        "ap_ip": "192.168.4.1",
    },
    {
        "id": "extender2",
        "label": "Extender 2",
        "ap_ssid": "TeamESP 32 Node 2",
        "hostname": "esp32-extender-2",
        "ap_ip": "192.168.5.1",
    },
]

SERIAL_LOCK = threading.Lock()

WORKBENCH_PORT = os.environ.get("WORKBENCH_PORT", "8787").strip() or "8787"
WORKBENCH_CSRF_TOKEN = secrets.token_hex(32)
ALLOWED_HOSTS = frozenset({f"127.0.0.1:{WORKBENCH_PORT}", f"localhost:{WORKBENCH_PORT}", "127.0.0.1:8787", "localhost:8787", "127.0.0.1", "localhost", "testserver"})
ALLOWED_ORIGINS = frozenset({f"http://127.0.0.1:{WORKBENCH_PORT}", f"http://localhost:{WORKBENCH_PORT}", "http://127.0.0.1:8787", "http://localhost:8787", "http://testserver"})
MUTATING_METHODS = frozenset({"POST", "PUT", "PATCH", "DELETE"})

SECURITY_HEADERS = {
    "Content-Security-Policy": (
        "default-src 'self'; script-src 'self' 'unsafe-inline'; "
        "style-src 'self' 'unsafe-inline'; connect-src 'self'; "
        "frame-ancestors 'none'; base-uri 'self'"
    ),
    "X-Frame-Options": "DENY",
    "X-Content-Type-Options": "nosniff",
    "Referrer-Policy": "no-referrer",
}

app = FastAPI(title="ESP32 Wi-Fi Extender Workbench", docs_url=None, redoc_url=None)


@app.middleware("http")
async def security_middleware(request: Request, call_next):
    host = (request.headers.get("host") or "").strip().lower()
    if host not in ALLOWED_HOSTS:
        return JSONResponse(
            status_code=403,
            content={"ok": False, "error": "Forbidden Host header (DNS rebinding protection)."},
            headers=SECURITY_HEADERS,
        )

    if request.method in MUTATING_METHODS:
        origin = request.headers.get("origin")
        if origin is not None and origin.strip().lower() not in ALLOWED_ORIGINS:
            return JSONResponse(
                status_code=403,
                content={"ok": False, "error": "Cross-origin request blocked."},
                headers=SECURITY_HEADERS,
            )
        token = request.headers.get("x-workbench-token") or ""
        if not hmac.compare_digest(token, WORKBENCH_CSRF_TOKEN):
            return JSONResponse(
                status_code=403,
                content={"ok": False, "error": "CSRF token missing or invalid."},
                headers=SECURITY_HEADERS,
            )

    response = await call_next(request)
    for k, v in SECURITY_HEADERS.items():
        response.headers[k] = v
    if request.url.path.startswith("/api/"):
        response.headers["Cache-Control"] = "no-store"
    return response


@app.exception_handler(ValueError)
@app.exception_handler(RuntimeError)
async def client_error_handler(request: Request, exc: Exception):
    return JSONResponse(status_code=400, content={"ok": False, "error": str(exc)})


@app.exception_handler(Exception)
async def safe_exception_handler(request: Request, exc: Exception):
    if isinstance(exc, HTTPException):
        return JSONResponse(status_code=exc.status_code, content={"ok": False, "error": str(exc.detail)})
    return JSONResponse(
        status_code=500,
        content={"ok": False, "error": "Operation failed. Check device connection and input values."},
    )


def _validate_optional_ipv4(value: str) -> str:
    clean = (value or "").strip()
    if not clean:
        return ""
    try:
        ipaddress.IPv4Address(clean)
    except ValueError:
        raise ValueError(f"Invalid IPv4 address: '{clean}'.")
    return clean


class SerialPortRequest(BaseModel):
    port: Optional[str] = None


class ConfigureRequest(BaseModel):
    port: Optional[str] = None
    sta_ssid: str = Field(..., min_length=1, max_length=32)
    sta_pass: str = Field(default="", max_length=64)
    ap_ssid: str = Field(..., min_length=1, max_length=32)
    ap_pass: str = Field(..., min_length=8, max_length=63)
    web_pass: str = Field(default="", max_length=64)
    hostname: str = Field(default="", max_length=63)
    ap_ip: str = Field(default="192.168.4.1")
    ap_auth: Literal["wpa2", "wpa3", "wpa2wpa3"] = DEFAULT_AP_AUTH
    watchdog_s: int = Field(default=DEFAULT_WATCHDOG_S, ge=0, le=65535)
    led_gpio: str = Field(default=DEFAULT_LED_GPIO, max_length=8)
    ap_dns: str = Field(default=DEFAULT_AP_DNS)
    web_bind: Literal["ap", "sta", "vpn", "all", "ap,sta"] = DEFAULT_WEB_BIND
    isolate_lan: bool = True
    lockdown_web_ui: bool = False
    apply_optimizations: bool = True
    restart_after: bool = True

    @field_validator("ap_ip", "ap_dns")
    @classmethod
    def check_ip(cls, v: str) -> str:
        return _validate_optional_ipv4(v)

    @field_validator("led_gpio")
    @classmethod
    def check_led(cls, v: str) -> str:
        clean = (v or "").strip().lower()
        if clean == "none":
            return "none"
        if clean.isdigit() and 0 <= int(clean) <= 48:
            return clean
        raise ValueError("LED GPIO must be 0-48 or 'none'.")


class FlashRequest(BaseModel):
    port: Optional[str] = None
    erase: bool = False


class OtaRepoRequest(BaseModel):
    repo: str = DEFAULT_REPO
    branch: str = DEFAULT_BRANCH
    tag: str = Field(default=DEFAULT_RELEASE_TAG, max_length=32)


class OtaPushRequest(BaseModel):
    host: str = "192.168.4.1"
    router_password: str = Field(default="", max_length=64)


class SecurityUpdateRequest(BaseModel):
    port: Optional[str] = None
    web_pass: str = Field(default="", max_length=64)
    ap_auth: Literal["wpa2", "wpa3", "wpa2wpa3"] = DEFAULT_AP_AUTH
    isolate_lan: bool = True
    ap_only_web: bool = True
    watchdog_s: int = Field(default=DEFAULT_WATCHDOG_S, ge=0, le=65535)
    status_led_dns: bool = True
    lockdown_web_ui: bool = False
    ap_ip: str = Field(default="192.168.4.1")
    reboot_if_needed: bool = True

    @field_validator("ap_ip")
    @classmethod
    def check_sec_ip(cls, v: str) -> str:
        return _validate_optional_ipv4(v)


@app.get("/")
def serve_ui():
    if not os.path.isfile(UI_INDEX):
        raise HTTPException(status_code=404, detail="UI file missing.")
    with open(UI_INDEX, "r", encoding="utf-8") as f:
        html = f.read().replace("__WORKBENCH_CSRF_TOKEN__", WORKBENCH_CSRF_TOKEN)
    return HTMLResponse(content=html, headers={"Cache-Control": "no-store"})


@app.get("/api/health")
def api_health():
    return {
        "ok": True,
        "firmware": get_local_firmware_info(),
        "ports": list_serial_ports(),
        "selected_port": find_esp32_port(),
        "presets": PRESETS,
    }


@app.get("/api/ports")
def api_ports():
    return {
        "ok": True,
        "ports": list_serial_ports(),
        "selected_port": find_esp32_port(),
    }


@app.get("/api/live")
def api_live(host: str = Query(default="192.168.4.1"), port: Optional[str] = Query(default=None)):
    # 1. Try Wi-Fi first (/api/status)
    probe = probe_esp32_web(host)
    if probe.get("reachable") and probe.get("telemetry"):
        return {"ok": True, "source": "wifi", "host": probe["host"], "telemetry": probe["telemetry"]}

    # 2. Fallback to live non-resetting USB serial telemetry
    usb_port = port or find_esp32_port()
    if usb_port:
        if not SERIAL_LOCK.acquire(blocking=False):
            return {"ok": True, "source": "offline", "port": usb_port, "host": probe["host"], "error": "Serial port busy.", "telemetry": None}
        try:
            st = read_device_status(usb_port)
            return {
                "ok": True,
                "source": "usb",
                "port": usb_port,
                "host": probe["host"],
                "reachable_wifi": bool(probe.get("reachable")),
                "telemetry": st.get("telemetry", {}),
            }
        except RuntimeError as exc:
            return {
                "ok": True,
                "source": "offline",
                "port": usb_port,
                "host": probe["host"],
                "reachable_wifi": bool(probe.get("reachable")),
                "error": str(exc),
                "telemetry": None,
            }
        finally:
            SERIAL_LOCK.release()

    if probe.get("reachable"):
        return {
            "ok": True,
            "source": "wifi-legacy",
            "host": probe["host"],
            "telemetry": {"ap_ip": probe["host"]},
        }

    return {
        "ok": True,
        "source": "offline",
        "host": probe["host"],
        "reachable_wifi": False,
        "telemetry": None,
    }


@app.post("/api/serial/status")
def api_serial_status(req: SerialPortRequest):
    port = req.port or find_esp32_port()
    if not port:
        return JSONResponse(
            status_code=400,
            content={"ok": False, "error": "No ESP32 COM port detected. Check USB cable and driver."},
        )
    if not SERIAL_LOCK.acquire(blocking=False):
        return JSONResponse(status_code=409, content={"ok": False, "error": "COM port is busy with another operation."})
    try:
        data = read_device_status(port, include_extra=True)
    finally:
        SERIAL_LOCK.release()
    return {"ok": True, **data}


@app.post("/api/serial/security")
def api_serial_security(req: SecurityUpdateRequest):
    port = req.port or find_esp32_port()
    if not port:
        return JSONResponse(
            status_code=400,
            content={"ok": False, "error": "No ESP32 COM port detected. Check USB cable and driver."},
        )
    if not SERIAL_LOCK.acquire(blocking=False):
        return JSONResponse(status_code=409, content={"ok": False, "error": "COM port is busy with another operation."})
    try:
        res = apply_security_settings(
            port=port,
            web_pass=req.web_pass,
            ap_auth=req.ap_auth,
            isolate_lan=req.isolate_lan,
            ap_only_web=req.ap_only_web,
            watchdog_s=req.watchdog_s,
            status_led_dns=req.status_led_dns,
            lockdown_web_ui=req.lockdown_web_ui,
            ap_ip=req.ap_ip,
            reboot_if_needed=req.reboot_if_needed,
        )
    finally:
        SERIAL_LOCK.release()
    return {"ok": True, **res}


@app.post("/api/serial/configure")
def api_serial_configure(req: ConfigureRequest):
    port = req.port or find_esp32_port()
    if not port:
        return JSONResponse(
            status_code=400,
            content={"ok": False, "error": "No ESP32 COM port detected. Check USB cable and driver."},
        )
    if not SERIAL_LOCK.acquire(blocking=False):
        return JSONResponse(status_code=409, content={"ok": False, "error": "COM port is busy with another operation."})
    try:
        logs = configure_device(
            port=port,
            sta_ssid=req.sta_ssid.strip(),
            sta_pass=req.sta_pass,
            ap_ssid=req.ap_ssid.strip(),
            ap_pass=req.ap_pass,
            web_pass=req.web_pass,
            watchdog_s=req.watchdog_s,
            led_gpio=req.led_gpio,
            ap_dns=req.ap_dns,
            web_bind=req.web_bind,
            ap_auth=req.ap_auth,
            hostname=req.hostname.strip(),
            ap_ip=req.ap_ip,
            apply_optimizations=req.apply_optimizations,
            isolate_lan=req.isolate_lan,
            lockdown_web_ui=req.lockdown_web_ui,
            restart_after=req.restart_after,
        )
    finally:
        SERIAL_LOCK.release()
    return {"ok": True, "port": port, "log": logs}


@app.post("/api/serial/flash")
def api_serial_flash(req: FlashRequest):
    port = req.port or find_esp32_port()
    if not port:
        return JSONResponse(
            status_code=400,
            content={"ok": False, "error": "No ESP32 COM port detected. Check USB cable and driver."},
        )
    if not SERIAL_LOCK.acquire(blocking=False):
        return JSONResponse(status_code=409, content={"ok": False, "error": "COM port is busy with another operation."})
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            if req.erase:
                erase_flash(port)
            flash_firmware(port)
    finally:
        SERIAL_LOCK.release()
    return {
        "ok": True,
        "port": port,
        "erased": req.erase,
        "log": buf.getvalue().strip() or f"Firmware flashed successfully on {port}.",
    }


@app.get("/api/ota/versions")
def api_ota_versions(repo: str = Query(default=DEFAULT_REPO)):
    return {"ok": True, **list_online_versions(repo=repo)}


@app.get("/api/ota/check")
def api_ota_check(
    repo: str = Query(default=DEFAULT_REPO),
    branch: str = Query(default=DEFAULT_BRANCH),
    tag: str = Query(default=DEFAULT_RELEASE_TAG),
):
    result = check_online_update(repo=repo, branch=branch, tag=tag)
    return {"ok": True, **result}


@app.post("/api/ota/download")
def api_ota_download(req: OtaRepoRequest):
    return download_online_firmware(repo=req.repo, branch=req.branch, tag=req.tag)


@app.get("/api/esp/probe")
def api_esp_probe(host: str = Query(default="192.168.4.1")):
    return {"ok": True, **probe_esp32_web(host)}


@app.post("/api/ota/push")
def api_ota_push(req: OtaPushRequest):
    return push_ota_over_wifi(host=req.host, router_password=req.router_password)


@app.post("/api/ota/tamper-test")
def api_ota_tamper_test():
    return run_local_tamper_self_test()

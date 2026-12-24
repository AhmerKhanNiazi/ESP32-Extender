import hashlib
import ipaddress
import os
import re
import shutil
import tempfile
import httpx

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FW_DIR = os.path.join(BASE_DIR, "firmware")
BIN_PATH = os.path.join(FW_DIR, "esp32_nat_router.bin")
INFO_PATH = os.path.join(FW_DIR, "build_info.txt")

DEFAULT_REPO = "martin-ger/esp32_nat_router"
DEFAULT_BRANCH = "master"
ALLOWED_OTA_REPOS = frozenset({DEFAULT_REPO})
ALLOWED_OTA_BRANCHES = frozenset({"master", "main"})

_RFC1918_NETS = (
    ipaddress.IPv4Network("192.168.0.0/16"),
    ipaddress.IPv4Network("10.0.0.0/8"),
    ipaddress.IPv4Network("172.16.0.0/12"),
)

MIN_FW_BYTES = 100 * 1024
MAX_FW_BYTES = 1800 * 1024
ESP32_IMAGE_MAGIC = 0xE9

_LOCAL_HOST_RE = re.compile(r"^[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?\.local$", re.IGNORECASE)


def validate_host(host: str) -> str:
    clean = (host or "").strip()
    if not clean:
        raise ValueError("ESP32 IP ya hostname khaali nahi ho sakta.")
    if any(ord(ch) < 32 or ord(ch) == 127 for ch in clean):
        raise ValueError("Invalid control characters in host.")
    try:
        ip = ipaddress.IPv4Address(clean)
        if any(ip in net for net in _RFC1918_NETS):
            return str(ip)
        raise ValueError(
            f"Blocked non-LAN IP '{clean}' (SSRF protection). Sirf private LAN IPv4 (192.168.x.x / 10.x.x.x / 172.16-31.x.x) allowed hai."
        )
    except ipaddress.AddressValueError:
        pass
    if _LOCAL_HOST_RE.match(clean):
        return clean.lower()
    raise ValueError(
        f"Invalid ESP32 host '{clean}'. Sirf private LAN IPv4 (e.g. 192.168.4.1) ya '*.local' hostname allowed hai."
    )


def validate_repo_ref(repo: str, branch: str):
    if (repo or "") not in ALLOWED_OTA_REPOS:
        raise ValueError(
            f"Blocked unapproved OTA repo '{repo}'. Sirf allowlisted repo ({', '.join(sorted(ALLOWED_OTA_REPOS))}) allowed hai."
        )
    if (branch or "") not in ALLOWED_OTA_BRANCHES:
        raise ValueError(
            f"Blocked unapproved OTA branch '{branch}'. Sirf {', '.join(sorted(ALLOWED_OTA_BRANCHES))} allowed hai."
        )


def parse_build_info(text: str) -> dict:
    info = {"target": "", "build_time": "", "git_hash": "", "raw": text.strip()}
    for line in (text or "").splitlines():
        if ":" not in line:
            continue
        key, val = line.split(":", 1)
        k = key.strip().lower()
        v = val.strip()
        if k == "target":
            info["target"] = v
        elif k == "build time":
            info["build_time"] = v
        elif k == "git hash":
            info["git_hash"] = v
    return info


def validate_firmware_binary(data: bytes) -> dict:
    if not data:
        raise ValueError("Firmware binary khaali hai.")
    size = len(data)
    if size < MIN_FW_BYTES:
        raise ValueError(f"Firmware size bohat chhota hai ({size} bytes). Corrupted download ho sakta hai.")
    if size > MAX_FW_BYTES:
        raise ValueError(
            f"Firmware size OTA partition se bada hai ({size} bytes > {MAX_FW_BYTES} bytes)."
        )
    if data[0] != ESP32_IMAGE_MAGIC:
        raise ValueError(
            f"Invalid ESP32 image magic byte (0x{data[0]:02X}, expected 0xE9). Flash aborted."
        )
    return {
        "size_bytes": size,
        "sha256": hashlib.sha256(data).hexdigest(),
        "magic_ok": True,
    }


def get_local_firmware_info() -> dict:
    info = {
        "target": "Unknown",
        "build_time": "Unknown",
        "git_hash": "Unknown",
        "size_bytes": 0,
        "sha256": "",
        "magic_ok": False,
        "exists": False,
    }
    if os.path.isfile(INFO_PATH):
        with open(INFO_PATH, "r", encoding="utf-8", errors="replace") as f:
            parsed = parse_build_info(f.read())
            info["target"] = parsed["target"] or info["target"]
            info["build_time"] = parsed["build_time"] or info["build_time"]
            info["git_hash"] = parsed["git_hash"] or info["git_hash"]
    if os.path.isfile(BIN_PATH):
        with open(BIN_PATH, "rb") as f:
            data = f.read()
        info["exists"] = True
        info["size_bytes"] = len(data)
        info["sha256"] = hashlib.sha256(data).hexdigest()
        info["magic_ok"] = bool(data and data[0] == ESP32_IMAGE_MAGIC)
    return info


def check_online_update(repo: str = DEFAULT_REPO, branch: str = DEFAULT_BRANCH) -> dict:
    validate_repo_ref(repo, branch)
    local = get_local_firmware_info()
    url = f"https://raw.githubusercontent.com/{repo}/{branch}/firmware_esp32/build_info.txt"
    try:
        with httpx.Client(timeout=10.0, follow_redirects=True) as client:
            resp = client.get(url)
    except httpx.HTTPError:
        raise RuntimeError("GitHub se update check fail hua. Internet connection check karein.")
    if resp.status_code != 200:
        raise RuntimeError(f"GitHub build_info.txt fetch fail hua (HTTP {resp.status_code}).")

    online = parse_build_info(resp.text)
    local_hash = (local.get("git_hash") or "").strip().lower()
    online_hash = (online.get("git_hash") or "").strip().lower()
    update_available = bool(
        (online_hash and online_hash != local_hash)
        or (online.get("build_time") and online.get("build_time") != local.get("build_time"))
    )
    return {
        "repo": repo,
        "branch": branch,
        "local": local,
        "online": online,
        "update_available": update_available,
    }


def download_online_firmware(repo: str = DEFAULT_REPO, branch: str = DEFAULT_BRANCH) -> dict:
    validate_repo_ref(repo, branch)
    base = f"https://raw.githubusercontent.com/{repo}/{branch}/firmware_esp32"
    try:
        with httpx.Client(timeout=45.0, follow_redirects=True) as client:
            info_resp = client.get(f"{base}/build_info.txt")
            if info_resp.status_code != 200:
                raise RuntimeError(f"build_info.txt download fail (HTTP {info_resp.status_code}).")
            bin_resp = client.get(f"{base}/esp32_nat_router.bin")
            if bin_resp.status_code != 200:
                raise RuntimeError(f"esp32_nat_router.bin download fail (HTTP {bin_resp.status_code}).")
    except httpx.HTTPError:
        raise RuntimeError("GitHub se firmware download fail hua. Internet connection check karein.")

    meta = validate_firmware_binary(bin_resp.content)
    os.makedirs(FW_DIR, exist_ok=True)

    # Atomic replace with .bak backup
    for target_path, payload in ((BIN_PATH, bin_resp.content), (INFO_PATH, info_resp.text.encode("utf-8"))):
        if os.path.isfile(target_path):
            shutil.copy2(target_path, target_path + ".bak")
        fd, tmp_path = tempfile.mkstemp(dir=FW_DIR, prefix=".ota_tmp_")
        try:
            with os.fdopen(fd, "wb") as f:
                f.write(payload)
            os.replace(tmp_path, target_path)
        finally:
            if os.path.exists(tmp_path):
                os.remove(tmp_path)

    updated = get_local_firmware_info()
    return {
        "ok": True,
        "msg": "Latest firmware download aur SHA-256 verify ho gaya.",
        "verified": meta,
        "local": updated,
    }


def probe_esp32_web(host: str) -> dict:
    clean = validate_host(host)
    url = f"http://{clean}/"
    try:
        with httpx.Client(timeout=3.0, follow_redirects=False) as client:
            resp = client.get(url)
        return {"reachable": True, "status_code": resp.status_code, "host": clean}
    except httpx.HTTPError:
        return {"reachable": False, "status_code": None, "host": clean}


def push_ota_over_wifi(host: str, router_password: str = "", bin_path: str | None = None) -> dict:
    clean = validate_host(host)
    path = bin_path or BIN_PATH
    if not os.path.isfile(path):
        raise RuntimeError("Local firmware file firmware/esp32_nat_router.bin nahi mili.")
    with open(path, "rb") as f:
        data = f.read()
    meta = validate_firmware_binary(data)

    base_url = f"http://{clean}"
    headers = {
        "Origin": base_url,
        "Referer": f"{base_url}/",
    }
    try:
        with httpx.Client(timeout=90.0, follow_redirects=False) as client:
            if router_password:
                login_resp = client.post(
                    f"{base_url}/login",
                    data={"password": router_password},
                    headers=headers,
                )
                if login_resp.status_code in (401, 403, 429):
                    raise RuntimeError(
                        "ESP32 Web UI login reject hua (password ghalat hai ya bohat failed attempts hue)."
                    )
                if "session" not in client.cookies and login_resp.status_code not in (200, 302, 303):
                    raise RuntimeError(
                        f"ESP32 login fail hua (HTTP {login_resp.status_code}). Password verify karein."
                    )

            upload_headers = dict(headers)
            upload_headers["Content-Type"] = "application/octet-stream"
            resp = client.post(
                f"{base_url}/api/ota-upload",
                content=data,
                headers=upload_headers,
            )
    except httpx.HTTPError:
        raise RuntimeError(
            f"ESP32 ({clean}) se Wi-Fi connection toot gaya ya unreachable hai. Ensure karein PC/phone same AP se connected hai."
        )

    if resp.status_code in (401, 403):
        raise RuntimeError(
            "ESP32 ne OTA upload reject kiya (auth/CSRF). Sahi Web UI Admin Password dalein aur AP network se connect hon."
        )

    msg = "OTA upload complete."
    ok = 200 <= resp.status_code < 300
    try:
        body = resp.json()
        ok = bool(body.get("ok", ok))
        msg = str(body.get("msg", msg))
    except ValueError:
        if not ok:
            msg = f"OTA upload fail (HTTP {resp.status_code})."

    return {
        "ok": ok,
        "msg": msg,
        "host": clean,
        "sha256": meta["sha256"],
        "size_bytes": meta["size_bytes"],
    }

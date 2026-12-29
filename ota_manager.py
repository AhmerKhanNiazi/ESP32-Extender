import base64
import hashlib
import ipaddress
import os
import re
import shutil
import subprocess
import tempfile
import httpx

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FW_DIR = os.path.join(BASE_DIR, "firmware")
BIN_PATH = os.path.join(FW_DIR, "esp32_nat_router.bin")
INFO_PATH = os.path.join(FW_DIR, "build_info.txt")
PUBKEY_PATH = os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "ota_public_key.h")
VERSION_PATH = os.path.join(BASE_DIR, "firmware_src", "VERSION")

CUSTOM_REPO = "AhmerKhanNiazi/ESP32-Extender"
UPSTREAM_REPO = "martin-ger/esp32_nat_router"
DEFAULT_REPO = CUSTOM_REPO
DEFAULT_BRANCH = "main"
DEFAULT_RELEASE_TAG = "latest-ota"
ALLOWED_OTA_REPOS = frozenset({CUSTOM_REPO, UPSTREAM_REPO})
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
        raise ValueError("ESP32 IP or hostname cannot be empty.")
    if any(ord(ch) < 32 or ord(ch) == 127 for ch in clean):
        raise ValueError("Invalid control characters in host.")
    try:
        ip = ipaddress.IPv4Address(clean)
        if any(ip in net for net in _RFC1918_NETS):
            return str(ip)
        raise ValueError(
            f"Blocked non-LAN IP '{clean}' (SSRF protection). Only RFC1918 private LAN IPs are allowed."
        )
    except ipaddress.AddressValueError:
        pass
    if _LOCAL_HOST_RE.match(clean):
        return clean.lower()
    raise ValueError(
        f"Invalid ESP32 host '{clean}'. Enter a private LAN IPv4 (e.g. 192.168.4.1) or '*.local' hostname."
    )


def validate_repo_ref(repo: str, branch: str):
    if (repo or "") not in ALLOWED_OTA_REPOS:
        raise ValueError(
            f"Blocked unapproved OTA repo '{repo}'. Allowed: {', '.join(sorted(ALLOWED_OTA_REPOS))}."
        )
    if (branch or "") not in ALLOWED_OTA_BRANCHES:
        raise ValueError(
            f"Blocked unapproved OTA branch '{branch}'. Allowed: {', '.join(sorted(ALLOWED_OTA_BRANCHES))}."
        )


def _read_source_version() -> str:
    try:
        if os.path.isfile(VERSION_PATH):
            with open(VERSION_PATH, "r", encoding="utf-8", errors="replace") as f:
                ver = f.read().strip()
                if ver:
                    return ver
    except OSError:
        pass
    return "Unknown"


def load_ota_public_key(pubkey_header_path: str | None = None):
    from cryptography.hazmat.primitives import serialization
    from cryptography.hazmat.primitives.asymmetric import ec

    path = pubkey_header_path or PUBKEY_PATH
    if not os.path.isfile(path):
        raise ValueError("OTA public key header not found.")
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        hdr = f.read()
    pem_lines = re.findall(r'"([^"]+)"', hdr)
    pub_pem = "".join(pem_lines).replace("\\n", "\n").encode("ascii")
    pub_key = serialization.load_pem_public_key(pub_pem)
    if not isinstance(pub_key, ec.EllipticCurvePublicKey) or not isinstance(pub_key.curve, ec.SECP256R1):
        raise ValueError("OTA public key must be ECDSA P-256 (SECP256R1).")
    return pub_key


def verify_ota_ecdsa_signature(data: bytes, sig_b64: str, pubkey_header_path: str | None = None) -> bool:
    from cryptography.exceptions import InvalidSignature
    from cryptography.hazmat.primitives import hashes
    from cryptography.hazmat.primitives.asymmetric import ec

    clean_sig = "".join((sig_b64 or "").split())
    if not clean_sig:
        raise ValueError("Missing ECDSA P-256 OTA signature. Download rejected.")
    try:
        sig_bytes = base64.b64decode(clean_sig, validate=True)
    except Exception:
        raise ValueError("Malformed base64 ECDSA P-256 signature. Download rejected.")
    pub_key = load_ota_public_key(pubkey_header_path)
    try:
        pub_key.verify(sig_bytes, data, ec.ECDSA(hashes.SHA256()))
    except InvalidSignature:
        raise ValueError("ECDSA P-256 signature verification failed! Firmware may be tampered.")
    return True


def parse_build_info(text: str) -> dict:
    info = {
        "target": "",
        "version": "",
        "build_time": "",
        "git_hash": "",
        "sha256": "",
        "signature": "",
        "raw": (text or "").strip(),
    }
    for line in (text or "").splitlines():
        if ":" not in line:
            continue
        key, val = line.split(":", 1)
        k = key.strip().lower()
        v = val.strip()
        if k == "target":
            info["target"] = v
        elif k == "version":
            info["version"] = v
        elif k == "build time":
            info["build_time"] = v
        elif k == "git hash":
            info["git_hash"] = v
        elif k == "sha256":
            info["sha256"] = v.lower()
        elif k == "signature":
            info["signature"] = v
    return info


def validate_firmware_binary(data: bytes, expected_sha256: str = "") -> dict:
    if not data:
        raise ValueError("Firmware binary is empty.")
    size = len(data)
    if size < MIN_FW_BYTES:
        raise ValueError(f"Firmware size too small ({size} bytes). Download may be corrupted.")
    if size > MAX_FW_BYTES:
        raise ValueError(
            f"Firmware exceeds OTA partition size ({size} bytes > {MAX_FW_BYTES} bytes)."
        )
    if data[0] != ESP32_IMAGE_MAGIC:
        raise ValueError(
            f"Invalid ESP32 image magic byte (0x{data[0]:02X}, expected 0xE9). Flash aborted."
        )
    digest = hashlib.sha256(data).hexdigest().lower()
    if expected_sha256 and digest != expected_sha256.strip().lower():
        raise ValueError("SHA-256 mismatch. Downloaded firmware may be tampered or corrupted.")
    return {
        "size_bytes": size,
        "sha256": digest,
        "magic_ok": True,
        "sha256_matched": bool(expected_sha256),
    }


def get_local_firmware_info() -> dict:
    info = {
        "target": "Unknown",
        "version": _read_source_version(),
        "build_time": "Unknown",
        "git_hash": "Unknown",
        "size_bytes": 0,
        "sha256": "",
        "signature": "",
        "magic_ok": False,
        "exists": False,
    }
    if os.path.isfile(INFO_PATH):
        with open(INFO_PATH, "r", encoding="utf-8", errors="replace") as f:
            parsed = parse_build_info(f.read())
            info["target"] = parsed["target"] or info["target"]
            info["version"] = parsed["version"] or info["version"]
            info["build_time"] = parsed["build_time"] or info["build_time"]
            info["git_hash"] = parsed["git_hash"] or info["git_hash"]
            info["signature"] = parsed["signature"] or ""
    if os.path.isfile(BIN_PATH):
        with open(BIN_PATH, "rb") as f:
            data = f.read()
        info["exists"] = True
        info["size_bytes"] = len(data)
        info["sha256"] = hashlib.sha256(data).hexdigest()
        info["magic_ok"] = bool(data and data[0] == ESP32_IMAGE_MAGIC)
    return info


def _gh_release_download(repo: str, tag: str, pattern: str) -> bytes:
    gh = shutil.which("gh")
    if not gh:
        raise RuntimeError("Private GitHub release fetch karne ke liye authenticated 'gh' CLI zaroori hai.")
    with tempfile.TemporaryDirectory(prefix="esp32_ota_") as tmp:
        res = subprocess.run(
            [gh, "release", "download", tag, "--repo", repo, "--pattern", pattern, "--dir", tmp],
            capture_output=True,
            text=True,
            timeout=60,
        )
        if res.returncode != 0:
            raise RuntimeError(
                f"Release '{tag}' ({pattern}) download fail hua. Check karein ke GitHub Actions build complete ho chuka hai."
            )
        target = os.path.join(tmp, pattern)
        if not os.path.isfile(target):
            raise RuntimeError(f"Release asset '{pattern}' nahi mila.")
        with open(target, "rb") as f:
            return f.read()


def _fetch_asset(repo: str, branch: str, filename: str, timeout: float = 15.0) -> bytes:
    if repo == CUSTOM_REPO:
        url = f"https://github.com/{repo}/releases/download/{DEFAULT_RELEASE_TAG}/{filename}"
        try:
            with httpx.Client(timeout=timeout, follow_redirects=True) as client:
                resp = client.get(url)
            if resp.status_code == 200:
                return resp.content
        except httpx.HTTPError:
            pass
        return _gh_release_download(repo, DEFAULT_RELEASE_TAG, filename)

    eff_branch = "master" if repo == UPSTREAM_REPO else branch
    url = f"https://raw.githubusercontent.com/{repo}/{eff_branch}/firmware_esp32/{filename}"
    try:
        with httpx.Client(timeout=timeout, follow_redirects=True) as client:
            resp = client.get(url)
    except httpx.HTTPError:
        raise RuntimeError("GitHub se fetch fail hua. Internet connection check karein.")
    if resp.status_code != 200:
        raise RuntimeError(f"GitHub {filename} fetch fail hua (HTTP {resp.status_code}).")
    return resp.content


def check_online_update(repo: str = DEFAULT_REPO, branch: str = DEFAULT_BRANCH) -> dict:
    validate_repo_ref(repo, branch)
    local = get_local_firmware_info()
    raw_info = _fetch_asset(repo, branch, "build_info.txt", timeout=12.0).decode("utf-8", errors="replace")
    online = parse_build_info(raw_info)
    local_hash = (local.get("git_hash") or "").strip().lower()
    online_hash = (online.get("git_hash") or "").strip().lower()
    local_sha = (local.get("sha256") or "").strip().lower()
    online_sha = (online.get("sha256") or "").strip().lower()
    update_available = bool(
        (online_sha and online_sha != local_sha)
        or (online_hash and online_hash != local_hash)
        or (online.get("build_time") and online.get("build_time") != local.get("build_time"))
    )
    channel = "custom" if repo == CUSTOM_REPO else "upstream"
    return {
        "repo": repo,
        "branch": branch,
        "channel": channel,
        "release_tag": DEFAULT_RELEASE_TAG if repo == CUSTOM_REPO else branch,
        "local": local,
        "online": online,
        "update_available": update_available,
    }


def download_online_firmware(repo: str = DEFAULT_REPO, branch: str = DEFAULT_BRANCH) -> dict:
    validate_repo_ref(repo, branch)
    raw_info = _fetch_asset(repo, branch, "build_info.txt", timeout=15.0)
    parsed = parse_build_info(raw_info.decode("utf-8", errors="replace"))
    bin_data = _fetch_asset(repo, branch, "esp32_nat_router.bin", timeout=60.0)
    meta = validate_firmware_binary(bin_data, expected_sha256=parsed.get("sha256", ""))
    ecdsa_verified = False
    if repo == CUSTOM_REPO:
        sig_b64 = parsed.get("signature", "")
        if not sig_b64:
            sig_raw = _fetch_asset(repo, branch, "esp32_nat_router.bin.sig", timeout=15.0)
            sig_b64 = base64.b64encode(sig_raw).decode("ascii")
        ecdsa_verified = verify_ota_ecdsa_signature(bin_data, sig_b64)
    meta["ecdsa_verified"] = ecdsa_verified
    os.makedirs(FW_DIR, exist_ok=True)

    for target_path, payload in ((BIN_PATH, bin_data), (INFO_PATH, raw_info)):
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
    msg = (
        "Latest firmware downloaded, SHA-256 and ECDSA P-256 verified."
        if ecdsa_verified
        else "Latest firmware downloaded and SHA-256 verified."
    )
    return {
        "ok": True,
        "msg": msg,
        "repo": repo,
        "verified": meta,
        "local": updated,
    }


def probe_esp32_web(host: str) -> dict:
    clean = validate_host(host)
    try:
        with httpx.Client(timeout=1.5, follow_redirects=False) as client:
            resp_api = client.get(f"http://{clean}/api/status")
            if resp_api.status_code == 200:
                try:
                    data = resp_api.json()
                    if data.get("ok"):
                        return {"reachable": True, "status_code": 200, "host": clean, "telemetry": data}
                except ValueError:
                    pass
            resp = client.get(f"http://{clean}/")
        return {"reachable": True, "status_code": resp.status_code, "host": clean, "telemetry": None}
    except httpx.HTTPError:
        return {"reachable": False, "status_code": None, "host": clean, "telemetry": None}


def _resolve_local_ota_signature(bin_path: str | None = None) -> str:
    path = bin_path or BIN_PATH
    if os.path.isfile(INFO_PATH) and path == BIN_PATH:
        with open(INFO_PATH, "r", encoding="utf-8", errors="replace") as f:
            sig = parse_build_info(f.read()).get("signature", "")
            if sig:
                return sig
    sig_file = path + ".sig"
    if os.path.isfile(sig_file):
        with open(sig_file, "rb") as f:
            return base64.b64encode(f.read()).decode("ascii")
    return ""


def run_local_tamper_self_test(bin_path: str | None = None) -> dict:
    path = bin_path or BIN_PATH
    if not os.path.isfile(path):
        raise RuntimeError("Local firmware file firmware/esp32_nat_router.bin not found.")
    sig_b64 = _resolve_local_ota_signature(path)
    if not sig_b64:
        raise RuntimeError("No ECDSA P-256 signature found in build_info.txt or .sig file.")
    with open(path, "rb") as f:
        data = f.read()
    orig_sha = hashlib.sha256(data).hexdigest().lower()
    orig_ok = verify_ota_ecdsa_signature(data, sig_b64)

    tampered = bytearray(data)
    flip_offset = min(64, len(tampered) - 1)
    tampered[flip_offset] ^= 0x01
    tampered_bytes = bytes(tampered)
    tampered_sha = hashlib.sha256(tampered_bytes).hexdigest().lower()

    ecdsa_rejected = False
    reject_reason = ""
    try:
        verify_ota_ecdsa_signature(tampered_bytes, sig_b64)
    except ValueError as exc:
        ecdsa_rejected = True
        reject_reason = str(exc)

    return {
        "ok": True,
        "original_verified": orig_ok,
        "original_sha256": orig_sha,
        "flip_offset": flip_offset,
        "tampered_sha256": tampered_sha,
        "sha256_mismatch": orig_sha != tampered_sha,
        "ecdsa_rejected": ecdsa_rejected,
        "reject_reason": reject_reason or "Unexpectedly accepted",
        "size_bytes": len(data),
    }


def push_ota_over_wifi(host: str, router_password: str = "", bin_path: str | None = None) -> dict:
    clean = validate_host(host)
    path = bin_path or BIN_PATH
    if not os.path.isfile(path):
        raise RuntimeError("Local firmware file firmware/esp32_nat_router.bin nahi mili.")
    with open(path, "rb") as f:
        data = f.read()
    meta = validate_firmware_binary(data)
    sig_b64 = _resolve_local_ota_signature(path)

    base_url = f"http://{clean}"
    headers = {
        "Origin": base_url,
        "Referer": f"{base_url}/",
    }
    try:
        with httpx.Client(timeout=90.0, follow_redirects=False) as client:
            if router_password:
                login_resp = client.post(
                    f"{base_url}/",
                    data={"login_password": router_password},
                    headers=headers,
                )
                if login_resp.status_code in (401, 403, 429):
                    raise RuntimeError(
                        "ESP32 Web UI login rejected (incorrect password or too many failed attempts)."
                    )
                if not client.cookies or (login_resp.status_code == 200 and "ERROR:" in login_resp.text):
                    raise RuntimeError(
                        f"ESP32 login failed (HTTP {login_resp.status_code}). Verify the Admin Password."
                    )

            upload_headers = dict(headers)
            upload_headers["Content-Type"] = "application/octet-stream"
            if sig_b64:
                upload_headers["X-OTA-Signature"] = sig_b64
            resp = client.post(
                f"{base_url}/api/ota-upload",
                content=data,
                headers=upload_headers,
            )
    except httpx.HTTPError:
        raise RuntimeError(
            f"Connection to ESP32 ({clean}) lost or unreachable. Ensure this PC is connected to the extender AP."
        )

    if resp.status_code in (401, 403):
        raise RuntimeError(
            "ESP32 rejected OTA upload (auth/CSRF). Verify the Web UI Admin Password and AP connection."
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
        "ecdsa_signed": bool(sig_b64),
    }

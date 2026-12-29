import os
import sys
import unittest

BASE_DIR = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if BASE_DIR not in sys.path:
    sys.path.insert(0, BASE_DIR)

from fastapi.testclient import TestClient

from configure_wifi import quote_arg, redact_output, sanitize_cli_value
from ota_manager import validate_host, validate_repo_ref
from workbench_server import WORKBENCH_CSRF_TOKEN, app


class TestSecurityAudit(unittest.TestCase):
    def setUp(self):
        self.client = TestClient(app)
        self.valid_headers = {
            "X-Workbench-Token": WORKBENCH_CSRF_TOKEN,
            "Origin": "http://testserver",
        }

    def test_01_csrf_blocks_missing_and_invalid_token(self):
        endpoints = [
            ("/api/serial/configure", {"sta_ssid": "A", "ap_ssid": "B", "ap_pass": "12345678"}),
            ("/api/serial/flash", {"erase": True}),
            ("/api/ota/push", {"host": "192.168.4.1"}),
            ("/api/ota/download", {"repo": "martin-ger/esp32_nat_router", "branch": "master"}),
        ]
        for path, payload in endpoints:
            r_missing = self.client.post(path, json=payload)
            self.assertEqual(r_missing.status_code, 403, f"Missing token should fail on {path}")
            self.assertFalse(r_missing.json()["ok"])

            r_wrong = self.client.post(path, json=payload, headers={"X-Workbench-Token": "deadbeef"})
            self.assertEqual(r_wrong.status_code, 403, f"Wrong token should fail on {path}")
            self.assertFalse(r_wrong.json()["ok"])

    def test_02_cross_origin_attack_blocked(self):
        resp = self.client.post(
            "/api/serial/flash",
            json={"erase": False},
            headers={
                "X-Workbench-Token": WORKBENCH_CSRF_TOKEN,
                "Origin": "https://evil.example",
            },
        )
        self.assertEqual(resp.status_code, 403)
        self.assertFalse(resp.json()["ok"])

    def test_03_dns_rebinding_host_blocked(self):
        resp = self.client.get("/api/health", headers={"Host": "attacker.com:8787"})
        self.assertEqual(resp.status_code, 403)
        self.assertFalse(resp.json()["ok"])

    def test_04_ssrf_blocks_non_lan_hosts(self):
        blocked = ("127.0.0.1", "169.254.169.254", "8.8.8.8", "0.0.0.0", "localhost", "evil.com", "http://192.168.4.1")
        for host in blocked:
            with self.assertRaises(ValueError, msg=f"Should block {host}"):
                validate_host(host)
            r = self.client.get("/api/esp/probe", params={"host": host})
            self.assertEqual(r.status_code, 400, f"Probe API should block {host}")
            self.assertFalse(r.json()["ok"])

        for allowed in ("192.168.4.1", "192.168.5.1", "10.0.0.1", "172.16.1.1", "esp32-extender-1.local"):
            self.assertEqual(validate_host(allowed), allowed)

    def test_05_serial_cli_command_injection_blocked(self):
        payloads = (
            "MyWiFi\nweb_ui bind all",
            "pass\r\nrestart",
            "null\x00byte",
            "esc\x1b[31m",
            "del\x7fchar",
        )
        for p in payloads:
            with self.assertRaises(ValueError, msg=f"Should block injection payload {p!r}"):
                quote_arg(p)
            with self.assertRaises(ValueError):
                sanitize_cli_value(p, "test")

    def test_06_ota_supply_chain_repo_allowlist(self):
        validate_repo_ref("AhmerKhanNiazi/ESP32-Extender", "main")
        validate_repo_ref("martin-ger/esp32_nat_router", "master")
        with self.assertRaises(ValueError):
            validate_repo_ref("attacker/evil_esp32", "master")
        with self.assertRaises(ValueError):
            validate_repo_ref("martin-ger/esp32_nat_router", "evil-branch")

        r_check = self.client.get("/api/ota/check", params={"repo": "attacker/evil_esp32"})
        self.assertEqual(r_check.status_code, 400)
        self.assertFalse(r_check.json()["ok"])

        r_dl = self.client.post(
            "/api/ota/download",
            headers=self.valid_headers,
            json={"repo": "attacker/evil_esp32", "branch": "master"},
        )
        self.assertEqual(r_dl.status_code, 400)
        self.assertFalse(r_dl.json()["ok"])

    def test_07_security_headers_and_csrf_injection(self):
        resp_ui = self.client.get("/")
        self.assertEqual(resp_ui.status_code, 200)
        self.assertIn("Content-Security-Policy", resp_ui.headers)
        self.assertEqual(resp_ui.headers.get("X-Frame-Options"), "DENY")
        self.assertEqual(resp_ui.headers.get("X-Content-Type-Options"), "nosniff")
        self.assertEqual(resp_ui.headers.get("Referrer-Policy"), "no-referrer")
        self.assertEqual(resp_ui.headers.get("Cache-Control"), "no-store")
        self.assertNotIn("__WORKBENCH_CSRF_TOKEN__", resp_ui.text)
        self.assertIn(WORKBENCH_CSRF_TOKEN, resp_ui.text)

        resp_api = self.client.get("/api/health")
        self.assertEqual(resp_api.headers.get("Cache-Control"), "no-store")

    def test_08_secret_redaction_prevents_leak(self):
        leaked = redact_output("Password: SuperSecret!99\npasswd OtherSecret\nkey=SuperSecret!99", ["SuperSecret!99"])
        self.assertNotIn("SuperSecret!99", leaked)
        self.assertNotIn("OtherSecret", leaked)
        self.assertIn("<REDACTED>", leaked)

    def test_09_acl_uses_to_ap_not_from_ap(self):
        with open(os.path.join(BASE_DIR, "configure_wifi.py"), "r", encoding="utf-8") as f:
            src = f.read()
        self.assertIn("acl from_ap clear", src)
        self.assertIn("acl to_ap clear", src)
        self.assertIn("acl to_ap IP any {cidr} deny", src)
        self.assertNotIn("acl from_ap IP any {cidr} deny", src)

    def test_10_ecdsa_p256_ota_tamper_rejected(self):
        import base64
        import re
        from cryptography.exceptions import InvalidSignature
        from cryptography.hazmat.primitives import hashes, serialization
        from cryptography.hazmat.primitives.asymmetric import ec

        hdr_path = os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "ota_public_key.h")
        with open(hdr_path, "r", encoding="utf-8") as f:
            hdr = f.read()
        pem_lines = re.findall(r'"([^"]+)"', hdr)
        pub_pem = "".join(pem_lines).replace("\\n", "\n").encode("ascii")
        pub_key = serialization.load_pem_public_key(pub_pem)
        self.assertIsInstance(pub_key, ec.EllipticCurvePublicKey)
        self.assertIsInstance(pub_key.curve, ec.SECP256R1)

        priv = ec.generate_private_key(ec.SECP256R1())
        firmware = b"\xE9" + b"\x11" * 1024
        sig = priv.sign(firmware, ec.ECDSA(hashes.SHA256()))
        sig_b64 = base64.b64encode(sig)
        priv.public_key().verify(base64.b64decode(sig_b64), firmware, ec.ECDSA(hashes.SHA256()))

        tampered = bytearray(firmware)
        tampered[10] ^= 0x01  # Flip a single bit
        with self.assertRaises(InvalidSignature):
            priv.public_key().verify(sig, bytes(tampered), ec.ECDSA(hashes.SHA256()))

    def test_11_ota_manager_signature_parsing_and_verification(self):
        import base64
        import tempfile
        from cryptography.hazmat.primitives import hashes, serialization
        from cryptography.hazmat.primitives.asymmetric import ec
        from ota_manager import parse_build_info, verify_ota_ecdsa_signature

        info = parse_build_info(
            "Target: esp32\nVersion: 2.7.1\nSHA256: abcdef\nSignature: MEUCIQTEST==\n"
        )
        self.assertEqual(info["signature"], "MEUCIQTEST==")

        priv = ec.generate_private_key(ec.SECP256R1())
        pub_pem = priv.public_key().public_bytes(
            serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo
        ).decode("ascii")
        lines = [f'    "{line}\\n"\n' for line in pub_pem.strip().splitlines()]
        hdr_text = "static const char OTA_ECDSA_PUBKEY_PEM[] =\n" + "".join(lines) + ";\n"

        payload = b"\xE9" + b"\x42" * 2048
        sig_b64 = base64.b64encode(priv.sign(payload, ec.ECDSA(hashes.SHA256()))).decode("ascii")

        with tempfile.NamedTemporaryFile("w", suffix=".h", delete=False, encoding="utf-8") as tmp:
            tmp.write(hdr_text)
            tmp_path = tmp.name
        try:
            self.assertTrue(verify_ota_ecdsa_signature(payload, sig_b64, pubkey_header_path=tmp_path))
            with self.assertRaises(ValueError):
                verify_ota_ecdsa_signature(payload, "", pubkey_header_path=tmp_path)
            with self.assertRaises(ValueError):
                verify_ota_ecdsa_signature(payload, "not!base64!", pubkey_header_path=tmp_path)
            tampered = bytearray(payload)
            tampered[12] ^= 0x01
            with self.assertRaises(ValueError):
                verify_ota_ecdsa_signature(bytes(tampered), sig_b64, pubkey_header_path=tmp_path)
        finally:
            if os.path.exists(tmp_path):
                os.remove(tmp_path)

    def test_12_ota_manager_verifies_real_local_firmware_sig_if_present(self):
        from ota_manager import BIN_PATH, INFO_PATH, parse_build_info, verify_ota_ecdsa_signature

        sig_path = BIN_PATH + ".sig"
        if not (os.path.isfile(BIN_PATH) and os.path.isfile(INFO_PATH) and os.path.isfile(sig_path)):
            self.skipTest("Local staged firmware release assets not present")
        with open(INFO_PATH, "r", encoding="utf-8") as f:
            info = parse_build_info(f.read())
        with open(BIN_PATH, "rb") as f:
            bin_data = f.read()
        with open(sig_path, "rb") as f:
            import base64
            sig_from_file = base64.b64encode(f.read()).decode("ascii")
        sig_b64 = info["signature"] or sig_from_file
        self.assertTrue(verify_ota_ecdsa_signature(bin_data, sig_b64))
        tampered = bytearray(bin_data)
        tampered[64] ^= 0x01
        with self.assertRaises(ValueError):
            verify_ota_ecdsa_signature(bytes(tampered), sig_b64)


if __name__ == "__main__":
    unittest.main()

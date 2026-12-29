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

    def test_13_tamper_self_test_endpoint_and_csrf(self):
        r_no_csrf = self.client.post("/api/ota/tamper-test")
        self.assertEqual(r_no_csrf.status_code, 403)
        self.assertFalse(r_no_csrf.json()["ok"])

        from ota_manager import BIN_PATH
        if not os.path.isfile(BIN_PATH):
            self.skipTest("Local firmware binary not present")
        r = self.client.post("/api/ota/tamper-test", headers=self.valid_headers)
        self.assertEqual(r.status_code, 200)
        body = r.json()
        self.assertTrue(body["ok"])
        self.assertTrue(body["original_verified"])
        self.assertTrue(body["sha256_mismatch"])
        self.assertTrue(body["ecdsa_rejected"])

    def test_14_firmware_ota_upload_enforces_ecdsa_and_post_forms(self):
        http_c = os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "http_server.c")
        with open(http_c, "r", encoding="utf-8") as f:
            src = f.read()
        self.assertIn('httpd_req_get_hdr_value_str(req, "X-OTA-Signature"', src)
        self.assertIn("mbedtls_sha256_update(&sha_ctx", src)
        self.assertIn("verify_ota_ecdsa_sig(digest, sig_b64)", src)
        self.assertIn('"/api/ota-rollback"', src)
        self.assertIn("sec_log_event(", src)
        self.assertIn("ota_canary_remaining_s()", src)
        self.assertIn("config.max_uri_handlers = 24;", src)
        self.assertNotIn('ESP_LOGI(TAG, "VPN query => %s", buf);', src)
        self.assertNotIn('ESP_LOGI(TAG, "Found URL query => %s", buf);', src)

        for hdr in ("page_config.h", "page_setup.h", "page_vpn.h"):
            with open(os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "pages", hdr), "r", encoding="utf-8") as f:
                txt = f.read()
            self.assertIn("method='POST'", txt, f"{hdr} should submit credentials via POST")

    def test_15_push_ota_attaches_ecdsa_signature_header(self):
        from unittest.mock import MagicMock, patch
        import ota_manager

        if not os.path.isfile(ota_manager.BIN_PATH):
            self.skipTest("Local firmware binary not present")

        captured = {}
        mock_resp = MagicMock()
        mock_resp.status_code = 200
        mock_resp.json.return_value = {"ok": True, "msg": "OK"}

        def fake_post(url, **kwargs):
            captured["url"] = url
            captured["headers"] = kwargs.get("headers", {})
            return mock_resp

        mock_client = MagicMock()
        mock_client.__enter__.return_value = mock_client
        mock_client.__exit__.return_value = False
        mock_client.post.side_effect = fake_post

        with patch("ota_manager.httpx.Client", return_value=mock_client):
            res = ota_manager.push_ota_over_wifi("192.168.4.1")
        self.assertTrue(res["ok"])
        self.assertTrue(res["ecdsa_signed"])
        self.assertIn("X-OTA-Signature", captured["headers"])
        self.assertTrue(len(captured["headers"]["X-OTA-Signature"]) > 20)

    def test_16_release_tag_allowlist_blocks_traversal_and_injection(self):
        from ota_manager import validate_release_tag

        for ok_tag in ("latest-ota", "v2.7.2", "v2.8.0", "v2.8.1"):
            self.assertEqual(validate_release_tag(ok_tag), ok_tag)
        for bad_tag in ("../main", "v2.8.0/evil", "v2.8;rm -rf /", "http://evil.com", "master", "v2.8"):
            with self.assertRaises(ValueError, msg=f"Should block tag {bad_tag!r}"):
                validate_release_tag(bad_tag)

        r_bad = self.client.get("/api/ota/check", params={"tag": "../secret"})
        self.assertEqual(r_bad.status_code, 400)
        self.assertFalse(r_bad.json()["ok"])

        r_dl_bad = self.client.post(
            "/api/ota/download",
            headers=self.valid_headers,
            json={"repo": "AhmerKhanNiazi/ESP32-Extender", "tag": "evil;cmd"},
        )
        self.assertEqual(r_dl_bad.status_code, 400)
        self.assertFalse(r_dl_bad.json()["ok"])

    def test_17_ota_versions_endpoint_lists_cached_and_latest(self):
        r = self.client.get("/api/ota/versions")
        self.assertEqual(r.status_code, 200)
        body = r.json()
        self.assertTrue(body["ok"])
        tags = [v["tag"] for v in body["versions"]]
        self.assertIn("latest-ota", tags)
        self.assertEqual(tags[0], "latest-ota")

    def test_18_firmware_config_has_version_selector_and_tag_validation(self):
        with open(os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "http_server.c"), "r", encoding="utf-8") as f:
            src = f.read()
        self.assertIn("is_valid_ota_tag(", src)
        self.assertIn("s_ota_target_tag", src)
        self.assertIn('"/api/ota-online-check"', src)
        self.assertIn('"/api/ota-online-update"', src)
        with open(os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "pages", "page_config.h"), "r", encoding="utf-8") as f:
            cfg = f.read()
        self.assertIn("onlineOtaTag", cfg)
        self.assertIn("v2.8.1", cfg)
        self.assertIn("v2.8.0", cfg)
        self.assertIn("v2.7.2", cfg)

    def test_19_serial_security_endpoint_csrf_and_validation(self):
        r_no_csrf = self.client.post("/api/serial/security", json={"ap_only_web": False})
        self.assertEqual(r_no_csrf.status_code, 403)
        self.assertFalse(r_no_csrf.json()["ok"])

        r_bad_auth = self.client.post(
            "/api/serial/security",
            headers=self.valid_headers,
            json={"ap_auth": "wep"},
        )
        self.assertEqual(r_bad_auth.status_code, 422)

        r_bad_ip = self.client.post(
            "/api/serial/security",
            headers=self.valid_headers,
            json={"ap_ip": "not_an_ip"},
        )
        self.assertEqual(r_bad_ip.status_code, 422)

    def test_20_full_serial_telemetry_parsing_and_redaction(self):
        from configure_wifi import parse_serial_telemetry, redact_output

        raw_cfg = (
            "STA Settings:\n  SSID: HomeWiFi\n  Hostname: esp32-extender-1\n"
            "AP Settings:\n  SSID: TeamESP 32\n  IP Address: 192.168.4.1\n"
            "  DNS Server: 1.1.1.1\n  Security: WPA2\n"
            "Web Interface: enabled (port 80, bind: AP )\n"
        )
        raw_st = (
            "Uptime: 01:05:48\nUplink AP: connected (ch 2, -31 dBm)\n"
            "Uplink IP: 192.168.1.116\nConnected clients: 2\nFree heap: 136496 bytes\n"
        )
        raw_ota = "Firmware version: 2.8.1\n"
        t = parse_serial_telemetry(raw_st, raw_cfg, raw_ota, "Watchdog: 120 seconds", "none (disabled)", "to_ap IP any 192.168.0.0/16 deny")
        self.assertEqual(t["sta_ssid"], "HomeWiFi")
        self.assertEqual(t["ap_ssid"], "TeamESP 32")
        self.assertEqual(t["uplink_ip"], "192.168.1.116")
        self.assertEqual(t["ap_auth"], "wpa2")
        self.assertTrue(t["web_bind_ap_only"])
        self.assertEqual(t["watchdog_s"], 120)
        self.assertEqual(t["led_gpio"], "none")
        self.assertTrue(t["acl_isolated"])
        self.assertEqual(t["version"], "2.8.1")

        leaked = redact_output(
            "ap_passwd secret1\nweb_password secret2\nvpn_privkey privKEY==\nvpn_psk pskKEY==\nPrivateKey = abc\nPresharedKey = def"
        )
        for bad in ("secret1", "secret2", "privKEY==", "pskKEY==", "abc", "def"):
            self.assertNotIn(bad, leaked)

    def test_21_http_server_csrf_guards_and_web_ui_status(self):
        with open(os.path.join(BASE_DIR, "firmware_src", "components", "http_server", "http_server.c"), "r", encoding="utf-8") as f:
            hc = f.read()
        for marker in ('"POST /config"', '"POST /setup"', '"POST /vpn"', '"/mappings"', '"/firewall"'):
            self.assertIn(marker, hc)
        with open(os.path.join(BASE_DIR, "firmware_src", "components", "cmd_router", "cmd_router.c"), "r", encoding="utf-8") as f:
            cc = f.read()
        self.assertIn('strcmp(argv[1], "status") == 0', cc)


if __name__ == "__main__":
    unittest.main()

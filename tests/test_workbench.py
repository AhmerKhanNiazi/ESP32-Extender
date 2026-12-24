import os
import sys
import unittest

BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if BASE_DIR not in sys.path:
    sys.path.insert(0, BASE_DIR)

from fastapi.testclient import TestClient

from configure_wifi import quote_arg, redact_output, validate_ap_password
from ota_manager import (
    MAX_FW_BYTES,
    get_local_firmware_info,
    validate_firmware_binary,
    validate_host,
    validate_repo_ref,
)
from workbench_server import WORKBENCH_CSRF_TOKEN, app


class TestHelpersAndSecurity(unittest.TestCase):
    def test_quote_arg(self):
        self.assertEqual(quote_arg("hello"), '"hello"')
        self.assertEqual(quote_arg('a"b'), '"a\\"b"')

    def test_redact_output_masks_secrets(self):
        raw = "Password: MySecret123\npasswd otherpass\nSTA=MySecret123"
        out = redact_output(raw, ["MySecret123"])
        self.assertNotIn("MySecret123", out)
        self.assertNotIn("otherpass", out)
        self.assertIn("<REDACTED>", out)

    def test_validate_ap_password(self):
        with self.assertRaises(ValueError):
            validate_ap_password("short")
        self.assertEqual(validate_ap_password("12345678"), "12345678")

    def test_validate_firmware_binary_valid(self):
        data = b"\xE9" + b"\x00" * (120 * 1024)
        meta = validate_firmware_binary(data)
        self.assertTrue(meta["magic_ok"])
        self.assertEqual(meta["size_bytes"], len(data))
        self.assertEqual(len(meta["sha256"]), 64)

    def test_validate_firmware_binary_rejects_bad_magic(self):
        with self.assertRaises(ValueError):
            validate_firmware_binary(b"\x00" * (120 * 1024))

    def test_validate_firmware_binary_rejects_too_small(self):
        with self.assertRaises(ValueError):
            validate_firmware_binary(b"\xE9" * 1024)

    def test_validate_firmware_binary_rejects_oversized(self):
        with self.assertRaises(ValueError):
            validate_firmware_binary(b"\xE9" + b"\x00" * (MAX_FW_BYTES + 1))

    def test_validate_host(self):
        self.assertEqual(validate_host("192.168.4.1"), "192.168.4.1")
        self.assertEqual(validate_host("esp32-extender-1.local"), "esp32-extender-1.local")
        for bad in ("", "http://192.168.4.1", "192.168.4.1; rm -rf /", "../etc"):
            with self.assertRaises(ValueError):
                validate_host(bad)

    def test_validate_repo_ref(self):
        validate_repo_ref("AhmerKhanNiazi/ESP32-Extender", "main")
        validate_repo_ref("martin-ger/esp32_nat_router", "master")
        with self.assertRaises(ValueError):
            validate_repo_ref("bad repo!", "master")
        with self.assertRaises(ValueError):
            validate_repo_ref("owner/repo", "../main")

    def test_local_firmware_info_valid(self):
        info = get_local_firmware_info()
        self.assertTrue(info["exists"])
        self.assertTrue(info["magic_ok"])
        self.assertEqual(len(info["sha256"]), 64)


class TestWorkbenchApi(unittest.TestCase):
    def setUp(self):
        self.client = TestClient(app)
        self.csrf_headers = {"X-Workbench-Token": WORKBENCH_CSRF_TOKEN}

    def test_ui_serves_offline_html(self):
        resp = self.client.get("/")
        self.assertEqual(resp.status_code, 200)
        self.assertIn("ESP32 Extender — Command Center", resp.text)
        self.assertNotIn("https://cdn.", resp.text)
        self.assertNotIn("fonts.googleapis.com", resp.text)

    def test_health_endpoint(self):
        resp = self.client.get("/api/health")
        self.assertEqual(resp.status_code, 200)
        body = resp.json()
        self.assertTrue(body["ok"])
        self.assertIn("firmware", body)
        self.assertEqual(len(body["presets"]), 2)

    def test_ports_endpoint(self):
        resp = self.client.get("/api/ports")
        self.assertEqual(resp.status_code, 200)
        self.assertTrue(resp.json()["ok"])

    def test_configure_rejects_short_ap_password(self):
        resp = self.client.post("/api/serial/configure", headers=self.csrf_headers, json={
            "sta_ssid": "TestNet",
            "sta_pass": "secret123",
            "ap_ssid": "ESP32 Test",
            "ap_pass": "1234",
        })
        self.assertEqual(resp.status_code, 422)

    def test_configure_rejects_bad_ip_and_watchdog(self):
        resp = self.client.post("/api/serial/configure", headers=self.csrf_headers, json={
            "sta_ssid": "TestNet",
            "ap_ssid": "ESP32 Test",
            "ap_pass": "12345678",
            "ap_ip": "999.999.1.1",
        })
        self.assertEqual(resp.status_code, 422)

        resp2 = self.client.post("/api/serial/configure", headers=self.csrf_headers, json={
            "sta_ssid": "TestNet",
            "ap_ssid": "ESP32 Test",
            "ap_pass": "12345678",
            "watchdog_s": 70000,
        })
        self.assertEqual(resp2.status_code, 422)

    def test_configure_rejects_bad_led_gpio(self):
        resp = self.client.post("/api/serial/configure", headers=self.csrf_headers, json={
            "sta_ssid": "TestNet",
            "ap_ssid": "ESP32 Test",
            "ap_pass": "12345678",
            "led_gpio": "99",
        })
        self.assertEqual(resp.status_code, 422)

    def test_ota_check_rejects_invalid_repo(self):
        resp = self.client.get("/api/ota/check", params={"repo": "invalid/repo/extra"})
        self.assertEqual(resp.status_code, 400)
        self.assertFalse(resp.json()["ok"])


if __name__ == "__main__":
    unittest.main()

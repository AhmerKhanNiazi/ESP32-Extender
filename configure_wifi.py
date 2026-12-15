import sys
import time
import serial


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else "COM4"
    sta_ssid = sys.argv[2] if len(sys.argv) > 2 else input("Main Wi-Fi SSID: ").strip()
    sta_pass = sys.argv[3] if len(sys.argv) > 3 else input("Main Wi-Fi Password: ").strip()
    ap_ssid = sys.argv[4] if len(sys.argv) > 4 else (input("Extender AP SSID [ESP32 Extender]: ").strip() or "ESP32 Extender")
    ap_pass = sys.argv[5] if len(sys.argv) > 5 else input("Extender AP Password (min 8 chars): ").strip()
    web_pass = sys.argv[6] if len(sys.argv) > 6 else ap_pass

    cmds = [
        f'set_sta "{sta_ssid}" "{sta_pass}"',
        f'set_ap "{ap_ssid}" "{ap_pass}"',
        f'set_router_password "{web_pass}"',
        "show config",
    ]
    with serial.Serial(port, 115200, timeout=1) as ser:
        ser.write(b"\r\n")
        time.sleep(0.5)
        ser.read_all()
        for cmd in cmds:
            ser.write((cmd + "\r\n").encode("utf-8"))
            time.sleep(1.5)
            print(">>>", cmd)
            print(ser.read_all().decode("utf-8", errors="replace").strip())
        ser.write(b"restart\r\n")
        time.sleep(5.0)
        print(">>> AFTER RESTART:")
        print(ser.read_all().decode("utf-8", errors="replace").strip())


if __name__ == "__main__":
    main()

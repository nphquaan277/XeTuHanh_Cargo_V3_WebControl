"""Automated API and WebSocket MAC-routing tests for Cargo V3 FastAPI backend."""

from fastapi.testclient import TestClient

from backend.main import app


def test_health_and_mac_validation():
    with TestClient(app) as client:
        r = client.get("/api/health")
        assert r.status_code == 200
        assert r.json()["status"] == "ok"

        bad = client.get("/api/devices/NOT-A-MAC")
        assert bad.status_code == 400

        missing = client.get("/api/devices/AA:BB:CC:DD:EE:FF")
        assert missing.status_code == 404


def test_esp_register_and_strict_mac_routing():
    mac_a = "AA:BB:CC:11:22:33"
    mac_b = "AA:BB:CC:44:55:66"

    with TestClient(app) as client:
        with client.websocket_connect("/ws/esp") as ws_a, client.websocket_connect("/ws/esp") as ws_b:
            ws_a.send_json({"type": "register", "mac": "aa-bb-cc-11-22-33", "name": "Cargo-A", "ip": "192.168.1.51"})
            reg_a = ws_a.receive_json()
            assert reg_a["type"] == "registered"
            assert reg_a["mac"] == mac_a

            ws_b.send_json({"type": "register", "mac": mac_b, "name": "Cargo-B", "ip": "192.168.1.52"})
            reg_b = ws_b.receive_json()
            assert reg_b["mac"] == mac_b

            # Verify both MACs appear in REST /api/devices
            devs = client.get("/api/devices").json()["devices"]
            macs = {d["mac"] for d in devs if d["online"]}
            assert mac_a in macs and mac_b in macs

            # Web client connects and locks strictly onto MAC A
            with client.websocket_connect(f"/ws/web?mac={mac_a}") as ws_web:
                init_msg = ws_web.receive_json()
                assert init_msg["type"] == "device_list"
                # initial cached telemetry for mac_a
                init_tel = ws_web.receive_json()
                assert init_tel["type"] == "telemetry"
                assert init_tel["data"]["mac"] == mac_a

                # Send drive command to MAC A via Web WS
                ws_web.send_json({"type": "drive", "mac": mac_a, "vx": 0.6, "wz": -0.2, "speed_limit": 80})
                ack = ws_web.receive_json()
                assert ack["type"] == "cmd_ack" and ack["delivered"] is True and ack["mac"] == mac_a

                # Only ESP A receives the command!
                cmd_a = ws_a.receive_json()
                assert cmd_a["type"] == "drive"
                assert cmd_a["mac"] == mac_a
                assert cmd_a["vx"] == 0.6

                # REST E-Stop targeting MAC B goes ONLY to ESP B
                er = client.post(f"/api/devices/{mac_b}/estop", json={"type": "estop", "active": True})
                assert er.status_code == 200
                cmd_b = ws_b.receive_json()
                assert cmd_b["type"] == "estop" and cmd_b["active"] is True and cmd_b["mac"] == mac_b

                # ESP A streams telemetry -> Web receives it
                ws_a.send_json({
                    "type": "telemetry",
                    "mac": mac_a,
                    "battery_v": 11.7,
                    "tof_mid_mm": 420,
                    "heading_deg": 123.5,
                })
                tel = ws_web.receive_json()
                assert tel["type"] == "telemetry"
                assert tel["data"]["battery_v"] == 11.7
                assert tel["data"]["tof_mid_mm"] == 420


def test_simulator_toggle_and_rest_command():
    with TestClient(app) as client:
        on = client.post("/api/simulator/toggle?enabled=true")
        assert on.status_code == 200
        sim_mac = on.json()["device"]["mac"]
        assert on.json()["simulator_enabled"] is True

        cmd = client.post(
            f"/api/devices/{sim_mac}/command",
            json={"type": "drive", "vx": 0.5, "wz": 0.0, "speed_limit": 75},
        )
        assert cmd.status_code == 200
        assert cmd.json()["delivered"] is True

        off = client.post("/api/simulator/toggle?enabled=false")
        assert off.status_code == 200
        assert off.json()["simulator_enabled"] is False

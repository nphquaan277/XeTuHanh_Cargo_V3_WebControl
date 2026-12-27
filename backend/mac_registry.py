"""MAC-keyed ESP32-S3 device registry, WebSocket router, and built-in simulator."""

from __future__ import annotations

import asyncio
import math
import time
from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Any, Dict, List, Optional, Set

from fastapi import WebSocket

from .models import DeviceSummary, TelemetrySnapshot, normalize_mac


def _utc_now_iso() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


@dataclass
class ConnectedESP:
    mac: str
    name: str
    ip: str = ""
    firmware: str = "3.1.0"
    rssi: int = -55
    online: bool = True
    simulated: bool = False
    ws: Optional[WebSocket] = None
    last_seen_mono: float = field(default_factory=time.monotonic)
    last_seen_iso: str = field(default_factory=_utc_now_iso)
    telemetry: TelemetrySnapshot = field(default_factory=lambda: TelemetrySnapshot(mac="00:00:00:00:00:00"))

    def to_summary(self) -> DeviceSummary:
        return DeviceSummary(
            mac=self.mac,
            name=self.name,
            online=self.online,
            simulated=self.simulated,
            ip=self.ip,
            firmware=self.firmware,
            rssi=self.rssi,
            last_seen_iso=self.last_seen_iso,
            telemetry=self.telemetry,
        )


@dataclass(eq=False)
class WebClient:
    ws: WebSocket
    target_mac: Optional[str] = None


class MacDeviceRegistry:
    """Routes commands strictly by ESP32 MAC address and fans out live telemetry."""

    SIM_MAC = "24:6F:28:CA:56:03"

    def __init__(self) -> None:
        self._devices: Dict[str, ConnectedESP] = {}
        self._web_clients: Set[WebClient] = set()
        self._lock = asyncio.Lock()

        # Built-in virtual ESP32-S3 simulator state (for instant Web testing)
        self._sim_task: Optional[asyncio.Task] = None
        self._sim_enabled: bool = False
        self._sim_vx: float = 0.0
        self._sim_wz: float = 0.0
        self._sim_speed_limit: int = 70
        self._sim_last_cmd_mono: float = 0.0
        self._sim_estop: bool = False
        self._sim_obstacle_guard: bool = True
        self._sim_stop_dist_mm: int = 250
        self._sim_led_mode: str = "headlight"
        self._sim_heading: float = 35.0
        self._sim_lat: float = 10.776889
        self._sim_lon: float = 106.700806
        self._sim_batt_v: float = 11.92

    # ------------------------------------------------------------------
    # ESP32 Hardware Registration & Telemetry
    # ------------------------------------------------------------------
    async def register_esp(
        self,
        raw_mac: str,
        ws: WebSocket,
        name: str = "CargoV3-ESP32S3",
        ip: str = "",
        firmware: str = "3.1.0",
        rssi: int = -55,
    ) -> ConnectedESP:
        mac = normalize_mac(raw_mac)
        async with self._lock:
            existing = self._devices.get(mac)
            if existing and existing.ws is not None and existing.ws is not ws:
                try:
                    await existing.ws.close(code=1000, reason="Replaced by newer ESP session")
                except Exception:
                    pass
            dev = ConnectedESP(
                mac=mac,
                name=name or f"CargoV3-{mac[-5:]}",
                ip=ip,
                firmware=firmware,
                rssi=rssi,
                online=True,
                simulated=False,
                ws=ws,
                telemetry=TelemetrySnapshot(mac=mac, rssi=rssi),
            )
            self._devices[mac] = dev
        await self.broadcast_device_list()
        return dev

    async def unregister_esp(self, mac: str, ws: Optional[WebSocket] = None) -> None:
        norm = normalize_mac(mac)
        async with self._lock:
            dev = self._devices.get(norm)
            if dev is None:
                return
            if ws is not None and dev.ws is not ws:
                return
            dev.online = False
            dev.ws = None
            dev.last_seen_iso = _utc_now_iso()
        await self.broadcast_device_list()

    async def update_telemetry(self, raw_mac: str, payload: Dict[str, Any]) -> Optional[TelemetrySnapshot]:
        mac = normalize_mac(raw_mac)
        data = dict(payload)
        data["mac"] = mac
        snap = TelemetrySnapshot(**data)
        async with self._lock:
            dev = self._devices.get(mac)
            if dev is None:
                return None
            dev.telemetry = snap
            dev.rssi = snap.rssi
            dev.last_seen_mono = time.monotonic()
            dev.last_seen_iso = _utc_now_iso()
        await self.broadcast_telemetry(mac, snap)
        return snap

    # ------------------------------------------------------------------
    # Web Client Subscriptions
    # ------------------------------------------------------------------
    async def add_web_client(self, ws: WebSocket, target_mac: Optional[str] = None) -> WebClient:
        norm = normalize_mac(target_mac) if target_mac else None
        client = WebClient(ws=ws, target_mac=norm)
        async with self._lock:
            self._web_clients.add(client)
        await self._send_safe(ws, {
            "type": "device_list",
            "devices": [d.model_dump() for d in await self.list_devices()],
        })
        if norm:
            dev = await self.get_device(norm)
            if dev and dev.telemetry:
                await self._send_safe(ws, {"type": "telemetry", "data": dev.telemetry.model_dump()})
        return client

    async def set_web_target_mac(self, client: WebClient, raw_mac: Optional[str]) -> Optional[str]:
        norm = normalize_mac(raw_mac) if raw_mac else None
        client.target_mac = norm
        if norm:
            dev = await self.get_device(norm)
            if dev and dev.telemetry:
                await self._send_safe(client.ws, {"type": "telemetry", "data": dev.telemetry.model_dump()})
        return norm

    async def remove_web_client(self, client: WebClient) -> None:
        async with self._lock:
            self._web_clients.discard(client)

    # ------------------------------------------------------------------
    # Queries & Strict MAC Command Routing
    # ------------------------------------------------------------------
    async def list_devices(self) -> List[DeviceSummary]:
        async with self._lock:
            devs = sorted(
                self._devices.values(),
                key=lambda d: (not d.online, d.simulated, d.mac),
            )
            return [d.to_summary() for d in devs]

    async def get_device(self, raw_mac: str) -> Optional[DeviceSummary]:
        mac = normalize_mac(raw_mac)
        async with self._lock:
            dev = self._devices.get(mac)
            return dev.to_summary() if dev else None

    async def send_command_to_mac(self, raw_mac: str, command: Dict[str, Any]) -> Dict[str, Any]:
        mac = normalize_mac(raw_mac)
        async with self._lock:
            dev = self._devices.get(mac)
            if dev is None or not dev.online:
                return {"delivered": False, "mac": mac, "reason": "device_offline_or_unknown"}
            is_sim = dev.simulated
            ws = dev.ws

        cmd_payload = dict(command)
        cmd_payload["mac"] = mac
        cmd_payload["server_ts_ms"] = int(time.time() * 1000)

        if is_sim:
            self._apply_sim_command(cmd_payload)
            return {"delivered": True, "mac": mac, "simulated": True, "command": cmd_payload}

        if ws is None:
            return {"delivered": False, "mac": mac, "reason": "websocket_missing"}

        ok = await self._send_safe(ws, cmd_payload)
        if not ok:
            await self.unregister_esp(mac, ws)
            return {"delivered": False, "mac": mac, "reason": "send_failed"}
        return {"delivered": True, "mac": mac, "simulated": False, "command": cmd_payload}

    async def estop_all(self, active: bool = True) -> List[Dict[str, Any]]:
        async with self._lock:
            online_macs = [m for m, d in self._devices.items() if d.online]
        results = []
        for mac in online_macs:
            results.append(await self.send_command_to_mac(mac, {"type": "estop", "active": active}))
        return results

    # ------------------------------------------------------------------
    # Broadcasts to Web Clients
    # ------------------------------------------------------------------
    async def broadcast_device_list(self) -> None:
        devices = [d.model_dump() for d in await self.list_devices()]
        msg = {"type": "device_list", "devices": devices}
        async with self._lock:
            clients = list(self._web_clients)
        for c in clients:
            await self._send_safe(c.ws, msg)

    async def broadcast_telemetry(self, mac: str, snap: TelemetrySnapshot) -> None:
        msg = {"type": "telemetry", "data": snap.model_dump()}
        async with self._lock:
            clients = [c for c in self._web_clients if c.target_mac is None or c.target_mac == mac]
        for c in clients:
            await self._send_safe(c.ws, msg)

    @staticmethod
    async def _send_safe(ws: WebSocket, payload: Dict[str, Any]) -> bool:
        try:
            await ws.send_json(payload)
            return True
        except Exception:
            return False

    # ------------------------------------------------------------------
    # Built-In Virtual ESP32-S3 Simulator (MAC: 24:6F:28:CA:56:03)
    # ------------------------------------------------------------------
    @property
    def simulator_enabled(self) -> bool:
        return self._sim_enabled

    async def set_simulator(self, enabled: bool) -> DeviceSummary:
        if enabled and not self._sim_enabled:
            self._sim_enabled = True
            self._sim_estop = False
            self._sim_vx = 0.0
            self._sim_wz = 0.0
            self._sim_last_cmd_mono = time.monotonic()
            async with self._lock:
                self._devices[self.SIM_MAC] = ConnectedESP(
                    mac=self.SIM_MAC,
                    name="CargoV3-Sim (Virtual ESP32-S3)",
                    ip="127.0.0.1 (sim)",
                    firmware="3.1.0-sim",
                    rssi=-44,
                    online=True,
                    simulated=True,
                    ws=None,
                    telemetry=TelemetrySnapshot(mac=self.SIM_MAC, battery_v=self._sim_batt_v, rssi=-44),
                )
            self._sim_task = asyncio.create_task(self._simulator_loop())
            await self.broadcast_device_list()
        elif not enabled and self._sim_enabled:
            self._sim_enabled = False
            if self._sim_task:
                self._sim_task.cancel()
                try:
                    await self._sim_task
                except asyncio.CancelledError:
                    pass
                self._sim_task = None
            async with self._lock:
                dev = self._devices.get(self.SIM_MAC)
                if dev:
                    dev.online = False
            await self.broadcast_device_list()
        dev_sum = await self.get_device(self.SIM_MAC)
        assert dev_sum is not None
        return dev_sum

    def _apply_sim_command(self, cmd: Dict[str, Any]) -> None:
        ctype = cmd.get("type")
        self._sim_last_cmd_mono = time.monotonic()
        if ctype == "drive":
            self._sim_vx = max(-1.0, min(1.0, float(cmd.get("vx", 0.0))))
            self._sim_wz = max(-1.0, min(1.0, float(cmd.get("wz", 0.0))))
            self._sim_speed_limit = max(20, min(100, int(cmd.get("speed_limit", 70))))
            if "obstacle_guard" in cmd:
                self._sim_obstacle_guard = bool(cmd["obstacle_guard"])
        elif ctype == "estop":
            self._sim_estop = bool(cmd.get("active", True))
            if self._sim_estop:
                self._sim_vx = 0.0
                self._sim_wz = 0.0
        elif ctype == "led":
            self._sim_led_mode = str(cmd.get("mode", "headlight"))
        elif ctype == "safety":
            self._sim_obstacle_guard = bool(cmd.get("obstacle_guard", True))
            self._sim_stop_dist_mm = int(cmd.get("stop_dist_mm", 250))

    async def _simulator_loop(self) -> None:
        t0 = time.monotonic()
        while self._sim_enabled:
            now = time.monotonic()
            dt = 0.1
            elapsed = now - t0
            wd_tripped = (now - self._sim_last_cmd_mono) > 0.55 and (abs(self._sim_vx) > 0.01 or abs(self._sim_wz) > 0.01)

            # Simulate oscillating obstacle corridor
            tof_l = int(680 + 260 * math.sin(elapsed * 0.45))
            tof_m = int(760 + 380 * math.cos(elapsed * 0.35))
            tof_r = int(650 + 240 * math.sin(elapsed * 0.55 + 1.2))
            us_f = max(80, tof_m + int(15 * math.sin(elapsed * 2.1)))
            min_front = min(tof_l, tof_m, tof_r, us_f)

            eff_vx = 0.0 if (self._sim_estop or wd_tripped) else self._sim_vx
            eff_wz = 0.0 if (self._sim_estop or wd_tripped) else self._sim_wz
            obs_blocked = False
            if self._sim_obstacle_guard and eff_vx > 0.0 and min_front < self._sim_stop_dist_mm:
                eff_vx = 0.0
                obs_blocked = True

            scale = self._sim_speed_limit / 100.0
            left_cmd = max(-1.0, min(1.0, (eff_vx - eff_wz) * scale))
            right_cmd = max(-1.0, min(1.0, (eff_vx + eff_wz) * scale))
            rpm_l = round(left_cmd * 111.0, 1)
            rpm_r = round(right_cmd * 111.0, 1)

            self._sim_heading = (self._sim_heading - eff_wz * 95.0 * dt) % 360.0
            speed_mps = eff_vx * scale * 0.395  # 68mm wheel @ 111 rpm ~ 0.395 m/s
            rad = math.radians(self._sim_heading)
            self._sim_lat += (speed_mps * math.cos(rad) * dt) / 111111.0
            self._sim_lon += (speed_mps * math.sin(rad) * dt) / (111111.0 * math.cos(math.radians(self._sim_lat)))

            load_a = round(0.78 + (abs(left_cmd) + abs(right_cmd)) * 1.45, 2)
            self._sim_batt_v = max(10.2, self._sim_batt_v - 0.00008 * load_a)
            batt_pct = max(0, min(100, int((self._sim_batt_v - 9.9) / (12.6 - 9.9) * 100)))

            payload = {
                "mac": self.SIM_MAC,
                "ts_ms": int(elapsed * 1000),
                "battery_v": round(self._sim_batt_v, 2),
                "battery_a": load_a,
                "battery_w": round(self._sim_batt_v * load_a, 1),
                "battery_pct": batt_pct,
                "low_battery": self._sim_batt_v < 10.8,
                "tof_left_mm": tof_l,
                "tof_mid_mm": tof_m,
                "tof_right_mm": tof_r,
                "us_front_mm": us_f,
                "obstacle_blocked": obs_blocked,
                "obstacle_guard": self._sim_obstacle_guard,
                "pitch_deg": round(1.2 * eff_vx + 0.3 * math.sin(elapsed), 1),
                "roll_deg": round(-1.5 * eff_wz + 0.2 * math.cos(elapsed * 0.7), 1),
                "yaw_deg": round(self._sim_heading, 1),
                "heading_deg": round(self._sim_heading, 1),
                "gps_fix": True,
                "gps_sats": 9,
                "gps_lat": round(self._sim_lat, 6),
                "gps_lon": round(self._sim_lon, 6),
                "gps_speed_kmh": round(abs(speed_mps) * 3.6, 2),
                "rpm_left": rpm_l,
                "rpm_right": rpm_r,
                "pwm_left": int(left_cmd * 1023),
                "pwm_right": int(right_cmd * 1023),
                "estop": self._sim_estop,
                "watchdog_tripped": wd_tripped,
                "led_mode": self._sim_led_mode,
                "rssi": -44 + int(2 * math.sin(elapsed)),
            }
            await self.update_telemetry(self.SIM_MAC, payload)
            await asyncio.sleep(dt)

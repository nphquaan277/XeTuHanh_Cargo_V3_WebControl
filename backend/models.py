"""Pydantic schemas and MAC address validation for Cargo V3 Web Control."""

from __future__ import annotations

import re
from typing import Literal, Optional
from pydantic import BaseModel, Field, field_validator

MAC_REGEX = re.compile(r"^([0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}$")


def normalize_mac(raw: str) -> str:
    """Validate and normalize an ESP32 MAC address to uppercase AA:BB:CC:DD:EE:FF."""
    cleaned = (raw or "").strip().replace("-", ":").upper()
    if not MAC_REGEX.match(cleaned):
        raise ValueError(
            f"Invalid MAC address '{raw}'. Expected format AA:BB:CC:DD:EE:FF."
        )
    return cleaned


class DriveCommand(BaseModel):
    """4WD Skid-Steer differential drive command targeted to a specific ESP MAC."""

    type: Literal["drive"] = "drive"
    vx: float = Field(0.0, ge=-1.0, le=1.0, description="Forward/reverse throttle [-1, 1]")
    wz: float = Field(0.0, ge=-1.0, le=1.0, description="Yaw turn rate [-1, 1], +left/-right")
    speed_limit: int = Field(70, ge=20, le=100, description="Max PWM duty cap in percent")
    obstacle_guard: bool = Field(True, description="Auto-brake forward motion if <25cm")


class LedCommand(BaseModel):
    """Control front & rear 8-LED NeoPixel strips via 74AHCT125."""

    type: Literal["led"] = "led"
    mode: Literal["off", "headlight", "police", "hazard", "rainbow", "solid"] = "headlight"
    r: int = Field(0, ge=0, le=255)
    g: int = Field(210, ge=0, le=255)
    b: int = Field(255, ge=0, le=255)
    brightness: int = Field(96, ge=0, le=128, description="Capped at 128 (50%) for UBEC #2 safety")


class BuzzerCommand(BaseModel):
    """Control 5V Active Buzzer on GPIO 48 (S8050 low-side driver)."""

    type: Literal["buzzer"] = "buzzer"
    duration_ms: int = Field(180, ge=30, le=1500)
    beeps: int = Field(1, ge=1, le=5)


class EstopCommand(BaseModel):
    """Immediate Emergency Stop toggle."""

    type: Literal["estop"] = "estop"
    active: bool = True


class SafetyConfigCommand(BaseModel):
    """Configure runtime safety thresholds."""

    type: Literal["safety"] = "safety"
    obstacle_guard: bool = True
    stop_dist_mm: int = Field(250, ge=100, le=800)


class GenericDeviceCommand(BaseModel):
    """REST payload accepted by POST /api/devices/{mac}/command."""

    type: Literal["drive", "led", "buzzer", "estop", "safety", "ping"]
    vx: float = Field(0.0, ge=-1.0, le=1.0)
    wz: float = Field(0.0, ge=-1.0, le=1.0)
    speed_limit: int = Field(70, ge=20, le=100)
    obstacle_guard: bool = True
    stop_dist_mm: int = Field(250, ge=100, le=800)
    mode: Literal["off", "headlight", "police", "hazard", "rainbow", "solid"] = "headlight"
    r: int = Field(0, ge=0, le=255)
    g: int = Field(210, ge=0, le=255)
    b: int = Field(255, ge=0, le=255)
    brightness: int = Field(96, ge=0, le=128)
    duration_ms: int = Field(180, ge=30, le=1500)
    beeps: int = Field(1, ge=1, le=5)
    active: bool = True


class TelemetrySnapshot(BaseModel):
    """Live telemetry pushed from ESP32-S3 N16R8 at 10 Hz."""

    mac: str
    ts_ms: int = 0
    battery_v: float = 11.8
    battery_a: float = 0.85
    battery_w: float = 10.0
    battery_pct: int = 82
    low_battery: bool = False
    tof_left_mm: int = 1200
    tof_mid_mm: int = 1200
    tof_right_mm: int = 1200
    us_front_mm: int = 1200
    obstacle_blocked: bool = False
    obstacle_guard: bool = True
    pitch_deg: float = 0.0
    roll_deg: float = 0.0
    yaw_deg: float = 0.0
    heading_deg: float = 0.0
    gps_fix: bool = False
    gps_sats: int = 0
    gps_lat: float = 10.776889
    gps_lon: float = 106.700806
    gps_speed_kmh: float = 0.0
    rpm_left: float = 0.0
    rpm_right: float = 0.0
    pwm_left: int = 0
    pwm_right: int = 0
    estop: bool = False
    watchdog_tripped: bool = False
    led_mode: str = "headlight"
    rssi: int = -55

    @field_validator("mac")
    @classmethod
    def _val_mac(cls, v: str) -> str:
        return normalize_mac(v)


class DeviceSummary(BaseModel):
    """Public device record returned by GET /api/devices."""

    mac: str
    name: str
    online: bool
    simulated: bool = False
    ip: str = ""
    firmware: str = "3.1.0"
    rssi: int = -55
    last_seen_iso: str
    telemetry: Optional[TelemetrySnapshot] = None

"""FastAPI WebSocket & REST server for MAC-addressed ESP32-S3 Cargo V3 control."""

from __future__ import annotations

from contextlib import asynccontextmanager
from pathlib import Path
from typing import Any, Dict, Optional

from fastapi import FastAPI, HTTPException, Query, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles

from .mac_registry import MacDeviceRegistry
from .models import EstopCommand, GenericDeviceCommand, normalize_mac

ROOT_DIR = Path(__file__).resolve().parent.parent
FRONTEND_DIR = ROOT_DIR / "frontend"

registry = MacDeviceRegistry()


@asynccontextmanager
async def lifespan(_app: FastAPI):
    yield
    if registry.simulator_enabled:
        await registry.set_simulator(False)


app = FastAPI(
    title="Xe Tu Hanh Cargo V3 — MAC Control API",
    version="3.1.0",
    description="FastAPI WebSocket & REST controller routing commands to ESP32-S3 robots strictly by MAC address.",
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


# ---------------------------------------------------------------------------
# REST API
# ---------------------------------------------------------------------------
@app.get("/api/health")
async def health() -> Dict[str, Any]:
    devices = await registry.list_devices()
    return {
        "status": "ok",
        "version": "3.1.0",
        "online_devices": sum(1 for d in devices if d.online),
        "total_devices": len(devices),
        "simulator_enabled": registry.simulator_enabled,
    }


@app.get("/api/devices")
async def get_devices() -> Dict[str, Any]:
    devices = await registry.list_devices()
    return {"devices": [d.model_dump() for d in devices]}


@app.get("/api/devices/{mac}")
async def get_device(mac: str) -> Dict[str, Any]:
    try:
        norm = normalize_mac(mac)
    except ValueError as exc:
        raise HTTPException(status_code=400, detail=str(exc)) from exc
    dev = await registry.get_device(norm)
    if dev is None:
        raise HTTPException(status_code=404, detail=f"ESP32 MAC {norm} not found")
    return dev.model_dump()


@app.post("/api/devices/{mac}/command")
async def post_device_command(mac: str, cmd: GenericDeviceCommand) -> Dict[str, Any]:
    try:
        norm = normalize_mac(mac)
    except ValueError as exc:
        raise HTTPException(status_code=400, detail=str(exc)) from exc
    res = await registry.send_command_to_mac(norm, cmd.model_dump())
    if not res["delivered"]:
        raise HTTPException(status_code=404, detail=f"ESP32 MAC {norm} is offline or not connected")
    return res


@app.post("/api/devices/{mac}/estop")
async def post_device_estop(mac: str, body: Optional[EstopCommand] = None) -> Dict[str, Any]:
    try:
        norm = normalize_mac(mac)
    except ValueError as exc:
        raise HTTPException(status_code=400, detail=str(exc)) from exc
    active = True if body is None else body.active
    res = await registry.send_command_to_mac(norm, {"type": "estop", "active": active})
    if not res["delivered"]:
        raise HTTPException(status_code=404, detail=f"ESP32 MAC {norm} is offline or not connected")
    return res


@app.post("/api/estop-all")
async def post_estop_all(active: bool = True) -> Dict[str, Any]:
    results = await registry.estop_all(active=active)
    return {"estop_active": active, "targets": results}


@app.post("/api/simulator/toggle")
async def toggle_simulator(enabled: Optional[bool] = None) -> Dict[str, Any]:
    target = (not registry.simulator_enabled) if enabled is None else enabled
    dev = await registry.set_simulator(target)
    return {"simulator_enabled": registry.simulator_enabled, "device": dev.model_dump()}


# ---------------------------------------------------------------------------
# WebSocket: ESP32-S3 Hardware Endpoint (/ws/esp)
# ---------------------------------------------------------------------------
@app.websocket("/ws/esp")
async def ws_esp_endpoint(ws: WebSocket) -> None:
    await ws.accept()
    registered_mac: Optional[str] = None
    client_ip = ws.client.host if ws.client else ""
    try:
        while True:
            msg = await ws.receive_json()
            mtype = msg.get("type")
            if mtype == "register":
                raw_mac = msg.get("mac", "")
                try:
                    dev = await registry.register_esp(
                        raw_mac=raw_mac,
                        ws=ws,
                        name=str(msg.get("name", "CargoV3-ESP32S3")),
                        ip=str(msg.get("ip", client_ip)),
                        firmware=str(msg.get("fw", "3.1.0")),
                        rssi=int(msg.get("rssi", -55)),
                    )
                    registered_mac = dev.mac
                    await ws.send_json({"type": "registered", "mac": dev.mac, "status": "ok"})
                except ValueError as exc:
                    await ws.send_json({"type": "error", "detail": str(exc)})
            elif mtype == "telemetry":
                mac_in = msg.get("mac") or registered_mac
                if not mac_in:
                    await ws.send_json({"type": "error", "detail": "Register MAC before sending telemetry"})
                    continue
                if registered_mac is None:
                    dev = await registry.register_esp(raw_mac=mac_in, ws=ws, ip=client_ip)
                    registered_mac = dev.mac
                await registry.update_telemetry(registered_mac, msg)
            elif mtype == "pong":
                pass
    except WebSocketDisconnect:
        pass
    finally:
        if registered_mac:
            await registry.unregister_esp(registered_mac, ws)


# ---------------------------------------------------------------------------
# WebSocket: Browser Control Dashboard Endpoint (/ws/web)
# ---------------------------------------------------------------------------
@app.websocket("/ws/web")
async def ws_web_endpoint(ws: WebSocket, mac: Optional[str] = Query(default=None)) -> None:
    await ws.accept()
    try:
        client = await registry.add_web_client(ws, target_mac=mac)
    except ValueError as exc:
        await ws.send_json({"type": "error", "detail": str(exc)})
        await ws.close(code=1008)
        return

    try:
        while True:
            msg = await ws.receive_json()
            mtype = msg.get("type")
            if mtype == "select_mac":
                raw = msg.get("mac")
                try:
                    selected = await registry.set_web_target_mac(client, raw if raw else None)
                    await ws.send_json({"type": "selected_mac", "mac": selected})
                except ValueError as exc:
                    await ws.send_json({"type": "error", "detail": str(exc)})
            elif mtype in ("drive", "led", "buzzer", "estop", "safety", "ping"):
                target_raw = msg.get("mac") or client.target_mac
                if not target_raw:
                    await ws.send_json({"type": "error", "detail": "No target ESP32 MAC selected"})
                    continue
                try:
                    res = await registry.send_command_to_mac(target_raw, msg)
                    await ws.send_json({"type": "cmd_ack", **res})
                except ValueError as exc:
                    await ws.send_json({"type": "error", "detail": str(exc)})
            elif mtype == "list_devices":
                devices = await registry.list_devices()
                await ws.send_json({"type": "device_list", "devices": [d.model_dump() for d in devices]})
    except WebSocketDisconnect:
        pass
    finally:
        await registry.remove_web_client(client)


# ---------------------------------------------------------------------------
# Static Frontend Serving (HTML / CSS / JS)
# ---------------------------------------------------------------------------
if FRONTEND_DIR.exists():
    app.mount("/css", StaticFiles(directory=str(FRONTEND_DIR / "css")), name="css")
    app.mount("/js", StaticFiles(directory=str(FRONTEND_DIR / "js")), name="js")


@app.get("/", include_in_schema=False)
async def serve_index() -> FileResponse:
    return FileResponse(str(FRONTEND_DIR / "index.html"))

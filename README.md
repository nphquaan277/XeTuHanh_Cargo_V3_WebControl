# Xe Tự Hành Cargo V3 (30 × 22 cm) — Web Điều Khiển Qua MAC ESP32-S3, Sơ Đồ Mạch Hàn, Part List & Firmware `.ino`

> **Web điều khiển công khai (Render Live HTTPS/WSS):** https://xetuhanh-cargo-v3-webcontrol.onrender.com

Hệ thống hoàn chỉnh cho xe robot tự hành chở hàng 4WD Skid-Steer **Cargo V3** (kích thước phủ bì **`299.5 × 219.2 × 228.5 mm`**, đồng bộ thiết kế SOLIDWORKS 2025):

- **Web Control Dashboard** (`HTML5 / CSS3 / Vanilla JS`) + **Backend Python (`FastAPI` + `WebSocket`)** định tuyến lệnh điều khiển và telemetry **chính xác theo địa chỉ MAC của ESP32-S3 (`AA:BB:CC:DD:EE:FF`)**.
- **Firmware Arduino `.ino`** cho **ESP32-S3 N16R8** (`25/25` GPIO sạch, PID 2 encoder, Watchdog `500 ms`, tự phanh tránh vật cản `< 25 cm`, `INA219`, `3× VL53L0X + PCF8574`, `HC-SR04`, `MPU6500`, `BMM150`, `GPS NEO-M8N`, `2× NeoPixel`, `Buzzer`, `TFT 3.2" ILI9341 HUD`).
- **Sơ đồ đi dây, Bản đồ hàn Perfboard `7×9 cm` & Sơ đồ chân 10 cụm** (bản HTML tương tác + Markdown).
- **Part List đầy đủ 5 sheet Excel + Markdown** (Linh kiện điện tử, Cơ khí `30×22 cm`, Ốc bu lông/Tán/Long đền/Trụ đỡ 1:1 theo CAD +20%, Rào cái/Rào đực, Domino `Star-GND` & `KF301`, Jack & dây điện).

---

## Cấu trúc Thư mục

```text
XeTuHanh_Cargo_V3_WebControl/
├── backend/
│   ├── main.py                # FastAPI server (REST + /ws/esp + /ws/web + Static UI)
│   ├── mac_registry.py        # Bộ định tuyến theo MAC + ESP32-S3 giả lập tích hợp
│   ├── models.py              # Pydantic schema + chuẩn hóa/kiểm tra địa chỉ MAC
│   ├── requirements.txt
│   └── tests/test_api.py      # Bộ kiểm thử pytest tự động
├── frontend/
│   ├── index.html             # Giao diện Cyber-Cargo HUD (Desktop + Mobile)
│   ├── css/style.css
│   └── js/
│       ├── joystick.js        # Joystick ảo cảm ứng/chuột mượt
│       └── app.js             # WebSocket client khóa MAC + WASD + Telemetry
├── firmware/
│   └── CargoV3_ESP32S3_MAC/
│       ├── CargoV3_ESP32S3_MAC.ino
│       ├── config_pins.h      # Khóa cứng 25/25 GPIO sạch + static_assert
│       └── README.md          # Hướng dẫn cài thư viện & cấu hình Arduino IDE
├── docs/
│   ├── so_do_di_day_mach_han.html  # Atlas tương tác 4 tab (Nguồn, Perfboard, 10 cụm, Checklist)
│   └── SO_DO_DI_DAY_VA_MACH_HAN.md # Tài liệu sơ đồ đi dây & mạch hàn chuẩn GitHub
├── bom/
│   ├── PartList_Cargo_V3_30x22cm.xlsx # File Excel 5 sheet công thức động (0 lỗi)
│   └── PART_LIST_CARGO_V3.md          # Part List Markdown đầy đủ
├── Dockerfile
└── render.yaml                # Cấu hình deploy 1-click lên Render.com
```

---

## 1. Chạy nhanh Web Control (FastAPI + HTML/CSS/JS)

```bash
python -m venv .venv
# Windows PowerShell:
.\.venv\Scripts\Activate.ps1
# Linux / macOS:
# source .venv/bin/activate

pip install -r backend/requirements.txt
uvicorn backend.main:app --host 0.0.0.0 --port 8000 --reload
```

Mở trình duyệt tại **`http://localhost:8000`**:
- Nếu **chưa cắm ESP32-S3 thật**: bấm nút **`ESP Giả lập: TẮT`** trên thanh trên cùng để kích hoạt xe ảo (`MAC: 24:6F:28:CA:56:03`), kéo Joystick hoặc bấm phím `W / A / S / D`, `Space` (`E-STOP`), `H` (`Còi`) để kiểm thử ngay.
- Nếu đã nạp ESP32-S3 thật: chọn địa chỉ MAC từ danh sách **Xe Online** hoặc nhập tay MAC (`AA:BB:CC:DD:EE:FF`) rồi bấm **Khóa MAC**.

### Chạy kiểm thử tự động (`pytest`)
```bash
pytest -v backend/tests/test_api.py
```

---

## 2. Giao thức Định tuyến theo MAC (REST & WebSocket)

| Endpoint | Phương thức / Giao thức | Chức năng |
|---|---|---|
| `/ws/esp` | WebSocket | ESP32-S3 gửi `{"type":"register","mac":"AA:BB:CC:DD:EE:FF",...}` và stream `telemetry` 10 Hz |
| `/ws/web?mac=...` | WebSocket | Web Dashboard chọn/khóa MAC mục tiêu, gửi lệnh `drive/estop/led/buzzer/safety` |
| `/api/devices` | `GET` | Liệt kê tất cả ESP32 theo MAC (online/offline, IP, RSSI, telemetry gần nhất) |
| `/api/devices/{mac}/command` | `POST` | Gửi lệnh điều khiển trực tiếp tới đúng 1 xe theo MAC |
| `/api/devices/{mac}/estop` | `POST` | Kích/gỡ dừng khẩn cấp E-Stop theo MAC |
| `/api/simulator/toggle` | `POST` | Bật/tắt ESP32-S3 giả lập (`24:6F:28:CA:56:03`) |

---

## 3. Nạp Firmware `.ino` cho ESP32-S3 N16R8
Xem chi tiết tại [firmware/CargoV3_ESP32S3_MAC/README.md](./firmware/CargoV3_ESP32S3_MAC/README.md).

## 4. Sơ đồ đi dây, Mạch hàn Perfboard & Part List
- Sơ đồ đi dây & bản đồ hàn Perfboard `7×9 cm`: [docs/SO_DO_DI_DAY_VA_MACH_HAN.md](./docs/SO_DO_DI_DAY_VA_MACH_HAN.md) (hoặc mở [docs/so_do_di_day_mach_han.html](./docs/so_do_di_day_mach_han.html) trên trình duyệt).
- Part List + Ốc bu lông/Tán + Rào cái/đực + Domino: [bom/PART_LIST_CARGO_V3.md](./bom/PART_LIST_CARGO_V3.md) & [bom/PartList_Cargo_V3_30x22cm.xlsx](./bom/PartList_Cargo_V3_30x22cm.xlsx).

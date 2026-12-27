# Firmware Arduino (`.ino`) — Xe Tự Hành Cargo V3 (ESP32-S3 N16R8)

## 1. Cấu hình Board trong Arduino IDE
- **Board**: `ESP32S3 Dev Module` (cài gói `esp32` by Espressif Systems, tương thích cả bản **2.0.x** lẫn **3.x**)
- **USB CDC On Boot**: `Enabled` (nếu dùng cổng USB Native) hoặc `Disabled` (nếu nạp qua cổng UART/CH343)
- **Flash Size**: `16MB (128Mb)`
- **Flash Mode**: `QIO 80MHz`
- **PSRAM**: **`OPI PSRAM`** *(bắt buộc cho bản N16R8)*

## 2. Danh sách Thư viện cần cài (Library Manager)
1. `WebSockets` (by **Markus Sattler / Links2004**)
2. `ArduinoJson` (by **Benoit Blanchon**, phiên bản `v7.x`)
3. `Adafruit INA219`
4. `Adafruit_VL53L0X`
5. `Adafruit NeoPixel`
6. `Adafruit GFX Library` + `Adafruit ILI9341`
7. `TinyGPSPlus` (by **Mikal Hart**)

## 3. Cấu hình trước khi nạp
Mở file `CargoV3_ESP32S3_MAC.ino` và sửa thông tin WiFi ở đầu file (server Render public đã cấu hình sẵn):
```cpp
static const char* WIFI_SSID      = "TEN_WIFI_CUA_BAN";
static const char* WIFI_PASSWORD  = "MAT_KHAU_WIFI";
static const char* SERVER_HOST    = "xetuhanh-cargo-v3-webcontrol.onrender.com";
static const uint16_t SERVER_PORT = 443;
static const bool  SERVER_USE_SSL = true;
```

Sau khi nạp, mở **Serial Monitor (`115200 baud`)** hoặc nhìn trực tiếp lên màn hình **TFT 3.2"** để xem địa chỉ **MAC thật** (`AA:BB:CC:DD:EE:FF`) của ESP32-S3 — nhập đúng MAC này vào Web Dashboard để khóa và điều khiển xe.

## 4. An toàn phần cứng bắt buộc trước khi cấp nguồn
- **RÚT BỎ jumper `5V-EN`** trên cả 2 mạch cầu H `L298N`.
- Đo điện áp ngõ ra `UBEC #1` và `UBEC #2` đạt `5.00 V` và mạch `Buck 3.30 V cố định` đạt `3.30 V` **trước khi** cắm `ESP32-S3`, `BMM150`, `MPU6500`, `VL53L0X`.
- Bắt buộc lắp cầu phân áp **`1 kΩ / 2 kΩ`** tại chân `ECHO` của `HC-SR04` trước khi đưa vào `GPIO 14`.

# Sơ Đồ Đi Dây, Mạch Hàn Perfboard 7×9 cm & Sơ Đồ Chân Từng Cụm — Xe Tự Hành Cargo V3 (30 × 22 cm)

Tài liệu đấu nối & hàn mạch chi tiết, đồng bộ 100% với mô hình cơ khí **SOLIDWORKS 30 × 22 cm (`299.5 × 219.2 × 228.5 mm`)** và firmware [CargoV3_ESP32S3_MAC.ino](../firmware/CargoV3_ESP32S3_MAC/CargoV3_ESP32S3_MAC.ino) (`25/25` GPIO sạch cho **ESP32-S3 N16R8**).

> Xem bản tương tác (bấm lọc từng rail dây hàn & cụm chân) tại file [so_do_di_day_mach_han.html](./so_do_di_day_mach_han.html).

---

## 1. Sơ đồ Cây Nguồn Dual-3S & Domino Thanh Đồng `Star-GND`

```mermaid
flowchart LR
  subgraph PIN1["Pin #1 — Động lực & Ngoại vi (Ovonic 3S 4000mAh · Gầm Trái)"]
    B1["Pin 3S #1 (XT60)"] --> SW1["Công tắc đôi DPST 20A (Cực 1)"]
    SW1 --> F1["Cầu chì 15A (Trạm nguồn T1)"]
    F1 -->|"18 AWG Đỏ (BỎ QUA INA219)"| CAP["2× Tụ 1000µF/25V"]
    CAP --> L298["2× L298N V2.0 (T1 · RÚT JUMPER 5V-EN!)"]
    F1 -->|"22 AWG qua Domino KF301"| INA["INA219 (0x40 · Perfboard T2)"]
    INA --> UB2["Hobbywing UBEC #2 (5.00V/5A · T1)"]
    UB2 --> R5["Rail 5.0V (Đỏ): L298N Logic · TFT · GPS · HC-SR04 · Buzzer · 2×NeoPixel"]
    UB2 --> BK33["Buck 3.30V Cố định + PTC 500mA + TVS 3.6V (Perfboard T2)"]
    BK33 --> R33["Rail 3.30V (Cam): BMM150 · MPU6500 · INA219 · PCF8574 · 3×VL53 · 2×Encoder"]
  end

  subgraph PIN2["Pin #2 — Tính toán sạch (Ovonic 3S 4000mAh · Gầm Phải)"]
    B2["Pin 3S #2 (XT60)"] --> SW2["Công tắc đôi DPST 20A (Cực 2)"]
    B2 -.->|"Jack cân bằng JST-XH 4P"| ALM["Còi báo cạn LiPo (<3.5V/cell)"]
    SW2 --> F2["Cầu chì 10A (Trạm nguồn T1)"]
    F2 --> UB1["Hobbywing UBEC #1 (5.00V/5A · T1)"]
    UB1 -->|"18 AWG → USB-C 5A"| RPI["Raspberry Pi 4B 4GB (T2)"]
    RPI -->|"USB 3.0"| LID["LiDAR LD19 (T2 X=+12)"]
    RPI -->|"Cáp USB-A→C 20cm (CHỈ nguồn này cho ESP)"| ESP["ESP32-S3 N16R8 (KHÔNG nối 5V sang Pin #1!)"]
  end

  STAR(("DOMINO THANH ĐỒNG STAR-GND (TB-1508 · T1 X=-75, Z=0)"))
  L298 ---|"18 AWG Đen riêng"| STAR
  UB2 ---|"18 AWG Đen"| STAR
  UB1 ---|"18 AWG Đen"| STAR
  PERF["Mass Perfboard T2"] ---|"18 AWG Đen"| STAR
```

---

## 2. Bản Đồ Hàn Mạch Perfboard `7 × 9 cm` (30 cột × 24 hàng, bước `2.54 mm`)

```text
   Cột: 1         5         10        15        20        25        30
Hàng 1  [O M2] ─────────────────────────────────────────────── [O M2]
Hàng 2
Hàng 3    ┌────────── RÀO CÁI 22P/20P (Hàng trên ESP32) ────┐  ┌─MPU6500─┐ ┌───INA219───┐
Hàng 4    │  (USB-C hướng sang biên trái → cáp 20cm RPi4B)  │  │ Rào 10P │ │  Rào 6P    │
...       │             ESP32-S3 N16R8 DevKitC-1            │  │ (0x68)  │ │  (0x40)    │
Hàng 11   └────────── RÀO CÁI 22P/20P (Hàng dưới ESP32) ────┘  └─────────┘ │ + KF301-2P │
Hàng 12   ══════════════════ TRỤC ĐỒNG STAR-GND CHÍNH (20 AWG) ════════════╪═════════════
Hàng 13   ────────────────── RAIL 5.0V UBEC #2 (Dây Đỏ 22 AWG) ────────────┼─────────────
Hàng 14   ────────────────── RAIL 3.30V SẠCH (Dây Cam 22 AWG) ─────────────┘
Hàng 15   ┌──BUCK 3.30V──┐ ┌──74AHCT125 (DIP-14)──┐ ┌─BUZZER+S8050─┐ ┌──DOMINO KF301──┐
Hàng 16   │ Cố định 3.3V │ │ 1A(38)→1Y→330Ω→LED_F │ │ GPIO48→1k→B  │ │  5V_IN / GND   │
Hàng 17   │ +PTC 500mA   │ │ 2A(21)→2Y→330Ω→LED_R │ │ Cầu 1kΩ/2kΩ  │ │  +Tụ 470µF/10V │
Hàng 18   │ +TVS 3.6V    │ │ VCC=5V · OE1=OE2=GND │ │ ECHO→GPIO14  │ │  +KF301-3P     │
Hàng 19   └──────────────┘ └──────────────────────┘ └──────────────┘ └────────────────┘
Hàng 21   [7P:TFT] [8P:2×L298N] [4P:I2C1] [4P:US] [4P:GPS] [4P:BMM] [5P×2:ENC] [3P+5P:LED]
Hàng 24 [O M2] ─────────────────────────────────────────────── [O M2]
```

### Thứ tự hàn mạch chuẩn (tránh cấn linh kiện)
1. **Linh kiện thấp trước**: điện trở (`1 kΩ`, `2 kΩ`, `330 Ω × 2`), đi-ốt `TVS 3.6V`, cầu chì tự phục hồi `PTC 500mA`, đế IC `DIP-14` (`74AHCT125`).
2. **Rào cái & Rào đực**: hàn `2× rào cái 22P/20P` (cắm `ESP32-S3`), `1× 10P` (`MPU6500`), `1× 6P` (`INA219`), và 11 dãy **rào đực 2.54 mm** dọc mép dưới.
3. **Domino & Linh kiện cao**: hàn `Domino KF301-2P/3P`, transistor `S8050`, tụ lọc `470 µF / 10 V`, còi `Active Buzzer`, module `Buck 3.30 V cố định`.
4. **Đi dây mặt đồng (mặt dưới)**: chạy dây đồng trần/20 AWG bọc thiếc cho trục `Star-GND`, dây Đỏ `5.0V`, dây Cam `3.30V`, cuối cùng đi dây tín hiệu `I2C / SPI / PWM / UART`.

---

## 3. Sơ Đồ Chân Chi Tiết Từng Cụm (10 Cụm · 25/25 GPIO Sạch)

### Cụm 1 — Trạm nguồn đuôi Tầng 1 & Domino `Star-GND` (`X = -106..-71 mm`)
| Đầu nối | Đấu tới | Tiết diện / Màu dây | Ghi chú an toàn |
|---|---|---|---|
| `Pin #1 (+)` XT60 | Cực 1 Công tắc `DPST 20A` → Cầu chì `15A` | `18 AWG` Đỏ | Tách 2 nhánh sau cầu chì: Motor (`2×Tụ 1000µF`) và Logic (`INA219`) |
| `Pin #2 (+)` XT60 | Cực 2 Công tắc `DPST 20A` → Cầu chì `10A` | `18 AWG` Đỏ | Nuôi riêng `UBEC #1 (5.0V/5A)` → `RPi 4B` |
| `Pin #1 (-)` & `Pin #2 (-)` | **Domino thanh đồng `TB-1508` Star-GND** | `18 AWG` Đen + cos Y | Nối chung duy nhất 1 điểm chống vòng lặp mass qua cáp USB |
| `UBEC #2 (5.0V OUT)` | `Domino KF301-2P` trên Perfboard T2 | `20 AWG` Đỏ/Đen | **Đo kiểm `5.00V` trước khi cắm tải** |

### Cụm 2 — Động lực `2× L298N V2.0` & `4× Motor JGB37-520` (Tầng 1)
> **BẮT BUỘC RÚT BỎ JUMPER `5V-EN` TRÊN CẢ 2 MẠCH `L298N`!**

| Mạch | Chân L298N | Đấu vào ESP32-S3 / Nguồn | Ghi chú |
|---|---|---|---|
| **L298N #1 (Trái)** | `ENA + ENB` (nối chung) | **`GPIO 4`** | PWM `20 kHz` 10-bit |
| | `IN1 + IN3` (nối chung) | **`GPIO 5`** | Chiều quay cặp bánh Trái |
| | `IN2 + IN4` (nối chung) | **`GPIO 6`** | Nếu bánh trước/sau quay ngược nhau → đảo 2 dây motor |
| **L298N #2 (Phải)** | `ENA + ENB` (nối chung) | **`GPIO 7`** | PWM `20 kHz` 10-bit |
| | `IN1 + IN3` (nối chung) | **`GPIO 15`** | Chiều quay cặp bánh Phải |
| | `IN2 + IN4` (nối chung) | **`GPIO 16`** | |
| **Nguồn 2× L298N** | `+12V` / `GND` / `+5V` | Pin #1 sau `15A` & tụ / `Star-GND` / `5V UBEC #2` | Dây `18 AWG` cho `+12V` và `GND` |

### Cụm 3 — `2× Encoder` Bánh Sau (`JGB37-520` 111 RPM, Logic `3.30 V`)
| Encoder | Chân dây Motor | Rào Perfboard | Chân ESP32-S3 / Nguồn |
|---|---|---|---|
| **Bánh sau Trái** | `VCC / GND / C1(A) / C2(B)` | Rào `5P #1` | `3.30V` / `GND` / **`GPIO 1`** / **`GPIO 2`** |
| **Bánh sau Phải** | `VCC / GND / C1(A) / C2(B)` | Rào `5P #2` | `3.30V` / `GND` / **`GPIO 41`** / **`GPIO 42`** |

### Cụm 4 — Cụm Tính toán `Raspberry Pi 4B` ↔ `LiDAR LD19` ↔ `ESP32-S3` (Tầng 2)
- `UBEC #1 (5.0V/5A)` → Dây `18 AWG` hàn đầu `USB-C` đực 5A → Cấp nguồn `RPi 4B`.
- `LiDAR LD19` → Cắm cổng `USB 3.0` của `RPi 4B`.
- `ESP32-S3 N16R8` → Cáp `USB-A → USB-C 20 cm` cắm cổng `USB 2.0` của `RPi 4B` (chỉ cấp nguồn MCU qua cổng USB này; `GND` chung qua trục `Star-GND`).

### Cụm 5 — Bus `I2C0` (`GPIO 8 = SDA`, `GPIO 9 = SCL`, `400 kHz`, `3.30 V`)
| Module | Địa chỉ | Chân nguồn | Chân dữ liệu & Cấu hình |
|---|---|---|---|
| **`MPU6500`** (Perfboard T2) | `0x68` | `3.30V` / `GND` | `SDA=GPIO 8`, `SCL=GPIO 9`, `AD0=GND` |
| **`INA219`** (Perfboard T2) | `0x40` | `3.30V` / `GND` | `SDA=GPIO 8`, `SCL=GPIO 9`, `A0=A1=GND`; `VIN+` từ cầu chì 15A, `VIN-` sang `UBEC #2` |
| **`BMM150`** (Giá đuôi T3) | `0x13` | `3.30V` (có TVS 3.6V!) / `GND` | `SDA=GPIO 8`, `SCL=GPIO 9` qua cáp xoắn đôi (Rào `4P #3`), `CSB=3.3V`, `SDO=3.3V` |

### Cụm 6 — Bus `I2C1` Cản Mũi (`GPIO 39 = SDA`, `GPIO 40 = SCL`, `3.30 V`)
| Module | Địa chỉ | Điều khiển `XSHUT` | Ghi chú |
|---|---|---|---|
| **`PCF8574`** (Mũi T1) | `0x20` | — | `A0=A1=A2=GND`; quản lý 3 chân `XSHUT` + `TFT_RST` (`P3`) + `TFT_BL` (`P4`) |
| **`VL53L0X` Trái (`-45°`)** | `0x30` | `PCF8574 P0` | Khởi động tuần tự từ `0x29` → `0x30` |
| **`VL53L0X` Giữa (`0°`)** | `0x31` | `PCF8574 P1` | Gán địa chỉ `0x31` |
| **`VL53L0X` Phải (`+45°`)** | `0x32` | `PCF8574 P2` | Gán địa chỉ `0x32` |

### Cụm 7 — Siêu âm `HC-SR04` (Cản mũi T1 · Bắt buộc cầu phân áp)
- `VCC` → `5.0 V` (`UBEC #2`), `GND` → `GND`
- `TRIG` → **`GPIO 47`**
- `ECHO` (`5.0 V`) → điện trở **`1 kΩ`** nối tiếp → điểm giữa vào **`GPIO 14`** → điện trở **`2 kΩ`** xuống `GND` (`V_GPIO14 = 3.33 V`)

### Cụm 8 — `GPS u-blox NEO-M8N` (`UART1`, Giá đuôi T3 xoay ngang 90°)
- `VCC` → `5.0 V` (`UBEC #2`), `GND` → `GND`
- `RXD (GPS)` ← **`GPIO 17`** (`ESP TX1`)
- `TXD (GPS)` → **`GPIO 18`** (`ESP RX1`, `9600 baud`, `3.3 V` native)

### Cụm 9 — Màn hình `TFT 3.2" ILI9341` (`SPI2` 40 MHz, Nằm ngang 24° T2)
| Chân TFT | Đấu tới | Ghi chú |
|---|---|---|
| `VCC` / `GND` | `5.0V` (`UBEC #2`) / `GND` | Mạch TFT có ổn áp 3.3V nội |
| `CS` / `MOSI (SDI)` / `SCK` / `DC` | **`GPIO 10`** / **`GPIO 11`** / **`GPIO 12`** / **`GPIO 13`** | FSPI phần cứng |
| `RESET` / `LED (BL)` | `PCF8574 P3` / `PCF8574 P4` | Đi dây ngắn từ `PCF8574` gần mũi xe |

### Cụm 10 — `2× NeoPixel 8 LED` (`74AHCT125`) & `Active Buzzer 5V` (`S8050`)
- **IC `74AHCT125` (DIP-14)**: `Pin 14 (VCC) = 5.0 V UBEC #2`, `Pin 7 (GND) = GND`, `Pin 1 (1OE) = GND`, `Pin 4 (2OE) = GND` (các chân `3OE/4OE` nối `5V` hoặc `GND`).
  - **Đèn Pha Trước**: **`GPIO 38`** → `Pin 2 (1A)` → `Pin 3 (1Y)` → trở **`330 Ω`** → `DIN` NeoPixel Trước (Rào `3P`).
  - **Đèn Hậu Sau**: **`GPIO 21`** → `Pin 5 (2A)` → `Pin 6 (2Y)` → trở **`330 Ω`** → `DIN` NeoPixel Sau (Rào `5P #3`).
- **Còi `Active Buzzer 5V`**: **`GPIO 48`** → trở **`1 kΩ`** → chân `B` transistor `S8050`; chân `E` → `GND`; chân `C` → cực âm `Buzzer (-)`; cực dương `Buzzer (+)` → `5.0 V` (`UBEC #2`).

---

## 4. Checklist 10 Bước Kiểm Tra Trước Khi Cấp Nguồn Thật
1. **[Nguội]** Rút toàn bộ `ESP32-S3`, `RPi 4B`, `BMM150`, `MPU6500`, `INA219`, `3× VL53L0X`, `TFT` khỏi rào cái; đo đồng hồ VOM xác nhận không chập `5V–GND`, `3.3V–GND`, `3S–GND`.
2. **[Nguội]** Xác nhận cả **2 jumper `5V-EN`** trên `2× L298N` đã rút bỏ.
3. **[Nguội]** Đo thông mạch thanh đồng `Star-GND` tới Âm Pin #1/#2, GND L298N, GND UBEC #1/#2, GND Perfboard (`< 0.3 Ω`).
4. **[Nguội]** Đo trở kháng giữa `5V UBEC #1` (RPi) và `5V UBEC #2` (Perfboard) phải **hở mạch (`OL`)**.
5. **[Nguội]** Kiểm tra lại cầu phân áp `1 kΩ / 2 kΩ` chân `ECHO` `HC-SR04` vào `GPIO 14`.
6. **[Nóng #1]** Cắm 2 pin 3S (chưa cắm bo mạch), bật công tắc đôi DPST → đo `UBEC #1` và `UBEC #2` = **`4.95–5.15 V`**.
7. **[Nóng #2]** Đo ngõ ra `Buck 3.30V cố định` = **`3.25–3.35 V`** trước khi cắm `BMM150`.
8. **[Nóng #3]** Cắm `ESP32-S3` nạp firmware → xác nhận màn hình TFT hiện địa chỉ MAC, LED sáng, còi kêu.
9. **[Nóng #4]** Mở Serial Monitor `115200` kiểm tra quét đủ `I2C0` (`0x68, 0x40, 0x13`) và `I2C1` (`0x20, 0x30, 0x31, 0x32`).
10. **[Nóng #5]** Kê xe lên giá cho 4 bánh quay tự do trên không, mở Web FastAPI khóa đúng MAC để test tiến/lùi/xoay, E-Stop và phanh tránh vật cản `< 25 cm`.

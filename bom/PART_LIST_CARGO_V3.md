# Part List & Bảng Vật Tư Đầy Đủ — Xe Tự Hành Cargo V3 (30 × 22 cm)

> File Excel công thức động 5 sheet: [PartList_Cargo_V3_30x22cm.xlsx](./PartList_Cargo_V3_30x22cm.xlsx)

## 1. Linh kiện Điện tử, Truyền động & Nâng cấp An toàn Nguồn

| STT | Trạng thái | Linh kiện & Quy cách | SL | Đơn giá | Thành tiền | Vị trí & Ghi chú |
|---:|:---:|---|---:|---:|---:|---|
| 1 | Đã có (V2) | ESP32-S3 N16R8 DevKitC-1 (16MB Flash, 8MB OPI PSRAM) | 1 | 0 ₫ | 0 ₫ | Perfboard T2 (X=-75, Z=+52), cắm 2× rào cái đứng 22P/20P |
| 2 | Đã có (V2) | Động cơ giảm tốc JGB37-520 12V 111rpm (có Encoder) | 2 | 0 ₫ | 0 ₫ | Cặp bánh SAU (X=-101, Z=±65), trục lệch tâm Y=34 mm |
| 3 | Đã có (V2) | Mạch cầu H L298N V2.0 (HW-094) | 1 | 0 ₫ | 0 ₫ | Tầng 1 Trái (X=+6, Z=-46), BẮT BUỘC RÚT JUMPER 5V-EN |
| 4 | Đã có (V2) | Cảm biến IMU 6 trục MPU6500 (I2C0 0x68) | 1 | 0 ₫ | 0 ₫ | Perfboard T2, cắm rào cái 10P, nguồn 3.30V |
| 5 | Đã có (V2) | Màn hình TFT ILI9341 3.2 inch SPI (No-Touch) | 1 | 0 ₫ | 0 ₫ | Khung ngang 24° mũi T2 (X=+100), SPI2 40MHz |
| 6 | Đã có (V2) | Pin LiPo OVONIC 3S 4000mAh 50C (11.1V) | 2 | 0 ₫ | 0 ₫ | Treo gầm song song trong KhungTreo (Pin #1 động lực, Pin #2 RPi) |
| 7 | Mua mới | Raspberry Pi 4 Model B (4GB RAM) | 1 | 1,450,000 ₫ | 1,450,000 ₫ | Tầng 2 sau trái (X=-74, Z=-45), Hshop / ThegioiIC |
| 8 | Mua mới | Cảm biến LiDAR 2D 360° LDROBOT D300 / LD19 | 1 | 1,450,000 ₫ | 1,450,000 ₫ | Đế nâng T2 (X=+12, Z=0), tia quét thoáng Y=167.5 mm |
| 9 | Mua mới | Mạch hạ áp Hobbywing UBEC 5V/5A (chống nhiễu) | 2 | 150,000 ₫ | 300,000 ₫ | Ngàm chữ U T1 (X=-58, Z=±54): #1 nuôi RPi, #2 nuôi ngoại vi |
| 10 | Mua mới | Động cơ giảm tốc JGB37-520 12V 111rpm (không Encoder) | 2 | 145,000 ₫ | 290,000 ₫ | Cặp bánh TRƯỚC (X=+101, Z=±65), hoàn thiện 4WD Skid-Steer |
| 11 | Mua mới | Mạch cầu H L298N V2.0 (HW-094) | 1 | 35,000 ₫ | 35,000 ₫ | Tầng 1 Phải (X=+6, Z=+46), BẮT BUỘC RÚT JUMPER 5V-EN |
| 12 | Mua mới | Bánh xe robot D65/D68 kèm sẵn khớp lục giác 3MM联轴器 (18.25 mm) | 4 | 38,000 ₫ | 152,000 ₫ | Dùng đúng khớp ngắn tiêu chuẩn 3MM kèm bánh, ăn trục 8.3 mm (Shopee) |
| 13 | Mua mới | Module GPS u-blox NEO-M8N (anten gốm 25×25 mm) | 1 | 195,000 ₫ | 195,000 ₫ | Giá phi từ đuôi T3 xoay ngang 90° (X=-149..-123), UART1 |
| 14 | Mua mới | La bàn số 3 trục Bosch BMM150 (MCU-150 / CJMCU-150) | 1 | 85,000 ₫ | 85,000 ₫ | Giá phi từ đuôi T3 (I2C0 0x13), nguồn 3.30V + ốc Nylon |
| 15 | Mua mới | Cảm biến siêu âm HC-SR04 (5V) | 1 | 25,000 ₫ | 25,000 ₫ | Cản mũi T1 (0°, X_max=149.5 mm), ECHO qua cầu phân áp 1k/2k |
| 16 | Mua mới | Module mở rộng I/O I2C PCF8574 (0x20) | 1 | 15,000 ₫ | 15,000 ₫ | Tầng 1 mũi (X=+68, Z=0), quản lý 3× XSHUT VL53 + TFT RST/BL |
| 17 | Mua mới | Cảm biến khoảng cách Laser ToF VL53L0X (GY-530) | 3 | 45,000 ₫ | 135,000 ₫ | Cản mũi T1 góc -45°/0°/+45°, địa chỉ I2C1: 0x30/0x31/0x32 |
| 18 | Mua mới | Cảm biến đo dòng áp I2C INA219 (0x40) | 1 | 35,000 ₫ | 35,000 ₫ | Perfboard T2, đo áp Pin #1 & dòng nhánh logic (<2.5A) |
| 19 | Mua mới | Thanh 8 LED RGB NeoPixel Stick WS2812/WS2813 | 2 | 35,000 ₫ | 70,000 ₫ | 1 pha cản mũi + 1 hậu đuôi T1, lái qua 74AHCT125 + 330Ω |
| 20 | Mua mới | Còi chip Active Buzzer 5V (Ø12×9.5 mm) | 1 | 5,000 ₫ | 5,000 ₫ | Perfboard T2, kích qua S8050 + trở 1kΩ (GPIO 48) |
| 21 | Mua mới | Mạch còi báo cạn pin LiPo 1S–8S (cắm cổng cân bằng) | 1 | 28,000 ₫ | 28,000 ₫ | Cắm cổng cân bằng Pin #2 tại trạm nguồn đuôi T1 |
| 22 | An toàn V3 | Mạch Buck 3.30V cố định (AMS1117/Mini360-3V3) + PTC 500mA + TVS 3.6V | 1 | 25,000 ₫ | 25,000 ₫ | Hạ 5.0V UBEC #2 → 3.30V cố định bảo vệ BMM150 & cảm biến |
| 23 | An toàn V3 | Công tắc đôi DPST 20A (KCD4) + 2 Đế cầu chì 15A & 10A | 1 | 32,000 ₫ | 32,000 ₫ | Đóng cắt đồng thời Pin #1 (15A) và Pin #2 (10A) tại đuôi T1 |
| 24 | An toàn V3 | IC dịch mức 74AHCT125N (DIP-14) | 1 | 10,000 ₫ | 10,000 ₫ | Dịch mức 3.3V → 5.0V sạch cho 2 thanh LED NeoPixel |
| 25 | Phụ kiện | Thẻ microSD 32GB Class 10 + Tản nhiệt nhôm/quạt 5V RPi 4B | 1 | 145,000 ₫ | 145,000 ₫ | Chạy hệ điều hành Ubuntu / ROS 2 ổn định cho RPi 4B |
| 26 | Phụ kiện | Dây đai Velcro (20×250 mm ×4) giữ pin & ràng thùng hàng T3 | 1 | 28,000 ₫ | 28,000 ₫ | Luồn 4 khe sàn Tầng 3 cố định hàng hóa 2–4 kg |
| | **Tổng Phần 1** | | **36** | | **4,510,000 ₫** | |

## 2. Chi tiết Cơ khí Hybrid 30 × 22 cm (Cắt Laser + In 3D PETG)

| STT | Phương pháp | Tên chi tiết SOLIDWORKS | SL | Đơn giá | Thành tiền | Kích thước & Vật liệu |
|---:|:---:|---|---:|---:|---:|---|
| 1 | Cắt Laser | Sàn Tầng 1 chữ H khoét hốc bánh (01_TamSan_Tang1_4mm.SLDPRT) | 1 | 75,000 ₫ | 75,000 ₫ | 260×212×4 mm (2 đầu 157 mm), Mica đen 4mm / Nhôm / FR4 |
| 2 | Cắt Laser | Sàn Tầng 2 bo góc (02_TamSan_Tang2_4mm.SLDPRT) | 1 | 70,000 ₫ | 70,000 ₫ | 260×216×4 mm, Mica đen 4mm (26 lỗ đồng tâm + 2 khe dây) |
| 3 | Cắt Laser | Sàn chở hàng Tầng 3 (03_SanChoHang_Tang3_4mm.SLDPRT) | 1 | 65,000 ₫ | 65,000 ₫ | 240×218×4 mm, Mica đen 4mm (4 khe ràng dây hàng) |
| 4 | Cắt Laser | Tấm giáp đáy bảo vệ Pin 3S (04_TamGiapDay_Pin3S_3mm.SLDPRT) | 1 | 30,000 ₫ | 30,000 ₫ | 145×114×3 mm, Mica/FR4 3mm (8 lỗ M3 + 4 khe tản nhiệt) |
| 5 | In 3D PETG | Gá đỡ motor lệch tâm 7 mm (GaDoMotor_JGB37_4WD.SLDPRT) | 4 | 22,000 ₫ | 88,000 ₫ | 49×40×28 mm/chiếc, PETG infill 40% tường 4 lớp |
| 6 | In 3D PETG | Khung treo 2 Pin Ovonic 3S (KhungTreo_2xOvonic3S.SLDPRT) | 1 | 55,000 ₫ | 55,000 ₫ | 145×133×31 mm, PETG infill 30%, khoang pin kép + vách giữa |
| 7 | In 3D PETG | Cản mũi 3×VL53L0X + HC-SR04 + LED (CanMui_3xVL53_HCSR04_LED.SLDPRT) | 1 | 40,000 ₫ | 40,000 ₫ | 34×128×50 mm, cánh ±45° lỗ vuông góc, PETG |
| 8 | In 3D PETG | Bảng công tắc DPST + cầu chì đuôi T1 (BangCongTac_CauChi_Duoi.SLDPRT) | 1 | 25,000 ₫ | 25,000 ₫ | 35×76×36 mm, khoét vừa công tắc KCD1/KCD4, PETG |
| 9 | In 3D PETG | Gá đèn hậu NeoPixel đuôi T1 (GaDenHau_NeoPixel.SLDPRT) | 1 | 12,000 ₫ | 12,000 ₫ | 10×60×16 mm, PETG cam/đen |
| 10 | In 3D PETG | Ngàm chữ U kẹp UBEC 5A (NgamGiu_UBEC5A.SLDPRT) | 2 | 10,000 ₫ | 20,000 ₫ | 36×23.4×11 mm/chiếc, hở 2 đầu thoát dây & nhiệt |
| 11 | In 3D PETG | Đế nâng LiDAR LD19 +20 mm (DeNang_LiDAR_LD19_20mm.SLDPRT) | 1 | 22,000 ₫ | 22,000 ₫ | 60×60×20 mm, nâng tia quét vượt màn hình TFT 24° |
| 12 | In 3D PETG | Khung màn hình TFT 3.2" ngang 24° (KhungManHinh_TFT32_32deg.SLDPRT) | 1 | 30,000 ₫ | 30,000 ₫ | 61.4×100×29.5 mm, có 4 tai ép ốc cấy nhiệt M3 |
| 13 | In 3D PETG | Thanh chắn sàn hàng dọc T3 (ThanhChan_SanHang_Doc.SLDPRT) | 2 | 22,000 ₫ | 44,000 ₫ | 236×12×22 mm/thanh, khoét 3 cửa sổ giảm trọng lượng |
| 14 | In 3D PETG | Thanh chắn sàn hàng ngang T3 (ThanhChan_SanHang_Ngang.SLDPRT) | 2 | 18,000 ₫ | 36,000 ₫ | 190×12×22 mm/thanh, lòng chở hàng 212×190 mm |
| 15 | In 3D PETG | Giá ăng-ten GPS & BMM150 phi từ (GiaAngTen_GPS_BMM150_PhiTu.SLDPRT) | 1 | 32,000 ₫ | 32,000 ₫ | 52×150×26 mm, có khe thoát chân pin GPS & BMM150 |
| | **Tổng Phần 2** | | **21** | | **644,000 ₫** | |

## 3. Ốc Bu Lông, Tán (Đai Ốc), Long Đền, Ốc Cấy Nhiệt & Trụ Đỡ (1:1 CAD +20%)

| STT | Phân loại | Quy cách chuẩn | SL CAD | SL Mua (+20%) | Đơn giá | Thành tiền | Vị trí lắp |
|---:|:---:|---|---:|---:|---:|---:|---|
| 1 | Trụ đỡ | Trụ nhôm tròn Ø12×70 mm ren trong M5 | 4 | 5 | 18,000 ₫ | 90,000 ₫ | 4 góc T2↔T3 (±110, ±99 mm) chịu tải hàng 2–4 kg |
| 2 | Trụ đỡ | Trụ đồng lục giác cái-cái TFF-M4×55 | 6 | 8 | 8,500 ₫ | 68,000 ₫ | T1↔T2 tại (±124.5, ±72.5 mm) và (0, ±98 mm) |
| 3 | Trụ đỡ | Trụ đồng lục giác cái-cái TFF-M3×6 | 8 | 10 | 2,000 ₫ | 20,000 ₫ | Kê 2× L298N (4 trụ/mạch) cách mặt sàn T1 |
| 4 | Trụ đỡ | Trụ nhựa Nylon phi từ cái-cái TFF-M3×6 | 6 | 8 | 2,000 ₫ | 16,000 ₫ | Kê GPS (×4) & La bàn BMM150 (×2) trên giá đuôi T3 |
| 5 | Trụ đỡ | Trụ đồng lục giác cái-cái TFF-M2×6 | 10 | 12 | 1,500 ₫ | 18,000 ₫ | Kê RPi 4B (×4) + Perfboard 7×9 (×4) + PCF8574 (×2) |
| 6 | Ốc bu lông | Bu lông lục giác chìm M5×12 Inox 304 (DIN 912) | 8 | 10 | 1,200 ₫ | 12,000 ₫ | Bắt 2 đầu 4 trụ nhôm Ø12×70 trên T2 & T3 |
| 7 | Ốc bu lông | Bu lông lục giác chìm M4×10 Inox 304 (DIN 912) | 12 | 15 | 900 ₫ | 13,500 ₫ | Bắt 2 đầu 6 trụ đồng TFF-M4×55 trên T1 & T2 |
| 8 | Ốc bu lông | Bu lông lục giác chìm M3×30 Inox 304 (DIN 912) | 12 | 15 | 1,000 ₫ | 15,000 ₫ | Bắt 4 thanh chắn hàng T3 (3 ốc/thanh × 4 thanh) |
| 9 | Ốc bu lông | Bu lông lục giác chìm M3×10 Inox 304 (DIN 912) | 52 | 63 | 600 ₫ | 37,800 ₫ | 4 gá motor(16)+Khung pin(6)+Giáp đáy(8)+Cản mũi(4)+Trạm nguồn(4)+LED hậu(2)+2 UBEC(4)+Đế LiDAR(4)+Khung TFT(4) |
| 10 | Ốc bu lông | Bu lông lục giác chìm M3×6 Inox 304 (DIN 912) | 28 | 34 | 500 ₫ | 17,000 ₫ | Mặt bích 4 motor JGB37-520 (6×4=24) + bắt PCB TFT vào khung (4) |
| 11 | Ốc bu lông | Bu lông lục giác chìm M3×5 Inox 304 (DIN 912) | 16 | 20 | 500 ₫ | 10,000 ₫ | Bắt 2 đầu 8 trụ đồng TFF-M3×6 của 2× L298N |
| 12 | Ốc bu lông | Bu lông nhựa Nylon phi từ M3×10 & M3×6 | 16 | 20 | 1,200 ₫ | 24,000 ₫ | Bắt giá ăng-ten vào T3 (4 con M3×10) + 2 đầu 6 trụ Nylon GPS/BMM150 (12 con M3×6) |
| 13 | Ốc bu lông | Bu lông lục giác chìm M2×8 Inox 304 (DIN 912) | 13 | 16 | 500 ₫ | 8,000 ₫ | LiDAR LD19 (3) + 3× VL53L0X (6) + 2× NeoPixel (4) |
| 14 | Ốc bu lông | Bu lông lục giác chìm M2×5 Inox 304 (DIN 912) | 20 | 24 | 450 ₫ | 10,800 ₫ | Bắt 2 đầu 10 trụ TFF-M2×6 (RPi 4B, Perfboard, PCF8574) |
| 15 | Tán (Đai ốc) | Tán (Đai ốc lục giác) M3 Inox 304 (DIN 934) | 56 | 68 | 300 ₫ | 20,400 ₫ | Khóa dưới toàn bộ bulông M3 xuyên sàn (4 gá motor 16, khung pin 6, cản mũi 4, nguồn 4, LED 2, UBEC 4, LiDAR 4, TFT 4, thanh chắn 12) |
| 16 | Tán (Đai ốc) | Tán (Đai ốc lục giác) nhựa Nylon M3 phi từ | 4 | 5 | 500 ₫ | 2,500 ₫ | Khóa 4 bulông bắt giá ăng-ten đuôi T3 (chống nhiễu la bàn BMM150) |
| 17 | Tán (Đai ốc) | Tán (Đai ốc lục giác) M2 Inox 304 (DIN 934) | 13 | 16 | 250 ₫ | 4,000 ₫ | Khóa 3× VL53L0X (6) + 2× NeoPixel (4) + LD19 (3) |
| 18 | Long đền | Long đền phẳng M3 Inox 304 (Ø7×0.5 mm) | 44 | 53 | 200 ₫ | 10,600 ₫ | Lót mặt tấm mica 4mm tránh nứt khi siết chặt bu lông M3 |
| 19 | Long đền | Long đền phẳng M2 Inox/Nylon (Ø5×0.4 mm) | 8 | 10 | 250 ₫ | 2,500 ₫ | Lót cách điện 4 lỗ RPi 4B và 4 lỗ Perfboard 7×9 cm |
| 20 | Ốc cấy nhiệt | Ốc cấy nhiệt đồng M3×5×4.5 (Heat-set Insert) | 12 | 15 | 1,500 ₫ | 22,500 ₫ | Ép nhiệt vào Khung TFT (4 con) + đáy KhungTreo bắt giáp pin (8 con) |
| | **Tổng Phần 3** | | **348** | **427** | | **422,600 ₫** | |

## 4. Rào Cái, Rào Đực, Domino Cầu Đấu, Jack Nguồn & Vật Tư Hàn Mạch

| STT | Phân loại | Quy cách | SL dùng | SL Mua | Đơn giá | Thành tiền | Chức năng & Vị trí |
|---:|:---:|---|---:|---:|---:|---:|---|
| 1 | Rào cái | Rào cái đứng 1×20P (hoặc 1×22P) bước 2.54 mm | 2 | 4 | 3,500 ₫ | 14,000 ₫ | Hàn trên Perfboard T2 để cắm tháo nhanh ESP32-S3 N16R8 (2 dãy) |
| 2 | Rào cái | Rào cái đứng 1×10P bước 2.54 mm | 1 | 2 | 2,500 ₫ | 5,000 ₫ | Hàn trên Perfboard T2 để cắm module IMU MPU6500 |
| 3 | Rào cái | Rào cái đứng 1×6P bước 2.54 mm | 1 | 2 | 2,000 ₫ | 4,000 ₫ | Hàn trên Perfboard T2 để cắm module đo dòng INA219 |
| 4 | Rào cái | Đế IC cắm DIP-14 (bước 2.54 mm) | 1 | 2 | 2,500 ₫ | 5,000 ₫ | Hàn trên Perfboard T2 để cắm IC dịch mức 74AHCT125 (không hàn trực tiếp IC) |
| 5 | Rào cái | Rào cái 1×40P (bẻ chia theo nhu cầu) | 1 | 2 | 5,000 ₫ | 10,000 ₫ | Dự phòng mở rộng hoặc cắm module TFT / PCF8574 |
| 6 | Rào đực | Rào đực thẳng 1×40P bước 2.54 mm (mạ vàng/thiếc) | 2 | 5 | 2,500 ₫ | 12,500 ₫ | Bẻ hàn 11 dãy rào ngoại vi mép Perfboard: 1×3P + 4×4P + 3×5P + 1×7P + 2×8P = 57 chân |
| 7 | Rào đực | Rào đực vuông góc 90° 1×40P bước 2.54 mm | 1 | 3 | 3,500 ₫ | 10,500 ₫ | Dùng cho các nhánh ra mép gọn chống cấn sàn T3 / cản mũi |
| 8 | Domino | Domino cầu đấu khối thanh đồng TB-1508 (8P · 15A 600V) + cầu nối lược | 1 | 2 | 16,000 ₫ | 32,000 ₫ | Lắp tại T1 (X=-75, Z=0) làm thanh gom STAR-GND chung 1 điểm duy nhất |
| 9 | Domino | Domino hàn mạch KF301-2P (bước 5.08 mm · 16A) | 4 | 6 | 2,500 ₫ | 15,000 ₫ | Hàn trên Perfboard & trạm nguồn: vào 5V UBEC #2, vào/ra VBAT qua INA219, nguồn L298N |
| 10 | Domino | Domino hàn mạch KF301-3P (bước 5.08 mm · 16A) | 2 | 4 | 3,500 ₫ | 14,000 ₫ | Chia nhanh rail 5V / 3.3V / GND hoặc cầu nối 4 motor trên T1 |
| 11 | Domino | Đầu bấm cos chữ Y SV1.25-3 (cho dây 18–22 AWG) | 10 | 20 | 400 ₫ | 8,000 ₫ | Bấm đầu dây nguồn 18 AWG siết chắc vào Domino TB-1508 Star-GND |
| 12 | Jack nguồn | Cặp Jack nguồn XT60 Đực + Cái (kèm chụp bảo vệ) | 2 | 3 | 12,000 ₫ | 36,000 ₫ | Đấu 2 pin Ovonic 3S vào trạm công tắc DPST 20A |
| 13 | Jack tín hiệu | Bộ Jack XH2.54 Đực + Cái (4P×5, 3P×3, 2P×5) bấm sẵn dây | 10 | 15 | 3,000 ₫ | 45,000 ₫ | Cắm tháo nhanh 4 motor, 2 encoder, 2 NeoPixel, I2C1 mũi, GPS, HC-SR04 |
| 14 | Board hàn | Board hàn lỗ Perfboard 2 mặt FR4 7×9 cm (bước 2.54 mm) | 1 | 2 | 14,000 ₫ | 28,000 ₫ | Board trung tâm Tầng 2 (1 dùng chính + 1 dự phòng) |
| 15 | Dây cắm | Bó dây Dupont cái–cái 20 cm & 30 cm (40 sợi/bó) | 2 | 3 | 18,000 ₫ | 54,000 ₫ | Nối tín hiệu giữa Perfboard T2 ↔ L298N/PCF8574/TFT/GPS/BMM150 |
| 16 | Dây nguồn | Dây Silicone chịu tải 18 AWG (2m Đỏ + 2m Đen) | 4 | 4 | 15,000 ₫ | 60,000 ₫ | Đường nguồn chính 3S Pin #1/#2, motor 2×L298N, Star-GND, nguồn RPi 4B |
| 17 | Dây tín hiệu | Dây Silicone mềm 22 AWG (4m nhiều màu: Đỏ/Cam/Đen/Lục/Lam) | 4 | 4 | 7,000 ₫ | 28,000 ₫ | Đi rail 5V, 3.3V và dây hàn bus mặt dưới Perfboard |
| 18 | Cáp USB | Cáp USB-A → USB-C ngắn 20 cm + Đầu USB-C đực hàn dây 5A | 2 | 2 | 25,000 ₫ | 50,000 ₫ | 1 cáp ngắn RPi 4B ↔ ESP32-S3 (cách 19.5 mm) + 1 đầu nguồn UBEC #1 → RPi |
| 19 | Linh kiện hàn | Combo tụ lọc & điện trở (2×1000µF/25V, 3×470µF/10V, S8050, 1k/2k/330Ω, co nhiệt, thiếc) | 1 | 1 | 55,000 ₫ | 55,000 ₫ | Lọc sốc dòng motor, cầu phân áp HC-SR04 (1k/2k), trở LED 330Ω, kích còi S8050 |
| | **Tổng Phần 4** | | **52** | **86** | | **486,000 ₫** | |

## Tổng Dự Toán Tham Khảo Toàn Dự Án: **6,062,600 ₫**

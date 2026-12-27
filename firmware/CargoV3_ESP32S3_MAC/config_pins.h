/**
 * @file config_pins.h
 * @brief Locked Hardware Pinout & Bus Configuration — Xe Tu Hanh Cargo V3 (30x22cm, ESP32-S3 N16R8)
 *
 * Board: ESP32-S3-DevKitC-1 N16R8 (16MB Quad Flash + 8MB Octal PSRAM)
 * Forbidden/Reserved Pins (compile-time verified below):
 *   - GPIO 0, 3, 45, 46 : Strapping / Boot mode
 *   - GPIO 19, 20       : Native USB D- / D+
 *   - GPIO 22..25       : Unbonded on ESP32-S3
 *   - GPIO 26..32       : Internal Quad SPI Flash
 *   - GPIO 33..37       : Internal Octal PSRAM (CRITICAL for N16R8!)
 *   - GPIO 43, 44       : UART0 (USB-UART Serial Debug)
 */

#ifndef CARGO_V3_CONFIG_PINS_H
#define CARGO_V3_CONFIG_PINS_H

#include <stdint.h>

namespace CargoV3Pins {

// 1. Motor Drivers (2x L298N V2.0 — REMOVE 5V-EN JUMPER ON BOTH BOARDS!)
constexpr int PIN_MOTOR_L_PWM = 4;   // ENA + ENB Left pair (20 kHz PWM)
constexpr int PIN_MOTOR_L_IN1 = 5;   // IN1 + IN3 Left pair
constexpr int PIN_MOTOR_L_IN2 = 6;   // IN2 + IN4 Left pair

constexpr int PIN_MOTOR_R_PWM = 7;   // ENA + ENB Right pair (20 kHz PWM)
constexpr int PIN_MOTOR_R_IN1 = 15;  // IN1 + IN3 Right pair
constexpr int PIN_MOTOR_R_IN2 = 16;  // IN2 + IN4 Right pair

constexpr uint32_t MOTOR_PWM_FREQ_HZ = 20000;
constexpr uint8_t  MOTOR_PWM_RES_BIT = 10;
constexpr int      MOTOR_PWM_MAX     = (1 << MOTOR_PWM_RES_BIT) - 1;  // 1023

// 2. Quadrature Encoders (2x Rear JGB37-520 111RPM, 3.3V Logic, IRAM_ATTR)
constexpr int PIN_ENC_L_A = 1;
constexpr int PIN_ENC_L_B = 2;
constexpr int PIN_ENC_R_A = 41;
constexpr int PIN_ENC_R_B = 42;
constexpr float ENC_COUNTS_PER_REV = 1320.0f;  // Typical JGB37-520 11PPR x 30:1 x 4x quadrature (calibrate on bench)
constexpr float MAX_WHEEL_RPM      = 111.0f;

// 3. TFT 3.2" ILI9341 (SPI2 / FSPI Hardware IOMUX @ 40 MHz)
constexpr int PIN_TFT_CS   = 10;
constexpr int PIN_TFT_MOSI = 11;
constexpr int PIN_TFT_SCK  = 12;
constexpr int PIN_TFT_DC   = 13;
// TFT_RST & TFT_BL_EN are driven via PCF8574 P3 & P4.

// 4. Dual Hardware I2C Buses
constexpr int PIN_I2C0_SDA = 8;      // Deck 2/3: MPU6500 (0x68), INA219 (0x40), BMM150 (0x13)
constexpr int PIN_I2C0_SCL = 9;
constexpr uint32_t I2C0_FREQ_HZ = 400000;

constexpr int PIN_I2C1_SDA = 39;     // Deck 1 Front Bumper: PCF8574 (0x20) + 3x VL53L0X (0x30/0x31/0x32)
constexpr int PIN_I2C1_SCL = 40;
constexpr uint32_t I2C1_FREQ_HZ = 400000;

// 5. GPS u-blox NEO-M8N (UART1, 3.3V native)
constexpr int PIN_GPS_TX = 17;       // ESP32 TX1 -> GPS RX
constexpr int PIN_GPS_RX = 18;       // ESP32 RX1 <- GPS TX
constexpr uint32_t GPS_BAUD = 9600;

// 6. Ultrasonic HC-SR04 (5V Supply -> MANDATORY 1k / 2k Voltage Divider on ECHO!)
constexpr int PIN_US_TRIG = 47;
constexpr int PIN_US_ECHO = 14;

// 7. 2x NeoPixel 8-LED Strips (via 74AHCT125 3.3V->5V Level Shifter + 330R)
constexpr int PIN_NEO_FRONT_DIN = 38;
constexpr int PIN_NEO_REAR_DIN  = 21;
constexpr int NEO_LEDS_PER_STRIP = 8;
constexpr uint8_t NEO_MAX_BRIGHTNESS = 128;  // Capped at 50% for UBEC #2 thermal headroom

// 8. Active Buzzer 5V (via 1kR + S8050 NPN Low-Side Switch)
constexpr int PIN_BUZZER = 48;

// 9. I2C Addresses & PCF8574 Bit Assignments
constexpr uint8_t ADDR_MPU6500      = 0x68;
constexpr uint8_t ADDR_INA219       = 0x40;
constexpr uint8_t ADDR_BMM150       = 0x13;
constexpr uint8_t ADDR_PCF8574      = 0x20;
constexpr uint8_t ADDR_VL53_LEFT    = 0x30;
constexpr uint8_t ADDR_VL53_MID     = 0x31;
constexpr uint8_t ADDR_VL53_RIGHT   = 0x32;

constexpr uint8_t PCF_P0_VL53_XSHUT_L = 0;
constexpr uint8_t PCF_P1_VL53_XSHUT_M = 1;
constexpr uint8_t PCF_P2_VL53_XSHUT_R = 2;
constexpr uint8_t PCF_P3_TFT_RST      = 3;
constexpr uint8_t PCF_P4_TFT_BL_EN    = 4;

// 10. Safety Thresholds
constexpr uint32_t WATCHDOG_TIMEOUT_MS = 500;
constexpr float    BATT_WARN_V         = 10.8f;  // 3.60V/cell LiPo 3S warning
constexpr float    BATT_CUTOFF_V       = 9.9f;   // 3.30V/cell LiPo 3S hard E-Stop

// Compile-time safety check across all 25 GPIOs
constexpr int ALL_USED_PINS[] = {
    PIN_MOTOR_L_PWM, PIN_MOTOR_L_IN1, PIN_MOTOR_L_IN2,
    PIN_MOTOR_R_PWM, PIN_MOTOR_R_IN1, PIN_MOTOR_R_IN2,
    PIN_ENC_L_A, PIN_ENC_L_B, PIN_ENC_R_A, PIN_ENC_R_B,
    PIN_TFT_CS, PIN_TFT_MOSI, PIN_TFT_SCK, PIN_TFT_DC,
    PIN_I2C0_SDA, PIN_I2C0_SCL, PIN_I2C1_SDA, PIN_I2C1_SCL,
    PIN_GPS_TX, PIN_GPS_RX,
    PIN_US_TRIG, PIN_US_ECHO,
    PIN_NEO_FRONT_DIN, PIN_NEO_REAR_DIN,
    PIN_BUZZER
};

constexpr bool is_forbidden_s3_n16r8_pin(int p) {
    return (p < 0 || p > 48 ||
            p == 0 || p == 3 || p == 45 || p == 46 ||
            p == 19 || p == 20 ||
            (p >= 22 && p <= 25) ||
            (p >= 26 && p <= 32) ||
            (p >= 33 && p <= 37) ||
            p == 43 || p == 44);
}

constexpr bool validate_all_pins() {
    constexpr int n = sizeof(ALL_USED_PINS) / sizeof(ALL_USED_PINS[0]);
    for (int i = 0; i < n; ++i) {
        if (is_forbidden_s3_n16r8_pin(ALL_USED_PINS[i])) return false;
        for (int j = i + 1; j < n; ++j) {
            if (ALL_USED_PINS[i] == ALL_USED_PINS[j]) return false;
        }
    }
    return true;
}

static_assert(sizeof(ALL_USED_PINS) / sizeof(ALL_USED_PINS[0]) == 25, "Expected 25 GPIOs");
static_assert(validate_all_pins(), "GPIO conflict or forbidden ESP32-S3 N16R8 pin detected!");

}  // namespace CargoV3Pins

#endif  // CARGO_V3_CONFIG_PINS_H

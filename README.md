# ColdChain IoT Monitor

An **ESP32**-based IoT system for real-time cold-chain monitoring (internal and external temperature and humidity), multi-level local alerting, and AI-driven temperature excursion prediction.

---

## Hardware Architecture

### Components
* **Microcontroller:** ESP32 DevKitC V4
* **Environmental Sensors:** 2 × SHT31 (temperature & humidity, I2C interface, address `0x44`)
* **Local Display:** 0.96" SSD1306 OLED (128×64, I2C interface, address `0x3C`)
* **Visual Indicator:** Common-cathode RGB LED
* **Acoustic Indicator:** Active buzzer module (3-pin)

### Pinout (ESP32 Connections)

| Component | Module Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **SHT31 #1 (External)** | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | `Wire` I2C bus (`0x44`) |
| **SHT31 #2 (Internal)** | `SDA` / `SCL` | `GPIO 16` / `GPIO 17` | `Wire1` I2C bus (`0x44`) |
| **SSD1306 OLED** | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | Shared on `Wire` bus (`0x3C`) |
| **RGB LED — Green** | `G` | `GPIO 25` | Normal state (`≤ 8.0 °C`) |
| **RGB LED — Red** | `R` | `GPIO 26` | Critical threshold alarm (`> 15.0 °C`) |
| **RGB LED — Blue** | `B` | `GPIO 32` | Warning state (`8.0 – 15.0 °C`) |
| **Active Buzzer** | `I/O` | `GPIO 27` | Periodic acoustic alert on critical alarm |

---

## Local Monitoring & Alerting Logic

| Internal Temperature Range ($T_{int}$) | System Status | LED Indicator | Acoustic Alert |
| :--- | :--- | :--- | :--- |
| $T_{int} \le 8.0\text{ }^\circ\text{C}$ | `OK (2-8C)` | Green (`GPIO 25`) | Off |
| $8.0\text{ }^\circ\text{C} < T_{int} \le 15.0\text{ }^\circ\text{C}$ | `ATENTIE` (Warning) | Blue (`GPIO 32`) | Off |
| $T_{int} > 15.0\text{ }^\circ\text{C}$ | `ALARMA TEMP!` (Alarm) | Red (`GPIO 26`) | Periodic short beep (`GPIO 27`) |

---

## Project Roadmap

* [x] Dual SHT31 sensor acquisition across two independent I2C buses (`Wire` and `Wire1`)
* [x] Real-time local display on SSD1306 OLED with RGB LED and buzzer alerting
* [ ] Wi-Fi telemetry transmission (HTTP POST) to a Python FastAPI backend
* [ ] Dataset collection and AI model training for temperature excursion prediction
* [ ] Final physical integration into a refrigerated truck scale model

---

## Build & Upload (PlatformIO)

1. Open the project folder in **VS Code** with the **PlatformIO IDE** extension installed.
2. Required libraries are specified in `platformio.ini` (`Adafruit SHT31 Library`, `Adafruit SSD1306`, `Adafruit GFX Library`).
3. Connect the ESP32 via USB and run **PlatformIO: Upload** (Serial Monitor configured at `115200` baud).
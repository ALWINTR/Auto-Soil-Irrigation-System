# Arduino Automated Soil Moisture Irrigation System

[![Platform: Arduino Uno](https://img.shields.io/badge/Platform-Arduino_Uno-00979D?style=flat-square&logo=arduino&logoColor=white)](https://github.com/ALWINTR/Auto-Soil-Irrigation-System)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Automated plant irrigation controller built on **Arduino Uno (ATmega328P)** combining analog soil moisture monitoring (`A0`), real-time **0.96" SSD1306 OLED** telemetry (`I2C 0x3C`), and **5V opto-isolated relay** DC water pump switching, accompanied by full wiring diagrams and printable manuals.

## Hardware Pinout

| Component | Arduino Pin | Notes |
| :--- | :--- | :--- |
| Soil Moisture (`AOUT`) | `A0` | 10-bit ADC; triggers pump ON when `< 600` |
| 5V Relay Module (`IN`) | `D3` | Switches COM/NO pump load circuit |
| SSD1306 128x64 OLED | `A4` (`SDA`), `A5` (`SCL`) | Live moisture & pump status display |

Includes wiring diagrams (`circuit_diagram*.jpg`), HTML guides, and `Smart_Irrigation_System.pdf`.

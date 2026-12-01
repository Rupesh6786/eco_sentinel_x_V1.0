# EcoSentinel-X (`eco-sentinel-x-V1.0`)

**Autonomous Multi-Parameter Edge Environmental & Power Telemetry Node**  
*Engineered for **IIT Bombay Techfest — Physical AI (Theme J1)***  
*Live Web Command Center:* **[eco-sentinel-x.netlify.app](https://eco-sentinel-x.netlify.app)**

---

## Table of Contents

- [Overview](#overview)
- [Key Engineering Capabilities](#key-engineering-capabilities)
- [System Architecture & Data Pipeline](#system-architecture--data-pipeline)
- [Repository Structure](#repository-structure)
- [Hardware Bill of Materials (BOM — V1.0)](#hardware-bill-of-materials-bom--v10)
- [Hardware Interfaces, Pinouts & Power Rail Design](#hardware-interfaces-pinouts--power-rail-design)
- [Mechanical Enclosure & Media Gallery](#mechanical-enclosure--media-gallery)
- [Web Command Center & Automated PDF Reporting](#web-command-center--automated-pdf-reporting)
- [Firmware, Deployment & Verification Workflow](#firmware-deployment--verification-workflow)
- [Author & License](#author--license)

---

## Overview

**EcoSentinel-X (`eco-sentinel-x-V1.0`)** is a self-contained edge IoT environmental monitoring and self-diagnostic power telemetry platform built around a dual-core **ESP32-S3** microcontroller (`240 MHz`, `16 MB Flash`). Designed for field reliability, exhibition operation, and continuous telemetry, the node samples multi-gas concentrations, airborne particulate density, micro-climate parameters, illuminance, and power-rail health while running real-time edge classification and local alerts.

Rather than streaming unconditioned raw analog or digital samples alone, EcoSentinel-X performs on-device moving-average smoothing, threshold evaluation (**Good**, **Moderate**, **Hazardous**), and US EPA PM2.5-derived Air Quality Index (AQI) calculation. Local feedback is rendered immediately on a **1.8" SPI TFT display (ST7735)** alongside visual/audible alert indicators, while structured JSON telemetry is published to **Firebase Firestore** and visualized at **[eco-sentinel-x.netlify.app](https://eco-sentinel-x.netlify.app)**.

---

## Key Engineering Capabilities

- **Multi-Modal Environmental Sensing:** Tracks smoke, LPG, propane, methane, and hydrogen (`MQ-2`), carbon monoxide (`MQ-7`), optional multi-gas/air-quality channels (`MQ-135` / `ENS160`), optical particulate density for $\text{PM}_{2.5}$ and $\text{PM}_{10}$ (`SHARP GP2Y1010AU0F`), ambient temperature, relative humidity, and barometric pressure (`AHT20 + BMP280`, `DHT11`, and optional `DS18B20` probe), plus illuminance (`BH1750`).
- **Edge Classification & Offline Fail-Safe Operation:** Executes moving-average filtering and threshold checks locally on the ESP32-S3 so the TFT display, status LEDs, and buzzer continue operating even if Wi-Fi connectivity drops.
- **Power & System Self-Telemetry:** Steps up a single **18650 Li-Ion** cell via an **MT3608** boost converter to a regulated `5.0 V` rail (decoupled with a `1000 µF` electrolytic capacitor) while monitoring voltage, current, and power via an **INA219** alongside free heap memory, chip temperature, and Wi-Fi RSSI.
- **Cloud Sync & Bidirectional Configuration:** Pushes timestamped telemetry to Firestore (default `10 s` interval) and synchronizes remote configuration changes—such as upload intervals, gas/particulate alarm limits, and sensor toggles—back to the node.
- **Automated Multi-Page PDF Reporting:** Generates structured environmental and system health reports directly from stored Firestore telemetry with WHO $\text{PM}_{2.5}$ guideline comparisons, dew point/pressure analysis, 5-minute trend charts, statistical summaries, and device event logs.

---

## System Architecture & Data Pipeline

```text
+-----------------------------------------------------------------------+
|                        1. SENSING & POWER LAYER                       |
|  Gas: MQ-2, MQ-7 (opt. MQ-135/ENS160)   Particulates: GP2Y1010AU0F    |
|  Climate/Light: AHT20+BMP280, DHT11, BH1750 (opt. DS18B20)           |
|  Power/Bus: 18650 Li-Ion -> MT3608 (5.0V + 1000uF) -> INA219 Monitor  |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
|                  2. ESP32-S3 EDGE PROCESSING & FUSION                 |
|  * Moving-average noise smoothing & environmental context correlation  |
|  * Threshold & US EPA PM2.5 AQI classification (Good/Moderate/Hazard) |
|  * Health diagnostics: Free heap, RSSI, boost rail & reboot tracking |
+-----------------+-----------------------------------+-----------------+
                  |                                   |
    (Local UI & Alerts)               (Wi-Fi / JSON Telemetry @ ~10s)
                  v                                   v
+---------------------------------+   +---------------------------------+
|   3A. LOCAL EDGE ACTUATION      |   | 3B. CLOUD & WEB COMMAND CENTER  |
|  * 1.8" ST7735 TFT gauges/trends|   |  * Firebase Firestore storage   |
|  * LED & active buzzer alerts   |   |  * eco-sentinel-x.netlify.app   |
|  * Autonomous offline operation |   |  * Live tuning & PDF reports    |
+---------------------------------+   +---------------------------------+
```

### Operational Flow

1. **Acquisition & Power Conditioning:** Sensors acquire gas, dust, climate, and illuminance readings while the MT3608 converter supplies `5.0 V` to gas heaters, dust optics, and peripherals, stabilized by the `1000 µF` capacitor and metered by the INA219.
2. **Edge Conditioning & Decision Logic:** The ESP32-S3 smooths noisy readings using a moving average, calculates AQI and derived thermal metrics, checks values against configured limits, and logs runtime diagnostics (heap, RSSI, uptime, and fault states).
3. **Immediate Local Response:** Threshold breaches trigger on-device alerts and update the 1.8" TFT display without waiting for network round-trips.
4. **Cloud Telemetry & Remote Control:** Packets upload to Firestore under the configured node path (e.g., `nodes/<NODE_ID>/readings`), while settings updates in the web dashboard apply to subsequent node cycles.

---

## Repository Structure

The repository is organized into dedicated engineering directories for CAD, documentation, firmware, hardware BOM tracking, and visual media:

```text
eco-sentinel-x-V1.0/
├── cad_3d/
│   ├── fusion_3d/       # Autodesk Fusion 360 source assembly (.f3d / .f3z)
│   └── stl/             # Exported print-ready enclosure & mount meshes (.stl)
├── docs/                # Project synopsis PDF, presentation deck (PPT/PDF), and dashboard PDF reports
├── firmware/            # Arduino IDE sketch (.ino) and modular headers/config for ESP32-S3
├── hardware/            # V1.0 Hardware BOM spreadsheet and procurement tracker (.xlsx)
├── media/
│   ├── enclosure/       # CAD renders and physical enclosure photographs
│   └── dashboard/       # Live web dashboard screenshots (eco-sentinel-x.netlify.app)
└── README.md
```

> **Path Convention Note:** Screenshots below reference `media/dashboard/...` and `media/enclosure/...` corresponding to the structured `media/` directory layout above.

---

## Hardware Bill of Materials (BOM — V1.0)

Full procurement record is stored in `hardware/`. Across the 17 BOM line items below, **12 items are verified** and **5 items are pending final assembly**, totaling **23 physical pieces** and **₹2,541.00** (note: an earlier spreadsheet sum cell that stopped short of the bottom rows showed `12` / `₹2,137.00`).

| Hardware Bill of Materials |
| :---: |
| ![Operator Profile and Report Download](media/bom.png) |


---

## Mechanical Enclosure & Media Gallery

The enclosure is designed in **Autodesk Fusion 360** (`cad_3d/fusion_3d/`) with exportable meshes in `cad_3d/stl/`. It uses a two-part housing—a **yellow lower base** and a **black upper lid**—featuring dedicated cutouts/windows for sensor airflow and exposure (dust sensor, climate sensor, and gas sensor mounts), a central **1.8" TFT display** window, brass **M3 heat-set inserts** with **M3 × 10 mm screws**, and a side **power switch** and charging port access.

| Isometric CAD View | Top Plan CAD View |
| :---: | :---: |
| ![EcoSentinel-X Two-Part Enclosure Isometric View](media/enclosure/cad_isometric.png) | ![EcoSentinel-X Enclosure Top View](media/enclosure/cad_top_view.png) |

---

## Web Command Center & Automated PDF Reporting

The web application is hosted live at **[eco-sentinel-x.netlify.app](https://eco-sentinel-x.netlify.app)** and connects to Firebase Firestore for real-time node monitoring, configuration, historical querying, and PDF report generation.

### 1. Command Center & Multi-Sensor Overview

Provides at-a-glance node status (`NODE-FJF8YK`), live AQI and sensor cards, particulate/light/temperature/humidity trend charts, and battery/signal/memory indicators.

| Command Center & Multi-Chart Overview | Air Quality (Gas Sensors) |
| :---: | :---: |
| ![Dashboard Overview and Trends](media/dashboard/dashboard_overview_trends.png) | ![Air Quality Gas Gauges and Trend](media/dashboard/air_quality_gas.png) |

### 2. Particulate Matter & Environmental Telemetry

Tracks $\text{PM}_{2.5}$ and $\text{PM}_{10}$ concentrations ($\mu\text{g/m}^3$), optical dust density ($\text{mg/m}^3$), peak/average values, threshold lines, ambient temperature, relative humidity, comfort status, and dual-axis history.

| Particulate Matter (`PM2.5` / `PM10`) | Environmental Metrics (`Temp` / `RH`) |
| :---: | :---: |
| ![Particulate Matter Dashboard](media/dashboard/particulate_matter.png) | ![Environmental Metrics Dashboard](media/dashboard/environmental_metrics.png) |

### 3. Power, System Diagnostics, Logs, Settings & Operator Profile

- **Power & System:** Tracks battery percentage and voltage, MT3608 `5.0 V` regulated output, ESP32 heap usage, uptime, Wi-Fi RSSI, and voltage/signal history.
- **Historical Data Logs & System Logs:** Provides searchable/date-filtered telemetry tables (`500` records shown in log view), CSV/PDF export actions, ESP32-S3 chip/memory/network diagnostics, and severity-filtered event logs (`Critical`, `Warning`, `Info`—such as reboots, upload failures, threshold breaches, or storage/sensor faults).
- **System Settings & Profile:** Supports theme/color customization (including Canopy light mode and dark mode), per-sensor visibility toggles, sampling upload interval tuning, alarm threshold configuration, Node ID/Firestore upload path inspection, and one-click **3-page PDF report** downloads (`docs/`).

| Power & System Health | Historical Data Logs |
| :---: | :---: |
| ![Power and System Telemetry](media/dashboard/power_and_system.png) | ![Historical Data Logs Table](media/dashboard/historical_data_logs.png) |

| System Logs & Diagnostics | System Settings & Calibration |
| :---: | :---: |
| ![System Logs and Diagnostics](media/dashboard/system_logs.png) | ![System Settings and Calibration](media/dashboard/system_settings.png) |

| Operator Profile & PDF Report Export |
| :---: |
| ![Operator Profile and Report Download](media/dashboard/operator_profile.png) |

---

## Firmware, Deployment & Verification Workflow

1. **Prepare the Arduino Environment:**
   - Open the project sketch in `firmware/` using the **Arduino IDE** with **ESP32 board support** (`ESP32-S3`) installed.
   - Install required libraries for your sensors, ST7735 TFT display, and Firebase/HTTPS client integration as specified at the top of the `.ino` sketch.
2. **Configure Node & Network Credentials:**
   - Set your Wi-Fi SSID/password, Firebase project/Firestore credentials, and target Node ID (e.g., `NODE-FJF8YK` writing to `nodes/NODE-FJF8YK/readings`) in the firmware configuration section.
3. **Flash & Verify Hardware:**
   - Connect the ESP32-S3 over USB, select the proper port and ESP32-S3 flash/USB settings, and upload the firmware.
   - Verify serial monitor output, `5.0 V` boost rail stability, $\text{I}^2\text{C}$ sensor detection, local TFT rendering, and incoming documents in Firestore.
4. **Monitor & Export Reports:**
   - Open **[eco-sentinel-x.netlify.app](https://eco-sentinel-x.netlify.app)**, confirm live packet updates, tune alarm thresholds under **Settings**, inspect **System Logs** for hardware/network events, and export PDF reports into `docs/`.

---

## Author & License

- **Author:** Rupesh H. Thakur (`55rupeshthakur@gmail.com` • [GitHub – @Rupesh6786](https://github.com/Rupesh6786))
- **Context:** IIT Bombay Techfest — Physical AI (Theme J1)
- **License:** MIT License (see `LICENSE` if included in the repository).
# ESP32 predictive maintenance with vibration analysis

**Vibration analysis · Python · MQTT**

Explore vibration and temperature features with an ESP32, MPU6050, Python training scripts and MQTT telemetry.

[Project guide](https://aadhivlsi-cell.github.io/projects/esp32-predictive-maintenance.html) · [Source code](firmware/esp32_predictive_maintenance.ino) · [Telemetry schema](dashboard/telemetry_schema.json)

The included generator produces synthetic data. Evaluate with separate measurements from your machine before interpreting scores as evidence of a fault.

Use a private MQTT broker for your experiments. Keep real credentials and identifying telemetry out of commits.

## Directory Structure
```
predictive_maintenance_device/
├── README.md
├── requirements.txt
├── firmware/
│   ├── esp32_predictive_maintenance.ino
│   └── model_config.h
├── edge_ai_model/
│   ├── generate_synthetic_data.py
│   ├── train_model.py
│   └── export_to_c_header.py
├── dashboard/
│   ├── mqtt_subscriber.py
│   └── telemetry_schema.json
└── hardware/
    ├── bill_of_materials.csv
    └── wiring_guide.txt
```

## Quick Start

### 1. Edge AI Model Training (Python)
```bash
pip install -r requirements.txt
python edge_ai_model/generate_synthetic_data.py
python edge_ai_model/train_model.py
python edge_ai_model/export_to_c_header.py
```
This trains a lightweight anomaly detector on synthetic vibration (RMS, Peak, Kurtosis, Crest Factor, Dominant FFT Frequency) and temperature features, evaluates accuracy, and exports thresholds/weights to `firmware/model_config.h`.

### 2. ESP32 Firmware Flash
1. Open `firmware/esp32_predictive_maintenance.ino` in Arduino IDE (with ESP32 board support installed).
2. Install required libraries:
   - `Adafruit MPU6050`
   - `Adafruit Unified Sensor`
   - `OneWire` & `DallasTemperature`
   - `arduinoFFT`
   - `PubSubClient`
   - `ArduinoJson`
3. Update Wi-Fi SSID, password, and MQTT broker IP inside the `.ino` file.
4. Select **ESP32 Dev Module** and upload.

### 3. Live Telemetry Monitoring
```bash
python dashboard/mqtt_subscriber.py
```
Listens to the MQTT topic `transport/pdm/telemetry` and logs real-time health status (`NORMAL`, `WARNING`, `CRITICAL`) and sensor metrics.

## What changes when a motor starts vibrating differently?

Peak acceleration captures the largest movement, while RMS describes the overall vibration level. The crest factor compares the two. The firmware also reports a dominant frequency and an anomaly score.

## Try your own version

Compare two operating speeds and document how the crest factor changes. Fork the repository to experiment and open an issue with your findings. If this guide helped you build the project, a star helps others find it.

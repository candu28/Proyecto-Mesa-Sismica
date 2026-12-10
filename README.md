# Mesa Sísmica Unidireccional 1D con Telemetría Wi-Fi/MQTT y Análisis FFT

Sistema experimental de mesa sísmica unidireccional (1D) basado en una arquitectura **mononodo** con **ESP32-C3 Super Mini**, telemetría en tiempo real por **Wi-Fi 2.4 GHz / MQTT (Eclipse Mosquitto)** y un **dashboard web local** (FastAPI + WebSockets + HTML/Tailwind/Chart.js) para control por perfiles de la Escala de Richter, análisis espectral FFT y evaluación de métricas de red.

---

## Arquitectura del Sistema

```mermaid
flowchart LR
    subgraph HW["Nodo Físico (ESP32-C3 Super Mini)"]
        MPU["MPU6050 (I2C 400 kHz)<br/>±4g · DLPF 21 Hz · 66.6 Hz"]
        ESP["ESP32-C3 Super Mini<br/>Wi-Fi 2.4 GHz + Watchdog"]
        DRV["Driver A4988 (1/16)<br/>STEP:4 · DIR:5 · EN:6"]
        MOT["Motor STH-39H0001<br/>3.75°/paso (96 pasos/rev)"]
        MEC["Transmisión 1D<br/>Diseño 1 (1:1) / Diseño 2 (GT2 1:2)<br/>r = 8, 12, 16 mm"]

        MPU -->|"SDA:8 / SCL:9"| ESP
        ESP --> DRV --> MOT --> MEC
    end

    subgraph NET["Red Local LAN (2.4 GHz)"]
        BRK["Broker Eclipse Mosquitto<br/>TCP 1883 (QoS 0 / QoS 1)"]
    end

    subgraph APP["Estación de Control (PC Local)"]
        BE["Backend Python FastAPI<br/>mqtt_bridge · fft_analyzer · network_metrics"]
        FE["Dashboard Web<br/>HTML + Tailwind + Chart.js"]
        BE <-->|"WebSocket /ws/telemetry<br/>REST /api/command"| FE
    end

    ESP <-->|"mesa/comando<br/>mesa/estado<br/>mesa/telemetria"| BRK
    BRK <-->|"paho-mqtt"| BE
```

---

## Especificaciones Técnicas

### Hardware (Arquitectura Mononodo)
| Componente | Especificación | Conexión en ESP32-C3 Super Mini |
| :--- | :--- | :--- |
| **Microcontrolador** | ESP32-C3 Super Mini (Wi-Fi 2.4 GHz) | Nodo único de control y telemetría |
| **Driver de motor** | A4988 configurado en microstepping **1/16** | `GPIO 4` (STEP), `GPIO 5` (DIR), `GPIO 6` (ENABLE) |
| **Motor paso a paso** | STH-39H0001 — 3.75°/paso (96 pasos/rev, 1536 micropasos/rev) | Salidas A1/A2/B1/B2 del A4988 |
| **Acelerómetro** | MPU6050 — rango **±4g**, DLPF **21 Hz**, muestreo **66.6 Hz (15 ms)** | `GPIO 8` (SDA), `GPIO 9` (SCL) a **400 kHz** |
| **Mecánica 1D** | **Diseño 1**: Biela directa (`1:1`) · **Diseño 2**: Polea GT2 (`1:2`) | Radios excéntricos intercambiables: **8, 12 y 16 mm** |

### Procesamiento y Dashboard
- **Control en tiempo real:** Perfiles de la Escala de Richter (*Micro, Leve, Moderado, Fuerte*) y ajuste manual de frecuencia vía MQTT.
- **Análisis sísmico:** Sismograma en vivo, comparación de **PGA teórico vs. medido** y espectro **FFT** con cálculo del **ancho de banda efectivo $B_s$ al 95%** de la energía.
- **Evaluación de red:** Medición de **RTT**, **jitter** y **pérdida de paquetes** comparando **QoS 0 vs. QoS 1**.

---

## Tabla de Tópicos MQTT

Todos los mensajes utilizan payloads en formato **JSON**:

| Tópico | Dirección | QoS | Propósito | Ejemplo de Payload JSON |
| :--- | :--- | :---: | :--- | :--- |
| `mesa/comando` | Backend → ESP32-C3 | `1` | Envío de órdenes de arranque, parada, frecuencia, parámetros mecánicos, calibración y ping. | `{"action":"set_freq","freq_hz":3.5,"pulley_ratio":1.0,"eccentric_radius_mm":12,"qos":0,"cmd_id":42}` |
| `mesa/estado` | ESP32-C3 → Backend | `1` | Confirmación (ACK con `ack_cmd_id` para RTT), estado operativo y heartbeat periódico. | `{"status":"ack","running":true,"freq_hz":3.5,"pulley_ratio":1.0,"radius_mm":12,"ack_cmd_id":42,"ts_ms":125430}` |
| `mesa/telemetria` | ESP32-C3 → Backend | `0` o `1` | Flujo continuo del MPU6050 a 66.6 Hz (15 ms) con número de secuencia `seq` para pérdida/jitter. | `{"seq":1024,"ts_ms":125445,"ax":0.321,"ay":-0.014,"az":0.998,"freq_hz":3.5,"qos":0}` |

---

## Estructura del Repositorio

```text
Proyecto-Mesa-Sismica/
├── firmware/
│   ├── mesa_sismica_esp32/          # Firmware principal modular (ESP32-C3)
│   │   ├── config.h                 # Pines, Wi-Fi, MQTT y parámetros mecánicos
│   │   ├── motor_control.h/.cpp     # Pulsos STEP/DIR, 1/16, pulley_ratio y rampas
│   │   ├── sensor_mpu6050.h/.cpp    # I2C 400 kHz, calibración y lectura triaxial en g
│   │   ├── mqtt_client.h/.cpp       # Wi-Fi/MQTT, parseo JSON y watchdog de red
│   │   └── mesa_sismica_esp32.ino   # Orquestador principal
│   └── pruebas_banco_serial/        # Pruebas locales por Monitor Serial (sin Wi-Fi)
│       └── pruebas_banco_serial.ino
├── interfaz/
│   ├── backend/                     # Servidor Python FastAPI + WebSockets
│   │   ├── main.py
│   │   ├── mqtt_bridge.py
│   │   ├── fft_analyzer.py
│   │   ├── network_metrics.py
│   │   └── requirements.txt
│   └── frontend/                    # Dashboard web local (HTML/Tailwind/Chart.js)
│       ├── index.html
│       ├── app.js
│       └── styles.css
├── broker/                          # Configuración local de Eclipse Mosquitto
│   ├── mosquitto.conf
│   └── README.md
├── docs/                            # Documentación técnica, diagramas y reportes
│   └── README.md
├── .gitignore
└── README.md
```

---

## Guía de Instalación y Arranque Rápido

### 1. Broker MQTT (Eclipse Mosquitto)
Sigue las instrucciones de [`broker/README.md`](broker/README.md) para iniciar el broker en el puerto `1883` de tu LAN:
```powershell
& "C:\Program Files\mosquitto\mosquitto.exe" -c .\broker\mosquitto.conf -v
```

### 2. Backend y Dashboard Web (Python FastAPI)
```powershell
cd interfaz\backend
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
uvicorn main:app --host 0.0.0.0 --port 8000 --reload
```
Luego abre `http://localhost:8000` en tu navegador.

### 3. Firmware del ESP32-C3 Super Mini
1. Abre `firmware/mesa_sismica_esp32/mesa_sismica_esp32.ino` en **Arduino IDE** (con el soporte de placas **ESP32 by Espressif Systems** instalado, placa *ESP32C3 Dev Module*).
2. Configura `WIFI_SSID`, `WIFI_PASSWORD` y `MQTT_BROKER_IP` en `firmware/mesa_sismica_esp32/config.h`.
3. Para validar el hardware sin Wi-Fi previamente, utiliza el sketch `firmware/pruebas_banco_serial/pruebas_banco_serial.ino`.

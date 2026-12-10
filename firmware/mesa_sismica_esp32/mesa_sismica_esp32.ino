/**
 * @file mesa_sismica_esp32.ino
 * @brief Sketch principal del nodo ESP32-C3 Super Mini — Mesa Sísmica Unidireccional 1D.
 *
 * Responsabilidades:
 *  - Orquestar los módulos físicos definitivos: MotorControl (FastAccelStepper) y SensorMPU6050.
 *  - Muestrear el acelerómetro a 66.6 Hz (cada 15 ms) con detección de desalineación transversal.
 *  - Atender comandos MQTT (`mesa/comando`) y publicar telemetría/estado (`mesa/telemetria`, `mesa/estado`).
 *  - Detener el motor suavemente si se dispara el watchdog de red.
 */

#include "config.h"
#include "motor_control.h"
#include "sensor_mpu6050.h"
#include "mqtt_client.h"

MotorControl      motor;
SensorMPU6050     sensor;
MqttClientManager mqtt;

static uint32_t lastSampleMs    = 0;
static uint32_t lastHeartbeatMs = 0;
static uint32_t telemetrySeq    = 0;

/**
 * @brief Manejador de comandos entrantes desde `mesa/comando`.
 */
void onMqttCommand(const MesaCommand& cmd) {
    if (cmd.action == "emergency_stop") {
        motor.stop(true);
    } else if (cmd.action == "stop") {
        motor.stop(false);
    } else if (cmd.action == "set_freq" || cmd.action == "start") {
        motor.setMechanicalParams(cmd.pulleyRatio, cmd.eccentricRadiusMm);
        motor.setTargetFrequency(cmd.freqHz);
    } else if (cmd.action == "calibrate") {
        motor.stop(true);
        sensor.calibrate();
    }

    mqtt.setTelemetryQos(cmd.qos);
    mqtt.publishStatus(motor.getState(), "ack", cmd.cmdId);
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println(F("[INIT] Mesa Sismica 1D — Firmware Modular"));

    if (motor.begin()) {
        Serial.println(F("[MOTOR] FastAccelStepper inicializado correctamente."));
    } else {
        Serial.println(F("[MOTOR] ERROR: No se pudo asignar temporizador hardware al pin STEP."));
    }

    if (sensor.begin()) {
        Serial.println(F("[MPU6050] Sensor listo (±4g, DLPF 21 Hz, I2C 400 kHz). Calibrando..."));
        sensor.calibrate();
        AccelBias b = sensor.getBias();
        Serial.print(F("[MPU6050] Bias (g): bx=")); Serial.print(b.ax, 4);
        Serial.print(F(" by=")); Serial.print(b.ay, 4);
        Serial.print(F(" bz=")); Serial.println(b.az, 4);
    } else {
        Serial.println(F("[MPU6050] ERROR: No se detecto el sensor en I2C."));
    }

    mqtt.begin(onMqttCommand);
}

void loop() {
    // 1. Sincronización de estado del generador hardware de pasos (FastAccelStepper)
    motor.update();

    // 2. Mantenimiento de Wi-Fi/MQTT y verificación del watchdog de red
    if (!mqtt.loop()) {
        if (motor.getState().running) {
            Serial.println(F("[WATCHDOG] Red perdida: ejecutando Soft-Stop."));
            motor.stop(false);
        }
    }

    const uint32_t nowMs = millis();

    // 3. Muestreo del MPU6050 y envío de telemetría a 66.6 Hz (cada 15 ms)
    if (nowMs - lastSampleMs >= SAMPLE_INTERVAL_MS) {
        lastSampleMs = nowMs;
        AccelSample sample;
        if (sensor.readAcceleration(sample)) {
            mqtt.publishTelemetry(sample, motor.getState(), ++telemetrySeq);
        }
    }

    // 4. Publicación periódica de estado / heartbeat
    if (nowMs - lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatMs = nowMs;
        mqtt.publishStatus(motor.getState(), "heartbeat");
    }
}

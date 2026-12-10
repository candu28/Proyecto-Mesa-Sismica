/**
 * @file mesa_sismica_esp32.ino
 * @brief Sketch principal del nodo ESP32-C3 Super Mini — Mesa Sísmica Unidireccional 1D.
 *
 * Responsabilidades:
 *  - Orquestar los módulos: MotorControl, SensorMPU6050 y MqttClientManager.
 *  - Ejecutar el muestreo del acelerómetro a 66.6 Hz (cada 15 ms) sin bloquear pulsos STEP.
 *  - Atender comandos MQTT (`mesa/comando`) y publicar telemetría/estado (`mesa/telemetria`, `mesa/estado`).
 *  - Detener el motor de forma segura si se dispara el watchdog de red.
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
    // TODO (Fase 2): Despachar acciones ("start", "stop", "emergency_stop", "set_freq", "calibrate", "ping")
    if (cmd.action == "emergency_stop") {
        motor.stop(true);
    } else if (cmd.action == "stop") {
        motor.stop(false);
    } else if (cmd.action == "set_freq" || cmd.action == "start") {
        motor.setMechanicalParams(cmd.pulleyRatio, cmd.eccentricRadiusMm);
        motor.setEnabled(true);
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
    Serial.println(F("[INIT] Mesa Sismica 1D — ESP32-C3 Super Mini"));

    motor.begin();

    if (sensor.begin()) {
        Serial.println(F("[MPU6050] Sensor listo. Calibrando en reposo..."));
        sensor.calibrate();
    } else {
        Serial.println(F("[MPU6050] ERROR: No se detecto el sensor en I2C (GPIO 8/9)."));
    }

    mqtt.begin(onMqttCommand);
}

void loop() {
    // 1. Actualización prioritaria del generador de pasos del motor
    motor.update();

    // 2. Mantenimiento de Wi-Fi/MQTT y verificación del watchdog de red
    if (!mqtt.loop()) {
        // Seguridad: si se pierde el enlace de red por encima del umbral, frenar motor
        if (motor.getState().running) {
            Serial.println(F("[WATCHDOG] Red perdida: deteniendo motor."));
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

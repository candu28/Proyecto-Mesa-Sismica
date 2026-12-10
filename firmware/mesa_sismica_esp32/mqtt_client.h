/**
 * @file mqtt_client.h
 * @brief Gestión de conectividad Wi-Fi 2.4 GHz, cliente MQTT, parseo JSON y watchdog de red.
 *
 * Tópicos:
 *  - Suscripción:  mesa/comando
 *  - Publicación:  mesa/estado, mesa/telemetria
 */

#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <Arduino.h>
#include "config.h"
#include "motor_control.h"
#include "sensor_mpu6050.h"

/**
 * @brief Callback invocado cuando llega un comando válido en `mesa/comando`.
 */
struct MesaCommand {
    String action;            // "start", "stop", "emergency_stop", "set_freq", "calibrate", "ping"
    float  freqHz;            // Frecuencia solicitada (Hz)
    float  pulleyRatio;       // Relación de polea (1.0 o 2.0)
    float  eccentricRadiusMm; // Radio excéntrico (8, 12 o 16 mm)
    uint8_t qos;              // QoS solicitado para telemetría (0 o 1)
    uint32_t cmdId;           // ID de comando para medición de RTT
};

typedef void (*CommandCallback)(const MesaCommand& cmd);

class MqttClientManager {
public:
    MqttClientManager();

    /**
     * @brief Inicializa Wi-Fi y configura servidor/callback MQTT.
     */
    void begin(CommandCallback onCommand);

    /**
     * @brief Mantiene la conexión Wi-Fi/MQTT, procesa mensajes entrantes y evalúa el watchdog de red.
     * @return true si el enlace está activo; false si expiró el watchdog de red.
     */
    bool loop();

    /**
     * @brief Publica una muestra de telemetría en `mesa/telemetria` (JSON).
     */
    bool publishTelemetry(const AccelSample& sample, const MotorState& motor, uint32_t seqNum);

    /**
     * @brief Publica estado/heartbeat o respuesta ACK en `mesa/estado` (JSON).
     */
    bool publishStatus(const MotorState& motor, const char* statusMsg, uint32_t ackCmdId = 0);

    /**
     * @brief Indica si Wi-Fi y MQTT están conectados.
     */
    bool isConnected() const;

    /**
     * @brief Configura dinámicamente el nivel QoS de telemetría (0 o 1) para pruebas de red.
     */
    void setTelemetryQos(uint8_t qos);

private:
    CommandCallback _onCommand;
    uint8_t         _telemetryQos;
    uint32_t        _lastConnectedMs;
    bool            _watchdogTripped;

    void ensureWifiConnected();
    void ensureMqttConnected();
    void handleIncomingMessage(const char* topic, const uint8_t* payload, unsigned int length);
};

#endif // MQTT_CLIENT_H

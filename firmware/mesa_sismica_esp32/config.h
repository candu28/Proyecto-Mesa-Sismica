/**
 * @file config.h
 * @brief Configuración centralizada de hardware, red Wi-Fi, MQTT y parámetros mecánicos.
 *
 * Proyecto: Mesa Sísmica Unidireccional 1D con Telemetría Wi-Fi/MQTT y Análisis FFT
 * Microcontrolador: ESP32-C3 Super Mini (arquitectura mononodo)
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// 1. MAPA DE PINES — ESP32-C3 SUPER MINI
// ============================================================================
#define PIN_STEP        4   // Pulso de paso hacia driver A4988
#define PIN_DIR         5   // Dirección de giro hacia driver A4988
#define PIN_ENABLE      6   // Habilitación del driver A4988 (activo en BAJO)

#define PIN_I2C_SDA     8   // Bus I2C SDA para MPU6050
#define PIN_I2C_SCL     9   // Bus I2C SCL para MPU6050

// ============================================================================
// 2. PARÁMETROS DEL MOTOR Y MECÁNICA
// ============================================================================
// Motor paso a paso STH-39H0001: 3.75°/paso -> 96 pasos completos por revolución
constexpr float MOTOR_STEP_ANGLE_DEG      = 3.75f;
constexpr int   MOTOR_FULL_STEPS_PER_REV  = 96;
constexpr int   DRIVER_MICROSTEPPING      = 16;   // Configuración A4988 1/16
constexpr int   MOTOR_STEPS_PER_REV       = MOTOR_FULL_STEPS_PER_REV * DRIVER_MICROSTEPPING; // 1536 micropasos/rev

// Relación de transmisión mecánica:
//   - Diseño 1 (Biela directa 1:1): pulley_ratio = 1.0f
//   - Diseño 2 (Polea GT2 1:2):     pulley_ratio = 2.0f
constexpr float DEFAULT_PULLEY_RATIO      = 1.0f;

// Radios excéntricos soportados (en mm): 8.0, 12.0, 16.0
constexpr float DEFAULT_ECCENTRIC_RADIUS_MM = 12.0f;

// Límites de operación seguros (Hz de oscilación de la mesa)
constexpr float MIN_FREQ_HZ               = 0.5f;
constexpr float MAX_FREQ_HZ               = 12.0f;
constexpr float DEFAULT_RAMP_RATE_HZ_S    = 2.0f; // Aceleración/frenado suave (Hz/s)

// ============================================================================
// 3. PARÁMETROS DEL SENSOR MPU6050
// ============================================================================
constexpr uint8_t  MPU6050_I2C_ADDR       = 0x68;
constexpr uint32_t I2C_CLOCK_HZ           = 400000; // Fast Mode 400 kHz
constexpr uint8_t  MPU6050_ACCEL_RANGE_G  = 4;      // ±4g (8192 LSB/g)
constexpr float    MPU6050_LSB_PER_G      = 8192.0f;
constexpr uint8_t  MPU6050_DLPF_CFG       = 4;      // DLPF ~21 Hz (registro 0x1A = 0x04)

// Muestreo de telemetría: 66.6 Hz -> periodo de 15 ms
constexpr uint32_t SAMPLE_INTERVAL_MS     = 15;
constexpr uint16_t CALIBRATION_SAMPLES    = 200;

// ============================================================================
// 4. CONFIGURACIÓN DE RED WI-FI (2.4 GHz)
// ============================================================================
// TODO (Fase 2): Reemplazar con las credenciales de la red local de laboratorio
constexpr const char* WIFI_SSID           = "TU_SSID_WIFI_24G";
constexpr const char* WIFI_PASSWORD       = "TU_PASSWORD_WIFI";

// ============================================================================
// 5. CONFIGURACIÓN DEL BROKER MQTT (ECLIPSE MOSQUITTO)
// ============================================================================
constexpr const char* MQTT_BROKER_IP      = "192.168.1.100";
constexpr uint16_t    MQTT_BROKER_PORT    = 1883;
constexpr const char* MQTT_CLIENT_ID      = "esp32c3-mesa-sismica-01";

// Tópicos MQTT
constexpr const char* TOPIC_COMANDO       = "mesa/comando";
constexpr const char* TOPIC_ESTADO        = "mesa/estado";
constexpr const char* TOPIC_TELEMETRIA    = "mesa/telemetria";

// Calidad de servicio por defecto (0 para telemetría rápida, 1 para comandos/estado)
constexpr uint8_t     MQTT_QOS_TELEMETRIA = 0;
constexpr uint8_t     MQTT_QOS_COMANDO    = 1;

// Watchdog de red: si se pierde conexión por más de este tiempo, detener motor
constexpr uint32_t    NET_WATCHDOG_MS     = 5000;
constexpr uint32_t    HEARTBEAT_INTERVAL_MS = 2000;

#endif // CONFIG_H

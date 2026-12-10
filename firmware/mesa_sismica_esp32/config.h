/**
 * @file config.h
 * @brief Configuración centralizada de hardware, red Wi-Fi, MQTT y parámetros mecánicos.
 *
 * Proyecto: Mesa Sísmica Unidireccional 1D con Telemetría Wi-Fi/MQTT y Análisis FFT
 * Microcontrolador principal: ESP32-C3 Super Mini (arquitectura mononodo)
 * Alternativa de simulación: ESP32 DevKit / Wokwi (comentando USAR_ESP32_C3)
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// 1. SELECCIÓN DE PLACA Y MAPA DE PINES
// ============================================================================
// Descomentar para hardware físico ESP32-C3 Super Mini.
// Comentar para usar pines de ESP32 DevKit / simulación Wokwi.
#define USAR_ESP32_C3

#ifdef USAR_ESP32_C3
  #define PIN_STEP        4   // Pulso de paso hacia driver A4988
  #define PIN_DIR         5   // Dirección de giro hacia driver A4988
  #define PIN_ENABLE      6   // Habilitación del driver A4988 (activo en BAJO)
  #define PIN_I2C_SDA     8   // Bus I2C SDA para MPU6050
  #define PIN_I2C_SCL     9   // Bus I2C SCL para MPU6050
#else
  // Pines ESP32 DevKit / Wokwi (V1)
  #define PIN_STEP        18
  #define PIN_DIR         19
  #define PIN_ENABLE      23
  #define PIN_I2C_SDA     21
  #define PIN_I2C_SCL     22
#endif

// ============================================================================
// 2. PARÁMETROS DEL MOTOR Y MECÁNICA
// ============================================================================
// Motor paso a paso STH-39H0001: 3.75°/paso -> 96 pasos completos por revolución
constexpr float MOTOR_STEP_ANGLE_DEG        = 3.75f;
constexpr int   MOTOR_FULL_STEPS_PER_REV    = 96;
constexpr int   DRIVER_MICROSTEPPING        = 16;   // Configuración A4988 1/16 (MS1=MS2=MS3=HIGH)
constexpr int   MOTOR_STEPS_PER_REV         = MOTOR_FULL_STEPS_PER_REV * DRIVER_MICROSTEPPING; // 1536 micropasos/rev

// Relación de transmisión mecánica:
//   - Diseño 1 (Biela directa 1:1): PULLEY_RATIO = 1.0f
//   - Diseño 2 (Polea GT2 1:2):     PULLEY_RATIO = 2.0f
constexpr float DEFAULT_PULLEY_RATIO        = 1.0f;

// Radios excéntricos soportados (en mm): 8.0, 12.0, 16.0
constexpr float DEFAULT_ECCENTRIC_RADIUS_MM = 12.0f;

// Límites de operación seguros (Hz de oscilación de la mesa) y rampa Soft-Start / Soft-Stop
constexpr float    MIN_FREQ_HZ              = 0.2f;
constexpr float    MAX_FREQ_HZ              = 4.0f;   // Límite mecánico seguro
constexpr uint32_t RAMP_DURATION_MS         = 1500;   // Rampa suave de 1.5 s

// Perfiles predefinidos de la Escala de Richter (Hz)
constexpr float RICHTER_MICRO_HZ            = 0.8f;
constexpr float RICHTER_LEVE_HZ             = 1.5f;
constexpr float RICHTER_MODERADO_HZ         = 2.5f;
constexpr float RICHTER_FUERTE_HZ           = 4.0f;

// ============================================================================
// 3. PARÁMETROS DEL SENSOR MPU6050
// ============================================================================
constexpr uint8_t  MPU6050_I2C_ADDR         = 0x68;
constexpr uint32_t I2C_CLOCK_HZ             = 400000;   // Fast Mode 400 kHz
constexpr float    GRAVITY_MS2              = 9.80665f; // Conversión m/s² -> g

// Muestreo de telemetría: 66.6 Hz -> periodo de 15 ms
constexpr uint32_t SAMPLE_INTERVAL_MS       = 15;
constexpr uint16_t CALIBRATION_SAMPLES      = 200;

// Umbral de detección de desalineación en ejes transversales (|ay| > 0.15 g o |az - 1.0| > 0.15 g)
constexpr float    MISALIGNMENT_THRESHOLD_G = 0.15f;

// ============================================================================
// 4. CONFIGURACIÓN DE RED WI-FI (2.4 GHz)
// ============================================================================
// TODO (Fase 3): Reemplazar con las credenciales de la red local de laboratorio
constexpr const char* WIFI_SSID             = "TU_SSID_WIFI_24G";
constexpr const char* WIFI_PASSWORD         = "TU_PASSWORD_WIFI";

// ============================================================================
// 5. CONFIGURACIÓN DEL BROKER MQTT (ECLIPSE MOSQUITTO)
// ============================================================================
constexpr const char* MQTT_BROKER_IP        = "192.168.1.100";
constexpr uint16_t    MQTT_BROKER_PORT      = 1883;
constexpr const char* MQTT_CLIENT_ID        = "esp32c3-mesa-sismica-01";

// Tópicos MQTT
constexpr const char* TOPIC_COMANDO         = "mesa/comando";
constexpr const char* TOPIC_ESTADO          = "mesa/estado";
constexpr const char* TOPIC_TELEMETRIA      = "mesa/telemetria";

// Calidad de servicio por defecto (0 para telemetría rápida, 1 para comandos/estado)
constexpr uint8_t     MQTT_QOS_TELEMETRIA   = 0;
constexpr uint8_t     MQTT_QOS_COMANDO      = 1;

// Watchdog de red: si se pierde conexión por más de este tiempo, detener motor
constexpr uint32_t    NET_WATCHDOG_MS       = 5000;
constexpr uint32_t    HEARTBEAT_INTERVAL_MS = 2000;

#endif // CONFIG_H

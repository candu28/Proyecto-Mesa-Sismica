/**
 * @file sensor_mpu6050.h
 * @brief Módulo del acelerómetro MPU6050 por I2C a 400 kHz (±4g, DLPF 21 Hz).
 *
 * Funciones principales:
 *  - Inicialización del bus I2C en Fast Mode (400 kHz) con Adafruit_MPU6050.
 *  - Autocalibración en reposo promediando 200 muestras (bias_ax, bias_ay, bias_az en g).
 *  - Entrega de lecturas triaxiales en g (m/s² / 9.80665).
 *  - Detección de desalineación en ejes transversales: |ay| > 0.15 g o |az - 1.0| > 0.15 g.
 *
 * Librerías requeridas:
 *  - Adafruit MPU6050
 *  - Adafruit Unified Sensor
 */

#ifndef SENSOR_MPU6050_H
#define SENSOR_MPU6050_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "config.h"

struct AccelSample {
    float    ax;           // Aceleración eje X (g) — eje principal 1D de la mesa
    float    ay;           // Aceleración eje Y (g) — eje transversal horizontal
    float    az;           // Aceleración eje Z (g) — eje vertical (~1.0 g en reposo)
    bool     misaligned;   // true si |ay| > 0.15 g o |az - 1.0| > 0.15 g
    bool     misalignedY;  // true si |ay| > 0.15 g
    bool     misalignedZ;  // true si |az - 1.0| > 0.15 g
    uint32_t timestampMs;  // Marca de tiempo local millis()
};

struct AccelBias {
    float ax;
    float ay;
    float az;
};

class SensorMPU6050 {
public:
    SensorMPU6050();

    /**
     * @brief Inicializa Wire (SDA/SCL) a 400 kHz y configura MPU6050 (±4g, DLPF 21 Hz).
     * @return true si el sensor responde correctamente por I2C.
     */
    bool begin();

    /**
     * @brief Calibra offsets en reposo promediando `samples` lecturas (por defecto 200).
     *        Deja ax ≈ 0.0 g, ay ≈ 0.0 g y az ≈ 1.0 g en posición horizontal.
     */
    void calibrate(uint16_t samples = CALIBRATION_SAMPLES);

    /**
     * @brief Lee la aceleración triaxial compensada (en g) y evalúa desalineación transversal.
     * @param outSample Estructura de salida con aceleraciones, banderas de desalineación y timestamp.
     * @return true si la lectura I2C fue exitosa.
     */
    bool readAcceleration(AccelSample& outSample);

    /**
     * @brief Indica si el sensor fue inicializado correctamente.
     */
    bool isReady() const;

    /**
     * @brief Indica si la última muestra superó el umbral de desalineación transversal.
     */
    bool isMisaligned() const;

    /**
     * @brief Retorna el conteo acumulado de muestras con alerta de desalineación.
     */
    uint32_t getMisalignmentCount() const;

    /**
     * @brief Reinicia el contador de eventos de desalineación.
     */
    void resetMisalignmentCount();

    /**
     * @brief Retorna los offsets calculados en la última calibración (en g).
     */
    AccelBias getBias() const;

private:
    Adafruit_MPU6050 _mpu;
    bool             _ready;
    bool             _lastMisaligned;
    uint32_t         _misalignmentCount;
    AccelBias        _bias;
};

#endif // SENSOR_MPU6050_H

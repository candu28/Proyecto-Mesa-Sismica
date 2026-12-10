/**
 * @file sensor_mpu6050.h
 * @brief Interfaz I2C (400 kHz) para el acelerómetro MPU6050 (±4g, DLPF 21 Hz).
 *
 * Encargada de inicializar el sensor, calibrar offsets en reposo y entregar
 * lecturas triaxiales en unidades de gravedad (g) a 66.6 Hz (cada 15 ms).
 */

#ifndef SENSOR_MPU6050_H
#define SENSOR_MPU6050_H

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

struct AccelSample {
    float    ax;          // Aceleración eje X (g) — eje principal 1D de la mesa
    float    ay;          // Aceleración eje Y (g)
    float    az;          // Aceleración eje Z (g)
    uint32_t timestampMs; // Marca de tiempo local millis()
};

class SensorMPU6050 {
public:
    SensorMPU6050();

    /**
     * @brief Inicializa Wire en GPIO 8 (SDA) y GPIO 9 (SCL) a 400 kHz,
     *        despierta el MPU6050 y configura rango ±4g y DLPF a 21 Hz.
     * @return true si el sensor responde correctamente por I2C.
     */
    bool begin();

    /**
     * @brief Calcula el offset de reposo promediando CALIBRATION_SAMPLES lecturas.
     * La mesa debe permanecer completamente inmóvil durante la calibración.
     */
    void calibrate(uint16_t samples = CALIBRATION_SAMPLES);

    /**
     * @brief Lee la aceleración triaxial instantánea compensada con el offset (en g).
     * @param outSample Estructura de salida con ax, ay, az y timestampMs.
     * @return true si la lectura I2C fue exitosa.
     */
    bool readAcceleration(AccelSample& outSample);

    /**
     * @brief Indica si el sensor fue inicializado y responde.
     */
    bool isReady() const;

private:
    bool  _ready;
    float _offsetX;
    float _offsetY;
    float _offsetZ;

    bool writeRegister(uint8_t reg, uint8_t value);
    bool readRawAccel(int16_t& rawX, int16_t& rawY, int16_t& rawZ);
};

#endif // SENSOR_MPU6050_H

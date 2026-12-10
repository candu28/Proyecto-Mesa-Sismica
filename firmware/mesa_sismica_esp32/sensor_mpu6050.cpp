/**
 * @file sensor_mpu6050.cpp
 * @brief Implementación base (esqueleto) del driver MPU6050 por I2C a 400 kHz.
 */

#include "sensor_mpu6050.h"

// Registros clave del MPU6050
static constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;
static constexpr uint8_t REG_CONFIG       = 0x1A; // DLPF_CFG
static constexpr uint8_t REG_ACCEL_CONFIG = 0x1C; // AFS_SEL
static constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
static constexpr uint8_t REG_WHO_AM_I     = 0x75;

SensorMPU6050::SensorMPU6050()
    : _ready(false),
      _offsetX(0.0f),
      _offsetY(0.0f),
      _offsetZ(0.0f) {}

bool SensorMPU6050::begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ);

    // TODO (Fase 2):
    // 1. Verificar registro WHO_AM_I (0x68).
    // 2. Despertar sensor escribiendo 0x00 en REG_PWR_MGMT_1.
    // 3. Configurar rango ±4g escribiendo 0x08 en REG_ACCEL_CONFIG (AFS_SEL = 1).
    // 4. Configurar DLPF a 21 Hz escribiendo MPU6050_DLPF_CFG (0x04) en REG_CONFIG.
    _ready = false;
    return _ready;
}

void SensorMPU6050::calibrate(uint16_t samples) {
    if (!_ready || samples == 0) {
        return;
    }
    // TODO (Fase 2): Acumular `samples` lecturas crudas en reposo y calcular _offsetX, _offsetY, _offsetZ
    // (manteniendo 1.0 g de referencia en el eje vertical Z si aplica).
    _offsetX = 0.0f;
    _offsetY = 0.0f;
    _offsetZ = 0.0f;
}

bool SensorMPU6050::readAcceleration(AccelSample& outSample) {
    if (!_ready) {
        return false;
    }
    int16_t rawX = 0, rawY = 0, rawZ = 0;
    if (!readRawAccel(rawX, rawY, rawZ)) {
        return false;
    }

    outSample.ax = (static_cast<float>(rawX) / MPU6050_LSB_PER_G) - _offsetX;
    outSample.ay = (static_cast<float>(rawY) / MPU6050_LSB_PER_G) - _offsetY;
    outSample.az = (static_cast<float>(rawZ) / MPU6050_LSB_PER_G) - _offsetZ;
    outSample.timestampMs = millis();
    return true;
}

bool SensorMPU6050::isReady() const {
    return _ready;
}

bool SensorMPU6050::writeRegister(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(MPU6050_I2C_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return (Wire.endTransmission() == 0);
}

bool SensorMPU6050::readRawAccel(int16_t& rawX, int16_t& rawY, int16_t& rawZ) {
    // TODO (Fase 2): Solicitar 6 bytes a partir de REG_ACCEL_XOUT_H y reconstruir int16_t big-endian.
    (void)REG_ACCEL_XOUT_H;
    (void)REG_WHO_AM_I;
    (void)REG_PWR_MGMT_1;
    (void)REG_CONFIG;
    (void)REG_ACCEL_CONFIG;
    rawX = 0;
    rawY = 0;
    rawZ = 0;
    return false;
}

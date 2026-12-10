/**
 * @file sensor_mpu6050.cpp
 * @brief Implementación definitiva del módulo MPU6050 (I2C 400 kHz, calibración y desalineación).
 */

#include "sensor_mpu6050.h"
#include <math.h>

SensorMPU6050::SensorMPU6050()
    : _ready(false),
      _lastMisaligned(false),
      _misalignmentCount(0),
      _bias{0.0f, 0.0f, 0.0f} {}

bool SensorMPU6050::begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ); // Fast Mode 400 kHz

    if (!_mpu.begin(MPU6050_I2C_ADDR, &Wire)) {
        _ready = false;
        return false;
    }

    _mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    _mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

    _ready = true;
    return true;
}

void SensorMPU6050::calibrate(uint16_t samples) {
    if (!_ready || samples == 0) {
        return;
    }

    double sumX = 0.0;
    double sumY = 0.0;
    double sumZ = 0.0;

    for (uint16_t i = 0; i < samples; ++i) {
        sensors_event_t a, g, temp;
        _mpu.getEvent(&a, &g, &temp);
        sumX += static_cast<double>(a.acceleration.x) / GRAVITY_MS2;
        sumY += static_cast<double>(a.acceleration.y) / GRAVITY_MS2;
        sumZ += static_cast<double>(a.acceleration.z) / GRAVITY_MS2;
        delay(5);
    }

    _bias.ax = static_cast<float>(sumX / samples);
    _bias.ay = static_cast<float>(sumY / samples);
    // Mantener referencia física de +1.0 g en el eje vertical Z en reposo
    _bias.az = static_cast<float>(sumZ / samples) - 1.0f;

    _lastMisaligned    = false;
    _misalignmentCount = 0;
}

bool SensorMPU6050::readAcceleration(AccelSample& outSample) {
    if (!_ready) {
        return false;
    }

    sensors_event_t a, g, temp;
    if (!_mpu.getEvent(&a, &g, &temp)) {
        return false;
    }

    outSample.ax = (a.acceleration.x / GRAVITY_MS2) - _bias.ax;
    outSample.ay = (a.acceleration.y / GRAVITY_MS2) - _bias.ay;
    outSample.az = (a.acceleration.z / GRAVITY_MS2) - _bias.az;

    // Detección de desalineación en ejes transversales (|ay| > 0.15 g o |az - 1.0| > 0.15 g)
    outSample.misalignedY = fabsf(outSample.ay) > MISALIGNMENT_THRESHOLD_G;
    outSample.misalignedZ = fabsf(outSample.az - 1.0f) > MISALIGNMENT_THRESHOLD_G;
    outSample.misaligned  = outSample.misalignedY || outSample.misalignedZ;

    _lastMisaligned = outSample.misaligned;
    if (outSample.misaligned) {
        ++_misalignmentCount;
    }

    outSample.timestampMs = millis();
    return true;
}

bool SensorMPU6050::isReady() const {
    return _ready;
}

bool SensorMPU6050::isMisaligned() const {
    return _lastMisaligned;
}

uint32_t SensorMPU6050::getMisalignmentCount() const {
    return _misalignmentCount;
}

void SensorMPU6050::resetMisalignmentCount() {
    _misalignmentCount = 0;
}

AccelBias SensorMPU6050::getBias() const {
    return _bias;
}

/**
 * @file motor_control.cpp
 * @brief Implementación base (esqueleto) del controlador del motor paso a paso.
 */

#include "motor_control.h"
#include <math.h>

MotorControl::MotorControl()
    : _lastStepMicros(0),
      _lastRampMillis(0),
      _stepIntervalMicros(0) {
    _state.enabled           = false;
    _state.running           = false;
    _state.direction         = true;
    _state.targetFreqHz      = 0.0f;
    _state.currentFreqHz     = 0.0f;
    _state.pulleyRatio       = DEFAULT_PULLEY_RATIO;
    _state.eccentricRadiusMm = DEFAULT_ECCENTRIC_RADIUS_MM;
}

void MotorControl::begin() {
    pinMode(PIN_STEP, OUTPUT);
    pinMode(PIN_DIR, OUTPUT);
    pinMode(PIN_ENABLE, OUTPUT);

    digitalWrite(PIN_STEP, LOW);
    digitalWrite(PIN_DIR, _state.direction ? HIGH : LOW);
    // A4988: ENABLE es activo en BAJO; HIGH lo mantiene deshabilitado al arrancar
    digitalWrite(PIN_ENABLE, HIGH);
    _state.enabled = false;
}

void MotorControl::setEnabled(bool enable) {
    _state.enabled = enable;
    digitalWrite(PIN_ENABLE, enable ? LOW : HIGH);
    if (!enable) {
        _state.running = false;
        _state.currentFreqHz = 0.0f;
        _state.targetFreqHz = 0.0f;
    }
}

void MotorControl::setTargetFrequency(float freqHz) {
    // TODO (Fase 2): Validar límites [0, MAX_FREQ_HZ] y habilitar driver si freqHz > 0
    if (freqHz <= 0.0f) {
        _state.targetFreqHz = 0.0f;
        return;
    }
    _state.targetFreqHz = constrain(freqHz, MIN_FREQ_HZ, MAX_FREQ_HZ);
    _state.running = true;
}

void MotorControl::stop(bool emergency) {
    _state.targetFreqHz = 0.0f;
    if (emergency) {
        _state.currentFreqHz = 0.0f;
        _state.running = false;
        setEnabled(false);
    }
    // Si no es emergencia, update() aplicará la rampa de desaceleración hasta 0 Hz
}

void MotorControl::setMechanicalParams(float pulleyRatio, float eccentricRadiusMm) {
    if (pulleyRatio > 0.0f) {
        _state.pulleyRatio = pulleyRatio;
    }
    if (eccentricRadiusMm > 0.0f) {
        _state.eccentricRadiusMm = eccentricRadiusMm;
    }
}

void MotorControl::update() {
    // TODO (Fase 2):
    // 1. Actualizar _state.currentFreqHz hacia _state.targetFreqHz usando DEFAULT_RAMP_RATE_HZ_S.
    // 2. Recalcular _stepIntervalMicros = frequencyToStepIntervalUs(_state.currentFreqHz).
    // 3. Generar pulso STEP (HIGH >= 2 us, luego LOW) cuando micros() - _lastStepMicros >= _stepIntervalMicros.
    // Nota: Evaluar uso de timer hardware (hw_timer_t) o MCPWM/RMT si se requiere menor jitter de paso.
}

MotorState MotorControl::getState() const {
    return _state;
}

float MotorControl::computeTheoreticalPgaG() const {
    // a_max = omega^2 * r = (2 * pi * f)^2 * (r_mm / 1000) / 9.80665
    const float omega = 2.0f * PI * _state.currentFreqHz;
    const float radiusM = _state.eccentricRadiusMm / 1000.0f;
    return (omega * omega * radiusM) / 9.80665f;
}

uint32_t MotorControl::frequencyToStepIntervalUs(float freqHz) const {
    if (freqHz <= 0.0f) {
        return 0;
    }
    // Pasos por segundo = freq_mesa * pulleyRatio * (96 * 16)
    const float stepsPerSec = freqHz * _state.pulleyRatio * static_cast<float>(MOTOR_STEPS_PER_REV);
    if (stepsPerSec <= 0.0f) {
        return 0;
    }
    return static_cast<uint32_t>(1000000.0f / stepsPerSec);
}

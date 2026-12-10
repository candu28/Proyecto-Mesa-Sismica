/**
 * @file motor_control.cpp
 * @brief Implementación definitiva del controlador de motor con FastAccelStepper.
 */

#include "motor_control.h"
#include <math.h>

MotorControl::MotorControl()
    : _stepper(nullptr),
      _ready(false),
      _stopping(false) {
    _state.enabled           = false;
    _state.running           = false;
    _state.direction         = true;
    _state.targetFreqHz      = 0.0f;
    _state.currentFreqHz     = 0.0f;
    _state.pulleyRatio       = DEFAULT_PULLEY_RATIO;
    _state.eccentricRadiusMm = DEFAULT_ECCENTRIC_RADIUS_MM;
}

bool MotorControl::begin() {
    _engine.init();
    _stepper = _engine.stepperConnectToPin(PIN_STEP);

    if (_stepper == nullptr) {
        // Fallback seguro: asegurar driver deshabilitado
        pinMode(PIN_ENABLE, OUTPUT);
        digitalWrite(PIN_ENABLE, HIGH);
        _ready = false;
        return false;
    }

    _stepper->setDirectionPin(PIN_DIR);
    // A4988: ENABLE activo en BAJO -> low_active_enables_stepper = true
    _stepper->setEnablePin(PIN_ENABLE, true);
    _stepper->setAutoEnable(false);
    _stepper->disableOutputs();

    _state.enabled  = false;
    _state.running  = false;
    _stopping       = false;
    _ready          = true;
    return true;
}

void MotorControl::setEnabled(bool enable) {
    if (!_ready) {
        return;
    }

    if (enable) {
        _stepper->enableOutputs();
        _state.enabled = true;
    } else {
        _stepper->forceStop();
        _stepper->disableOutputs();
        _state.enabled       = false;
        _state.running       = false;
        _state.targetFreqHz  = 0.0f;
        _state.currentFreqHz = 0.0f;
        _stopping            = false;
    }
}

void MotorControl::setTargetFrequency(float freqHz) {
    if (!_ready) {
        return;
    }

    if (freqHz <= 0.05f) {
        stop(false);
        return;
    }

    _state.targetFreqHz = constrain(freqHz, MIN_FREQ_HZ, MAX_FREQ_HZ);

    const float currentStepsPerSec = static_cast<float>(abs(_stepper->getCurrentSpeedInMilliHz(true))) / 1000.0f;
    const float targetStepsPerSec  = frequencyToStepsPerSec(_state.targetFreqHz);
    const uint32_t accelStepsS2    = computeRampAcceleration(currentStepsPerSec, targetStepsPerSec);

    _stepper->enableOutputs();
    _stepper->setAcceleration(accelStepsS2);
    _stepper->setSpeedInHz(static_cast<uint32_t>(lroundf(targetStepsPerSec)));

    if (_state.direction) {
        _stepper->runForward();
    } else {
        _stepper->runBackward();
    }
    _stepper->applySpeedAcceleration();

    _state.enabled = true;
    _state.running = true;
    _stopping      = false;
}

void MotorControl::stop(bool emergency) {
    if (!_ready) {
        return;
    }

    _state.targetFreqHz = 0.0f;

    if (emergency) {
        _stepper->forceStop();
        _stepper->disableOutputs();
        _state.currentFreqHz = 0.0f;
        _state.running       = false;
        _state.enabled       = false;
        _stopping            = false;
        return;
    }

    // Soft-Stop de 1.5 s
    if (_stepper->isRunning()) {
        const float currentStepsPerSec = static_cast<float>(abs(_stepper->getCurrentSpeedInMilliHz(true))) / 1000.0f;
        const uint32_t decelStepsS2    = computeRampAcceleration(currentStepsPerSec, 0.0f);
        _stepper->setAcceleration(decelStepsS2);
        _stepper->stopMove();
        _stopping = true;
    } else {
        _stepper->disableOutputs();
        _state.currentFreqHz = 0.0f;
        _state.running       = false;
        _state.enabled       = false;
        _stopping            = false;
    }
}

void MotorControl::setDirection(bool forward) {
    if (_state.direction == forward) {
        return;
    }
    _state.direction = forward;
    if (_ready && _state.running && _state.targetFreqHz > 0.0f) {
        setTargetFrequency(_state.targetFreqHz);
    }
}

void MotorControl::setMechanicalParams(float pulleyRatio, float eccentricRadiusMm) {
    bool ratioChanged = false;
    if (pulleyRatio > 0.0f && fabsf(pulleyRatio - _state.pulleyRatio) > 0.001f) {
        _state.pulleyRatio = pulleyRatio;
        ratioChanged = true;
    }
    if (eccentricRadiusMm > 0.0f) {
        _state.eccentricRadiusMm = eccentricRadiusMm;
    }

    // Si cambió la relación de polea mientras gira, recalcular pasos/s para mantener la frecuencia
    if (ratioChanged && _ready && _state.running && _state.targetFreqHz > 0.0f) {
        setTargetFrequency(_state.targetFreqHz);
    }
}

void MotorControl::update() {
    if (!_ready) {
        return;
    }

    const bool hwRunning = _stepper->isRunning();
    if (hwRunning) {
        const float currentStepsPerSec = static_cast<float>(abs(_stepper->getCurrentSpeedInMilliHz(true))) / 1000.0f;
        _state.currentFreqHz = stepsPerSecToFrequency(currentStepsPerSec);
        _state.running       = true;
    } else {
        _state.currentFreqHz = 0.0f;
        _state.running       = false;
        if (_stopping) {
            // Desenergizar driver A4988 al concluir Soft-Stop para evitar calentamiento
            _stepper->disableOutputs();
            _state.enabled = false;
            _stopping      = false;
        }
    }
}

MotorState MotorControl::getState() const {
    return _state;
}

bool MotorControl::isReady() const {
    return _ready;
}

float MotorControl::computeTheoreticalPgaG() const {
    // PGA = (2 * pi * f)^2 * (r_mm / 1000) / 9.80665
    const float omega   = 2.0f * PI * _state.currentFreqHz;
    const float radiusM = _state.eccentricRadiusMm / 1000.0f;
    return (omega * omega * radiusM) / GRAVITY_MS2;
}

float MotorControl::frequencyToStepsPerSec(float freqHz) const {
    if (freqHz <= 0.0f) {
        return 0.0f;
    }
    // pasosPorSeg = frecuenciaHz * PULLEY_RATIO * STEPS_PER_REV * MICROSTEPS
    return freqHz * _state.pulleyRatio * static_cast<float>(MOTOR_STEPS_PER_REV);
}

float MotorControl::stepsPerSecToFrequency(float stepsPerSec) const {
    const float denom = _state.pulleyRatio * static_cast<float>(MOTOR_STEPS_PER_REV);
    if (denom <= 0.0f || stepsPerSec <= 0.0f) {
        return 0.0f;
    }
    return stepsPerSec / denom;
}

uint32_t MotorControl::computeRampAcceleration(float fromStepsPerSec, float toStepsPerSec) const {
    const float deltaStepsPerSec = fabsf(toStepsPerSec - fromStepsPerSec);
    const float rampSeconds      = static_cast<float>(RAMP_DURATION_MS) / 1000.0f;
    const float accel            = deltaStepsPerSec / rampSeconds;
    // Mínimo 100 pasos/s² para asegurar una transición estable en FastAccelStepper
    return static_cast<uint32_t>(lroundf(fmaxf(100.0f, accel)));
}

/**
 * @file motor_control.h
 * @brief Control por temporizador hardware (FastAccelStepper) del motor STH-39H0001 + A4988.
 *
 * Características:
 *  - Generación de pulsos STEP por periférico hardware (inmune a latencias de I2C, Wi-Fi y MQTT).
 *  - Motor STH-39H0001 (96 pasos/rev) con microstepping 1/16 (1536 micropasos/rev).
 *  - Soporte de Diseño 1 (pulleyRatio = 1.0) y Diseño 2 (pulleyRatio = 2.0).
 *  - Rampas suaves Soft-Start / Soft-Stop de 1.5 s y límite mecánico seguro de 4.0 Hz.
 *
 * Librería requerida:
 *  - FastAccelStepper (https://github.com/gin66/FastAccelStepper)
 */

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>
#include <FastAccelStepper.h>
#include "config.h"

struct MotorState {
    bool  enabled;           // Driver A4988 energizado (PIN_ENABLE en LOW)
    bool  running;           // Motor en movimiento activo (o desacelerando)
    bool  direction;         // Sentido de giro (true = CW / Forward, false = CCW / Backward)
    float targetFreqHz;      // Frecuencia objetivo de oscilación de la mesa (Hz)
    float currentFreqHz;     // Frecuencia instantánea leída del temporizador hardware (Hz)
    float pulleyRatio;       // 1.0 (Diseño 1 biela 1:1) o 2.0 (Diseño 2 polea GT2 1:2)
    float eccentricRadiusMm; // Radio excéntrico configurado (8, 12 o 16 mm)
};

class MotorControl {
public:
    MotorControl();

    /**
     * @brief Inicializa FastAccelStepperEngine y conecta los pines STEP, DIR y ENABLE.
     * @return true si el canal hardware del stepper se inicializó correctamente.
     */
    bool begin();

    /**
     * @brief Habilita o deshabilita manualmente las salidas del driver A4988.
     */
    void setEnabled(bool enable);

    /**
     * @brief Define la frecuencia objetivo (0.2 - 4.0 Hz) con rampa suave de 1.5 s.
     *        Si freqHz <= 0.05 Hz ejecuta Soft-Stop.
     */
    void setTargetFrequency(float freqHz);

    /**
     * @brief Detiene el motor suavemente (Soft-Stop de 1.5 s) o de emergencia inmediata.
     * @param emergency Si es true, ejecuta forceStop() y desenergiza al instante.
     */
    void stop(bool emergency = false);

    /**
     * @brief Configura el sentido de giro del motor.
     */
    void setDirection(bool forward);

    /**
     * @brief Configura los parámetros mecánicos activos (Diseño 1/2 y radio excéntrico).
     */
    void setMechanicalParams(float pulleyRatio, float eccentricRadiusMm);

    /**
     * @brief Sincroniza el estado interno con la velocidad instantánea del temporizador hardware
     *        y desenergiza el driver al completar un Soft-Stop.
     */
    void update();

    /**
     * @brief Retorna el estado actual del motor.
     */
    MotorState getState() const;

    /**
     * @brief Indica si el periférico FastAccelStepper fue inicializado correctamente.
     */
    bool isReady() const;

    /**
     * @brief Calcula el PGA teórico (en g) para la frecuencia instantánea y radio actuales:
     *        PGA = (2 * pi * f)^2 * r / 9.80665
     */
    float computeTheoreticalPgaG() const;

private:
    FastAccelStepperEngine _engine;
    FastAccelStepper*      _stepper;
    MotorState             _state;
    bool                   _ready;
    bool                   _stopping;

    float    frequencyToStepsPerSec(float freqHz) const;
    float    stepsPerSecToFrequency(float stepsPerSec) const;
    uint32_t computeRampAcceleration(float fromStepsPerSec, float toStepsPerSec) const;
};

#endif // MOTOR_CONTROL_H

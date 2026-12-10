/**
 * @file motor_control.h
 * @brief Control no bloqueante del motor paso a paso STH-39H0001 mediante driver A4988.
 *
 * Gestiona pulsos STEP/DIR, microstepping (1/16), relación de polea (Diseño 1 y Diseño 2)
 * y rampas suaves de aceleración/frenado para evitar pérdida de pasos.
 */

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>
#include "config.h"

struct MotorState {
    bool  enabled;          // Driver energizado (PIN_ENABLE en LOW)
    bool  running;          // Motor en movimiento activo
    bool  direction;        // Sentido de giro (true = CW, false = CCW)
    float targetFreqHz;     // Frecuencia objetivo de oscilación de la mesa (Hz)
    float currentFreqHz;    // Frecuencia instantánea tras aplicar rampa (Hz)
    float pulleyRatio;      // 1.0 (biela directa 1:1) o 2.0 (polea GT2 1:2)
    float eccentricRadiusMm;// Radio excéntrico configurado (8, 12 o 16 mm)
};

class MotorControl {
public:
    MotorControl();

    /**
     * @brief Inicializa pines STEP, DIR y ENABLE en estado seguro (deshabilitado).
     */
    void begin();

    /**
     * @brief Habilita o deshabilita el driver A4988.
     */
    void setEnabled(bool enable);

    /**
     * @brief Establece la frecuencia objetivo de oscilación de la mesa (Hz).
     */
    void setTargetFrequency(float freqHz);

    /**
     * @brief Detiene el motor suavemente (rampa a 0 Hz) o de emergencia.
     * @param emergency Si es true, corta pulsos inmediatamente.
     */
    void stop(bool emergency = false);

    /**
     * @brief Configura los parámetros mecánicos activos (Diseño 1/2 y radio excéntrico).
     */
    void setMechanicalParams(float pulleyRatio, float eccentricRadiusMm);

    /**
     * @brief Actualiza la rampa de velocidad y genera pulsos STEP sin bloquear.
     * Debe llamarse frecuentemente desde loop() o mediante temporizador hardware.
     */
    void update();

    /**
     * @brief Retorna el estado actual del motor.
     */
    MotorState getState() const;

    /**
     * @brief Calcula el PGA teórico (en g) para la frecuencia y radio actuales:
     *        a_max = (2 * pi * f)^2 * r / 9.80665
     */
    float computeTheoreticalPgaG() const;

private:
    MotorState _state;
    uint32_t   _lastStepMicros;
    uint32_t   _lastRampMillis;
    uint32_t   _stepIntervalMicros;

    /**
     * @brief Convierte frecuencia de la mesa (Hz) en intervalo entre micropasos (µs).
     */
    uint32_t frequencyToStepIntervalUs(float freqHz) const;
};

#endif // MOTOR_CONTROL_H

/**
 * @file pruebas_banco_serial.ino
 * @brief Sketch de pruebas de banco locales por Monitor Serial (sin Wi-Fi ni MQTT).
 *
 * Permite validar en aislamiento el hardware físico conectado al ESP32-C3 Super Mini:
 *  - Driver A4988 (GPIO 4 STEP, GPIO 5 DIR, GPIO 6 ENABLE) y motor STH-39H0001 (1/16).
 *  - Acelerómetro MPU6050 por I2C (GPIO 8 SDA, GPIO 9 SCL, 400 kHz, ±4g, DLPF 21 Hz).
 *  - Lectura de aceleraciones triaxiales en formato CSV para Serial Plotter.
 *
 * Comandos previstos por Monitor Serial (115200 baudios):
 *   f <Hz>  -> Ajustar frecuencia objetivo (ej. "f 2.5")
 *   s       -> Detener motor suavemente
 *   e       -> Parada de emergencia (deshabilitar A4988)
 *   c       -> Calibrar offset del MPU6050 en reposo
 *   p <r>   -> Cambiar relación de polea (1 = Diseño 1 1:1, 2 = Diseño 2 1:2)
 */

#include <Arduino.h>
#include <Wire.h>

// Pines de hardware (coinciden con mesa_sismica_esp32/config.h)
#define PIN_STEP    4
#define PIN_DIR     5
#define PIN_ENABLE  6
#define PIN_I2C_SDA 8
#define PIN_I2C_SCL 9

constexpr uint32_t SERIAL_BAUD        = 115200;
constexpr uint32_t SAMPLE_INTERVAL_MS = 15; // 66.6 Hz

static uint32_t lastSampleMs = 0;

void printMenu() {
    Serial.println(F("\n=== PRUEBAS DE BANCO SERIAL — MESA SISMICA 1D ==="));
    Serial.println(F("Comandos disponibles:"));
    Serial.println(F("  f <Hz> : Fijar frecuencia de prueba (0.5 - 12.0 Hz)"));
    Serial.println(F("  s      : Detener motor"));
    Serial.println(F("  e      : Parada de emergencia"));
    Serial.println(F("  c      : Calibrar MPU6050"));
    Serial.println(F("  p <1|2>: Seleccionar Diseno 1 (1:1) o Diseno 2 (1:2)"));
}

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(200);

    pinMode(PIN_STEP, OUTPUT);
    pinMode(PIN_DIR, OUTPUT);
    pinMode(PIN_ENABLE, OUTPUT);
    digitalWrite(PIN_ENABLE, HIGH); // Deshabilitado al inicio

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);

    printMenu();
    // TODO (Fase 2): Inicializar MPU6050, verificar WHO_AM_I y ejecutar rutina de calibración inicial.
}

void loop() {
    // 1. Lectura de comandos por Monitor Serial
    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        line.trim();
        // TODO (Fase 2): Parsear comandos f/s/e/c/p y actualizar estado de prueba.
        Serial.print(F("[CMD] Recibido: "));
        Serial.println(line);
    }

    // 2. TODO (Fase 2): Generación de pulsos STEP según frecuencia configurada.

    // 3. Muestreo periódico a 66.6 Hz para visualización en Serial Plotter (ax,ay,az)
    const uint32_t nowMs = millis();
    if (nowMs - lastSampleMs >= SAMPLE_INTERVAL_MS) {
        lastSampleMs = nowMs;
        // TODO (Fase 2): Leer MPU6050 e imprimir "ax,ay,az"
    }
}

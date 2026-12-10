/**
 * @file pruebas_banco_serial.ino
 * @brief Firmware de pruebas de banco por Monitor Serial (V2 mejorada desde Wokwi V1, sin Wi-Fi).
 *
 * Correcciones físicas y mejoras incorporadas:
 *  - Motor STH-39H0001 (3.75°/paso): STEPS_PER_REV = 96, MICROSTEPS = 16.
 *  - Soporte de transmisión: PULLEY_RATIO = 1.0f (Diseño 1, 1:1) o 2.0f (Diseño 2, polea GT2 1:2).
 *  - Pines ESP32-C3 Super Mini por defecto con `#define USAR_ESP32_C3` (alternable a DevKit/Wokwi).
 *  - Rampa suave Soft-Start / Soft-Stop de 1.5 s y frecuencia máxima segura limitada a 4.0 Hz.
 *  - Bus I2C a 400 kHz, autocalibración en reposo (200 muestras) y aceleraciones en g (m/s² / 9.80665).
 *  - Muestreo a 66.6 Hz (15 ms) y comandos Serial para perfiles Richter (Micro, Leve, Moderado, Fuerte).
 *
 * Librerías requeridas (Arduino IDE / PlatformIO):
 *  - Adafruit MPU6050
 *  - Adafruit Unified Sensor
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>

// ============================================================================
// 1. CONFIGURACIÓN DE PLACA Y PINES
// ============================================================================
// Comenta la siguiente línea para compilar en ESP32 DevKit / Wokwi (V1).
#define USAR_ESP32_C3

#ifdef USAR_ESP32_C3
  #define PIN_STEP    4
  #define PIN_DIR     5
  #define PIN_ENABLE  6
  #define PIN_SDA     8
  #define PIN_SCL     9
#else
  #define PIN_STEP    18
  #define PIN_DIR     19
  #define PIN_ENABLE  23
  #define PIN_SDA     21
  #define PIN_SCL     22
#endif

// ============================================================================
// 2. PARÁMETROS DEL MOTOR, MECÁNICA Y SENSOR
// ============================================================================
constexpr int      STEPS_PER_REV          = 96;        // STH-39H0001: 3.75°/paso
constexpr int      MICROSTEPS             = 16;        // Driver A4988 en 1/16
float              PULLEY_RATIO           = 1.0f;      // 1.0f = Diseño 1 (1:1), 2.0f = Diseño 2 (GT2 1:2)

constexpr float    MIN_FREQ_HZ            = 0.2f;
constexpr float    MAX_FREQ_HZ            = 4.0f;      // Límite mecánico seguro
constexpr uint32_t RAMP_DURATION_MS       = 1500;      // Soft-Start / Soft-Stop de 1.5 s

// Perfiles de la Escala de Richter (Hz)
constexpr float    FREQ_RICHTER_MICRO     = 0.8f;
constexpr float    FREQ_RICHTER_LEVE      = 1.5f;
constexpr float    FREQ_RICHTER_MODERADO  = 2.5f;
constexpr float    FREQ_RICHTER_FUERTE    = 4.0f;

// Parámetros MPU6050
constexpr uint32_t I2C_CLOCK_HZ           = 400000;    // 400 kHz Fast Mode
constexpr uint32_t SAMPLE_INTERVAL_MS     = 15;        // 66.6 Hz
constexpr uint16_t CALIBRATION_SAMPLES    = 200;
constexpr float    GRAVITY_MS2            = 9.80665f;
constexpr float    MISALIGN_THRESHOLD_G   = 0.15f;

// ============================================================================
// 3. ESTADO GLOBAL
// ============================================================================
Adafruit_MPU6050 mpu;
bool mpuOk = false;

// Offsets de calibración en g
float bias_ax = 0.0f;
float bias_ay = 0.0f;
float bias_az = 0.0f;

// Estado del motor y rampa Soft-Start / Soft-Stop
bool  motorActivo        = false;
bool  modoPerfil         = false;
bool  modoPlotter        = false;
float frecuenciaActualHz = 0.0f;
float frecuenciaObjHz    = 0.0f;
float frecuenciaInicioHz = 0.0f;
unsigned long inicioRampaMs = 0;

// Temporizadores no bloqueantes
unsigned long ultimoPasoUs    = 0;
unsigned long pasoIntervaloUs = 5000;
unsigned long ultimaLecturaMs = 0;
unsigned long inicioPerfilMs  = 0;

String bufferSerial = "";

// ============================================================================
// 4. CONTROL DE MOTOR CON RAMPA SUAVE (1.5 s)
// ============================================================================
void recalcularIntervaloPaso(float freqHz) {
  if (freqHz <= 0.05f) {
    pasoIntervaloUs = 0;
    return;
  }
  const float pasosPorSeg = freqHz * PULLEY_RATIO * static_cast<float>(STEPS_PER_REV) * static_cast<float>(MICROSTEPS);
  if (pasosPorSeg <= 0.0f) {
    pasoIntervaloUs = 0;
    return;
  }
  pasoIntervaloUs = static_cast<unsigned long>(1000000.0f / pasosPorSeg);
}

/**
 * @brief Establece una nueva frecuencia objetivo iniciando una rampa suave de 1.5 s.
 */
void setFrecuenciaObjetivo(float hz) {
  if (hz <= 0.05f) {
    hz = 0.0f;
  } else {
    hz = constrain(hz, MIN_FREQ_HZ, MAX_FREQ_HZ);
  }

  frecuenciaInicioHz = frecuenciaActualHz;
  frecuenciaObjHz    = hz;
  inicioRampaMs      = millis();

  if (frecuenciaObjHz > 0.0f) {
    digitalWrite(PIN_ENABLE, LOW); // LOW habilita el A4988
    motorActivo = true;
  }
}

/**
 * @brief Parada de emergencia inmediata sin rampa (desenergiza A4988 al instante).
 */
void paradaEmergencia() {
  modoPerfil         = false;
  motorActivo        = false;
  frecuenciaActualHz = 0.0f;
  frecuenciaObjHz    = 0.0f;
  frecuenciaInicioHz = 0.0f;
  pasoIntervaloUs    = 0;
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_ENABLE, HIGH); // HIGH deshabilita el A4988
}

/**
 * @brief Interpola linealmente frecuenciaActualHz hacia frecuenciaObjHz en RAMP_DURATION_MS.
 */
void actualizarRampa() {
  if (!motorActivo) return;

  if (fabsf(frecuenciaActualHz - frecuenciaObjHz) < 0.001f) {
    frecuenciaActualHz = frecuenciaObjHz;
    if (frecuenciaObjHz <= 0.0f) {
      motorActivo = false;
      pasoIntervaloUs = 0;
      digitalWrite(PIN_ENABLE, HIGH); // Desenergizar tras completar Soft-Stop
    }
    return;
  }

  const unsigned long transcurridoMs = millis() - inicioRampaMs;
  float progreso = static_cast<float>(transcurridoMs) / static_cast<float>(RAMP_DURATION_MS);
  if (progreso >= 1.0f) {
    progreso = 1.0f;
  }

  frecuenciaActualHz = frecuenciaInicioHz + (frecuenciaObjHz - frecuenciaInicioHz) * progreso;
  recalcularIntervaloPaso(frecuenciaActualHz);

  if (progreso >= 1.0f && frecuenciaObjHz <= 0.0f) {
    frecuenciaActualHz = 0.0f;
    motorActivo = false;
    pasoIntervaloUs = 0;
    digitalWrite(PIN_ENABLE, HIGH);
  }
}

// ============================================================================
// 5. CALIBRACIÓN Y LECTURA DEL MPU6050
// ============================================================================
void calibrarMPU6050() {
  if (!mpuOk) {
    Serial.println(F("[WARN] No se puede calibrar: MPU6050 no detectado."));
    return;
  }

  paradaEmergencia();
  Serial.println(F("[CAL] Mantenga la mesa quieta. Calibrando MPU6050 (200 muestras)..."));

  double sumaX = 0.0;
  double sumaY = 0.0;
  double sumaZ = 0.0;

  for (uint16_t i = 0; i < CALIBRATION_SAMPLES; i++) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    sumaX += static_cast<double>(a.acceleration.x) / GRAVITY_MS2;
    sumaY += static_cast<double>(a.acceleration.y) / GRAVITY_MS2;
    sumaZ += static_cast<double>(a.acceleration.z) / GRAVITY_MS2;
    delay(5);
  }

  bias_ax = static_cast<float>(sumaX / CALIBRATION_SAMPLES);
  bias_ay = static_cast<float>(sumaY / CALIBRATION_SAMPLES);
  // En reposo horizontal az debe marcar +1.0 g (gravedad)
  bias_az = static_cast<float>(sumaZ / CALIBRATION_SAMPLES) - 1.0f;

  Serial.print(F("[CAL] Offsets (g) -> bx=")); Serial.print(bias_ax, 4);
  Serial.print(F(" by=")); Serial.print(bias_ay, 4);
  Serial.print(F(" bz=")); Serial.println(bias_az, 4);
}

// ============================================================================
// 6. PERFIL AUTOMÁTICO Y COMANDOS POR MONITOR SERIAL
// ============================================================================
void mostrarMenu() {
  Serial.println(F("\n=== PRUEBAS DE BANCO SERIAL — MESA SISMICA 1D (V2) ==="));
#ifdef USAR_ESP32_C3
  Serial.println(F("Placa activa: ESP32-C3 Super Mini (STEP=4, DIR=5, EN=6, SDA=8, SCL=9)"));
#else
  Serial.println(F("Placa activa: ESP32 DevKit / Wokwi (STEP=18, DIR=19, EN=23, SDA=21, SCL=22)"));
#endif
  Serial.print(F("Motor: 96 pasos/rev x 1/16 | PULLEY_RATIO="));
  Serial.print(PULLEY_RATIO, 1);
  Serial.println(F(" | Max=4.0 Hz | Rampa=1.5 s"));
  Serial.println(F("Comandos disponibles:"));
  Serial.println(F("  0            -> Detener motor (Soft-Stop 1.5 s)"));
  Serial.println(F("  e            -> Parada de emergencia inmediata"));
  Serial.println(F("  1 / micro    -> Perfil Richter Micro    (0.8 Hz)"));
  Serial.println(F("  2 / leve     -> Perfil Richter Leve     (1.5 Hz)"));
  Serial.println(F("  3 / moderado -> Perfil Richter Moderado (2.5 Hz)"));
  Serial.println(F("  4 / fuerte   -> Perfil Richter Fuerte   (4.0 Hz)"));
  Serial.println(F("  f <hz>       -> Frecuencia manual (0.2 - 4.0 Hz)"));
  Serial.println(F("  s            -> Perfil sismico automatico (barrido 12 s, max 4.0 Hz)"));
  Serial.println(F("  d <1|2>      -> Diseno 1 (biela 1:1) o Diseno 2 (polea GT2 1:2)"));
  Serial.println(F("  c            -> Recalibrar MPU6050 en reposo (200 muestras)"));
  Serial.println(F("  p            -> Alternar modo CSV (Serial Plotter) / legible"));
  Serial.println(F("======================================================\n"));
}

void procesarComando(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  if (cmd.length() == 0) return;

  if (cmd == "0" || cmd == "stop") {
    modoPerfil = false;
    setFrecuenciaObjetivo(0.0f);
    Serial.println(F("[OK] Soft-Stop iniciado (1.5 s)..."));
  } else if (cmd == "e") {
    paradaEmergencia();
    Serial.println(F("[EMERGENCIA] Motor deshabilitado inmediatamente."));
  } else if (cmd == "1" || cmd == "micro") {
    modoPerfil = false;
    setFrecuenciaObjetivo(FREQ_RICHTER_MICRO);
    Serial.println(F("[OK] Perfil Richter MICRO -> 0.8 Hz (rampa 1.5 s)"));
  } else if (cmd == "2" || cmd == "leve") {
    modoPerfil = false;
    setFrecuenciaObjetivo(FREQ_RICHTER_LEVE);
    Serial.println(F("[OK] Perfil Richter LEVE -> 1.5 Hz (rampa 1.5 s)"));
  } else if (cmd == "3" || cmd == "moderado") {
    modoPerfil = false;
    setFrecuenciaObjetivo(FREQ_RICHTER_MODERADO);
    Serial.println(F("[OK] Perfil Richter MODERADO -> 2.5 Hz (rampa 1.5 s)"));
  } else if (cmd == "4" || cmd == "fuerte") {
    modoPerfil = false;
    setFrecuenciaObjetivo(FREQ_RICHTER_FUERTE);
    Serial.println(F("[OK] Perfil Richter FUERTE -> 4.0 Hz (rampa 1.5 s)"));
  } else if (cmd == "s") {
    modoPerfil = true;
    inicioPerfilMs = millis();
    Serial.println(F("[OK] Iniciando perfil sismico automatico (max 4.0 Hz)..."));
  } else if (cmd == "c") {
    calibrarMPU6050();
  } else if (cmd == "p") {
    modoPlotter = !modoPlotter;
    Serial.println(modoPlotter
      ? F("[OK] Modo CSV activado: t_ms,freq_act,ax_g,ay_g,az_g")
      : F("[OK] Modo legible activado."));
  } else if (cmd.startsWith("d ")) {
    int diseno = cmd.substring(2).toInt();
    if (diseno == 1) {
      PULLEY_RATIO = 1.0f;
      Serial.println(F("[OK] Diseno 1 activo: Biela directa (PULLEY_RATIO = 1.0)"));
    } else if (diseno == 2) {
      PULLEY_RATIO = 2.0f;
      Serial.println(F("[OK] Diseno 2 activo: Polea GT2 1:2 (PULLEY_RATIO = 2.0)"));
    } else {
      Serial.println(F("[WARN] Usa 'd 1' (1:1) o 'd 2' (GT2 1:2)."));
    }
    if (motorActivo) {
      recalcularIntervaloPaso(frecuenciaActualHz);
    }
  } else if (cmd.startsWith("f ")) {
    modoPerfil = false;
    float hz = cmd.substring(2).toFloat();
    setFrecuenciaObjetivo(hz);
    Serial.print(F("[OK] Frecuencia objetivo -> "));
    Serial.print(frecuenciaObjHz, 2);
    Serial.println(F(" Hz (rampa 1.5 s)"));
  } else {
    mostrarMenu();
  }
}

void actualizarPerfilSismico() {
  if (!modoPerfil) return;

  const unsigned long t = millis() - inicioPerfilMs;
  float freqPerfil = 0.0f;

  if (t < 3000) {
    // Fase P (inicio suave): 0.8 -> 2.0 Hz
    freqPerfil = 0.8f + (1.2f * static_cast<float>(t) / 3000.0f);
  } else if (t < 7000) {
    // Fase S (pico fuerte limitado a 4.0 Hz): 2.0 -> 4.0 Hz
    freqPerfil = 2.0f + (2.0f * static_cast<float>(t - 3000) / 4000.0f);
  } else if (t < 11000) {
    // Decaimiento: 4.0 -> 0.5 Hz
    freqPerfil = 4.0f - (3.5f * static_cast<float>(t - 7000) / 4000.0f);
  } else {
    modoPerfil = false;
    setFrecuenciaObjetivo(0.0f);
    Serial.println(F("[OK] Perfil sismico finalizado (Soft-Stop)."));
    return;
  }

  // En perfil continuo actualizamos directamente sin reiniciar rampa cada ms
  frecuenciaActualHz = constrain(freqPerfil, MIN_FREQ_HZ, MAX_FREQ_HZ);
  frecuenciaObjHz    = frecuenciaActualHz;
  digitalWrite(PIN_ENABLE, LOW);
  motorActivo = true;
  recalcularIntervaloPaso(frecuenciaActualHz);
}

// ============================================================================
// 7. SETUP Y LOOP PRINCIPAL
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_ENABLE, OUTPUT);

  digitalWrite(PIN_DIR, HIGH);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_ENABLE, HIGH); // Inicia deshabilitado

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(I2C_CLOCK_HZ);    // Fast Mode 400 kHz

  if (mpu.begin()) {
    mpuOk = true;
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println(F("[OK] MPU6050 inicializado (±4g, DLPF 21 Hz, I2C 400 kHz)."));
    calibrarMPU6050();
  } else {
    Serial.println(F("[WARN] No se detecto MPU6050. Revisa conexiones SDA/SCL."));
  }

  mostrarMenu();
}

void loop() {
  // 1. Lectura no bloqueante del Monitor Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      procesarComando(bufferSerial);
      bufferSerial = "";
    } else {
      bufferSerial += c;
    }
  }

  // 2. Actualizar perfil sísmico o rampa Soft-Start / Soft-Stop
  if (modoPerfil) {
    actualizarPerfilSismico();
  } else {
    actualizarRampa();
  }

  // 3. Generación de pulsos STEP para el A4988
  if (motorActivo && pasoIntervaloUs > 0) {
    const unsigned long ahoraUs = micros();
    if (ahoraUs - ultimoPasoUs >= pasoIntervaloUs) {
      ultimoPasoUs = ahoraUs;
      digitalWrite(PIN_STEP, HIGH);
      delayMicroseconds(4); // A4988 requiere pulso mínimo de 1 µs
      digitalWrite(PIN_STEP, LOW);
    }
  }

  // 4. Muestreo del MPU6050 cada 15 ms (66.6 Hz) en unidades de g
  if (mpuOk && (millis() - ultimaLecturaMs >= SAMPLE_INTERVAL_MS)) {
    ultimaLecturaMs = millis();

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    const float ax_g = (a.acceleration.x / GRAVITY_MS2) - bias_ax;
    const float ay_g = (a.acceleration.y / GRAVITY_MS2) - bias_ay;
    const float az_g = (a.acceleration.z / GRAVITY_MS2) - bias_az;
    const bool desalineado = (fabsf(ay_g) > MISALIGN_THRESHOLD_G) || (fabsf(az_g - 1.0f) > MISALIGN_THRESHOLD_G);

    if (modoPlotter) {
      Serial.print(ultimaLecturaMs); Serial.print(',');
      Serial.print(frecuenciaActualHz, 2); Serial.print(',');
      Serial.print(ax_g, 3); Serial.print(',');
      Serial.print(ay_g, 3); Serial.print(',');
      Serial.println(az_g, 3);
    } else if (motorActivo) {
      Serial.print(F("Freq: ")); Serial.print(frecuenciaActualHz, 2);
      Serial.print(F(" / ")); Serial.print(frecuenciaObjHz, 2); Serial.print(F(" Hz | "));
      Serial.print(F("Ax: ")); Serial.print(ax_g, 3);
      Serial.print(F(" Ay: ")); Serial.print(ay_g, 3);
      Serial.print(F(" Az: ")); Serial.print(az_g, 3);
      Serial.print(F(" g"));
      if (desalineado) {
        Serial.print(F(" [ALERTA: DESALINEACION]"));
      }
      Serial.println();
    }
  }
}

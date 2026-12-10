# Documentación Técnica y Diagramas

Esta carpeta centraliza los documentos técnicos, esquemas eléctricos, planos mecánicos y reportes de pruebas de la **Mesa Sísmica Unidireccional 1D**.

## Estructura sugerida
- `diagrama_cableado/` — Esquema de conexión ESP32-C3 Super Mini + A4988 + STH-39H0001 + MPU6050.
- `mecanica/` — Planos y cálculos del **Diseño 1** (biela directa 1:1) y **Diseño 2** (polea GT2 1:2) con radios excéntricos de 8, 12 y 16 mm.
- `pruebas_red/` — Resultados comparativos de telemetría MQTT **QoS 0 vs. QoS 1** (RTT, jitter y pérdida de paquetes).
- `analisis_fft/` — Validación de PGA teórico vs. medido y ancho de banda efectivo $B_s$ al 95%.

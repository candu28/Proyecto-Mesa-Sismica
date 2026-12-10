/**
 * app.js — Esqueleto de lógica del cliente web para la Mesa Sísmica 1D.
 *
 * Responsabilidades previstas para Fases 3 y 4:
 * - Conectar vía WebSocket a `/ws/telemetry` y actualizar estado de conexión.
 * - Enviar comandos de perfiles Richter (Micro, Leve, Moderado, Fuerte) y control manual al backend.
 * - Renderizar el sismograma en vivo y el espectro FFT con Chart.js.
 * - Mostrar PGA teórico vs. medido, ancho de banda B_s (95%) y métricas de red (RTT, jitter, pérdida).
 */

const RICHTER_PROFILES = {
    micro:    { label: "Micro",    freqHz: 1.0 },
    leve:     { label: "Leve",     freqHz: 2.5 },
    moderado: { label: "Moderado", freqHz: 4.5 },
    fuerte:   { label: "Fuerte",   freqHz: 7.0 },
};

let ws = null;
let seismogramChart = null;
let fftChart = null;

/**
 * Inicializa las gráficas vacías de Chart.js.
 */
function initCharts() {
    // TODO (Fase 4): Instanciar Chart.js para #chart-seismogram y #chart-fft
    console.info("[UI] Gráficas preparadas (esqueleto Fase 1).");
}

/**
 * Establece la conexión WebSocket con el backend FastAPI.
 */
function connectWebSocket() {
    // TODO (Fase 3): Conectar a ws://<host>/ws/telemetry con reconexión automática
    console.info("[WS] Conexión WebSocket pendiente de implementación (Fase 3).");
}

/**
 * Envía un comando de control hacia `/api/command`.
 */
async function sendCommand(action, freqHz) {
    // TODO (Fase 3): Realizar fetch POST /api/command con parámetros de diseño, radio y QoS
    console.info("[CMD]", { action, freqHz });
}

/**
 * Registra los listeners básicos de la interfaz.
 */
function bindUIEvents() {
    const freqSlider = document.getElementById("freq-slider");
    const freqValue = document.getElementById("freq-value");
    const stopBtn = document.getElementById("btn-stop");

    if (freqSlider && freqValue) {
        freqSlider.addEventListener("input", (event) => {
            const hz = Number(event.target.value);
            freqValue.textContent = `${hz.toFixed(1)} Hz`;
        });
        freqSlider.addEventListener("change", (event) => {
            sendCommand("set_freq", Number(event.target.value));
        });
    }

    if (stopBtn) {
        stopBtn.addEventListener("click", () => sendCommand("stop", 0));
    }

    document.querySelectorAll("[data-profile]").forEach((btn) => {
        btn.addEventListener("click", () => {
            const key = btn.getAttribute("data-profile");
            const profile = RICHTER_PROFILES[key];
            if (profile) {
                sendCommand("start", profile.freqHz);
            }
        });
    });
}

document.addEventListener("DOMContentLoaded", () => {
    initCharts();
    bindUIEvents();
    connectWebSocket();
});

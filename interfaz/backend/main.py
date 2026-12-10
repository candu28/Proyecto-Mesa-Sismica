"""
main.py — Servidor FastAPI + WebSockets para el Dashboard de la Mesa Sísmica 1D.

Responsabilidades:
- Servir los archivos estáticos del frontend (`interfaz/frontend/`).
- Exponer endpoints REST de control y estado (`/api/health`, `/api/command`, `/api/config`).
- Gestionar conexiones WebSocket (`/ws/telemetry`) para transmitir en vivo:
  * Sismograma (aceleración triaxial en g)
  * PGA teórico vs. medido
  * Espectro FFT y ancho de banda efectivo B_s al 95%
  * Métricas de red (RTT, jitter y pérdida de paquetes)
"""

from contextlib import asynccontextmanager
from pathlib import Path
from typing import Any, Dict

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field

from fft_analyzer import FFTAnalyzer
from mqtt_bridge import MqttBridge
from network_metrics import NetworkMetricsTracker

FRONTEND_DIR = Path(__file__).resolve().parent.parent / "frontend"

# Instancias principales (se inicializarán completamente en fases posteriores)
mqtt_bridge = MqttBridge()
fft_analyzer = FFTAnalyzer(sample_rate_hz=66.6667)
net_metrics = NetworkMetricsTracker()


class CommandPayload(BaseModel):
    """Esquema de comando enviado desde el dashboard hacia `mesa/comando`."""
    action: str = Field(..., description="start | stop | emergency_stop | set_freq | calibrate | ping")
    freq_hz: float = Field(0.0, ge=0.0, le=12.0, description="Frecuencia objetivo de la mesa (Hz)")
    pulley_ratio: float = Field(1.0, description="1.0 (Diseño 1 biela 1:1) o 2.0 (Diseño 2 polea GT2 1:2)")
    eccentric_radius_mm: float = Field(12.0, description="Radio excéntrico en mm: 8, 12 o 16")
    qos: int = Field(0, ge=0, le=1, description="Nivel QoS para telemetría (0 o 1)")


@asynccontextmanager
async def lifespan(app: FastAPI):
    """Ciclo de vida del servidor FastAPI: conecta/desconecta el puente MQTT."""
    # TODO (Fase 3): Iniciar conexión con Eclipse Mosquitto en segundo plano
    mqtt_bridge.connect()
    yield
    mqtt_bridge.disconnect()


app = FastAPI(
    title="Mesa Sísmica 1D — API y Telemetría",
    version="0.1.0",
    lifespan=lifespan,
)


@app.get("/api/health")
async def health_check() -> Dict[str, Any]:
    """Verifica el estado del servidor backend y la conexión al broker MQTT."""
    return {
        "status": "ok",
        "mqtt_connected": mqtt_bridge.is_connected,
    }


@app.post("/api/command")
async def send_command(cmd: CommandPayload) -> Dict[str, Any]:
    """Publica un comando de control en el tópico MQTT `mesa/comando`."""
    # TODO (Fase 3): Registrar cmd_id en net_metrics para medir RTT y publicar vía mqtt_bridge
    return {
        "accepted": True,
        "command": cmd.model_dump(),
    }


@app.websocket("/ws/telemetry")
async def telemetry_websocket(websocket: WebSocket) -> None:
    """Canal WebSocket en tiempo real hacia el navegador del usuario."""
    await websocket.accept()
    try:
        while True:
            # TODO (Fase 3/4): Recibir comandos desde el cliente o emitir paquetes de telemetría/FFT/red
            _ = await websocket.receive_text()
    except WebSocketDisconnect:
        pass


# Montaje de archivos estáticos del frontend (cuando exista el directorio)
if FRONTEND_DIR.exists():
    app.mount("/", StaticFiles(directory=str(FRONTEND_DIR), html=True), name="frontend")

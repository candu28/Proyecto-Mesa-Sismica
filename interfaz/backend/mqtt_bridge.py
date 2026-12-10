"""
mqtt_bridge.py — Puente entre el broker local Eclipse Mosquitto y el backend FastAPI.

Tópicos administrados:
- Publicación:  `mesa/comando` (QoS 1)
- Suscripción:  `mesa/estado` (QoS 1), `mesa/telemetria` (QoS 0 o QoS 1)
"""

from typing import Any, Callable, Dict, Optional

# TODO (Fase 3): Importar y configurar paho.mqtt.client


class MqttBridge:
    """Gestiona la conexión con Mosquitto y despacha mensajes JSON a callbacks registrados."""

    def __init__(
        self,
        broker_host: str = "127.0.0.1",
        broker_port: int = 1883,
        client_id: str = "dashboard-mesa-sismica",
    ) -> None:
        self.broker_host = broker_host
        self.broker_port = broker_port
        self.client_id = client_id
        self.is_connected: bool = False

        self._on_telemetry: Optional[Callable[[Dict[str, Any]], None]] = None
        self._on_status: Optional[Callable[[Dict[str, Any]], None]] = None

    def set_callbacks(
        self,
        on_telemetry: Optional[Callable[[Dict[str, Any]], None]] = None,
        on_status: Optional[Callable[[Dict[str, Any]], None]] = None,
    ) -> None:
        """Registra callbacks para procesar mensajes de telemetría y estado."""
        self._on_telemetry = on_telemetry
        self._on_status = on_status

    def connect(self) -> None:
        """Inicia la conexión asíncrona con el broker Mosquitto."""
        # TODO (Fase 3): Configurar paho-mqtt, callbacks on_connect/on_message y loop_start()
        self.is_connected = False

    def disconnect(self) -> None:
        """Cierra limpiamente la conexión MQTT."""
        # TODO (Fase 3): Detener loop y desconectar cliente MQTT
        self.is_connected = False

    def publish_command(self, payload: Dict[str, Any], qos: int = 1) -> bool:
        """Publica un payload JSON en el tópico `mesa/comando`."""
        # TODO (Fase 3): Serializar JSON y publicar con paho-mqtt
        _ = (payload, qos)
        return False

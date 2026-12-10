"""
network_metrics.py — Seguimiento de métricas de red MQTT (RTT, jitter y pérdida de paquetes).

Diseñado para comparar el desempeño entre QoS 0 y QoS 1 sobre Wi-Fi 2.4 GHz
a una tasa nominal de publicación de 66.6 Hz (15 ms entre muestras).
"""

from dataclasses import dataclass
from typing import Dict, Optional
import time


@dataclass
class NetworkMetricsSnapshot:
    """Instantánea de métricas de red para enviar al dashboard."""
    qos_mode: int
    rtt_ms: float
    jitter_ms: float
    packet_loss_pct: float
    received_packets: int
    lost_packets: int
    throughput_hz: float


class NetworkMetricsTracker:
    """Calcula RTT comando->ACK, jitter entre arribos (RFC 3550) y pérdida por número de secuencia."""

    def __init__(self) -> None:
        self._pending_commands: Dict[int, float] = {}
        self._last_seq: Optional[int] = None
        self._last_arrival_s: Optional[float] = None
        self._received_count: int = 0
        self._lost_count: int = 0
        self._last_rtt_ms: float = 0.0
        self._jitter_ms: float = 0.0
        self._qos_mode: int = 0

    def register_command_sent(self, cmd_id: int) -> None:
        """Registra la marca de tiempo de envío de un comando para calcular RTT al recibir ACK."""
        self._pending_commands[cmd_id] = time.perf_counter()

    def register_command_ack(self, ack_cmd_id: int) -> Optional[float]:
        """Calcula el RTT (ms) cuando el ESP32 confirma un comando en `mesa/estado`."""
        sent_at = self._pending_commands.pop(ack_cmd_id, None)
        if sent_at is None:
            return None
        self._last_rtt_ms = (time.perf_counter() - sent_at) * 1000.0
        return self._last_rtt_ms

    def register_telemetry_packet(self, seq_num: int, qos: int = 0) -> None:
        """Actualiza contadores de pérdida de paquetes y jitter entre arribos."""
        # TODO (Fase 4):
        # 1. Comparar seq_num con self._last_seq para detectar saltos (paquetes perdidos).
        # 2. Calcular diferencia de tiempo entre arribos frente al periodo nominal (15 ms)
        #    y actualizar el estimador suavizado de jitter (RFC 3550).
        self._qos_mode = qos
        self._received_count += 1
        self._last_seq = seq_num
        self._last_arrival_s = time.perf_counter()

    def reset(self) -> None:
        """Reinicia los contadores (útil al cambiar entre QoS 0 y QoS 1)."""
        self._pending_commands.clear()
        self._last_seq = None
        self._last_arrival_s = None
        self._received_count = 0
        self._lost_count = 0
        self._last_rtt_ms = 0.0
        self._jitter_ms = 0.0

    def snapshot(self) -> NetworkMetricsSnapshot:
        """Retorna un resumen actual de las métricas de red."""
        total = self._received_count + self._lost_count
        loss_pct = (self._lost_count / total * 100.0) if total > 0 else 0.0
        return NetworkMetricsSnapshot(
            qos_mode=self._qos_mode,
            rtt_ms=self._last_rtt_ms,
            jitter_ms=self._jitter_ms,
            packet_loss_pct=loss_pct,
            received_packets=self._received_count,
            lost_packets=self._lost_count,
            throughput_hz=0.0,  # TODO (Fase 4): calcular tasa real de arribo (paquetes/s)
        )

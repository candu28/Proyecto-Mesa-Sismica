"""
fft_analyzer.py — Análisis espectral FFT, PGA teórico vs. medido y ancho de banda efectivo B_s (95%).

Parámetros nominales del sistema:
- Frecuencia de muestreo: fs = 66.6667 Hz (periodo de 15 ms, Nyquist ~ 33.3 Hz)
- Rango del acelerómetro MPU6050: ±4g, DLPF = 21 Hz
- Radios excéntricos soportados: 8, 12 y 16 mm
"""

from collections import deque
from dataclasses import dataclass
from typing import Deque, List
import math


@dataclass
class SpectralSummary:
    """Resumen espectral calculado sobre la ventana deslizante de aceleración."""
    frequencies_hz: List[float]
    magnitudes_g: List[float]
    dominant_freq_hz: float
    pga_measured_g: float
    pga_theoretical_g: float
    bandwidth_bs_95_hz: float


class FFTAnalyzer:
    """Procesa ventanas de aceleración (eje principal X) para obtener FFT, PGA y B_s al 95%."""

    def __init__(self, sample_rate_hz: float = 66.6667, window_size: int = 128) -> None:
        self.sample_rate_hz = sample_rate_hz
        self.window_size = window_size
        self._buffer: Deque[float] = deque(maxlen=window_size)

    def push_sample(self, ax_g: float) -> None:
        """Agrega una nueva muestra de aceleración (en g) a la ventana deslizante."""
        self._buffer.append(ax_g)

    def reset(self) -> None:
        """Limpia el buffer de muestras."""
        self._buffer.clear()

    @staticmethod
    def compute_theoretical_pga(freq_hz: float, eccentric_radius_mm: float) -> float:
        """
        Calcula el PGA teórico (en g) para movimiento armónico simple:
            PGA = (2 * pi * f)^2 * r / 9.80665
        """
        omega = 2.0 * math.pi * max(freq_hz, 0.0)
        radius_m = max(eccentric_radius_mm, 0.0) / 1000.0
        return (omega * omega * radius_m) / 9.80665

    def compute_spectrum(self, target_freq_hz: float = 0.0, eccentric_radius_mm: float = 12.0) -> SpectralSummary:
        """
        Calcula la FFT con ventana de Hann, el PGA medido y el ancho de banda efectivo B_s al 95% de energía.
        """
        # TODO (Fase 4):
        # 1. Remover componente DC (media) y aplicar ventana Hann con numpy.
        # 2. Calcular rfft y frecuencias con np.fft.rfftfreq(N, d=1/fs).
        # 3. Obtener frecuencia dominante y PGA medido = max(|ax|).
        # 4. Calcular densidad espectral de energía acumulada para determinar B_s al 95%.
        pga_theo = self.compute_theoretical_pga(target_freq_hz, eccentric_radius_mm)
        return SpectralSummary(
            frequencies_hz=[],
            magnitudes_g=[],
            dominant_freq_hz=0.0,
            pga_measured_g=0.0,
            pga_theoretical_g=pga_theo,
            bandwidth_bs_95_hz=0.0,
        )

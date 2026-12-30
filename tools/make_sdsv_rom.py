# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Crea las dos EPROM del Simmons SDS-V (charles y platillo) con sonidos calculados, sin usar ninguna grabación.

Sirven para desarrollar y probar el kit. No imitan las originales: su volcado no está publicado, y en las grabaciones
conocidas del charles solo se distingue el ruido del módulo, no el chip.

Uso:
    python tools/make_sdsv_rom.py <carpeta de salida>

Formato, el que lee Source/Engines/Sdsv.h: hihat.bin y cymbal.bin, 4096 muestras de 8 bits sin signo con el cero en 128.
El módulo las recorre de ida y vuelta sin parar, así que el chip guarda un trozo de metal vibrando, sin ataque ni caída:
los pone la envolvente del módulo. Al volver sobre sus pasos no hay costura en los extremos.
"""

import sys
from dataclasses import dataclass
from pathlib import Path

import numpy as np

CHIP_SIZE = 4096
ZERO_LEVEL = 128
PEAK_LEVEL = 120          # de los 127 pasos que hay a cada lado del cero
CLOCK_HERTZ = 40000.0     # reloj con el mando tone cerca del centro (Sdsv.h, clockLaw)
PLATE_RATIO = 1.41        # largo entre ancho de la plancha: evita que coincidan modos
PHASE_SEED = 1981


@dataclass(frozen=True)
class Plate:
    """Una plancha de metal: sus modos dan los parciales inarmónicos."""

    name: str
    base_hertz: float     # escala de los modos: cuanto menor, más parciales caben
    lowest_hertz: float
    highest_hertz: float
    tilt: float           # el nivel de cada parcial baja como 1 / f^tilt


PLATES = (
    Plate("hihat", base_hertz=190.0, lowest_hertz=3000.0, highest_hertz=16000.0, tilt=0.0),
    Plate("cymbal", base_hertz=120.0, lowest_hertz=400.0, highest_hertz=14000.0, tilt=0.4),
)


def mode_frequencies(plate):
    """Modos de una plancha rectangular delgada apoyada en sus bordes: f = base * (m^2 + (ratio * n)^2)."""
    most_modes = int(np.sqrt(plate.highest_hertz / plate.base_hertz)) + 1
    orders = np.arange(1, most_modes + 1)
    along, across = np.meshgrid(orders, orders)
    frequencies = plate.base_hertz * (along ** 2 + (PLATE_RATIO * across) ** 2)
    is_in_band = (frequencies >= plate.lowest_hertz) & (frequencies <= plate.highest_hertz)
    return np.sort(frequencies[is_in_band])


def render_chip(plate):
    """Los 4096 bytes de una EPROM."""
    generator = np.random.default_rng(PHASE_SEED)
    seconds = np.arange(CHIP_SIZE) / CLOCK_HERTZ
    signal = np.zeros(CHIP_SIZE)
    for frequency in mode_frequencies(plate):
        phase = generator.uniform(0.0, 2.0 * np.pi)
        signal += frequency ** -plate.tilt * np.sin(2.0 * np.pi * frequency * seconds + phase)
    signal *= PEAK_LEVEL / np.abs(signal).max()
    return np.round(ZERO_LEVEL + signal).astype(np.uint8).tobytes()


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 1
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    for plate in PLATES:
        path = folder / (plate.name + ".bin")
        if path.exists():
            print("%s ya existe: no se toca" % path)
            continue
        path.write_bytes(render_chip(plate))
        print("%s: %d parciales" % (path, len(mode_frequencies(plate))))
    return 0


if __name__ == "__main__":
    sys.exit(main())

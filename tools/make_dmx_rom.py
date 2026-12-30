# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Reconstruye las 15 EPROM de sonido de la Oberheim DMX a partir de grabaciones de sus sonidos.

Para probar el kit sin los volcados (MAME los identifica en dmx.cpp:1589-1618). Mismo método que tools/make_727_rom.py.
Son una APROXIMACIÓN: el contenido sale de grabaciones, no de los chips, y junto a las imágenes se escribe
RECONSTRUCTED.txt, que hace que el panel lo avise.

Uso:
    python tools/make_dmx_rom.py <sources.json> <carpeta de salida> [--check]

sources.json asocia cada sonido con su grabación (WAV):
    {"bass": "ruta.wav", "snare": ..., "hihat": <charles abierto>, "tom1": <el más grave de los tres agudos>,
     "tom2": <el más grave de los tres graves>, "rimshot": ..., "tambourine": ..., "claps": ..., "shaker": ...,
     "crash": ..., "ride": ...}
Las rutas relativas se resuelven desde la carpeta del JSON. Las grabaciones no se incluyen
en el repositorio. Las EPROM hechas con este guion para desarrollo están en development-roms/ (ver su README).

Proceso por sonido (circuito y valores: Source/Engines/Dmx.h, con sus fuentes):
    1. Se quita la caída de volumen de la tarjeta, que el motor volverá a aplicar. Como mucho MAX_DECAY_DB, para no
       subir el ruido de la grabación.
    2. Remuestreo al reloj de la tarjeta con el trimmer en el centro, que es la posición por defecto del motor.
    3. Precompensación de la retención del DAC y de los tres filtros, que la grabación ya trae. Como mucho
       MAX_FILTER_DB.
    4. Longitud exacta de la EPROM. Lo que no cabe se corta con un fundido de FADE_STEPS muestras.
    5. Pico a PEAK y codificación con la ley mu del DAC.
"""

import json
import sys
from datetime import date
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_727_rom import read_mono, resample, sha1  # noqa: E402

SUPPLY_VOLTS = 5.0
R3, R4, TRIMMER_CENTRE = 1000.0, 10000.0, 5000.0  # reloj de la tarjeta (555, U5)
R8, R9 = 2700.0, 5600.0                           # referencia del DAC: con C3, la caída del volumen
MAX_DECAY_DB = 24.0
MAX_FILTER_DB = 12.0
PEAK = 0.98
FADE_STEPS = 64
CHIP_SIZE = 4096

# Los tres Sallen-Key: ohmios de entrada, faradios de realimentación y a masa
CAPACITORS = [(10.0e-9, 4.7e-9), (10.0e-9, 0.56e-9), (47.0e-9, 0.2e-9)]
DARK_OHMS = [(6800.0, 6200.0), (9100.0, 9100.0), (5100.0, 5100.0)]
BRIGHT_OHMS = [(4700.0, 4700.0), (5600.0, 5600.0), (3300.0, 3300.0)]

# sonido: (C2 en faradios, C3 en faradios o 0, paso en que empieza la caída, muestras, filtro)
SOUNDS = {
    "bass": (3.3e-9, 3.3e-6, 64, 4096, DARK_OHMS),
    "snare": (2.2e-9, 0.0, 0, 4096, BRIGHT_OHMS),
    "hihat": (3.3e-9, 0.0, 0, 4096, BRIGHT_OHMS),  # abierto: es la variación sin caída
    "tom1": (3.3e-9, 6.8e-6, 64, 4096, DARK_OHMS),
    "tom2": (3.3e-9, 6.8e-6, 64, 4096, DARK_OHMS),
    "rimshot": (3.3e-9, 0.0, 0, 2048, BRIGHT_OHMS),
    "tambourine": (3.3e-9, 0.0, 0, 2048, BRIGHT_OHMS),
    "claps": (4.7e-9, 0.0, 0, 2048, DARK_OHMS),
    "shaker": (4.7e-9, 0.0, 0, 2048, DARK_OHMS),
    "crash": (3.3e-9, 0.0, 0, 16384, BRIGHT_OHMS),
    "ride": (3.3e-9, 0.0, 0, 16384, BRIGHT_OHMS),
}

# Contenido de cada tarjeta en el orden de sus direcciones y los chips en que se reparte, con el nombre de MAME
CARDS = [
    (("bass",), ("21kick.u7",)),
    (("snare",), ("snare6.u7",)),
    (("hihat",), ("hat1a.u7",)),
    (("tom1",), ("stom5.u7",)),
    (("tom2",), ("sfltom2.u7",)),
    (("rimshot", "tambourine"), ("stik.u7",)),
    (("claps", "shaker"), ("shake6.u7",)),
    (("crash", "ride"), ("crash1.u12", "crash2.u11", "crash3.u10", "crash4.u9",
                         "ride2a1.u8", "ride2a2.u7", "ride2a3.u6", "ride2a4.u5")),
]

HEADER = [
    "Oberheim DMX sound EPROMs: RECONSTRUCTED FROM RECORDINGS, not dumped from the chips.",
    "They follow the layout and encoding of the originals (MAME dmx.cpp) with content taken from recordings, so",
    "they are an approximation. Do not distribute them.",
]


def card_clock(capacitor):
    """Muestras por segundo con el trimmer en el centro y sin variación de tono (Dmx.h, samplePeriod)."""
    charge_ohms = R4 + TRIMMER_CENTRE
    discharge_ohms = charge_ohms * R3 / (charge_ohms + R3)
    discharge_volts = SUPPLY_VOLTS * R3 / (charge_ohms + R3)
    high = SUPPLY_VOLTS * 2 / 3
    low = high / 2
    charge = charge_ohms * capacitor * np.log((SUPPLY_VOLTS - low) / (SUPPLY_VOLTS - high))
    discharge = discharge_ohms * capacitor * np.log((high - discharge_volts) / (low - discharge_volts))
    return 1.0 / (charge + discharge)


def card_response(frequency, clock, ohms_per_stage):
    """Módulo de la respuesta de la tarjeta: retención del DAC y tres filtros."""
    response = np.abs(np.sinc(frequency / clock))
    for (first, second), (feedback, ground) in zip(ohms_per_stage, CAPACITORS):
        s = 2j * np.pi * frequency
        denominator = 1 + s * ground * (first + second) + s ** 2 * first * second * feedback * ground
        response = response / np.abs(denominator)
    return response


def decay_curve(num_steps, clock, capacitor, start):
    """Volumen de la tarjeta en cada paso, en la variación de volumen máximo."""
    if capacitor == 0:
        return np.ones(num_steps)
    elapsed = np.maximum(0, np.arange(num_steps) - start) / clock
    return np.exp(-elapsed / ((R8 + R9) * capacitor))


def from_onset(signal, rate):
    """Desde 0,5 ms antes de que la señal llegue a -40 dB de su pico."""
    onset = int(np.argmax(np.abs(signal) > 0.01 * np.abs(signal).max()))
    return signal[max(0, onset - rate // 2000):]


def undo_filters(wave, clock, ohms_per_stage):
    size = 2 * len(wave)  # con relleno, para que el final no se mezcle con el principio
    response = card_response(np.fft.rfftfreq(size, 1 / clock), clock, ohms_per_stage)
    limited = np.maximum(response, 10 ** (-MAX_FILTER_DB / 20))
    return np.fft.irfft(np.fft.rfft(wave, size) / limited, size)[:len(wave)]


def rom_wave(name, rate, signal):
    """Onda de la EPROM, de -1 a 1, al reloj de la tarjeta y con su longitud exacta."""
    clock_capacitor, decay_capacitor, decay_start, length, ohms_per_stage = SOUNDS[name]
    clock = card_clock(clock_capacitor)
    wave = resample(from_onset(signal, rate), rate, round(clock))
    wave = undo_filters(wave, clock, ohms_per_stage)[:length]
    decay = decay_curve(len(wave), clock, decay_capacitor, decay_start)
    wave = wave / np.maximum(decay, 10 ** (-MAX_DECAY_DB / 20))
    fade = min(FADE_STEPS, len(wave))
    wave[-fade:] *= np.linspace(1, 0, fade)
    wave = np.concatenate([wave, np.zeros(length - len(wave))])
    return PEAK * wave / np.abs(wave).max()


def dac_levels():
    """Salida del DAC para cada byte, de -1 a 1 (Dmx.h, dacLevel)."""
    code = np.arange(256)
    magnitude = (2.0 ** ((code >> 4) & 7) * ((code & 15) + 16.5) - 16.5) / 4015.5
    return np.where(code & 0x80, magnitude, -magnitude)


def encode(wave):
    """Byte cuya salida queda más cerca de cada muestra."""
    levels = dac_levels()
    order = np.argsort(levels, kind="stable")
    ordered = levels[order]
    above = np.clip(np.searchsorted(ordered, wave), 1, 255)
    is_lower_closer = wave - ordered[above - 1] < ordered[above] - wave
    return order[np.where(is_lower_closer, above - 1, above)].astype(np.uint8)


def write_images(target, codes):
    """Escribe los 15 ficheros y devuelve una línea por cada uno para el manifiesto."""
    lines = []
    for sounds, chips in CARDS:
        memory = np.concatenate([codes[sound] for sound in sounds])
        assert len(memory) == CHIP_SIZE * len(chips)
        for index, chip in enumerate(chips):
            image = memory[index * CHIP_SIZE:(index + 1) * CHIP_SIZE]
            (target / chip).write_bytes(bytes(image))
            lines.append(f"  {chip:12s} {sha1(image)}")
    return lines


def report(name, rate, signal, codes):
    """Cuánto sonido no cabe y el error de la codificación."""
    clock = card_clock(SOUNDS[name][0])
    wave = rom_wave(name, rate, signal)
    error = dac_levels()[codes] - wave
    ratio = 10 * np.log10(np.sum(wave ** 2) / max(np.sum(error ** 2), 1e-20))
    recorded = 1000 * len(from_onset(signal, rate)) / rate
    print(f"{name:11s} {clock:7.0f} Hz  EPROM {1000 * len(codes) / clock:5.0f} ms  grabación {recorded:5.0f} ms  "
          f"codificación {ratio:5.1f} dB")


def main(arguments):
    if len(arguments) < 3:
        print(__doc__)
        return 2
    source_list = Path(arguments[1])
    target = Path(arguments[2])
    sources = json.loads(source_list.read_text(encoding="utf-8"))
    missing = [name for name in SOUNDS if name not in sources]
    if missing:
        print(f"missing sounds in {source_list}: {', '.join(missing)}")
        return 2

    codes = {}
    origins = []
    for name in SOUNDS:
        path = (source_list.parent / sources[name]).resolve()
        rate, signal = read_mono(path)
        codes[name] = encode(rom_wave(name, rate, signal))
        origins.append(f"  {name:11s} {path.name}")
        if "--check" in arguments:
            report(name, rate, signal, codes[name])

    target.mkdir(parents=True, exist_ok=True)
    images = write_images(target, codes)
    lines = HEADER + ["", f"Generator: tools/make_dmx_rom.py (KoniSynth), {date.today().isoformat()}", "",
                      "Images (SHA-1):"] + images + ["", "Sources:"] + origins + [""]
    (target / "RECONSTRUCTED.txt").write_text("\r\n".join(lines), encoding="utf-8", newline="")
    print(f"{len(images)} imágenes en {target}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

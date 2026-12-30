# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Crea un juego de patches .PAT para el motor Gravis UltraSound, sin usar ninguna grabación ni patch de otros.

Sirve para desarrollar y probar el motor. No imita los patches de Gravis: son sonidos sencillos hechos aquí.
    - 16 timbres melódicos, uno por familia de General MIDI, calculados sumando armónicos. Todos los parciales dan un
      número entero de vueltas en la muestra, así que el bucle no tiene costura.
    - La percusión, tocada por la TR-808 que emula KoniSynth (KoniBench y el VST3 compilados).

Uso:
    python tools/make_gus_patches.py <KoniBench> <KoniSynth.vst3> <carpeta de salida>

Formato .PAT: PATCH.H del GUS SDK 2.01, el mismo que lee Source/Engines/Gus.h: cabecera de 129 bytes, instrumento de
63, capa de 47 y muestra de 96, seguida de los datos (16 bits con signo, mono).
"""

import math
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_727_rom as base  # noqa: E402

SAMPLE_RATE = 44100
ROOT_CYCLES = 88           # vueltas de la fundamental en la muestra: 220,5 Hz
WAVE_LENGTH = 17600        # muestras: 200 por periodo de la fundamental
ROOT_FREQUENCY = ROOT_CYCLES * SAMPLE_RATE / WAVE_LENGTH
PEAK = 0.9                 # del fondo de escala
FAMILY_SIZE = 8            # programas de cada familia de General MIDI

# Bits del byte de modos de la muestra (PATCH.H)
MODE_16_BIT = 0x01
MODE_LOOP = 0x04
MODE_SUSTAIN = 0x20
MODE_ENVELOPE = 0x40

SEMITONE_PER_KEY = 1024    # escala por tecla normal
FIXED_PITCH = 0            # la percusión suena igual en cualquier tecla
MIDDLE_KEY = 60
SEED = "--prop=randomSeed=5EED"  # la misma percusión en cada ejecución


@dataclass(frozen=True)
class Timbre:
    name: str
    harmonics: tuple       # nivel de cada armónico, desde la fundamental
    attack: float          # segundos
    decay: float           # segundos que tarda en caer 60 dB; 0 si la nota se sostiene
    release: float         # segundos que tarda en caer 60 dB al soltar
    spread: int = 0        # separación de dos copias desafinadas, en vueltas por muestra (1 = 2,5 Hz)


def falling(slope, count, step=1):
    """Armónicos que bajan como 1 / n^slope. step 2: solo los impares."""
    return tuple(1.0 / n ** slope if (n - 1) % step == 0 else 0.0 for n in range(1, count + 1))


FAMILIES = (
    Timbre("piano", falling(1.4, 16), 0.002, 5.0, 0.3),
    Timbre("bells", (1.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.25), 0.002, 3.0, 1.0),
    Timbre("organ", (1.0, 0.8, 0.6, 0.5, 0.0, 0.3, 0.0, 0.4), 0.005, 0.0, 0.05),
    Timbre("guitar", falling(1.1, 18), 0.002, 3.0, 0.2),
    Timbre("bass", falling(1.6, 10), 0.003, 2.5, 0.1),
    Timbre("strings", falling(1.2, 16), 0.08, 0.0, 0.4, spread=1),
    Timbre("ensemble", falling(1.3, 14), 0.12, 0.0, 0.6, spread=2),
    Timbre("brass", falling(0.8, 14), 0.03, 0.0, 0.15),
    Timbre("reed", falling(0.9, 15, step=2), 0.02, 0.0, 0.1),
    Timbre("pipe", (1.0, 0.15, 0.08, 0.02), 0.04, 0.0, 0.15),
    Timbre("lead", falling(1.0, 20), 0.003, 0.0, 0.1),
    Timbre("pad", falling(1.7, 12), 0.4, 0.0, 1.5, spread=1),
    Timbre("effects", (1.0, 0.0, 0.6, 0.0, 0.0, 0.4, 0.0, 0.0, 0.3), 0.2, 0.0, 1.0, spread=2),
    Timbre("ethnic", falling(0.7, 16), 0.002, 1.8, 0.2),
    Timbre("percussive", (1.0, 0.0, 0.3, 0.0, 0.0, 0.1), 0.002, 0.8, 0.2),
    Timbre("sound_effects", falling(0.3, 20, step=2), 0.05, 0.0, 0.3, spread=4),
)

# Tecla de General MIDI y tecla de la TR-808 de KoniSynth que la toca. Las que la 808 no tiene usan el sonido más
# parecido
DRUM_KEYS = {
    35: 36, 36: 36, 37: 37, 38: 38, 39: 39, 40: 38, 41: 41, 42: 42, 43: 41, 44: 42, 45: 45, 46: 46, 47: 45, 48: 48,
    49: 49, 50: 48, 51: 49, 52: 49, 53: 56, 54: 70, 55: 49, 56: 56, 57: 49, 58: 39, 59: 49, 60: 62, 61: 63, 62: 62,
    63: 63, 64: 64, 65: 48, 66: 41, 67: 56, 68: 56, 69: 70, 70: 70, 75: 75, 76: 75, 77: 75, 80: 56, 81: 56,
}


def rate_byte(units, seconds):
    """Byte de velocidad del GF1 para mover el volumen units pasos (de 4096, 256 por cada 6 dB) en seconds.

    Los bits 7..6 eligen cada cuántas muestras avanza (1, 8, 64 o 512) y los bits 5..0, cuántos pasos."""
    largest_step = 63
    for divider in range(4):
        updates = seconds * SAMPLE_RATE / 8 ** divider
        step = units / updates
        if step <= largest_step and (step >= 8 or divider == 3):
            return divider << 6 | max(1, round(step))
    return largest_step


def envelope_of(timbre):
    """(velocidades, niveles) de los seis puntos: subida, meseta, sostenido y tres de caída. 16 niveles cada 6 dB."""
    full, near_full, silent = 250, 248, 8
    whole_range = 4096
    sixty_db = 2560
    attack = rate_byte(whole_range, timbre.attack)
    release = rate_byte(sixty_db, timbre.release)
    if timbre.decay == 0:
        rates = [attack, 63, 63, release, release, release]
        levels = [full, near_full, near_full, silent, silent, silent]
        return bytes(rates), bytes(levels)
    decay = rate_byte(sixty_db, timbre.decay)
    rates = [attack, 63, decay, release, release, release]
    levels = [full, near_full, silent, silent, silent, silent]
    return bytes(rates), bytes(levels)


def wave_of(timbre):
    """Una muestra que empalma consigo misma: cada parcial da un número entero de vueltas."""
    phase = 2 * np.pi * np.arange(WAVE_LENGTH) / WAVE_LENGTH
    wave = np.zeros(WAVE_LENGTH)
    for number, level in enumerate(timbre.harmonics, 1):
        for offset in {-timbre.spread, timbre.spread}:
            cycles = number * ROOT_CYCLES + offset
            spread_phase = number * number  # fases repartidas: menos pico para el mismo nivel
            wave += level * np.sin(cycles * phase + spread_phase)
    return wave / np.abs(wave).max()


def patch_file(name, wave, modes, root_frequency, scale_factor, rates, levels):
    """Los bytes de un .PAT de una sola muestra, de extremo a extremo del teclado."""
    data = np.round(PEAK * 32767 * wave).astype("<i2").tobytes()
    label = name.encode("ascii")
    header = b"GF1PATCH110\x00" + b"ID#000002\x00" + b"KoniSynth development patch".ljust(60, b"\x00")
    header += bytes([1, 14, 0]) + struct.pack("<HHI", 1, 127, len(data)) + bytes(36)
    instrument = struct.pack("<H", 0) + label[:15].ljust(16, b"\x00") + struct.pack("<i", 96 + len(data))
    instrument += bytes([1]) + bytes(40)
    layer = bytes([0, 0]) + struct.pack("<i", 96 + len(data)) + bytes([1]) + bytes(40)

    lowest, highest = 8000, 12600000  # milésimas de Hz: todas las teclas
    loop_end = len(data) if modes & MODE_LOOP else 0
    middle_balance = 7
    no_modulation = bytes(6)
    sample = label[:7].ljust(7, b"\x00") + bytes([0])
    sample += struct.pack("<iiiH", len(data), 0, loop_end, SAMPLE_RATE)
    sample += struct.pack("<iii", lowest, highest, round(1000 * root_frequency))
    sample += struct.pack("<h", 0) + bytes([middle_balance]) + rates + levels + no_modulation + bytes([modes])
    sample += struct.pack("<hH", MIDDLE_KEY, scale_factor) + bytes(36)
    assert (len(header), len(instrument), len(layer), len(sample)) == (129, 63, 47, 96)
    return header + instrument + layer + sample + data


def melodic_patch(timbre):
    rates, levels = envelope_of(timbre)
    modes = MODE_16_BIT | MODE_LOOP | MODE_ENVELOPE
    if timbre.decay == 0:
        modes |= MODE_SUSTAIN
    return patch_file(timbre.name, wave_of(timbre), modes, ROOT_FREQUENCY, SEMITONE_PER_KEY, rates, levels)


def drum_hit(bench, plugin, key):
    """Un golpe de la TR-808 de KoniSynth, recortado cuando cae 60 dB."""
    longest = 1.5
    with tempfile.TemporaryDirectory() as folder:
        output = Path(folder) / "hit.wav"
        command = [bench, plugin, "render", str(output), str(longest), "--rate=%d" % SAMPLE_RATE,
                   "Engine=Drum Machine", "--param=drumModel=3", "--param=drumPattern=0", SEED,
                   "%d:0:0.05:90" % key]
        subprocess.run(command, check=True, capture_output=True)
        sample_rate, wave = base.read_mono(output)
    assert sample_rate == SAMPLE_RATE
    peak = np.abs(wave).max()
    if peak == 0:
        raise RuntimeError("the TR-808 has no sound on key %d" % key)
    end = np.flatnonzero(np.abs(wave) > 0.001 * peak)[-1] + 1
    fade = min(end, 200)  # muestras: 4,5 ms
    hit = wave[:end] / peak
    hit[-fade:] *= np.linspace(1, 0, fade)
    return hit


def drum_patch(name, hit):
    middle_frequency = 440.0 * math.exp2((MIDDLE_KEY - 69) / 12)  # con el tono fijo, el que suena a velocidad normal
    unused = bytes(6)
    return patch_file(name, hit, MODE_16_BIT, middle_frequency, FIXED_PITCH, unused, unused)


def configuration():
    lines = ["# KoniSynth development patches, written by tools/make_gus_patches.py", "bank 0"]
    for program in range(128):
        lines.append("%d %s.pat" % (program, FAMILIES[program // FAMILY_SIZE].name))
    lines.append("drumset 0")
    for key, source in DRUM_KEYS.items():
        lines.append("%d drum%d.pat" % (key, source))
    return "\n".join(lines) + "\n"


def main(arguments):
    if len(arguments) != 4:
        print(__doc__)
        return 2
    bench, plugin = arguments[1], arguments[2]
    output = Path(arguments[3])
    output.mkdir(parents=True, exist_ok=True)
    total = 0
    for timbre in FAMILIES:
        total += (output / (timbre.name + ".pat")).write_bytes(melodic_patch(timbre))
    for key in sorted(set(DRUM_KEYS.values())):
        name = "drum%d" % key
        total += (output / (name + ".pat")).write_bytes(drum_patch(name, drum_hit(bench, plugin, key)))
    (output / "timidity.cfg").write_text(configuration(), encoding="ascii", newline="\n")
    print("%d patches, %.0f KiB" % (len(FAMILIES) + len(set(DRUM_KEYS.values())), total / 1024))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

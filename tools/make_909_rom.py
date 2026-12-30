# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Reconstruye las 3 ROM de sonido de la Roland TR-909 (charles, crash y ride) a partir de grabaciones del aparato.

Para quien no tenga los volcados. Son una APROXIMACIÓN: el contenido sale de grabaciones, no de los chips. Junto a las
imágenes se escribe RECONSTRUCTED.txt, que lo declara.

Uso:
    python tools/make_909_rom.py <sources.json> <carpeta de salida> [--check]

sources.json: {"open_hat": "ruta.wav", "closed_hat": ..., "crash": ..., "ride": ...}. Las rutas relativas se
resuelven desde la carpeta del JSON. Posición de los mandos en las grabaciones (SOUNDS lleva la envolvente y el reloj
que les corresponden): el abierto, con OH DECAY al máximo; el cerrado, con CH DECAY al máximo y OH DECAY al mínimo,
porque los dos mandos cargan el mismo condensador; los platos, con TUNE al mínimo. Admite
"credits": líneas con la autoría y las condiciones de las grabaciones, que pasan tal cual a RECONSTRUCTED.txt.

Distribución (User/Drum Machine/TR-909/HARDWARE.md §1; Source/Engines/DrumMachine.h, Tr909):
    c43 (IC69): charles abierto en 0x0000-0x5FFF y cerrado en 0x6000-0x7FFF, a 31,57 kHz
    c42 (IC62): crash, 32 768 muestras; su reloj depende de TUNE
    c44 (IC54): ride, igual
El motor reconoce cada imagen por su tamaño (32 KiB) y por llevar c42, c43 o c44 en el nombre.

Codificación: 6 bits en los bits 7..2, binario desplazado (32 es el cero). La salida del aparato está invertida
respecto a la ROM (medido: HARDWARE.md §1.4).

Proceso por sonido:
    1. Se quita la envolvente del aparato, porque la ROM guarda la onda antes del VCA y el motor volverá a aplicarla. La
       ganancia se limita (MAX_GAIN_DB de make_727_rom.py) para no levantar el ruido de fondo [E].
    2. Remuestreo al reloj de la voz y compensación de la retención del DAC, que la grabación ya trae. El paso bajo de
       26,8 kHz no se compensa: a 15,8 kHz, la frecuencia más alta que cabe en la ROM, quita menos de 0,1 dB [C].
    3. Pico a 0,98 de fondo de escala [E], relleno con ceros hasta su longitud y redondeo sin dither [E].

--check reproduce las ROM con el mismo modelo y las compara con las grabaciones: error en dB y tiempo de caída a -20 dB.
"""

import json
import sys
from dataclasses import dataclass
from datetime import date
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_727_rom as base  # noqa: E402

ROM_SIZE = 32768
ZERO_CODE = 32             # código de 6 bits del cero
LARGEST_CODE = 31          # el mayor desplazamiento que cabe a los dos lados del cero
STEP_LENGTH = 512          # muestras de cada escalón de la envolvente de los platos
LAST_STEP = 63
HAT_CLOCK = 31570.0        # Hz, fijo
HAT_HOLD = 0.002           # segundos a ganancia máxima, lo que dura el disparo
GENERATOR = "tools/make_909_rom.py"


@dataclass(frozen=True)
class HatEnvelope:
    """Ganancia máxima durante el disparo y luego exponencial. tau: segundos, medidos en las tomas."""
    tau: float

    def gain(self, index, clock):
        time = index / clock
        return np.where(time < HAT_HOLD, 1.0, np.exp(-(time - HAT_HOLD) / self.tau))


@dataclass(frozen=True)
class CymbalEnvelope:
    """64 escalones que salen de la dirección de la ROM, con la forma medida de cada plato."""
    gamma: float

    def gain(self, index, clock):
        step = np.minimum(LAST_STEP, index // STEP_LENGTH)
        return ((LAST_STEP - step) / LAST_STEP) ** self.gamma


@dataclass(frozen=True)
class Sound:
    clock: float           # Hz, el de la toma grabada
    length: int            # muestras en la ROM
    leading_zeros: int     # muestras a cero antes del ataque
    envelope: object


SOUNDS = {
    "open_hat": Sound(HAT_CLOCK, 0x6000, 0, HatEnvelope(0.183)),
    "closed_hat": Sound(HAT_CLOCK, 0x2000, 65, HatEnvelope(0.044)),
    "crash": Sound(27410.0, ROM_SIZE, 0, CymbalEnvelope(1.055)),
    "ride": Sound(26710.0, ROM_SIZE, 0, CymbalEnvelope(0.93)),
}
IMAGES = {
    "tr909_reconstructed_c43.bin": ("open_hat", "closed_hat"),
    "tr909_reconstructed_c42.bin": ("crash",),
    "tr909_reconstructed_c44.bin": ("ride",),
}


def from_attack(signal, sample_rate):
    """La grabación desde medio milisegundo antes de su primer instante a -40 dB del pico."""
    is_loud = np.abs(signal) > 0.01 * np.abs(signal).max()
    attack = int(np.argmax(is_loud))
    margin = int(0.0005 * sample_rate)
    return signal[max(0, attack - margin):]


def hold_response(num_points, clock):
    """Lo que atenúa la retención del DAC en cada frecuencia de una rfft de num_points."""
    frequency = np.fft.rfftfreq(num_points, 1.0 / clock)
    return np.sinc(frequency / clock)


def compensate_hold(signal, clock):
    num_points = 2 * len(signal)  # relleno, para que el final no dé la vuelta al principio
    spectrum = np.fft.rfft(signal, num_points) / hold_response(num_points, clock)
    return np.fft.irfft(spectrum, num_points)[:len(signal)]


def rom_wave(sound, signal, sample_rate):
    """Onda de la ROM, de -1 a 1, a su reloj y con su longitud exacta."""
    recorded = base.resample(from_attack(signal, sample_rate), sample_rate, int(sound.clock))
    recorded = recorded[:sound.length - sound.leading_zeros]
    index = np.arange(len(recorded)) + sound.leading_zeros
    lowest_gain = 10 ** (-base.MAX_GAIN_DB / 20)
    gain = np.maximum(sound.envelope.gain(index, sound.clock), lowest_gain)
    flat = compensate_hold(recorded / gain, sound.clock)
    wave = np.zeros(sound.length)
    wave[index] = -flat * base.PEAK / np.abs(flat).max()
    return wave


def encode(wave):
    code = ZERO_CODE + np.round(LARGEST_CODE * wave)
    return code.astype(np.uint8) << 2


def decode(image):
    return ((image >> 2).astype(np.float64) - ZERO_CODE) / LARGEST_CODE


def played(sound, image, sample_rate):
    """Lo que daría el aparato con esa ROM, sin las imágenes de la retención: se compara el contenido."""
    index = np.arange(sound.length)
    wave = -decode(image) * sound.envelope.gain(index, sound.clock)
    num_points = 2 * len(wave)
    held = np.fft.irfft(np.fft.rfft(wave, num_points) * hold_response(num_points, sound.clock), num_points)
    return base.resample(held[sound.leading_zeros:len(wave)], int(sound.clock), sample_rate)


def compare(sound, image, signal, sample_rate):
    """(relación señal / error en dB, caída a -20 dB de la grabación, la de la ROM), tiempos en segundos."""
    reference = from_attack(signal, sample_rate)
    clock = int(sound.clock)
    reference = base.resample(base.resample(reference, sample_rate, clock), clock, sample_rate)  # la misma banda
    rebuilt = played(sound, image, sample_rate)
    length = min(len(reference), len(rebuilt))
    reference = reference[:length]
    rebuilt = rebuilt[:length]
    level = np.dot(rebuilt, reference) / np.dot(rebuilt, rebuilt)
    error = reference - level * rebuilt
    ratio = 10 * np.log10(np.dot(reference, reference) / np.dot(error, error))
    return ratio, base.t20(reference, sample_rate), base.t20(rebuilt, sample_rate)


def description(images, sources, credits):
    lines = [
        "TR-909 sound ROMs: RECONSTRUCTED FROM RECORDINGS, not dumped from the chips.",
        "Hi-hat (c43), crash (c42) and ride (c44) images with the layout and encoding of the originals and content",
        "taken from recordings of a real unit, so they are an approximation.",
        "For KoniSynth development and testing only.",
        "",
        "Generator: %s (KoniSynth), %s" % (GENERATOR, date.today().isoformat()),
        "",
        "Images (SHA-1):",
    ]
    for name, image in images.items():
        lines.append("  %s  %s" % (name, base.sha1(image)))
    lines += ["", "Sources (file, sample rate, length, SHA-1):"]
    for name, (path, sample_rate, signal) in sources.items():
        seconds = len(signal) / sample_rate
        digest = base.sha1(path.read_bytes())
        lines.append("  %-10s %s  %d Hz  %.3f s  %s" % (name, path.name, sample_rate, seconds, digest))
    if credits:
        lines += ["", "Recordings:"]
        lines += ["  " + line if line else "" for line in credits]
    lines += [
        "",
        "Method: see the docstring of %s (envelope removed, polyphase resampling to the voice" % GENERATOR,
        "clock, DAC hold compensated, peak 0.98, rounding without dither).",
        "",
    ]
    return "\r\n".join(lines)


def main(arguments):
    if len(arguments) < 3:
        print(__doc__)
        return 2
    list_path = Path(arguments[1])
    output = Path(arguments[2])
    paths = json.loads(list_path.read_text(encoding="utf-8"))
    missing = [name for name in SOUNDS if name not in paths]
    if missing:
        print("missing sounds in %s: %s" % (list_path, ", ".join(missing)))
        return 2

    sources = {}
    encoded = {}
    for name, sound in SOUNDS.items():
        path = (list_path.parent / paths[name]).resolve()
        sample_rate, signal = base.read_mono(path)
        sources[name] = (path, sample_rate, signal)
        encoded[name] = encode(rom_wave(sound, signal, sample_rate))

    output.mkdir(parents=True, exist_ok=True)
    images = {}
    for file_name, names in IMAGES.items():
        image = np.concatenate([encoded[name] for name in names])
        assert len(image) == ROM_SIZE
        (output / file_name).write_bytes(bytes(image))
        images[file_name] = image
        print("%s  %s" % (file_name, base.sha1(image)))
    text = description(images, sources, paths.get("credits", []))
    (output / "RECONSTRUCTED.txt").write_text(text, encoding="utf-8", newline="")

    if "--check" in arguments[3:]:
        print("\n%-12s %8s %14s %10s" % ("sound", "SNR dB", "t-20 recording", "t-20 ROM"))
        for name, sound in SOUNDS.items():
            _, sample_rate, signal = sources[name]
            ratio, recorded_fall, rom_fall = compare(sound, encoded[name], signal, sample_rate)
            print("%-12s %8.1f %11.0f ms %7.0f ms" % (name, ratio, recorded_fall * 1000, rom_fall * 1000))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

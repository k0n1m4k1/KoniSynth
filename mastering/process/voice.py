# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Saca de una canción la voz principal, sola y limpia. En orden:
#
#   1. separa la voz de la música (separate).
#   2. se queda con el centro del estéreo: los coros, las voces dobladas y el eco ancho suelen ir a los lados.
#   3. quita el eco con WPE (Nakatani et al. 2010): predice la cola a partir de lo que ya ha sonado y la resta.
#   4. baja el ruido (restore denoise), que se lleva también el eco que queda en las pausas.
#
# Los valores por defecto dan la voz más seca y son los elegidos de oído. Su precio, medido en una canción pop con
# coros: cortes de 40 ms o más en 64 de 254 palabras. Con --centre soft y --noise 6 fueron 24, pero se oían más el eco y los
# coros (-21 dB en el estribillo, frente a -55 dB).
#
# Los coros que van en el centro no se pueden quitar así. La salida es la misma en los dos canales.
#
# Uso: python mastering voice cancion.wav voz.wav [--centre strict|soft|off] [--noise 25] [--no-dereverb]
#      python mastering voice acapela.wav voz.wav --isolated   (ya es una voz sola: no separa)
import argparse

import numpy as np

from ..core.audio import read, trim, write
from ..core.files import require_new_file

# ---------- centro del estéreo ----------

CENTRE_WINDOW = 4096
CENTRE_SMOOTHING = (3, 5)  # bandas y tramas: sin suavizar, la máscara gorgotea
# Parecido entre canales (1, iguales) por debajo del cual se quita y por encima del cual pasa entero, y atenuación (dB)
CENTRE_LIMITS = {"strict": (0.6, 0.95, -30.0), "soft": (0.3, 0.8, -12.0)}


def keep_centre(audio, fs, strength="strict"):
    """Atenúa lo que es distinto en los dos canales. Devuelve la mezcla de ambos, repetida."""
    from scipy.ndimage import uniform_filter
    from scipy.signal import istft, stft

    different, same, lowest_db = CENTRE_LIMITS[strength]
    shape = dict(nperseg=CENTRE_WINDOW, noverlap=CENTRE_WINDOW * 3 // 4)
    _, _, (left, right) = stft(audio.T, fs, **shape)
    shared = uniform_filter((left * right.conj()).real, CENTRE_SMOOTHING)
    power = uniform_filter((np.abs(left) ** 2 + np.abs(right) ** 2) / 2, CENTRE_SMOOTHING)
    likeness = shared / (power + 1e-12)
    gain = np.clip((likeness - different) / (same - different), 10 ** (lowest_db / 20), 1)
    _, centre = istft((left + right) / 2 * gain, fs, **shape)
    return np.repeat(centre[: len(audio), None], 2, axis=1)


# ---------- eco ----------

WPE_WINDOW = 2048
WPE_HOP = 512
WPE_DELAY = 3  # tramas (35 ms) que no se tocan: el sonido directo
WPE_TAPS = 20  # tramas de cola que se predicen (0,23 s)
WPE_ITERATIONS = 3
WPE_SEGMENT = 1300  # tramas (15 s): el filtro se recalcula para seguir los cambios de la canción
WPE_OVERLAP = 100


def _past_frames(spectrum):
    """(canales, bandas, tramas) a (bandas, canales x WPE_TAPS, tramas): lo que ya había sonado en cada trama."""
    channels, bins, frames = spectrum.shape
    past = np.zeros((bins, channels * WPE_TAPS, frames), complex)
    for tap in range(WPE_TAPS):
        delay = min(frames, WPE_DELAY + tap)
        rows = slice(tap * channels, (tap + 1) * channels)
        past[:, rows, delay:] = spectrum[:, :, : frames - delay].transpose(1, 0, 2)
    return past


def _remove_tail(spectrum):
    """WPE en un tramo (canales, bandas, tramas)."""
    heard = spectrum.transpose(1, 0, 2)
    past = _past_frames(spectrum)
    floor = 1e-6 * (np.abs(heard) ** 2).mean((1, 2), keepdims=True) + 1e-14
    clean = heard
    for _ in range(WPE_ITERATIONS):
        # las tramas fuertes pesan menos: son sonido directo y no cola
        power = np.maximum((np.abs(clean) ** 2).mean(1, keepdims=True), floor)
        weighted = past / power
        correlation = weighted @ past.conj().transpose(0, 2, 1)
        size = correlation.shape[1]
        loading = 1e-6 * np.trace(correlation, axis1=1, axis2=2).real / size + 1e-12
        correlation += loading[:, None, None] * np.eye(size)
        filters = np.linalg.solve(correlation, weighted @ heard.conj().transpose(0, 2, 1))
        clean = heard - filters.conj().transpose(0, 2, 1) @ past
    return clean.transpose(1, 0, 2)


def dereverb(audio, fs):
    """Quita la cola del eco, sin tocar el sonido directo."""
    from scipy.signal import istft, stft

    is_dual_mono = np.array_equal(audio[:, 0], audio[:, 1])
    channels = audio[:, :1] if is_dual_mono else audio
    shape = dict(nperseg=WPE_WINDOW, noverlap=WPE_WINDOW - WPE_HOP)
    _, _, spectrum = stft(channels.T, fs, **shape)
    frames = spectrum.shape[2]
    clean, weights = np.zeros_like(spectrum), np.zeros(frames)
    for start in range(0, frames, WPE_SEGMENT - WPE_OVERLAP):
        part = slice(start, min(frames, start + WPE_SEGMENT))
        size = part.stop - part.start
        to_edge = np.minimum(np.arange(1, size + 1), np.arange(size, 0, -1))
        ramp = np.minimum(1, to_edge / WPE_OVERLAP)
        clean[:, :, part] += _remove_tail(spectrum[:, :, part]) * ramp
        weights[part] += ramp
    _, signal = istft(clean / weights, fs, **shape)
    signal = signal[:, : len(audio)].T
    return np.repeat(signal, 2, axis=1) if is_dual_mono else signal


# ---------- cadena completa ----------


def clean_voice(audio, fs, isolated=False, centre="strict", reverb=True, noise_db=25.0, device="auto"):
    """Devuelve (voz, frecuencia de muestreo). isolated: audio ya es una voz sola. centre: strict, soft u off. reverb:
    quitar el eco. noise_db: reducción máxima del ruido, 0 para no tocarlo."""
    if not isolated:
        from .separate import separate

        audio = separate(audio, fs, device)["vocals"]
    if centre != "off":
        audio = keep_centre(audio, fs, centre)
    if reverb:
        audio = dereverb(audio, fs)
    if noise_db > 0:
        from .restore import denoiser

        audio, fs = denoiser()(audio, fs, noise_db)
    return audio, fs


def main():
    parser = argparse.ArgumentParser(
        prog="mastering voice", description="Lead vocal of a song, without music, backing vocals, reverb or noise"
    )
    parser.add_argument("src")
    parser.add_argument("dst")
    parser.add_argument("--isolated", action="store_true", help="the source is already a voice alone")
    parser.add_argument(
        "--centre",
        choices=[*CENTRE_LIMITS, "off"],
        default="strict",
        help="how much of the sides to remove (backing vocals, doubles)",
    )
    parser.add_argument("--no-dereverb", action="store_true", help="keep the reverb")
    parser.add_argument("--noise", type=float, default=25.0, help="maximum noise reduction in dB, 0 for none")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--device", default="auto", help="separation: auto, CPU, GPU")
    options = parser.parse_args()

    require_new_file(options.dst)
    audio, sample_rate = read(options.src)
    audio = trim(audio, sample_rate, options.start, options.end)
    voice, sample_rate = clean_voice(
        audio, sample_rate, options.isolated, options.centre, not options.no_dereverb, options.noise, options.device
    )
    gain = min(1, 0.99 / (np.abs(voice).max() + 1e-12))
    write(options.dst, voice * gain, sample_rate)
    lowered = f" ({20 * np.log10(gain):.1f} dB para no recortar)" if gain < 1 else ""
    print(f"{options.dst}: {len(voice) / sample_rate:.1f} s{lowered}")

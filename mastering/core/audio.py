# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Entrada/salida de audio y medidas de sonoridad comunes a las herramientas de mastering/.
#
# Sonoridad según ITU-R BS.1770-4 (ponderación K, puerta absoluta -70 LUFS y relativa -10 LU). Rango de sonoridad según
# EBU Tech 3342 (ventanas de 3 s cada 1 s, puertas -70 LUFS y -20 LU, percentiles 10 y 95). Pico real con sobremuestreo
# 4x.
#
# En todo el paquete el audio es un array (muestras, 2) con valores de -1 a 1.
import subprocess
import wave
from math import gcd

import numpy as np

from . import paths

LOUDNESS_RATE = 48000  # frecuencia (Hz) para la que BS.1770-4 da los coeficientes del filtro K
OVERSAMPLE_BLOCK = 1 << 18  # muestras por bloque al sobremuestrear, para acotar la memoria


# ---------- entrada y salida ----------


def _decode_pcm(raw, sample_width):
    """Bytes de PCM entero con signo a float32 entre -1 y 1."""
    if sample_width == 2:
        return raw.view("<i2").astype("f4") / 2**15
    if sample_width == 3:
        low, middle, high = raw.reshape(-1, 3).astype(np.int32).T
        # se colocan en los 24 bits altos y se baja con signo
        return ((low << 8 | middle << 16 | high << 24) >> 8).astype("f4") / 2**23
    if sample_width == 4:
        return raw.view("<i4").astype("f4") / 2**31
    raise ValueError(f"PCM de {sample_width * 8} bits no admitido")


def _to_stereo(samples):
    """(muestras, canales) a (muestras, 2): el mono se duplica y de más de dos canales quedan los dos primeros."""
    if samples.shape[1] == 1:
        return np.repeat(samples, 2, axis=1)
    return samples[:, :2]


def _read_pcm_wav(path):
    with wave.open(path) as wav:
        channels, sample_width, sample_rate = wav.getnchannels(), wav.getsampwidth(), wav.getframerate()
        raw = np.frombuffer(wav.readframes(wav.getnframes()), np.uint8)
    return _to_stereo(_decode_pcm(raw, sample_width).reshape(-1, channels)), sample_rate


def _read_with_ffmpeg(path, sample_rate):
    ffmpeg = paths.ffmpeg()
    if not ffmpeg:
        raise RuntimeError(f"ffmpeg no encontrado (variable FFMPEG o PATH) para leer {path}")
    command = [ffmpeg, "-v", "error", "-i", path, "-f", "f32le", "-ac", "2", "-ar", str(sample_rate), "-"]
    decoded = subprocess.run(command, capture_output=True, check=True).stdout
    return np.frombuffer(decoded, "<f4").reshape(-1, 2).copy(), sample_rate


def read(path, fs=None):
    """Devuelve (audio, frecuencia de muestreo). Un WAV PCM de 16, 24 o 32 bits se lee directamente. Cualquier otro
    formato, o una frecuencia concreta (fs), pasa por ffmpeg. Sin fs, ffmpeg entrega 48 kHz."""
    if path.lower().endswith(".wav") and fs is None:
        try:
            return _read_pcm_wav(path)
        except (wave.Error, ValueError):
            pass  # WAV en coma flotante u otra variante que el módulo wave no conoce
    return _read_with_ffmpeg(path, fs or 48000)


def write(path, x, fs):
    """WAV estéreo de 24 bits. Lo que pase de 0 dBFS se recorta."""
    samples = np.asarray(x, "f8")
    if samples.ndim != 2 or samples.shape[1] != 2:
        samples = np.repeat(samples.reshape(-1, 1), 2, axis=1)
    integers = np.round(np.clip(samples, -1, 1 - 2**-23) * 2**23).astype("<i4")
    # de cada entero de 32 bits se guardan los 3 bytes bajos
    packed = integers.reshape(-1, 1).view("u1").reshape(-1, 4)[:, :3].tobytes()
    with wave.open(path, "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(3)
        wav.setframerate(fs)
        wav.writeframes(packed)


def trim(audio, sample_rate, start=0.0, end=None):
    """Tramo entre start y end (segundos). Sin end, hasta el final."""
    stop = int(end * sample_rate) if end else None
    return audio[int(start * sample_rate) : stop]


def resample(audio, source_rate, target_rate, axis=0):
    """Cambio de frecuencia de muestreo con filtro de fase lineal (resample_poly)."""
    if source_rate == target_rate:
        return audio
    from scipy.signal import resample_poly

    divisor = gcd(int(source_rate), int(target_rate))
    return resample_poly(audio, int(target_rate) // divisor, int(source_rate) // divisor, axis=axis)


# ---------- sonoridad ----------


def kweight(x, fs):
    """Filtro K de BS.1770-4 (estante de agudos y paso alto). Devuelve la señal a 48 kHz: se remuestrea antes de filtrar
    para que la sonoridad no dependa de la frecuencia de muestreo."""
    from scipy.signal import lfilter

    shelf_b, shelf_a = (
        (1.53512485958697, -2.69169618940638, 1.19839281085285),
        (1.0, -1.69065929318241, 0.73248077421585),
    )
    highpass_b, highpass_a = (1.0, -2.0, 1.0), (1.0, -1.99004745483398, 0.99007225036621)
    at_48k = resample(x, fs, LOUDNESS_RATE)
    return lfilter(highpass_b, highpass_a, lfilter(shelf_b, shelf_a, at_48k, axis=0), axis=0)


def block_power(x, fs, window, hop):
    """Potencia media ponderada K en ventanas de `window` segundos cada `hop` segundos."""
    power = (kweight(x, fs) ** 2).sum(1)
    accumulated = np.concatenate([[0.0], np.cumsum(power)])
    window_length, hop_length = int(window * LOUDNESS_RATE), int(hop * LOUDNESS_RATE)
    starts = np.arange(0, max(1, len(power) - window_length + 1), hop_length)
    ends = np.minimum(starts + window_length, len(power))
    return (accumulated[ends] - accumulated[starts]) / window_length


def lu(p):
    """Potencia ponderada K a LUFS."""
    return -0.691 + 10 * np.log10(np.asarray(p) + 1e-15)


def lufs(x, fs):
    """Sonoridad integrada (LUFS). El silencio da -120."""
    power = block_power(x, fs, 0.4, 0.1)
    loudness = lu(power)
    above_absolute_gate = loudness > -70
    if not above_absolute_gate.any():
        return -120.0
    relative_gate = lu(power[above_absolute_gate].mean()) - 10
    return float(lu(power[above_absolute_gate & (loudness > relative_gate)].mean()))


def momentary_max(x, fs):
    """Máximo de la sonoridad momentánea (ventanas de 400 ms)."""
    return float(lu(block_power(x, fs, 0.4, 0.1).max()))


def short_term(x, fs):
    """Sonoridad a corto plazo (ventanas de 3 s), una medida por segundo."""
    return lu(block_power(x, fs, 3.0, 1.0))


def lra(x, fs):
    """Rango de sonoridad (LU), EBU Tech 3342."""
    loudness = short_term(x, fs)
    loudness = loudness[loudness > -70]
    if len(loudness) < 2:
        return 0.0
    mean_power = (10 ** ((loudness + 0.691) / 10)).mean()
    loudness = loudness[loudness > lu(mean_power) - 20]
    return float(np.percentile(loudness, 95) - np.percentile(loudness, 10))


# ---------- pico real ----------


def oversampled_peaks(block):
    """Máximo absoluto de cada muestra y las tres intermedias que da un sobremuestreo 4x por FFT."""
    spectrum = np.fft.rfft(block, axis=0)
    padded = np.zeros((2 * len(block) + 1, block.shape[1]), complex)
    padded[: len(spectrum)] = spectrum
    oversampled = np.fft.irfft(padded, 4 * len(block), axis=0) * 4
    return np.abs(oversampled).reshape(len(block), 4, block.shape[1]).max((1, 2))


def true_peak(x):
    """Pico real (dBTP)."""
    peak = 0.0
    for start in range(0, len(x), OVERSAMPLE_BLOCK):
        peak = max(peak, float(oversampled_peaks(x[start : start + OVERSAMPLE_BLOCK]).max()))
    return 20 * np.log10(peak + 1e-12)

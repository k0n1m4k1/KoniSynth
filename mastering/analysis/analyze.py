# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Informe de una mezcla o un máster: sonoridad, pico real, rango, balance tonal frente a una curva de referencia,
# aspereza (2,5-8 kHz), graves en mono (< 120 Hz), ancho estéreo por banda y mapa de energía por secciones.
#
# Uso: python mastering analyze fichero.wav [--ref curva.json] [--sections "intro:0,estrofa:24.5,..."]
# Criterios y fuentes en mastering/README.md.
import argparse
import json

import numpy as np
from scipy.signal import butter, sosfiltfilt, welch

from ..core.audio import lra, lufs, momentary_max, read, short_term, true_peak

OCTAVES = [31.5, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]  # centros de octava (Hz)
MIDRANGE = slice(3, 7)  # 250 Hz-2 kHz: donde se alinean las curvas para compararlas
MONO_BELOW_DB = -20  # lado frente a centro: por debajo, los graves son mono a efectos prácticos
HARSH_EXCESS_DB = 6  # una ventana es áspera si supera la mediana en esto
HARSH_PEAKS_SHOWN = 8


def _ratio_db(numerator, denominator):
    """Cociente de dos señales en energía (dB), sin dividir por cero en el silencio."""
    return float(10 * np.log10((np.dot(numerator, numerator) + 1e-30) / (np.dot(denominator, denominator) + 1e-30)))


def _mid_side(audio):
    left, right = audio[:, 0], audio[:, 1]
    return (left + right) / 2, (left - right) / 2


# ---------- balance tonal ----------


def bands(signal, fs):
    """Nivel por octava de una señal mono (dB, potencia media a largo plazo, espectro de Welch de 8192 muestras)."""
    frequencies, density = welch(signal, fs, nperseg=8192)
    levels = []
    for center in OCTAVES:
        inside = (frequencies >= center / 2**0.5) & (frequencies < center * 2**0.5)
        levels.append(10 * np.log10(density[inside].sum() + 1e-20))
    return np.array(levels)


def aligned_density(audio, fs):
    """Potencia de cada octava dividida por su ancho (dB), con la media de 250 Hz-2 kHz en 0."""
    widths = np.array([center * (2**0.5 - 2**-0.5) for center in OCTAVES])
    density = bands(audio.mean(1), fs) - 10 * np.log10(widths)
    return density - density[MIDRANGE].mean()


def pink_noise(slope=-3.0):
    """Densidad espectral del ruido rosa, -3 dB por octava: la pendiente que comparan las guías."""
    return np.array([slope * np.log2(center / 1000) for center in OCTAVES])


def tonal(audio, fs, ref=None):
    """Desviación por octava frente a la referencia (dB, + = sobra, - = falta). ref: niveles por octava de `reference`.
    Sin ref se compara con ruido rosa."""
    reference = pink_noise() if ref is None else np.array(ref)
    return aligned_density(audio, fs) - (reference - reference[MIDRANGE].mean())


def centroid(signal, fs):
    """Centroide espectral (Hz): el brillo medio."""
    frequencies, density = welch(signal, fs, nperseg=4096)
    return float((frequencies * density).sum() / (density.sum() + 1e-30))


# ---------- aspereza, graves y ancho ----------


def harshness(audio, fs, window=0.4):
    """Energía de 2,5-8 kHz frente a 200 Hz-2 kHz en ventanas de 400 ms (dB). Devuelve la mediana y las ventanas que la
    superan en más de 6 dB: [(inicio en s, exceso en dB)]."""
    signal = audio.mean(1)
    length = int(window * fs)
    count = len(signal) // length
    if count < 2:
        return 0.0, []
    windows = signal[: count * length].reshape(count, length) * np.hanning(length)
    energy = np.abs(np.fft.rfft(windows, axis=1)) ** 2
    frequencies = np.fft.rfftfreq(length, 1 / fs)
    high = energy[:, (frequencies >= 2500) & (frequencies < 8000)].sum(1)
    middle = energy[:, (frequencies >= 200) & (frequencies < 2000)].sum(1)

    is_audible = middle > middle.max() * 1e-4  # fuera los silencios
    if not is_audible.any():
        return 0.0, []
    ratio = 10 * np.log10((high + 1e-20) / (middle + 1e-20))
    median = float(np.median(ratio[is_audible]))
    harshest_first = np.argsort(-ratio)
    harsh = [i for i in harshest_first if is_audible[i] and ratio[i] > median + HARSH_EXCESS_DB]
    peaks = [(i * window, float(ratio[i] - median)) for i in harsh[:HARSH_PEAKS_SHOWN]]
    return median, sorted(peaks)


def low_mono(audio, fs, cutoff=120):
    """Graves por debajo de cutoff (Hz): correlación entre canales (1 = mono) y nivel del lado frente al centro (dB)."""
    lowpass = butter(4, cutoff, "low", fs=fs, output="sos")
    low = sosfiltfilt(lowpass, audio, axis=0)
    left, right = low[:, 0], low[:, 1]
    correlation = np.dot(left, right) / np.sqrt(np.dot(left, left) * np.dot(right, right) + 1e-30)
    middle, side = _mid_side(low)
    return float(correlation), _ratio_db(side, middle)


def width(audio, fs):
    """Ancho por octava: nivel del lado frente al centro (dB). 0 = tanto lado como centro."""
    middle, side = _mid_side(audio)
    return bands(side, fs) - bands(middle, fs)


# ---------- informe ----------


def energy_map(audio, fs, sections):
    """Medidas de cada sección. sections: [(nombre, inicio en s)]. Las de menos de medio segundo se saltan."""
    ends = [start for _, start in sections[1:]] + [len(audio) / fs]
    measured = []
    for (name, start), end in zip(sections, ends):
        part = audio[int(start * fs) : int(end * fs)]
        if len(part) < fs // 2:
            continue
        middle, side = _mid_side(part)
        measured.append(
            {
                "name": name,
                "t0": start,
                "t1": end,
                "lufs": lufs(part, fs),
                "mom": momentary_max(part, fs),
                "centroid": centroid(middle, fs),
                "side": _ratio_db(side, middle),
            }
        )
    return measured


def measure(audio, fs, ref=None, sections=None):
    """Todas las medidas del informe."""
    loudness = lufs(audio, fs)
    peak = true_peak(audio)
    data = {
        "lufs": loudness,
        "lra": lra(audio, fs),
        "tp": peak,
        "plr": peak - loudness,  # pico frente a sonoridad (dB): margen dinámico
        "tonal": tonal(audio, fs, ref).tolist(),
        "harsh": harshness(audio, fs),
        "low": low_mono(audio, fs),
        "width": width(audio, fs).tolist(),
        "st_max": float(short_term(audio, fs).max()),
    }
    if sections:
        data["map"] = energy_map(audio, fs, sections)
    return data


def _format_harshness(harsh):
    median, peaks = harsh
    moments = [f"{int(time // 60)}:{time % 60:04.1f} (+{excess:.1f})" for time, excess in peaks]
    listed = ", ".join(moments) or "ninguno"
    return f"  aspereza (2,5-8 kHz frente a 0,2-2 kHz): mediana {median:.1f} dB, picos > +6 dB: {listed}"


def report(audio, fs, ref=None, sections=None, name=""):
    """Devuelve (texto del informe, medidas)."""
    data = measure(audio, fs, ref, sections)
    correlation, low_side = data["low"]
    reference_name = "ruido rosa" if ref is None else "curva dada"
    low_warning = "" if low_side < MONO_BELOW_DB else "   ← no está en mono"
    lines = [
        f"{name}  {len(audio) / fs:.1f} s",
        f"  sonoridad {data['lufs']:.1f} LUFS · máx. corto plazo {data['st_max']:.1f} · LRA {data['lra']:.1f} LU"
        f" · pico real {data['tp']:.1f} dBTP · PLR {data['plr']:.1f} dB",
        "  octava (Hz)      " + " ".join(f"{center:>6g}" for center in OCTAVES),
        "  balance vs ref.  " + " ".join(f"{level:+6.1f}" for level in data["tonal"]) + f"   (ref: {reference_name})",
        "  lado/centro dB   " + " ".join(f"{level:6.1f}" for level in data["width"]),
        f"  graves < 120 Hz: correlación {correlation:+.2f}, lado {low_side:.1f} dB{low_warning}",
        _format_harshness(data["harsh"]),
    ]
    if sections:
        lines.append("  mapa de energía:  sección          LUFS   máx.mom  centroide  lado")
        for part in data["map"]:
            lines.append(
                f"    {part['name'][:24]:24s} {part['lufs']:6.1f} {part['mom']:8.1f}"
                f" {part['centroid']:8.0f} Hz {part['side']:6.1f} dB"
            )
    return "\n".join(lines), data


def _parse_sections(text):
    """'intro:0,estrofa:24.5' a [("intro", 0.0), ("estrofa", 24.5)]."""
    sections = []
    for item in text.split(","):
        name, start = item.split(":")
        sections.append((name, float(start)))
    return sections


def load_reference(path):
    """Niveles por octava guardados por `reference`."""
    with open(path, encoding="utf-8") as file:
        return json.load(file)["bands"]


def main():
    parser = argparse.ArgumentParser(prog="mastering analyze", description="Mix / master report")
    parser.add_argument("files", nargs="+")
    parser.add_argument("--ref", help="curve made by the reference tool")
    parser.add_argument("--sections", help="name:start,... in seconds")
    options = parser.parse_args()
    reference = load_reference(options.ref) if options.ref else None
    sections = _parse_sections(options.sections) if options.sections else None
    for path in options.files:
        audio, sample_rate = read(path)
        text, _ = report(audio, sample_rate, reference, sections, path)
        print(text)

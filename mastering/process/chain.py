# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Cadena de máster: efectos de KoniSynth (KoniBench con la mezcla como entrada de audio, Input Monitor al 100 %) y
# después ganancia y un limitador de picos enlazado en estéreo.
#
# La mezcla entra en estéreo en un solo render, así que los procesos de dinámica van enlazados y no mueven la imagen.
# Prueba de nulo (sin efectos): residuo -129 dB por canal y latencia de 0 muestras. La entrada va 12 dB por debajo, y
# los umbrales de la dinámica la ven así: un umbral de -30 dB actúa sobre picos de la mezcla a -18 dBFS.
#
# Dentro de una pasada el orden de KoniSynth es fijo: válvula, EQ, transitorios, de-esser y compresor. --stage hace una
# pasada por etapa, en el orden que se dé, y dice qué cambia cada una.
#
# Uso: python mastering chain entrada.wav salida.wav [--target -12] [--ceil -1.2] [--eq auto|"eqHighGain=-2,..."]
#      python mastering chain entrada.wav salida.wav --stage "eqLowCut=30" --stage "compThreshold=-24,compRatio=2"
import argparse
import json
import os
import re
import subprocess
import tempfile

import numpy as np

from ..analysis.analyze import OCTAVES, load_reference, tonal
from ..core import paths
from ..core.audio import OVERSAMPLE_BLOCK, block_power, lu, lufs, oversampled_peaks, read, true_peak, write
from ..core.files import require_new_file

RENDER_RATE = 48000  # Hz: frecuencia fija de KoniBench
HEADROOM = 0.25  # -12 dB de margen: KoniBench escribe WAV de 24 bits, que recorta en 0 dBFS

# Efectos admitidos en un máster (prefijo de sus parámetros) y el interruptor de cada uno
EFFECT_SWITCH = {
    "eq": "eqOn",
    "tube": "tubeOn",
    "deess": "deessOn",
    "comp": "compOn",
    "trans": "transOn",
    "monoBass": "monoBass",
}


# ---------- efectos de KoniSynth ----------


def _render_tools():
    bench, plugin = paths.konibench(), paths.vst3()
    if not bench or not plugin:
        raise FileNotFoundError("no hay KoniBench o VST3 en Release (python mastering check chain)")
    return bench, plugin


def _known_parameters():
    """IDs que aparecen en Source/Params/Layout.h, o un conjunto vacío si no está el código fuente."""
    layout = os.path.join(paths.ROOT, "Source", "Params", "Layout.h")
    if not os.path.isfile(layout):
        return set()
    with open(layout, encoding="utf-8") as file:
        return set(re.findall(r'"(\w+)"', file.read()))


def _validate(params):
    not_allowed = [name for name in params if not name.startswith(tuple(EFFECT_SWITCH))]
    if not_allowed:
        raise ValueError(f"no admitidos en el máster: {', '.join(not_allowed)}")
    # KoniBench no avisa de un ID que no existe: el proceso se quedaría sin aplicar y el máster parecería correcto
    known = _known_parameters()
    unknown = [name for name in params if known and name not in known]
    if unknown:
        raise ValueError(f"no existe en KoniSynth: {', '.join(unknown)}")


def konisynth(x, fs, params):
    """Pasa el audio por los efectos de KoniSynth. params: {id: valor real}."""
    _validate(params)
    if fs != RENDER_RATE:
        raise ValueError("KoniBench renderiza a 48 kHz: convierte la entrada antes")
    bench, plugin = _render_tools()
    settings = {"inputMonitor": 1, "inputStereo": 1, "outputGain": 0, **params}
    seconds = f"{len(x) / fs + 0.2:.3f}"
    with tempfile.TemporaryDirectory(prefix="konimaster_") as folder:
        source, rendered = os.path.join(folder, "in.wav"), os.path.join(folder, "out.wav")
        write(source, x * HEADROOM, fs)
        command = [bench, plugin, "render", rendered, seconds, "--stereo", f"--input={source}"]
        command += [f"--param={name}={value}" for name, value in settings.items()]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        if result.returncode:
            raise RuntimeError(result.stdout[-400:] + result.stderr[-200:])
        output = read(rendered)[0][: len(x)]
    if np.abs(output).max() >= 1 - 2**-23:
        print("  aviso: la cadena satura el WAV intermedio, baja las ganancias")
    return output / HEADROOM


def params(text):
    """'compThreshold=-24,compRatio=2' a dict. Enciende los efectos que se nombran, salvo que se diga lo contrario."""
    values = {}
    for item in text.split(","):
        name, value = item.split("=")
        values[name.strip()] = float(value)
    for prefix, switch in EFFECT_SWITCH.items():
        if any(name.startswith(prefix) for name in values):
            values.setdefault(switch, 1)
    if values.get("eqLowCut"):
        values.setdefault("eqLowCutOn", 1)
    return values


def _describe_change(before, after, fs):
    """Lo que cambia una etapa: sonoridad, pico y nivel en el 10 % de los momentos más fuertes."""
    momentary_before = lu(block_power(before, fs, 0.4, 0.1))
    momentary_after = lu(block_power(after, fs, 0.4, 0.1))
    is_loud = momentary_before > np.percentile(momentary_before, 90)
    loud_change = (momentary_after - momentary_before)[is_loud]
    peak_ratio = np.abs(after).max() / (np.abs(before).max() + 1e-12)
    return (
        f"sonoridad {lufs(after, fs) - lufs(before, fs):+.1f} dB, pico {20 * np.log10(peak_ratio + 1e-12):+.1f} dB,"
        f" momentos fuertes {np.median(loud_change):+.1f} dB (máx. {loud_change.min():+.1f})"
    )


def stages(x, fs, stage_list):
    """Aplica las etapas en orden, una pasada por KoniSynth cada una. Devuelve (audio, texto con lo que cambia cada
    una)."""
    lines = []
    for number, stage in enumerate(stage_list, start=1):
        processed = konisynth(x, fs, stage)
        lines.append(f"etapa {number} {json.dumps(stage)}\n   {_describe_change(x, processed, fs)}")
        x = processed
    return x, "\n".join(lines)


def suggest(x, fs, ref=None, amount=0.5, limit_db=4.0):
    """EQ correctora a partir del balance tonal: corrige la mitad (amount) de la desviación en graves (63-125 Hz),
    presencia (2-4 kHz) y agudos (8-16 kHz), con un tope de ±limit_db. Conservadora a propósito: la medida apoya, el
    oído decide."""
    deviation = dict(zip(OCTAVES, tonal(x, fs, ref)))

    def correction(*octaves):
        mean = np.mean([deviation[octave] for octave in octaves])
        return round(float(np.clip(-amount * mean, -limit_db, limit_db)), 1)

    low, presence, high = correction(63, 125), correction(2000, 4000), correction(8000, 16000)
    settings = {}
    if abs(low) >= 0.5:
        settings.update(eqLowOn=1, eqLowFreq=110, eqLowGain=low)
    if abs(presence) >= 0.5:
        settings.update(eqMid2On=1, eqMid2Freq=3000, eqMid2Gain=presence, eqMid2Q=0.8)
    if abs(high) >= 0.5:
        settings.update(eqHighOn=1, eqHighFreq=7000, eqHighGain=high)
    return {"eqOn": 1, **settings} if settings else {}


# ---------- limitador ----------

GAIN_BLOCK = 32  # muestras por punto de la curva de ganancia (0,7 ms a 48 kHz)
LOOKAHEAD_BLOCKS = 3  # la ganancia baja unos 2 ms antes del pico
MAX_LOUDNESS_PASSES = 6
LOUDNESS_TOLERANCE = 0.15  # LU


def _peaks_per_block(x, block_count):
    """Pico real de cada bloque de GAIN_BLOCK muestras."""
    peaks = np.abs(x).max(1).astype("f4")
    for start in range(0, len(x), OVERSAMPLE_BLOCK):
        part = slice(start, start + OVERSAMPLE_BLOCK)
        peaks[part] = np.maximum(peaks[part], oversampled_peaks(x[part]))
    padded = np.pad(peaks, (0, block_count * GAIN_BLOCK - len(peaks)))
    return padded.reshape(block_count, GAIN_BLOCK).max(1)


def _gain_curve(peaks, ceiling, release_factor):
    """Ganancia por bloque: baja con antelación, se recupera de forma exponencial y se suaviza."""
    window = 2 * LOOKAHEAD_BLOCKS + 1
    needed = np.minimum(1, ceiling / np.maximum(peaks, 1e-9))
    padded = np.pad(needed, LOOKAHEAD_BLOCKS, constant_values=1)
    lowest_nearby = np.lib.stride_tricks.sliding_window_view(padded, window).min(1)
    released = np.empty(len(peaks))
    gain = 1.0
    for i, allowed in enumerate(lowest_nearby):
        gain = min(allowed, 1 - (1 - gain) * release_factor)
        released[i] = gain
    smoothing = np.hanning(window)
    return np.convolve(np.pad(released, LOOKAHEAD_BLOCKS, mode="edge"), smoothing / smoothing.sum(), "valid")


def limit(x, fs, target, ceil=-1.2, release=0.09):
    """Ganancia hasta target (LUFS) y limitador de pico real enlazado, con techo ceil (dBTP) y recuperación release (s).
    Devuelve (audio, reducción máxima en dB, % del tiempo con más de 1 dB de reducción)."""
    ceiling = 10 ** (ceil / 20)
    block_count = len(x) // GAIN_BLOCK + 1
    block_centers = np.arange(block_count) * GAIN_BLOCK + GAIN_BLOCK / 2
    release_factor = np.exp(-GAIN_BLOCK / (release * fs))
    peaks = _peaks_per_block(x, block_count)
    gain = 10 ** ((target - lufs(x, fs)) / 20)
    # limitar baja la sonoridad: se corrige la ganancia hasta llegar al objetivo
    for _ in range(MAX_LOUDNESS_PASSES):
        curve = _gain_curve(peaks * gain, ceiling, release_factor)
        limited = x * gain * np.interp(np.arange(len(x)), block_centers, curve)[:, None]
        error = target - lufs(limited, fs)
        if abs(error) < LOUDNESS_TOLERANCE:
            break
        gain *= 10 ** (error / 20)
    max_reduction = float(-20 * np.log10(curve.min()))
    active_percent = float(100 * np.mean(curve < 0.89))  # 0,89 = -1 dB
    return np.clip(limited, -ceiling, ceiling), max_reduction, active_percent


# ---------- máster completo ----------


def master(x, fs, target=-14.0, ceil=-1.2, eq=None, ref=None, stage=None):
    """eq: None, "auto" (la que propone suggest) o un dict de parámetros. stage: etapas que siguen a la EQ, en orden.
    Devuelve (audio, texto)."""
    if eq == "auto" and ref is None:
        # medido: contra ruido rosa recorta 4 dB de graves y sube 3 dB de agudos en un tema acid, y el limitador pasa de
        # 5,1 a 9,0 dB. La electrónica lleva más graves que el ruido rosa: hace falta una curva de su estilo
        raise ValueError("--eq auto necesita --ref (curva de la herramienta reference, con grabaciones del estilo)")
    settings = suggest(x, fs, ref) if eq == "auto" else eq
    lines = [f"EQ {json.dumps(settings) if settings else 'ninguna'}"]
    if settings:
        x = konisynth(x, fs, settings)
    if stage:
        x, stage_text = stages(x, fs, stage)
        lines.append(stage_text)
    x, reduction, active = limit(x, fs, target, ceil)
    lines.append(
        f"máster {lufs(x, fs):.1f} LUFS, pico real {true_peak(x):.1f} dBTP,"
        f" limitador máx {reduction:.1f} dB, activo {active:.1f} %"
    )
    return x, "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(prog="mastering chain", description="KoniSynth effects + linked limiter")
    parser.add_argument("src")
    parser.add_argument("dst")
    parser.add_argument("--target", type=float, default=-14.0, help="integrated loudness (LUFS)")
    parser.add_argument("--ceil", type=float, default=-1.2, help="true peak (dBTP)")
    parser.add_argument("--eq", help="auto, or ID=VALUE,...")
    parser.add_argument("--ref", help="curve made by the reference tool")
    parser.add_argument(
        "--stage",
        action="append",
        default=[],
        metavar="ID=VALUE,...",
        help="effects in the order given, one pass each (repeat the option)",
    )
    options = parser.parse_args()
    require_new_file(options.dst)
    reference = load_reference(options.ref) if options.ref else None
    eq = options.eq
    if eq and eq != "auto":
        eq = params(eq)
    stage_list = [params(text) for text in options.stage]
    audio, sample_rate = read(options.src)
    mastered, text = master(audio, sample_rate, options.target, options.ceil, eq, reference, stage_list)
    write(options.dst, mastered, sample_rate)
    print(text)

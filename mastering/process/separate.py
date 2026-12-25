# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Separa una mezcla en batería, bajo, voz y resto con HTDemucs v4 (el modelo que trae Audacity, ver core/ov.py) y mide
# el equilibrio.
#
# Sirve para medir por partes una grabación de referencia y compararla con una mezcla propia pasada por el mismo
# separador: así el error del modelo afecta a las dos. La separación es una estimación: los stems propios, siempre desde
# KoniSynth.
#
# Pre y posproceso de Demucs (Rouard, Massa y Défossez 2022): STFT de 4096/1024 con ventana de Hann, parte real e
# imaginaria como canales, tramos de 7,8 s a 44,1 kHz con solape del 25 % y pesos triangulares. Contrastado con
# mod-openvino/htdemucs.cpp de Intel.
#
# Uso: python mastering separate cancion.wav [mezcla_propia.wav] [--out carpeta] [--start 30 --end 90] [--shifts 1]
import argparse
import os

import numpy as np

from ..core import ov
from ..core.audio import lufs, read, resample, trim, write
from ..core.files import require_new_file

STEMS = ["drums", "bass", "other", "vocals"]  # en el orden de las salidas del modelo
MODEL_RATE = 44100  # Hz
SEGMENT = 343980  # muestras por tramo (7,8 s)
STRIDE = int(0.75 * SEGMENT)
FFT_SIZE = 4096
FFT_HOP = 1024
FFT_BINS = FFT_SIZE // 2  # el modelo descarta la frecuencia de Nyquist
EDGE_PAD = FFT_HOP // 2 * 3
WINDOW = np.hanning(FFT_SIZE + 1)[:-1].astype("f4")

_loaded_models = {}


# ---------- transformadas de Demucs ----------


def _spectrogram(audio):
    """(2, SEGMENT) a (2, FFT_BINS, tramas) complejo."""
    length = audio.shape[1]
    frame_count = -(-length // FFT_HOP)
    padded = np.pad(audio, ((0, 0), (EDGE_PAD, EDGE_PAD + frame_count * FFT_HOP - length)), "reflect")
    padded = np.pad(padded, ((0, 0), (FFT_SIZE // 2, FFT_SIZE // 2)), "reflect")
    frames = np.lib.stride_tricks.sliding_window_view(padded, FFT_SIZE, 1)[:, ::FFT_HOP] * WINDOW
    spectrum = np.fft.rfft(frames, axis=2) / FFT_SIZE**0.5
    # las dos primeras tramas y la última son solo relleno
    return spectrum[:, 2 : 2 + frame_count, :-1].transpose(0, 2, 1)


def _inverse_spectrogram(spectrum, length):
    """(..., FFT_BINS, tramas) a (..., length)."""
    no_pad = [(0, 0)] * (spectrum.ndim - 2)
    padded = np.pad(spectrum, no_pad + [(0, 1), (2, 2)])
    frames = np.fft.irfft(np.swapaxes(padded, -1, -2) * FFT_SIZE**0.5, FFT_SIZE, axis=-1).astype("f4") * WINDOW
    frame_count = frames.shape[-2]
    total = FFT_SIZE + (frame_count - 1) * FFT_HOP
    audio = np.zeros(padded.shape[:-2] + (total,), "f4")
    window_sum = np.zeros(total, "f4")
    for frame in range(frame_count):
        part = slice(frame * FFT_HOP, frame * FFT_HOP + FFT_SIZE)
        audio[..., part] += frames[..., frame, :]
        window_sum[part] += WINDOW**2
    start = FFT_SIZE // 2 + EDGE_PAD
    inside = slice(start, start + length)
    return audio[..., inside] / window_sum[inside]


def _separate_segment(model, audio):
    """(2, SEGMENT) a (4 partes, 2, SEGMENT). El modelo da una estimación en frecuencia y otra en tiempo, que se
    suman."""
    spectrum = _spectrogram(audio)
    features = np.stack([spectrum.real, spectrum.imag], 1).reshape(4, FFT_BINS, -1).astype("f4")
    spectrum_mean, spectrum_std = features.mean(), features.std(ddof=1)
    audio_mean, audio_std = audio.mean(), audio.std(ddof=1)
    in_frequency, in_time = model(
        (features[None] - spectrum_mean) / (1e-5 + spectrum_std),
        (audio[None] - audio_mean) / (1e-5 + audio_std),
    )
    in_frequency = in_frequency.reshape(4, 2, 2, FFT_BINS, -1) * spectrum_std + spectrum_mean
    from_spectrum = _inverse_spectrogram(in_frequency[:, :, 0] + 1j * in_frequency[:, :, 1], SEGMENT)
    return from_spectrum + in_time.reshape(4, 2, SEGMENT) * audio_std + audio_mean


# ---------- separación ----------


def _load_model(device):
    device = ov.pick(device)
    if device not in _loaded_models:
        _loaded_models[device] = ov.Model(ov.model_path("htdemucs_v4.xml"), device)
    return _loaded_models[device]


def _triangular_weights():
    """Peso de cada muestra del tramo, para fundir los solapes."""
    rise = np.arange(1, SEGMENT // 2 + 1)
    fall = np.arange(SEGMENT - SEGMENT // 2, 0, -1)
    weights = np.concatenate([rise, fall]).astype("f4")
    return weights / weights.max()


def _separate_pass(model, audio, offset, on_segment):
    """Una pasada completa por el audio (2, n), con los tramos desplazados `offset` muestras hacia atrás."""
    length = audio.shape[1]
    total = length + offset
    weights = _triangular_weights()
    stems = np.zeros((4, 2, total), "f4")
    weight_sum = np.zeros(total, "f4")
    for start in range(0, total, STRIDE):
        size = min(SEGMENT, total - start)
        # un tramo más corto que SEGMENT se centra y se completa con el audio que lo rodea, como hace Demucs
        margin = (SEGMENT - size) // 2
        first = start - offset - margin
        available_from, available_to = max(0, first), min(length, first + SEGMENT)
        segment = np.zeros((2, SEGMENT), "f4")
        segment[:, available_from - first : available_to - first] = audio[:, available_from:available_to]
        separated = _separate_segment(model, segment)[:, :, margin : margin + size]
        stems[..., start : start + size] += separated * weights[:size]
        weight_sum[start : start + size] += weights[:size]
        on_segment()
    return (stems / weight_sum)[..., offset:]


def separate(x, fs, device="auto", shifts=1, seed=0, progress=None):
    """Devuelve {parte: audio} con la duración y la frecuencia de muestreo de x. shifts > 1 promedia varias pasadas con
    distinto desplazamiento: más lento y algo mejor. progress recibe la fracción hecha (0-1)."""
    model = _load_model(device)
    audio = resample(x, fs, MODEL_RATE).T.astype("f4")
    mono = audio.mean(0)
    mean, deviation = mono.mean(), mono.std(ddof=1) + 1e-8
    audio = (audio - mean) / deviation

    random = np.random.default_rng(seed)
    done = 0

    def on_segment():
        nonlocal done
        done += 1
        if progress:
            segments_per_pass = -(-audio.shape[1] // STRIDE)
            progress(min(1.0, done / (shifts * segments_per_pass)))

    total = np.zeros((4, *audio.shape), "f4")
    for _ in range(shifts):
        # con una sola pasada no se desplaza: el resultado es repetible
        offset = int(random.integers(MODEL_RATE // 2)) if shifts > 1 else 0
        total += _separate_pass(model, audio, offset, on_segment)
    stems = resample(total / shifts * deviation + mean, MODEL_RATE, fs, axis=2)
    missing = max(0, len(x) - stems.shape[2])
    stems = np.pad(stems, ((0, 0), (0, 0), (0, missing)))
    return {name: stems[i, :, : len(x)].T for i, name in enumerate(STEMS)}


# ---------- equilibrio entre partes ----------


def balance(stems, mix, fs):
    """Medidas de cada parte:
    lu      sonoridad respecto a la mezcla
    active  % del tiempo por encima de -30 dB de su máximo (bloques de 400 ms) y de -40 dB de la mezcla
    width   nivel del lado frente al centro (dB)"""
    mix_loudness = lufs(mix, fs)
    mix_power = 2 * (mix**2).mean()
    block = int(0.4 * fs)
    result = {}
    for name, stem in stems.items():
        whole_blocks = stem[: len(stem) // block * block]
        power = (whole_blocks**2).sum(1).reshape(-1, block).mean(1)
        is_active = power > max(power.max() * 1e-3, mix_power * 1e-4)
        middle, side = stem.sum(1), stem[:, 0] - stem[:, 1]
        result[name] = dict(
            lu=lufs(stem, fs) - mix_loudness,
            active=100 * float(is_active.mean()),
            width=10 * np.log10((side**2).mean() / ((middle**2).mean() + 1e-12) + 1e-9),
        )
    return result


def _write_stems(stems, fs, folder, base_name):
    """Escribe un WAV por parte, todos con la misma ganancia: su suma conserva el equilibrio."""
    files = {name: os.path.join(folder, f"{base_name} - {name}.wav") for name in stems}
    for path in files.values():
        require_new_file(path)
    os.makedirs(folder, exist_ok=True)
    peak = max(np.abs(stem).max() for stem in stems.values())
    gain = min(1, 0.99 / peak)
    for name, path in files.items():
        write(path, stems[name] * gain, fs)
    lowered = f" ({20 * np.log10(gain):.1f} dB para no recortar)" if gain < 1 else ""
    print(f"  stems en {folder}{lowered}")


def _print_balance(base_name, mix, stems, measures, fs):
    residual = mix - sum(stems.values())
    residual_db = 10 * np.log10((residual**2).mean() / ((mix**2).mean() + 1e-12) + 1e-12)
    print(f"{base_name}: {len(mix) / fs:.1f} s, {lufs(mix, fs):.1f} LUFS, resto sin asignar {residual_db:.1f} dB")
    for name, part in measures.items():
        print(
            f"  {name:7} {part['lu']:+6.1f} LU   activo {part['active']:3.0f} %"
            f"   lateral/central {part['width']:+6.1f} dB"
        )


def _print_difference(first, second):
    print("diferencia (segundo - primero):")
    for name in STEMS:
        loudness = second[name]["lu"] - first[name]["lu"]
        width = second[name]["width"] - first[name]["width"]
        print(f"  {name:7} {loudness:+6.1f} LU   lateral/central {width:+6.1f} dB")


def main():
    parser = argparse.ArgumentParser(
        prog="mastering separate", description="Source separation (HTDemucs v4 shipped with Audacity) and stem balance"
    )
    parser.add_argument("files", nargs="+", help="one file, or a reference and your own mix to compare")
    parser.add_argument("--out", help="folder for the stems (24-bit WAV)")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--shifts", type=int, default=1)
    parser.add_argument("--device", default="auto", help="auto, CPU, GPU")
    options = parser.parse_args()

    all_measures = []
    for path in options.files:
        mix, sample_rate = read(path)
        mix = trim(mix, sample_rate, options.start, options.end)
        stems = separate(mix, sample_rate, options.device, options.shifts)
        measures = balance(stems, mix, sample_rate)
        all_measures.append(measures)
        base_name = os.path.splitext(os.path.basename(path))[0]
        _print_balance(base_name, mix, stems, measures, sample_rate)
        if options.out:
            _write_stems(stems, sample_rate, options.out, base_name)
    if len(all_measures) == 2:
        _print_difference(*all_measures)

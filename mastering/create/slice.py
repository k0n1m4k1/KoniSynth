# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Corta una grabación en samples. Tres formas: por frases (silencios), por golpes (ataques) o en los tramos que se
# indiquen (--at).
#
# Los límites de --at se mueven al punto de menos energía cercano (±70 ms), para no partir una palabra ni un golpe, y
# todos los trozos llevan fundidos cortos. Con --from-bpm y --bpm cada trozo se estira al tempo nuevo sin cambiar el
# tono (filtro rubberband de ffmpeg). Junto a los WAV se escribe slices.json, con el inicio, el fin y la duración de
# cada uno en segundos, que sirve para colocarlos después con mix.
#
# Uso: python mastering slice voz.wav carpeta [--mode phrases|hits] [--gap 0.35] [--from-bpm 104 --bpm 122]
#      python mastering slice voz.wav carpeta --at "gancho:12.3-14.5,grito:20-20.8" [--exact]
import argparse
import json
import os
import subprocess
import sys
import tempfile
from typing import NamedTuple

import numpy as np

from ..core import paths
from ..core.audio import read, write
from ..core.files import require_new_file

ENVELOPE_HOP = 0.005  # segundos por punto de la envolvente
SNAP_RADIUS = 0.07  # segundos alrededor de un límite en los que se busca el punto más callado
FADE_IN = 0.003  # segundos
FADE_OUT = 0.02
PHRASE_LEAD = 0.02  # aire antes de una frase, para la consonante inicial
PHRASE_TAIL = 0.06  # y después, para la cola
HIT_LEAD = 0.008  # el ataque empieza un poco antes de detectarse
PEAK_LEVEL = 10 ** (-1 / 20)  # -1 dBFS


class Piece(NamedTuple):
    """Trozo que se va a cortar, en segundos."""

    name: str
    start: float
    end: float


# ---------- dónde cortar ----------


def envelope(audio, fs):
    """Nivel RMS cada ENVELOPE_HOP segundos, suavizado con sus vecinos."""
    hop = int(ENVELOPE_HOP * fs)
    count = len(audio) // hop
    power = (audio[: count * hop].astype("f8") ** 2).sum(1).reshape(count, hop).mean(1)
    return np.convolve(np.sqrt(power), np.ones(5) / 5, "same")


def snap(levels, time):
    """Instante de menos energía a menos de SNAP_RADIUS de time."""
    first = max(0, int((time - SNAP_RADIUS) / ENVELOPE_HOP))
    last = min(len(levels), int((time + SNAP_RADIUS) / ENVELOPE_HOP) + 1)
    if first >= last:
        return time
    return (first + int(np.argmin(levels[first:last]))) * ENVELOPE_HOP


def phrases(levels, gap=0.35, floor=-38.0, shortest=0.15):
    """Tramos [(inicio, fin)] por encima de floor (dB respecto al nivel alto de la grabación), separados por silencios
    de al menos gap segundos."""
    loud_level = np.percentile(levels, 99) + 1e-12
    sounding = np.nonzero(20 * np.log10(levels / loud_level + 1e-9) > floor)[0]
    if len(sounding) == 0:
        return []
    breaks = np.nonzero(np.diff(sounding) * ENVELOPE_HOP > gap)[0]
    firsts = np.concatenate([sounding[:1], sounding[breaks + 1]])
    lasts = np.concatenate([sounding[breaks], sounding[-1:]])
    spans = [(first * ENVELOPE_HOP, (last + 1) * ENVELOPE_HOP) for first, last in zip(firsts, lasts)]
    return [(max(0, start - PHRASE_LEAD), end + PHRASE_TAIL) for start, end in spans if end - start > shortest]


def _spectral_flux(audio, fs, window=1024, batch=4000):
    """Cuánto sube el espectro de un punto al siguiente: es alto en los ataques."""
    hop = int(ENVELOPE_HOP * fs)
    padded = np.pad(audio.mean(1), window // 2)
    frames = np.lib.stride_tricks.sliding_window_view(padded, window)[::hop]
    spectra = []
    for first in range(0, len(frames), batch):  # por partes, para acotar la memoria
        magnitude = np.abs(np.fft.rfft(frames[first : first + batch] * np.hanning(window)))
        spectra.append(np.log1p(100 * magnitude))
    rise = np.maximum(np.diff(np.concatenate(spectra), axis=0), 0)
    return np.concatenate([[0], rise.sum(1)])


def hits(audio, fs, longest=1.0, apart=0.08):
    """Tramos [(inicio, fin)] de cada ataque hasta el siguiente, como mucho de longest segundos. Dos ataques a menos de
    apart segundos son uno."""
    flux = _spectral_flux(audio, fs)
    if flux.max() <= 0:
        return []
    around = int(0.1 / ENVELOPE_HOP)
    local_mean = np.convolve(flux, np.ones(2 * around + 1) / (2 * around + 1), "same")
    threshold = 1.5 * local_mean + 0.1 * flux.max()
    spacing = int(apart / ENVELOPE_HOP)
    onsets = []
    for i, value in enumerate(flux):
        is_local_maximum = value == flux[max(0, i - spacing) : i + spacing + 1].max()
        is_apart = not onsets or i - onsets[-1] > spacing
        if value > threshold[i] and is_local_maximum and is_apart:
            onsets.append(i)
    starts = [max(0.0, onset * ENVELOPE_HOP - HIT_LEAD) for onset in onsets]
    ends = starts[1:] + [len(audio) / fs]
    return [(start, min(end, start + longest)) for start, end in zip(starts, ends)]


def _parse_pieces(text, base_name, levels, exact):
    """'gancho:12.3-14.5,20-20.8' a lista de Piece. El nombre es opcional."""
    pieces = []
    for number, item in enumerate(text.split(","), start=1):
        name, _, limits = item.strip().rpartition(":")
        start, end = map(float, limits.split("-"))
        if not exact:
            start, end = snap(levels, start), snap(levels, end)
        pieces.append(Piece(name or f"{base_name}_{number:02d}", start, end))
    return pieces


# ---------- corte y cambio de tempo ----------


def cut(audio, fs, start, end):
    """Tramo entre start y end (segundos), con fundidos para que no haga clic."""
    part = audio[max(0, int(start * fs)) : int(end * fs)].astype("f8")
    fade_in = min(int(FADE_IN * fs), len(part) // 2)
    fade_out = min(int(FADE_OUT * fs), len(part) // 2)
    part[:fade_in] *= np.linspace(0, 1, fade_in)[:, None]
    part[len(part) - fade_out :] *= (np.cos(np.linspace(0, np.pi, fade_out)) * 0.5 + 0.5)[:, None]
    return part


def stretch(audio, fs, tempo):
    """Cambia la duración sin cambiar el tono. tempo > 1 acorta.

    transients=mixed es obligatorio: con el valor por defecto de rubberband (crisp) un tono sostenido sale desafinado
    entre 27 y 50 cents. Medido con senos de 440 Hz y sierras de 220 Hz a tempo 1,25. Con mixed, 0,0."""
    ffmpeg = paths.ffmpeg()
    if not ffmpeg:
        raise RuntimeError("hace falta ffmpeg para estirar (variable FFMPEG o PATH)")
    rubberband = f"rubberband=tempo={tempo:.6f}:formant=preserved:pitchq=quality:transients=mixed"
    with tempfile.TemporaryDirectory(prefix="koni_slice_") as folder:
        source, stretched = os.path.join(folder, "in.wav"), os.path.join(folder, "out.wav")
        write(source, audio, fs)
        command = [ffmpeg, "-v", "error", "-i", source, "-af", rubberband]
        command += ["-ar", str(fs), "-c:a", "pcm_s24le", stretched]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        if result.returncode:
            raise RuntimeError(f"este ffmpeg no puede estirar (necesita rubberband): {result.stderr[-300:]}")
        return read(stretched)[0]


# ---------- línea de comandos ----------


def _choose_pieces(audio, fs, options):
    levels = envelope(audio, fs)
    base_name = os.path.splitext(os.path.basename(options.src))[0]
    if options.at:
        return _parse_pieces(options.at, base_name, levels, options.exact)
    if options.mode == "phrases":
        spans = phrases(levels, options.gap, options.floor)
    else:
        spans = hits(audio, fs, options.longest)
    last_allowed = options.end if options.end is not None else float("inf")
    inside = [(start, end) for start, end in spans if start >= options.start and end <= last_allowed]
    return [Piece(f"{base_name}_{number:03d}", *span) for number, span in enumerate(inside, start=1)]


def _validate(pieces, duration):
    if not pieces:
        sys.exit("no se ha encontrado nada que cortar")
    if len({piece.name for piece in pieces}) < len(pieces):
        sys.exit("hay nombres repetidos")
    for piece in pieces:
        if piece.end <= piece.start or piece.start >= duration:
            sys.exit(f"el tramo {piece.name} está vacío o fuera de la grabación")


def _parse_options():
    parser = argparse.ArgumentParser(prog="mastering slice", description="Cut a recording into samples")
    parser.add_argument("src")
    parser.add_argument("out", help="folder for the WAV files and slices.json")
    parser.add_argument("--mode", choices=["phrases", "hits"], default="phrases")
    parser.add_argument("--at", help="name:start-end,... in seconds")
    parser.add_argument("--exact", action="store_true", help="--at: do not move the limits")
    parser.add_argument("--gap", type=float, default=0.35, help="phrases: silence that separates two (s)")
    parser.add_argument("--floor", type=float, default=-38.0, help="phrases: level counted as silence (dB)")
    parser.add_argument("--longest", type=float, default=1.0, help="hits: maximum length (s)")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--from-bpm", type=float, help="tempo of the recording")
    parser.add_argument("--bpm", type=float, help="new tempo")
    parser.add_argument("--keep-level", action="store_true", help="do not bring each piece to -1 dBFS")
    options = parser.parse_args()
    if bool(options.from_bpm) != bool(options.bpm):
        parser.error("--from-bpm and --bpm go together")
    return options


def main():
    options = _parse_options()
    audio, sample_rate = read(options.src)
    pieces = _choose_pieces(audio, sample_rate, options)
    _validate(pieces, len(audio) / sample_rate)
    index_path = os.path.join(options.out, "slices.json")
    for path in [index_path, *(os.path.join(options.out, f"{piece.name}.wav") for piece in pieces)]:
        require_new_file(path)

    os.makedirs(options.out, exist_ok=True)
    slices = []
    for piece in pieces:
        sample = cut(audio, sample_rate, piece.start, piece.end)
        if options.bpm:
            sample = stretch(sample, sample_rate, options.bpm / options.from_bpm)
        gain = 1.0 if options.keep_level else PEAK_LEVEL / (np.abs(sample).max() + 1e-12)
        gain_db = 20 * float(np.log10(gain))
        seconds = len(sample) / sample_rate
        file_name = f"{piece.name}.wav"
        write(os.path.join(options.out, file_name), sample * gain, sample_rate)
        slices.append(
            {
                "file": file_name,
                "start": round(piece.start, 4),
                "end": round(piece.end, 4),
                "seconds": round(seconds, 4),
                "gain_db": round(gain_db, 1),
            }
        )
        print(f"  {piece.name:28} {piece.start:8.2f}-{piece.end:7.2f} s   dura {seconds:5.2f} s   {gain_db:+5.1f} dB")
    with open(index_path, "w", encoding="utf-8") as file:
        content = {"source": os.path.abspath(options.src), "bpm": options.bpm, "slices": slices}
        json.dump(content, file, indent=1, ensure_ascii=False)
    print(f"{len(slices)} trozos en {options.out}")

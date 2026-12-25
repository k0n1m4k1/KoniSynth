# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Coloca samples y pistas en el tiempo y los suma. El plan es un JSON, con rutas relativas a él:
#
#   {"bpm": 122, "tracks": [
#     {"name": "kick", "file": "kick.wav", "beats": [0, 1, 2, 3], "every": 4, "times": 8, "gain": -8},
#     {"name": "voice", "file": "hook.wav", "beats": [16], "gain": -10, "pan": 0.1, "fade_out": 0.3},
#     {"name": "pad", "file": "pad.wav", "at": [0], "gain": -18, "duck": {"by": "kick", "db": 6, "release": 0.15}}]}
#
#   beats, at          cuándo suena: pulsos desde 0 (necesita bpm) o segundos
#   every, times       repite la lista cada `every` pulsos (o segundos), `times` veces
#   gain, pan          dB, y de -1 (izquierda) a 1 (derecha)
#   start, end         tramo del fichero (s)
#   fade_in, fade_out  segundos
#   duck               baja `db` cada vez que suena la pista `by` y se recupera en unos `release` segundos
#
# No toca el sonido: los efectos, en KoniSynth. Si la suma pasa de -1 dBFS se baja entera, y se dice.
#
# Uso: python mastering mix plan.json mezcla.wav
import argparse
import json
import os
import sys

import numpy as np

from ..core.audio import lufs, read, resample, write
from ..core.files import require_new_file

MIX_RATE = 48000  # Hz
PEAK_CEILING_DB = -1.0
DUCK_ATTACK = 0.003  # segundos
TRACK_FIELDS = {
    "name", "file", "beats", "at", "every", "times", "gain", "pan", "start", "end", "fade_in", "fade_out", "duck",
}  # fmt: skip


def load(path):
    """Audio de un fichero a la frecuencia de la mezcla."""
    audio, sample_rate = read(path)
    return resample(audio, sample_rate, MIX_RATE).astype("f4")


def _peak_db(audio):
    return 20 * np.log10(np.abs(audio).max() + 1e-9)


def _to_samples(seconds):
    return int(round(seconds * MIX_RATE))


# ---------- plan ----------


def _validate(tracks):
    names = [track["name"] for track in tracks]
    if len(set(names)) < len(names):
        raise ValueError("hay dos pistas con el mismo nombre")
    for track in tracks:
        name = track["name"]
        if unknown := set(track) - TRACK_FIELDS:
            raise ValueError(f"{name}: campos desconocidos: {', '.join(sorted(unknown))}")
        if ("beats" in track) == ("at" in track):
            raise ValueError(f"{name}: hace falta beats o at (uno de los dos)")
        if "duck" in track and track["duck"]["by"] not in names:
            raise ValueError(f"{name}: duck.by no es ninguna pista: {track['duck']['by']}")


def _start_times(track, bpm):
    """Instantes (s) en los que empieza a sonar la pista."""
    if "beats" in track:
        if not bpm:
            raise ValueError(f"{track['name']}: beats necesita bpm")
        positions, unit = track["beats"], 60 / bpm
    else:
        positions, unit = track["at"], 1
    times = []
    for repetition in range(track.get("times", 1)):
        offset = repetition * track.get("every", 0)
        times += [(position + offset) * unit for position in positions]
    if not times or min(times) < 0:
        raise ValueError(f"{track['name']}: no suena nunca o empieza antes de 0")
    return sorted(times)


# ---------- audio ----------


def _prepare_clip(audio, track):
    """Tramo de la pista con sus fundidos, su nivel y su posición en el estéreo."""
    end = _to_samples(track["end"]) if "end" in track else None
    clip = audio[_to_samples(track.get("start", 0)) : end].copy()
    fade_in = min(_to_samples(track.get("fade_in", 0)), len(clip))
    fade_out = min(_to_samples(track.get("fade_out", 0)), len(clip))
    quarter_sine = np.pi / 2
    clip[:fade_in] *= np.sin(np.linspace(0, quarter_sine, fade_in, dtype="f4"))[:, None]
    clip[len(clip) - fade_out :] *= np.sin(np.linspace(quarter_sine, 0, fade_out, dtype="f4"))[:, None]
    pan = track.get("pan", 0.0)
    gain = 10 ** (track.get("gain", 0) / 20)
    return clip * np.array([gain * min(1, 1 - pan), gain * min(1, 1 + pan)], "f4")


def _duck_gain(trigger_times, duck, length):
    """Curva de ganancia que baja en cada disparo y se recupera de forma exponencial."""
    release = duck.get("release", 0.15)
    depth = 1 - 10 ** (-abs(duck.get("db", 6)) / 20)
    time = np.arange(int(5 * release * MIX_RATE)) / MIX_RATE
    dip = 1 - depth * np.exp(-time / release) * np.minimum(1, time / DUCK_ATTACK)
    gain = np.ones(length, "f4")
    for trigger in trigger_times:
        start = _to_samples(trigger)
        part = slice(start, min(length, start + len(dip)))
        gain[part] = np.minimum(gain[part], dip[: max(0, part.stop - start)])
    return gain


def mix(plan, folder="."):
    """Devuelve (mezcla, [(pista, veces que suena, LUFS, pico en dBFS)])."""
    tracks = [{"name": track["file"], **track} for track in plan["tracks"]]
    _validate(tracks)
    times = {track["name"]: _start_times(track, plan.get("bpm")) for track in tracks}
    sources = {file: load(os.path.join(folder, file)) for file in {track["file"] for track in tracks}}
    clips = {track["name"]: _prepare_clip(sources[track["file"]], track) for track in tracks}
    length = max(_to_samples(times[name][-1]) + len(clip) for name, clip in clips.items())

    total = np.zeros((length, 2), "f4")
    summary = []
    for track in tracks:
        name = track["name"]
        clip = clips[name]
        rendered = np.zeros((length, 2), "f4")
        for time in times[name]:
            start = _to_samples(time)
            rendered[start : start + len(clip)] += clip
        if duck := track.get("duck"):
            rendered *= _duck_gain(times[duck["by"]], duck, length)[:, None]
        summary.append((name, len(times[name]), lufs(rendered, MIX_RATE), _peak_db(rendered)))
        total += rendered
    return total, summary


def main():
    parser = argparse.ArgumentParser(
        prog="mastering mix", description="Place samples and stems on a timeline and add them"
    )
    parser.add_argument("plan", help="JSON (see the top of this file)")
    parser.add_argument("dst")
    options = parser.parse_args()
    require_new_file(options.dst)
    with open(options.plan, encoding="utf-8") as file:
        plan = json.load(file)
    try:
        audio, summary = mix(plan, os.path.dirname(os.path.abspath(options.plan)))
    except (ValueError, KeyError, TypeError) as error:
        sys.exit(f"plan no válido: {error}")

    for name, count, loudness, peak in summary:
        print(f"  {name:24} {count:4} veces   {loudness:6.1f} LUFS   pico {peak:+6.1f} dBFS")
    peak = _peak_db(audio)
    gain_db = min(0, PEAK_CEILING_DB - peak)
    write(options.dst, audio * 10 ** (gain_db / 20), MIX_RATE)
    lowered = f" (bajada entera {gain_db:.1f} dB para no recortar)" if gain_db < 0 else ""
    print(
        f"{options.dst}: {len(audio) / MIX_RATE:.1f} s, {lufs(audio, MIX_RATE) + gain_db:.1f} LUFS,"
        f" pico {peak + gain_db:+.1f} dBFS{lowered}"
    )

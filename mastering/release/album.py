# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Monta un disco a partir de los másteres de sus temas: pistas del álbum (cortes exactos de un montaje continuo), imagen
# de CD con .cue y singles. El plan es un JSON, con rutas relativas a él:
#
#   {"title": "...", "artist": "...", "songwriter": "...", "year": 2026, "genre": "Electronic",
#    "tracks": [{"file": "a.wav", "title": "..."}, {"file": "b.wav", "title": "...", "gap": -1.5, "gain": 0.5}]}
#
#   gap   segundos entre el final que se oye del tema anterior y el principio de este. 2 por defecto,
#         negativo = se solapan
#   gain  dB, para el nivel relativo entre temas
#
# No añade EQ ni limitador: los másteres llegan aprobados. Los cortes caen en bloques de CD (1/75 s), para que el álbum
# suene sin huecos y el .cue sea exacto. CD: 44,1 kHz, 16 bits, tramado triangular.
#
# Uso: python mastering album plan.json carpeta [--singles] [--no-cd]
import argparse
import json
import os
import re
import struct
import sys
import wave

import numpy as np

from ..core.audio import block_power, lu, lufs, resample, short_term, true_peak, write
from ..core.files import require_empty_folder
from ..create.mix import MIX_RATE, load

CD_RATE = 44100  # Hz
CD_FRAMES_PER_SECOND = 75
MIX_FRAME = MIX_RATE // CD_FRAMES_PER_SECOND  # muestras de un bloque de CD a la frecuencia del montaje
CD_FRAME = CD_RATE // CD_FRAMES_PER_SECOND
CD_MAX_MINUTES = 79.8
CD_MAX_TRACKS = 99
CD_MIN_TRACK_FRAMES = 4 * CD_FRAMES_PER_SECOND  # el Red Book exige pistas de 4 s como mínimo

DEFAULT_GAP = 2.0  # segundos
AUDIBLE_LEVEL = -40.0  # LUFS: por debajo, un final ya no se oye al enlazar con otro tema
SINGLE_AUDIBLE_LEVEL = -58.0  # un single acaba en silencio: se apura más
SINGLE_TAIL = 0.8  # segundos
SINGLE_FADE = 2.0  # segundos
PEAK_CEILING = -1.0  # dBTP
PEAK_TOLERANCE = 0.05  # dB: un máster a -1 dBTP exactos no provoca una bajada


# ---------- montaje ----------


def audible_end(audio, level, last_seconds=60.0):
    """Segundo en el que el tema deja de oírse: final del último bloque de 100 ms por encima de level (LUFS)."""
    first = max(0, len(audio) - int(last_seconds * MIX_RATE))
    loudness = lu(block_power(audio[first:], MIX_RATE, 0.1, 0.1))
    audible = np.nonzero(loudness > level)[0]
    if len(audible) == 0:
        return len(audio) / MIX_RATE
    end = first + int((audible[-1] + 1) * 0.1 * MIX_RATE)
    return min(len(audio), end) / MIX_RATE


def _load_songs(tracks, folder):
    songs = []
    for track in tracks:
        gain = np.float32(10 ** (track.get("gain", 0) / 20))
        songs.append(load(os.path.join(folder, track["file"])) * gain)
    return songs


def _start_positions(tracks, songs):
    """Muestra en la que empieza cada tema, siempre en un bloque de CD."""
    starts = [0]
    for previous_song, track in zip(songs, tracks[1:]):
        gap = track.get("gap", DEFAULT_GAP)
        start = starts[-1] + (audible_end(previous_song, AUDIBLE_LEVEL) + gap) * MIX_RATE
        frame = int(np.ceil(start / MIX_FRAME))
        earliest = starts[-1] // MIX_FRAME + CD_MIN_TRACK_FRAMES
        starts.append(max(frame, earliest) * MIX_FRAME)
    return starts


def _join(songs, starts):
    """Suma los temas en su sitio. La duración total es un número entero de bloques de CD."""
    length = max(start + len(song) for song, start in zip(songs, starts))
    whole_length = -(-length // MIX_FRAME) * MIX_FRAME
    disc = np.zeros((whole_length, 2), "f4")
    for song, start in zip(songs, starts):
        disc[start : start + len(song)] += song
    return disc


def _keep_headroom(disc):
    """Baja el disco entero si los solapes o las ganancias pasan del techo. Es un aviso: lo correcto es cambiar el
    plan."""
    peak = true_peak(disc)
    if peak <= PEAK_CEILING + PEAK_TOLERANCE:
        return disc
    gain_db = PEAK_CEILING - peak
    print(
        f"aviso: pico real {peak:+.1f} dBTP (másteres o solapes demasiado altos): el disco entero baja"
        f" {-gain_db:.1f} dB. Mejor revisar gain o gap"
    )
    return disc * np.float32(10 ** (gain_db / 20))


# ---------- ficheros ----------


def _safe_name(text):
    """Título sin los caracteres que Windows no admite en un nombre de fichero."""
    return re.sub(r'[<>:"/\\|?*]', "-", text).strip(" .")


def _riff_chunk(identifier, content):
    padding = b"\0" * (len(content) % 2)  # los bloques RIFF ocupan un número par de bytes
    return identifier + struct.pack("<I", len(content)) + content + padding


def _write_tags(path, tags):
    """Añade las etiquetas (LIST/INFO) al final del WAV y corrige el tamaño del RIFF."""
    entries = b"".join(
        _riff_chunk(key.encode(), str(value).encode("cp1252", "replace") + b"\0")
        for key, value in tags.items()
        if value
    )
    with open(path, "r+b") as file:
        file.seek(0, os.SEEK_END)
        file.write(_riff_chunk(b"LIST", b"INFO" + entries))
        size = file.tell()
        file.seek(4)
        file.write(struct.pack("<I", size - 8))


def _track_tags(plan, track, number=None):
    return {
        "INAM": track["title"],
        "IART": track.get("artist", plan["artist"]),
        "IMUS": plan.get("songwriter"),
        "IPRD": plan["title"],
        "ITRK": number,
        "ICRD": plan.get("year"),
        "IGNR": track.get("genre", plan.get("genre")),
        "ICMT": "Made with KoniSynth",
    }


def _write_single(path, song, tags):
    """Tema suelto, desde su propio máster: acaba cuando deja de oírse, con un fundido."""
    end = audible_end(song, SINGLE_AUDIBLE_LEVEL) + SINGLE_TAIL
    single = song[: int(end * MIX_RATE)].copy()
    fade_length = min(int(SINGLE_FADE * MIX_RATE), len(single))
    fade = np.cos(np.linspace(0, np.pi / 2, fade_length)) ** 2
    single[len(single) - fade_length :] *= fade.astype("f4")[:, None]
    write(path, single, MIX_RATE)
    _write_tags(path, tags)


# ---------- CD ----------


def _cue_time(sample):
    """Posición en minutos:segundos:bloques."""
    frame = round(sample / MIX_FRAME)
    seconds = frame // CD_FRAMES_PER_SECOND
    return f"{seconds // 60:02d}:{seconds % 60:02d}:{frame % CD_FRAMES_PER_SECOND:02d}"


def _cue_sheet(plan, audio_file, starts):
    def quoted(text):
        return '"' + str(text).replace('"', "'") + '"'

    lines = []
    if plan.get("genre"):
        lines.append(f"REM GENRE {quoted(plan['genre'])}")
    if plan.get("year"):
        lines.append(f"REM DATE {plan['year']}")
    lines.append('REM COMMENT "Made with KoniSynth"')
    lines.append(f"PERFORMER {quoted(plan['artist'])}")
    if plan.get("songwriter"):
        lines.append(f"SONGWRITER {quoted(plan['songwriter'])}")
    lines.append(f"TITLE {quoted(plan['title'])}")
    lines.append(f"FILE {quoted(audio_file)} WAVE")
    for number, (track, start) in enumerate(zip(plan["tracks"], starts), start=1):
        lines.append(f"  TRACK {number:02d} AUDIO")
        lines.append(f"    TITLE {quoted(track['title'])}")
        lines.append(f"    PERFORMER {quoted(track.get('artist', plan['artist']))}")
        if plan.get("songwriter"):
            lines.append(f"    SONGWRITER {quoted(plan['songwriter'])}")
        lines.append(f"    INDEX 01 {_cue_time(start)}")
    return "\r\n".join(lines) + "\r\n"


def _write_cd_audio(path, disc):
    """WAV de CD con tramado triangular de ±1 bit. Devuelve su pico real (dBTP)."""
    length = len(disc) // MIX_FRAME * CD_FRAME
    audio = resample(disc.astype("f8"), MIX_RATE, CD_RATE)[:length]
    random = np.random.default_rng(1)  # semilla fija: dos montajes iguales dan el mismo fichero
    dither = random.random(audio.shape) - random.random(audio.shape)
    integers = np.clip(np.round(audio * 32767 + dither), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(CD_RATE)
        wav.writeframes(integers.tobytes())
    return true_peak(audio.astype("f4"))


def _write_cd(folder, plan, disc, starts):
    os.makedirs(folder)
    name = _safe_name(plan["title"])
    audio_path = os.path.join(folder, f"{name}.wav")
    peak = _write_cd_audio(audio_path, disc)
    with open(os.path.join(folder, f"{name}.cue"), "w", encoding="cp1252", errors="replace", newline="") as file:
        file.write(_cue_sheet(plan, f"{name}.wav", starts))
    minutes = len(disc) / MIX_RATE / 60
    warning = "   AVISO: no cabe en un CD de 80 min" if minutes > CD_MAX_MINUTES else ""
    print(f"CD: {audio_path}, {minutes:.1f} min, pico real {peak:.1f} dBTP{warning}")


# ---------- línea de comandos ----------


def _load_plan(path):
    with open(path, encoding="utf-8") as file:
        plan = json.load(file)
    tracks = plan.get("tracks") or []
    has_names = "title" in plan and "artist" in plan
    has_files = all("file" in track and "title" in track for track in tracks)
    if not tracks or not has_names or not has_files:
        sys.exit("plan no válido: hacen falta title, artist y tracks, cada una con file y title")
    if len(tracks) > CD_MAX_TRACKS:
        sys.exit(f"un CD admite {CD_MAX_TRACKS} pistas")
    return plan


def _print_track(number, title, start, length, song):
    minutes, seconds = divmod(length / MIX_RATE, 60)
    loudest_moments = np.percentile(short_term(song, MIX_RATE), 95)
    print(
        f"{number:2}  {title[:28]:28} {_cue_time(start):>8} {int(minutes):4}:{seconds:02.0f}"
        f"   {lufs(song, MIX_RATE):6.1f} {loudest_moments:7.1f} {true_peak(song):5.1f}"
    )


def main():
    parser = argparse.ArgumentParser(
        prog="mastering album",
        description="Album tracks, singles and CD image with cue sheet from finished masters",
    )
    parser.add_argument("plan", help="JSON (see the top of this file)")
    parser.add_argument("out", help="new folder")
    parser.add_argument("--singles", action="store_true", help="also write each song with its own ending")
    parser.add_argument("--no-cd", action="store_true")
    options = parser.parse_args()

    plan = _load_plan(options.plan)
    require_empty_folder(options.out)
    tracks = plan["tracks"]
    songs = _load_songs(tracks, os.path.dirname(os.path.abspath(options.plan)))
    starts = _start_positions(tracks, songs)
    disc = _keep_headroom(_join(songs, starts))
    ends = [*starts[1:], len(disc)]

    album_folder = os.path.join(options.out, "Album")
    singles_folder = os.path.join(options.out, "Singles")
    os.makedirs(album_folder)
    if options.singles:
        os.makedirs(singles_folder)
    print(f" n  {'tema':28} {'entra':>8} {'dura':>7}   {'LUFS':>6} {'3 s p95':>7} {'dBTP':>5}")
    for number, (track, song, start, end) in enumerate(zip(tracks, songs, starts, ends), start=1):
        title = _safe_name(track["title"])
        path = os.path.join(album_folder, f"{number:02d} - {title}.wav")
        write(path, disc[start:end], MIX_RATE)
        _write_tags(path, _track_tags(plan, track, number))
        _print_track(number, track["title"], start, end - start, song)
        if options.singles:
            _write_single(os.path.join(singles_folder, f"{title}.wav"), song, _track_tags(plan, track))
    if not options.no_cd:
        _write_cd(os.path.join(options.out, "CD"), plan, disc, starts)
    print(f"álbum de {len(tracks)} pistas en {options.out}")

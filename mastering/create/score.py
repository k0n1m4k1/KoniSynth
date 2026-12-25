# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Escribe un MIDI (SMF tipo 1) a partir de una partitura en texto y comprueba las melodías. El MIDI se convierte en
# audio con render_stems (puente MCP) o con el diálogo de pistas de KoniSynth. La partitura es un JSON:
#
#   {"bpm": 122, "beats_per_bar": 4,
#    "chords": [[1, "E3+G3+B3"], [3, "A3+C4+E4"]],
#    "tracks": [
#      {"name": "bass", "preset": "Mono Bass 101",
#       "lines": [{"bar": 1, "notes": "E2:1 -:.5 G2:.5 B2:2 | A2:4 |", "repeat": 4, "velocity": 100}]},
#      {"name": "kit", "drums": true, "lines": [...]}]}
#
#   notes   altura[+altura...]:duración en pulsos. «-» es silencio. «|» cierra compás, y si no cuadra se para y
#           dice cuál. C4 = 60
#   chords  [compás, notas]. Solo sirve para avisar de las notas largas que chocan
#   preset  no va en el MIDI: se imprime la lista de pistas para render_stems
#
# Uso: python mastering score partitura.json tema.mid
import argparse
import json
import re
import sys
from typing import NamedTuple

from ..analysis import melody
from ..core.files import require_new_file

TICKS_PER_BEAT = 960
DRUM_CHANNEL = 9  # canal 10 de MIDI
MELODIC_CHANNELS = [channel for channel in range(16) if channel != DRUM_CHANNEL]
SEMITONES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
ACCIDENTALS = {"#": 1, "b": -1, "": 0}
REPEATED_NOTE_GAP = 0.01  # pulsos de separación entre dos notas seguidas de la misma altura


class Note(NamedTuple):
    """Nota con tiempos en pulsos desde el principio del tema."""

    start: float
    pitch: int
    duration: float
    velocity: int

    @property
    def end(self):
        return self.start + self.duration


# ---------- lectura de la partitura ----------


def pitch(text):
    """Número MIDI de "C4" (60), "F#3" o "Bb2"."""
    match = re.fullmatch(r"([A-G])([#b]?)(-?\d)", text)
    if match:
        letter, accidental, octave = match.groups()
        number = SEMITONES[letter] + ACCIDENTALS[accidental] + 12 * (int(octave) + 1)
        if 0 <= number <= 127:
            return number
    raise ValueError(f"nota no válida: {text}")


def parse(text, beats_per_bar=4):
    """'E2:1 -:.5 C4+E4:2 |' a ([(pulso, nota MIDI, duración)], pulsos que ocupa)."""
    position = 0.0
    bar = 0
    notes = []
    for token in text.split():
        if token == "|":
            bar += 1
            if abs(position - bar * beats_per_bar) > 1e-6:
                expected = bar * beats_per_bar
                raise ValueError(
                    f"el compás {bar} de «{text[:40]}» acaba en el pulso {position:g} y no en {expected:g}"
                )
            continue
        names, _, length = token.rpartition(":")
        if not names or float(length) <= 0:
            raise ValueError(f"falta la duración: {token}")
        duration = float(length)
        if names != "-":
            notes += [(position, pitch(name), duration) for name in names.split("+")]
        position += duration
    return notes, position


def _line_notes(line, beats_per_bar):
    """Notas de una línea, con sus repeticiones. Cada repetición empieza en un compás nuevo."""
    parsed, length = parse(line["notes"], beats_per_bar)
    bars = -(-round(length, 6) // beats_per_bar)
    first_beat = (line["bar"] - 1) * beats_per_bar
    transpose, velocity = line.get("transpose", 0), line.get("velocity", 90)
    notes = []
    for repetition in range(line.get("repeat", 1)):
        offset = first_beat + repetition * bars * beats_per_bar
        notes += [Note(offset + start, number + transpose, duration, velocity) for start, number, duration in parsed]
    return notes


def _shorten_repeated(notes):
    """Una nota acaba antes de que empiece la siguiente de su misma altura: si no, su note-off cortaría la nueva."""
    result = []
    last_index = {}
    for note in notes:
        previous_index = last_index.get(note.pitch)
        if previous_index is not None:
            previous = result[previous_index]
            if previous.end > note.start:
                duration = max(REPEATED_NOTE_GAP, note.start - previous.start - REPEATED_NOTE_GAP)
                result[previous_index] = previous._replace(duration=duration)
        last_index[note.pitch] = len(result)
        result.append(note)
    return result


def track_notes(track, beats_per_bar):
    """Notas de una pista, ordenadas."""
    notes = []
    for line in track["lines"]:
        notes += _line_notes(line, beats_per_bar)
    if not notes:
        raise ValueError(f"{track['name']}: sin notas")
    for note in notes:
        if note.start < 0 or not 0 <= note.pitch <= 127 or not 1 <= note.velocity <= 127:
            raise ValueError(f"{track['name']}: nota, velocidad o compás fuera de rango")
    return _shorten_repeated(sorted(notes))


# ---------- escritura del MIDI ----------


def _variable_length(number):
    """Entero de longitud variable de MIDI: 7 bits por byte, con el bit alto en todos menos el último."""
    encoded = [number & 0x7F]
    while number := number >> 7:
        encoded.insert(0, number & 0x7F | 0x80)
    return bytes(encoded)


def _track_chunk(events):
    """events: [(tick, orden dentro del tick, mensaje)]."""
    body = b""
    previous = 0
    for tick, _, message in sorted(events, key=lambda event: event[:2]):
        body += _variable_length(tick - previous) + message
        previous = tick
    body += b"\x00\xff\x2f\x00"  # fin de pista
    return b"MTrk" + len(body).to_bytes(4, "big") + body


def _tempo_chunk(bpm, beats_per_bar):
    microseconds_per_beat = round(60_000_000 / bpm)
    tempo = b"\xff\x51\x03" + microseconds_per_beat.to_bytes(3, "big")
    # denominador 2^2 = negras, 24 relojes por pulso, 8 fusas por negra
    time_signature = b"\xff\x58\x04" + bytes([beats_per_bar, 2, 24, 8])
    return _track_chunk([(0, 0, tempo), (0, 1, time_signature)])


def _notes_chunk(name, channel, notes):
    encoded_name = name.encode()
    events = [(0, 0, b"\xff\x03" + _variable_length(len(encoded_name)) + encoded_name)]
    for note in notes:
        # en un mismo tick, los note-off van antes que los note-on
        events.append((round(note.end * TICKS_PER_BEAT), 1, bytes([0x80 | channel, note.pitch, 0])))
        events.append((round(note.start * TICKS_PER_BEAT), 2, bytes([0x90 | channel, note.pitch, note.velocity])))
    return _track_chunk(events)


def smf(score):
    """Bytes del fichero MIDI."""
    beats_per_bar = score.get("beats_per_bar", 4)
    chunks = [_tempo_chunk(score["bpm"], beats_per_bar)]
    melodic_count = 0
    for track in score["tracks"]:
        if track.get("drums"):
            channel = DRUM_CHANNEL
        else:
            channel = MELODIC_CHANNELS[melodic_count % len(MELODIC_CHANNELS)]
            melodic_count += 1
        chunks.append(_notes_chunk(track["name"], channel, track_notes(track, beats_per_bar)))
    header = (1).to_bytes(2, "big") + len(chunks).to_bytes(2, "big") + TICKS_PER_BEAT.to_bytes(2, "big")
    return b"MThd" + len(header).to_bytes(4, "big") + header + b"".join(chunks)


# ---------- revisión de las melodías ----------


def _chord_finder(score):
    """Función que da las clases de altura (0-11) del acorde que suena en un segundo dado."""
    seconds_per_bar = score.get("beats_per_bar", 4) * 60 / score["bpm"]
    changes = []
    for bar, names in score.get("chords", []):
        changes.append(((bar - 1) * seconds_per_bar, frozenset(pitch(name) % 12 for name in names.split("+"))))
    changes.sort(key=lambda change: change[0])

    def chord_at(time):
        sounding = frozenset()
        for start, chord in changes:
            if start <= time + 1e-6:
                sounding = chord
        return sounding

    return chord_at


def _describe_melody(notes, score):
    seconds_per_beat = 60 / score["bpm"]
    seconds_per_bar = seconds_per_beat * score.get("beats_per_bar", 4)
    timed = [(note.start * seconds_per_beat, note.pitch, note.duration * seconds_per_beat) for note in notes]
    measures = melody.stats(timed)
    text = (
        f"   tesitura {measures['range']:2}   semitonos {measures['semis']:3.0f} %"
        f"   repetición {measures['repeat']:3.0f} %"
    )
    unresolved, _ = melody.clashes(timed, _chord_finder(score))
    if unresolved:
        places = [f"compás {int(start / seconds_per_bar) + 1} (MIDI {number})" for start, number, _ in unresolved[:6]]
        text += "   chocan con el acorde: " + ", ".join(places)
    return text


def _print_report(score):
    """Una línea por pista. Devuelve (último pulso, lista de pistas para render_stems)."""
    last_beat = 0
    render_tracks = []
    for index, track in enumerate(score["tracks"]):
        notes = track_notes(track, score.get("beats_per_bar", 4))
        last_beat = max(last_beat, max(note.end for note in notes))
        render_track = {"track": index}
        if "preset" in track:
            render_track["preset"] = track["preset"]
        render_tracks.append(render_track)
        details = "" if track.get("drums") else _describe_melody(notes, score)
        print(f"  {index:2} {track['name']:20} {len(notes):5} notas{details}")
    return last_beat, render_tracks


def main():
    parser = argparse.ArgumentParser(
        prog="mastering score", description="Write a MIDI file from a text score and check its melodies"
    )
    parser.add_argument("score", help="JSON (see the top of this file)")
    parser.add_argument("dst")
    options = parser.parse_args()
    require_new_file(options.dst)
    with open(options.score, encoding="utf-8") as file:
        score = json.load(file)
    try:
        content = smf(score)
        last_beat, render_tracks = _print_report(score)
    except (ValueError, KeyError, TypeError) as error:
        sys.exit(f"partitura no válida: {error}")
    with open(options.dst, "wb") as file:
        file.write(content)
    bars = -(-last_beat // score.get("beats_per_bar", 4))
    print(f"{options.dst}: {bars:g} compases, {last_beat * 60 / score['bpm']:.1f} s")
    print("render_stems tracks:", json.dumps(render_tracks, ensure_ascii=False))

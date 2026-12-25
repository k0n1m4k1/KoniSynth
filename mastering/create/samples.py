# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Índice y búsqueda de una colección de samples del usuario, por ejemplo las expansiones de MPC:
# "Género-Tipo-Nombre.WAV" y los instrumentos multimuestra "Inst-Familia-Nombre-NNN Nota[ vel].WAV", con NNN = nota
# MIDI. Los samples no se copian: el índice (TSV) guarda la ruta y el audio se queda donde está. Se usan para componer,
# nunca se distribuyen.
#
# Uso: python mastering samples index <carpeta> <indice.tsv>
#      python mastering samples find <indice.tsv> <palabras...> [--type Kick] [--max 20]
import argparse
import os
import re
import wave
from collections import Counter

from ..core.files import require_new_file

COLUMNS = ["path", "pack", "genre", "type", "name", "note", "vel", "dur", "fs", "ch"]
AUDIO_EXTENSIONS = (".wav", ".aif", ".aiff")
MULTISAMPLE_NAME = re.compile(
    r"Inst-(?P<family>[^-]+)-(?P<name>.+?)-(?P<note>\d{3}) [A-G][b#]?-?\d(?: (?P<velocity>\d+))?$"
)


# ---------- creación del índice ----------


def parse(file_name):
    """(género, tipo, nombre, nota MIDI, capa de velocidad) a partir del nombre del fichero. Lo que no consta va
    vacío."""
    base = os.path.splitext(file_name)[0]
    if multisample := MULTISAMPLE_NAME.match(base):
        velocity = multisample["velocity"] or ""
        return "Inst", multisample["family"], multisample["name"], multisample["note"], velocity
    parts = base.split("-", 2)
    genre = parts[0] if len(parts) == 3 else ""
    kind = parts[-2] if len(parts) >= 2 else ""
    return genre, kind, parts[-1].strip(), "", ""


def _wav_header(path):
    """(duración en s, frecuencia de muestreo, canales), o ceros en un WAV en coma flotante o con cabecera no
    estándar."""
    try:
        with wave.open(path) as wav:
            return wav.getnframes() / wav.getframerate(), wav.getframerate(), wav.getnchannels()
    except (wave.Error, EOFError, OSError, ZeroDivisionError):
        return 0.0, 0, 0


def _is_sample(file_name):
    lowered = file_name.lower()
    return lowered.endswith(AUDIO_EXTENSIONS) and not lowered.startswith("project preview")


def index(root):
    """Filas del índice, en el orden de COLUMNS, con los samples que hay por debajo de root."""
    rows = []
    seen = set()
    for folder, _, files in os.walk(root):
        if "[Previews]" in folder:
            continue  # vistas previas de kits: mezclas, no sonidos sueltos
        for file_name in filter(_is_sample, files):
            path = os.path.join(folder, file_name)
            identity = (file_name.lower(), os.path.getsize(path))
            if identity in seen:
                continue  # los kits de las plantillas repiten los mismos ficheros
            seen.add(identity)
            top_folder = os.path.relpath(path, root).split(os.sep)[0]
            pack = top_folder.split(".")[-1]
            duration, sample_rate, channels = _wav_header(path)
            rows.append([path, pack, *parse(file_name), f"{duration:.3f}", str(sample_rate), str(channels)])
    return rows


# ---------- búsqueda ----------


def load(tsv):
    """Índice como lista de {columna: texto}."""
    with open(tsv, encoding="utf-8") as file:
        header, *lines = file.read().splitlines()
    columns = header.split("\t")
    return [dict(zip(columns, line.split("\t"))) for line in lines]


def find(rows, words=(), type=None, genre=None, pack=None, maxdur=None):
    """Samples que contienen todas las palabras y cumplen los filtros. maxdur en segundos."""

    def matches(row):
        text = " ".join((row["genre"], row["type"], row["name"], row["pack"])).lower()
        if any(word.lower() not in text for word in words):
            return False
        if type and row["type"].lower() != type.lower():
            return False
        if genre and row["genre"].lower() != genre.lower():
            return False
        if pack and pack.lower() not in row["pack"].lower():
            return False
        return maxdur is None or float(row["dur"]) <= maxdur

    return [row for row in rows if matches(row)]


def instrument(rows, name):
    """Zonas de un instrumento multimuestra: {nota MIDI: ruta}, con la capa de velocidad más alta de cada nota."""
    zones = {}
    for row in rows:
        if row["genre"] == "Inst" and row["name"] == name and row["note"]:
            note, velocity = int(row["note"]), int(row["vel"] or 127)
            if note not in zones or velocity > zones[note][0]:
                zones[note] = (velocity, row["path"])
    return {note: path for note, (_, path) in sorted(zones.items())}


# ---------- línea de comandos ----------


def _format_counts(values, most_common):
    return ", ".join(f"{value} {count}" for value, count in Counter(values).most_common(most_common))


def _write_index(root, output):
    require_new_file(output)
    rows = index(root)
    os.makedirs(os.path.dirname(os.path.abspath(output)), exist_ok=True)
    with open(output, "w", encoding="utf-8", newline="\n") as file:
        for row in [COLUMNS, *rows]:
            file.write("\t".join(row) + "\n")
    print(f"{len(rows)} samples")
    print("tipos:", _format_counts([row[3] for row in rows], 25))
    print("géneros:", _format_counts([row[2] for row in rows], 30))


def _print_instruments(rows):
    zones = Counter((row["type"], row["name"]) for row in rows if row["genre"] == "Inst")
    for (family, name), count in sorted(zones.items()):
        print(f"{family:10s} {name:32s} {count:3d} zonas")


def main():
    parser = argparse.ArgumentParser(prog="mastering samples", description="Index / search a user sample collection")
    commands = parser.add_subparsers(dest="command", required=True)
    index_parser = commands.add_parser("index")
    index_parser.add_argument("root")
    index_parser.add_argument("out")
    find_parser = commands.add_parser("find")
    find_parser.add_argument("tsv")
    find_parser.add_argument("words", nargs="*")
    find_parser.add_argument("--type")
    find_parser.add_argument("--genre")
    find_parser.add_argument("--max", type=int, default=25)
    find_parser.add_argument("--inst", action="store_true", help="list multisampled instruments")
    options = parser.parse_args()

    if options.command == "index":
        _write_index(options.root, options.out)
        return
    rows = load(options.tsv)
    if options.inst:
        _print_instruments(rows)
        return
    for row in find(rows, options.words, options.type, options.genre)[: options.max]:
        print(f"{row['dur']:>7}s  {row['genre']:12s} {row['type']:8s} {row['name']:30s}  {row['path']}")

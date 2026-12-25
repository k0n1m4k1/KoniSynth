# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Medidas de melodía y choques con la armonía, para revisar una composición antes de escucharla.
#
# notes es una lista de (inicio en s, nota MIDI, duración en s[, velocidad]). Los choques se miden en milisegundos y no
# en pulsos: la misma nota de paso dura lo mismo a 80 BPM en negras que a 160 BPM a medio tiempo.
#
# Sin dependencias del resto del paquete: el puente MCP lo carga como fichero suelto.

MINOR_PENTATONIC = (0, 3, 5, 7, 10)  # semitonos desde la tónica. Las mayores relativas tienen las mismas notas
PENTATONICS = [{(root + step) % 12 for step in MINOR_PENTATONIC} for root in range(12)]
MOTIF_LENGTH = 4  # intervalos seguidos que cuentan como un mismo giro


def _percent_repeated(items):
    """Porcentaje de elementos que ya habían salido antes en la lista."""
    seen = set()
    repeated = 0
    for item in items:
        if item in seen:
            repeated += 1
        seen.add(item)
    return 100 * repeated / max(1, len(items))


def stats(notes):
    """Medidas de una melodía:
    penta   % del tiempo dentro de la pentatónica que mejor encaja
    semis   % de semitonos entre los pasos de 1 o 2 semitonos
    range   tesitura en semitonos
    repeat  % de giros de 4 intervalos que ya habían sonado"""
    if len(notes) < 2:
        return dict(penta=0.0, semis=0.0, range=0, repeat=0.0, n=len(notes))
    ordered = sorted(notes)
    pitches = [note[1] for note in ordered]
    durations = [note[2] for note in ordered]

    time_inside = []
    for scale in PENTATONICS:
        inside = [duration for pitch, duration in zip(pitches, durations) if pitch % 12 in scale]
        time_inside.append(sum(inside))

    intervals = [following - pitch for pitch, following in zip(pitches, pitches[1:])]
    steps = [abs(interval) for interval in intervals if abs(interval) in (1, 2)]
    motifs = [tuple(intervals[i : i + MOTIF_LENGTH]) for i in range(len(intervals) - MOTIF_LENGTH + 1)]
    return dict(
        penta=100 * max(time_inside) / sum(durations),
        semis=100 * steps.count(1) / max(1, len(steps)),
        range=max(pitches) - min(pitches),
        repeat=_percent_repeated(motifs),
        n=len(ordered),
    )


def judge(measures):
    """Comentario corto sobre el resultado de stats. Objetivos: semitonos 20-35 % y pentatónica hasta el 75 % (la música
    tonal da 65-90 % porque las notas del acorde de tónica caen dentro, y por encima del 80 % suena a pentatónica)."""
    remarks = []
    if measures["semis"] < 20:
        remarks.append("pocos semitonos: previsible")
    if measures["semis"] > 45:
        remarks.append("muy cromática: suena a escala, no a gancho")
    if measures["penta"] > 80:
        remarks.append("casi pentatónica")
    if measures["repeat"] > 70:
        remarks.append("se repite mucho")
    return ", ".join(remarks) or "bien"


def _is_semitone_away(pitch, chord):
    return any((pitch - tone) % 12 in (1, 11) for tone in chord)


def _resolves(note, following, chord_at, step_ms):
    """La nota pasa pronto y por grado (1 o 2 semitonos) a una nota del acorde."""
    end = note[0] + note[2]
    is_soon = following[0] - end < step_ms / 1000
    is_step = 1 <= abs(following[1] - note[1]) <= 2
    return is_soon and is_step and following[1] % 12 in chord_at(following[0] + 0.01)


def clashes(notes, chord_at, min_ms=300, step_ms=500):
    """Notas de al menos min_ms, ajenas al acorde y a un semitono de alguna de las suyas. Devuelve (choques, tensiones
    resueltas): las que resuelven por grado a una nota del acorde en menos de step_ms no son choques.

    chord_at(t) da el conjunto de clases de altura (0-11) del acorde que suena en el segundo t."""
    ordered = sorted(notes)
    unresolved = []
    resolved = []
    for i, note in enumerate(ordered):
        start, pitch, duration = note[:3]
        if duration * 1000 < min_ms:
            continue
        chord = chord_at(start + duration / 2)
        if pitch % 12 in chord or not _is_semitone_away(pitch, chord):
            continue
        has_following = i + 1 < len(ordered)
        if has_following and _resolves(note, ordered[i + 1], chord_at, step_ms):
            resolved.append((start, pitch))
        else:
            unresolved.append((start, pitch, duration))
    return unresolved, resolved

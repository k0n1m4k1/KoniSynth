# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Salidas separadas de la Drum Machine (Engines/DrumOutputs.h), en los diez kits:
# - apagadas, no llega nada a las pistas aunque el DAW las tenga abiertas;
# - encendidas, cada instrumento sale por la suya, la mezcla queda vacía y todas juntas suman lo mismo que la mezcla;
# - encendidas y con las pistas cerradas, todo sigue en la mezcla.
# Las ROM son las reconstruidas de development-roms. Las de la TR-909 y el SDS-V son un seno
import os
import tempfile

import numpy as np

from common import Checker, RENDERS, ROOT, analysis, render

c = Checker('salidas separadas')
DEVELOPMENT_ROMS = os.path.join(ROOT, 'development-roms')
NUM_OUTPUTS = 12
SPACING = 0.15        # segundos entre golpes
START_TOLERANCE = 0.02
SOUNDING = 1e-4       # nivel a partir del cual una pista suena
MAX_DIFFERENCE = -90  # dB respecto al pico de la mezcla: solo redondeo

# drumModel y golpes, en orden: (nota, salida). Un instrumento por salida, cada uno el primero que suena en la suya.
# PAiA: la caja dispara también el tom, que por eso va antes
KITS = {
    'Mini Pops 7': (0, [(36, 1), (38, 2), (42, 3), (46, 4), (54, 5), (56, 6), (62, 7), (60, 8), (75, 9), (37, 10),
                        (73, 11), (58, 12)]),
    'PAiA 3750': (1, [(36, 1), (48, 3), (38, 2), (64, 4), (75, 5), (76, 6)]),
    'CR-78': (2, [(36, 1), (38, 2), (37, 3), (42, 4), (49, 5), (70, 6), (75, 7), (60, 8), (61, 9), (64, 10), (56, 11),
                  (54, 12)]),
    'TR-808': (3, [(36, 1), (38, 2), (43, 3), (47, 4), (50, 5), (37, 6), (39, 7), (56, 8), (49, 9), (46, 10),
                   (42, 11)]),
    'DMX': (4, [(36 + 3 * column, column + 1) for column in range(8)]),
    'TR-606': (5, [(36, 1), (38, 2), (41, 3), (48, 4), (49, 5), (46, 6), (42, 7)]),
    'SDS-V': (6, [(36, 1), (38, 2), (50, 3), (47, 4), (41, 5), (42, 6), (49, 7)]),
    'TR-909': (7, [(36, 1), (38, 2), (41, 3), (45, 4), (48, 5), (37, 6), (39, 7), (42, 8), (49, 9), (51, 10)]),
    'TR-707': (8, [(36, 1), (38, 2), (41, 3), (45, 4), (48, 5), (37, 6), (39, 7), (42, 8), (49, 9), (51, 10)]),
    'TR-727': (9, [(60, 1), (62, 2), (64, 3), (65, 4), (66, 5), (67, 6), (69, 7), (71, 8), (73, 9), (74, 10)]),
}


def write_sine_roms(chips, size):
    """Una ROM con un seno por cada nombre: el motor las reconoce por el tamaño y el nombre."""
    folder = tempfile.mkdtemp()
    angles = 2 * np.pi * np.arange(size) / 32
    data = bytes(np.round(127.5 + 100 * np.sin(angles)).astype(np.uint8))
    for chip in chips:
        with open(os.path.join(folder, chip + '.bin'), 'wb') as rom:
            rom.write(data)
    return folder


def render_kit(model, hits, is_separate, has_open_outputs):
    """Devuelve la mezcla (muestras, 2), las pistas (muestras, 12, 2) y la frecuencia de muestreo."""
    notes = ['%d:%.2f:0.05:90' % (note, index * SPACING) for index, (note, _) in enumerate(hits)]
    arguments = ['--param=drumModel=%d' % model, '--param=drumPattern=0', '--param=dmxNoteMap=1',
                 '--prop=drumSeparate=%d' % is_separate, '--outs' if has_open_outputs else '--stereo']
    name = 'drum_outputs_%d_%d_%d.wav' % (model, is_separate, has_open_outputs)
    render(arguments, len(hits) * SPACING + 1.0, notes, name, 'Drum Machine')
    signal, rate = analysis.read_wav(os.path.join(RENDERS, name))
    mix = signal[:, :2]
    tracks = signal[:, 2:].reshape(len(signal), -1, 2)
    return mix, tracks, rate


def first_sound(track, rate):
    """Segundo en que empieza a sonar una pista, o None."""
    sounding = np.flatnonzero(np.abs(track).max(axis=1) > SOUNDING)
    return sounding[0] / rate if len(sounding) else None


def misplaced_hits(tracks, hits, rate):
    """Golpes que no empiezan en su pista a su tiempo."""
    wrong = []
    for index, (note, output) in enumerate(hits):
        start = first_sound(tracks[:, output - 1], rate)
        if start is None or abs(start - index * SPACING) > START_TOLERANCE:
            wrong.append((note, output, start))
    return wrong


def unexpected_tracks(tracks, hits):
    """Pistas que suenan sin que les toque ningún instrumento."""
    used = {output for _, output in hits}
    return [output for output in range(1, NUM_OUTPUTS + 1)
            if output not in used and np.abs(tracks[:, output - 1]).max() > 0.0]


def difference(signal, reference):
    """Mayor diferencia, en dB respecto al pico de la referencia."""
    ratio = np.abs(signal - reference).max() / np.abs(reference).max()
    return 20 * np.log10(max(ratio, 1e-12))


def check_kit(kit, model, hits):
    mix, silent_tracks, rate = render_kit(model, hits, is_separate=False, has_open_outputs=True)
    c.check(silent_tracks.shape[1] == NUM_OUTPUTS and np.abs(silent_tracks).max() == 0.0,
            '%s, apagadas: nada en las %d pistas' % (kit, silent_tracks.shape[1]))

    empty_mix, tracks, rate = render_kit(model, hits, is_separate=True, has_open_outputs=True)
    c.check(np.abs(empty_mix).max() == 0.0, '%s, encendidas: la mezcla queda vacía' % kit)
    wrong = misplaced_hits(tracks, hits, rate)
    c.check(not wrong, '%s: cada instrumento en su pista y a su tiempo %s' % (kit, wrong or ''))
    extra = unexpected_tracks(tracks, hits)
    c.check(not extra, '%s: ninguna otra pista suena %s' % (kit, extra or ''))
    sum_difference = difference(tracks.sum(axis=1), mix)
    c.check(sum_difference < MAX_DIFFERENCE, '%s: las pistas suman la mezcla (%.0f dB)' % (kit, sum_difference))

    closed_mix, _, _ = render_kit(model, hits, is_separate=True, has_open_outputs=False)
    closed_difference = difference(closed_mix, mix)
    c.check(closed_difference < MAX_DIFFERENCE,
            '%s, pistas cerradas: todo en la mezcla (%.0f dB)' % (kit, closed_difference))


os.environ['KONI_DMX_ROMS'] = os.path.join(DEVELOPMENT_ROMS, 'DMX')
os.environ['KONI_TR707_ROMS'] = os.path.join(DEVELOPMENT_ROMS, 'TR-707')
os.environ['KONI_TR727_ROMS'] = os.path.join(DEVELOPMENT_ROMS, 'TR-727')
os.environ['KONI_TR909_ROMS'] = write_sine_roms(('c42', 'c43', 'c44'), 32768)
os.environ['KONI_SDSV_ROMS'] = write_sine_roms(('hihat', 'cymbal'), 4096)

for kit_name, (drum_model, kit_hits) in KITS.items():
    check_kit(kit_name, drum_model, kit_hits)

raise SystemExit(c.summary())

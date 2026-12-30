# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Simmons SDS-V dentro del plugin (Engines/Sdsv.h y DrumMachine.h). El modelo de cada módulo lo prueba sdsvtest
# (KoniBench). Aquí, lo que depende de la Drum Machine: qué suena sin sus EPROM, el mapa de teclas, las memorias, los
# mandos del mezclador, la salida estéreo, el pedal, la fuerza de los golpes, los ritmos y el nivel del kit.
# KoniSynth no incluye las EPROM: la prueba escribe un seno en cada una
import os
import tempfile

import numpy as np
from scipy.signal import lfilter

from common import Checker, RENDERS, analysis, render

c = Checker('SDS-V')
CHIP_SIZE = 4096
STEPS_PER_CYCLE = 32  # del seno escrito en las EPROM

TR808 = 3
SDSV = 6

BASS, RIM_SHOT, SNARE, LOW_TOM, CLOSED_HAT, PEDAL, OPEN_HAT = 36, 37, 38, 41, 42, 44, 46
MEDIUM_TOM, CYMBAL, HIGH_TOM, BELL = 47, 49, 50, 53
ANALOG_NOTES = {'bombo': BASS, 'rim shot': RIM_SHOT, 'caja': SNARE, 'tom grave': LOW_TOM, 'tom medio': MEDIUM_TOM,
                'tom agudo': HIGH_TOM}
EPROM_NOTES = {'charles cerrado': CLOSED_HAT, 'pedal': PEDAL, 'charles abierto': OPEN_HAT, 'platillo': CYMBAL,
               'campana': BELL}

LEVEL_TOLERANCE = 1.5  # dB frente a la TR-808


def write_sine_chips(folder):
    angles = 2 * np.pi * np.arange(CHIP_SIZE) / STEPS_PER_CYCLE
    data = bytes(np.round(128 + 100 * np.sin(angles)).astype(np.uint8))
    for name in ('hihat', 'cymbal'):
        with open(os.path.join(folder, name + '.bin'), 'wb') as chip:
            chip.write(data)


def play(notes, *parameters, seconds=1.0, model=SDSV):
    """Devuelve los dos canales, como (muestras, 2), y la frecuencia de muestreo."""
    arguments = ['--stereo', '--param=drumModel=%d' % model]
    if not any(parameter.startswith('drumPattern=') for parameter in parameters):
        arguments.append('--param=drumPattern=0')
    arguments += ['--param=' + parameter for parameter in parameters]
    name = 'sdsv.wav'
    render(arguments, seconds, notes, name, 'Drum Machine')
    return analysis.read_wav(os.path.join(RENDERS, name))


def strike(note, *parameters, velocity=90, seconds=1.0):
    signal, _ = play(['%d:0:0.1:%d' % (note, velocity)], *parameters, seconds=seconds)
    return signal


def peak(signal):
    return float(np.abs(signal).max())


def level_db(signal):
    return 10 * np.log10(np.mean(np.square(signal)) + 1e-20)


def seconds_above(signal, rate, below_peak_db):
    """Segundos hasta que la señal baja del todo de ese nivel respecto a su pico."""
    threshold = peak(signal) * 10 ** (below_peak_db / 20)
    return np.flatnonzero(np.abs(signal).max(axis=1) > threshold)[-1] / rate


def loudness_weighting(signal):
    """Ponderación K a 48 kHz (ITU-R BS.1770)."""
    shelf = lfilter((1.53512485958697, -2.69169618940638, 1.19839281085285),
                    (1, -1.69065929318241, 0.73248077421585), signal)
    return lfilter((1.0, -2.0, 1.0), (1, -1.99004745483398, 0.99007225036621), shelf)


def kit_level(model, notes):
    """Nivel medio, en dB, de los 0,4 s siguientes a cada golpe."""
    powers = []
    for note in notes:
        signal, rate = play(['%d:0.05:0.05:90' % note], seconds=0.6, model=model)
        weighted = loudness_weighting(signal[int(0.05 * rate):int(0.45 * rate), 0])
        powers.append(np.mean(np.square(weighted)))
    return 10 * np.log10(np.mean(powers))


# Sin sus EPROM: suena lo analógico y callan el charles y el platillo
os.environ['KONI_SDSV_ROMS'] = tempfile.mkdtemp()
for sound, midi_note in ANALOG_NOTES.items():
    c.check(peak(strike(midi_note)) > 0.01, 'sin EPROM: suena %s' % sound)
silent = play(['%d:%.1f:0.1:100' % (midi_note, 0.2 * index) for index, midi_note in enumerate(EPROM_NOTES.values())],
              seconds=1.5)[0]
c.check(peak(silent) == 0.0, 'sin EPROM: charles y platillo en silencio')
c.check(peak(strike(39)) == 0.0, 'nota 39: sin instrumento, silencio')

chips_folder = tempfile.mkdtemp()
write_sine_chips(chips_folder)
os.environ['KONI_SDSV_ROMS'] = chips_folder
for sound, midi_note in EPROM_NOTES.items():
    c.check(peak(strike(midi_note)) > 0.003, 'con EPROM: suena %s' % sound)

# El charles cerrado dura menos, y corta al abierto que sonaba
open_hat, sample_rate = play(['%d:0:0.1:90' % OPEN_HAT], seconds=2.0)
closed_hat, _ = play(['%d:0:0.1:90' % CLOSED_HAT], seconds=2.0)
open_seconds = seconds_above(open_hat, sample_rate, -40)
closed_seconds = seconds_above(closed_hat, sample_rate, -40)
c.check(closed_seconds < 0.5 * open_seconds,
        'charles a -40 dB: cerrado %.0f ms, abierto %.0f ms' % (1000 * closed_seconds, 1000 * open_seconds))

# Memorias: la 2 parte del sonido de fábrica, la 1 no obedece a sus mandos y la 2 sí
factory = strike(BASS)
c.check(np.array_equal(factory, strike(BASS, 'sdsvBassMemory=1')), 'memoria 2 sin tocar: igual que la de fábrica')
c.check(np.array_equal(factory, strike(BASS, 'sdsvBass2Tone=0.5')), 'memoria 1: no obedece a los mandos')
c.check(not np.array_equal(factory, strike(BASS, 'sdsvBassMemory=1', 'sdsvBass2Tone=0.5')), 'memoria 2: obedece')
for memory_index in (2, 3):
    changed = strike(BASS, 'sdsvBassMemory=%d' % memory_index)
    c.check(not np.array_equal(factory, changed), 'memoria %d: otro sonido' % (memory_index + 1))

# Mezclador: sens solo afecta a los pads y vol solo a la salida Mix
c.check(np.array_equal(factory, strike(BASS, 'sdsvBassSens=0')), 'sens a cero: las teclas suenan igual')
c.check(peak(strike(BASS, 'sdsvBassVol=0')) == 0.0, 'vol a cero en Mix: silencio')
stereo = strike(BASS, 'sdsvOutput=1')
c.check(np.array_equal(stereo, strike(BASS, 'sdsvOutput=1', 'sdsvBassVol=0')), 'vol a cero en Stereo: igual')
c.check(np.array_equal(factory[:, 0], factory[:, 1]), 'Mix: mono')
for sound, midi_note, is_left in (('tom agudo', HIGH_TOM, True), ('tom grave', LOW_TOM, False)):
    panned = strike(midi_note, 'sdsvOutput=1')
    difference = level_db(panned[:, 0]) - level_db(panned[:, 1])
    c.check((difference > 6) == is_left and abs(difference) > 6,
            'Stereo: %s a la %s (%.1f dB)' % (sound, 'izquierda' if is_left else 'derecha', difference))

# Fuerza: dos niveles por defecto y continua con Velocity, como sus pads
normal, accent = strike(SNARE, velocity=60), strike(SNARE, velocity=110)
c.check(np.array_equal(normal, strike(SNARE, velocity=99)), 'velocidades 60 y 99: el mismo golpe')
c.check(level_db(accent) > level_db(normal) + 1, 'acento: %+.1f dB' % (level_db(accent) - level_db(normal)))
levels = [level_db(strike(SNARE, 'drumVelocity=1', velocity=velocity)) for velocity in (30, 64, 96, 127)]
c.check(all(low < high for low, high in zip(levels, levels[1:])),
        'Velocity: %s dB' % ', '.join('%.1f' % level for level in levels))

# Ritmos de la biblioteca: suenan y se repiten iguales con la misma semilla
rhythm, _ = play([], 'drumPattern=1', seconds=2.0)
again, _ = play([], 'drumPattern=1', seconds=2.0)
c.check(peak(rhythm) > 0.01, 'ritmo de la biblioteca: suena')
c.check(np.array_equal(rhythm, again), 'ritmo de la biblioteca: dos renders idénticos')

# Nivel frente a la TR-808, con los sonidos que no dependen de las EPROM
shared_notes = (BASS, SNARE, LOW_TOM, MEDIUM_TOM, HIGH_TOM)
level_difference = kit_level(SDSV, shared_notes) - kit_level(TR808, shared_notes)
c.check(abs(level_difference) < LEVEL_TOLERANCE, 'nivel frente a la TR-808: %+.1f dB' % level_difference)

raise SystemExit(c.summary())

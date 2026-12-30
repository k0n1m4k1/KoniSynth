# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Aelita dentro del plugin (Engines/AelitaEngine.h y Params/AelitaParams.h). El modelo del circuito lo prueba aelitatest
# (KoniBench). Aquí, lo que depende del plugin: que cada mando llegue al motor, la prioridad de notas, el modo Poly, la
# rueda de tono, la afinación, la velocidad y el pedal de sostenido, que el aparato no tiene.
import sys

import numpy as np

from common import Checker, render

c = Checker('Aelita')
ENGINE = 'Aelita'
CENTS_TOLERANCE = 3.0
AUDIBLE = 1e-3


def play(notes, *parameters, seconds=1.0):
    signal, _ = render(['--param=' + parameter for parameter in parameters], seconds, notes, 'aelita.wav', ENGINE)
    return signal


def held(note, *parameters, velocity=100):
    """La parte asentada de una nota de un segundo."""
    signal = play(['%d:0:1:%d' % (note, velocity)], *parameters)
    return signal[len(signal) // 2:]


def level_db(signal):
    return 10 * np.log10(np.mean(np.square(signal)) + 1e-20)


def pitch_hz(signal, expected, rate=48000):
    """Frecuencia del armónico más fuerte a menos de un tono de la esperada, afinada entre casillas por parábola."""
    size = 1 << 18
    spectrum = np.abs(np.fft.rfft(signal * np.hanning(len(signal)), size))
    frequencies = np.fft.rfftfreq(size, 1 / rate)
    near = np.flatnonzero((frequencies > expected * 0.89) & (frequencies < expected * 1.12))
    top = near[np.argmax(spectrum[near])]
    left, centre, right = np.log(spectrum[top - 1:top + 2] + 1e-12)
    return (top + 0.5 * (left - right) / (left - 2 * centre + right)) * rate / size


def note_hz(note):
    return 440 * 2 ** ((note - 69) / 12)


def cents_from(signal, note):
    return 1200 * np.log2(pitch_hz(signal, note_hz(note)) / note_hz(note))


def differs(first, second):
    return np.abs(first - second).max() > AUDIBLE


# Afinación, en el registro de 8'
for note in (41, 60, 84):
    error = cents_from(held(note), note)
    c.check(abs(error) < CENTS_TOLERANCE, 'nota %d afinada: %+.1f cents' % (note, error))

# Cada mando cambia el sonido. Los que dependen de otro llevan el suyo puesto
plain = play(['60:0:0.6:100'])
CONTROLS = {
    'aeTune=2': (), 'aeTune1=2': (), 'aeReg1=1': (), 'aeWave1=2': (), 'aeVol1=5': (), 'aeCutoff=6': (),
    'aeRes=8': ('aeCutoff=5',),
    'aeOn2=1': ('aeVol2=8', 'aeWave2=2'), 'aeOn3=1': ('aeVol3=8', 'aeWave3=1'), 'aeMod13=1': (), 'aeUnison=1': (),
    'aeVol16=8': ('aeUnison=1',), 'aeStrings=1': ('aeOn2=1', 'aeVol2=8'), 'aeVib1=1': ('aeVibDepth=8', 'aeLfoRate=7'),
    'aeVibDepth=8': ('aeVib1=1', 'aeLfoRate=7'), 'aeLfoRate=9': ('aeVib1=1', 'aeVibDepth=8'),
    'aeLfoWave=1': ('aeVib1=1', 'aeVibDepth=8', 'aeLfoRate=7'),
    'aeTremolo=1': ('aeTremDepth=9', 'aeLfoRate=7', 'aeCutoff=5'),
    'aeTremDepth=9': ('aeTremolo=1', 'aeLfoRate=7', 'aeCutoff=5'), 'aeEnvDepth=8': ('aeCutoff=8',),
    'aeKbd1=1': ('aeCutoff=7',), 'aeKbd2=1': ('aeCutoff=7',), 'aeFAttack=6': ('aeCutoff=8', 'aeEnvDepth=8'),
    'aeFDecay=5': ('aeCutoff=8', 'aeEnvDepth=8', 'aeFLevel=2'), 'aeFLevel=2': ('aeCutoff=8', 'aeEnvDepth=8'),
    'aeAttack=6': (), 'aeDecay=6': ('aeLevel=3',), 'aeLevel=4': (), 'aeShortDecay=0': ('aeDecay=6',), 'aePedal=0.4': (),
    'aeDrift=1': (),
}
for control, companions in CONTROLS.items():
    without = play(['60:0:0.6:100'], *companions) if companions else plain
    with_it = play(['60:0:0.6:100'], *companions, control)
    c.check(differs(with_it, without), 'actúa %s' % control)

# Como el aparato: una nota, la más aguda, y sin respuesta a la fuerza de la tecla
both = play(['60:0:1:100', '67:0.02:0.9:100'])
c.check(abs(cents_from(both[len(both) // 2:], 67)) < CENTS_TOLERANCE, 'mono: suena la tecla más aguda')
c.check(np.array_equal(held(60, velocity=20), held(60, velocity=127)), 'la velocidad no cambia nada')
sustained = play(['cc:0:64:127:1', '60:0.05:0.2:100'])
c.check(np.abs(sustained[len(sustained) // 2:]).max() < AUDIBLE, 'el pedal de sostenido no alarga la nota')

# Poly: las tres notas de un acorde, y una sola igual que en mono
chord = play(['60:0:1:100', '64:0:1:100', '67:0:1:100'], 'aePoly=1')
chord = chord[len(chord) // 2:]
for note in (60, 64, 67):
    c.check(abs(cents_from(chord, note)) < CENTS_TOLERANCE, 'Poly: suena la nota %d' % note)
gap = abs(level_db(held(60, 'aePoly=1')) - level_db(held(60)))
c.check(gap < 0.01, 'Poly con una nota: el mismo nivel que en mono (%.3f dB)' % gap)

# Repite con la misma semilla y calla del todo al soltar
repeats = [play(['60:0:0.5:100'], 'aeDrift=1') for _ in range(2)]
c.check(np.array_equal(*repeats), 'la misma semilla repite')
released = play(['60:0:0.2:100'], seconds=1.5)
c.check(np.abs(released[-4800:]).max() == 0.0, 'silencio exacto tras soltar')
sys.exit(c.summary())

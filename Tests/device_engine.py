# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Lo común a las pruebas de los sintetizadores monofónicos con panel propio (Aelita, Alisa): tocar notas en el plugin y
# medir su altura y su nivel. No es una prueba: la usan test_aelita.py y test_alisa.py.
import numpy as np

from common import render

SAMPLE_RATE = 48000
AUDIBLE = 1e-3


class DeviceEngine:
    """Un motor del plugin. always: parámetros que llevan puestos todas sus notas, como el modelo."""

    def __init__(self, engine, file_name, always=()):
        self.engine = engine
        self.file_name = file_name
        self.always = tuple(always)

    def play(self, notes, *parameters, seconds=1.0):
        arguments = ['--param=' + parameter for parameter in self.always + parameters]
        signal, _ = render(arguments, seconds, notes, self.file_name, self.engine)
        return signal

    def held(self, note, *parameters, velocity=100):
        """La parte asentada de una nota de un segundo."""
        return second_half(self.play(['%d:0:1:%d' % (note, velocity)], *parameters))


def second_half(signal):
    return signal[len(signal) // 2:]


def level_db(signal):
    return 10 * np.log10(np.mean(np.square(signal)) + 1e-20)


def pitch_hz(signal, expected):
    """Frecuencia del armónico más fuerte a menos de un tono de la esperada, afinada entre casillas por parábola."""
    size = 1 << 18
    spectrum = np.abs(np.fft.rfft(signal * np.hanning(len(signal)), size))
    frequencies = np.fft.rfftfreq(size, 1 / SAMPLE_RATE)
    near = np.flatnonzero((frequencies > expected * 0.89) & (frequencies < expected * 1.12))
    top = near[np.argmax(spectrum[near])]
    left, centre, right = np.log(spectrum[top - 1:top + 2] + 1e-12)
    return (top + 0.5 * (left - right) / (left - 2 * centre + right)) * SAMPLE_RATE / size


def note_hz(note):
    return 440 * 2 ** ((note - 69) / 12)


def cents_from(signal, note):
    return 1200 * np.log2(pitch_hz(signal, note_hz(note)) / note_hz(note))


def differs(first, second):
    return np.abs(first - second).max() > AUDIBLE


def check_controls(checker, device, controls, label=''):
    """Cada mando cambia el sonido. controls: del mando con su valor a los que necesita puestos para actuar."""
    for control, companions in controls.items():
        without = device.play(['60:0:0.6:100'], *companions)
        with_it = device.play(['60:0:0.6:100'], *companions, control)
        checker.check(differs(with_it, without), 'actúa %s%s' % (control, label))


def check_keyboard(checker, device, label=''):
    """Un teclado que no mide la fuerza, sin pedal de sostenido, y silencio exacto al acabar."""
    soft_and_loud = device.held(60, velocity=20), device.held(60, velocity=127)
    checker.check(np.array_equal(*soft_and_loud), 'la velocidad no cambia nada' + label)
    sustained = device.play(['cc:0:64:127:1', '60:0.05:0.2:100'])
    checker.check(np.abs(second_half(sustained)).max() < AUDIBLE, 'el pedal de sostenido no alarga la nota' + label)
    repeats = [device.play(['60:0:0.5:100']) for _ in range(2)]
    checker.check(np.array_equal(*repeats), 'la misma semilla repite' + label)
    released = device.play(['60:0:0.2:100'], seconds=1.5)
    checker.check(np.abs(released[-4800:]).max() == 0.0, 'silencio exacto tras soltar' + label)


def check_poly(checker, device, poly, cents_tolerance, label=''):
    """Poly: suenan las tres notas de un acorde, y una sola suena como en mono. poly: el parámetro que lo enciende."""
    chord = second_half(device.play(['60:0:1:100', '64:0:1:100', '67:0:1:100'], poly))
    for note in (60, 64, 67):
        error = abs(cents_from(chord, note))
        checker.check(error < cents_tolerance, 'Poly: suena la nota %d (%.1f cents)%s' % (note, error, label))
    gap = abs(level_db(device.held(60, poly)) - level_db(device.held(60)))
    checker.check(gap < 0.01, 'Poly con una nota: el mismo nivel que en mono (%.3f dB)%s' % (gap, label))

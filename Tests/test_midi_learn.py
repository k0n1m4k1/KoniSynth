# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# MIDI learn de acciones: un CC asignado a PANIC silencia; sin flanco (127 -> 100) no repite; tras 0 -> 127 sí
import sys
import numpy as np
from common import render, db, Checker

c = Checker('MIDI learn')
NOTES = ['60:0:2.0:100', '64:1.0:1.0:100']
CCS = ['cc:0.5:20:127:1', 'cc:1.3:20:100:1', 'cc:1.5:20:0:1', 'cc:1.7:20:127:1']
BASE = ['Sustain=100%', 'Release=3000 ms']


def rms(x, fs, a, b):
    return float(db(np.sqrt(np.mean(x[int(a * fs):int(b * fs)] ** 2))))


x, fs = render(BASE + CCS + ['--learn=20:action:panic'], 2.2, NOTES, 'learn.wav')
c.check(rms(x, fs, 0.3, 0.5) > -40, 'antes del CC suena (%.1f dB)' % rms(x, fs, 0.3, 0.5))
c.check(rms(x, fs, 0.6, 0.9) < -120, 'CC 20 = 127 -> PANIC: silencio (%.1f dB)' % rms(x, fs, 0.6, 0.9))
c.check(rms(x, fs, 1.35, 1.5) > -40, 'CC 127 -> 100 sin flanco: no repite (%.1f dB)' % rms(x, fs, 1.35, 1.5))
c.check(rms(x, fs, 1.8, 2.0) < -120, 'CC 0 -> 127: PANIC otra vez (%.1f dB)' % rms(x, fs, 1.8, 2.0))
y, _ = render(BASE + CCS, 2.2, NOTES, 'learn.wav')
c.check(rms(y, fs, 0.6, 0.9) > -40, 'sin asignar, el CC no hace nada (%.1f dB)' % rms(y, fs, 0.6, 0.9))

# Niveles (1.1.0): una asignación de otro motor no cuenta; la del motor actual sí; la del preset ("midiMap") manda sobre
# la global
z, _ = render(BASE + CCS + ['--learn=20:action:panic@5'], 2.2, NOTES, 'learn_scope.wav')
c.check(rms(z, fs, 0.6, 0.9) > -40, 'asignada a otro motor (Drum Machine): no hace nada (%.1f dB)' % rms(z, fs, 0.6, 0.9))
z, _ = render(BASE + CCS + ['--learn=20:action:panic@0'], 2.2, NOTES, 'learn_scope.wav')
c.check(rms(z, fs, 0.6, 0.9) < -120, 'asignada al motor actual: PANIC (%.1f dB)' % rms(z, fs, 0.6, 0.9))
z, _ = render(BASE + CCS + ['--learn=20:action:panic', '--prop=midiMap=filterDrive=cc20'], 2.2, NOTES, 'learn_scope.wav')
c.check(rms(z, fs, 0.6, 0.9) > -40, 'la del preset manda sobre la global: sin PANIC (%.1f dB)' % rms(z, fs, 0.6, 0.9))
z, _ = render(BASE + CCS + ['--prop=midiMap=action:panic=cc20'], 2.2, NOTES, 'learn_scope.wav')
c.check(rms(z, fs, 0.6, 0.9) < -120, 'asignada en el preset: PANIC (%.1f dB)' % rms(z, fs, 0.6, 0.9))

# Par de 14 bits (CC 1 + 33) en Gain (outputGain, -30..+24 dB en pasos de 0,1 dB). MSB 64: 8192/16383 -> -3,0 dB; con LSB
# 127: 8319/16383 -> -2,58 -> -2,6 dB (calculado): +0,4 dB. Solo el MSB = LSB 0 (MIDI 1.0)
LONG = ['60:0:1.0:100']
def gain_with(ccs, name):
    x, fs = render(['Sustain=100%', '--learn=1+33:outputGain'] + ccs, 1.0, LONG, name)
    return rms(x, fs, 0.5, 0.95)
g0 = gain_with(['cc:0.0:1:64:1', 'cc:0.001:33:0:1'], 'learn14a.wav')
g1 = gain_with(['cc:0.0:1:64:1', 'cc:0.001:33:127:1'], 'learn14b.wav')
g7 = gain_with(['cc:0.0:1:64:1'], 'learn14c.wav')
c.check(abs((g1 - g0) - 0.4) < 0.05, 'par 1+33: el LSB afina (+%.3f dB; esperado +0,4)' % (g1 - g0))
c.check(abs(g7 - g0) < 0.01, 'solo MSB = LSB 0 (%.3f dB de diferencia)' % (g7 - g0))

# Pitch bend asignado: deja de doblar el tono (pico del espectro igual que sin bend)
def peak_hz(x, fs):
    seg = x[int(0.4 * fs):int(0.9 * fs)]
    spec = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
    return np.fft.rfftfreq(len(seg), 1 / fs)[np.argmax(spec)]
BEND = ['pb:0.0:-4096:1']
plain, fs = render(['Sustain=100%'], 1.0, LONG, 'learn_pb0.wav')
bent, _ = render(['Sustain=100%'] + BEND, 1.0, LONG, 'learn_pb1.wav')
taken, _ = render(['Sustain=100%', '--learn=bend:outputGain'] + BEND, 1.0, LONG, 'learn_pb2.wav') # (solo nivel: mismo timbre)
f0, f1, f2 = peak_hz(plain, fs), peak_hz(bent, fs), peak_hz(taken, fs)
c.check(f1 < f0 * 0.97, 'sin asignar, el bend dobla el tono (%.1f -> %.1f Hz)' % (f0, f1))
c.check(abs(f2 / f0 - 1) < 0.005, 'asignado: el tono no se dobla (%.1f Hz frente a %.1f)' % (f2, f0))
# Nota asignada (los pads de un controlador): dispara la acción y deja de sonar. Do2 (36) a los 0,5 s
PAD = ['36:0.5:0.2:100']
free, fs = render(BASE, 1.0, PAD, 'learn_note0.wav')
c.check(rms(free, fs, 0.6, 0.7) > -40, 'sin asignar, la nota suena (%.1f dB)' % rms(free, fs, 0.6, 0.7))
muted, _ = render(BASE + ['--learn=note36:action:panic'], 1.0, PAD, 'learn_note1.wav')
c.check(rms(muted, fs, 0.6, 0.7) < -120, 'asignada, no suena (%.1f dB)' % rms(muted, fs, 0.6, 0.7))
cut, _ = render(BASE + ['--learn=note36:action:panic'], 1.0, ['60:0:1.0:100'] + PAD, 'learn_note2.wav')
c.check(rms(cut, fs, 0.6, 0.9) < -120, 'y dispara PANIC: calla la que sonaba (%.1f dB)' % rms(cut, fs, 0.6, 0.9))
sys.exit(c.summary())

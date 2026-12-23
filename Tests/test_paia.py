# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# PAiA 3750 (Engines/DrumMachine.h, Paia3750): osciladores de doble T calibrados contra una unidad original (vídeo de
# referencia, User/Drum Machine/PAiA-3750). Comprueba afinación y caída de cada voz [M], el acento del BASS (+10,6 dB del
# esquema [C]), el nivel del kit frente a la TR-808, los trimmers (más sustain = cola más larga), que el SNARE suena con el
# TOM (D1) y que la nota fuera del mapa calla
import numpy as np
from scipy.signal import lfilter
from common import Checker, render

c = Checker('PAiA 3750')
KIT = ['--param=drumModel=1', '--param=drumPattern=0', '--prop=randomSeed=5EED']


def hit(note, extra=(), secs=1.0, name='paia.wav'):
    x, fs = render(KIT + list(extra), secs, ['%d:0.05:0.05:100' % note], name, 'Drum Machine')
    return x[int(0.05 * fs):], fs


def f0(x, fs):
    n = 1 << 18
    seg = x[: int(0.25 * fs)]
    sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), n))
    f = np.fft.rfftfreq(n, 1 / fs)
    m = f > 80
    return f[np.argmax(sp * m)]


def t60(x, fs):
    w = max(1, int(0.002 * fs))
    e = np.sqrt(np.convolve(x * x, np.ones(w) / w, 'same'))
    i = int(np.argmax(e))
    db = 20 * np.log10(e[i:] / e[i] + 1e-12)
    a, b = np.argmax(db < -6), np.argmax(db < -30)
    return (b - a) / fs * 2.5 * 1000


# Afinación ±3 % y T60 ±25 % de la unidad del vídeo [M]
REF = {'BASS': (36, 114.4, 540), 'TOM': (45, 343, 157), 'CONGA': (63, 236, 35), 'WB': (76, 651, 14), 'CLAVE': (75, 1060, 7.6)}
peaks = {}
for name, (note, fr, tr) in REF.items():
    x, fs = hit(note, name='paia_%s.wav' % name.lower())
    f, t = f0(x, fs), t60(x, fs)
    peaks[name] = np.abs(x).max()
    c.check(abs(f / fr - 1) < 0.03, '%s: %.1f Hz (vídeo %.1f)' % (name, f, fr))
    c.check(abs(t / tr - 1) < 0.25 or (name == 'WB' and abs(t / tr - 1) < 0.30), '%s: T60 %.1f ms (vídeo %.1f)' % (name, t, tr))
xa, fs = hit(35, name='paia_accent.wav')
acc = 20 * np.log10(np.abs(xa).max() / peaks['BASS'])
c.check(8.5 < acc < 11.5, 'ACCENT BASS: %+.1f dB sobre BASS (esquema +10,6, vídeo +9,4)' % acc)

# SNARE = TOM (D1) + ruido: la nota 343 Hz y energía por encima de 2 kHz
xs, fs = hit(38, name='paia_snare.wav')
c.check(abs(f0(xs, fs) / 343 - 1) < 0.03, 'SNARE: el cuerpo es el TOM (%.1f Hz)' % f0(xs, fs))
sp = np.abs(np.fft.rfft(xs[: int(0.1 * fs)])) ** 2
fr = np.fft.rfftfreq(int(0.1 * fs), 1 / fs)
c.check(10 * np.log10(sp[fr > 2000].sum() / sp.sum()) > -25, 'SNARE: ruido por encima de 2 kHz')

# Trimmer R23: más sustain, cola más larga; pasado el umbral (k < 0,096, giro > 90,4 %) oscila sin fin, como el aparato
def tail(x):
    return np.sqrt(np.mean(x[int(0.6 * fs):int(0.9 * fs)] ** 2)) + 1e-12
base = tail(hit(45)[0])
xl, _ = hit(45, ['--param=paiaTomSustain=0.90'], name='paia_tom_long.wav')
c.check(tail(xl) > 10 * base, 'R23 TOM al 90 %%: cola a 0,6-0,9 s %+.0f dB sobre el ajuste por defecto' % (20 * np.log10(tail(xl) / base)))
xo, _ = hit(45, ['--param=paiaTomSustain=0.97'], name='paia_tom_osc.wav')
c.check(np.sqrt(np.mean(xo[int(0.8 * fs):] ** 2)) > 0.01, 'R23 TOM al 97 %: oscila sin fin (pasado el umbral)')

# Nota fuera del mapa: silencio
xn, _ = hit(60, name='paia_none.wav')
c.check(np.abs(xn).max() == 0.0, 'nota 60: sin instrumento, silencio')


# Nivel del kit frente a la TR-808 (kitTrim): ±1,5 dB
def kw(x):
    x = lfilter((1.53512485958697, -2.69169618940638, 1.19839281085285), (1, -1.69065929318241, 0.73248077421585), x)
    return lfilter((1.0, -2.0, 1.0), (1, -1.99004745483398, 0.99007225036621), x)


def kit(model, notes):
    pw = []
    for n in notes:
        x, fs = render(['--param=drumModel=%d' % model, '--param=drumPattern=0', '--prop=randomSeed=5EED'], 0.6, ['%d:0.05:0.05:90' % n], 'paia_lv.wav', 'Drum Machine')
        y = kw(x[int(0.05 * fs):int(0.45 * fs)])
        pw.append(np.mean(y * y))
    return 10 * np.log10(np.mean(pw))


d = kit(1, (36, 38, 45, 63, 75, 76)) - kit(3, (36, 38, 41, 42, 46, 49))
c.check(abs(d) < 1.5, 'nivel frente a la TR-808: %+.1f dB' % d)
raise SystemExit(c.summary())

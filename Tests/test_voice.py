# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Voz del Synth: saturación por voz (intermodulación, aliasing, nivel), VCA analógico (Click, Leak), microafinación Scala,
# cuerda, Osc 2 Wavetable, Osc 3, Mute y Osc 2 / Osc 3 como modulador del Complex
import sys
import numpy as np
from common import render, db, Checker

c = Checker('voz')
TONE = ['Wave=Sine', 'Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%']


def spectrum(x, fs, t0=0.3, t1=1.3):
    seg = x[int(t0 * fs): int(t1 * fs)]
    S = np.abs(np.fft.rfft(seg * np.kaiser(len(seg), 20))) ** 2
    return np.fft.rfftfreq(len(seg), 1 / fs), S


def band(f, S, fc, tol=4.0):
    return S[(f > fc - tol) & (f < fc + tol)].sum()


def alias_ratio(x, fs, f0):
    f, S = spectrum(x, fs)
    sel = (f > 20) & (f < 20000); on = np.abs(f - np.round(f / f0) * f0) < 12
    return 10 * np.log10(S[sel & ~on].sum() / S[sel].sum())


# --- Saturación por voz ---
f1, f2 = 440 * 2 ** (-9 / 12), 440 * 2 ** (-5 / 12)
x, fs = render(TONE + ['Voice Sat Mode=Soft', 'Voice Sat Drive=24 dB'], 1.5, ['60:0.1:1.4:127', '64:0.1:1.4:127'], 'sat.wav')
f, S = spectrum(x, fs)
imd = max(10 * np.log10(band(f, S, v) / band(f, S, f1)) for v in (f2 - f1, 2 * f1 - f2, 2 * f2 - f1, f1 + f2))
c.check(imd < -120, 'saturación por voz, acorde C4+E4 a 24 dB: intermodulación máxima %.1f dB (< -120)' % imd)
for mode, note, d, lim in (('Hard', 60, 24, -75), ('Hard', 84, 24, -55), ('Soft', 84, 24, -80)):
    x, fs = render(TONE + ['Voice Sat Mode=' + mode, 'Voice Sat Drive=%d dB' % d], 1.5, ['%d:0.1:1.4:127' % note], 'sat.wav')
    a = alias_ratio(x, fs, 440 * 2 ** ((note - 69) / 12))
    c.check(a < lim, 'aliasing %s %d dB nota %d: %.1f dB (< %d)' % (mode, d, note, a, lim))
for mode in ('Soft', 'Diode', 'Hard'):
    x, fs = render(TONE + ['Voice Sat Mode=' + mode, 'Voice Sat Drive=12 dB'], 1.0, ['69:0.1:0.8:127'], 'sat.wav')
    seg = x[int(0.3 * fs):int(0.7 * fs)]; pp = (seg.max() - seg.min()) / 0.2
    c.check(abs(db(pp)) < 1.0, 'nivel %s 12 dB: pico a pico %.2f dB respecto a sin saturar (< 1)' % (mode, db(pp)))

# --- VCA analógico ---
SILENT = ['Osc1 Level=0%', 'Osc2 Level=0%', 'Osc3 Level=0%', 'Noise Level=0%', 'Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=1 ms', 'Drift=0%']
x, fs = render(SILENT + ['VCA Click=100%'], 1.0, ['60:0.1:0.5:127'], 'vca.wav')
k = int(0.1 * fs) + int(np.argmax(np.abs(x[int(0.1 * fs):int(0.15 * fs)])))
seg = np.abs(x[k:k + int(0.2 * fs)]) / abs(x[k])
tau = (np.argmax(seg < 0.9 / np.e) - np.argmax(seg < 0.9)) / fs * 1000
c.check(-47 < db(x[k]) < -39 and abs(tau - 15.9) < 0.5, 'VCA Click 100 %%: pico %.1f dBFS, tau %.1f ms (15,9: acoplamiento de 10 Hz)' % (db(x[k]), tau))
c.check(np.max(np.abs(np.diff(x[int(0.6 * fs):]))) < 2e-4, 'VCA Click: sin saltos al acabar la cola (máx %.1e por muestra)' % np.max(np.abs(np.diff(x[int(0.6 * fs):]))))
for leak in (-40, -60):
    x, fs = render(TONE[:-2] + ['Release=10 ms', 'Drift=0%', 'VCA Leak=%d dB' % leak], 1.6, ['69:0.1:0.3:127'], 'vca.wav')
    r = db(np.sqrt(np.mean(x[int(1.0 * fs):int(1.5 * fs)] ** 2))) - db(np.sqrt(np.mean(x[int(0.2 * fs):int(0.35 * fs)] ** 2)))
    c.check(abs(r - leak) < 0.1, 'VCA Leak %d dB: %.2f dB respecto al sostenido' % (leak, r))

# --- Microafinación (Scala en el estado) ---
mean = ('1/4-comma meantone\n12\n76.04900\n193.15686\n310.26303\n5/4\n503.42157\n579.47057\n696.57843\n25/16\n889.73529\n1006.84314\n'
        '1082.89214\n2/1\n')
dia = 'Ptolemy diatonic\n7\n9/8\n5/4\n4/3\n3/2\n5/3\n15/8\n2/1\n'
kbm = '12\n0\n127\n60\n69\n432.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n'
c4 = 440 * 2 ** (-9 / 12)


def pitch(x, fs):
    seg = x[int(0.4 * fs): int(1.2 * fs)]
    if np.sqrt(np.mean(seg ** 2)) < 1e-4:
        return 0.0
    n = len(seg) * 8; S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), n)); k = int(np.argmax(S[20:])) + 20
    a, b, cc = np.log(S[k - 1:k + 2] + 1e-30)
    return (k + 0.5 * (a - cc) / (a - 2 * b + cc)) * fs / n


SYN = ['Wave=Sine', 'Drift=0%', 'Filter On=Off', 'Sustain=100%']
for name, note, props, want in (('mesotónico E4 = 5/4 de C4', 64, {'tuningScl': mean}, c4 * 1.25), ('.kbm A4 = 432 Hz', 69, {'tuningScl': dia, 'tuningKbm': kbm}, 432.0),
                                ('.kbm C#4 sin mapear (x)', 61, {'tuningScl': dia, 'tuningKbm': kbm}, 0.0)):
    x, fs = render(SYN + ['--prop=%s=%s' % kv for kv in props.items()], 1.5, ['%d:0.05:1.3:100' % note], 'tun.wav')
    f0 = pitch(x, fs)
    ok = (f0 == 0.0) if want == 0 else abs(1200 * np.log2(f0 / want)) < 0.05
    c.check(ok, 'afinación %s: %.3f Hz (esperado %.3f)' % (name, f0, want))
# --- Cuerda física: pastilla (nulo en h4 a 25 %) y Damping (no cambia afinación ni Decay de la fundamental) ---
STR = ['Osc1 Level=0%', 'String Level=100%', 'Filter On=Off', 'Attack=1 ms', 'Decay=4000 ms', 'Sustain=0%', 'Drift=0%', 'String Excite=Pick',
       'String Pick Position=10%', 'String Decay=3.0 s']


def partial(x, fs, f, t0, t1):
    n = np.arange(int(t0 * fs), int(t1 * fs)); seg = x[n] * np.hanning(len(n))
    return abs(np.sum(seg * np.exp(-2j * np.pi * f * n / fs))) / len(n)


f0 = 440 * 2 ** ((40 - 69) / 12)
x, fs = render(STR + ['String Pickup=25%'], 2.0, ['40:0.0:1.9:100'], 'str.wav')
h4 = 20 * np.log10(partial(x, fs, 4 * f0, 0.1, 0.6) / partial(x, fs, f0, 0.1, 0.6))
c.check(h4 < -25, 'cuerda, pastilla 25 %%: h4 a %.1f dB de h1 (nulo de 2·sin(4π/4); < -25)' % h4)
dec = {}
for d in (0, 80):
    x, fs = render(STR + ['String Damping=%d%%' % d], 2.0, ['40:0.0:1.9:100'], 'str.wav')
    a1, a2 = partial(x, fs, f0, 0.2, 0.5), partial(x, fs, f0, 1.2, 1.5)
    dec[d] = 20 * np.log10(a2 / a1)  # caída de la fundamental en 1 s
    dec[str(d)] = pitch(x, fs)
c.check(abs(dec[80] - dec[0]) < 0.5, 'cuerda, Damping 80 %%: caída de la fundamental en 1 s %.2f dB frente a %.2f sin Damping (< 0,5 dB)' % (dec[80], dec[0]))
c.check(abs(1200 * np.log2(dec['80'] / dec['0'])) < 1.0, 'cuerda, Damping 80 %%: afinación %.3f Hz frente a %.3f Hz (< 1 cent)' % (dec['80'], dec['0']))

# --- Wavetable de Osc 2 (WT Lvl, familia de Osc 2): tabla propia (aquí, la misma que la fuente Wavetable para compararlas),
# la fase y la afinación de Osc 2 y su posición. El oscilador de Osc 2 queda a 0 (su nivel por defecto) ---
WT = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Osc1 Level=0%', 'Wavetable=Harmonic Sweep',
      'Osc2 Wavetable=Harmonic Sweep']
OSC2 = WT + ['Osc2 WT Level=100%']
fa = 440 * 2 ** ((57 - 69) / 12)


def harmonics(x, fs, f0, n=30):
    seg = x[int(0.3 * fs):int(1.3 * fs)]; k = np.arange(len(seg)); w = np.kaiser(len(seg), 20)
    return np.array([abs(np.sum(seg * w * np.exp(-2j * np.pi * h * f0 * k / fs))) for h in range(1, n + 1)])


def same_harmonics(a, b):
    m = db(a) > db(a.max()) - 60
    return np.abs(db(b[m]) - db(a[m])).max()


src, fs = render(WT + ['Wavetable Level=100%', 'Wavetable Position=50%'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')
o2, _ = render(OSC2 + ['Osc2 WT Position=50%'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')
d = same_harmonics(harmonics(src, fs, fa), harmonics(o2, fs, fa))
c.check(d < 0.01, 'Osc 2 Wavetable = fuente Wavetable a la misma posición (50 %%): armónicos a %.3f dB como máximo (< 0,01)' % d)
# Tabla propia: cambiar la de la fuente Wavetable no toca Osc 2 (bit a bit) y cambiar la de Osc 2 sí
ind, _ = render(OSC2 + ['Osc2 WT Position=50%', 'Wavetable=PWM Sweep'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')
own, _ = render(OSC2 + ['Osc2 WT Position=50%', 'Osc2 Wavetable=PWM Sweep'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')
d = same_harmonics(harmonics(o2, fs, fa), harmonics(own, fs, fa))
c.check(np.array_equal(ind, o2) and d > 3,
        'Osc 2 Wavetable con tabla propia: la de la fuente Wavetable no lo cambia (bit a bit) y la suya sí (%.1f dB de diferencia máxima)' % d)
h0 = harmonics(render(OSC2 + ['Osc2 WT Position=0%'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fa)
h1 = harmonics(render(OSC2 + ['Osc2 WT Position=100%'], 1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fa)
c.check(db(h0[1] / h0[0]) < -100 and db(h1[1] / h1[0]) > -10,
        'Osc 2 WT Pos mueve la tabla: h2 %.0f dB a 0 %% (seno) y %.1f dB a 100 %%' % (db(h0[1] / h0[0]), db(h1[1] / h1[0])))
x, _ = render(OSC2 + ['Osc2 Octave=1', 'Osc2 Semi=7', 'Osc2 Fine=10.0 ct'], 1.5, ['69:0.05:1.4:127'], 'osc2wt.wav')
want = 880 * 2 ** (7.1 / 12); ct = 1200 * np.log2(pitch(x, fs) / want)
c.check(abs(ct) < 0.05, 'Osc 2 Wavetable sigue Oct +1, Semi +7, Fine +10 ct: %.3f Hz (esperado %.3f, %+.3f ct)' % (pitch(x, fs), want, ct))
hm = harmonics(render(OSC2 + ['Osc2 WT Position=0%', 'Matrix 1 Source=Velocity', 'Matrix 1 Dest=Osc 2 WT Position', 'Matrix 1 Amount=100%'],
                      1.5, ['57:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fa)
d = same_harmonics(h1, hm)
c.check(d < 0.01, 'matriz Velocity -> Osc 2 WT Position 100 %%, velocidad 127 = posición 100 %%: %.3f dB (< 0,01)' % d)
# Sync: el salto del reinicio va corregido con minBLEP (con la tabla en un seno, igual que el Sine clásico); el salto de
# pendiente queda sin corregir, como en el Sine y el Triangle clásicos (MinBlep.h). Afecta sobre todo a posiciones brillantes:
# referencia para un futuro BLAMP (Harmonic Sweep, posición 30 %, Oct +1, Semi +5): C3 -75,4, C4 -52,9, C5 -43,6 dB
# (sierra clásica con sync: -118,3 / -111,8 / -108,5 dB)
SYNC = ['Osc2 Level=100%', 'Osc2 Sync=On', 'Osc2 Octave=1', 'Osc2 Semi=5']
fc4 = 440 * 2 ** ((60 - 69) / 12)
a_sine = alias_ratio(render(WT + SYNC + ['Osc2 Wave=Sine'], 1.5, ['60:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fc4)
a_wt0 = alias_ratio(render(WT + SYNC[1:] + ['Osc2 WT Level=100%', 'Osc2 WT Position=0%'], 1.5, ['60:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fc4)
c.check(abs(a_wt0 - a_sine) < 0.5, 'Osc 2 Wavetable con sync, tabla en seno: aliasing %.1f dB = Sine clásico %.1f dB (±0,5)' % (a_wt0, a_sine))
a_wt30 = alias_ratio(render(WT + SYNC[1:] + ['Osc2 WT Level=100%', 'Osc2 WT Position=30%'], 1.5, ['60:0.05:1.4:127'], 'osc2wt.wav')[0], fs, fc4)
c.check(a_wt30 < -50, 'Osc 2 Wavetable con sync, posición 30 %%, C4: aliasing %.1f dB (< -50)' % a_wt30)

# --- Osc 3: f3 = f1 · 2^(octava + (semi + fine/100)/12), Oct -2..+2 (por defecto -1) y Semi ±12; por defecto, la cuadrada del
# sub de siempre (bit a bit: comprobado contra el binario anterior en 5 configuraciones del Sub al integrarlo) ---
O3 = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Osc1 Level=0%', 'Osc3 Level=100%']
SHAPE = {'Sine': [None, None, None, None], 'Triangle': [None, -19.08, None, -27.96], 'Saw Up': [-6.02, -9.54, -12.04, -13.98],
         'Square': [None, -9.54, None, -13.98]}  # h2..h5 respecto a h1 (dB); None = ausente (< -100)
for wave, shape in SHAPE.items():
    x, fs = render(O3 + ['Osc3 Wave=' + wave, 'Osc3 Semi=12', 'Osc3 Fine=10.0 ct'], 1.5, ['57:0.05:1.4:127'], 'osc3.wav')
    want = 220 * 2 ** (10 / 1200); ct = 1200 * np.log2(pitch(x, fs) / want)
    h = harmonics(x, fs, want, 5); h = db(h[1:] / h[0])
    ok = all((v < -100) if s is None else abs(v - s) < 0.1 for v, s in zip(h, shape))
    c.check(abs(ct) < 0.05 and ok, 'Osc 3 %s, -1 oct + 12 st + 10 ct: %+.3f ct; h2..h5 %s dB' % (wave, ct, ' '.join('%.1f' % v for v in h)))
x, _ = render(O3 + ['Osc3 Octave=-2', 'Osc3 Wave=Sine', 'Osc3 Semi=-12'], 1.5, ['81:0.05:1.4:127'], 'osc3.wav')
ct = 1200 * np.log2(pitch(x, fs) / 110.0)
c.check(abs(ct) < 0.05, 'Osc 3 en el extremo grave (-2 oct - 12 st = -3 oct de A5): %.3f Hz (110, %+.3f ct)' % (pitch(x, fs), ct))
# Agudo (+1 oct de C7 = 4186 Hz): sierra y cuadrada con minBLEP; el triángulo, sin corregir su pendiente, igual que el de Osc 2
f8 = 440 * 2 ** (39 / 12)  # C8, una octava sobre la nota C7 tocada
for wave in ('Saw Up', 'Square', 'Triangle'):
    a3 = alias_ratio(render(O3 + ['Osc3 Wave=' + wave, 'Osc3 Octave=1'], 1.5, ['96:0.05:1.4:127'], 'osc3.wav')[0], fs, f8)
    if wave != 'Triangle':
        c.check(a3 < -90, 'Osc 3 %s a %.0f Hz: aliasing %.1f dB (< -90, minBLEP)' % (wave, f8, a3))
    else:
        a2 = alias_ratio(render(O3[:-1] + ['Osc2 Level=100%', 'Osc2 Wave=Triangle', 'Osc2 Octave=1'], 1.5, ['96:0.05:1.4:127'], 'osc3.wav')[0], fs, f8)
        c.check(abs(a3 - a2) < 0.5, 'Osc 3 Triangle a %.0f Hz: aliasing %.1f dB = Osc 2 Triangle %.1f dB (±0,5)' % (f8, a3, a2))

# --- Mute por fuente (bit a bit): silencia la contribución de su fuente, no el recurso compartido (la tabla) ---
import hashlib
sha = lambda x: hashlib.sha256(x.tobytes()).hexdigest()
MN = ['57:0.05:1.0:127', '64:0.3:0.8:100']
WTS = ['Wavetable Level=100%', 'Wavetable Position=60%']
O2W = ['Osc2 WT Level=100%', 'Osc2 WT Position=20%']
c.check(sha(render(WT + WTS + O2W + ['Wavetable Mute=On'], 1.2, MN, 'mute.wav')[0]) == sha(render(WT + O2W, 1.2, MN, 'mute.wav')[0]),
        'Mute de Wavetable con Osc 2 en la misma tabla: suena solo Osc 2 (bit a bit)')
c.check(sha(render(WT + WTS + O2W + ['Osc2 WT Mute=On'], 1.2, MN, 'mute.wav')[0]) == sha(render(WT + WTS, 1.2, MN, 'mute.wav')[0]),
        'Mute del WT de Osc 2: suena solo la fuente Wavetable (bit a bit)')
O3S = ['Osc3 Level=100%', 'Osc3 Wave=Saw Up']
c.check(sha(render(WT + O3S + ['Noise Level=50%', 'Noise Mute=On', 'Osc2 Level=60%', 'Osc2 Mute=On'], 1.2, MN, 'mute.wav')[0])
        == sha(render(WT + O3S, 1.2, MN, 'mute.wav')[0]), 'Mute de Osc 2 y Noise: igual que sin ellos (bit a bit)')
# La matriz no devuelve el nivel a una fuente en Mute (antes de los Mute de Osc 2 / Osc 3 / Noise, Osc 1 sí sonaba: RMS 0,054)
for src in ('Osc 1', 'Osc 2', 'Osc 3', 'Noise'):
    pid = src.replace(' ', '')
    x, _ = render(WT + ['%s Level=0%%' % pid, '%s Mute=On' % pid, 'Matrix 1 Source=Velocity', 'Matrix 1 Dest=%s Level' % src, 'Matrix 1 Amount=100%'],
                  1.2, MN, 'mute.wav')
    c.check(np.abs(x).max() == 0.0, 'Mute de %s con la matriz Velocity -> %s Level al 100 %%: pico %.2e (silencio)' % (src, src, np.abs(x).max()))

# --- Complex Mod Source: Osc 2 u Osc 3 como modulador del Complex (sus fases avanzan aunque estén a nivel 0 o en Mute) ---
CX = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Wave=Sine', 'Complex On=On']
NA = ['57:0.05:1.4:127']
ref, fs = render(CX + ['FM Index=I 3.00', 'Mod Ratio=2.000x'], 1.5, NA, 'xmod.wav')
for name, args in (('Osc 2 seno +1 oct', ['Complex Mod Source=Osc 2', 'Osc2 Wave=Sine', 'Osc2 Octave=1', 'Osc2 Level=0%']),
                   ('Osc 3 seno +1 oct', ['Complex Mod Source=Osc 3', 'Osc3 Wave=Sine', 'Osc3 Octave=1', 'Osc3 Level=0%'])):
    x, _ = render(CX + ['FM Index=I 3.00'] + args, 1.5, NA, 'xmod.wav')
    c.check(sha(x) == sha(ref), 'FM con %s a nivel 0 = modulador interno seno x2 (bit a bit)' % name)
O2M = CX + ['FM Index=I 2.00', 'Complex Mod Source=Osc 2', 'Osc2 Semi=7']
c.check(sha(render(O2M + ['Osc2 Level=50%', 'Osc2 Mute=On'], 1.5, NA, 'xmod.wav')[0]) == sha(render(O2M + ['Osc2 Level=0%'], 1.5, NA, 'xmod.wav')[0]),
        'Osc 2 modulando en Mute (nivel 50 %) = a nivel 0 (bit a bit)')
x, _ = render(CX + ['AM Depth=100%', 'Complex Mod Source=Osc 2', 'Osc2 Wave=Sine', 'Osc2 Semi=7', 'Osc2 Level=0%'], 1.5, NA, 'xmod.wav')
f1, f2 = 220.0, 220.0 * 2 ** (7 / 12)
seg = x[int(0.3 * fs):int(1.3 * fs)]; k = np.arange(len(seg)); w = np.kaiser(len(seg), 20)
amp = lambda f: abs(np.sum(seg * w * np.exp(-2j * np.pi * f * k / fs)))
side = min(amp(f2 - f1), amp(f1 + f2)); rest = max(amp(f1), amp(f2), amp(2 * f1))
hp = lambda f: f / np.hypot(f, 10.0)  # bloqueo de DC de 10 Hz tras el Complex: -0,036 dB a 110 Hz, -0,001 dB a 550 Hz
bal = db(amp(f2 - f1) / hp(f2 - f1) / (amp(f1 + f2) / hp(f1 + f2)))
c.check(abs(bal) < 0.01 and db(rest / side) < -140,
        'ring con Osc 2 (+7 st): f2-f1 y f1+f2 a %.3f dB entre sí (con el bloqueo de DC descontado); f1, f2 y 2·f1 a %.1f dB (< -140)'
        % (bal, db(rest / side)))
# Sync de Osc 2 entre submuestras. Oráculo: y(τ) = sin(2π f1 τ) · sin(2π f2 (τ - τk)) a 2·fs, τk = k/f1 exacto; FIR de media banda
# de la voz (31 coeficientes, Kaiser β = 7), diezmado 2:1 y bloqueo de DC a 10 Hz. Con el reinicio cuantizado a la submuestra
# el residuo es -24,2 dB (a la muestra, -18,7 dB)
x, fs = render(CX + ['AM Depth=100%', 'Complex Mod Source=Osc 2', 'Osc2 Wave=Sine', 'Osc2 Octave=1', 'Osc2 Semi=7', 'Osc2 Sync=On',
                     'Osc2 Level=0%'], 1.5, ['81:0.05:1.4:127'], 'xmod.wav')
dt, inc = 880.0 / fs, 1760.0 * 2 ** (7 / 12) / fs
tau = np.arange(int(1.4 * fs) * 2) / 2.0  # muestras desde el inicio de la nota, en pasos de submuestra
y2 = np.sin(2 * np.pi * tau * dt) * np.sin(2 * np.pi * ((tau - np.floor(tau * dt) / dt) * inc % 1.0))
kk = np.arange(31) - 15.0
hb = np.where(kk == 0, 0.5, np.sin(np.pi * kk / 2) / (np.pi * np.where(kk == 0, 1, kk))) * np.kaiser(31, 7.0)
y = np.convolve(y2, hb / hb.sum())[1::2][:len(tau) // 2]  # la salida de cada muestra sale tras su segunda submuestra
cf, z, xp, yp = 1 - 2 * np.pi * 10 / fs, np.zeros_like(y), 0.0, 0.0
for i, v in enumerate(y):
    yp = v - xp + cf * yp; xp = v; z[i] = yp
a, b, n0 = int(0.3 * fs), int(1.3 * fs), int(round(0.05 * fs))
seg, r = x[a:b], z[a - n0:b - n0]
res = db(np.sqrt(np.mean((seg - np.dot(seg, r) / np.dot(r, r) * r) ** 2)) / np.sqrt(np.mean(seg ** 2)))
c.check(res < -100, 'ring con Osc 2 en sync (880 Hz, +1 oct +7 st): residuo frente al oráculo con el reinicio exacto %.1f dB (< -100)' % res)
# AVX2 frente a escalar con modulador externo: la ruta se fija por proceso con KONISYNTH_SIMD (sin tocar config.settings)
import os
XS = {'Osc 2 sierra con sync, FM, unísono 5': ['Unison Voices=5', 'Wave=Saw Up', 'FM Index=I 2.00', 'Complex Mod Source=Osc 2', 'Osc2 Wave=Saw Up',
                                              'Osc2 Sync=On', 'Osc2 Semi=7', 'Osc2 Level=30%', 'Mod Sync=On'],
      'Osc 2 Wavetable, AM, unísono 7': ['Unison Voices=7', 'Wave=Square', 'AM Depth=100%', 'FM Index=I 1.00', 'Complex Mod Source=Osc 2 WT',
                                         'Wavetable=Harmonic Sweep', 'Osc2 Wavetable=Basic Shapes', 'Osc2 WT Position=40%'],
      'Osc 3 triángulo, FM, unísono 3': ['Unison Voices=3', 'FM Index=I 3.00', 'Complex Mod Source=Osc 3', 'Osc3 Wave=Triangle', 'Osc3 Octave=1', 'Osc3 Semi=-5',
                                         'Mod Sync=On']}
XN = ['48:0.05:0.9:110', '55:0.3:0.7:90', '64:0.6:0.6:127']
prev = os.environ.get('KONISYNTH_SIMD')
out = {}
try:
    for avx in (1, 0):
        os.environ['KONISYNTH_SIMD'] = 'avx2' if avx else 'scalar'
        for name, args in XS.items():
            out[(name, avx)] = render(CX[:4] + ['Drift=30%', 'Complex On=On'] + args, 1.5, XN, 'xmod.wav')[0]
finally:
    if prev is None:
        os.environ.pop('KONISYNTH_SIMD', None)
    else:
        os.environ['KONISYNTH_SIMD'] = prev
for name in XS:
    d = db(np.abs(out[(name, 1)] - out[(name, 0)]).max() / np.abs(out[(name, 0)]).max())
    c.check(d < -100, 'AVX2 = escalar con %s: diferencia máxima %.1f dB del pico (< -100)' % (name, d))

# --- Sample de Osc 2 (Smp Lvl, familia de Osc 2): su propio fichero, con la afinación de Osc 2 y su nivel y su Mute ---
# Ficheros sintéticos propios (en Tests/renders): A = tono armónico en C4 a 44,1 kHz con un golpe de ruido inicial; B = tono de
# armónicos impares en A3 a 48 kHz (0,8 s); S = seno de 440 Hz a 48 kHz (3 s)
import wave
from common import RENDERS


def write_wav(name, x, rate):
    path = os.path.join(RENDERS, name)
    with wave.open(path, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
    return path


t = np.arange(44100) / 44100.0
xa = sum(np.sin(2 * np.pi * k * c4 * t) / k for k in range(1, 11)) * np.exp(-t / 0.8)
xa[:441] += 0.3 * np.random.default_rng(1).standard_normal(441)
FA = write_wav('o2s_A.wav', 0.5 * xa, 44100)
t = np.arange(38400) / 48000.0
FB = write_wav('o2s_B.wav', 0.5 * sum(np.sin(2 * np.pi * k * 220.0 * t) / k for k in range(1, 12, 2)) * np.minimum(1, t / 0.005), 48000)
FS = write_wav('o2s_S.wav', 0.5 * np.sin(2 * np.pi * 440.0 * np.arange(144000) / 48000.0), 48000)
SB = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Osc1 Level=0%']
O2S = ['Osc2 Sample Level=100%']
NC = ['60:0.05:1.4:127']
rel = lambda a, b: db(np.abs(a - b).max() / max(np.abs(b).max(), 1e-12))
s1, fs = render(SB + ['Sample Level=100%', '--sample=' + FA], 1.5, NC, 'o2s.wav')
s2, _ = render(SB + O2S + ['--osc2-sample=' + FA], 1.5, NC, 'o2s.wav')
c.check(sha(s1) == sha(s2), 'Osc 2 Sample = fuente Sample con el mismo fichero, raíz y afinación (bit a bit)')
ob = SB + O2S + ['Osc2 Sample Root=A3', 'Osc2 Semi=7', '--osc2-sample=' + FB]
a, _ = render(SB + ['Sample Level=100%', '--sample=' + FA], 1.5, NC, 'o2s.wav')
b, _ = render(ob, 1.5, NC, 'o2s.wav')
ab, _ = render(SB + ['Sample Level=100%', '--sample=' + FA] + ob[len(SB):], 1.5, NC, 'o2s.wav')
d = rel(ab, a + b)
c.check(d < -100, 'dos ficheros a la vez (Sample A en C4, Osc 2 Sample B en A3 +7 st) = la suma de cada uno: %.1f dB (< -100)' % d)
x, _ = render(SB + O2S + ['Osc2 Sample Root=A4', 'Osc2 Semi=7', 'Osc2 Fine=10.0 ct', '--osc2-sample=' + FS], 1.5, NC, 'o2s.wav')
want = c4 * 2 ** (7.1 / 12); ct = 1200 * np.log2(pitch(x, fs) / want)
c.check(abs(ct) < 0.05, 'Osc 2 Sample (seno, raíz A4) con +7 st +10 ct en C4: %.3f Hz (esperado %.3f, %+.3f ct)' % (pitch(x, fs), want, ct))
x, _ = render(SB + O2S + ['Osc2 Sample Mute=On', '--osc2-sample=' + FA], 1.5, NC, 'o2s.wav')
c.check(np.abs(x).max() == 0.0, 'Osc 2 Sample en Mute: pico %.1e (silencio)' % np.abs(x).max())
# Fin, bucle, Length y sync (B dura 0,8 s a su raíz: tocado en A3 termina a 0,85 s)
NB = ['57:0.05:1.4:127']
rms = lambda x, t0, t1: np.sqrt(np.mean(x[int(t0 * fs):int(t1 * fs)] ** 2))
OB = SB + O2S + ['Osc2 Sample Root=A3', '--osc2-sample=' + FB]
end, _ = render(OB, 1.5, NB, 'o2s.wav')
loop, _ = render(OB + ['Osc2 Sample Loop=On'], 1.5, NB, 'o2s.wav')
cut, _ = render(OB + ['Osc2 Sample Length=150 ms'], 1.5, NB, 'o2s.wav')
syn, _ = render(OB + ['Osc2 Sync=On', 'Osc2 Octave=1'], 1.5, NB, 'o2s.wav')
syncut, _ = render(OB + ['Osc2 Sync=On', 'Osc2 Octave=1', 'Osc2 Sample Length=150 ms'], 1.5, NB, 'o2s.wav')
c.check(rms(end, 0.9, 1.4) == 0.0 and rms(loop, 0.9, 1.4) > 0.5 * rms(loop, 0.2, 0.7),
        'Osc 2 Sample: sin Loop calla al acabar el fichero (RMS %.1e); con Loop sigue (%.3f frente a %.3f)'
        % (rms(end, 0.9, 1.4), rms(loop, 0.9, 1.4), rms(loop, 0.2, 0.7)))
c.check(rms(cut, 0.25, 1.4) == 0.0 and rms(syncut, 0.25, 1.4) == 0.0 and rms(syn, 0.9, 1.4) > 0.5 * rms(syn, 0.2, 0.7),
        'Osc 2 Sample: Length 150 ms calla después (con y sin sync); el sync lo reinicia en cada ciclo (RMS %.3f tras el final del fichero)'
        % rms(syn, 0.9, 1.4))
# Sync: el salto del reinicio va corregido con minBLEP; queda el salto de pendiente (sin BLAMP), como en Wavetable con sync.
# Medido al integrarlo (A en bucle, Oct +1, Semi +5): sin la corrección, C4 -33,7 dB a 44,1 kHz y -34,4 dB a 48 kHz
for rate, lim in ((44100, -45), (48000, -50)):
    x, fr = render(SB + O2S + ['Osc2 Sample Loop=On', 'Osc2 Sync=On', 'Osc2 Octave=1', 'Osc2 Semi=5', '--osc2-sample=' + FA, '--rate=%d' % rate],
                   1.5, NC, 'o2s.wav')
    al = alias_ratio(x, fr, c4)
    c.check(al < lim, 'Osc 2 Sample con sync a %.1f kHz, C4: aliasing %.1f dB (< %d)' % (rate / 1000, al, lim))
# Como modulador del Complex: el seno muestreado (raíz A4) = Osc 2 Sine, con la misma afinación, también con sync (el cursor se
# lee en el instante de cada submuestra). Ventana hasta 0,9 s: el fichero de 3 s tocado a x3 (nota 81) dura 1 s
CS = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Wave=Sine', 'Complex On=On', 'Complex Mod Source=Osc 2',
      'Osc2 Level=0%', 'Osc2 Semi=7']
for name, extra in (('ring', ['AM Depth=100%']), ('FM I 2', ['FM Index=I 2.00']), ('ring con sync', ['AM Depth=100%', 'Osc2 Sync=On', 'Osc2 Octave=1'])):
    for note in (57, 81):
        x1, _ = render(CS + extra + ['Osc2 Wave=Sine'], 1.0, ['%d:0.05:0.9:127' % note], 'o2s.wav')
        x2, _ = render(CS + extra + ['Complex Mod Source=Osc 2 Sample', 'Osc2 Sample Root=A4', '--osc2-sample=' + FS], 1.0, ['%d:0.05:0.9:127' % note], 'o2s.wav')
        d = rel(x2[int(0.06 * fs):int(0.9 * fs)], x1[int(0.06 * fs):int(0.9 * fs)])
        c.check(d < -50, 'Complex %s, nota %d, modulador Osc 2 Sample (seno) = Osc 2 Sine: %.1f dB (< -50)' % (name, note, d))
x0, _ = render(CS + ['AM Depth=100%', 'Complex Mod Source=Osc 2 Sample', '--osc2-sample=' + FS], 1.0, ['57:0.05:0.9:127'], 'o2s.wav')
xm, _ = render(CS + ['Osc2 Sample Level=50%', 'Osc2 Sample Mute=On', 'AM Depth=100%', 'Complex Mod Source=Osc 2 Sample', '--osc2-sample=' + FS], 1.0,
               ['57:0.05:0.9:127'], 'o2s.wav')
c.check(sha(x0) == sha(xm) and np.abs(x0).max() > 0.01, 'Osc 2 Sample modulando en Mute (nivel 50 %) = a nivel 0 (bit a bit)')
# Estado: la ruta viaja en el estado; sin fichero (o sin la propiedad, proyectos anteriores) Osc 2 Sample calla
st = os.path.join(RENDERS, 'o2s_state.txt')
render(SB + O2S + ['--osc2-sample=' + FB, '--dump-state=' + st], 0.1, [], 'o2s.wav')


def juce_base64(text):
    """MemoryBlock::toBase64Encoding de JUCE: "<bytes>." + 6 bits por carácter (tabla .A-Za-z0-9+), en orden little-endian."""
    size, data = text.strip().split('.', 1)
    table = '.ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+'
    acc = sum(table.index(ch) << (6 * i) for i, ch in enumerate(data))
    return acc.to_bytes(int(size), 'little')


state = juce_base64(open(st).read())
c.check(('osc2SamplePath="%s"' % FB).encode() in state, 'el estado guarda osc2SamplePath con la ruta del fichero')
x, _ = render(SB + O2S, 1.0, NC, 'o2s.wav')
y, _ = render(SB + O2S + ['--osc2-sample=' + os.path.join(RENDERS, 'no_such_file.wav')], 1.0, NC, 'o2s.wav')
c.check(np.abs(x).max() == 0.0 and np.abs(y).max() == 0.0, 'Osc 2 Sample sin fichero y con un fichero que no existe: silencio, sin fallo')

# --- Tri-Saw (triángulo/sierra del Minimoog): 10/57 de sierra + 47/57 de triángulo, en los cuatro osciladores ---
TS = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%']
NT = ['57:0.05:1.4:100']
for name, pre, wid in (('Osc 1', [], 'Wave'), ('Osc 2', ['Osc1 Level=0%', 'Osc2 Level=100%'], 'Osc2 Wave'),
                       ('Osc 3', ['Osc1 Level=0%', 'Osc3 Level=100%', 'Osc3 Semi=12'], 'Osc3 Wave'),
                       ('modulador del Complex (ring: lineal en el modulador)', ['Complex On=On', 'AM Depth=100%', 'Wave=Sine'], 'Mod Wave')):
    part = {w: render(TS + pre + ['%s=%s' % (wid, w)], 1.5, NT, 'trisaw.wav')[0] for w in ('Saw Up', 'Triangle', 'Tri-Saw (Minimoog)')}
    d = rel(part['Tri-Saw (Minimoog)'], (10 * part['Saw Up'] + 47 * part['Triangle']) / 57)
    c.check(d < -100, 'Tri-Saw en %s = 10/57 de sierra + 47/57 de triángulo: %.1f dB (< -100)' % (name, d))
# Contra un Model D grabado ("The Moog Minimoog Sawtooth-Triangular Waveform", AutomaticGainsay, YouTube; h2..h10 medidos en
# 26 ventanas estables): -21 -19 -27,3 -27,1 -31,4 -31,3 -34,3 -35,2 -36,6 dB. El minBLEP de fase mínima retrasa la parte de
# sierra 2,76 muestras (57,5 µs) respecto al triángulo: los impares altos quedan hasta 4 dB bajo el modelo ideal (h9), con el
# mismo error frente a la grabación (1,05 dB RMS frente a 1,04 del modelo sin retraso)
x, fs = render(TS + ['Wave=Tri-Saw (Minimoog)'], 1.5, NT, 'trisaw.wav')
h = harmonics(x, fs, 220.0, 10); p = db(h[1:] / h[0])
rms = np.sqrt(np.mean((p - np.array([-21, -19, -27.3, -27.1, -31.4, -31.3, -34.3, -35.2, -36.6])) ** 2))
c.check(rms < 1.5, 'Tri-Saw frente al Model D grabado: h2..h10 %s dB, %.2f dB RMS (< 1,5)' % (' '.join('%.1f' % v for v in p), rms))
al = {w: alias_ratio(render(TS + ['Wave=' + w], 1.5, ['84:0.05:1.4:100'], 'trisaw.wav')[0], fs, 440 * 2 ** (15 / 12)) for w in ('Triangle', 'Tri-Saw (Minimoog)')}
c.check(abs(al['Tri-Saw (Minimoog)'] - al['Triangle']) < 1.0, 'Tri-Saw a C6: aliasing %.1f dB, como el triángulo %.1f dB (±1; el salto va con minBLEP, las esquinas no)'
        % (al['Tri-Saw (Minimoog)'], al['Triangle']))

# --- Mezclas Saw/Tri/Pulse (Prophet-5 rev 1/2 y Juno-106; derivación en Dsp/OscillatorCore.h) ---
# Pulso de la mezcla, alto al final de la rampa con ancho d = -Square(PW = 1 - d) / 0,7; triángulo del Prophet-5 invertido
buf, tri = 3.3 / 13.3, 5 * 10 / 13.3
sO, pO, sB, pB = 5 * 200 / 210 * buf, 3.75 * 200 / 210 * buf, 5 / 2.05 * buf, 3.75 / 2.05 * buf
MIX = {'Saw+Pulse (Prophet 5)': (5 / 8.75, 0, 3.75 / 8.75), 'Saw+Tri (Prophet 5)': (sO / (sO + tri), -tri / (sO + tri), 0),
       'Tri+Pulse (Prophet 5)': (0, -tri / (pO + tri), pO / (pO + tri)),
       'Saw+Tri+Pulse (Prophet 5)': (sB / (sB + pB + tri), -tri / (sB + pB + tri), pB / (sB + pB + tri)), 'Saw+Pulse 1:1 (Juno-106)': (0.5, 0, 0.5)}
for name, pre, wid in (('Osc 1', [], 'Wave'), ('Osc 2', ['Osc1 Level=0%', 'Osc2 Level=100%'], 'Osc2 Wave'),
                       ('Osc 3', ['Osc1 Level=0%', 'Osc3 Level=100%', 'Osc3 Semi=12'], 'Osc3 Wave'),
                       ('modulador del Complex (ring)', ['Complex On=On', 'AM Depth=100%', 'Wave=Sine'], 'Mod Wave')):
    part = {w: render(TS + pre + ['%s=%s' % (wid, w)], 1.5, NT, 'mixwave.wav')[0] for w in ['Saw Up', 'Triangle', 'Square'] + list(MIX)}
    worst = max(rel(part[w], ws * part['Saw Up'] + wt * part['Triangle'] - wp * part['Square'] / 0.7) for w, (ws, wt, wp) in MIX.items())
    c.check(worst < -100, 'mezclas en %s = suma ponderada de sierra, triángulo y pulso: peor %.1f dB (< -100)' % (name, worst))
# El pulso de las mezclas sigue a Pulse Width (Osc 1): Saw+Pulse con PW 30 % = sierra - Square(PW 70 %) con sus pesos
x30 = render(TS + ['Wave=Saw+Pulse (Prophet 5)', 'Pulse Width=30%'], 1.5, NT, 'mixwave.wav')[0]
q70 = render(TS + ['Wave=Square', 'Pulse Width=70%'], 1.5, NT, 'mixwave.wav')[0]
saw = render(TS + ['Wave=Saw Up'], 1.5, NT, 'mixwave.wav')[0]
d = rel(x30, MIX['Saw+Pulse (Prophet 5)'][0] * saw - MIX['Saw+Pulse (Prophet 5)'][2] * q70 / 0.7)
c.check(d < -100, 'Saw+Pulse con PW 30 %%: pulso alto en el 30 %% final de la rampa: %.1f dB (< -100)' % d)
# Juno-106 grabado (YouTube luUkWW8j7HQ, Do1, sin chorus): mezcla/sierra sola, impares frente a pares = 9,47 ± 0,19 dB (h1..h16)
jm, js = (harmonics(render(TS + ['Wave=' + w], 1.5, ['36:0.05:1.4:100'], 'mixwave.wav')[0], fs, 65.41, 16) for w in ('Saw+Pulse 1:1 (Juno-106)', 'Saw Up'))
r = jm / js; k = np.arange(1, 17); g = db(r[k % 2 == 1] / np.median(r[k % 2 == 0]))
c.check(abs(g.mean() - 9.47) < 0.5, 'Saw+Pulse 1:1 (Juno-106): impares/pares %.2f dB frente a 9,47 del Juno-106 grabado (±0,5)' % g.mean())
# Aliasing a C6: los saltos van con minBLEP (Saw+Pulse como la sierra); con triángulo mandan sus esquinas sin corregir
al = {w: alias_ratio(render(TS + ['Wave=' + w], 1.5, ['84:0.05:1.4:100'], 'mixwave.wav')[0], fs, 440 * 2 ** (15 / 12))
      for w in ('Saw Up', 'Triangle', 'Saw+Pulse (Prophet 5)', 'Saw+Pulse 1:1 (Juno-106)', 'Saw+Tri (Prophet 5)', 'Tri+Pulse (Prophet 5)', 'Saw+Tri+Pulse (Prophet 5)')}
c.check(max(al['Saw+Pulse (Prophet 5)'], al['Saw+Pulse 1:1 (Juno-106)']) < al['Saw Up'] + 1.0, 'Saw+Pulse a C6: aliasing %.1f / %.1f dB (Juno), no mayor que la sierra %.1f dB (+1)'
        % (al['Saw+Pulse (Prophet 5)'], al['Saw+Pulse 1:1 (Juno-106)'], al['Saw Up']))
c.check(max(al['Saw+Tri (Prophet 5)'], al['Tri+Pulse (Prophet 5)'], al['Saw+Tri+Pulse (Prophet 5)']) < al['Triangle'] + 1.0,
        'mezclas con triángulo a C6: aliasing %.1f / %.1f / %.1f dB, no mayor que el triángulo %.1f dB (+1)'
        % (al['Saw+Tri (Prophet 5)'], al['Tri+Pulse (Prophet 5)'], al['Saw+Tri+Pulse (Prophet 5)'], al['Triangle']))
# --- Saturación por voz antes del filtro (Voice Sat Position = Pre-filter) ---
SP = ['Wave=Saw Up'] + TONE[1:] + ['Voice Sat Mode=Soft', 'Voice Sat Drive=24 dB']
post_off, fs = render(SP, 1.0, ['57:0.05:0.9:127'], 'satpos.wav')
pre_off, _ = render(SP + ['Voice Sat Position=Pre-filter'], 1.0, ['57:0.05:0.9:127'], 'satpos.wav')
c.check(np.array_equal(post_off, pre_off), 'Sat Position con el filtro apagado: antes = después (bit a bit)')
LPF = [a for a in SP if a != 'Filter On=Off'] + ['Filter On=On', 'Filter Mode=LP 24', 'Cutoff=600 Hz']


def hf_ratio(x, fs, fc=3000):
    f, S = spectrum(x, fs)
    return 10 * np.log10(S[f > fc].sum() / S.sum())


post_hf = hf_ratio(render(LPF, 1.5, ['57:0.05:1.4:127'], 'satpos.wav')[0], fs)
pre_hf = hf_ratio(render(LPF + ['Voice Sat Position=Pre-filter'], 1.5, ['57:0.05:1.4:127'], 'satpos.wav')[0], fs)
c.check(pre_hf < post_hf - 10, 'Sat antes del filtro LP 600 Hz: energía > 3 kHz %.1f dB frente a %.1f dB después (al menos 10 dB menos)'
        % (pre_hf, post_hf))

# --- Mod LP: pasa-bajos del modulador del Complex ---
ML = ['Wave=Sine', 'Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Complex On=On', 'Mod Wave=Saw Up',
      'FM Index=I 2.00']
off, fs = render(ML, 1.5, ['57:0.05:1.4:127'], 'modlp.wav')
off2, _ = render(ML + ['Mod LP=20000'], 1.5, ['57:0.05:1.4:127'], 'modlp.wav')
c.check(np.array_equal(off, off2), 'Mod LP arriba del todo = sin filtro (bit a bit)')
lp_hf = hf_ratio(render(ML + ['Mod LP=150'], 1.5, ['57:0.05:1.4:127'], 'modlp.wav')[0], fs)
off_hf = hf_ratio(off, fs)
c.check(lp_hf < off_hf - 6, 'Mod LP 150 Hz sobre un modulador en sierra (FM I 2): energía > 3 kHz %.1f dB frente a %.1f dB sin él'
        % (lp_hf, off_hf))
ext = ML[:-2] + ['Complex Mod Source=Osc 2', 'Osc2 Wave=Saw Up', 'Osc2 Level=0%', 'FM Index=I 2.00']
ext_off = hf_ratio(render(ext, 1.5, ['57:0.05:1.4:127'], 'modlp.wav')[0], fs)
ext_lp = hf_ratio(render(ext + ['Mod LP=150'], 1.5, ['57:0.05:1.4:127'], 'modlp.wav')[0], fs)
c.check(ext_lp < ext_off - 6, 'Mod LP con Osc 2 como modulador: energía > 3 kHz %.1f dB frente a %.1f dB sin él' % (ext_lp, ext_off))

# --- Orden de la cadena de efectos (propiedad fxOrder) ---
FX = TONE + ['Crush On=On', 'Crush Bits=4', 'Echo On=On', 'Echo Time=120', 'Echo Feedback=50%', 'Echo Mix=60%']
base, _ = render(FX, 1.5, ['57:0.05:0.5:127'], 'fxorder.wav')
same, _ = render(FX + ['--prop=fxOrder=0,1,2,3,4,5'], 1.5, ['57:0.05:0.5:127'], 'fxorder.wav')
moved, _ = render(FX + ['--prop=fxOrder=5,1,2,3,4,0'], 1.5, ['57:0.05:0.5:127'], 'fxorder.wav')
bad, _ = render(FX + ['--prop=fxOrder=5,5,2,3,4,0'], 1.5, ['57:0.05:0.5:127'], 'fxorder.wav')
# Con el eco antes del crush, las repeticiones pasan por los 4 bits: la cola tras la nota es escalonada (16 niveles)
tail = lambda x: x[int(0.6 * fs):int(1.4 * fs)]
levels = lambda x: len(np.unique(np.round(tail(x), 6)))
c.check(np.array_equal(base, same) and np.array_equal(base, bad) and not np.array_equal(base, moved) and levels(moved) <= 16 < levels(base),
        'fxOrder: el orden explícito de siempre y uno no válido = sin propiedad (bit a bit); SPACE antes que COLOR cambia el '
        'sonido: la cola del eco pasa por el crush (%d niveles distintos frente a %d)' % (levels(moved), levels(base)))

# --- Wavetable con el chunk "clm " de Serum: fotogramas de otro tamaño, remuestreados a 2048 ---
import struct


def write_wt(path, frames, clm=None):
    data = (np.clip(np.concatenate(frames), -1, 1) * 32767).astype('<i2').tobytes()
    chunks = struct.pack('<4sIHHIIHH', b'fmt ', 16, 1, 1, 48000, 96000, 2, 16)
    if clm is not None:
        text = ('<!>%d 10000000 wavetable (test)' % clm).encode()
        text += b'\0' * (len(text) & 1)
        chunks += struct.pack('<4sI', b'clm ', len(text)) + text
    chunks += struct.pack('<4sI', b'data', len(data)) + data
    open(path, 'wb').write(b'RIFF' + struct.pack('<I', 4 + len(chunks)) + b'WAVE' + chunks)


saw = lambda n: np.array([sum(np.sin(2 * np.pi * h * i / n) / h for h in range(1, 40)) * 0.5 for i in range(n)])
W2048 = os.path.join(RENDERS, 'wt_2048.wav'); W1024 = os.path.join(RENDERS, 'wt_1024_clm.wav'); WNOCLM = os.path.join(RENDERS, 'wt_1024_noclm.wav')
write_wt(W2048, [saw(2048)])
write_wt(W1024, [saw(1024), saw(1024)], clm=1024)
write_wt(WNOCLM, [saw(1024), saw(1024)])
WTU = ['Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Release=5 ms', 'Drift=0%', 'Osc1 Level=0%', 'Wavetable Level=100%',
       'Wavetable=User File', 'Wavetable Position=0%']
r2048, fs = render(WTU + ['--prop=wtPath=' + W2048], 1.5, ['57:0.05:1.4:127'], 'wtclm.wav')
r1024, _ = render(WTU + ['--prop=wtPath=' + W1024], 1.5, ['57:0.05:1.4:127'], 'wtclm.wav')
rno, _ = render(WTU + ['--prop=wtPath=' + WNOCLM], 1.5, ['57:0.05:1.4:127'], 'wtclm.wav')
d = same_harmonics(harmonics(r2048, fs, fa), harmonics(r1024, fs, fa))
p2048, pno = pitch(r2048, fs), pitch(rno, fs)
c.check(d < 0.1 and abs(1200 * np.log2(p2048 / fa)) < 1 and abs(1200 * np.log2(pno / (2 * fa))) < 1,
        'chunk clm "<!>1024": fotogramas de 1024 muestras = la misma sierra en 2048 (armónicos a %.3f dB, < 0,1); sin el chunk, '
        'esos 2048 valores son un solo fotograma con dos ciclos: suena una octava arriba (%.2f Hz frente a %.2f Hz)'
        % (d, pno, p2048))
# --- Env Curve Linear: soltar durante el decay con Sustain 0 (antes se cortaba en seco: juce::ADSR recalculaba el release
# desde el sustain). Ataque 1 ms, decay 2 s: al soltar en 0,30 s el nivel es ≈ 0,85; release lineal de 0,5 s ---
EL = ['Wave=Sine', 'Filter On=Off', 'Drift=0%', 'Env Curve=Linear', 'Attack=1 ms', 'Decay=2000 ms', 'Sustain=0%', 'Release=500 ms']
x, fs = render(EL, 1.2, ['69:0.05:0.30:127'], 'envlin.wav')
env = lambda t0, t1: np.sqrt(np.mean(x[int(t0 * fs):int(t1 * fs)] ** 2)) * np.sqrt(2)
held, mid, late = env(0.30, 0.34), env(0.58, 0.62), env(0.95, 1.1)
c.check(abs(mid / held - 0.5) < 0.06 and late < 1e-4,
        'Env Linear, Sustain 0, soltar en el decay: la cola baja en línea recta (a mitad del release %.2f del nivel al soltar, '
        'esperado 0,50) y acaba (%.1e tras el release)' % (mid / held, late))

# --- Texto -> valor de Reverb Decay (segundos): "900 ms" = 0,9 s, como "0.9 s" y el número 0.9 (antes "900 ms" daba 30 s) ---
import re
def state_value(args, pid):
    st = os.path.join(RENDERS, 'rt60_state.txt')
    render(args + ['--dump-state=' + st], 0.1, [], 'rt60.wav')
    m = re.search(rb'id="%s" value="([^"]+)"' % pid.encode(), juce_base64(open(st).read()))
    return float(m.group(1))
for text, want in (('0.9 s', 0.9), ('900 ms', 0.9), ('750 ms', 0.75), ('200 ms', 0.2), ('30 s', 30.0), ('50 ms', 0.2), ('40 s', 30.0)):
    got = state_value(['Reverb Decay=' + text], 'reverbDecay')
    c.check(abs(got - want) < 1e-3, 'Reverb Decay "%s" = %.3f s (esperado %.3f%s)'
            % (text, got, want, '; fuera de rango: el extremo' if text in ('50 ms', '40 s') else ''))
got = state_value(['--param=reverbDecay=0.9'], 'reverbDecay')
c.check(abs(got - 0.9) < 1e-3, 'Reverb Decay numérico 0.9 = %.3f s' % got)

# --- KSL del OPL en dB/oct: un proyecto anterior (sin la marca kslDb="1") con OPL2/OPL3 guardaba el valor de registro
# (1 = 3 dB/oct, 2 = 1,5 dB/oct) y al cargarlo se intercambian 1 y 2; OPLL no cambia; un estado actual tampoco ---
OPL = ['--param=engine=13', '--param=opl2Ksl=1', '--param=opl3Ksl=2']
# Un proyecto anterior al KSL en dB/oct también es anterior al OPL (YM3526) en oplModel (sin la marca oplModel5): sus índices
# son los antiguos (OPL2 0, OPL3 1, OPLL 2)
OLD = ['--prop=kslDb=0', '--prop=oplModel5=0']
for args, want, what in ((OPL + ['--param=oplModel=0'] + OLD, (2, 1), 'OPL2 anterior: se intercambian'),
                         (OPL + ['--param=oplModel=1'] + OLD, (2, 1), 'OPL3 anterior: se intercambian'),
                         (OPL + ['--param=oplModel=2'] + OLD, (1, 2), 'OPLL anterior: igual'),
                         (OPL + ['--param=oplModel=1'], (1, 2), 'OPL2 actual (con la marca): igual')):
    got = (state_value(args, 'opl2Ksl'), state_value(args, 'opl3Ksl'))
    c.check(got == want, 'KSL de un proyecto, %s: opl2/opl3 1, 2 -> %d, %d' % (what, got[0], got[1]))
c.check(b'kslDb="1"' in juce_base64(open(os.path.join(RENDERS, 'rt60_state.txt')).read()), 'el estado guardado lleva la marca kslDb="1"')
# --- oplModel con el OPL (YM3526) delante (1.0.0): un proyecto sin la marca oplModel5 sube un índice; uno actual, no ---
for old, want, what in ((0, 1, 'OPL2'), (1, 2, 'OPL3'), (2, 3, 'OPLL'), (3, 4, 'VRC7')):
    got = state_value(['--param=engine=13', '--param=oplModel=%d' % old, '--prop=oplModel5=0'], 'oplModel')
    c.check(got == want, 'oplModel de un proyecto anterior, %s: %d -> %d (esperado %d)' % (what, old, got, want))
got = state_value(['--param=engine=13', '--param=oplModel=0'], 'oplModel')
c.check(got == 0, 'oplModel actual 0 (OPL, YM3526) se conserva: %d' % got)
c.check(b'oplModel5="1"' in juce_base64(open(os.path.join(RENDERS, 'rt60_state.txt')).read()), 'el estado guardado lleva la marca oplModel5="1"')

# --- Sample propio de cada motor de consola (hasta la 1.0.0 usaban el de la fuente Sample del Synth) ---
import wave as _wave
SIN = os.path.join(RENDERS, 'sine440_32k.wav')  # seno de 440 Hz, 0,5 s, 32 kHz, 16 bits
with _wave.open(SIN, 'wb') as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(32000)
    w.writeframes((np.sin(2 * np.pi * 440 * np.arange(16000) / 32000) * 16000).astype('<i2').tobytes())
CONSOLES = (('8-Bit/DPCM', 'dpcmSamplePath', ['--param=engine=7', '--param=chipVoice=5', '--param=chipDpcm=6']),
            ('Mega Drive', 'mdSamplePath', ['--param=engine=10', '--param=mdVoice=4']),
            ('SNES', 'snesSamplePath', ['--param=engine=11', '--param=snesSource=6']),
            ('N64', 'n64SamplePath', ['--param=engine=12', '--param=n64Source=6']))
for name, prop, args in CONSOLES:
    own, _ = render(args + ['--prop=%s=%s' % (prop, SIN)], 0.6, ['60:0.05:0.4:100'], 'es_own.wav', engine='')
    synth_only, _ = render(args + ['--sample=' + SIN], 0.6, ['60:0.05:0.4:100'], 'es_synth.wav', engine='')
    # Proyecto anterior (sin la marca engineSamples): el motor usaba la fuente Sample; se migra a su sample propio
    migrated, _ = render(args + ['--sample=' + SIN, '--prop=engineSamples=0'], 0.6, ['60:0.05:0.4:100'], 'es_mig.wav', engine='')
    # Sin ningún sample (referencia: Mega Drive da en reposo un transitorio de continua al arrancar, -33 dBFS)
    none, _ = render(args, 0.6, ['60:0.05:0.4:100'], 'es_none.wav', engine='')
    c.check(np.abs(own - none).max() > 0.01 and np.abs(synth_only - none).max() < 1e-6 and np.abs(migrated - own).max() < 1e-6,
            '%s: su sample cambia la salida (%.1f dBFS); el del Synth no cambia nada (diferencia %.1e); proyecto anterior migrado: '
            'igual que con su sample (diferencia %.1e)' % (name, db(np.abs(own - none).max()), np.abs(synth_only - none).max(), np.abs(migrated - own).max()))
# .dmc: los bytes tal cual en el 8-Bit/DPCM (sube 64 bits y baja 64: triángulo de 2 x 128 pasos de 2 = nivel 0..127)
DMC = os.path.join(RENDERS, 'tri.dmc')
open(DMC, 'wb').write(bytes([0xFF] * 8 + [0x00] * 8) * 16)
x, _ = render(CONSOLES[0][2] + ['--prop=dpcmSamplePath=' + DMC], 0.4, ['60:0.02:0.3:100'], 'es_dmc.wav', engine='')
c.check(np.abs(x).max() > 0.01, '8-Bit/DPCM con un .dmc: suena (pico %.1f dBFS)' % db(np.abs(x).max()))
# --- Pitch bend global en su muestra: JUCE parte el render del Synth en cada evento y el bend se aplica ahí (antes, con el
# valor final del bloque desde su principio: 223 muestras de adelanto). Evento a 0,538002604167 s = muestra 25 824 (bloque
# 100, posición 224; KoniBench toma (int) (t · fs)). La primera muestra distinta es la siguiente al evento: cada muestra sale
# de la fase antes de avanzarla con el nuevo incremento (también antes: la auditoría midió 25 601 con el cambio en 25 600)
TONE = ['Wave=Sine', 'Filter On=Off', 'Attack=1 ms', 'Sustain=100%', 'Drift=0%']
ctl = render(TONE, 1.1, ['69:0.1:0.9:100'], 'bend-ctl.wav')[0]
bend = render(TONE, 1.1, ['69:0.1:0.9:100', 'pb:0.538002604167:8191:1'], 'bend.wav')[0]
two = render(TONE, 1.1, ['69:0.1:0.9:100', 'pb:0.538002604167:8191:1', 'pb:0.53833334:0:1'], 'bend2.wav')[0]
first = int(np.nonzero(ctl != bend)[0][0])
first2 = int(np.nonzero(ctl != two)[0][0])
after = int(np.nonzero(bend != two)[0][0])
c.check(first == 25825 and first2 == 25825 and after == 25841,
        'pitch bend en su muestra: primera diferencia %d (evento 25824); con un segundo bend en 25840 del mismo bloque, %d / %d'
        % (first, first2, after))

# --- Osc 2 por encima de Nyquist (nyquistGain, Dsp/OscillatorCore.h): seno a +2 oct en la nota 127 (50 175 Hz, dt = 1,05) sin
# pliegue (antes 2175 Hz a -25,09 dBFS RMS); a 0 oct (12 544 Hz, dt = 0,26) igual que antes (-25,09 dBFS, medido externamente)
OSC2 = TONE + ['Osc1 Level=0%', 'Osc2 Level=100%', 'Osc2 Wave=Sine', '--param=osc2Semi=0']
fold = render(OSC2 + ['--param=osc2Octave=2'], 1.6, ['127:0.1:1.45:100'], 'osc2-fold.wav')[0][24000:72000]
plain = render(OSC2 + ['--param=osc2Octave=0'], 1.6, ['127:0.1:1.45:100'], 'osc2-plain.wav')[0][24000:72000]
rf, rp = (20 * np.log10(max(np.sqrt(np.mean(v ** 2)), 1e-12)) for v in (fold, plain))
c.check(rf < -100 and abs(rp + 25.09) < 0.05,
        'Osc 2 seno sobre Nyquist: +2 oct en la nota 127 %.1f dBFS RMS (< -100; antes -25,1 plegado); 0 oct %.2f dBFS (-25,09)' % (rf, rp))

sys.exit(c.summary())

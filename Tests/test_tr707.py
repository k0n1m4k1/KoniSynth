# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# TR-707 (Engines/DrumMachine.h, Tr727 con sounds707): sin ROM, el kit calla. KoniSynth no incluye ninguna ROM y aquí no
# hay ROM reales del 707: la prueba escribe ROM sintéticas (un seno de 1 kHz en toda la ROM) con los nombres de posición
# (ic34, ic35, ic19, ic22) y comprueba lo que no depende del contenido: la región de cada sonido (duración), las parejas
# que se cortan, los mapas de teclas, los deslizadores, el rechazo de las ROM del 727 y la memoria de patrones
import os, shutil, struct, tempfile
from common import Checker, render, RENDERS
import numpy as np

c = Checker('TR-707')
KIT = ['--param=drumModel=6', '--param=drumPattern=0']

os.environ['KONI_TR707_ROMS'] = tempfile.mkdtemp()  # carpeta vacía
NOTES_A = [35, 36, 37, 38, 39, 40, 41, 42, 45, 46, 48, 49, 51, 54, 56]
x, _ = render(KIT, 1.0, ['%d:0:0.2:100' % n for n in NOTES_A], 'tr707_norom.wav', 'Drum Machine')
c.check(np.abs(x).max() == 0.0, 'sin ROM: los 15 sonidos en silencio')

# ROM sintéticas: 8 bits en binario desplazado (127,5 = cero) en IC34/IC35; 6 bits en los bits 7..2 (31,5 = cero) en IC19/IC22
fs_rom = 25000.0
n = np.arange(32768)
sine = np.sin(2 * np.pi * 1000.0 * n / fs_rom)
rom8 = np.round(127.5 + 100 * sine).astype(np.uint8).tobytes()
rom6 = (np.round(31.5 + 25 * sine).astype(np.uint8) << 2).tobytes()
synth = tempfile.mkdtemp()
for name, data in (('tr707_ic34.bin', rom8), ('tr707_ic35.bin', rom8), ('tr707_ic19.bin', rom6), ('tr707_ic22.bin', rom6)):
    with open(os.path.join(synth, name), 'wb') as f:
        f.write(data)
os.environ['KONI_TR707_ROMS'] = synth


def rms_end(x, fs, db):
    n = int(0.01 * fs)
    env = np.sqrt(np.convolve(x * x, np.ones(n) / n, mode='same'))
    return np.flatnonzero(env > env.max() * 10 ** (db / 20))[-1] / fs


x, _ = render(KIT, 1.0, ['%d:%.2f:0.2:100' % (n, 0.06 * i) for i, n in enumerate(NOTES_A)], 'tr707_all.wav', 'Drum Machine')
c.check(np.abs(x).max() > 0.01, 'con ROM: suenan (pico %.3f)' % np.abs(x).max())

# Región (RESEARCH.md §2): BD1 4096 / 25 kHz = 164 ms; Low Tom 8192 / 12,5 kHz = 655 ms; Crash 32768 / 25 kHz = 1311 ms. La
# envolvente (τ 221 ms / 470 ms) llega a -60 dB después: el sonido acaba con su región (+15 ms de filtros y ventana)
for note, name, length in ((35, 'Bass Drum 1', 0.164), (41, 'Low Tom', 0.655), (49, 'Crash', 1.311)):
    x, fs = render(KIT, 2.0, ['%d:0:0.2:100' % note], 'tr707_%d.wav' % note, 'Drum Machine')
    end = rms_end(x, fs, -60)
    c.check(np.abs(x).max() > 0.01 and length - 0.03 <= end <= length + 0.015,
            '%s: suena y acaba con su región (%.0f ms; región %.0f ms)' % (name, 1000 * end, 1000 * length))

# Parejas (mismo canal, RESEARCH.md §2): BD2 a los 50 ms corta a BD1; Tambourine corta a Hand Clap. Tras el corte, igual que
# el segundo solo
for first, second, name in ((35, 36, 'BD1 / BD2'), (39, 54, 'Hand Clap / Tambourine')):
    both, fs = render(KIT, 0.6, ['%d:0:0.2:100' % first, '%d:0.05:0.2:100' % second], 'tr707_pair_%d.wav' % first, 'Drum Machine')
    alone, _ = render(KIT, 0.6, ['%d:0.05:0.2:100' % second], 'tr707_alone_%d.wav' % second, 'Drum Machine')
    k = int(0.06 * fs)
    err = np.abs(both[k:] - alone[k:]).max() / max(np.abs(alone).max(), 1e-12)
    c.check(np.abs(alone).max() > 0.01 and err < 0.05, 'pareja %s: el segundo corta al primero (diferencia %.1f %% del pico)' % (name, 100 * err))
# Charles: el abierto (46) suena más que el cerrado (42), mismos datos con VCA largo / corto
ch, fs = render(KIT, 1.0, ['42:0:0.2:100'], 'tr707_ch.wav', 'Drum Machine')
oh, _ = render(KIT, 1.0, ['46:0:0.2:100'], 'tr707_oh.wav', 'Drum Machine')
c.check(rms_end(oh, fs, -40) > 2 * rms_end(ch, fs, -40), 'charles: abierto %.0f ms, cerrado %.0f ms (-40 dB)'
        % (1000 * rms_end(oh, fs, -40), 1000 * rms_end(ch, fs, -40)))

# Mapas de teclas (SN p. 13): Setting A = GM (35 BD1, 40 SD2, 56 Cowbell); Setting B = 36-50 en orden de teclas (36 BD1, 39 SD2,
# 44 Cowbell). Las notas 43/47/50 (toms) y 44 (charles) también en A
for a, b, name in ((35, 36, 'BD1'), (40, 39, 'SD2'), (56, 44, 'Cowbell'), (51, 50, 'Ride')):
    xa, _ = render(KIT, 0.5, ['%d:0:0.2:100' % a], 'tr707_a%d.wav' % a, 'Drum Machine')
    xb, _ = render(KIT + ['--param=d707NoteMap=1'], 0.5, ['%d:0:0.2:100' % b], 'tr707_b%d.wav' % b, 'Drum Machine')
    c.check(np.abs(xa).max() > 0.01 and np.array_equal(xa, xb), '%s: nota %d (Setting A) = nota %d (Setting B)' % (name, a, b))
lt43, _ = render(KIT, 0.5, ['43:0:0.2:100'], 'tr707_a43.wav', 'Drum Machine')
lt41, _ = render(KIT, 0.5, ['41:0:0.2:100'], 'tr707_a41.wav', 'Drum Machine')
c.check(np.array_equal(lt41, lt43), 'Setting A: 43 = 41 (Low Tom)')

# Deslizador (ley lineal): BD al 50 % = -6,02 dB; el SD no cambia
full, _ = render(KIT, 0.5, ['36:0:0.2:100'], 'tr707_bd100.wav', 'Drum Machine')
half, _ = render(KIT + ['--param=d707BdLevel=0.5'], 0.5, ['36:0:0.2:100'], 'tr707_bd50.wav', 'Drum Machine')
ratio = np.abs(half).max() / np.abs(full).max()
c.check(abs(20 * np.log10(ratio) + 6.02) < 0.05, 'BD al 50 %%: %.2f dB (esperado -6,02)' % (20 * np.log10(ratio)))
sd, _ = render(KIT + ['--param=d707BdLevel=0.5'], 0.5, ['38:0:0.2:100'], 'tr707_sd_bd50.wav', 'Drum Machine')
sd_ref, _ = render(KIT, 0.5, ['38:0:0.2:100'], 'tr707_sd.wav', 'Drum Machine')
c.check(np.array_equal(sd, sd_ref), 'BD no toca la caja (bit a bit)')
# Los deslizadores del 727 no actúan en el 707
other, _ = render(KIT + ['--param=d727BgLevel=0.2'], 0.5, ['36:0:0.2:100'], 'tr707_bg.wav', 'Drum Machine')
c.check(np.array_equal(other, full), 'd727BgLevel no toca el 707 (bit a bit)')
smooth, _ = render(KIT + ['--param=d707Interp=1'], 0.5, ['36:0:0.2:100'], 'tr707_smooth.wav', 'Drum Machine')
c.check(not np.array_equal(smooth, full), 'DAC Smooth: distinto de Hold')

# Las ROM del 727 (por número de pieza) se rechazan: con solo ellas, silencio
only727 = tempfile.mkdtemp()
for name, data in (('15179694.bin', rom8), ('15179695.bin', rom8)):
    with open(os.path.join(only727, name), 'wb') as f:
        f.write(data)
os.environ['KONI_TR707_ROMS'] = only727
x, _ = render(KIT, 0.5, ['36:0:0.2:100'], 'tr707_727roms.wav', 'Drum Machine')
c.check(np.abs(x).max() == 0.0, 'ROM del TR-727 en la carpeta del 707: rechazadas (silencio)')
os.environ['KONI_TR707_ROMS'] = synth

# Memoria (d707Pattern; rhythms/TR-707/01.mid): BD2 (nota 36) en los pasos 1, 5, 9 y 13 a 120 BPM: golpes cada 500 ms


def varlen(n):
    out = [n & 0x7f]
    n >>= 7
    while n:
        out.insert(0, (n & 0x7f) | 0x80)
        n >>= 7
    return bytes(out)


def write_midi(path, name, notes):
    meta = lambda kind, data: b'\xff' + bytes([kind]) + varlen(len(data)) + data
    step = 24
    ev = [(0, meta(0x03, name.encode())), (0, meta(0x58, bytes([4, 2, 24, 8]))),
          (0, meta(0x01, b'KoniSynth rhythm: 16 steps, 4 per beat'))]
    for s, note in notes:
        ev += [(s * step, bytes([0x99, note, 95])), (s * step + 12, bytes([0x89, note, 0]))]
    ev.sort(key=lambda e: (e[0], e[1][0] == 0x99))
    body, now = b'', 0
    for t, e in ev:
        body += varlen(t - now) + e
        now = t
    body += varlen(16 * step - now) + meta(0x2f, b'')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 96) + b'MTrk' + struct.pack('>I', len(body)) + body)


tmp = os.path.join(RENDERS, 'tr707_rhythms_tmp')
shutil.rmtree(tmp, ignore_errors=True)
os.environ['KONISYNTH_RHYTHMS_DIR'] = tmp
write_midi(os.path.join(tmp, 'TR-707', '01.mid'), 'TR-707 A-1', [(0, 36), (4, 36), (8, 36), (12, 36)])
write_midi(os.path.join(tmp, 'TR-727', '01.mid'), 'TR-727 A-1', [(2, 60)])  # la del 727 no suena con el 707
MEM = KIT + ['--param=drumTempo=120']
x, fs = render(MEM + ['--param=d707Pattern=1'], 2.0, [], 'tr707_mem.wav', 'Drum Machine')
onsets = []
for t in (0.0, 0.5, 1.0, 1.5):
    seg = np.abs(x[int(t * fs):int((t + 0.2) * fs)])
    onsets.append((int(t * fs) + np.flatnonzero(seg > 1e-4)[0]) / fs if seg.max() > 0.01 else -1)
steps = np.diff(onsets)
c.check(min(onsets) >= 0 and np.all(np.abs(steps - 0.5) < 0.002),
        'memoria A-1: 4 golpes cada 500 ms (%s ms)' % ', '.join('%.1f' % (1000 * s) for s in steps))
quiet = np.abs(x[int(0.25 * fs):int(0.45 * fs)]).max()
c.check(quiet < 1e-3, 'la memoria del 727 no suena con el 707 (pico entre golpes %.4f)' % quiet)
shutil.rmtree(tmp, ignore_errors=True)
for d in (synth, only727):
    shutil.rmtree(d, ignore_errors=True)

raise SystemExit(c.summary())

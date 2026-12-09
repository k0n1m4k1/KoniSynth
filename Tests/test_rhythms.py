# Ritmos de usuario de punta a punta (Engines/UserRhythms.h): un MIDI escrito aquí con el mismo patrón que uno de fábrica
# suena bit a bit igual que el de fábrica en la caja de ritmos, el Omnichord (con su bajo en el canal 2) y el VL-1. Usa una
# carpeta temporal (KONISYNTH_RHYTHMS_DIR) y no toca la del usuario.
import os, shutil, struct
from common import RENDERS, Checker, render
import numpy as np

TMP = os.path.join(RENDERS, 'rhythms_tmp')
shutil.rmtree(TMP, ignore_errors=True)
os.environ['KONISYNTH_RHYTHMS_DIR'] = TMP  # lo heredan los procesos de KoniBench

TPQ = 96


def varlen(n):
    out = [n & 0x7f]
    n >>= 7
    while n:
        out.insert(0, (n & 0x7f) | 0x80)
        n >>= 7
    return bytes(out)


def meta(kind, data):
    return b'\xff' + bytes([kind]) + varlen(len(data)) + data


def write_midi(path, name, steps, per_beat, notes):
    """MIDI tipo 0 como el que guarda KoniSynth: notes = [(paso, canal 1-16, nota, velocity)]."""
    step = TPQ // per_beat
    ev = [(0, meta(0x03, name.encode())), (0, meta(0x58, bytes([4, 2, 24, 8]))),
          (0, meta(0x01, ('KoniSynth rhythm: %d steps, %d per beat' % (steps, per_beat)).encode()))]
    for s, ch, n, v in notes:
        ev.append((s * step, bytes([0x90 | (ch - 1), n, v])))
        ev.append((s * step + step // 2, bytes([0x80 | (ch - 1), n, 0])))
    ev.sort(key=lambda e: (e[0], e[1][0] == 0x90))  # a igual tiempo, note off antes que note on
    body, now = b'', 0
    for t, e in ev:
        body += varlen(t - now) + e
        now = t
    body += varlen(steps * step - now) + meta(0x2f, b'')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, TPQ) + b'MTrk' + struct.pack('>I', len(body)) + body)


def lane(pattern, ch, note):
    return [(i, ch, note, 127 if c == 'X' else 95 if c == 'x' else 57) for i, c in enumerate(pattern) if c != '.']


c = Checker('ritmos de usuario')

# Caja de ritmos: Rock 1 de fábrica (Engines/RhythmPatterns.h) = índice 1; User 1 = 1 + 33 de fábrica
write_midi(os.path.join(TMP, 'Drum Machine', 'User 1.mid'), 'Rock copy', 16, 4,
           lane('x.......x.x.....', 10, 36) + lane('....X.......X...', 10, 38) + lane('x.x.x.x.x.x.x.x.', 10, 42))
a, _ = render(['--param=drumPattern=1'], 3.0, [], 'rh_dm_fac.wav', 'Drum Machine')
b, _ = render(['--param=drumPattern=34'], 3.0, [], 'rh_dm_user.wav', 'Drum Machine')
c.check(np.abs(a).max() > 0.01 and np.array_equal(a, b), 'caja de ritmos: User 1 = Rock 1 de fábrica, bit a bit (pico %.3f)' % np.abs(a).max())
e, _ = render(['--param=drumPattern=35'], 1.0, [], 'rh_dm_empty.wav', 'Drum Machine')
c.check(np.abs(e).max() == 0.0, 'caja de ritmos: ranura vacía (User 2) en silencio')

# Omnichord: Rock 1 de fábrica (índice 1) con su bajo; User 1 = 1 + 12. Acorde de Do mantenido (C3, por debajo de Split)
write_midi(os.path.join(TMP, 'Omnichord', 'User 1.mid'), 'Rock copy', 16, 4,
           lane('x.......x.x.....', 10, 36) + lane('....X.......X...', 10, 38) + lane('x.x.x.x.x.x.x.x.', 10, 42)
           + [(0, 2, 48, 95), (8, 2, 48, 95), (10, 2, 55, 95)])
a, _ = render(['--param=omniRhythm=1'], 3.0, ['48:0:3:100'], 'rh_om_fac.wav', 'Omnichord')
b, _ = render(['--param=omniRhythm=13'], 3.0, ['48:0:3:100'], 'rh_om_user.wav', 'Omnichord')
c.check(np.abs(a).max() > 0.01 and np.array_equal(a, b), 'Omnichord: User 1 = Rock 1 de fábrica con el bajo del canal 2, bit a bit')

# VL-1: Rock 1 de fábrica (índice 5: Pock Peek Noise Noise Pock Peek Noise Peek, corcheas) en semicorcheas; User 1 = 1 + 10
write_midi(os.path.join(TMP, 'Casio VL-1', 'User 1.mid'), 'Rock copy', 16, 4,
           lane('x.......x.......', 10, 36) + lane('..x.......x...x.', 10, 37) + lane('....x.x.....x...', 10, 42))
a, _ = render(['--param=vl1Rhythm=5'], 3.0, [], 'rh_vl_fac.wav', 'Casio VL-1')
b, _ = render(['--param=vl1Rhythm=11'], 3.0, [], 'rh_vl_user.wav', 'Casio VL-1')
c.check(np.abs(a).max() > 0.01 and np.array_equal(a, b), 'VL-1: User 1 = Rock 1 de fábrica, bit a bit (pico %.3f)' % np.abs(a).max())

# VL-1, golpes simultáneos: User 2 = Pock y Peek en los mismos pasos; User 3 = solo Pock; User 4 = solo Peek. Sin Poly suena
# uno por paso (Pock gana): igual a User 3 bit a bit. Con Poly suenan los dos: la suma de User 3 y User 4 (dos golpes no
# pasan de la rodilla, 2 picos: la etapa es lineal; tolerancia por el redondeo de coma flotante)
both, pock, peek = 'x...x...x...x...', 'x...x...x...x...', 'x...x...x...x...'
write_midi(os.path.join(TMP, 'Casio VL-1', 'User 2.mid'), 'Chord', 16, 4, lane(both, 10, 36) + lane(both, 10, 37))
write_midi(os.path.join(TMP, 'Casio VL-1', 'User 3.mid'), 'Pock', 16, 4, lane(pock, 10, 36))
write_midi(os.path.join(TMP, 'Casio VL-1', 'User 4.mid'), 'Peek', 16, 4, lane(peek, 10, 37))
m2, _ = render(['--param=vl1Rhythm=12'], 2.0, [], 'rh_vl_ch_mono.wav', 'Casio VL-1')
m3, _ = render(['--param=vl1Rhythm=13'], 2.0, [], 'rh_vl_pock_mono.wav', 'Casio VL-1')
c.check(np.abs(m3).max() > 0.01 and np.array_equal(m2, m3), 'VL-1 sin Poly: Pock + Peek en un paso suena solo Pock, bit a bit')
p2, _ = render(['--param=vl1Rhythm=12', '--param=vl1Poly=1'], 2.0, [], 'rh_vl_ch_poly.wav', 'Casio VL-1')
p3, _ = render(['--param=vl1Rhythm=13', '--param=vl1Poly=1'], 2.0, [], 'rh_vl_pock_poly.wav', 'Casio VL-1')
p4, _ = render(['--param=vl1Rhythm=14', '--param=vl1Poly=1'], 2.0, [], 'rh_vl_peek_poly.wav', 'Casio VL-1')
err = np.abs(p2 - (p3 + p4)).max() / max(np.abs(p2).max(), 1e-12)
c.check(np.abs(p4).max() > 0.01 and err < 1e-4 and not np.array_equal(p2, p3),
        'VL-1 con Poly: Pock + Peek en un paso = suma de los dos por separado (error %.1e del pico)' % err)


# Memoria de la TR-808 (formato ampliado: secciones con marcador). Golpe de RS (nota 37, corto) en un paso distinto por
# sección para saber cuál suena: A paso 0, B paso 8, FILL (memoria 13, A) paso 4. 120 BPM, 4 por negra: compás de 2 s
def write_sections(path, name, sections):
    """sections = [(marcador, pasos, por negra, [pasos con RS])], una tras otra."""
    ev, at = [(0, meta(0x03, name.encode())), (0, meta(0x58, bytes([4, 2, 24, 8])))], 0
    for marker, steps, per_beat, hits in sections:
        step = TPQ // per_beat
        ev.append((at, meta(0x06, marker.encode())))
        ev.append((at, meta(0x01, ('KoniSynth rhythm: %d steps, %d per beat' % (steps, per_beat)).encode())))
        for s in hits:
            ev.append((at + s * step, bytes([0x99, 37, 95])))
            ev.append((at + s * step + step // 2, bytes([0x89, 37, 0])))
        at += steps * step
    ev.sort(key=lambda e: (e[0], e[1][0] in (0x99,)))
    body, now = b'', 0
    for t, e in ev:
        body += varlen(t - now) + e
        now = t
    body += varlen(at - now) + meta(0x2f, b'')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, TPQ) + b'MTrk' + struct.pack('>I', len(body)) + body)


def onsets(x, fs):
    """Instantes (s) en que la envolvente cruza el 30 % del pico tras 60 ms por debajo."""
    env = np.abs(x)
    thr, out, quiet = 0.3 * env.max(), [], int(0.06 * fs)
    last = -quiet
    for i in np.flatnonzero(env > thr):
        if i - last >= quiet:
            out.append(i / fs)
        last = i
    return out


write_sections(os.path.join(TMP, 'TR-808', '01.mid'), 'TR-808 1', [('A', 16, 4, [0]), ('B', 16, 4, [8])])
write_sections(os.path.join(TMP, 'TR-808', '13.mid'), 'TR-808 13', [('A', 16, 4, [4])])
x, fs = render(['--param=d808Basic=1', '--param=d808BasicVar=1', '--param=d808Measures=1'], 8.0, [], 'rh_808_ab.wav', 'Drum Machine')
got = onsets(x, fs)
want = [0.0, 2.5, 5.0, 6.5]  # A (0), FILL (2 + 0,5), B (4 + 1), FILL (6 + 0,5)
ok = len(got) == len(want) and all(abs(g - w) < 0.005 for g, w in zip(got, want))
c.check(ok, '808: AB + AUTO FILL cada 2 = A, FILL, B, FILL (golpes en %s s; esperado %s)' % (['%.3f' % g for g in got], want))

# Rejilla de 8 por negra y 8 pasos (un compás de una negra, 0,5 s): RS en los pasos 0 y 4 = cada 0,25 s
write_sections(os.path.join(TMP, 'TR-808', '02.mid'), 'TR-808 2', [('A', 16, 4, [0]), ('B', 8, 8, [0, 4])])
x, fs = render(['--param=d808Basic=2', '--param=d808BasicVar=2'], 2.0, [], 'rh_808_grid8.wav', 'Drum Machine')
got = onsets(x, fs)
want = [0.25 * k for k in range(8)]
ok = len(got) == len(want) and all(abs(g - w) < 0.005 for g, w in zip(got, want))
c.check(ok, '808: B de 8 pasos a 8 por negra = golpe cada 0,25 s (%s)' % ['%.3f' % g for g in got])

# Cambio de rejilla entre compases (AB): A = 4 pasos a 4 por negra (golpe en 0), B = 3 pasos a 3 por negra (golpes en 0, 1,
# 2): cada negra de B, tres golpes a 1/6 s; el reloj reescala la fracción del paso al cambiar
write_sections(os.path.join(TMP, 'TR-808', '03.mid'), 'TR-808 3', [('A', 4, 4, [0]), ('B', 3, 3, [0, 1, 2])])
x, fs = render(['--param=d808Basic=3', '--param=d808BasicVar=1'], 2.0, [], 'rh_808_mixed.wav', 'Drum Machine')
got = onsets(x, fs)
want = [0.0, 0.5, 0.5 + 1 / 6, 0.5 + 2 / 6, 1.0, 1.5, 1.5 + 1 / 6, 1.5 + 2 / 6]
err = max((abs(g - w) for g, w in zip(got, want)), default=1.0)
c.check(len(got) == len(want) and err < 0.012,
        '808: A a 4 por negra y B a 3 alternos: golpes a su hora (error máx. %.1f ms; %s)' % (1000 * err, ['%.3f' % g for g in got]))

# Sin BASIC RHYTHM (Off) la memoria no suena: la lista de Pattern en Off = silencio
x, _ = render(['--param=d808Basic=0'], 1.0, [], 'rh_808_off.wav', 'Drum Machine')
c.check(np.abs(x).max() == 0.0, '808: BASIC RHYTHM Off y Pattern Off = silencio')

shutil.rmtree(TMP, ignore_errors=True)
raise SystemExit(c.summary())

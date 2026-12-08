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

# Caja de ritmos: Rock 1 de fábrica (Engines/RhythmPatterns.h) = índice 1; User 1 = 1 + 29 de fábrica
write_midi(os.path.join(TMP, 'Drum Machine', 'User 1.mid'), 'Rock copy', 16, 4,
           lane('x.......x.x.....', 10, 36) + lane('....X.......X...', 10, 38) + lane('x.x.x.x.x.x.x.x.', 10, 42))
a, _ = render(['--param=drumPattern=1'], 3.0, [], 'rh_dm_fac.wav', 'Drum Machine')
b, _ = render(['--param=drumPattern=30'], 3.0, [], 'rh_dm_user.wav', 'Drum Machine')
c.check(np.abs(a).max() > 0.01 and np.array_equal(a, b), 'caja de ritmos: User 1 = Rock 1 de fábrica, bit a bit (pico %.3f)' % np.abs(a).max())
e, _ = render(['--param=drumPattern=31'], 1.0, [], 'rh_dm_empty.wav', 'Drum Machine')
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

shutil.rmtree(TMP, ignore_errors=True)
raise SystemExit(c.summary())

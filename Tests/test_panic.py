# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# PANIC (aquí con CC 120, el mismo panic() que el botón y la acción de MIDI learn): silencio total desde la muestra en que llega
# (el bloque se parte en su posición: lo de antes es idéntico a un render sin el CC 120).
# Por motor, una nota sostenida con reverb, muelles, flanger, eco y Leslie: tras el panic, el pico no pasa del de ese motor en
# reposo (sin notas; algunos chips dan continua en reposo). Los ritmos que suenan solos (Drum Machine, Omnichord, VL-1) y ANS con
# Hold quedan parados hasta la siguiente nota y vuelven con ella. Drum Machine, Omnichord y VL-1 vuelven también al elegir otro
# ritmo (aquí con un CC aprendido; antes, con un CC 120 del controlador, elegir ritmos con el ratón no hacía nada), no al
# elegir el mismo, y un panic con otro motor no los deja parados.
import os, subprocess, sys
import numpy as np
from common import EXE, VST, RENDERS, SEED, Checker, analysis

c = Checker('panic')
FS, BS = 48000, 256  # render de KoniBench: 48 kHz, bloques de 256
FX = ['--param=ambientOn=1', '--param=springOn=1', '--param=flangerOn=1', '--param=echoOn=1', '--param=leslieOn=1']
START = FS  # muestra del CC 120 de t = 1,0 s (a mitad del bloque 187, que empieza en 47 872): el panic se aplica ahí


def peak(args, secs, notes):
    """Pico por muestra (máximo de los dos canales) de un render estéreo."""
    path = os.path.join(RENDERS, 'panic.wav')
    r = subprocess.run([EXE, VST, 'render', path, str(secs), '--stereo', SEED] + args + notes, capture_output=True, text=True)
    if r.returncode != 0 or 'aviso' in r.stdout:
        raise RuntimeError('render falló: %s\n%s' % (' '.join(args + notes), r.stdout + r.stderr))
    x, _ = analysis.read_wav(path)
    return np.abs(x).max(axis=1) if x.ndim > 1 else np.abs(x)


def db(v):
    return 20 * np.log10(max(float(v), 1e-9))


ENGINES = ['KoniSynth', 'Theremin', 'Casio VL-1', 'Stylophone', 'Omnichord', 'Drum Machine', 'Yamaha DX7 (FM 6-Op)', '8-Bit/DPCM',
           'Polivoks', 'ANS', 'Mega Drive', 'SNES', 'N64', 'OPL (AdLib / Sound Blaster)', 'Roland MT-32', 'Gravis UltraSound']
for k, name in enumerate(ENGINES):
    base = ['--param=engine=%d' % k] + FX
    held = peak(base, 1.6, ['60:0.1:1.5:100', 'cc:1.0:120:0:1'])
    control = peak(base, 1.6, ['60:0.1:1.5:100'])
    idle = peak(base, 1.6, [])
    before, after, rest = held[FS // 2:FS].max(), held[START:].max(), idle[START:].max()
    same = np.array_equal(held[:START], control[:START])
    c.check(after <= rest * 1.0001 + 1e-9 and same,
            '%-28s antes %6.1f dBFS (= sin CC 120: %s); tras el panic %6.1f dBFS (reposo %6.1f)' % (name, db(before), same, db(after), db(rest)))

for name, args in (('Drum Machine, patrón 5', ['--param=engine=5', '--param=drumPattern=5']),
                   ('Omnichord, ritmo 1', ['--param=engine=4', '--param=omniRhythm=1']),
                   ('Casio VL-1, ritmo 1', ['--param=engine=2', '--param=vl1Rhythm=1']),
                   ('ANS con Hold', ['--param=engine=9', '--param=ansHold=1', '--param=ansScore=1'])):
    x = peak(args, 3.2, ['cc:1.0:120:0:1', '60:2.5:0.5:100'])
    note_block = (int(2.5 * FS) // BS) * BS  # vuelve en el bloque de la nota (desde su principio: hasta 5,3 ms antes)
    before, stopped, again = x[FS // 5:FS].max(), x[START + BS:note_block].max(), x[note_block:].max()
    c.check(before > 1e-3 and stopped == 0 and again > 1e-3,
            '%-28s antes %6.1f dBFS; parado %6.1f dBFS hasta la nota; con ella %6.1f dBFS' % (name, db(before), db(stopped), db(again)))

# Otro ritmo tras el panic: vuelve en el bloque del CC (CC aprendido: drumPattern 67 opciones, 20/127 -> 10; omniRhythm 21,
# 40/127 -> 6). El mismo ritmo (10/127 -> 5, ya elegido): sigue parado
CHANGE = int(2.0 * FS)
for name, args, cc in (('Drum Machine, otro ritmo', ['--param=engine=5', '--param=drumPattern=5', '--learn=21:drumPattern'], 20),
                       ('Omnichord, otro ritmo', ['--param=engine=4', '--param=omniRhythm=1', '--learn=21:omniRhythm'], 40),
                       ('Drum Machine, mismo ritmo', ['--param=engine=5', '--param=drumPattern=5', '--learn=21:drumPattern'], 10)):
    x = peak(args, 3.2, ['cc:1.0:120:0:1', 'cc:2.0:21:%d:1' % cc])
    change_block = (CHANGE // BS) * BS
    stopped, again = x[START + BS:change_block].max(), x[change_block:].max()
    resumes = 'mismo' not in name
    c.check(stopped == 0 and (again > 1e-3 if resumes else again == 0),
            '%-28s parado %6.1f dBFS; tras elegir %s %6.1f dBFS' % (name, db(stopped), 'otro' if resumes else 'el mismo', db(again)))

# Panic con el DX7 y, después, la Drum Machine (engine por un CC aprendido, 37/127 -> 5): su ritmo suena sin nota
x = peak(['--param=engine=6', '--param=drumPattern=5', '--learn=22:engine'], 3.2, ['cc:1.0:120:0:1', 'cc:2.0:22:37:1'])
after = x[(CHANGE // BS) * BS:].max()
c.check(after > 1e-3, '%-28s ritmo tras el cambio de motor %6.1f dBFS' % ('Panic en otro motor', db(after)))
sys.exit(c.summary())

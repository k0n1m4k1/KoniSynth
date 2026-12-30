# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Regresión bit a bit: render de los motores y de cada caja de ritmos con semilla fija y SHA-256 del WAV frente a
# Tests/regression_ref.json.
# "python test_regression.py save" regenera la referencia (solo tras un cambio de sonido intencionado y verificado).
import os, sys, hashlib, json, wave
import numpy as np
from common import EXE, VST, RENDERS, SEED, Checker
import subprocess

CASES = {
    'synth': ['Engine=KoniSynth', 'Unison Voices=3', 'Unison Spread=0.8'],
    'theremin': ['Engine=Theremin', 'Theremin Volume=0.8', 'Theremin Pitch=0.5'],
    'vl1': ['Engine=Casio VL-1', 'VL-1 Rhythm=Rock 1'],
    'stylo': ['Engine=Stylophone'], 'omni': ['Engine=Omnichord', 'Omnichord Rhythm=Rock 1'],
    'drums': ['Engine=Drum Machine', 'Drum Pattern=Rock 1'], 'fm': ['Engine=Yamaha DX7 (FM 6-Op)', 'FM OP2 Level=80'],
    'chip': ['Engine=8-Bit/DPCM', '8-Bit/DPCM Voice=Poly'], 'polivoks': ['Engine=Polivoks'], 'ans': ['Engine=ANS'],
    'md': ['Engine=Mega Drive', 'MD OP3 Total Level=30', 'MD Algorithm=4'], 'snes': ['Engine=SNES', 'SNES Echo=1', 'SNES Source=Strings'],
    'minimoog': ['Engine=Minimoog Model D', 'Minimoog Emphasis=6', 'Minimoog Noise On=On', 'Minimoog Noise Volume=3'],
    'aelita': ['Engine=Aelita', '--param=aeOn2=1', '--param=aeVol2=6', '--param=aeWave2=2', '--param=aeCutoff=5',
               '--param=aeRes=6', '--param=aeDrift=0.3'],
    'alisa1377': ['Engine=Alisa', '--param=alHarmOn=1', '--param=alHarmonics=6', '--param=alLfoOn=1', '--param=alFm=3',
                  '--param=alLfoRate=6', '--param=alReso=5'],
    'alisa1387': ['Engine=Alisa', '--param=alModel=1', '--param=alMix2=7', '--param=alInterval=4', '--param=alNoise=3',
                  '--param=alFiltEnvOn=1', '--param=alFiltEnvAmt=5', '--param=alFDecay=5', '--param=alReso=5'],
}
NOTES = ['60:0.05:0.6:100', '64:0.1:0.5:90', '67:0.15:0.4:80']

# Cajas de ritmos sin ROM (valor de drumModel). La TR-808 ya va en 'drums'
DRUM_KITS = {'minipops': 0, 'paia': 1, 'cr78': 2, 'tr808keys': 3, 'tr606': 5, 'tr909': 7}
# Teclas GM: bombo, caja, tom, charles cerrado y abierto, plato, cencerro y conga, sueltas y con un redisparo del bombo
DRUM_NOTES = ['36:0.02:0.1:100', '38:0.15:0.1:90', '45:0.28:0.1:100', '42:0.40:0.05:80', '46:0.50:0.1:100',
              '49:0.62:0.1:110', '56:0.75:0.1:100', '64:0.86:0.1:100', '36:0.96:0.1:127', '36:1.02:0.1:100']
for kit_name, kit in DRUM_KITS.items():
    CASES[kit_name] = ['Engine=Drum Machine', '--param=drumModel=%d' % kit]
# TR-909: sin charles ni platos. Salen de ROM que solo tienen algunos equipos y el resultado dependería de ellas
ROM_KEYS_909 = ('42:', '46:', '49:')


def notes_for(case):
    if case not in DRUM_KITS:
        return NOTES
    if case == 'tr909':
        return [note for note in DRUM_NOTES if not note.startswith(ROM_KEYS_909)]
    return DRUM_NOTES

REF = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'regression_ref.json')

res = {}
for k, p in CASES.items():
    path = os.path.join(RENDERS, 'rf_' + k + '.wav')
    r = subprocess.run([EXE, VST, 'render', path, '1.2'] + p + [SEED] + notes_for(k), capture_output=True, text=True)
    if r.returncode != 0:
        print(k, r.stdout, r.stderr); sys.exit(1)
    w = wave.open(path); raw = w.readframes(w.getnframes())
    b = np.frombuffer(raw, np.uint8).reshape(-1, 3)
    x = (b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8) | (b[:, 2].astype(np.int32) << 16))
    x = np.where(x >= 1 << 23, x - (1 << 24), x) / float(1 << 23)
    res[k] = dict(h=hashlib.sha256(raw).hexdigest()[:16], rms=float(20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)))

if sys.argv[1:] == ['save']:
    json.dump(res, open(REF, 'w'), indent=1); print('referencia guardada')
    sys.exit(0)
old = json.load(open(REF))
c = Checker('regresión')
for k in res:
    c.check(res[k]['h'] == old[k]['h'], '%-9s %s (RMS %+.2f dB)' % (k, 'idéntico' if res[k]['h'] == old[k]['h'] else 'DISTINTO', res[k]['rms'] - old[k]['rms']))
sys.exit(c.summary())

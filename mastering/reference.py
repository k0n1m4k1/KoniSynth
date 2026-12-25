# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Curva de referencia del balance tonal: media de las octavas (densidad por octava, alineada en 250 Hz-2 kHz) de una
# carpeta de grabaciones de referencia. Solo se guardan los niveles por octava (un JSON), nunca el audio: las grabaciones
# se quedan donde las ponga el usuario (análisis privado).
# Uso: python mastering/reference.py <carpeta> <salida.json> [--glob "*.flac"]
import os, sys, glob, json, argparse
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
from audio import read
from analyze import bands, OCT

def curve (files):
    widths = np.array ([c * (2**.5 - 2**-.5) for c in OCT]); rows = []
    for f in files:
        x, fs = read (f, 48000 if not f.lower().endswith ('.wav') else None)
        b = bands (x, fs) - 10 * np.log10 (widths); rows.append (b - b[3:7].mean())
        print (f'  {os.path.basename (f)}: ' + ' '.join (f'{v:+5.1f}' for v in rows[-1]))
    R = np.array (rows)
    return dict (octaves=OCT, bands=R.mean (0).tolist(), spread=R.std (0).tolist(), n=len (rows))

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Build a tonal-balance reference curve'); ap.add_argument ('folder'); ap.add_argument ('out')
    ap.add_argument ('--glob', default='*'); a = ap.parse_args()
    F = sorted (f for f in glob.glob (os.path.join (a.folder, a.glob)) if f.lower().endswith (('.wav', '.flac', '.mp3', '.m4a', '.ogg', '.opus', '.aiff')))
    if not F: sys.exit ('sin ficheros de audio en ' + a.folder)
    c = curve (F); json.dump (c, open (a.out, 'w', encoding='utf-8'), indent=1)
    print ('media  ' + ' '.join (f'{v:+5.1f}' for v in c['bands'])); print ('desv.  ' + ' '.join (f'{v:5.1f}' for v in c['spread']))

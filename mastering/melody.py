# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Medidas de melodía y choques con la armonía, para revisar una composición antes de escucharla.
# notes: lista de (inicio s, nota MIDI, duración s[, velocidad]). Los choques se miden en milisegundos, no en pulsos: la
# misma nota de paso dura lo mismo a 80 BPM en negras que a 160 BPM a medio tiempo.
import numpy as np

PENTA = [{(r + i) % 12 for i in (0, 3, 5, 7, 10)} for r in range(12)]   # pentatónicas menores (= mayores relativas)

def stats (notes):
    """% del tiempo en la pentatónica que mejor encaja, % de pasos de semitono entre los pasos de 1-2 semitonos,
    tesitura (semitonos) y repetición (proporción de grupos de 4 intervalos que ya habían sonado)."""
    if len (notes) < 2: return dict (penta=0.0, semis=0.0, range=0, repeat=0.0, n=len (notes))
    N = sorted (notes); p = [n[1] for n in N]; d = [n[2] for n in N]; t = sum (d)
    penta = 100 * max (sum (dd for pp, dd in zip (p, d) if pp % 12 in P) for P in PENTA) / t
    st = [abs (b - a) for a, b in zip (p, p[1:]) if 0 < abs (b - a) <= 2]
    iv = [b - a for a, b in zip (p, p[1:])]; g = [tuple (iv[i:i + 4]) for i in range (len (iv) - 3)]
    seen = set(); rep = 0
    for x in g:
        rep += x in seen; seen.add (x)
    return dict (penta=penta, semis=100 * sum (x == 1 for x in st) / max (1, len (st)), range=max (p) - min (p),
                 repeat=100 * rep / max (1, len (g)), n=len (N))

def judge (s):
    """Comentario corto con los objetivos de la skill del disco: semitonos 20-35 %; pentatónica <= 75 % (la música tonal
    da 65-90 % porque las notas del acorde de tónica caen dentro; por encima de 80 % suena a pentatónica)."""
    w = []
    if s['semis'] < 20: w.append ('pocos semitonos: previsible')
    if s['semis'] > 45: w.append ('muy cromática: suena a escala, no a gancho')
    if s['penta'] > 80: w.append ('casi pentatónica')
    if s['repeat'] > 70: w.append ('se repite mucho')
    return '; '.join (w) or 'bien'

def clashes (notes, chord_at, min_ms=300, step_ms=500):
    """Notas de al menos min_ms a un semitono de una nota del acorde (y fuera de él). Las que resuelven por grado
    (1-2 semitonos) a una nota del acorde en menos de step_ms se cuentan como tensiones resueltas, no como choques.
    chord_at(t) -> conjunto de clases de altura (0-11) del acorde que suena en t."""
    N = sorted (notes); bad = []; ok = []
    for i, n in enumerate (N):
        t, p, d = n[0], n[1], n[2]
        if d * 1000 < min_ms: continue
        C = chord_at (t + d / 2); pc = p % 12
        if pc in C or not any ((pc - c) % 12 in (1, 11) for c in C): continue
        nx = N[i + 1] if i + 1 < len (N) else None
        if nx and nx[0] - (t + d) < step_ms / 1000 and 1 <= abs (nx[1] - p) <= 2 and nx[1] % 12 in chord_at (nx[0] + .01):
            ok.append ((t, p)); continue
        bad.append ((t, p, d))
    return bad, ok

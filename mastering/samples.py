# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Índice y búsqueda de una colección de samples del usuario (p. ej. las expansiones de MPC: "Género-Tipo-Nombre.WAV" y los
# instrumentos multimuestra "Inst-Familia-Nombre-NNN Nota[ vel].WAV", con NNN = nota MIDI). Los samples no se copian: el índice
# (TSV) guarda la ruta, y el audio se queda donde está. Se usan para componer, nunca se distribuyen.
# Uso: python mastering/samples.py index <carpeta> <indice.tsv>
#      python mastering/samples.py find <indice.tsv> <palabras...> [--type Kick] [--max 20]
import os, re, sys, wave, argparse

COLS = ['path', 'pack', 'genre', 'type', 'name', 'note', 'vel', 'dur', 'fs', 'ch']

def parse (fn):
    """Género, tipo, nombre, nota MIDI y capa de velocidad a partir del nombre del fichero."""
    b = os.path.splitext (fn)[0]; g = t = ''; note = vel = ''
    m = re.match (r'Inst-([^-]+)-(.+?)-(\d{3}) ([A-G][b#]?-?\d)(?: (\d+))?$', b)
    if m: return 'Inst', m[1], m[2], m[3], m[5] or ''
    p = b.split ('-', 2)
    if len (p) == 3: g, t, b = p
    elif len (p) == 2: t, b = p
    return g, t, b.strip(), note, vel

def header (p):
    try:
        with wave.open (p) as w: return w.getnframes() / w.getframerate(), w.getframerate(), w.getnchannels()
    except Exception:
        return 0.0, 0, 0                                    # WAV en coma flotante o con cabecera no estándar

def index (root):
    rows = []; seen = set()
    for d, _, files in os.walk (root):
        if '[Previews]' in d: continue                      # vistas previas de kits: mezclas, no sonidos sueltos
        for f in files:
            if not f.lower().endswith (('.wav', '.aif', '.aiff')) or f.lower().startswith ('project preview'): continue
            p = os.path.join (d, f); key = (f.lower(), os.path.getsize (p))
            if key in seen: continue                        # los kits de las plantillas repiten los mismos ficheros
            seen.add (key); pack = os.path.relpath (p, root).split (os.sep)[0].split ('.')[-1]
            dur, fs, ch = header (p); rows.append ([p, pack, *parse (f), f'{dur:.3f}', str (fs), str (ch)])
    return rows

def load (tsv):
    with open (tsv, encoding='utf-8') as f:
        h = f.readline().rstrip ('\n').split ('\t'); return [dict (zip (h, l.rstrip ('\n').split ('\t'))) for l in f]

def find (rows, words=(), type=None, genre=None, pack=None, maxdur=None):
    w = [x.lower() for x in words]; out = []
    for r in rows:
        s = (r['genre'] + ' ' + r['type'] + ' ' + r['name'] + ' ' + r['pack']).lower()
        if all (x in s for x in w) and (not type or r['type'].lower() == type.lower()) and (not genre or r['genre'].lower() == genre.lower()) \
           and (not pack or pack.lower() in r['pack'].lower()) and (maxdur is None or float (r['dur']) <= maxdur):
            out.append (r)
    return out

def instrument (rows, name):
    """Zonas de un instrumento multimuestra: {nota MIDI: ruta} (la capa de velocidad más alta de cada nota)."""
    z = {}
    for r in rows:
        if r['genre'] == 'Inst' and r['name'] == name and r['note']:
            n = int (r['note']); v = int (r['vel'] or 127)
            if n not in z or v > z[n][0]: z[n] = (v, r['path'])
    return {n: p for n, (v, p) in sorted (z.items())}

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Index / search a user sample collection'); sp = ap.add_subparsers (dest='cmd', required=True)
    a = sp.add_parser ('index'); a.add_argument ('root'); a.add_argument ('out')
    b = sp.add_parser ('find'); b.add_argument ('tsv'); b.add_argument ('words', nargs='*'); b.add_argument ('--type'); b.add_argument ('--genre')
    b.add_argument ('--max', type=int, default=25); b.add_argument ('--inst', action='store_true', help='list multisampled instruments')
    o = ap.parse_args()
    if o.cmd == 'index':
        R = index (o.root); os.makedirs (os.path.dirname (os.path.abspath (o.out)), exist_ok=True)
        with open (o.out, 'w', encoding='utf-8', newline='\n') as f:
            f.write ('\t'.join (COLS) + '\n'); [f.write ('\t'.join (r) + '\n') for r in R]
        from collections import Counter
        print (f'{len (R)} samples'); print ('tipos:', ', '.join (f'{k} {v}' for k, v in Counter (r[3] for r in R).most_common (25)))
        print ('géneros:', ', '.join (f'{k} {v}' for k, v in Counter (r[2] for r in R).most_common (30)))
    else:
        R = load (o.tsv)
        if o.inst:
            from collections import Counter
            c = Counter ((r['type'], r['name']) for r in R if r['genre'] == 'Inst')
            for (t, n), k in sorted (c.items()): print (f'{t:10s} {n:32s} {k:3d} zonas')
        else:
            for r in find (R, o.words, o.type, o.genre)[:o.max]: print (f'{r["dur"]:>7}s  {r["genre"]:12s} {r["type"]:8s} {r["name"]:30s}  {r["path"]}')

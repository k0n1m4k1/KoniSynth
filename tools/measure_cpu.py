# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Medida de CPU y memoria por motor con KoniBench (Windows).
#
# Método: KoniBench "render" no cronometra, así que se mide el proceso entero. Cada escenario se renderiza dos veces, una
# larga (LONG s) y una corta (SHORT s); la diferencia de tiempo de pared entre ambas es el coste de procesar (LONG - SHORT)
# segundos de audio, sin la carga del VST3 ni la construcción de los motores (comunes a las dos). Se repite REPS veces,
# intercalando escenarios, y se da mediana y rango. Frecuencia y bloque: los de KoniBench (48 kHz, 256 muestras,
# Bench/KoniBench.cpp kSampleRate / kBlockSize). El render es no tiempo real (setNonRealtime), como una exportación.
#
# Memoria: picos del proceso (PeakWorkingSetSize y PeakPagefileUsage = bytes privados comprometidos) leídos con
# GetProcessMemoryInfo sobre el handle del proceso ya terminado (el objeto sigue vivo mientras el handle esté abierto).
# Referencias: KoniBench sin plugin (carpeta vacía) y KoniBench con el plugin cargado sin render (modo "params").
#
# Uso: python tools/measure_cpu.py <KoniBench.exe> <KoniSynth.vst3> <salida.json> [--reps=5] [--long=60] [--short=1]
#      [--only=<texto>]  (solo escenarios cuyo nombre lo contenga)  [--set=engines|maths|extra|variants|synth]
#      maths: modelos de Math Models; extra: Theremin, ANS y GUS con sonido real; variants: modelos con panel propio
#      (8-Bit, OPL, Stylophone, Omnichord, Minimoog) y la PAiA 3750; synth: las opciones del Synth que más cuestan; fm1: M-VAVE FM-1 con el firmware de --fw=<.fwsc> (el usuario
#      lo aporta; sin él el motor no arranca). En un export el FM-1 avanza la máquina en el hilo de audio, así que el tiempo
#      de pared incluye la emulación; en tiempo real va en un hilo propio (Fm1.h, Worker)
# Copiar antes los binarios a una carpeta propia si otra sesión puede recompilar build/.
import ctypes, ctypes.wintypes as wt, json, os, statistics, subprocess, sys, tempfile, time

SEED = '--prop=randomSeed=5EED'
FS, BLOCK = 48000.0, 256


class PMC(ctypes.Structure):
    _fields_ = [('cb', wt.DWORD), ('PageFaultCount', wt.DWORD), ('PeakWorkingSetSize', ctypes.c_size_t),
                ('WorkingSetSize', ctypes.c_size_t), ('QuotaPeakPagedPoolUsage', ctypes.c_size_t),
                ('QuotaPagedPoolUsage', ctypes.c_size_t), ('QuotaPeakNonPagedPoolUsage', ctypes.c_size_t),
                ('QuotaNonPagedPoolUsage', ctypes.c_size_t), ('PagefileUsage', ctypes.c_size_t),
                ('PeakPagefileUsage', ctypes.c_size_t), ('PrivateUsage', ctypes.c_size_t)]


def run(cmd, cwd, env=None, may_fail=False):
    """Ejecuta y devuelve (segundos de pared, pico de working set en bytes, pico privado en bytes, stdout).
    may_fail: la referencia sin plugin termina con código 1 ("no se encontró ningún plugin"), es lo esperado."""
    t0 = time.perf_counter()
    p = subprocess.Popen(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out, _ = p.communicate()
    dt = time.perf_counter() - t0
    c = PMC(); c.cb = ctypes.sizeof(PMC)
    ok = ctypes.windll.psapi.GetProcessMemoryInfo(wt.HANDLE(int(p._handle)), ctypes.byref(c), c.cb)
    text = out.decode('utf-8', 'replace')
    if not may_fail and (p.returncode != 0 or 'aviso' in text):
        raise RuntimeError('falló: %s\n%s' % (' '.join(cmd[2:8]), text))
    return dt, (c.PeakWorkingSetSize if ok else 0), (c.PeakPagefileUsage if ok else 0), text


def chord(notes, secs):
    return ['%d:0:%g:100' % (n, secs) for n in notes]


def hits(notes, secs, every=0.5):
    """Golpes de batería: todas las notas a la vez cada 'every' s (polifonía de voces del kit)."""
    out, t = [], 0.0
    while t < secs - 0.1:
        out += ['%d:%g:0.1:100' % (n, t) for n in notes]
        t += every
    return out


ENGINES = ['KoniSynth', 'Theremin', 'Casio VL-1', 'Stylophone', 'Omnichord', 'Yamaha DX7 (FM 6-Op)', '8-Bit/DPCM', 'Polivoks',
           'ANS', 'Mega Drive', 'SNES', 'N64', 'OPL (AdLib / Sound Blaster)', 'Roland MT-32', 'Gravis UltraSound',
           'Minimoog Model D', 'Aelita', 'Alisa', 'Bass Station Rack']
KITS = ['Korg Mini Pops 7 (1966)', 'PAiA 3750 Drum Set (1977)', 'Roland CR-78 (1978)', 'Roland TR-808 (1980)',
        'Oberheim DMX (1981)', 'Roland TR-606 (1981)', 'Simmons SDS-V (1981)', 'Roland TR-909 (1983)',
        'Roland TR-707 (1985)', 'Roland TR-727 (1985)']
GM_DRUMS = [36, 38, 42, 46, 45, 50, 39, 49]   # BD SD CH OH LT HT CP CY (mapa GM)
LATIN = [60, 61, 62, 63, 65, 66, 67, 69]      # set del 727: bongós, congas, timbales, agogó, cabasa (DrumMachine.h)
PAIA = [35, 36, 38, 45, 63, 75, 76]           # PAiA 3750: ACCENT BASS, BASS, SNARE, TOM, CONGA, CLAVE, WOOD BLOCK (sus 7 voces)

# Motores cuyo panel cambia de disposición según el modelo: (motor, parámetro de modelo, modelos medidos)
VARIANTS = [
    ('8-Bit/DPCM', '8-Bit/DPCM Model', ['NES NTSC (2A03, 1985)', 'NES PAL (2A07, 1986)', 'Famicom (2A03, 1983)',
                                         'Game Boy (DMG, 1989)', 'GB Color (CGB, 1998)', 'PAL Unadapted (1986)']),
    ('OPL (AdLib / Sound Blaster)', 'OPL Model', ['OPL (YM3526, 1984)', 'OPL2 (YM3812, 1985)', 'OPL3 (YMF262, 1990)',
                                                  'OPLL (YM2413, 1986)', 'VRC7 (Konami, 1991)']),
    ('Stylophone', 'Stylophone Model', ['1968', 'S-1', 'Gen X-2 (experimental)']),
    ('Omnichord', 'Omnichord Model', ['OM-27 (1981)', 'OM-84 (1984)']),
    ('Minimoog Model D', 'Minimoog Model', ['Model C (1970 prototype)', 'Model D (1970)', 'Model D (1978)']),
    ('Alisa', 'Alisa Model', ['Alisa 1377 (c. 1980)', 'Alisa 1387 (1982)']),
]

MATH_MODELS = ['Noise Burst', 'Pick', 'Bow', 'Hammer', 'E-Bow', 'Modal', 'Reed', 'Flute', 'Brass', 'Banded', 'Shaker', 'Mallet']


def scenarios(which='engines', fw=None):
    """(nombre, argumentos fijos, función secs -> notas). which='maths': los modelos de Math Models del Synth (Level 100 %)
    frente al Synth Init, con acorde de 8 notas."""
    s = []
    if which == 'maths':
        s.append(('Synth Init | 8-note chord', ['Engine=KoniSynth'], lambda d: chord([48, 52, 55, 59, 60, 64, 67, 71], d)))
        for m in MATH_MODELS:
            s.append(('Math ' + m + ' | 8-note chord', ['Engine=KoniSynth', 'String Excite=' + m, '--param=stringLevel=1'],
                      lambda d: chord([48, 52, 55, 59, 60, 64, 67, 71], d)))
        return s
    if which == 'synth':
        # Opciones del Synth que cambian el coste, sobre Init y con acorde de 8 notas (parámetros por ID, en valor real)
        saw, ss = ['wave=2'], ['wave=11']
        cx = ['complexOn=1', 'fmIndex=2', 'timbre=0.5']
        for n, ids in (('Init (sine)', []), ('Saw Up', saw), ('Saw Up, Voices 7', saw + ['unisonVoices=7']), ('Super Saw', ss),
                       ('Super Saw in Osc 1, 2 and 3', ss + ['osc2Wave=11', 'osc2Level=1', 'osc3Wave=11', 'subLevel=1']),
                       ('Complex (FM 2, Timbre 50 %)', saw + cx), ('Complex, Buchla 259', saw + cx + ['foldModel=1']),
                       ('Complex, Voices 7', saw + cx + ['unisonVoices=7']),
                       ('Complex, Voices 7, Per Voice', saw + cx + ['unisonVoices=7', 'foldPerVoice=1']),
                       ('Saw Up, Ladder Balanced', saw + ['!filterQuality=1']), ('Saw Up, Ladder High Quality', saw + ['!filterQuality=2'])):
            s.append(('Synth ' + n + ' | 8-note chord', ['Engine=KoniSynth'] + [('--prop=' + i[1:]) if i[0] == '!' else '--param=' + i for i in ids],
                      lambda d: chord([48, 52, 55, 59, 60, 64, 67, 71], d)))
        return s
    if which == 'extra':
        # Motores que no suenan solo con notas en Init: el Theremin suena con la mano de volumen (Theremin Volume; las notas
        # MIDI no lo abren en el render) y el ANS con una partitura en la placa (la de Init es casi muda)
        s.append(('Theremin | pad tone (Volume 80 %)', ['Engine=Theremin', 'Theremin Volume=0.8', 'Theremin Pitch=0.5'], lambda d: []))
        s.append(('ANS | Noise Bands score, Hold', ['Engine=ANS', 'ANS Score=Noise Bands', 'ANS Hold=On'], lambda d: chord([60], d)))
        for n, notes in (('1 note', [60]), ('4-note chord', [60, 64, 67, 71]), ('8-note chord', [48, 52, 55, 59, 60, 64, 67, 71])):
            s.append(('Gravis UltraSound | ' + n, ['Engine=Gravis UltraSound'], lambda d, x=notes: chord(x, d)))
        return s
    if which == 'ddsp':
        # Necesita los modelos: en la carpeta de siempre o en la de la variable de entorno KONI_DDSP_MODELS
        base = ['Engine=DDSP Neural Network']
        harmony = ['--param=ddspEnsOn=1', '--param=ddspEnsMode=1', '--param=ddspSatbAssign=2']
        performers = ['--param=ddspEnsOn=1', '--param=ddspEnsSize=4', '--param=ddspMaxInstances=32']
        eight = [48, 52, 55, 59, 60, 64, 67, 71]
        for name, options, notes in (('1 note', [], [60]), ('8-note chord', [], eight),
                                     ('Auto Harmony quartet', harmony, [60]), ('8 notes x 4 performers', performers, eight)):
            s.append(('DDSP Neural Network | ' + name, base + options, lambda d, x=notes: chord(x, d)))
        return s
    if which == 'fm1':
        base = ['Engine=M-VAVE FM-1', '--prop=fm1Firmware=' + os.path.abspath(fw)]
        for n, notes in (('1 note', [60]), ('8-note chord', [48, 52, 55, 59, 60, 64, 67, 71])):
            s.append(('M-VAVE FM-1 (' + os.path.basename(fw) + ') | ' + n, base, lambda d, x=notes: chord(x, d)))
        return s
    if which == 'variants':
        # Modelos con panel propio dentro de un motor (cada uno con su página en la documentación): 1 y 8 notas (el
        # Stylophone es monofónico: solo 1). Además, la PAiA 3750 (kit añadido después de la medida general)
        for e, pname, models in VARIANTS:
            for m in models:
                base = ['Engine=' + e, pname + '=' + m]
                for n, notes in (('1 note', [60]), ('8-note chord', [48, 52, 55, 59, 60, 64, 67, 71])):
                    if e == 'Stylophone' and n != '1 note':
                        continue
                    s.append((e + ' / ' + m + ' | ' + n, base, lambda d, x=notes: chord(x, d)))
        base = ['Engine=Drum Machine', 'Drum Kit=PAiA 3750 Drum Set (1977)']
        s.append(('PAiA 3750 Drum Set (1977) | pattern Rock 1', base + ['Drum Pattern=Rock 1'], lambda d: []))
        s.append(('PAiA 3750 Drum Set (1977) | 7 voices every 0.5 s', base, lambda d: hits(PAIA, d)))
        return s
    for e in ENGINES:
        base = ['Engine=' + e]
        s.append((e + ' | 1 note', base, lambda d: chord([60], d)))
        s.append((e + ' | 4-note chord', base, lambda d: chord([60, 64, 67, 71], d)))
        s.append((e + ' | 8-note chord', base, lambda d: chord([48, 52, 55, 59, 60, 64, 67, 71], d)))
    for k in KITS:
        base = ['Engine=Drum Machine', 'Drum Kit=' + k]
        pattern = 'Salsa 2-3' if '727' in k else 'Rock 1'
        s.append((k + ' | pattern ' + pattern, base + ['Drum Pattern=' + pattern], lambda d: []))
        notes = LATIN if '727' in k else PAIA if 'PAiA' in k else GM_DRUMS
        s.append((k + ' | %d voices every 0.5 s' % len(notes), base, lambda d, n=notes: hits(n, d)))
    return s


def main():
    exe, vst, out = sys.argv[1], sys.argv[2], sys.argv[3]
    opts = dict(a[2:].split('=', 1) for a in sys.argv[4:] if a.startswith('--'))
    reps, long_s, short_s = int(opts.get('reps', 5)), float(opts.get('long', 60)), float(opts.get('short', 1))
    only = opts.get('only')
    work = tempfile.mkdtemp(prefix='koni_cpu_')
    wav = os.path.join(work, 'm.wav')
    empty = os.path.join(work, 'empty'); os.makedirs(empty, exist_ok=True)
    env = dict(os.environ)

    res = {'long_s': long_s, 'short_s': short_s, 'reps': reps, 'fs': FS, 'block': BLOCK, 'scenarios': {}, 'reference': {}}
    # Referencias de memoria: sin plugin y con el plugin cargado (sin render)
    for name, cmd in [('no plugin', [exe, empty]), ('plugin loaded', [exe, vst, 'params'])]:
        r = [run(cmd, work, env, may_fail=(name == 'no plugin')) for _ in range(reps)]
        res['reference'][name] = {'peak_ws': [x[1] for x in r], 'peak_private': [x[2] for x in r]}
        print(name, 'pico WS %.1f MB, pico privado %.1f MB' % (statistics.median(x[1] for x in r) / 2**20,
                                                               statistics.median(x[2] for x in r) / 2**20), flush=True)
    sc = [x for x in scenarios(opts.get('set', 'engines'), opts.get('fw')) if only is None or only in x[0]]
    data = {n: {'long': [], 'short': [], 'peak_ws': [], 'peak_private': []} for n, _, _ in sc}
    for rep in range(reps):  # intercalado: la deriva del estado de energía se reparte entre escenarios
        for name, base, notes in sc:
            for key, secs in (('short', short_s), ('long', long_s)):
                dt, ws, pv, _ = run([exe, vst, 'render', wav, str(secs)] + base + [SEED] + notes(secs), work, env)
                data[name][key].append(dt)
                if key == 'short':
                    data[name]['peak_ws'].append(ws); data[name]['peak_private'].append(pv)
        print('repetición %d/%d hecha' % (rep + 1, reps), flush=True)
    audio = long_s - short_s
    for name, d in data.items():
        rt = sorted(100.0 * (l - s) / audio for l, s in zip(d['long'], d['short']))  # % de tiempo real
        d['rt_percent'] = rt
        d['rt_median'] = statistics.median(rt)
        d['us_per_block_median'] = d['rt_median'] / 100.0 * BLOCK / FS * 1e6
        res['scenarios'][name] = d
        print('%-55s %6.2f %% RT [%6.2f .. %6.2f]  %7.1f us/bloque  pico privado %.1f MB' % (
            name, d['rt_median'], rt[0], rt[-1], d['us_per_block_median'], statistics.median(d['peak_private']) / 2**20), flush=True)
    with open(out, 'w', encoding='utf-8') as f:
        json.dump(res, f, indent=1)


if __name__ == '__main__':
    main()

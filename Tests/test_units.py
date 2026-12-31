# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Pruebas unitarias compiladas en KoniBench (sin el plugin): historial de deshacer, transporte, afinación Scala y media
# banda de la saturación, ritmos de usuario, planificador de notas del agente, filtro Mono, secuenciadores de la PAiA
# 3750 y de la DMX, letra del DDSP, pads y teclado numérico en MIDI Learn, y texturas de los skins (que no queden
# vivas al descargar el plugin). Cada una imprime "N fallos" al final.
import glob, os, re, subprocess, sys
from common import EXE, ROOT, Checker

c = Checker('unitarias')
for name in ('undotest', 'transporttest', 'practicetest', 'tuningtest', 'sattest', 'rhythmtest', 'schedtest',
             'monotest', 'taptest', 'eqtest', 'comptest', 'paiatest', 'dmxtest', 'learntest', 'vl1rectest',
             'sdsvtest', 'aelitatest', 'alisatest', 'bassstationtest', 'touchpadtest', 'touchhandstest', 'lyricstest',
             'touchpadslotstest',
             'skintest'):
    r = subprocess.run([EXE, name], capture_output=True, text=True, timeout=300)
    m = re.search(r'(\d+) fallos', r.stdout)
    lines = [l for l in r.stdout.splitlines() if l.strip()]
    okcount = sum(1 for l in lines if l.startswith('OK'))
    c.check(m is not None and m.group(1) == '0' and r.returncode == 0, '%-13s %d comprobaciones, %s fallos' % (name, okcount, m.group(1) if m else '?'))
    if m is None or m.group(1) != '0':
        print('\n'.join('    ' + l for l in lines if not l.startswith('OK')))
# Ningún objeto gráfico de JUCE con duración estática en la interfaz: en Windows retiene Direct3D o DirectWrite hasta la
# descarga del DLL y puede bloquear el DAW (issue #2). Van en un DeletedAtShutdown, como Skin::Textures
STATIC_GRAPHICS = re.compile(r'^\s*(?:inline\s+)?static\s+(?:const\s+)?(?:std::\w+<\s*)?juce::(?:Image|Font|Typeface|Drawable\w*)\b[^()]*[;={\[]')
found = []
for path in sorted(glob.glob(os.path.join(ROOT, 'Source', '**', '*.*'), recursive=True)):
    if 'ThirdParty' in path or not path.endswith(('.h', '.cpp')):
        continue
    for number, line in enumerate(open(path, encoding='utf-8'), 1):
        if STATIC_GRAPHICS.match(line):
            found.append('%s:%d' % (os.path.relpath(path, ROOT), number))
c.check(not found, 'sin objetos gráficos estáticos %s' % ' '.join(found))
sys.exit(c.summary())

# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Alcance de la interfaz (estático, sin compilar): todo parámetro de Params/Layout.h tiene un control en Source/UI y todo
# motor del parámetro "engine" aparece en los grupos del selector de motor (Editor.h). Evita funcionalidad sin forma de usarla
import os, re, sys, glob
from common import ROOT, Checker

c = Checker('alcance UI')
src = os.path.join(ROOT, 'Source')
lay = open(os.path.join(src, 'Params', 'Layout.h'), encoding='utf-8').read()
ui = ''.join(open(p, encoding='utf-8').read() for p in glob.glob(os.path.join(src, 'UI', '*.h')))

ids = set(re.findall(r'ParameterID \{ "(\w+)"', lay))
# IDs construidos en bucle en Layout.h: se expanden igual que allí
for prefix, ks in (('chipPan', range(1, 5)), ('mdCh3Op', range(1, 4)), ('macro', range(1, 9)),
                   # Minimoog: 'for (int o = 1; o <= 3; ++o)' con "mm..." + n; Frequency solo en los osciladores 2 y 3
                   ('mmRange', range(1, 4)), ('mmWave', range(1, 4)), ('mmVol', range(1, 4)), ('mmOn', range(1, 4)),
                   ('mmFreq', range(2, 4))):
    if prefix in ids:
        ids.discard(prefix)
        ids.update('%s%d' % (prefix, k) for k in ks)
for d in re.findall(r'Digit \{ "(\w+)"', lay):
    ids.add(d)
# Bucles 'for (const auto* pre : { ... })': cada lista de prefijos con los sufijos 'id + "..."' de su propio cuerpo
for m in re.finditer(r'for \(const auto\* pre : \{ ([^}]*) \}\s*\{', lay):
    depth, i = 1, m.end()
    while depth and i < len(lay):
        depth += {'{': 1, '}': -1}.get(lay[i], 0)
        i += 1
    for p in re.findall(r'"(\w+)"', m.group(1)):
        for suf in re.findall(r'ParameterID \{ id \+ "(\w+)"', lay[m.end():i]):
            ids.add(p + suf)
# SDS-V: sus ids salen de Params/SdsvParams.h y el panel los pide con las mismas funciones que Layout.h
SDSV_IDS = ('knobId', 'memoryId', 'sensitivityId', 'volumeId', 'outputId', 'pedalId')
unreached = [name for name in SDSV_IDS if 'SdsvParams::' + name in lay and 'SdsvParams::' + name not in ui]
c.check(not unreached, 'parámetros del SDS-V con control en la UI %s' % ' '.join(unreached))
# Aelita: sus ids salen de Params/AelitaParams.h; los de cada voz, de voiceId
with open(os.path.join(src, 'Params', 'AelitaParams.h'), encoding='utf-8') as source:
    aelita_source = source.read()
aelita_ids = set(re.findall(r'(?:add\.\w+ \(|addTune \(add, )("ae\w+"|voiceId \("\w+")', aelita_source))
unreached = sorted(name for name in aelita_ids if name not in ui)
c.check(len(aelita_ids) == 32 and not unreached,
        'parámetros de la Aelita con control en la UI: %d %s' % (len(aelita_ids), ' '.join(unreached)))
# Alisa: sus ids salen de Params/AlisaParams.h
with open(os.path.join(src, 'Params', 'AlisaParams.h'), encoding='utf-8') as source:
    alisa_ids = set(re.findall(r'add\.\w+ \("(al\w+)"', source.read()))
unreached = sorted(name for name in alisa_ids if '"%s"' % name not in ui)
c.check(len(alisa_ids) == 49 and not unreached,
        'parámetros de la Alisa con control en la UI: %d %s' % (len(alisa_ids), ' '.join(unreached)))
# Bass Station: ídem de Params/BassStationParams.h. Los de cada oscilador y cada envolvente se componen con su sufijo
with open(os.path.join(src, 'Params', 'BassStationParams.h'), encoding='utf-8') as source:
    bass_station_source = source.read()
bass_station_ids = set(re.findall(r'add\.\w+ \((?:id \+ )?"(\w+)"', bass_station_source))
unreached = sorted(name for name in bass_station_ids if '%s"' % name not in ui)
c.check(len(bass_station_ids) == 40 and not unreached,
        'parámetros del Bass Station con control en la UI: %d %s' % (len(bass_station_ids), ' '.join(unreached)))
dynamic_ok = {'macro%d' % k for k in range(1, 9)}  # la UI los crea con PerfMacros::paramId (m)
# Los ponen PLAY/STOP y las cifras del panel de la DMX, a través de su consola (DmxHost::select, KoniSynth.cpp)
dynamic_ok |= {'dmxSequence', 'dmxSong'}
# Parámetros de compatibilidad sin control propio: su función la cubre otro que sí lo tiene. drumKit (3 kits, 1.1.0) sigue
# registrado pero sin efecto; solo se lee al cargar proyectos y presets sin drumModel, que lo sustituye (Layout.h). Igual
# seqSteps (1-16, 1.1.0) con seqLength (1-32)
legacy_ok = {'drumKit': 'drumModel', 'seqSteps': 'seqLength'}
missing = sorted(i for i in ids if '"%s"' % i not in ui and i not in dynamic_ok
                 and not (i in legacy_ok and '"%s"' % legacy_ok[i] in ui))
c.check(not missing, 'parámetros con control en la UI: %d de %d%s' % (len(ids) - len(missing), len(ids), (' (faltan: ' + ' '.join(missing) + ')') if missing else ''))

engines = re.search(r'ParameterID \{ "engine", 1 \}, "Engine", StringArray \{ ([^}]*) \}', lay).group(1)
names = re.findall(r'"([^"]+)"', engines)
groups = re.search(r'groups\[\] = \{(.*?)\};', ui, re.S).group(1)
listed = {int(v) for v in re.findall(r'\d+', re.sub(r'"[^"]*"', '', groups))}
absent = [names[k] for k in range(len(names)) if k not in listed]
c.check(not absent, 'motores en el selector: %d de %d%s' % (len(names) - len(absent), len(names), (' (faltan: ' + ', '.join(absent) + ')') if absent else ''))
# Un solo desplegable de cabecera por sección (withCombo / withSortedCombo): un segundo mezcla sus opciones en el mismo select
def multi_combo_chains(text):
    """Sentencias 'x.withA (...).withB (...)...;' con más de un withCombo/withSortedCombo en el nivel superior de la cadena.
    Recorre por profundidad de paréntesis y llaves: las lambdas de withHeaderButton (con sus propias llamadas) no cuentan."""
    out = []
    for m in re.finditer(r'\b\w+\s*\.\s*with\w+\s*\(', text):
        if m.start() > 0 and text[m.start() - 1] in '.>':  # a mitad de otra cadena
            continue
        depth, i, combos = 0, m.start(), 0
        while i < len(text):
            ch = text[i]
            if ch in '({':
                depth += 1
            elif ch in ')}':
                depth -= 1
            elif ch == ';' and depth == 0:
                break
            elif ch == '.' and depth == 0 and re.match(r'\.\s*with(?:Sorted)?Combo\s*\(', text[i:i + 40]):
                combos += 1
            i += 1
        if combos > 1:
            out.append(text[:m.start()].count('\n') + 1)
    return out


ed = open(os.path.join(src, 'UI', 'Editor.h'), encoding='utf-8').read()
bad = ['Editor.h:%d' % n for n in multi_combo_chains(ed)]
c.check(not bad, 'secciones con más de un desplegable: %d%s' % (len(bad), (' (' + ', '.join(bad) + ')') if bad else ''))


def unnamed_keys(file_name):
    """Pulsadores de las caras de la Drum Machine sin nombre (DkControl::named), y por eso sin MIDI Learn. La línea de
    antes de cada onPress lo nombra o dice por qué no («sin asignar»)."""
    with open(os.path.join(src, 'UI', file_name), encoding='utf-8') as source:
        lines = source.read().split('\n')
    found = []
    for number, line in enumerate(lines[1:], 2):
        before = lines[number - 2]
        if 'onPress = [' in line and 'named (' not in before and 'sin asignar' not in before:
            found.append('%s:%d' % (file_name, number))
    return found


unnamed = unnamed_keys('DrumKitPanel.h') + unnamed_keys('DmxFace.h') + unnamed_keys('SdsvFace.h')
c.check(not unnamed, 'pulsadores de los kits sin MIDI Learn: %d %s' % (len(unnamed), ' '.join(unnamed)))
sys.exit(c.summary())

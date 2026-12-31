# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Textos por traducir de konisynth.es: los saca en ficheros y los devuelve al catálogo, comprobados.

    python tools/site_texts.py pending <idioma> <carpeta> [palabras por fichero]
        Escribe <carpeta>/<idioma>-NN.txt con lo que falta en web/i18n/<idioma>.json, una línea por texto:
        <huella> | <texto en inglés>. Las líneas que empiezan por # dan la página y el tipo de texto.
    python tools/site_texts.py merge <idioma> <fichero traducido>...
        Mismo formato, con la traducción. Lo que pierde un enlace, un código, una etiqueta, una cifra o el nombre de un
        control se rechaza y se explica; lo demás entra en el catálogo.
    python tools/site_texts.py check <idioma> <fichero traducido>...
        Como merge, sin tocar el catálogo.
"""
import json
import os
import re
import sys
import tempfile
from collections import Counter

import build_docs_site as site
import site_i18n as i18n

DEFAULT_WORDS = 6000
UI_FOLDERS = ('UI', 'Params', 'Engines', 'Effects')
# Lo que tiene que salir idéntico en la traducción
KEPT = {'código': r'`[^`]+`', 'enlace': r'\]\(([^)\s]+)\)', 'etiqueta': r'<[a-z/][^>`]*>', 'hueco': r'%s'}


def language_of(code):
    return next(language for language in i18n.LANGUAGES if language.code == code)


def source_texts(language):
    """Todos los textos que necesita un idioma, en orden de lectura: {huella: (original, tipo, página)}."""
    catalog = i18n.Catalog(i18n.ENGLISH)
    with open(os.path.join(site.WEB, 'index.html'), encoding='utf-8') as file:
        i18n.home_page(file.read(), catalog, [i18n.ENGLISH])
    if language.has_manual:
        with tempfile.TemporaryDirectory() as folder:
            site.build(os.path.join(folder, 'manual'), catalogs=[catalog])
    return catalog.seen


def interface_names():
    """Textos cortos del programa: los nombres que el lector busca en la ventana y que no se traducen."""
    names = set()
    for folder in UI_FOLDERS:
        for path, _, files in os.walk(os.path.join(i18n.ROOT, 'Source', folder)):
            for name in files:
                with open(os.path.join(path, name), encoding='utf-8') as file:
                    names.update(re.findall(r'"([A-Z0-9+][^"\\\n]{1,40})"', file.read()))
    return names


def required_names(text, kind, names):
    """Nombres de controles que la traducción tiene que conservar en inglés."""
    candidates = re.findall(r'\*\*(.+?)\*\*', text)
    if kind == 'cell of column "Control"':
        candidates.append(text)
    return [name for name in candidates if name in names or name + '...' in names]


def problems(source, translation, kind, names):
    """Motivos para rechazar una traducción; lista vacía si está bien."""
    found = []
    for what, pattern in KEPT.items():
        if Counter(re.findall(pattern, source)) != Counter(re.findall(pattern, translation)):
            found.append('%s distinto: %s' % (what, sorted(set(re.findall(pattern, source)))))
    without_code = re.sub(r'`[^`]+`|\]\([^)\s]+\)|<[^>]+>', ' ', source)
    lost = [number for number in set(re.findall(r'\d+(?:[.,]\d+)*', without_code)) if number not in translation]
    if lost:
        found.append('faltan cifras: %s' % sorted(lost))
    if translation.count('**') != source.count('**'):
        found.append('negritas: %d marcas, el original tiene %d' % (translation.count('**'), source.count('**')))
    missing = [name for name in required_names(source, kind, names) if name not in translation]
    if missing:
        found.append('nombres de la interfaz sin conservar: %s' % missing)
    if not translation.strip():
        found.append('vacía')
    return found


def write_pending(code, folder, words_per_file):
    language = language_of(code)
    known = i18n.Catalog(language).texts
    pending = [(key, *entry) for key, entry in source_texts(language).items() if key not in known]
    os.makedirs(folder, exist_ok=True)
    files = []
    lines = []
    words = 0
    context = None

    def close():
        if lines:
            files.append(os.path.join(folder, '%s-%02d.txt' % (code, len(files) + 1)))
            with open(files[-1], 'w', encoding='utf-8', newline='\n') as file:
                file.write('\n'.join(lines) + '\n')

    for key, text, kind, page in pending:
        is_good_place = context and (page != context[0] or kind == 'heading')
        if words >= words_per_file and is_good_place:
            close()
            lines = []
            words = 0
            context = None
        if (page, kind) != context:
            lines.append('# %s | %s' % (page, kind))
            context = (page, kind)
        lines.append('%s | %s' % (key, text))
        words += len(text.split())
    close()
    total = sum(len(entry[1].split()) for entry in pending)
    print('%s: %d textos, %d palabras, %d ficheros' % (code, len(pending), total, len(files)))


def read_translated(path):
    texts = {}
    with open(path, encoding='utf-8-sig') as file:
        for line in file:
            match = re.match(r'([0-9a-f]{12}) \| ?(.*)$', line.rstrip('\n'))
            if match:
                texts[match.group(1)] = match.group(2).strip()
    return texts


def merge(code, paths, save):
    language = language_of(code)
    sources, names = source_texts(language), interface_names()
    texts = dict(i18n.Catalog(language).texts)
    accepted = rejected = 0
    for path in paths:
        for key, translation in read_translated(path).items():
            if key not in sources:
                continue
            source, kind, page = sources[key]
            found = problems(source, translation, kind, names)
            if found:
                rejected += 1
                print('%s (%s): %s' % (key, page, '; '.join(found)))
            else:
                accepted += 1
                texts[key] = translation
    if save:
        ordered = {key: texts[key] for key in sources if key in texts}  # lo que ya no se usa, fuera
        os.makedirs(i18n.CATALOGS, exist_ok=True)
        with open(os.path.join(i18n.CATALOGS, code + '.json'), 'w', encoding='utf-8', newline='\n') as file:
            json.dump(ordered, file, ensure_ascii=False, indent=0)
            file.write('\n')
    pending = sum(key not in texts for key in sources)
    print('%s: %d bien, %d rechazados, %d sin traducir de %d' % (code, accepted, rejected, pending, len(sources)))
    return rejected


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in ('pending', 'merge', 'check'):
        sys.exit(__doc__)
    command, code = sys.argv[1:3]
    if command == 'pending':
        write_pending(code, sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else DEFAULT_WORDS)
        return
    sys.exit(1 if merge(code, sys.argv[3:], save=command == 'merge') else 0)


if __name__ == '__main__':
    main()

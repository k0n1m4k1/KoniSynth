# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Idiomas de konisynth.es: lista, catálogos de traducción, selector y portada traducida.

El inglés es la fuente (web/index.html y docs/*.md) y no lleva sufijo. Los demás publican <página>_<código>.html.
Cada texto se traduce entero (un párrafo, una celda, un elemento de lista) y se busca en web/i18n/<código>.json por la
huella de su original en inglés. Así un texto repetido se traduce una vez, los enlaces y las tablas salen iguales en
todos los idiomas y, si el original cambia, su huella también: ese texto sale en inglés hasta que se vuelva a traducir.
"""
import hashlib
import html
import json
import os
import re
from collections import namedtuple

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CATALOGS = os.path.join(ROOT, 'web', 'i18n')
SITE = 'https://konisynth.es/'

# code: sufijo de los ficheros; tag: idioma para el navegador y los buscadores; flag: web/img/flags/<flag>.svg
Language = namedtuple('Language', 'code tag name flag direction has_manual')
ENGLISH = Language('en', 'en', 'English', 'gb', 'ltr', True)
LANGUAGES = [  # en el orden del selector
    Language('es', 'es', 'Castellano', 'es', 'ltr', True),
    Language('ja', 'ja', '日本語', 'jp', 'ltr', True),
    Language('zh', 'zh-Hans', '简体中文', 'cn', 'ltr', True),
    Language('ko', 'ko', '한국어', 'kr', 'ltr', True),
    Language('ru', 'ru', 'Русский', 'ru', 'ltr', True),
    Language('de', 'de', 'Deutsch', 'de', 'ltr', True),
    Language('fr', 'fr', 'Français', 'fr', 'ltr', False),
    Language('pt', 'pt', 'Português', 'pt', 'ltr', False),
    Language('it', 'it', 'Italiano', 'it', 'ltr', False),
    Language('ar', 'ar', 'العربية', 'ae', 'rtl', False),
    ENGLISH,
]

# Lo que no es texto: código, enlaces, etiquetas HTML y unidades sueltas («0.17 %», «30-300 BPM»)
NOT_TEXT = re.compile(r'`[^`]*`|\]\([^)]*\)|<[^>]*>|&\w+;|https?://\S+')
UNITS = re.compile(r'\b(?:Hz|kHz|MHz|dB|dBFS|LUFS|ms|BPM|MiB|KiB|MB|KB|GB|st|ct|bit|CC|LFO|Vpp|MIDI|[A-G]#?\d)\b')


def fingerprint(text):
    return hashlib.sha1(text.encode('utf-8')).hexdigest()[:12]


def has_words(text):
    return re.search(r'[A-Za-z]{2,}', UNITS.sub('', NOT_TEXT.sub('', text))) is not None


def localized(path, language):
    """guides/02-keys.html -> guides/02-keys_es.html. En inglés, sin cambios."""
    if language is ENGLISH or not path.endswith('.html'):
        return path
    return path[:-len('.html')] + '_' + language.code + '.html'


class Catalog:
    """Traducciones de un idioma. Con el inglés devuelve el original. Anota lo que pasa (seen) y lo que falta."""

    def __init__(self, language):
        self.language = language
        self.seen = {}      # huella -> (original, tipo, página), en orden de lectura
        self.missing = set()
        self.page = ''      # página que se está generando: el contexto de quien traduce
        self.texts = {}
        path = os.path.join(CATALOGS, language.code + '.json')
        if language is not ENGLISH and os.path.exists(path):
            with open(path, encoding='utf-8') as file:
                self.texts = json.load(file)

    def translate(self, text, kind='text'):
        if not has_words(text):
            return text
        key = fingerprint(text)
        self.seen.setdefault(key, (text, kind, self.page))
        if self.language is ENGLISH:
            return text
        if key not in self.texts:
            self.missing.add(key)
            return text
        return self.texts[key]

    def is_empty(self):
        return self.language is not ENGLISH and not self.texts


def available(manual):
    """Idiomas con catálogo (y con manual, si se pide): los que se publican."""
    return [language for language in LANGUAGES
            if (language.has_manual or not manual) and not Catalog(language).is_empty()]


def alternates(path, languages):
    """Enlaces entre las versiones de una página, para los buscadores. path: ruta publicada de la versión inglesa."""
    lines = ['<link rel="alternate" hreflang="%s" href="%s">' % (language.tag, public_url(path, language))
             for language in languages]
    return lines + ['<link rel="alternate" hreflang="x-default" href="%s">' % public_url(path, ENGLISH)]


def public_url(path, language):
    """URL completa. En inglés, las portadas van sin index.html."""
    name = localized(path, language)
    if language is ENGLISH and (name == 'index.html' or name.endswith('/index.html')):
        name = name[:-len('index.html')]
    return SITE + name


def selector(name, current, languages, flags, label):
    """Desplegable de idiomas sin JavaScript. name: página inglesa. flags: ruta relativa de las banderas."""
    def flag(language):
        return '<img src="%s%s.svg" width="21" height="14" alt="">' % (flags, language.flag)
    items = ''.join(
        '<li><a href="%s" hreflang="%s" lang="%s"%s>%s%s</a></li>' % (
            localized(name, language), language.tag, language.tag,
            ' aria-current="true"' if language is current else '', flag(language), language.name)
        for language in languages)
    return '<details class="lang"><summary aria-label="%s: %s">%s<span>%s</span></summary><ul>%s</ul></details>' % (
        html.escape(label), current.name, flag(current), current.name, items)


# ---- Portada ---------------------------------------------------------------------------------------------------

INLINE = {'a', 'b', 'i', 'em', 'strong', 'small', 'span', 'code', 'br', 'time', 'sup', 'sub'}
TOKENS = re.compile(r'(<!--.*?-->|<script\b.*?</script>|<style\b.*?</style>|<[^>]+>)', re.S)
TEXT_ATTRIBUTES = re.compile(r'(\s(?:alt|aria-label|title|data-title|aria-roledescription)=")([^"]+)(")')
TEXT_METAS = re.compile(r'(<meta (?:name|property)="(?:description|og:title|og:description|og:image:alt|twitter:title|'
                        r'twitter:description)" content=")([^"]+)(">)')
DATA_DESCRIPTION = re.compile(r'("description": ")([^"]+)(")')
SELECTOR_PLACE = '<!-- language selector -->'


def tag_name(token):
    match = re.match(r'</?([a-z0-9]+)', token)
    return match.group(1) if match else ''


def translate_run(tokens, catalog):
    """Traduce una tirada de texto y etiquetas de línea. Si son elementos sueltos (un menú), cada uno por su lado."""
    joined = ''.join(tokens)
    if not has_words(joined):
        return joined
    depth = 0
    children = [[]]
    loose_text = False
    for token in tokens:
        is_tag = token.startswith('<')
        if not is_tag and depth == 0 and token.strip():
            loose_text = True
        children[-1].append(token)
        if is_tag and tag_name(token) != 'br':
            depth += -1 if token.startswith('</') else 1
            if depth == 0:
                children.append([])
    if loose_text:
        body = joined.strip()
        start = joined.index(body)
        normal = re.sub(r'\s+', ' ', body)
        return joined[:start] + catalog.translate(normal) + joined[start + len(body):]
    return ''.join(translate_child(child, catalog) for child in children)


def translate_child(tokens, catalog):
    """Un elemento de línea entero: se conservan sus etiquetas y se traduce lo de dentro."""
    first = next((index for index, token in enumerate(tokens) if token.startswith('<')), None)
    if first is None or len(tokens) - first < 3 or 'translate="no"' in tokens[first]:
        return ''.join(tokens)
    return ''.join(tokens[:first + 1]) + translate_run(tokens[first + 1:-1], catalog) + tokens[-1]


def translate_body(text, catalog):
    out = []
    run = []
    for token in TOKENS.split(text):
        if not token:
            continue
        is_inline = not token.startswith('<') or tag_name(token) in INLINE
        if is_inline:
            run.append(token)
            continue
        out.append(translate_run(run, catalog))
        run = []
        out.append(token)
    out.append(translate_run(run, catalog))
    return ''.join(out)


def home_page(source, catalog, languages):
    """La portada en el idioma del catálogo, con el selector, los enlaces a su manual y sus otras versiones."""
    language = catalog.language
    catalog.page = 'index.html'

    def inside(match):
        text = catalog.translate(html.unescape(match.group(2)))
        return match.group(1) + html.escape(text) + match.group(3)

    def data_description(match):
        text = catalog.translate(match.group(2)).replace('"', '”')  # va dentro de un JSON
        return match.group(1) + text + match.group(3)

    page = TEXT_METAS.sub(inside, source)
    page = DATA_DESCRIPTION.sub(data_description, page)
    page = translate_body(page, catalog)
    page = re.sub(r'<[a-z][^>]*>', lambda tag: TEXT_ATTRIBUTES.sub(inside, tag.group(0)), page)
    direction = ' dir="rtl"' if language.direction == 'rtl' else ''
    page = page.replace('<html lang="en">', '<html lang="%s"%s>' % (language.tag, direction))
    own = public_url('index.html', language)
    canonical = '<link rel="canonical" href="%s">' % own
    versions = [canonical] + alternates('index.html', languages)
    page = page.replace('<link rel="canonical" href="%s">' % SITE, '\n'.join(versions))
    page = page.replace('<meta property="og:url" content="%s">' % SITE, '<meta property="og:url" content="%s">' % own)
    if language.has_manual:
        page = re.sub(r'(?<=href="manual/)[^"#]+\.html', lambda m: localized(m.group(0), language), page)
    label = catalog.translate('Language')
    return page.replace(SELECTOR_PLACE, selector('index.html', language, languages, 'img/flags/', label))

# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Genera una versión web estática y navegable de los manuales (docs/guides/*.md, docs/engines/*.md y guías de docs/) en
# docs/site/.
#
# Los .md siguen siendo la fuente; este script solo los convierte. Sin dependencias: lleva un conversor de Markdown mínimo
# para el subconjunto que usan los docs (títulos #-####, párrafos, tablas con |, listas con - y 1. anidadas por sangría,
# **negrita**, *cursiva*, `código`, enlaces, imágenes y bloques ``` por si aparecen). Rutas relativas: se abre con doble
# clic (file://), sin servidor.
#
# Estructura de la web:
#  - index.html: portada con tarjetas (guías y motores) y una frase; la metodología va en specifications.html.
#  - guides/<guía>.html: docs/guides/NN-*.md en orden de nombre, primero en la barra lateral.
#  - engines/<motor>.html: cada página empieza con la captura del panel y la tablita "At a glance" de su sección
#    Specifications (estilo ficha), y después el texto.
#  - Math Models (maths.md) cuelga del Synth como anexo, no como motor.
#  - Cajas de ritmos: docs/engines/drum-machine/<máquina>.md -> engines/drum-machine/<máquina>.html, cada una como motor.
#  - Modelos con panel propio (8-Bit, OPL, Stylophone, Omnichord): cada subsección "### <modelo>" de su Specifications
#    -> engines/<motor>/<modelo>.html, también como motor en el índice y la barra lateral.
# La versión sale de KONI_VERSION_LABEL en CMakeLists.txt.
# Uso: python tools/build_docs_site.py [carpeta de salida]   (por defecto docs/site)
#      python tools/build_docs_site.py --pages <carpeta>    web completa de konisynth.es (GitHub Pages): la portada de web/
#      en la raíz (sin make_assets.py) y el manual en <carpeta>/manual, con las capturas en WebP (web/manual-img, las
#      genera web/make_assets.py) y sitemap.xml con todas las páginas
# Título y descripción de cada página para los buscadores: web/manual-seo.json (opcionales: h1, título visible, y lead,
# primer párrafo). Una página nueva necesita su entrada: la generación falla si falta o sobra alguna.
import html, json, os, re, shutil, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOCS = os.path.join(ROOT, 'docs')
REPO_URL = 'https://github.com/k0n1m4k1/KoniSynth/blob/main/'
SITE = 'https://konisynth.es/'
WEB = os.path.join(ROOT, 'web')

# Categorías y orden del selector Engine (fillEngineCombo, Source/UI/Editor.h). (fichero, título en el menú)
ENGINE_GROUPS = [
    ('Synthesizers', [('synth', 'Synth'), ('minimoog', 'Moog Minimoog Model C/D'), ('casio-vl1', 'Casio VL-1'),
                      ('aelita', 'Aelita'), ('polivoks', 'Polivoks'), ('alisa', 'Alisa 1377 and 1387'),
                      ('fm-6op', 'Yamaha DX7 (FM 6-Op)'), ('bass-station', 'Novation Bass Station Rack')]),
    ('Instruments', [('theremin', 'Theremin'), ('ans', 'ANS'), ('stylophone', 'Stylophone'), ('omnichord', 'Omnichord'),
                     ('drum-machine', 'Drum Machine')]),
    ('Consoles', [('chip-8bit', '8-Bit/DPCM'), ('mega-drive', 'Mega Drive'), ('snes', 'SNES'), ('n64', 'N64')]),
    ('Computers', [('opl', 'OPL (AdLib / Sound Blaster)'), ('mt32', 'Roland MT-32'),
                   ('gravis-ultrasound', 'Gravis UltraSound'), ('ddsp', 'DDSP Neural Network')]),
]
# Anexos: páginas que cuelgan de un motor sin ser motor
ANNEXES = {'synth': [('maths', 'Math Models (annex)')]}
# Máquinas de la Drum Machine (cada una con su .md en docs/engines/drum-machine/): (fichero, título corto)
MACHINES = [('mini-pops-7', 'Korg Mini Pops 7'), ('paia-3750', 'PAiA 3750'), ('cr-78', 'Roland CR-78'),
            ('tr-808', 'Roland TR-808'), ('dmx', 'Oberheim DMX'), ('tr-606', 'Roland TR-606'),
            ('sds-v', 'Simmons SDS-V'), ('tr-909', 'Roland TR-909'), ('tr-707', 'Roland TR-707'),
            ('tr-727', 'Roland TR-727')]
# Modelos con panel propio: subsecciones "### <título>" del Specifications del motor -> (inicio del título, fichero, corto)
VARIANTS = {
    'chip-8bit': [('NES NTSC', 'nes-ntsc', 'NES NTSC'), ('NES PAL', 'nes-pal', 'NES PAL'), ('Famicom', 'famicom', 'Famicom'),
                  ('Game Boy (DMG', 'game-boy', 'Game Boy'), ('GB Color', 'gb-color', 'Game Boy Color'),
                  ('PAL Unadapted', 'pal-unadapted', 'NES PAL Unadapted')],
    'opl': [('OPL (YM3526', 'opl', 'OPL (YM3526)'), ('OPL2', 'opl2', 'OPL2 (YM3812)'), ('OPL3', 'opl3', 'OPL3 (YMF262)'),
            ('OPLL', 'opll', 'OPLL (YM2413)'), ('VRC7', 'vrc7', 'VRC7')],
    'stylophone': [('1968', '1968', 'Stylophone 1968'), ('S-1', 's-1', 'Stylophone S-1'),
                   ('Gen X-2', 'gen-x-2', 'Stylophone Gen X-2')],
    'omnichord': [('OM-27', 'om-27', 'Omnichord OM-27'), ('OM-84', 'om-84', 'Omnichord OM-84')],
}
# Guías en el orden en que las necesita quien empieza: sonar, tocar con lo suyo, cambiar el sonido, añadir ritmo, grabar y
# personalizar. (fichero de docs/, título en el menú). Los documentos internos de desarrollo no se publican
GUIDE_GROUPS = [
    ('1. First sounds', [('guides/01-getting-started', 'Getting started'), ('guides/09-presets', 'Presets'),
                         ('guides/02-keys', 'Keyboard, scale and wheels')]),
    ('2. Play it your way', [('guides/08-midi-profiles', 'Connect a MIDI controller'),
                             ('guides/07-midi-learn', 'MIDI Learn, pads and numpad'),
                             ('guides/16-xy-pad', 'X/Y pad'), ('touchpad', 'Touchpad')]),
    ('3. Change the sound', [('guides/15-effects', 'Effects'), ('guides/13-blocks-and-windows', 'Blocks and windows'),
                             ('guides/11-macros', 'Macros')]),
    ('4. Rhythm and patterns', [('guides/06-bpm-and-transport', 'BPM and transport'), ('guides/03-arp', 'Arpeggiator'),
                                ('guides/05-chord', 'One-key chords'), ('guides/04-seq', 'Step sequencer'),
                                ('user-rhythms', 'User rhythms')]),
    ('5. Record and mix', [('midi-player', 'MIDI files and stems'),
                           ('guides/12-mixer-and-vocoder', 'Mixer, audio input and vocoder')]),
    ('6. Make it yours', [('guides/10-skins-and-options', 'Skins and options')]),
    ('7. Advanced: studio and stage', [('guides/17-daw-production', 'Producing in a DAW'),
                                       ('guides/14-minimaldaw', 'MinimalDAW: live and light'),
                                       ('guides/18-precision', 'Precision and expression')]),
    ('About KoniSynth', [('whats-new', "What's new in 1.4.0"), ('specifications', 'Specifications and method')]),
]

CSS = """
:root{--fg:#1d1f22;--muted:#5b6168;--bg:#fbfbf9;--side:#f0efe9;--line:#d9d7cf;--accent:#8a4b12;--code:#efede6}
*{box-sizing:border-box}
body{margin:0;font:16px/1.55 -apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;color:var(--fg);background:var(--bg)}
.wrap{display:flex;min-height:100vh}
nav{width:260px;flex:none;background:var(--side);border-right:1px solid var(--line);padding:18px 14px;position:sticky;top:0;
    height:100vh;overflow-y:auto;font-size:14px}
nav .brand{font-weight:700;font-size:17px;margin:0}
nav .brand a{color:var(--fg);text-decoration:none}
nav .ver{color:var(--muted);font-size:12px;margin:0 0 12px}
nav h3{margin:22px 0 0;font-size:15px;border-bottom:1px solid var(--line);padding-bottom:3px}
nav h4{margin:16px 0 4px;font-size:12px;text-transform:uppercase;letter-spacing:.06em;color:var(--muted)}
nav ul{list-style:none;margin:0;padding:0}
nav li a{display:block;padding:3px 8px;border-radius:4px;color:var(--fg);text-decoration:none}
nav li a:hover{background:#e4e2d9}
nav li a.on{background:var(--accent);color:#fff}
nav ul ul li a{padding-left:22px;font-size:13px}
nav .in{color:var(--muted);font-size:11px}
nav li a.on .in{color:#f3dcc6}
main{flex:1;min-width:0;padding:28px 40px 60px;max-width:1150px}
.crumb{font-size:13px;color:var(--muted);margin:0 0 6px}
h1{font-size:30px;margin:0 0 16px}
h2{font-size:22px;margin:34px 0 10px;padding-bottom:4px;border-bottom:1px solid var(--line)}
h3{font-size:18px;margin:26px 0 8px}
h4{font-size:16px;margin:20px 0 6px}
a{color:var(--accent)}
code{background:var(--code);padding:1px 4px;border-radius:3px;font:13.5px Consolas,"SFMono-Regular",Menlo,monospace}
pre{background:var(--code);padding:10px 12px;overflow-x:auto;border-radius:4px}
pre code{padding:0;background:none}
table{border-collapse:collapse;margin:10px 0 16px;font-size:14px;display:block;overflow-x:auto}
th,td{border:1px solid var(--line);padding:5px 9px;vertical-align:top;text-align:left}
th:first-child,td:first-child{min-width:8.5em}
td code{white-space:nowrap}
th{background:var(--side)}
tr:nth-child(even) td{background:#f5f4ef}
img{max-width:100%;height:auto}
p img,li img,td img{display:block;margin:10px 0;border:1px solid var(--line)}
.hero{display:grid;grid-template-columns:minmax(0,3fr) minmax(280px,2fr);gap:20px;align-items:start;margin:0 0 22px}
.hero img{display:block;width:100%;border:1px solid var(--line);border-radius:4px}
.hero table{display:table;width:100%;margin:0;font-size:13.5px}
.hero thead{display:none}
.hero td:first-child{min-width:0;white-space:nowrap;font-weight:600;background:var(--side)}
.hero tr:nth-child(even) td{background:none}
.hero tr:nth-child(even) td:first-child{background:var(--side)}
.chosen{background:#fff6e8;border:1px solid #ecd3ae;border-radius:4px;padding:6px 10px;font-size:14px}
.pager{display:flex;justify-content:space-between;margin-top:40px;padding-top:12px;border-top:1px solid var(--line);font-size:14px}
.cards{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:12px;margin:12px 0 24px}
.cards a{display:block;border:1px solid var(--line);border-radius:6px;padding:10px 12px;text-decoration:none;color:var(--fg);background:#fff}
.cards a:hover{border-color:var(--accent)}
.cards img{display:block;width:100%;height:110px;object-fit:cover;object-position:left top;border:0;margin:0 0 8px;background:#222}
.cards .sub{display:block;color:var(--muted);font-size:12px}
footer{margin-top:30px;color:var(--muted);font-size:13px}
@media (max-width:900px){.hero{grid-template-columns:1fr}}
@media (max-width:800px){.wrap{display:block}nav{width:auto;height:auto;position:static}main{padding:18px}}
"""


def slug(text):
    """Ancla al estilo de GitHub: minúsculas, sin puntuación, espacios -> guiones."""
    t = re.sub(r'<[^>]+>', '', text).strip().lower()
    t = re.sub(r'[^\w\- ]', '', t)
    return t.replace(' ', '-')


def version():
    with open(os.path.join(ROOT, 'CMakeLists.txt'), encoding='utf-8') as f:
        m = re.search(r'KONI_VERSION_LABEL="([^"]+)"', f.read())
    return m.group(1) if m else ''


class Converter:
    """Markdown -> HTML para el subconjunto de los docs. link(url) reescribe los destinos (.md -> .html, imágenes)."""

    def __init__(self, link):
        self.link = link

    def inline(self, s):
        codes = []
        def keep(m):
            codes.append('<code>%s</code>' % html.escape(m.group(1)))
            return '\x00%d\x00' % (len(codes) - 1)
        s = re.sub(r'`([^`]+)`', keep, s)
        s = html.escape(s, quote=False)
        s = re.sub(r'!\[([^\]]*)\]\(([^)\s]+)\)', lambda m: '<img src="%s" alt="%s">' % (self.link(m.group(2)), m.group(1)), s)
        s = re.sub(r'\[([^\]]+)\]\(([^)\s]+)\)', lambda m: '<a href="%s">%s</a>' % (self.link(m.group(2)), m.group(1)), s)
        s = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', s)
        s = re.sub(r'(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])', r'<em>\1</em>', s)
        return re.sub(r'\x00(\d+)\x00', lambda m: codes[int(m.group(1))], s)

    def table(self, rows):
        cells = [[c.strip() for c in r.strip().strip('|').split('|')] for r in rows]
        out = ['<table><thead><tr>'] + ['<th>%s</th>' % self.inline(c) for c in cells[0]] + ['</tr></thead><tbody>']
        for r in cells[2:]:
            out.append('<tr>' + ''.join('<td>%s</td>' % self.inline(c) for c in r) + '</tr>')
        return ''.join(out) + '</tbody></table>'

    def lists(self, lines):
        """Listas anidadas por sangría; las líneas de continuación se unen al elemento anterior."""
        # Primero se unen las líneas de continuación (una negrita puede partirse entre dos líneas)
        items = []
        for ln in lines:
            if re.match(r'^(\s*)([-*]|\d+\.)\s+(.*)$', ln) or not items:
                items.append(ln)
            else:
                items[-1] += ' ' + ln.strip()
        out, stack = [], []  # stack: (sangría, etiqueta)
        for ln in items:
            m = re.match(r'^(\s*)([-*]|\d+\.)\s+(.*)$', ln)
            ind, tag = len(m.group(1)), ('ol' if m.group(2)[0].isdigit() else 'ul')
            while stack and ind < stack[-1][0]:
                out.append('</%s>' % stack.pop()[1])
            if not stack or ind > stack[-1][0]:
                stack.append((ind, tag)); out.append('<%s>' % tag)
            out.append('<li>%s</li>' % self.inline(m.group(3)))
        while stack:
            out.append('</%s>' % stack.pop()[1])
        # una sublista va dentro del <li> anterior
        return re.sub(r'</li>(<[uo]l>)', r'\1', ''.join(out)).replace('</ul></li>', '</ul></li>')

    def convert(self, text):
        lines = text.replace('\r\n', '\n').split('\n')
        out, i, para = [], 0, []
        def flush():
            if para:
                out.append('<p>%s</p>' % self.inline(' '.join(para)))
                para.clear()
        while i < len(lines):
            ln = lines[i]
            if ln.startswith('```'):
                flush(); j = i + 1
                while j < len(lines) and not lines[j].startswith('```'): j += 1
                out.append('<pre><code>%s</code></pre>' % html.escape('\n'.join(lines[i + 1:j]))); i = j + 1; continue
            m = re.match(r'^(#{1,4})\s+(.*)$', ln)
            if m:
                flush(); n = len(m.group(1))
                out.append('<h%d id="%s">%s</h%d>' % (n, slug(m.group(2)), self.inline(m.group(2)), n)); i += 1; continue
            if ln.lstrip().startswith('|') and i + 1 < len(lines) and re.match(r'^\s*\|[\s:\-|]+\|\s*$', lines[i + 1]):
                flush(); j = i
                while j < len(lines) and lines[j].lstrip().startswith('|'): j += 1
                out.append(self.table(lines[i:j])); i = j; continue
            if re.match(r'^\s*([-*]|\d+\.)\s+', ln):
                flush(); j = i + 1
                while j < len(lines) and lines[j].strip() and not re.match(r'^#{1,4}\s|^\s*\|', lines[j]): j += 1
                out.append(self.lists(lines[i:j])); i = j; continue
            if not ln.strip():
                flush()
            else:
                para.append(ln.strip())
            i += 1
        flush()
        return '\n'.join(out)


def read(name):
    with open(os.path.join(DOCS, name), encoding='utf-8') as f:
        return f.read().replace('\r\n', '\n')


def spec_bounds(text):
    """(inicio, fin) del cuerpo de "## Specifications" (tras el título), o None."""
    m = re.search(r'^## Specifications\s*$', text, re.M)
    if not m:
        return None
    nxt = re.search(r'^## ', text[m.end():], re.M)
    return m.end(), (m.end() + nxt.start() if nxt else len(text))


def take_hero(text):
    """Saca de Specifications la primera imagen y la tabla "At a glance"; devuelve (texto sin ellas, md de la imagen,
    md de la tabla). La web las pone al principio de la página, como una ficha."""
    b = spec_bounds(text) or (0, len(text))  # sin Specifications (página de un modelo): todo el texto
    s, e = b
    sec = text[s:e]
    img = re.search(r'^!\[[^\]]*\]\([^)]+\)\n', sec, re.M)
    gl = re.search(r'^\*\*At a glance\*\*\n\n((?:\|.*\n)+)', sec, re.M)
    if gl and (not img or img.start() < gl.start()):
        glance = gl.group(1)
        sec = sec[:gl.start()] + sec[gl.end():]
    else:
        glance = ''
    image = ''
    if img and glance:
        image = img.group(0).strip()
        sec = sec.replace(img.group(0), '', 1)
    return text[:s] + sec + text[e:], image, glance


def split_variants(name, text):
    """Saca las subsecciones "### <modelo>" de Specifications a páginas propias. Devuelve (texto con una lista de enlaces,
    [(fichero, título, md)])."""
    b = spec_bounds(text)
    if not b or name not in VARIANTS:
        return text, []
    s, e = b
    parts = re.split(r'(?m)^(?=### )', text[s:e])
    keep, out, links = [parts[0]], [], []
    for p in parts[1:]:
        title = p.split('\n', 1)[0][4:].strip()
        hit = [(f, short) for t, f, short in VARIANTS[name] if title.startswith(t)]
        if hit:
            out.append((hit[0][0], title, '# %s\n\n%s' % (title, p.split('\n', 1)[1])))
            links.append('- [%s](%s/%s.md)\n' % (title, name, hit[0][0]))
        else:
            keep.append(p)
    body = keep[0].rstrip('\n') + '\n\n' + ''.join(links) + '\n' + ''.join(keep[1:])
    return text[:s] + '\n' + body + '\n' + text[e:], out


def page_url(path):
    """Ruta publicada de una página del manual (la portada, sin index.html)."""
    return 'manual/' + ('' if path == 'index.html' else path)


def page(seo, path, trail, image, body, nav, depth, ver, prev=None, nxt=None):
    """seo: entrada de manual-seo.json; trail: [(nombre, URL absoluta, enlace relativo)] desde la portada de la web hasta
    esta página (migas de pan); image: (URL, ancho, alto) de la imagen para redes sociales."""
    up = '../' * depth
    pager = '<div class="pager"><span>%s</span><span>%s</span></div>' % (
        '&larr; <a href="%s">%s</a>' % prev if prev else '', '<a href="%s">%s</a> &rarr;' % nxt if nxt else '')
    foot = '<footer>KoniSynth %s manual. Generated from the Markdown files in docs/.</footer>' % html.escape(ver)
    crumb = '<p class="crumb">%s &rsaquo;</p>' % ' &rsaquo; '.join('<a href="%s">%s</a>' % (r, html.escape(n)) for n, _, r in trail[:-1])
    ld = {'@context': 'https://schema.org', '@type': 'BreadcrumbList', 'itemListElement': [
        {'@type': 'ListItem', 'position': i, 'name': n, 'item': u} for i, (n, u, _) in enumerate(trail, 1)]}
    t, d, u = html.escape(seo['title']), html.escape(seo['desc']), SITE + page_url(path)
    head = '\n'.join([
        '<!DOCTYPE html>', '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width,initial-scale=1">',
        '<title>%s</title>' % t, '<meta name="description" content="%s">' % d, '<link rel="canonical" href="%s">' % u,
        '<meta name="robots" content="index, follow, max-image-preview:large">',
        '<meta property="og:type" content="article">', '<meta property="og:site_name" content="KoniSynth">',
        '<meta property="og:url" content="%s">' % u, '<meta property="og:title" content="%s">' % t,
        '<meta property="og:description" content="%s">' % d, '<meta property="og:image" content="%s">' % image[0],
        '<meta property="og:image:width" content="%d">' % image[1], '<meta property="og:image:height" content="%d">' % image[2],
        '<meta name="twitter:card" content="summary_large_image">',
        '<link rel="icon" type="image/png" sizes="32x32" href="%simg/favicon-32.png">' % SITE,
        '<script type="application/ld+json">%s</script>' % json.dumps(ld, ensure_ascii=False),
        '<link rel="stylesheet" href="%sstyle.css"></head>' % up, ''])
    return head + '<body><div class="wrap">%s<main>%s%s%s%s</main></div></body></html>\n' % (nav, crumb, body, pager, foot)


def image_size(path):
    """(ancho, alto) de un PNG; None si no lo es (los SVG se quedan sin medidas)."""
    with open(path, 'rb') as f:
        h = f.read(24)
    return struct.unpack('>II', h[16:24]) if h[:8] == b'\x89PNG\r\n\x1a\n' else None


def optimize_images(body, depth, webp):
    """Medidas en cada imagen (el texto no salta al cargar) y, en la web publicada, su copia WebP."""
    def fix(m):
        src = m.group(1)
        rel = src[3 * depth:]  # sin los ../: relativa a la carpeta del manual
        if not rel.startswith('images/'):
            return m.group(0)
        size = image_size(os.path.join(DOCS, rel))
        if webp and os.path.exists(os.path.join(WEB, 'manual-img', os.path.splitext(rel[7:])[0] + '.webp')):
            src = os.path.splitext(src)[0] + '.webp'
        return '<img src="%s"%s' % (src, ' width="%d" height="%d"' % size if size else '')
    return re.sub(r'<img src="([^"]+)"', fix, body)


def related(p, parent, pages, seo, up):
    """Final de la página de un modelo: enlaces a las secciones de su motor y a los demás modelos."""
    name, url = parent['title'].split(' (')[0], up + parent['path']
    links = ['<a href="%s">%s manual</a>' % (url, html.escape(name))]
    for title in ('Controls', 'Playing it', 'Factory presets'):
        if re.search(r'(?m)^## %s\s*$' % title, parent['md']):
            links.append('<a href="%s#%s">%s</a>' % (url, slug(title), title))
    others = [q for q in pages if q['kind'] == 'sub' and q['parent'] == p['parent'] and q is not p]
    return '<h2 id="related">More about the %s engine</h2><p>%s</p><ul>%s</ul>' % (
        html.escape(name), ' &middot; '.join(links),
        ''.join('<li><a href="%s%s">%s</a></li>' % (up, q['path'], html.escape(seo[q['path']].get('h1', q['title']))) for q in others))


def first_image(md):
    m = re.search(r'!\[[^\]]*\]\(([^)\s]+)\)', md or '')
    return m.group(1) if m else ''


def build(out, webp=False):
    ver = version()
    with open(os.path.join(WEB, 'manual-seo.json'), encoding='utf-8') as f:
        seo = json.load(f)
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    shutil.copytree(os.path.join(DOCS, 'images'), os.path.join(out, 'images'))
    if webp:
        shutil.copytree(os.path.join(WEB, 'manual-img'), os.path.join(out, 'images'), dirs_exist_ok=True)
    with open(os.path.join(out, 'style.css'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(CSS.lstrip())

    # Páginas en orden de lectura: dict con path (relativo a out), title, md, depth, src (carpeta del .md fuente, relativa
    # a docs/), kind (index, guide, engine, sub, annex, ref), parent (título del motor) y nav (texto en la barra lateral)
    pages = [dict(path='index.html', title='KoniSynth manual', md=None, depth=0, src='', kind='index')]
    for group, name, title in [(group, *guide) for group, guides in GUIDE_GROUPS for guide in guides]:
        folder = os.path.dirname(name)
        pages.append(dict(path=name + '.html', title=title, md=read(name + '.md'), depth=1 if folder else 0, src=folder,
                          kind='guide', group=group))
    listed = {name for _, guides in GUIDE_GROUPS for name, _ in guides}
    missing = [f for f in os.listdir(os.path.join(DOCS, 'guides')) if f.endswith('.md') and 'guides/' + f[:-3] not in listed]
    if missing:
        sys.exit('guías sin sitio en GUIDE_GROUPS: %s' % missing)
    for group, name, title in [(group, *engine) for group, engines in ENGINE_GROUPS for engine in engines]:
        first_of_engine = len(pages)
        text = read('engines/%s.md' % name)
        text, subs = split_variants(name, text)
        pages.append(dict(path='engines/%s.html' % name, title=title, md=text, depth=1, src='engines', kind='engine'))
        for f, t in ANNEXES.get(name, []):
            pages.append(dict(path='engines/%s.html' % f, title=t, md=read('engines/%s.md' % f), depth=1, src='engines',
                              kind='annex', parent=title))
        if name == 'drum-machine':
            for f, short in MACHINES:
                p = os.path.join(DOCS, 'engines', 'drum-machine', f + '.md')
                if os.path.exists(p):
                    md = read('engines/drum-machine/%s.md' % f)
                    pages.append(dict(path='engines/drum-machine/%s.html' % f, title=md.split('\n', 1)[0].lstrip('# ').strip(),
                                      nav=short, md=md, depth=2, src='engines/drum-machine', kind='sub', parent=title))
        for f, t, md in subs:
            short = [s for _, ff, s in VARIANTS[name] if ff == f][0]
            pages.append(dict(path='engines/%s/%s.html' % (name, f), title=t, nav=short, md=md, depth=2, src='engines',
                              kind='sub', parent=title))
        for p in pages[first_of_engine:]:
            p['group'] = group
    for p in pages:
        os.makedirs(os.path.dirname(os.path.join(out, p['path'])) or out, exist_ok=True)

    published = {p['path'] for p in pages}
    if published != set(seo):
        sys.exit('web/manual-seo.json no cuadra con las páginas del manual: %s' % sorted(published ^ set(seo)))
    # Destinos de anclas que ahora son páginas propias: "engines/<motor>.html#<ancla>" -> página
    moved = {}
    for p in pages:
        if p['kind'] == 'sub':
            parent = p['path'].rsplit('/', 1)[0] + '.html'
            moved[(parent, slug(p['title']))] = p['path']

    def nav_for(current, depth):
        up = '../' * depth
        def item(p, sub=''):
            label = html.escape(p.get('nav', p['title']))
            if p['kind'] == 'sub':
                label += ' <span class="in">%s</span>' % html.escape(p['parent'].split(' (')[0])
            return '<li><a href="%s%s"%s>%s</a>%s</li>' % (up, p['path'], ' class="on"' if p['path'] == current else '', label, sub)
        guides = ''.join('<h4>%s</h4><ul>%s</ul>' % (group, ''.join(item(p) for p in pages if p['kind'] == 'guide' and p['group'] == group))
                         for group, _ in GUIDE_GROUPS)
        eng = {group: [] for group, _ in ENGINE_GROUPS}
        for k, p in enumerate(pages):
            if p['kind'] in ('engine', 'sub'):
                ann = [q for q in pages[k + 1:k + 3] if q['kind'] == 'annex']
                eng[p['group']].append(item(p, '<ul>%s</ul>' % ''.join(item(q) for q in ann) if ann and p['kind'] == 'engine' else ''))
        engines = ''.join('<h4>%s</h4><ul>%s</ul>' % (group, ''.join(items)) for group, items in eng.items())
        return ('<nav><p class="brand"><a href="%sindex.html">KoniSynth manual</a></p><p class="ver">Version %s</p>'
                '<h3>Guides</h3>%s<h3>Engines</h3>%s</nav>') % (
            up, html.escape(ver), guides, engines)

    for k, p in enumerate(pages):
        depth, src = p['depth'], p['src']

        def link(url, src=src, depth=depth):
            if re.match(r'^[a-z]+:', url) or url.startswith('#'):
                return url
            target, _, anchor = url.partition('#')
            target = os.path.normpath(os.path.join(src, target)).replace('\\', '/')  # relativo a docs/
            # Fuera de docs/ (README...) o documento no publicado (interno): el fichero en GitHub, que funciona igual en
            # la web publicada (donde el repositorio no está) y abriendo la copia local
            repo_file = REPO_URL + os.path.normpath(os.path.join('docs', target)).replace('\\', '/') + ('#' + anchor if anchor else '')
            if target.startswith('..'):
                return repo_file
            if target.endswith('.md'):
                if target[:-3] + '.html' not in published:
                    return repo_file
                target = target[:-3] + '.html'
            elif not target.startswith('images/'):
                return url
            if (target, anchor) in moved:
                target, anchor = moved[(target, anchor)], ''
            return '../' * depth + target + ('#' + anchor if anchor else '')

        conv = Converter(link)
        meta, up = seo[p['path']], '../' * depth
        trail = [('KoniSynth', SITE, SITE), ('Manual', SITE + page_url('index.html'), up + 'index.html')]
        if p['kind'] == 'index':
            cards = {group: [] for group, _ in ENGINE_GROUPS}
            for q in pages:
                if q['kind'] in ('engine', 'sub'):
                    img = first_image(q['md'])
                    shot = '<img src="%s" alt="" loading="lazy">' % link(img, q['src'], 0) if img else ''
                    sub = '<span class="sub">%s</span>' % html.escape(q['parent'].split(' (')[0]) if q['kind'] == 'sub' else ''
                    cards[q['group']].append('<a href="%s">%s%s%s</a>' % (q['path'], shot, html.escape(q.get('nav', q['title'])), sub))
            first_guide = next((q for q in pages if q['kind'] == 'guide'), None)
            body = ('<h1>KoniSynth %s manual</h1><p>KoniSynth plays a century of synthesizers, drum machines and sound chips, '
                    'from the 1920 theremin to today. New here? Start with <a href="%s">%s</a>. Each engine page opens with its panel and a '
                    'short sheet of measured figures; the method is in <a href="specifications.html">Specifications and '
                    'method</a>.</p><h2>Guides</h2><p>In the order to read them, one step at a time.</p>%s<h2>Engines</h2>%s') % (
                html.escape(ver), first_guide['path'] if first_guide else '#', html.escape(first_guide['title']) if first_guide else '',
                ''.join('<h3>%s</h3><div class="cards">%s</div>' % (group, ''.join(
                    '<a href="%s">%s</a>' % (q['path'], html.escape(q['title'])) for q in pages if q['kind'] == 'guide' and q['group'] == group))
                    for group, _ in GUIDE_GROUPS),
                ''.join('<h3>%s</h3><div class="cards">%s</div>' % (g, ''.join(c)) for g, c in cards.items()))
        else:
            md = p['md']
            title_line, _, rest = md.partition('\n')
            rest, image, glance = take_hero(rest)
            hero = ''
            if image or glance:
                hero = '<div class="hero"><div>%s</div><div>%s</div></div>' % (
                    conv.convert(image).replace('<p>', '').replace('</p>', ''), conv.convert(glance))
            chosen = ''
            if p['kind'] == 'sub' and 'drum-machine/' not in p['path']:
                m = re.match(r'\s*(Chosen inside[^\n]*)\n', rest)
                if m:
                    chosen = '<p class="chosen">%s</p>' % conv.inline(m.group(1))
                    rest = rest[m.end():]
            elif p['kind'] == 'sub':
                m = re.match(r'\s*(A kit of the .*?)\n\n', rest, re.S)
                if m:
                    chosen = '<p class="chosen">%s</p>' % conv.inline(' '.join(m.group(1).split()))
                    rest = rest[m.end():]
            if p['kind'] in ('sub', 'annex'):
                parent = next(q for q in pages if q['kind'] == 'engine' and q['title'] == p['parent'])
                trail.append((parent['title'], SITE + page_url(parent['path']), up + parent['path']))
            h1 = conv.convert(title_line)
            if 'h1' in meta:  # título completo, con el mismo id (las anclas no cambian)
                h1 = re.sub(r'>.*</h1>', lambda m: '>%s</h1>' % html.escape(meta['h1']), h1)
            lead = '<p>%s</p>' % html.escape(meta['lead'], quote=False) if 'lead' in meta else ''
            # El lead va tras el primer párrafo del .md, que es el que describe el modelo
            text = conv.convert(rest).replace('</p>', '</p>' + lead, 1) if lead else conv.convert(rest)
            body = h1 + hero + chosen + text + (related(p, parent, pages, seo, up) if p['kind'] == 'sub' else '')
            trail.append((meta.get('h1', p['title']), SITE + page_url(p['path']), ''))
        shot = first_image(p['md'])
        shot = link(shot, src, 0) if shot else ''
        size = image_size(os.path.join(DOCS, shot)) if shot else None
        image = (SITE + 'manual/' + shot,) + size if size else (SITE + 'img/og-image.jpg', 1200, 630)
        prev = nxt = None
        if k > 0:
            q = pages[k - 1]; prev = ('../' * depth + q['path'], q.get('nav', q['title']))
        if k + 1 < len(pages):
            q = pages[k + 1]; nxt = ('../' * depth + q['path'], q.get('nav', q['title']))
        with open(os.path.join(out, p['path']), 'w', encoding='utf-8', newline='\n') as f:
            f.write(page(meta, p['path'], trail, image, optimize_images(body, depth, webp), nav_for(p['path'], depth), depth, ver,
                         prev, nxt))
    print('%d páginas en %s (versión %s)' % (len(pages), out, ver))
    return [page_url(p['path']) for p in pages]


def build_pages(out):
    if os.path.isdir(out):
        shutil.rmtree(out)
    shutil.copytree(WEB, out, ignore=shutil.ignore_patterns('make_assets.py', '__pycache__', 'manual-img', 'manual-seo.json'))
    urls = [''] + build(os.path.join(out, 'manual'), webp=True)
    urls += sorted(f for f in os.listdir(WEB) if f.endswith('.html') and f != 'index.html')
    with open(os.path.join(out, 'sitemap.xml'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n')
        f.writelines('  <url><loc>%s%s</loc></url>\n' % (SITE, u) for u in urls)
        f.write('</urlset>\n')
    print('portada de web/ en %s' % out)


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == '--pages':
        build_pages(os.path.abspath(sys.argv[2]))
    else:
        build(os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(DOCS, 'site'))

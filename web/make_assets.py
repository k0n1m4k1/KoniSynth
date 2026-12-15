# Recursos optimizados de la portada (SEO y velocidad): WebP de la captura grande y de las tarjetas, imagen para redes
# sociales de 1200 x 630 (Open Graph) y favicons a partir del icono de la aplicación. Requiere Pillow; las imágenes
# generadas (web/img) se versionan, así la web se publica sin dependencias. Uso: python web/make_assets.py
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, ".."))
OUT = os.path.join(HERE, "img")
os.makedirs(OUT, exist_ok=True)
PAPER = (244, 239, 228)


def webp(src, dst, width, q=82):
    im = Image.open(src).convert("RGB")
    if im.width > width:
        im = im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)
    im.save(os.path.join(OUT, dst), "WEBP", quality=q, method=6)
    return im.size


sizes = {}
# Ventana a 16:9 sin recortar ni deformar: entera, centrada sobre el color de la placa (franjas laterales)
win169 = Image.open(os.path.join(REPO, "docs", "images", "guides", "window.png")).convert("RGB")
canvas = Image.new("RGB", (round(win169.height * 16 / 9), win169.height), (241, 236, 225))
canvas.paste(win169, ((canvas.width - win169.width) // 2, 0))
canvas.save(os.path.join(OUT, "window.webp"), "WEBP", quality=86, method=6)
sizes["window"] = canvas.size
eng = os.path.join(REPO, "docs", "images", "engines")
for f in sorted(os.listdir(eng)):
    if f.endswith(".png"):
        sizes[f[:-4]] = webp(os.path.join(eng, f), f[:-4] + ".webp", 800)

# Capturas de las guías para las secciones de MIDI / DAW y de educación
gd = os.path.join(REPO, "docs", "images", "guides")
for f in ("midi-mappings", "midi-menu", "play-blocks", "keys-row", "preset-browser", "bpm-transport"):
    sizes[f] = webp(os.path.join(gd, f + ".png"), "guide-" + f + ".webp", 1400)

# Copias WebP de las capturas del manual (docs/images/**.png), a su tamaño: las usa tools/build_docs_site.py --pages
src = os.path.join(REPO, "docs", "images")
for d, _, files in os.walk(src):
    for f in files:
        if f.endswith(".png"):
            dst = os.path.join(HERE, "manual-img", os.path.relpath(os.path.join(d, f), src)[:-4] + ".webp")
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            Image.open(os.path.join(d, f)).convert("RGB").save(dst, "WEBP", quality=82, method=6)

# Open Graph: la ventana sobre papel crema con un margen, 1200 x 630
win = Image.open(os.path.join(REPO, "docs", "images", "guides", "window.png")).convert("RGB")
og = Image.new("RGB", (1200, 630), PAPER)
w = 1080
win = win.resize((w, round(win.height * w / win.width)), Image.LANCZOS)
og.paste(win, ((1200 - w) // 2, 40))
og.save(os.path.join(OUT, "og-image.jpg"), "JPEG", quality=85, optimize=True, progressive=True)

# Favicons
icon = Image.open(os.path.join(REPO, "Resources", "KoniSynth-512.png")).convert("RGBA")
for s, name in ((32, "favicon-32.png"), (180, "apple-touch-icon.png"), (192, "icon-192.png"), (512, "icon-512.png")):
    icon.resize((s, s), Image.LANCZOS).save(os.path.join(OUT, name), optimize=True)
icon.save(os.path.join(OUT, "favicon.ico"), sizes=[(16, 16), (32, 32), (48, 48)])

total = sum(os.path.getsize(os.path.join(OUT, f)) for f in os.listdir(OUT))
print("%d ficheros, %.2f MiB" % (len(os.listdir(OUT)), total / 2**20))
for k in ("midi-mappings", "midi-menu", "play-blocks", "keys-row", "preset-browser", "bpm-transport"): print(k, sizes[k])

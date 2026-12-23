# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Comprueba la web publicada en GitHub Pages contra el sitio generado: cada fichero de la carpeta (páginas, CSS, imágenes...)
# se pide a la web y debe llegar con su tamaño exacto. Un despliegue puede dejar ficheros vacíos en el servidor sin que el
# workflow falle (visto el 2026-12-13: ETag "...-0", Content-Length 0); así el run falla y se ve en Actions.
# Reintenta los que fallan (la publicación tarda en llegar a todos los servidores). Solo biblioteca estándar.
# Uso: python tools/check_pages_site.py <carpeta del sitio> <url base> [--tries=5] [--wait=30]
import os, sys, time, urllib.parse, urllib.request


def fetch_size(url):
    req = urllib.request.Request(url, headers={'User-Agent': 'pages-check', 'Cache-Control': 'no-cache'})
    with urllib.request.urlopen(req, timeout=30) as r:
        return len(r.read())


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    opts = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--') and '=' in a)
    if len(args) != 2:
        print(__doc__ or 'uso: check_pages_site.py <carpeta> <url base>')
        return 2
    root, base = args[0], args[1].rstrip('/')
    tries, wait = int(opts.get('tries', 5)), float(opts.get('wait', 30))
    files = {}
    for d, _, names in os.walk(root):
        for n in names:
            p = os.path.join(d, n)
            files[os.path.relpath(p, root).replace(os.sep, '/')] = os.path.getsize(p)
    pending = sorted(files)
    print('ficheros del sitio: %d' % len(files))
    for attempt in range(1, tries + 1):
        bad = []
        for rel in pending:
            url = base + '/' + urllib.parse.quote(rel)
            try:
                got = fetch_size(url)
                if got != files[rel]:
                    bad.append((rel, '%d bytes servidos, %d en el sitio' % (got, files[rel])))
            except Exception as e:  # 404, tiempo agotado...
                bad.append((rel, str(e)))
        print('intento %d: %d de %d mal' % (attempt, len(bad), len(pending)))
        if not bad:
            print('todo llega entero')
            return 0
        pending = [rel for rel, _ in bad]
        if attempt < tries:
            time.sleep(wait)
    for rel, why in bad:
        print('MAL %s: %s' % (rel, why))
    print('::error::%d ficheros de la web publicada no llegan enteros: vuelve a lanzar el workflow Pages' % len(bad))
    return 1


if __name__ == '__main__':
    sys.exit(main())

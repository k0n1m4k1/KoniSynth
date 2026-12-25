# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Prepara el equipo para las herramientas de mastering/: paquetes de Python (requirements.txt) y modelos de IA
# (models.json).
#
# Primero enseña qué haría (qué, de dónde, cuánto ocupa, licencia y dónde queda) y no hace nada sin un «y» o --yes. No
# instala programas (ffmpeg, Audacity): dice cómo conseguirlos. No pide permisos de administrador: los paquetes van al
# .venv del repositorio y los modelos, a mastering/models (o KONI_MODELS). Cada descarga se comprueba con su SHA-256
# antes de usarla.
#
# Para deshacerlo: borrar mastering/models y, si se creó aquí, el .venv.
#
# Uso: python mastering setup [--models htdemucs_v4,deepfilternet3 | --models all] [--no-packages] [--dry-run] [--yes]
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import urllib.request
import zipfile

from . import check, paths

VENV = os.path.join(paths.ROOT, ".venv")
DOWNLOAD_BLOCK = 1 << 20  # bytes
UNPACK_FACTOR = 2.2  # espacio necesario frente a lo descargado: conviven el .zip y su contenido

# se ejecuta en el Python de destino, que puede no ser el actual
LIST_MISSING_PACKAGES = """
import sys
from importlib import metadata
for name in sys.argv[1:]:
    try:
        metadata.version(name)
    except metadata.PackageNotFoundError:
        print(name)
"""


# ---------- paquetes de Python ----------


def target_python():
    """Python donde van los paquetes: el actual si ya es un entorno virtual y, si no, el del .venv del repositorio."""
    if sys.prefix != sys.base_prefix:
        return sys.executable
    if os.name == "nt":
        return os.path.join(VENV, "Scripts", "python.exe")
    return os.path.join(VENV, "bin", "python")


def _requirements():
    with open(os.path.join(paths.HERE, "requirements.txt"), encoding="utf-8") as file:
        lines = [line.split("#")[0].strip() for line in file]
    return [line for line in lines if line]


def missing_packages(python):
    """Líneas de requirements.txt cuyo paquete no está en `python`. Otra versión ya instalada se da por buena."""
    required = {re.split(r"[=<>!~ ]", line)[0]: line for line in _requirements()}
    if not os.path.isfile(python):
        return list(required.values())
    command = [python, "-c", LIST_MISSING_PACKAGES, *required]
    missing = subprocess.run(command, capture_output=True, text=True, check=True).stdout.split()
    return [required[name] for name in missing]


def install_packages(python, packages):
    if not os.path.isfile(python):
        subprocess.run([sys.executable, "-m", "venv", VENV], check=True)
    subprocess.run([python, "-m", "pip", "install", *packages], check=True)


# ---------- modelos ----------


def missing_models(names):
    return [name for name in names if any(not paths.model(file) for file in check.MODELS[name]["files"])]


def _download(url, destination, expected_bytes):
    """Descarga a un fichero y devuelve su SHA-256."""
    name = os.path.basename(url)
    digest = hashlib.sha256()
    received = 0
    last_tenth = -1
    with urllib.request.urlopen(url, timeout=60) as response, open(destination, "wb") as file:
        while block := response.read(DOWNLOAD_BLOCK):
            file.write(block)
            digest.update(block)
            received += len(block)
            percent = 100 * received // expected_bytes
            if percent // 10 != last_tenth:
                last_tenth = percent // 10
                print(f"  {name}: {percent} %", flush=True)
    return digest.hexdigest()


def _extract(archive, folder):
    """Descomprime en folder, y se niega si algún fichero del .zip quedaría fuera de ella."""
    folder = os.path.realpath(folder)
    with zipfile.ZipFile(archive) as content:
        for name in content.namelist():
            target = os.path.realpath(os.path.join(folder, name))
            if os.path.commonpath([folder, target]) != folder:
                raise RuntimeError(f"unsafe path in the archive: {name}")
        content.extractall(folder)


def fetch(item, folder):
    """Descarga un fichero de models.json, comprueba su suma y lo deja, o lo descomprime, en folder."""
    name = os.path.basename(item["url"])
    partial = os.path.join(folder, name + ".part")
    os.makedirs(folder, exist_ok=True)
    try:
        if _download(item["url"], partial, item["bytes"]) != item["sha256"]:
            raise RuntimeError(f"{name}: checksum mismatch, the download was discarded")
        if name.endswith(".zip"):
            _extract(partial, os.path.join(folder, item["extract_to"]))
        else:
            os.replace(partial, os.path.join(folder, name))
    finally:
        if os.path.exists(partial):
            os.remove(partial)


# ---------- plan y confirmación ----------


def _print_plan(python, packages, models):
    if packages:
        environment = os.path.dirname(os.path.dirname(python))
        is_new = "" if os.path.isfile(python) else " (new virtual environment)"
        print(f"Python packages, from PyPI, into {environment}{is_new}:")
        for package in packages:
            print(f"  {package}")
    if models:
        print(f"AI models, {_download_size(models) / 1e6:.0f} MB to download, into {paths.models()}:")
        for name in models:
            print(f"  {name:22} {_download_size([name]) / 1e6:6.0f} MB   {check.MODELS[name]['license']}")
            for item in check.MODELS[name]["download"]:
                print(f"     {item['url']}")


def _print_programs():
    for name in ("ffmpeg", "audacity"):
        program = check.component(name)
        print(f"{name}: {program.detail}")
        if not program.found:
            print(f"  not installed by this script. {program.fix}")


def _download_size(models):
    return sum(item["bytes"] for name in models for item in check.MODELS[name]["download"])


def _require_free_space(models):
    folder = paths.models()
    while not os.path.isdir(folder):
        folder = os.path.dirname(folder)
    needed = UNPACK_FACTOR * _download_size(models)
    if shutil.disk_usage(folder).free < needed:
        sys.exit(f"not enough free space: {needed / 1e9:.1f} GB needed while unpacking")


def _require_consent():
    if not sys.stdin.isatty():
        sys.exit("Nothing was done: run it in a terminal, or add --yes once the user has agreed.")
    try:
        answer = input("Go on? [y/N] ")
    except EOFError:  # en Windows, NUL se presenta como un terminal
        answer = ""
    if answer.strip().lower() not in ("y", "yes"):
        sys.exit("Nothing was done.")


def _requested_models(text):
    if text == "all":
        return list(check.MODELS)
    names = [name.strip() for name in text.split(",") if name.strip()]
    unknown = [name for name in names if name not in check.MODELS]
    if unknown:
        sys.exit(f"unknown model {', '.join(unknown)}, use {', '.join(check.MODELS)}")
    return names


def _apply(python, packages, models):
    """Instala y descarga lo acordado, y comprueba que no falta nada."""
    if packages:
        install_packages(python, packages)
    for name in models:
        for item in check.MODELS[name]["download"]:
            fetch(item, paths.models())
    if incomplete := missing_models(models):
        sys.exit(f"still incomplete: {', '.join(incomplete)}")
    print("Done. Run: python mastering check")


def _parse_options():
    parser = argparse.ArgumentParser(
        prog="mastering setup",
        description="Install the Python packages and download AI models, after showing what it will do",
    )
    parser.add_argument("--models", default="", help=f"comma-separated list, or all: {', '.join(check.MODELS)}")
    parser.add_argument("--no-packages", action="store_true")
    parser.add_argument("--dry-run", action="store_true", help="only show what would be done")
    parser.add_argument("--yes", action="store_true", help="do not ask")
    return parser.parse_args()


def main():
    options = _parse_options()

    python = target_python()
    packages = [] if options.no_packages else missing_packages(python)
    requested = _requested_models(options.models)
    models = missing_models(requested)

    for name in requested:
        if name not in models:
            print(f"{name}: already on this computer")
    if not packages and not options.no_packages:
        print(f"Python packages: all installed ({python})")
    _print_plan(python, packages, models)
    _print_programs()
    if not packages and not models:
        print("Nothing to do.")
        return
    if options.dry_run:
        return

    if models:
        _require_free_space(models)
    if not options.yes:
        _require_consent()
    _apply(python, packages, models)

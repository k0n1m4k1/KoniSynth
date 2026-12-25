# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Dónde está cada cosa externa. Es el único sitio que lo decide: ningún otro fichero lleva rutas. Primero manda la
# variable de entorno y después lo que se pueda averiguar (registro de Windows, PATH, carpetas de compilación del
# repositorio). Las funciones devuelven None si no lo encuentran.
#
#   FFMPEG          ejecutable de ffmpeg
#   KONIBENCH       ejecutable de KoniBench
#   KONISYNTH_VST3  VST3 de KoniSynth
#   AUDACITY_DIR    carpeta de Audacity con los efectos OpenVINO
#   KONI_MODELS     carpeta de los modelos descargados (por defecto, mastering/models)
#   KONI_OV_CACHE   modelos ya compilados para la GPU (por defecto, en la carpeta temporal)
import os
import shutil
import tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # la carpeta mastering/
ROOT = os.path.dirname(HERE)  # la raíz del repositorio

UNINSTALL_KEY = r"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall"


def ffmpeg():
    return shutil.which(os.environ.get("FFMPEG") or "ffmpeg")


def _newest_build(*relative):
    """Fichero de una compilación Release del repositorio (build, build-linux, build-mac...), el más reciente."""
    folders = [name for name in os.listdir(ROOT) if name.startswith("build")]
    candidates = [os.path.join(ROOT, folder, *relative) for folder in folders]
    existing = [path for path in candidates if os.path.exists(path)]
    return max(existing, key=os.path.getmtime, default=None)


def konibench():
    if chosen := os.environ.get("KONIBENCH"):
        return chosen if os.path.isfile(chosen) else None
    executable = "KoniBench.exe" if os.name == "nt" else "KoniBench"
    return _newest_build("KoniBench_artefacts", "Release", executable)


def vst3():
    if chosen := os.environ.get("KONISYNTH_VST3"):
        return chosen if os.path.exists(chosen) else None  # puede ser un fichero o una carpeta (bundle)
    return _newest_build("KoniSynth_artefacts", "Release", "VST3", "KoniSynth.vst3")


def _installed_programs(uninstall_key):
    """(nombre, carpeta) de cada programa de una clave de desinstalación del registro."""
    import winreg

    for i in range(winreg.QueryInfoKey(uninstall_key)[0]):
        try:
            with winreg.OpenKey(uninstall_key, winreg.EnumKey(uninstall_key, i)) as program:
                name = winreg.QueryValueEx(program, "DisplayName")[0]
                folder = winreg.QueryValueEx(program, "InstallLocation")[0]
        except OSError:
            continue  # entrada sin nombre o sin carpeta
        yield name, folder


def _audacity_folders():
    """Carpetas de las instalaciones de Audacity y de sus efectos OpenVINO, según el registro."""
    import winreg

    views = (
        (winreg.HKEY_LOCAL_MACHINE, winreg.KEY_WOW64_64KEY),
        (winreg.HKEY_LOCAL_MACHINE, winreg.KEY_WOW64_32KEY),
        (winreg.HKEY_CURRENT_USER, 0),
    )
    for hive, view in views:
        try:
            uninstall_key = winreg.OpenKey(hive, UNINSTALL_KEY, 0, winreg.KEY_READ | view)
        except OSError:
            continue
        with uninstall_key:
            for name, folder in _installed_programs(uninstall_key):
                if name.startswith(("OpenVINO AI Plugins for Audacity", "Audacity")) and folder:
                    yield folder


def audacity():
    """Carpeta de Audacity que tiene el runtime de OpenVINO (openvino_c.dll). Solo Windows."""
    if os.name != "nt":
        return None
    chosen = os.environ.get("AUDACITY_DIR")
    for folder in [chosen] if chosen else _audacity_folders():
        if os.path.isfile(os.path.join(folder, "openvino_c.dll")):
            return os.path.normpath(folder)
    return None


def models():
    """Carpeta de los modelos que descarga setup."""
    return os.environ.get("KONI_MODELS") or os.path.join(HERE, "models")


def model_dirs():
    """Carpetas donde se buscan los modelos, por orden."""
    folders = [models()]
    if audacity_folder := audacity():
        folders.append(os.path.join(audacity_folder, "openvino-models"))
    return folders


def model(relative):
    """Fichero de un modelo (ruta relativa como en models.json): primero los descargados y después los de Audacity."""
    for folder in model_dirs():
        path = os.path.join(folder, *relative.split("/"))
        if os.path.isfile(path) and os.path.getsize(path) > 0:
            return path
    return None


def ov_cache():
    return os.environ.get("KONI_OV_CACHE") or os.path.join(tempfile.gettempdir(), "konisynth-ov-cache")

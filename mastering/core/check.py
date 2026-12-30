# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Comprueba qué herramientas de mastering/ se pueden usar en este equipo y qué falta para las demás (paquetes,
# programas, modelos), con la forma de conseguirlo. Solo mira si los ficheros están: no carga modelos, no descarga ni
# instala nada, y funciona sin numpy (para poder decir que falta). Lo usa también el puente MCP
# (Agent/KoniSynth-mcp/mastering_tools.py).
#
# Los mensajes van en inglés porque los lee también el agente. Detalle de cada componente: REQUIREMENTS.md.
#
# Uso: python mastering check [separate denoise ...] [--json]
#      (código de salida 1 si alguna de las nombradas no se puede usar)
import argparse
import json
import os
import sys
from importlib import metadata, util
from typing import NamedTuple

from . import paths

with open(os.path.join(paths.HERE, "models.json"), encoding="utf-8") as models_file:
    MODELS = json.load(models_file)["models"]

WHISPER = ("base", "small", "medium", "large-v3", "small.en-tdrz")
DIARIZATION_MODEL = "small.en-tdrz"  # solo existe en el Whisper de Audacity

NON_COMMERCIAL = "MusicGen weights are CC BY-NC 4.0: non-commercial use only, never in a release"
INVENTED_HIGHS = "the highs it adds are invented by the model: for listening, not for measuring"

PYTHON_AUDIO = ("numpy", "scipy")
AI_RUNTIME = PYTHON_AUDIO + ("audacity",)


def _whisper_variants():
    """Cada motor de transcripción con cada modelo: "faster-whisper:small", "audacity:small"..."""
    variants = {}
    for model in WHISPER:
        if model != DIARIZATION_MODEL:
            variants[f"faster-whisper:{model}"] = (PYTHON_AUDIO + ("faster-whisper", f"fw:{model}"), None)
    for model in WHISPER:
        note = "English only, marks speaker changes" if model == DIARIZATION_MODEL else None
        variants[f"audacity:{model}"] = (AI_RUNTIME + ("whisper.dll", f"model:whisper-{model}"), note)
    return variants


# Herramienta -> {variante: (componentes, aviso)}. La primera variante es la que se usa por defecto.
TOOLS = {
    "analyze": {"default": (PYTHON_AUDIO, None)},
    "reference": {"default": (PYTHON_AUDIO, None)},
    "chain": {
        "default": (PYTHON_AUDIO, None),
        "eq": (PYTHON_AUDIO + ("konibench", "vst3"), None),
    },
    "melody": {"default": (("numpy",), None)},
    "samples": {"default": ((), None)},
    "slice": {
        "default": (PYTHON_AUDIO, None),
        "stretch": (PYTHON_AUDIO + ("ffmpeg",), None),
        "words": (PYTHON_AUDIO + ("faster-whisper", "fw:small"), None),
    },
    "mix": {"default": (PYTHON_AUDIO, None)},
    "score": {"default": (("numpy",), None)},
    "album": {"default": (PYTHON_AUDIO, None)},
    "separate": {"default": (AI_RUNTIME + ("model:htdemucs_v4",), None)},
    "voice": {"default": (AI_RUNTIME + ("model:htdemucs_v4", "model:deepfilternet3"), None)},
    "sr": {
        "basic": (AI_RUNTIME + ("model:audiosr", "model:audiosr-basic"), INVENTED_HIGHS),
        "speech": (AI_RUNTIME + ("model:audiosr", "model:audiosr-speech"), INVENTED_HIGHS),
    },
    "denoise": {
        "deepfilternet3": (AI_RUNTIME + ("model:deepfilternet3",), None),
        "deepfilternet2": (AI_RUNTIME + ("model:deepfilternet2",), None),
        "denseunet": (AI_RUNTIME + ("model:denseunet",), "works at 16 kHz: the output has nothing above 8 kHz"),
    },
    "lyrics": _whisper_variants(),
    "musicgen": {
        "stereo": (AI_RUNTIME + ("model:musicgen", "model:musicgen-stereo"), NON_COMMERCIAL),
        "mono": (AI_RUNTIME + ("model:musicgen", "model:musicgen-mono"), NON_COMMERCIAL),
        "continue": (AI_RUNTIME + ("model:musicgen",), NON_COMMERCIAL),
    },
}
OPTIONAL = {"ffmpeg": "only to read formats other than PCM WAV"}


class Component(NamedTuple):
    """Resultado de buscar un componente. detail: la versión o la ruta si está, el problema si falta."""

    found: bool
    detail: str
    fix: str


# ---------- comprobación de cada tipo de componente ----------


def _python_package(name):
    fix = f'python mastering setup   (or: "{sys.executable}" -m pip install {name})'
    if util.find_spec(name.replace("-", "_")) is None:
        return Component(False, f"Python package {name} is not installed in {sys.executable}", fix)
    return Component(True, metadata.version(name), fix)


def _program(name):
    """ffmpeg, KoniBench o el VST3: su variable de entorno o donde los encuentre paths.py."""
    if name == "ffmpeg":
        variable, path = "FFMPEG", paths.ffmpeg()
        absent = "ffmpeg is not in PATH"
        fix = "install ffmpeg (https://ffmpeg.org/download.html) and add it to PATH, or set FFMPEG to its path"
    else:
        variable, path = ("KONIBENCH", paths.konibench()) if name == "konibench" else ("KONISYNTH_VST3", paths.vst3())
        absent = "there is no Release build in this repository"
        fix = (
            "build the Release targets KoniBench and KoniSynth_VST3 (docs/BUILDING.md), "
            "or set KONIBENCH / KONISYNTH_VST3"
        )
    if path:
        return Component(True, path, fix)
    if value := os.environ.get(variable):
        absent = f"{variable} points to a file that does not exist: {value}"
    return Component(False, absent, fix)


def whisper_cache(model):
    """Carpeta de un modelo de faster-whisper ya descargado en la caché de Hugging Face, o None."""
    home = os.environ.get("HF_HOME") or os.path.join(os.path.expanduser("~"), ".cache", "huggingface")
    hub = os.environ.get("HF_HUB_CACHE") or os.path.join(home, "hub")
    snapshots = os.path.join(hub, f"models--Systran--faster-whisper-{model}", "snapshots")
    if not os.path.isdir(snapshots):
        return None
    for revision in os.listdir(snapshots):
        folder = os.path.join(snapshots, revision)
        if os.path.isfile(os.path.join(folder, "model.bin")):
            return folder
    return None


def _faster_whisper_model(model):
    folder = whisper_cache(model)
    fix = f"it is downloaded from Hugging Face the first time lyrics runs with --model {model}"
    return Component(bool(folder), folder or f"faster-whisper model {model} is not downloaded", fix)


def _audacity_file(name):
    folder = paths.audacity()
    path = folder
    if folder and name != "audacity":
        path = os.path.join(folder, name)
    fix = (
        "install Audacity with its OpenVINO AI effects "
        "(https://github.com/intel/openvino-plugins-ai-audacity/releases), or set AUDACITY_DIR"
    )
    if path and os.path.exists(path):
        return Component(True, path, fix)
    problem = "Audacity with the OpenVINO effects was not found"
    if chosen := os.environ.get("AUDACITY_DIR"):
        problem += f" in {chosen} (AUDACITY_DIR)"
    return Component(False, problem, fix)


def _ai_model(name):
    model = MODELS[name]
    found = {file: paths.model(file) for file in model["files"]}
    missing = [file for file, path in found.items() if not path]
    download_mb = sum(item["bytes"] for item in model["download"]) / 1e6
    fix = f"python mastering setup --models {name}   ({download_mb:.0f} MB, {model['license']})"
    if missing:
        folders = " or ".join(paths.model_dirs())
        return Component(False, f"model {name}: missing or empty in {folders}: {', '.join(missing)}", fix)
    size_mb = sum(os.path.getsize(path) for path in found.values()) / 1e6
    return Component(True, f"{size_mb:.0f} MB", fix)


def component(name):
    """Busca un componente: "numpy", "ffmpeg", "audacity", "fw:small" (faster-whisper) o "model:htdemucs_v4"."""
    if name in ("numpy", "scipy", "faster-whisper"):
        return _python_package(name)
    if name in ("ffmpeg", "konibench", "vst3"):
        return _program(name)
    if name.startswith("fw:"):
        return _faster_whisper_model(name.removeprefix("fw:"))
    if os.name != "nt":
        return Component(False, "the AI models run on Windows only", "use a Windows computer")
    if name in ("audacity", "whisper.dll"):
        return _audacity_file(name)
    return _ai_model(name.removeprefix("model:"))


# ---------- informe ----------


def _missing_components(needed, seen):
    """Componentes que faltan, uno por problema: sin Audacity basta un aviso y no uno por cada fichero suyo."""
    missing = []
    problems = set()
    for name in needed:
        if name not in seen:
            seen[name] = component(name)
        result = seen[name]
        if not result.found and result.detail not in problems:
            missing.append(name)
            problems.add(result.detail)
    return missing


def check(names=None):
    """Estado de las herramientas pedidas (todas por defecto), como lo consume el puente MCP."""
    unknown = [name for name in names or () if name not in TOOLS]
    if unknown:
        raise ValueError(f"unknown tool {', '.join(unknown)}, use {', '.join(TOOLS)}")
    seen = {}
    tools = {}
    for name in names or TOOLS:
        tools[name] = {}
        for variant, (needed, note) in TOOLS[name].items():
            missing = _missing_components(needed, seen)
            state = {"ready": not missing, "missing": missing}
            if note:
                state["note"] = note
            tools[name][variant] = state
    _missing_components(OPTIONAL, seen)

    absent = {}
    for name, result in seen.items():
        if not result.found:
            absent[name] = {"problem": result.detail, "fix": result.fix}
            if name in OPTIONAL:
                absent[name]["optional"] = OPTIONAL[name]
    found = {name: result.detail for name, result in seen.items() if result.found}
    return {"python": sys.executable, "tools": tools, "found": found, "missing": absent}


def _print_report(result):
    for name, variants in result["tools"].items():
        for variant, state in variants.items():
            label = name if variant == "default" else f"{name} {variant}"
            if state["ready"]:
                note = f"  ({state['note']})" if "note" in state else ""
                print(f"ready   {label:32}{note}")
            else:
                print(f"MISSING {label:32}{', '.join(state['missing'])}")
    for name, item in result["missing"].items():
        optional = f" (optional: {item['optional']})" if "optional" in item else ""
        print(f"\n{name}{optional}\n  {item['problem']}\n  {item['fix']}")


def main():
    parser = argparse.ArgumentParser(
        prog="mastering check", description="What is missing on this computer to use the tools in mastering/"
    )
    parser.add_argument("tools", nargs="*", metavar="tool", help=", ".join(TOOLS))
    parser.add_argument("--json", action="store_true")
    options = parser.parse_args()
    result = check(options.tools)
    if options.json:
        print(json.dumps(result, indent=1))
    else:
        _print_report(result)
    if options.tools:
        default_variants = [next(iter(variants.values())) for variants in result["tools"].values()]
        sys.exit(0 if all(state["ready"] for state in default_variants) else 1)

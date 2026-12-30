# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Herramientas de mastering/ (carpeta del repositorio de KoniSynth) como tools del puente MCP.

Trabajan con ficheros y no necesitan KoniSynth abierto. Cada una lanza `python mastering <herramienta>` en un proceso
aparte: el puente no carga scipy ni los modelos, un cuelgue no lo bloquea y su salida no se mezcla con el protocolo
(stdio). Antes de lanzarlo, `mastering check` dice si falta algo en el equipo, y el agente recibe qué falta y cómo
conseguirlo.

Reglas: nunca se sobrescribe un fichero, no se instala nada y solo se descarga un modelo si el agente lo pide con
allow_download. Como mucho un trabajo a la vez. Los clientes MCP suelen cortar una llamada a los 60 s: si el trabajo no
termina en WAIT_SECONDS, sigue en segundo plano y se consulta con mastering_job.
"""

from __future__ import annotations

import atexit
import importlib.util
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path
from typing import Any

from mcp.server.mcpserver.exceptions import ToolError
from mcp.types import ToolAnnotations

HERE = Path(__file__).resolve().parent
REPOSITORY_URL = "https://github.com/k0n1m4k1/KoniSynth"
WAIT_SECONDS = 45.0
CHECK_TIMEOUT = 30  # segundos
STEMS = ("drums", "bass", "other", "vocals")
NOT_FOUND = (
    "The mastering tools are not on this computer: they are a folder of the KoniSynth source repository, not part of "
    f"the release zip or the downloaded bridge. Clone {REPOSITORY_URL} and set KONI_MASTERING to its mastering folder "
    "in the environment of this MCP server."
)

READ = ToolAnnotations(read_only_hint=True, destructive_hint=False, idempotent_hint=True, open_world_hint=False)
NEW_FILE = ToolAnnotations(read_only_hint=False, destructive_hint=False, idempotent_hint=False, open_world_hint=False)
MAY_DOWNLOAD = ToolAnnotations(read_only_hint=False, destructive_hint=False, idempotent_hint=True, open_world_hint=True)
CANCEL = ToolAnnotations(read_only_hint=False, destructive_hint=False, idempotent_hint=True, open_world_hint=False)

# Nombre de cada herramienta en `mastering check` -> tool del puente que la usa
TOOL_NAMES = {
    "analyze": "analyze_mix",
    "reference": "build_reference_curve",
    "chain": "master_mix",
    "melody": "melody_stats",
    "samples": "index_samples / find_samples",
    "slice": "slice_samples",
    "mix": "mix_tracks",
    "score": "write_midi",
    "album": "build_album",
    "separate": "separate_stems",
    "voice": "extract_voice",
    "sr": "extend_highs",
    "denoise": "denoise_voice",
    "lyrics": "transcribe_lyrics",
    "musicgen": "sketch_music",
}


# ---------- carpeta, Python y componentes ----------


def _find_folder() -> Path | None:
    """Carpeta mastering: KONI_MASTERING o la del repositorio en el que está el puente."""
    chosen = os.environ.get("KONI_MASTERING")
    folder = Path(chosen) if chosen else HERE.parent.parent / "mastering"
    return folder.resolve() if (folder / "__main__.py").is_file() else None


def _require_folder() -> Path:
    folder = _find_folder()
    if folder is None:
        raise ToolError(NOT_FOUND)
    return folder


def _python_for(folder: Path) -> str:
    """Python de las herramientas: KONI_MASTERING_PYTHON, el .venv del repositorio o el del puente."""
    if chosen := os.environ.get("KONI_MASTERING_PYTHON"):
        return chosen
    relative = "Scripts/python.exe" if os.name == "nt" else "bin/python"
    repository_python = folder.parent / ".venv" / relative
    return str(repository_python) if repository_python.is_file() else sys.executable


def _start(tool: str, arguments: list[str], output: Any, environment: dict[str, str] | None = None) -> subprocess.Popen:
    """Lanza una herramienta. output: destino de su salida (un fichero o subprocess.PIPE)."""
    folder = _require_folder()
    python = _python_for(folder)
    try:
        return subprocess.Popen(
            [python, "-X", "utf8", str(folder), tool, *arguments],
            stdin=subprocess.DEVNULL,
            stdout=output,
            stderr=subprocess.STDOUT,
            env={**os.environ, "PYTHONUNBUFFERED": "1", **(environment or {})},
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
    except OSError as error:
        raise ToolError(
            f"cannot start Python for the mastering tools ({python}): {error}. Check KONI_MASTERING_PYTHON."
        ) from error


def _check(*tools: str) -> dict[str, Any]:
    """Informe de `mastering check` sobre las herramientas pedidas (todas por defecto)."""
    process = _start("check", ["--json", *tools], subprocess.PIPE)
    try:
        output = process.communicate(timeout=CHECK_TIMEOUT)[0].decode("utf-8", "replace")
    except subprocess.TimeoutExpired as error:
        process.kill()
        raise ToolError(f"mastering check did not answer in {CHECK_TIMEOUT} s") from error
    try:
        return json.loads(output)
    except ValueError as error:
        raise ToolError(f"mastering check failed: {output[-600:]}") from error


def _require_components(tool: str, variant: str = "default", ignore_prefix: str | None = None) -> list[str]:
    """Para con un error que dice qué falta para usar la herramienta. Si no falta nada, devuelve sus avisos.
    ignore_prefix: componentes que no se exigen porque se van a descargar."""
    report = _check(tool)
    variants = report["tools"][tool]
    if variant not in variants:
        raise ToolError(f"{tool}: unknown option '{variant}', use one of {list(variants)}")
    missing = variants[variant]["missing"]
    if ignore_prefix:
        missing = [name for name in missing if not name.startswith(ignore_prefix)]
    if not missing:
        note = variants[variant].get("note")
        return [note] if note else []

    lines = [f"Cannot run {tool} ({variant}) on this computer. Missing:"]
    for name in missing:
        item = report["missing"][name]
        lines.append(f"- {name}: {item['problem']}. To fix it: {item['fix']}")
    ready = [name for name, state in variants.items() if state["ready"] and name != "default"]
    if ready:
        lines.append(f"Ready to use instead: {', '.join(ready)}.")
    lines.append("Tell the user what is missing, and do not install anything without their permission.")
    raise ToolError("\n".join(lines))


# ---------- argumentos ----------


def _options(**values: Any) -> list[str]:
    """Opciones de la línea de comandos: from_bpm=104 da --from-bpm=104, mono=True da --mono, y lo vacío se omite."""
    arguments = []
    for name, value in values.items():
        option = "--" + name.replace("_", "-")
        if value is True:
            arguments.append(option)
        elif value is not None and value is not False and value != "":
            arguments.append(f"{option}={value}")
    return arguments


def _parameters(values: dict[str, float]) -> str:
    """{"compRatio": 2} a "compRatio=2.0"."""
    return ",".join(f"{name}={float(value)}" for name, value in values.items())


def _existing_file(path: str) -> str:
    file = Path(path)
    if not file.is_absolute() or not file.is_file():
        raise ToolError(f"not an existing file (absolute path needed): {path}")
    return str(file)


def _audio_file(path: str) -> str:
    """Fichero de audio de entrada. Lo que no es WAV necesita ffmpeg."""
    file = _existing_file(path)
    if Path(file).suffix.lower() != ".wav":
        ffmpeg = _check("samples")["missing"].get("ffmpeg")
        if ffmpeg:
            name = Path(file).name
            raise ToolError(f"{name} is not a WAV file and {ffmpeg['problem']}. To fix it: {ffmpeg['fix']}.")
    return file


def _existing_folder(path: str) -> str:
    if not Path(path).is_absolute() or not Path(path).is_dir():
        raise ToolError(f"not an existing folder (absolute path needed): {path}")
    return path


def _new_file(path: str, suffix: str) -> str:
    file = Path(path)
    if not file.is_absolute() or file.suffix.lower() != suffix:
        raise ToolError(f"the output must be an absolute path ending in {suffix}: {path}")
    if not file.parent.is_dir():
        raise ToolError(f"the output folder does not exist: {file.parent}")
    if file.exists():
        raise ToolError(f"{file} already exists and is never overwritten: choose another name")
    return str(file)


def _output_folder(path: str) -> str:
    if not Path(path).is_absolute():
        raise ToolError("output_folder must be an absolute path")
    return path


def _time_range(start: float, end: float | None) -> list[str]:
    if start < 0 or (end is not None and end <= start):
        raise ToolError("start must be >= 0 and end greater than start (seconds)")
    return _options(start=start, end=end)


# ---------- trabajos ----------


class Job:
    """Una herramienta en marcha. Su salida va a un fichero temporal, que se borra al recogerla."""

    def __init__(self, tool: str, arguments: list[str], files: list[str], environment: dict[str, str] | None) -> None:
        self.tool = tool
        self.files = files
        self.cancelled = False
        self.started = time.monotonic()
        self.seconds: float | None = None  # duración, cuando termina
        self._final_output: str | None = None
        self._output_lock = threading.Lock()
        descriptor, name = tempfile.mkstemp(prefix="konisynth_job_", suffix=".txt")
        self._log = Path(name)
        try:
            with os.fdopen(descriptor, "wb") as output:
                self.process = _start(tool, arguments, output, environment)
        except ToolError:
            self._log.unlink(missing_ok=True)
            raise

    def is_running(self) -> bool:
        return self.process.poll() is None

    def output(self) -> str:
        # una llamada puede cancelar mientras otra espera: las dos recogen la salida
        with self._output_lock:
            if self._final_output is not None:
                return self._final_output
            text = self._log.read_text(encoding="utf-8", errors="replace").strip()
            if not self.is_running():
                self._final_output = text
                self.seconds = time.monotonic() - self.started
                self._discard_log()
            return text

    def _discard_log(self) -> None:
        """En Windows el python de un .venv es un lanzador: al cortarlo, su hijo puede tener el fichero abierto un
        instante más. Si no se suelta en 2 s se queda en la carpeta temporal: no es motivo para perder el resultado."""
        for _ in range(20):
            try:
                self._log.unlink(missing_ok=True)
                return
            except PermissionError:
                time.sleep(0.1)

    def stop(self) -> None:
        """Corta la herramienta y los procesos que haya lanzado (KoniBench, ffmpeg)."""
        if not self.is_running():
            return
        self.cancelled = True
        if os.name == "nt":
            command = ["taskkill", "/T", "/F", "/PID", str(self.process.pid)]
            subprocess.run(command, stdin=subprocess.DEVNULL, capture_output=True)
        else:
            self.process.kill()
        self.process.wait(10)


_jobs: dict[int, Job] = {}
_jobs_lock = threading.Lock()
_plan_files: list[Path] = []


def _clean_up() -> None:
    """Al cerrar el puente: corta lo que siga en marcha y borra los ficheros temporales."""
    for job in _jobs.values():
        job.stop()
        job.output()
    for path in _plan_files:
        path.unlink(missing_ok=True)


atexit.register(_clean_up)


def _wait_for(number: int) -> dict[str, Any]:
    """Espera a un trabajo hasta WAIT_SECONDS y devuelve su resultado, o que sigue en marcha."""
    job = _jobs[number]
    try:
        job.process.wait(WAIT_SECONDS)
    except subprocess.TimeoutExpired:
        return {
            "state": "running",
            "job": number,
            "seconds": round(time.monotonic() - job.started, 1),
            "output": job.output()[-1500:],
            "next": f"call mastering_job({number}) to wait for the result, "
            f"or mastering_job({number}, cancel=True) to stop it",
        }
    output = job.output()
    written = [path for path in job.files if os.path.exists(path)]
    result = {"state": "done", "seconds": round(job.seconds or 0, 1), "output": output[-6000:], "files": written}
    if job.cancelled:
        return {**result, "state": "cancelled", "job": number}
    if job.process.returncode:
        leftovers = f" Incomplete files may remain: {', '.join(written)}." if written else ""
        raise ToolError(
            f"mastering {job.tool} failed (exit code {job.process.returncode}): {output[-1200:]}{leftovers}"
        )
    return result


def _run(
    tool: str, arguments: list[str], files: list[str] | None = None, environment: dict[str, str] | None = None
) -> dict[str, Any]:
    """Lanza una herramienta y espera su resultado. files: los que va a escribir."""
    with _jobs_lock:
        for number, job in _jobs.items():
            if job.is_running():
                raise ToolError(
                    f"mastering job {number} ({job.tool}) is still running: wait for it with "
                    f"mastering_job({number}) or cancel it"
                )
        new_number = len(_jobs) + 1
        _jobs[new_number] = Job(tool, arguments, files or [], environment)
    return _wait_for(new_number)


def _with_warnings(result: dict[str, Any], warnings: list[str]) -> dict[str, Any]:
    if warnings and result["state"] == "done":
        return {**result, "warnings": warnings}
    return result


def _run_plan(tool: str, plan: dict[str, Any], output: str, options: list[str] | None = None) -> dict[str, Any]:
    """Lanza una herramienta que lee un plan JSON. El fichero del plan se borra al cerrar el puente."""
    _require_components(tool)
    tracks = []
    for track in plan["tracks"]:
        tracks.append({**track, "file": _audio_file(track["file"])} if "file" in track else track)
    descriptor, name = tempfile.mkstemp(prefix="konisynth_plan_", suffix=".json")
    _plan_files.append(Path(name))
    with os.fdopen(descriptor, "w", encoding="utf-8") as file:
        json.dump({**plan, "tracks": tracks}, file)
    return _run(tool, [*(options or []), "--", name, output], [output])


# ---------- tools: estado ----------


def mastering_status() -> dict[str, Any]:
    """Which mastering tools can be used on this computer and what is missing for the others (Python packages, programs,
    AI models), with how to get it. Call it before the first mastering tool. It only looks for files: nothing is loaded,
    downloaded or installed. Tell the user about missing components they need, and install nothing without their
    permission."""
    folder = _find_folder()
    if folder is None:
        return {"available": False, "problem": NOT_FOUND}
    report = _check()
    ready: dict[str, list[str]] = {}
    not_ready: dict[str, dict[str, list[str]]] = {}
    warnings: dict[str, list[str]] = {}
    for tool, variants in report["tools"].items():
        name = TOOL_NAMES[tool]
        for variant, state in variants.items():
            if state["ready"]:
                ready.setdefault(name, []).append(variant)
            else:
                not_ready.setdefault(name, {})[variant] = state["missing"]
        notes = {state["note"] for state in variants.values() if "note" in state}
        if notes:
            warnings[name] = sorted(notes)
    return {
        "available": True,
        "folder": str(folder),
        "python": report["python"],
        "ready": ready,
        "not_ready": not_ready,
        "missing": report["missing"],
        "warnings": warnings,
    }


def mastering_job(job: int, cancel: bool = False) -> dict[str, Any]:
    """Wait (up to 45 s per call) for a mastering tool that answered `state: running`, and get its result. `cancel`
    stops it."""
    if job not in _jobs:
        raise ToolError(f"no mastering job {job}")
    if cancel:
        _jobs[job].stop()
    return _wait_for(job)


# ---------- tools: análisis ----------


def analyze_mix(
    files: list[str], reference_curve: str = "", sections: dict[str, float] | None = None
) -> dict[str, Any]:
    """Measure one or more finished mixes or masters: loudness (LUFS, LRA), true peak, tonal balance per octave against
    pink noise or `reference_curve` (JSON from build_reference_curve), harshness, mono low end, stereo width and, with
    `sections` ({"intro": 0, "drop": 32.5}, start in seconds), an energy map. For a single sound use audition or
    compare."""
    _require_components("analyze")
    if not files:
        raise ToolError("no files given")
    if any("," in name or ":" in name for name in sections or {}):
        raise ToolError("section names cannot contain ',' or ':'")
    ordered = sorted((sections or {}).items(), key=lambda section: section[1])
    options = _options(
        ref=_existing_file(reference_curve) if reference_curve else None,
        sections=",".join(f"{name}:{start}" for name, start in ordered),
    )
    return _run("analyze", [*options, "--", *map(_audio_file, files)])


def build_reference_curve(folder_path: str, output_json: str) -> dict[str, Any]:
    """Average tonal balance of a folder of reference recordings the user owns, as a curve for analyze_mix and
    master_mix. Only ten octave levels are stored, no audio."""
    _require_components("reference")
    output = _new_file(output_json, ".json")
    return _run("reference", ["--", _existing_folder(folder_path), output], [output])


def transcribe_lyrics(
    audio: str,
    lyrics_file: str = "",
    language: str = "",
    model: str = "small",
    engine: str = "faster-whisper",
    isolate_voice: bool = False,
    start: float = 0.0,
    end: float | None = None,
    allow_download: bool = False,
) -> dict[str, Any]:
    """Transcribe speech or singing with times (Whisper, on this computer) and, with `lyrics_file` (UTF-8 text), score
    how much of the lyrics is understood and which words are not. `engine`: faster-whisper (faster) or audacity.
    `model`: base, small, medium or large-v3. The model small.en-tdrz (audacity only, English only) also marks where the
    speaker changes. `isolate_voice` separates the vocals from the music first. Use start/end on a sung passage: over
    music alone Whisper invents words. A faster-whisper model that is not on this computer is only downloaded with
    `allow_download`: ask the user first."""
    if engine not in ("faster-whisper", "audacity"):
        raise ToolError("engine must be faster-whisper or audacity")
    if model == "small.en-tdrz" and engine != "audacity":
        raise ToolError("small.en-tdrz needs engine='audacity'")
    warnings = _require_components("lyrics", f"{engine}:{model}", ignore_prefix="fw:" if allow_download else None)
    if isolate_voice:
        _require_components("separate")
    options = _time_range(start, end) + _options(model=model, engine=engine, lang=language, voice=isolate_voice)
    files = [_audio_file(audio)]
    if lyrics_file:
        files.append(_existing_file(lyrics_file))
    environment = None if allow_download else {"HF_HUB_OFFLINE": "1"}
    return _with_warnings(_run("lyrics", [*options, "--", *files], environment=environment), warnings)


# ---------- tools: proceso ----------


def master_mix(
    source: str,
    output_wav: str,
    target_lufs: float = -14.0,
    ceiling_dbtp: float = -1.2,
    eq: dict[str, float] | None = None,
    reference_curve: str = "",
    stages: list[dict[str, float]] | None = None,
) -> dict[str, Any]:
    """Master a mix: optional tone and dynamics through KoniSynth's own effects, then gain to `target_lufs` and a
    true-peak limiter. `eq`: KoniSynth parameters as real numbers, only ids starting with eq, tube, deess, comp, trans
    or monoBass ({"eqHighOn": 1, "eqHighFreq": 8000, "eqHighGain": 1.5}). With `reference_curve` and no `eq`, a gentle
    EQ towards that curve is calculated. `stages`: effects in the order given, one pass each, for example [{"eqLowCut":
    30}, {"compThreshold": -24, "compRatio": 2}, {"tubeDrive": 3}]. The mix enters 12 dB lower, so thresholds see it
    that way, and the reply says what each stage changes. Without any of them, only gain and limiting. The reply gives
    the limiter's work: over about 6 dB, lower the target."""
    if eq and reference_curve:
        raise ToolError("give eq or reference_curve, not both")
    needs_konisynth = bool(eq or reference_curve or stages)
    _require_components("chain", "eq" if needs_konisynth else "default")
    output = _new_file(output_wav, ".wav")
    options = _options(target=target_lufs, ceil=ceiling_dbtp)
    if eq:
        options += _options(eq=_parameters(eq))
    if reference_curve:
        options += _options(eq="auto", ref=_existing_file(reference_curve))
    for stage in stages or []:
        options += _options(stage=_parameters(stage))
    return _run("chain", [*options, "--", _audio_file(source), output], [output])


def separate_stems(
    source: str, output_folder: str = "", compare_with: str = "", start: float = 0.0, end: float | None = None
) -> dict[str, Any]:
    """Split a recording into drums, bass, other and vocals (HTDemucs v4) and measure the level, activity and width of
    each part. With `output_folder` the four WAV files are written there. `compare_with`: a second mix (the user's),
    separated the same way, to list the differences. An estimate: for KoniSynth songs use render_stems, which gives the
    real parts."""
    _require_components("separate")
    recordings = [_audio_file(path) for path in (source, compare_with) if path]
    options = _time_range(start, end)
    outputs: list[str] = []
    if output_folder:
        options += _options(out=_output_folder(output_folder))
        for recording in recordings:
            outputs += [str(Path(output_folder) / f"{Path(recording).stem} - {stem}.wav") for stem in STEMS]
        existing = [path for path in outputs if os.path.exists(path)]
        if existing or len(set(outputs)) < len(outputs):
            conflict = existing or "each other (same file name)"
            raise ToolError(f"stems would overwrite {conflict}: choose another folder")
    return _run("separate", [*options, "--", *recordings], outputs)


def extract_voice(
    source: str,
    output_wav: str,
    isolated: bool = False,
    centre: str = "strict",
    dereverb: bool = True,
    max_noise_reduction_db: float = 25.0,
    start: float = 0.0,
    end: float | None = None,
) -> dict[str, Any]:
    """Lead vocal of a song, alone and dry: separates the voice, keeps the centre of the stereo image (backing vocals
    and doubles are usually at the sides), removes reverb and then noise. `isolated`: the source is already a voice alone.
    `centre`: strict, soft or off. The defaults give the driest voice but can clip short bits of some words: centre soft
    with max_noise_reduction_db 6 cuts fewer words and leaves more reverb and backing vocals. 0 skips the noise step."""
    if centre not in ("strict", "soft", "off"):
        raise ToolError("centre must be strict, soft or off")
    if not isolated:
        _require_components("separate")
    if max_noise_reduction_db > 0:
        _require_components("denoise", "deepfilternet3")
    output = _new_file(output_wav, ".wav")
    options = _time_range(start, end) + _options(centre=centre, noise=max_noise_reduction_db)
    options += _options(isolated=isolated, no_dereverb=not dereverb)
    return _run("voice", [*options, "--", _audio_file(source), output], [output])


def extend_highs(
    source: str,
    output_wav: str,
    cutoff_hz: float | None = None,
    steps: int = 50,
    speech: bool = False,
    start: float = 0.0,
    end: float | None = None,
) -> dict[str, Any]:
    """Rebuild the missing highs of a band-limited recording (AudioSR). Below the cutoff the source is untouched. Above
    it, the sound is invented by the model. `cutoff_hz`: where the source ends (default: estimated). Slow: about 4 s per
    10 s of mono audio and 20 steps on a GPU."""
    warnings = _require_components("sr", "speech" if speech else "basic")
    if not 2 <= steps <= 200:
        raise ToolError("steps must be 2..200")
    output = _new_file(output_wav, ".wav")
    options = _time_range(start, end) + _options(steps=steps, cutoff=cutoff_hz, speech=speech)
    result = _run("restore", [*options, "--", "sr", _audio_file(source), output], [output])
    return _with_warnings(result, warnings)


def denoise_voice(
    source: str,
    output_wav: str,
    model: str = "deepfilternet3",
    max_reduction_db: float | None = None,
    start: float = 0.0,
    end: float | None = None,
) -> dict[str, Any]:
    """Remove background noise from a voice recording. `model`: deepfilternet3 (default), deepfilternet2 or denseunet
    (16 kHz: the result has nothing above 8 kHz, and it is the slowest). `max_reduction_db` leaves some of the original
    (6-12 light, 18-24 medium). Trained on speech: in music it removes what is not voice."""
    warnings = _require_components("denoise", model)
    output = _new_file(output_wav, ".wav")
    options = _time_range(start, end) + _options(model=model, limit=max_reduction_db)
    result = _run("restore", [*options, "--", "denoise", _audio_file(source), output], [output])
    return _with_warnings(result, warnings)


# ---------- tools: samples y arreglos ----------


def index_samples(library_folder: str, output_tsv: str) -> dict[str, Any]:
    """Index a folder of the user's samples by file name (genre, type, instruments with their notes) for
    find_samples."""
    output = _new_file(output_tsv, ".tsv")
    return _run("samples", ["index", "--", _existing_folder(library_folder), output], [output])


def find_samples(
    index_tsv: str,
    words: list[str] | None = None,
    type: str = "",
    genre: str = "",
    instruments: bool = False,
    limit: int = 25,
) -> dict[str, Any]:
    """Search an index made by index_samples by words of the name, `type` (Kick, Snare, Bass...) and `genre`.
    `instruments` lists the multisampled instruments."""
    options = _options(max=max(1, min(limit, 200)), type=type, genre=genre, inst=instruments)
    return _run("samples", ["find", *options, "--", _existing_file(index_tsv), *(words or [])])


def _format_pieces(pieces: list[dict[str, Any]]) -> str:
    """[{name, start, end}] a "gancho:12.3-14.5,...", el formato de slice --at."""
    formatted = []
    for piece in pieces:
        try:
            name, start, end = str(piece["name"]), float(piece["start"]), float(piece["end"])
        except (KeyError, TypeError, ValueError) as error:
            raise ToolError(f"each piece in `at` needs name, start and end ({error})") from error
        if re.search(r'[,:<>"/\\|?*]', name):
            raise ToolError("names cannot contain , : or characters that are not valid in a file name")
        formatted.append(f"{name}:{start}-{end}")
    return ",".join(formatted)


def slice_samples(
    source: str,
    output_folder: str,
    mode: str = "phrases",
    at: list[dict[str, Any]] | None = None,
    from_bpm: float | None = None,
    bpm: float | None = None,
    start: float = 0.0,
    end: float | None = None,
    whole_words: bool = False,
    language: str = "",
    longest: float | None = None,
) -> dict[str, Any]:
    """Cut a recording into samples (WAV files plus slices.json with their times). `mode`: phrases (split at silences,
    for voices and melodies) or hits (each attack, for drums). `at`: exact pieces instead, list of {name, start, end} in
    seconds. Their limits move to the quietest point within 70 ms, so words and notes are not cut. With `from_bpm` and
    `bpm` each piece is stretched to the new tempo at the same pitch. `whole_words` (phrases): never cut inside a sung
    or spoken word, found with Whisper in `language`. `longest`: maximum seconds, with hits or whole_words."""
    if mode not in ("phrases", "hits") or bool(from_bpm) != bool(bpm):
        raise ToolError("mode must be phrases or hits, and from_bpm and bpm go together")
    if whole_words and (at or mode != "phrases"):
        raise ToolError("whole_words is for mode phrases, without `at`")
    _require_components("slice", "stretch" if bpm else "default")
    if whole_words:
        _require_components("slice", "words")
    folder = _output_folder(output_folder)
    options = _time_range(start, end) + _options(mode=mode, from_bpm=from_bpm, bpm=bpm, at=_format_pieces(at or []))
    options += _options(words=whole_words, lang=language, longest=longest)
    return _run("slice", [*options, "--", _audio_file(source), folder], [str(Path(folder) / "slices.json")])


def mix_tracks(tracks: list[dict[str, Any]], output_wav: str, bpm: float | None = None) -> dict[str, Any]:
    """Place samples and stems on a timeline and add them into one WAV. Each track: file (absolute path) and `beats`
    (list, from 0, needs `bpm`) or `at` (seconds). Optional: name, every and times (repeat the list every N beats), gain
    (dB), pan (-1..1), start, end (part of the file, s), fade_in, fade_out (s) and duck ({"by": "kick", "db": 6,
    "release": 0.15}). Only level, position and fades: effects belong in KoniSynth."""
    return _run_plan("mix", {"bpm": bpm, "tracks": tracks}, _new_file(output_wav, ".wav"))


def write_midi(
    bpm: float,
    tracks: list[dict[str, Any]],
    output_mid: str,
    beats_per_bar: int = 4,
    chords: list[list[Any]] | None = None,
) -> dict[str, Any]:
    """Write an arrangement as a MIDI file for render_stems. Each track: name, optional preset and drums (true = channel
    10), and lines: list of {bar (from 1), notes, repeat, velocity, transpose}. `notes` is text: pitch[+pitch]:beats,
    "-" for a rest, "|" closes a bar and is checked ("E2:1 -:.5 G2:.5 C4+E4:2 |"). `chords` (list of [bar, "E3+G3+B3"])
    lets it report long notes that clash. The reply has the `tracks` for render_stems."""
    score = {"bpm": bpm, "beats_per_bar": beats_per_bar, "chords": chords or [], "tracks": tracks}
    return _run_plan("score", score, _new_file(output_mid, ".mid"))


def sketch_music(
    prompt: str, output_wav: str, seconds: float = 10.0, seed: int = 1, mono: bool = False, continue_from: str = ""
) -> dict[str, Any]:
    """Generate a short musical sketch from a text prompt (MusicGen small), or continue a recording (`continue_from`:
    its last 5 s are the context). Only as private reference material: the model's licence forbids commercial use. Slow:
    about 7 s per second of stereo audio."""
    if not prompt.strip() or not 0.5 <= seconds <= 60:
        raise ToolError("give a prompt and 0.5..60 seconds")
    warnings = _require_components("musicgen", "mono" if mono else "stereo")
    if continue_from:
        _require_components("musicgen", "continue")
    output = _new_file(output_wav, ".wav")
    options = _options(seconds=seconds, seed=seed, mono=mono)
    if continue_from:
        options.append(f"--continue={_audio_file(continue_from)}")
    return _with_warnings(_run("musicgen", [*options, "--", prompt, output], [output]), warnings)


def _pitch(note: str | int) -> int:
    """Número MIDI de "C4" (60), "F#3", "Bb2" o de un entero."""
    number = note if isinstance(note, int) else -1
    if isinstance(note, str):
        match = re.fullmatch(r"([A-Ga-g])([#b]?)(-?\d+)", note.strip())
        if match:
            letter, accidental, octave = match.groups()
            semitone = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[letter.upper()]
            number = semitone + {"#": 1, "b": -1, "": 0}[accidental] + 12 * (int(octave) + 1)
    if not 0 <= number <= 127:
        raise ToolError(f"invalid note: {note}")
    return number


def _load_melody_module() -> Any:
    """analysis/melody.py no depende del resto del paquete: se carga en el propio puente."""
    path = _require_folder() / "analysis" / "melody.py"
    specification = importlib.util.spec_from_file_location("koni_melody", path)
    module = importlib.util.module_from_spec(specification)
    specification.loader.exec_module(module)
    return module


def melody_stats(notes: list[dict[str, Any]], chords: list[dict[str, Any]] | None = None) -> dict[str, Any]:
    """Check a melody before playing it: share of time in the best-fitting pentatonic scale, semitone steps, range and
    repetition (%). `notes`: list of {note ("C4" or MIDI), start, duration} in seconds. With `chords` (list of {start,
    notes: ["C3", "E3", "G3"]}) it also lists the long notes a semitone away from the chord that do not resolve by
    step."""
    melody = _load_melody_module()
    try:
        timed = [(float(note["start"]), _pitch(note["note"]), float(note["duration"])) for note in notes]
        harmony = []
        for chord in chords or []:
            harmony.append((float(chord["start"]), frozenset(_pitch(name) % 12 for name in chord["notes"])))
    except (KeyError, TypeError, ValueError) as error:
        raise ToolError(
            f"each note needs note, start and duration, and each chord needs start and notes ({error})"
        ) from error
    if len(timed) < 2 or any(duration <= 0 for _, _, duration in timed):
        raise ToolError("at least two notes, with a duration above 0")

    measures = melody.stats(timed)
    result: dict[str, Any] = {
        "notes": measures["n"],
        "pentatonic_pct": round(measures["penta"], 1),
        "semitone_steps_pct": round(measures["semis"], 1),
        "range_semitones": measures["range"],
        "repetition_pct": round(measures["repeat"], 1),
    }
    if harmony:
        harmony.sort(key=lambda chord: chord[0])

        def chord_at(time_s: float) -> frozenset[int]:
            sounding: frozenset[int] = frozenset()
            for start, pitches in harmony:
                if start <= time_s:
                    sounding = pitches
            return sounding

        unresolved, resolved = melody.clashes(timed, chord_at)
        result["clashes"] = [
            {"start": round(start, 3), "midi": pitch, "duration": round(duration, 3)}
            for start, pitch, duration in unresolved
        ]
        result["resolved_tensions"] = len(resolved)
    return result


# ---------- tools: publicación ----------


def build_album(
    title: str,
    artist: str,
    tracks: list[dict[str, Any]],
    output_folder: str,
    year: int | None = None,
    genre: str = "",
    songwriter: str = "",
    singles: bool = False,
    cd: bool = True,
) -> dict[str, Any]:
    """Assemble finished masters into an album: gapless track files, a CD image (44.1 kHz, 16 bit) with its .cue and,
    with `singles`, each song on its own. Each track: file (absolute path), title, optional gap (seconds after the
    previous song stops being heard, 2 by default, negative overlaps) and gain (dB). `output_folder` must be new or
    empty. It adds no EQ or limiter: master each song first."""
    plan = {
        "title": title,
        "artist": artist,
        "year": year,
        "genre": genre,
        "songwriter": songwriter,
        "tracks": tracks,
    }
    return _run_plan("album", plan, _output_folder(output_folder), _options(singles=singles, no_cd=not cd))


ANNOTATED_TOOLS = (
    (mastering_status, READ),
    (mastering_job, CANCEL),
    (analyze_mix, READ),
    (build_reference_curve, NEW_FILE),
    (transcribe_lyrics, MAY_DOWNLOAD),
    (master_mix, NEW_FILE),
    (separate_stems, NEW_FILE),
    (extract_voice, NEW_FILE),
    (extend_highs, NEW_FILE),
    (denoise_voice, NEW_FILE),
    (index_samples, NEW_FILE),
    (find_samples, READ),
    (slice_samples, NEW_FILE),
    (mix_tracks, NEW_FILE),
    (write_midi, NEW_FILE),
    (sketch_music, NEW_FILE),
    (melody_stats, READ),
    (build_album, NEW_FILE),
)


def register(mcp: Any) -> None:
    for tool, hints in ANNOTATED_TOOLS:
        mcp.tool(annotations=hints)(tool)

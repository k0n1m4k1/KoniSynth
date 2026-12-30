# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Prueba de las tools de mastering del puente (mastering_tools.py): cliente MCP -> KoniSynth-mcp -> mastering/.

No necesita KoniSynth abierto ni toca su configuración: trabaja en una carpeta temporal con señales sintéticas. Simula
además equipos a los que les falta algo (la carpeta mastering, Audacity, un modelo, scipy) y comprueba que el error dice
qué falta. Lo que depende de los modelos de Audacity se salta, y se dice, si no están.

Uso: .venv\\Scripts\\python test_mastering.py   (unos 40 s)
"""

import asyncio
import os
import sys
import tempfile
import time
import venv
import wave
from pathlib import Path

import numpy as np
from mcp.client.session import ClientSession
from mcp.client.stdio import StdioServerParameters, stdio_client
from test_e2e import MASTERING, payload

HERE = Path(__file__).resolve().parent
SAMPLE_RATE = 48000  # Hz
NOISE_LEVEL = 0.05  # RMS del ruido blanco de prueba
results = []


# ---------- ayudas ----------


def check(passed, description):
    results.append(bool(passed))
    print(("ok    " if passed else "FALLO ") + description, flush=True)


def write_wav(path, signal):
    """WAV de 16 bits con la misma señal en los dos canales."""
    stereo = np.repeat(np.clip(signal, -1, 1)[:, None], 2, axis=1)
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        wav.writeframes((stereo * 32767).astype("<i2").tobytes())


def read_wav_24(path):
    """Muestras de un WAV de 24 bits, con los canales intercalados."""
    with wave.open(str(path)) as wav:
        data = np.frombuffer(wav.readframes(wav.getnframes()), "u1").reshape(-1, 3)
    low, middle, high = data[:, 0], data[:, 1], data[:, 2].astype("i1")
    return (high * 65536.0 + middle * 256.0 + low) / 2**23


def write_test_signals(folder):
    time_axis = np.arange(SAMPLE_RATE * 6) / SAMPLE_RATE
    # 997 Hz con pico de -20 dBFS en los dos canales son -20 LUFS (BS.1770)
    write_wav(folder / "tone.wav", 0.1 * np.sin(2 * np.pi * 997 * time_axis))
    write_wav(folder / "noise.wav", NOISE_LEVEL * np.random.default_rng(1).standard_normal(len(time_axis)))


class Bridge:
    """Sesión de un cliente con el puente. environment: variables que simulan otro equipo."""

    def __init__(self, session):
        self.session = session

    @staticmethod
    async def run(environment, test):
        parameters = StdioServerParameters(
            command=sys.executable, args=[str(HERE / "konisynth_mcp.py")], env={**os.environ, **environment}
        )
        async with stdio_client(parameters) as (reader, writer):
            async with ClientSession(reader, writer) as session:
                await session.initialize()
                await test(Bridge(session))

    @staticmethod
    def _to_json(arguments):
        return {name: str(value) if isinstance(value, Path) else value for name, value in arguments.items()}

    async def call(self, tool, **arguments):
        """Resultado de una tool que tiene que ir bien."""
        return payload(await self.session.call_tool(tool, self._to_json(arguments)))

    async def error(self, tool, **arguments):
        """Texto del error de una tool, o vacío si no falla."""
        result = await self.session.call_tool(tool, self._to_json(arguments))
        return result.content[0].text if result.is_error else ""

    async def check_error(self, tool, expected, **arguments):
        """La tool tiene que fallar con un mensaje que contenga todos los textos esperados."""
        message = await self.error(tool, **arguments)
        passed = message and all(text in message for text in expected)
        check(passed, f"{tool} -> error con {expected}: {' '.join(message.split())[:150]}")


# ---------- equipo completo ----------


async def test_analysis(bridge, folder, status):
    result = await bridge.call("analyze_mix", files=[str(folder / "tone.wav")], sections={"a": 0, "b": 3})
    passed = result["state"] == "done" and "sonoridad -20.0 LUFS" in result["output"] and " b " in result["output"]
    check(passed, f"analyze_mix: {result['output'].splitlines()[1].strip()}")
    await bridge.check_error("analyze_mix", ["not an existing file"], files=[str(folder / "nothing.wav")])
    if "faster-whisper:medium" in status["not_ready"].get("transcribe_lyrics", {}):
        expected = ["medium is not downloaded", "permission"]
        await bridge.check_error("transcribe_lyrics", expected, audio=folder / "tone.wav", model="medium")


async def test_master(bridge, folder, status):
    source, output = folder / "tone.wav", folder / "master.wav"
    result = await bridge.call("master_mix", source=source, output_wav=output, target_lufs=-16)
    passed = result["files"] == [str(output)] and "-16.0 LUFS" in result["output"]
    check(passed, f"master_mix: {result['output'].splitlines()[-1]}")

    modified = output.stat().st_mtime_ns
    await bridge.check_error("master_mix", ["never overwritten"], source=source, output_wav=output)
    check(output.stat().st_mtime_ns == modified, "el máster anterior sigue intacto")
    await bridge.check_error("master_mix", ["absolute path"], source=source, output_wav="relative.wav")

    if "eq" not in status["ready"].get("master_mix", []):
        print("salto  master_mix con efectos: falta KoniBench o el VST3")
        return
    not_allowed = {"cutoff": 1}
    await bridge.check_error("master_mix", ["no admitidos"], source=source, output_wav=folder / "x.wav", eq=not_allowed)
    stages = [{"eqLowCut": 30}, {"tubeDrive": 3}]
    result = await bridge.call("master_mix", source=source, output_wav=folder / "stages.wav", stages=stages)
    changes = [line.strip() for line in result["output"].splitlines() if "sonoridad" in line]
    check(len(changes) == 2, f"master_mix por etapas: {changes}")


async def test_composition(bridge, folder):
    melody = [{"note": note, "start": i * 0.5, "duration": 0.5} for i, note in enumerate(("C4", "D4", "Eb4", "F#4"))]
    chords = [{"start": 0, "notes": ["C3", "Eb3", "G3"]}]
    result = await bridge.call("melody_stats", notes=melody, chords=chords)
    clashing = [clash["midi"] for clash in result["clashes"]]
    passed = result["range_semitones"] == 6 and clashing == [66] and result["resolved_tensions"] == 1
    check(passed, f"melody_stats: {result}")
    wrong = [{"note": "H4", "start": 0, "duration": 1}] * 2
    await bridge.check_error("melody_stats", ["invalid note"], notes=wrong)

    def one_track(notes):
        return [{"name": "a", "lines": [{"bar": 1, "notes": notes}]}]

    output = folder / "song.mid"
    result = await bridge.call("write_midi", bpm=120, output_mid=output, tracks=one_track("C4:1 E4:1 G4:2 |"))
    passed = output.read_bytes().startswith(b"MThd") and "render_stems tracks" in result["output"]
    check(passed, f"write_midi: {result['output'].splitlines()[-2]}")
    short_bar = one_track("C4:1 E4:1 |")
    await bridge.check_error("write_midi", ["compás 1"], bpm=120, output_mid=folder / "x.mid", tracks=short_bar)


async def test_samples(bridge, folder):
    pieces = [{"name": "x", "start": 1, "end": 2}]
    cut = folder / "cut"
    await bridge.call("slice_samples", source=folder / "tone.wav", output_folder=cut, at=pieces)
    track = {"name": "x", "file": str(cut / "x.wav"), "beats": [0, 4], "gain": -6}
    result = await bridge.call("mix_tracks", bpm=120, output_wav=folder / "mix.wav", tracks=[track])
    passed = (folder / "mix.wav").is_file() and "2 veces" in result["output"]
    check(passed, f"slice_samples + mix_tracks: {result['output'].splitlines()[-1]}")

    songs = [{"file": str(folder / "tone.wav"), "title": "One"}, {"file": str(folder / "mix.wav"), "title": "Two"}]
    disc = folder / "disc"
    result = await bridge.call("build_album", title="T", artist="A", output_folder=disc, tracks=songs)
    passed = (disc / "CD" / "T.cue").is_file() and (disc / "Album" / "02 - Two.wav").is_file()
    check(passed, f"build_album: {result['output'].splitlines()[-1]}")

    library, index = folder / "library", folder / "index.tsv"
    library.mkdir()
    write_wav(library / "Kick House 01.wav", np.zeros(4800))
    await bridge.call("index_samples", library_folder=library, output_tsv=index)
    result = await bridge.call("find_samples", index_tsv=index, words=["kick"])
    check("Kick House 01.wav" in result["output"], f"index_samples + find_samples: {result['output'][:90]}")


async def test_denoise(bridge, folder, status):
    for model in ("deepfilternet3", "deepfilternet2", "denseunet"):
        if model not in status["ready"].get("denoise_voice", []):
            print(f"salto  denoise_voice {model}: falta en este equipo")
            continue
        output = folder / f"{model}.wav"
        result = await bridge.call("denoise_voice", source=folder / "noise.wav", output_wav=output, model=model, end=4)
        samples = read_wav_24(output)
        seconds = len(samples) / 2 / SAMPLE_RATE
        # la primera mitad no cuenta: el modelo se está adaptando al ruido
        reduction = 20 * np.log10(samples[len(samples) // 2 :].std() / NOISE_LEVEL + 1e-9)
        passed = reduction < -15 and abs(seconds - 4) < 0.01
        check(passed, f"denoise_voice {model}: ruido blanco {reduction:+.1f} dB en {result['seconds']} s")


async def test_voice(bridge, folder, status):
    if "deepfilternet3" not in status["ready"].get("denoise_voice", []):
        print("salto  extract_voice: falta DeepFilterNet3 en este equipo")
        return
    source, output = folder / "noise.wav", folder / "lead.wav"
    result = await bridge.call("extract_voice", source=source, output_wav=output, isolated=True, end=4)
    seconds = len(read_wav_24(output)) / 2 / SAMPLE_RATE
    passed = result["files"] == [str(output)] and abs(seconds - 4) < 0.01
    check(passed, f"extract_voice con una voz ya separada: {seconds:.2f} s en {result['seconds']} s")
    wrong = folder / "wrong.wav"
    await bridge.check_error("extract_voice", ["strict, soft or off"], source=source, output_wav=wrong, centre="left")


async def test_long_job(bridge, folder, status):
    """Mientras un trabajo largo está en marcha no se admite otro, y se puede cancelar."""
    if "basic" not in status["ready"].get("extend_highs", []):
        print("salto  trabajo largo: falta el modelo AudioSR en este equipo")
        return
    output = folder / "highs.wav"
    long_call = asyncio.create_task(
        bridge.call("extend_highs", source=folder / "noise.wav", output_wav=output, steps=200, cutoff_hz=6000)
    )
    await asyncio.sleep(3)
    tone = [str(folder / "tone.wav")]
    message = await bridge.error("analyze_mix", files=tone)
    check("still running" in message, f"analyze_mix con otro trabajo en marcha: {message[:100]}")
    number = int(message.split("job ")[1].split()[0])
    result = await bridge.call("mastering_job", job=number, cancel=True)
    passed = result["state"] == "cancelled" and not output.exists()
    check(passed, f"mastering_job cancela un trabajo largo a los {result['seconds']} s")
    result = await long_call
    check(result["state"] == "cancelled", "la llamada que esperaba también recibe la cancelación")
    result = await bridge.call("analyze_mix", files=tone)
    check(result["state"] == "done", "tras cancelar se puede lanzar otro")


async def test_complete_computer(folder):
    async def run(bridge):
        available = {tool.name for tool in (await bridge.session.list_tools()).tools}
        check(set(MASTERING) <= available, f"las {len(MASTERING)} tools de mastering están")
        status = await bridge.call("mastering_status")
        passed = status["available"] and "analyze_mix" in status["ready"]
        check(passed, f"mastering_status: listas {list(status['ready'])}, sin algo {status['not_ready']}")
        await test_analysis(bridge, folder, status)
        await test_master(bridge, folder, status)
        await test_composition(bridge, folder)
        await test_samples(bridge, folder)
        await test_denoise(bridge, folder, status)
        await test_voice(bridge, folder, status)
        await test_long_job(bridge, folder, status)

    await Bridge.run({}, run)


# ---------- equipos a los que les falta algo ----------


def _make_fake_audacity(folder):
    """Carpeta que parece un Audacity con un solo modelo, deepfilternet3."""
    model = folder / "openvino-models" / "deepfilternet3"
    model.mkdir(parents=True)
    for part in ("enc", "erb_dec", "df_dec"):
        for extension in ("xml", "bin"):
            (model / f"{part}.{extension}").write_bytes(b"x")
    (folder / "openvino_c.dll").write_bytes(b"x")


async def test_incomplete_computers(folder):
    """El error dice qué falta y cómo conseguirlo."""
    tone = [str(folder / "tone.wav")]
    voice = {"source": folder / "tone.wav", "output_wav": folder / "no.wav"}

    async def without_folder(bridge):
        status = await bridge.call("mastering_status")
        passed = status["available"] is False and "KONI_MASTERING" in status["problem"]
        check(passed, f"sin la carpeta mastering: {status['problem'][:90]}")
        await bridge.check_error("analyze_mix", ["not on this computer", "github.com"], files=tone)

    async def without_packages(bridge):
        expected = ["numpy is not installed", "scipy is not installed", "pip install"]
        await bridge.check_error("analyze_mix", expected, files=tone)

    async def without_audacity(bridge):
        status = await bridge.call("mastering_status")
        passed = "denoise_voice" not in status["ready"] and "analyze_mix" in status["ready"]
        check(passed, f"sin Audacity: {status['missing']['audacity']['problem'][:100]}")
        await bridge.check_error("denoise_voice", ["Audacity", "To fix it"], **voice)

    async def without_model(bridge):
        expected = ["enc.xml", "mastering setup --models deepfilternet2", "deepfilternet3"]
        await bridge.check_error("denoise_voice", expected, **voice, model="deepfilternet2")

    empty_python = folder / "empty_venv"
    venv.create(empty_python, with_pip=False)
    python = empty_python / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    cases = [
        Bridge.run({"KONI_MASTERING": str(folder)}, without_folder),
        Bridge.run({"KONI_MASTERING_PYTHON": str(python)}, without_packages),
    ]
    if os.name == "nt":
        fake_audacity, nothing = folder / "fake_audacity", str(folder / "nothing")
        _make_fake_audacity(fake_audacity)
        cases.append(Bridge.run({"AUDACITY_DIR": nothing}, without_audacity))
        cases.append(Bridge.run({"AUDACITY_DIR": str(fake_audacity), "KONI_MODELS": nothing}, without_model))
    await asyncio.gather(*cases)


async def run_all():
    with tempfile.TemporaryDirectory(prefix="koni_mastering_") as name:
        folder = Path(name)
        write_test_signals(folder)
        await test_complete_computer(folder)
        await test_incomplete_computers(folder)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    started = time.perf_counter()
    asyncio.run(run_all())
    print(f"{sum(results)}/{len(results)} comprobaciones en {time.perf_counter() - started:.0f} s")
    sys.exit(0 if results and all(results) else 1)


if __name__ == "__main__":
    main()

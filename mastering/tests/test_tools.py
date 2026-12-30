# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Prueba de voice (sin sus modelos), slice, mix, score, album, chain por etapas y setup con señales sintéticas de resultado conocido.
#
# Sin red: la descarga de modelos se prueba con un fichero local. Las etapas se saltan, y se dice, si no hay KoniBench.
# Los modelos de IA y los avisos de componentes que faltan se prueban en Agent/KoniSynth-mcp/test_mastering.py.
#
# Uso: python mastering/tests/test_tools.py   (unos 20 s)
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import wave
import zipfile
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path[0] = str(ROOT)

from mastering.core import paths, setup  # noqa: E402
from mastering.core.audio import lufs, read, write  # noqa: E402
from mastering.create import mix, score  # noqa: E402
from mastering.create import slice as slice_tool  # noqa: E402
from mastering.process import voice  # noqa: E402

RATE = 48000  # Hz
results = []


# ---------- ayudas ----------


def check(passed, description):
    results.append(bool(passed))
    print(("ok    " if passed else "FALLO ") + description, flush=True)


def run_tool(*arguments, env=None):
    """Ejecuta una herramienta desde otra carpeta. Devuelve (código de salida, texto)."""
    command = [sys.executable, "-X", "utf8", str(ROOT / "mastering"), *map(str, arguments)]
    result = subprocess.run(
        command,
        capture_output=True,
        text=True,
        encoding="utf-8",
        stdin=subprocess.DEVNULL,
        cwd=tempfile.gettempdir(),
        env=env,
    )
    return result.returncode, result.stdout + result.stderr


def run_ok(*arguments):
    code, text = run_tool(*arguments)
    if code:
        raise RuntimeError(text[-1500:])
    return text


def tone(frequency, seconds, amplitude=0.25):
    time = np.arange(int(seconds * RATE)) / RATE
    signal = amplitude * np.sin(2 * np.pi * frequency * time)
    return np.repeat(signal[:, None], 2, axis=1)


def silence(seconds):
    return np.zeros((int(seconds * RATE), 2))


def main_frequency(audio, sample_rate=RATE):
    """Frecuencia (Hz) del máximo del espectro."""
    mono = audio.mean(1) * np.hanning(len(audio))
    return np.argmax(np.abs(np.fft.rfft(mono))) * sample_rate / len(mono)


def level_db(value, reference):
    return 20 * np.log10(value / reference)


def write_wav(path, audio):
    write(str(path), audio, RATE)


def write_json(path, content):
    path.write_text(json.dumps(content), encoding="utf-8")
    return path


def read_slices(folder):
    return json.loads((folder / "slices.json").read_text(encoding="utf-8"))["slices"]


# ---------- voice: centro y eco ----------


def test_keep_centre(folder):
    """La voz va en el centro (440 Hz) y el coro, solo en el canal izquierdo (1000 Hz)."""
    middle = slice(RATE, 2 * RATE)
    lead, one_side = tone(440, 3), tone(1000, 3) * [1, 0]
    centre = voice.keep_centre(lead + one_side, RATE)[middle, 0]
    spectrum = np.abs(np.fft.rfft(centre * np.hanning(RATE))) / (RATE / 4)
    kept, removed = level_db(spectrum[440], 0.25), level_db(spectrum[1000], 0.125)
    check(abs(kept) < 0.5 and removed < -25, f"voice: centro {kept:+.1f} dB, lado {removed:+.1f} dB")


def test_dereverb(folder):
    """Golpes de ruido con rebotes cada 60 ms: bajan los rebotes y el golpe se queda como estaba."""
    random = np.random.default_rng(3)
    dry = np.zeros(8 * RATE)
    for start in np.arange(0.2, 7, 0.7):
        first = int(start * RATE)
        dry[first : first + RATE // 10] = random.standard_normal(RATE // 10) * 0.1
    wet = dry.copy()
    bounce = int(0.06 * RATE)
    for first in range(bounce, len(wet), bounce):
        part = wet[first : first + bounce]
        part += 0.6 * wet[first - bounce : first - bounce + len(part)]
    clean = voice.dereverb(np.repeat(wet[:, None], 2, axis=1), RATE)[:, 0]
    is_hit = dry != 0
    tail = level_db(np.std(clean[~is_hit]), np.std(wet[~is_hit]))
    hit = level_db(np.std(clean[is_hit]), np.std(dry[is_hit]))
    check(tail < -6 and abs(hit) < 1, f"voice: cola {tail:+.1f} dB, sonido directo {hit:+.1f} dB")


# ---------- slice ----------


def test_slice_words(folder):
    words = [(0.0, 0.9, "una"), (1.0, 2.2, "palabra"), (2.4, 3.9, "larga"), (4.0, 5.0, "aquí")]
    whole = slice_tool.keep_words_whole([(0.0, 1.5), (1.7, 5.0)], words)
    check(whole == [(0.0, 5.0)], f"slice --words: une lo que parte una palabra {whole}")

    levels = np.ones(1000)
    levels[int(2.3 / slice_tool.ENVELOPE_HOP)] = 0.1
    pieces = slice_tool.split_between_words((0.0, 5.0), words, levels, 3.0)
    cuts = [start for start, _ in pieces[1:]]
    inside = [cut for cut in cuts for start, end, _ in words if start < cut < end]
    check(len(cuts) == 1 and abs(cuts[0] - 2.3) < 0.01 and not inside, f"slice --words --longest: corta en {cuts}")


def test_slice_phrases(folder):
    audio = silence(6)
    expected_starts = (0.5, 2.0, 4.0)
    for start in expected_starts:
        first = int(start * RATE)
        audio[first : first + int(0.8 * RATE)] = tone(440, 0.8)
    write_wav(folder / "voice.wav", audio)
    run_ok("slice", folder / "voice.wav", folder / "phrases")
    limits = [(item["start"], item["end"]) for item in read_slices(folder / "phrases")]
    passed = len(limits) == 3
    for (start, end), expected in zip(limits, expected_starts):
        passed = passed and abs(start - expected) < 0.04 and abs(end - expected - 0.8) < 0.09
    check(passed, f"slice por frases: {limits}")


def test_slice_hits(folder):
    noise = np.random.default_rng(1).standard_normal(4800)
    hit = (noise * np.exp(-np.arange(4800) / 600) * 0.3)[:, None]
    audio = silence(2)
    for i in range(4):
        first = int((0.1 + i * 0.45) * RATE)
        audio[first : first + len(hit)] += hit
    write_wav(folder / "kit.wav", audio)
    run_ok("slice", folder / "kit.wav", folder / "hits", "--mode", "hits")
    starts = [item["start"] for item in read_slices(folder / "hits")]
    passed = len(starts) == 4 and all(abs(start - 0.1 - i * 0.45) < 0.02 for i, start in enumerate(starts))
    check(passed, f"slice por golpes: {starts}")
    code, _ = run_tool("slice", folder / "kit.wav", folder / "hits", "--mode", "hits")
    check(code == 1, "slice no sobrescribe")


def test_slice_tempo(folder):
    if not paths.ffmpeg():
        print("salto  slice con cambio de tempo: falta ffmpeg")
        return
    write_wav(folder / "tone.wav", tone(440, 4))
    source, output = folder / "tone.wav", folder / "stretched"
    run_ok("slice", source, output, "--at", "a:2-2.8", "--exact", "--from-bpm", 100, "--bpm", 125)
    audio, _ = read(str(output / "a.wav"))
    seconds, frequency = len(audio) / RATE, main_frequency(audio)
    passed = abs(seconds - 0.64) < 0.03 and abs(frequency - 440) < 3
    check(passed, f"slice de 100 a 125 BPM: 0,80 s -> {seconds:.3f} s, {frequency:.0f} Hz")


# ---------- mix ----------


def test_mix(folder):
    write_wav(folder / "click.wav", np.full((480, 2), 0.5))
    write_wav(folder / "pad.wav", np.full((RATE * 3, 2), 0.1))
    click = {"name": "click", "file": "click.wav", "beats": [0, 1], "every": 2, "times": 2, "gain": -6, "pan": 1}
    pad = {"name": "pad", "file": "pad.wav", "at": [0], "duck": {"by": "click", "db": 6}}
    audio, summary = mix.mix({"bpm": 120, "tracks": [click, pad]}, str(folder))

    starts = [int(beat * 0.5 * RATE) for beat in range(4)]
    # el pad es igual en los dos canales: la diferencia es solo el clic, que va a la derecha
    clicks = np.array([audio[start + 100, 1] - audio[start + 100, 0] for start in starts])
    times_played = summary[0][1]
    passed = times_played == 4 and np.allclose(clicks, 0.5 * 10 ** (-6 / 20), atol=2e-3)
    check(passed, f"mix: 4 golpes en 0, 0,5, 1 y 1,5 s a -6 dB, solo a la derecha: {np.round(clicks, 4)}")
    reduction = level_db(audio[starts[3] + int(0.003 * RATE), 0], 0.1)
    check(abs(reduction + 6) < 0.4, f"mix: duck {reduction:.1f} dB a los 3 ms")


def test_mix_command(folder):
    write_wav(folder / "click.wav", np.full((480, 2), 0.5))
    loud = write_json(folder / "loud.json", {"tracks": [{"file": "click.wav", "at": [0], "gain": 12}]})
    run_ok("mix", loud, folder / "loud.wav")
    peak = np.abs(read(str(folder / "loud.wav"))[0]).max()
    check(abs(level_db(peak, 1) + 1) < 0.01, f"mix baja entera en vez de recortar: pico {level_db(peak, 1):.2f} dBFS")
    wrong = write_json(folder / "wrong.json", {"tracks": [{"file": "click.wav", "at": [0], "volume": 1}]})
    code, text = run_tool("mix", wrong, folder / "wrong.wav")
    check(code == 1 and "volume" in text, "mix rechaza campos desconocidos")


# ---------- score ----------


def test_score(folder):
    notes, beats = score.parse("E2:1 -:.5 G2:.5 C4+E4:2 | A2:4 |")
    expected = [(0, 40, 1), (1.5, 43, 0.5), (2, 60, 2), (2, 64, 2), (4, 45, 4)]
    check(notes == expected and beats == 8, "score: notación")

    lead = {"name": "a", "lines": [{"bar": 2, "notes": "C4:4 |", "repeat": 2}]}
    kick = {"name": "k", "drums": True, "lines": [{"bar": 1, "notes": "C2:1"}]}
    midi = score.smf({"bpm": 122, "tracks": [lead, kick]})
    tempo = round(60e6 / 122).to_bytes(3, "big")
    passed = midi.startswith(b"MThd") and midi.count(b"MTrk") == 3 and tempo in midi
    passed = passed and bytes([0x90, 60, 90]) in midi and bytes([0x99, 36, 90]) in midi
    check(passed, "score: SMF con tempo, dos pistas y batería en el canal 10")

    clashing = {"name": "x", "preset": "Init", "lines": [{"bar": 1, "notes": "C4:1 D4:1 F4:2 |"}]}
    plan = write_json(folder / "s.json", {"bpm": 120, "chords": [[1, "C3+E3+G3"]], "tracks": [clashing]})
    text = run_ok("score", plan, folder / "s.mid")
    passed = "compás 1 (MIDI 65)" in text and '"preset": "Init"' in text
    check(passed, "score avisa de la nota larga que choca con el acorde")

    short_bar = {"name": "x", "lines": [{"bar": 1, "notes": "C4:3 |"}]}
    plan = write_json(folder / "r.json", {"bpm": 120, "tracks": [short_bar]})
    code, text = run_tool("score", plan, folder / "r.mid")
    check(code == 1 and "compás 1" in text, "score señala el compás que no cuadra")


# ---------- album ----------


def _read_cue_starts(cue):
    """Entradas del .cue en bloques de 1/75 s."""
    times = re.findall(r"INDEX 01 (\d\d):(\d\d):(\d\d)", cue)
    return [int(minutes) * 4500 + int(seconds) * 75 + int(frames) for minutes, seconds, frames in times]


def _read_cd(path):
    with wave.open(str(path)) as wav:
        sample_format = (wav.getframerate(), wav.getsampwidth())
        samples = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2)
    return samples / 32768, sample_format


def test_album(folder):
    # tres temas que se oyen 5, 6 y 5 s y acaban con 2 s de silencio
    for name, frequency, seconds in (("a", 300, 5), ("b", 500, 6), ("c", 700, 5)):
        write_wav(folder / f"{name}.wav", np.concatenate([tone(frequency, seconds), silence(2)]))
    tracks = [
        {"file": "a.wav", "title": "Uno"},
        {"file": "b.wav", "title": "Dós", "gap": -1},
        {"file": "c.wav", "title": "Tres", "gain": -3},
    ]
    content = {"title": "Disc: 1", "artist": 'A "x"', "year": 2026, "genre": "Electronic", "tracks": tracks}
    plan = write_json(folder / "disc.json", content)
    disc = folder / "disc"
    run_ok("album", plan, disc, "--singles")

    cue = (disc / "CD/Disc- 1.cue").read_bytes().decode("cp1252")
    starts = _read_cue_starts(cue)
    seconds = [round(start / 75, 2) for start in starts]
    passed = np.allclose(seconds, [0, 4, 12], atol=0.15)
    check(passed, f"album: entradas del .cue {seconds} s (esperado 0, 4, 12)")

    album = [read(str(path))[0] for path in sorted((disc / "Album").glob("*.wav"))]
    cd, sample_format = _read_cd(disc / "CD/Disc- 1.wav")
    passed = all(len(audio) % 640 == 0 for audio in album) and len(album[0]) == starts[1] * 640
    passed = passed and sum(map(len, album)) * 147 // 160 == len(cd) and sample_format == (44100, 2)
    check(passed, f"album: pistas y CD con la misma duración, en bloques de 1/75 s ({len(cd) / 44100:.2f} s)")

    first = starts[2] * 588 + 4410  # 0,1 s después de la entrada
    third = cd[first : first + 44100]
    frequency, level = main_frequency(third, 44100), level_db(np.abs(third).max(), 0.25)
    passed = abs(frequency - 700) < 2 and abs(level + 3) < 0.3
    check(passed, f"album: en la entrada 3 del CD suena el tercer tema ({frequency:.0f} Hz, {level:+.1f} dB)")

    has_tags = b"INAM" in (disc / "Album/02 - Dós.wav").read_bytes()
    passed = "PERFORMER \"A 'x'\"" in cue and 'TITLE "Dós"' in cue and has_tags
    check(passed, "album: títulos en el .cue y en los WAV")

    single_seconds = len(read(str(disc / "Singles/Uno.wav"))[0]) / RATE
    check(abs(single_seconds - 5.8) < 0.2, f"album: single recortado al final que se oye ({single_seconds:.1f} s de 7)")
    code, _ = run_tool("album", plan, disc)
    check(code == 1, "album no escribe en una carpeta con cosas")


# ---------- chain ----------


def test_chain(folder):
    if not paths.konibench() or not paths.vst3():
        print("salto  chain por etapas: falta KoniBench o el VST3")
        return

    def level_at(audio, frequency):
        middle = audio[RATE : 3 * RATE].mean(1) * np.hanning(2 * RATE)
        return np.abs(np.fft.rfft(middle))[frequency * 2]  # 2 s de audio: medio hercio por punto

    source = tone(15, 4, 0.3) + tone(1000, 4, 0.1)
    write_wav(folder / "in.wav", source)
    low_cut = ("--stage", "eqLowCut=30,eqLowCutSlope=2")
    compressor = ("--stage", "compThreshold=-40,compRatio=4")
    text = run_ok("chain", folder / "in.wav", folder / "out.wav", "--target", -20, *low_cut, *compressor)
    output, _ = read(str(folder / "out.wav"))
    before = level_db(level_at(source, 15), level_at(source, 1000))
    after = level_db(level_at(output, 15), level_at(output, 1000))
    passed = after - before < -30 and text.count("etapa") == 2 and abs(lufs(output, RATE) + 20) < 0.3
    check(passed, f"chain: el corte bajo a 30 Hz deja 15 Hz {after - before:.0f} dB respecto a 1 kHz, a -20 LUFS")

    code, text = run_tool("chain", folder / "in.wav", folder / "no.wav", "--stage", "eqNoExiste=1")
    passed = code == 1 and "eqNoExiste" in text and not (folder / "no.wav").exists()
    check(passed, "chain rechaza un parámetro que no existe")


# ---------- setup ----------


def test_setup(folder):
    archive = folder / "model.zip"
    with zipfile.ZipFile(archive, "w") as content:
        content.writestr("sub/a.bin", "hola")
    data = archive.read_bytes()
    models = folder / "models"
    item = {
        "url": archive.as_uri(),
        "sha256": hashlib.sha256(data).hexdigest(),
        "bytes": len(data),
        "extract_to": "good",
    }
    setup.fetch(item, str(models))
    passed = (models / "good/sub/a.bin").read_text() == "hola" and not list(models.glob("*.part"))
    check(passed, "setup: descarga, comprueba y descomprime")

    try:
        setup.fetch({**item, "sha256": "0" * 64, "extract_to": "bad"}, str(models))
        message = ""
    except RuntimeError as error:
        message = str(error)
    passed = "checksum" in message and not (models / "bad").exists() and not list(models.glob("*.part"))
    check(passed, "setup: con la suma mal, descarta la descarga")

    empty_computer = {**os.environ, "KONI_MODELS": str(folder / "none"), "AUDACITY_DIR": str(folder)}
    code, text = run_tool("setup", "--no-packages", "--models", "denseunet", env=empty_computer)
    passed = code == 1 and "Nothing was done" in text and "Apache-2.0" in text and not (folder / "none").exists()
    check(passed, "setup: sin confirmación enseña el plan y no hace nada")


TESTS = (
    test_keep_centre,
    test_dereverb,
    test_slice_words,
    test_slice_phrases,
    test_slice_hits,
    test_slice_tempo,
    test_mix,
    test_mix_command,
    test_score,
    test_album,
    test_chain,
    test_setup,
)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    for test in TESTS:
        with tempfile.TemporaryDirectory(prefix="koni_tools_") as folder:
            try:
                test(Path(folder))
            except Exception as error:
                check(False, f"{test.__name__}: {type(error).__name__}: {error}")
    print(f"{sum(results)}/{len(results)} comprobaciones")
    sys.exit(0 if results and all(results) else 1)


if __name__ == "__main__":
    main()

# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Prueba de extremo a extremo de KoniSynth-mcp: cliente MCP (stdio) -> konisynth_mcp.py -> KoniSynth standalone.

Arranca el standalone con Agent control activado (copia y restaura config.settings y KoniSynth.settings, con
comparación byte a byte), llama a cada herramienta y comprueba los resultados.
Uso: .venv\\Scripts\\python test_e2e.py
"""
import asyncio, filecmp, glob, json, os, re, shutil, struct, subprocess, sys, tempfile, time
from pathlib import Path

from mcp.client.session import ClientSession
from mcp.client.stdio import StdioServerParameters, stdio_client

HERE = Path(__file__).resolve().parent
APP = HERE.parents[1] / "build" / "KoniSynth_artefacts" / "Release" / "Standalone" / "KoniSynth.exe"
K = Path(os.environ["APPDATA"]) / "KoniSynth"
CFG, SET, AGENT = K / "config.settings", K / "KoniSynth.settings", K / "agent"
results = []
MASTERING = ["mastering_status", "mastering_job", "analyze_mix", "build_reference_curve", "master_mix", "separate_stems", "extract_voice", "extend_highs", "denoise_voice",
             "transcribe_lyrics", "sketch_music", "index_samples", "find_samples", "melody_stats", "slice_samples", "mix_tracks",
             "write_midi", "build_album"]  # se prueban en test_mastering.py


def check(ok, what):
    results.append(bool(ok))
    print(("ok    " if ok else "FALLO ") + what)


def payload(r):
    """Contenido de un CallToolResult: structured si lo hay, si no el JSON del primer texto."""
    assert not r.is_error, r.content[0].text
    if getattr(r, "structured_content", None) is not None:
        sc = r.structured_content
        return sc.get("result", sc) if isinstance(sc, dict) and set(sc) == {"result"} else sc
    return json.loads(r.content[0].text)


def write_midi(path):
    """MIDI de una pista: C4 y E4 de una negra cada una a 120 BPM."""
    ev = b"".join(bytes(e) for e in ([0, 0x90, 60, 100], [0x83, 0x60, 0x80, 60, 0], [0, 0x90, 64, 100], [0x83, 0x60, 0x80, 64, 0], [0, 0xFF, 0x2F, 0]))
    Path(path).write_bytes(b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(ev)) + ev)


async def render(s, folder):
    """render_stems / render_status: un WAV por pista y la mezcla, y negativa a escribir encima."""
    mid, out = Path(folder) / "song.mid", Path(folder) / "out"
    write_midi(mid)
    ask = {"mid": str(mid), "output_folder": str(out), "tracks": [{"track": 0, "preset": "Init"}], "mix": True}
    r = payload(await s.call_tool("render_stems", ask))
    st = payload(await s.call_tool("render_status", {"wait": 40}))
    ok = not st["running"] and st["result"]["ok"] and all(Path(f).stat().st_size > 100000 for f in r["files"])
    check(ok and len(r["files"]) == 2, "render_stems: %s" % st)
    again = await s.call_tool("render_stems", ask)
    check(again.is_error and "already has renders" in again.content[0].text, "render_stems no sobrescribe: %s" % again.content[0].text[:80])
    bad = await s.call_tool("render_stems", {**ask, "output_folder": str(out) + "2", "tracks": [{"track": 7}]})
    check(bad.is_error and "track 7" in bad.content[0].text, "render_stems con pista inexistente: %s" % bad.content[0].text[:80])


async def run():
    params = StdioServerParameters(command=sys.executable, args=[str(HERE / "konisynth_mcp.py")])
    async with stdio_client(params) as (read, write):
        async with ClientSession(read, write) as s:
            init = await s.initialize()
            check(init.server_info.name == "KoniSynth-mcp", "initialize: %s %s" % (init.server_info.name, init.server_info.version))
            tools = sorted(t.name for t in (await s.list_tools()).tools)
            check(tools == sorted(["list_instances", "status", "describe_parameters", "get_parameters", "set_parameters",
                                   "list_presets", "load_preset", "save_preset", "play_notes", "stop_notes", "panic", "audition", "listen", "compare", "generate", "use_candidate", "mutate",
                                   "request_control", "control_status", "release_control", "record", "stop_record",
                                   "render_stems", "render_status", "render_cancel", *MASTERING]), "herramientas: %s" % tools)
            t0 = time.perf_counter()
            st = payload(await s.call_tool("status", {}))
            check(st.get("product") == "KoniSynth", "status: %s (%.1f ms ida y vuelta MCP+TCP)" % (st, (time.perf_counter() - t0) * 1000))
            inst = payload(await s.call_tool("list_instances", {}))
            check(len(inst) == 1 and inst[0]["alive"], "list_instances: %s" % inst)
            groups = payload(await s.call_tool("describe_parameters", {}))
            check(groups["total"] >= 680 and "fm" in groups["groups"], "describe sin match: %d parámetros, %d grupos" % (groups["total"], len(groups["groups"])))
            cut = payload(await s.call_tool("describe_parameters", {"match": "cutoff"}))
            check(any(p["id"] == "cutoff" and p.get("help") for p in cut), "describe match=cutoff: %s" % [p["id"] for p in cut])
            res = payload(await s.call_tool("set_parameters", {"values": {"cutoff": "1.2 kHz", "resonance": 0.55, "filterMode": "BP 12"}}))
            check({k: v["text"] for k, v in res.items()} == {"cutoff": "1.20 kHz", "resonance": "55 %", "filterMode": "BP 12"}
                  and abs(res["cutoff"]["value"] - 1200) < 0.01 and res["cutoff"]["unit"] == "Hz", "set_parameters: %s" % res)
            got = payload(await s.call_tool("get_parameters", {"ids": ["cutoff", "resonance"]}))
            check(got["cutoff"]["text"] == "1.20 kHz" and got["resonance"]["value"] == res["resonance"]["value"], "get_parameters: %s" % got)
            bad = await s.call_tool("set_parameters", {"values": {"noExiste": 1}})
            check(bad.is_error and "noExiste" in bad.content[0].text, "set con id inexistente -> error visible para el agente: %s" % bad.content[0].text[:80])
            pads = payload(await s.call_tool("list_presets", {"category": "Pad"}))
            check(len(pads) > 3, "list_presets category=Pad: %d (%s...)" % (len(pads), [p["name"] for p in pads[:3]]))
            ld = payload(await s.call_tool("load_preset", {"name": pads[0]["name"]}))
            check(ld["preset"] == pads[0]["name"], "load_preset: %s" % ld)
            name = "MCP Test %d" % int(time.time())
            sv = payload(await s.call_tool("save_preset", {"name": name, "category": "woodwind", "play_hint": "Hold C3-C5 chords",
                                                           "play_low": 48, "play_high": 72}))
            check(sv["preset"] == name, "save_preset: %s" % sv)
            user = Path(os.environ["APPDATA"]) / "KoniSynth" / "Presets"
            files = list(user.glob(name + "*.xml"))
            check(len(files) == 1, "fichero del preset de usuario: %s" % [f.name for f in files])
            head = files[0].read_text(encoding="utf-8")[:400] if files else ""
            check('presetCategory="Woodwind"' in head and 'playHint="Hold C3-C5 chords"' in head and 'playLow="48"' in head
                  and 'playHigh="72"' in head, "save_preset escribe categoría normalizada, indicación y rango")
            listed = [p for p in payload(await s.call_tool("list_presets", {"match": name})) if not p["factory"]]
            check(listed and listed[0]["category"] == "Woodwind" and listed[0].get("playHint") == "Hold C3-C5 chords"
                  and listed[0].get("playLow") == 48, "list_presets lo ve sin reiniciar: %s" % listed)
            dup = await s.call_tool("save_preset", {"name": name, "category": "Pad"})
            check(dup.is_error and "already exists" in dup.content[0].text, "save_preset con nombre existente -> error: %s" % dup.content[0].text[:80])
            badcat = await s.call_tool("save_preset", {"name": name + " B", "category": "Secuencias"})
            check(badcat.is_error and "unknown category" in badcat.content[0].text, "categoría desconocida -> error: %s" % badcat.content[0].text[:60])
            badrng = await s.call_tool("save_preset", {"name": name + " B", "category": "Pad", "play_low": 80, "play_high": 60})
            check(badrng.is_error and not list(user.glob(name + " B*.xml")), "rango invertido -> error, sin fichero: %s" % badrng.content[0].text[:60])
            for f in files:
                f.unlink()  # la prueba no deja presets
            check(payload(await s.call_tool("panic", {})) is True, "panic")
            with tempfile.TemporaryDirectory(prefix="koni_e2e_") as folder:
                await render(s, folder)
            for eng, pid in (("Minimoog Model D", "mm"), ("Drum Machine", ("d", "cr78")), ("DDSP Neural Network", "ddsp"), ("Aelita", "ae"),
                             ("Alisa", "al")):
                await s.call_tool("set_parameters", {"values": {"engine": eng}})
                ch = payload(await s.call_tool("mutate", {"amount": 0.6, "seed": 7, "include_fx": False}))["changed"]
                check(ch and all(k.startswith(pid) for k in ch), "mutate con %s: %d parámetros del motor (%s...)" % (eng, len(ch), list(ch)[:4]))
            # Los presets de fábrica no llevan sample: con la fuente Sample al 100 % y los osciladores y la wavetable a 0 no suena nada
            for preset, expect in (("Init", False), ("Monolith Cluster", False)):
                payload(await s.call_tool("load_preset", {"name": preset}))
                payload(await s.call_tool("set_parameters", {"values": {"sampleLevel": 1.0, "osc1Level": 0.0, "osc2Level": 0.0, "subLevel": 0.0, "wtLevel": 0.0}}))
                au = payload(await s.call_tool("audition", {"notes": "C3", "duration": 1.0, "tail": 0.2}))
                pk = au.get("peak_dbfs", -999)
                check((pk > -40.0) == expect, "%s + Sample 100 %%, osciladores 0 %%: pico %.1f dBFS (%s)" % (preset, pk, "suena" if expect else "silencio"))


def live(run, results):
    """Ejecuta run() con el standalone abierto y Agent control encendido. Los ajustes del usuario se copian y se restauran."""
    if os.name == "nt" and b"KoniSynth.exe" in subprocess.run(["tasklist", "/FI", "IMAGENAME eq KoniSynth.exe"], capture_output=True).stdout:
        sys.exit("KoniSynth está abierto: ciérralo antes (la prueba cambia sus ajustes y los restaura)")
    folder = tempfile.mkdtemp(prefix="koni_live_")
    bak = {f: Path(folder) / f.name for f in (CFG, SET)}
    for f, b in bak.items():
        shutil.copy2(f, b)
    p = None
    try:
        for a in glob.glob(str(AGENT / "*.json")):
            os.remove(a)
        on = '<VALUE name="agentControl" val="1"/>'
        text, n = re.subn(r'<VALUE name="agentControl" val="[^"]*"/>', on, CFG.read_text(encoding="utf-8"))
        CFG.write_text(text if n else text.replace("</PROPERTIES>", f"  {on}\n</PROPERTIES>"), encoding="utf-8")
        p = subprocess.Popen([str(APP)])
        time.sleep(5)
        asyncio.run(run())
    finally:
        if p is not None:
            p.kill(); p.wait()
        for f, b in bak.items():
            shutil.copy2(b, f)
        for a in glob.glob(str(AGENT / "*.json")):
            os.remove(a)
        same = all(filecmp.cmp(b, f, shallow=False) for f, b in bak.items())
        print("config y settings restaurados, idénticos:", same)
        if same:
            shutil.rmtree(folder)
        print("%d/%d comprobaciones" % (sum(results), len(results)))
    sys.exit(0 if results and all(results) else 1)


if __name__ == "__main__":
    live(run, results)

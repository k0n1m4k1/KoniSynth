// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// KoniBench: carga el KoniSynth.vst3 compilado y mide el coste de processBlock sin tarjeta de audio.
// Uso: KoniBench <ruta a KoniSynth.vst3>
// Salida por escenario: factor de tiempo real (audio procesado / tiempo de CPU), % de un núcleo y peor bloque
// frente a la duración del bloque (256 muestras a 48 kHz = 5,33 ms).
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <vector>
#include "../Source/Import/Dx7Syx.h" // syx: prueba del lector de SysEx del DX7 (sin el plugin)
using APVTS = juce::AudioProcessorValueTreeState;
#include "../Source/Params/UndoHistory.h" // undotest: prueba unitaria del historial (sin el plugin)
#include <bitset>
#include "../Source/Transport/SessionTransport.h" // transporttest: REC / PLAY / MIDI (sin el plugin)
#include "../Source/Dsp/Tuning.h" // tuningtest: Scala y MTS-ESP (sin el plugin)
#include <complex>
#include "../Source/Dsp/VoiceSaturator.h" // sattest: media banda 2x de la saturación por voz
#include "../Source/Effects/Equalizer.h" // eqtest: suavizado de 20 ms independiente del tamaño de bloque
#include "../Source/Effects/Dynamics.h" // comptest: ratio estático y estabilidad del compresor (usa Eq)
#include "../Source/Engines/RhythmPatterns.h" // rhythmtest: ritmos de usuario en MIDI (sin el plugin)
#include "../Source/Engines/UserRhythms.h"
#include <functional>
#include "../Source/Agent/AgentScheduler.h" // schedtest: notas del agente con el reloj de audio (sin el plugin)
#include <array>
#include "../Source/Midi/MonoNoteFilter.h" // monotest: filtro Mono / Legato (sin el plugin)
#include "../Source/Engines/VL1Calculator.h" // calctest: calculadora del VL-1 (sin el plugin)
#include "../Source/Engines/VL1Recorder.h" // vl1rectest: melodía grabada del VL-1 (sin el plugin)
#include <thread>
#include "../Source/SimdUnison.h"
#include "../Source/Engines/DdspModel.h" // ddsptest: decodificador DDSP contra una referencia (sin el plugin)
#include "../Source/Engines/DdspConsonants.h"
#include "../Source/Engines/DdspLyrics.h" // lyricstest: la letra del DDSP (sin el plugin)
#include "../Source/Engines/DdspLyricsReader.h"
#include "../Source/Agent/AudioTap.h" // taptest: reloj de la captura del agente con lectores concurrentes (sin el plugin)
#include "../Source/Dsp/StepClock.h"
#include "../Source/Engines/PaiaSequencer.h" // paiatest: secuenciador de la PAiA 3750 (sin el plugin)
#include "DmxTest.h" // dmxtest: secuenciador de la Oberheim DMX (sin el plugin)
#include "LearnTest.h" // learntest: pads y teclado numérico en MIDI Learn (sin el plugin)
#include "SdsvTest.h" // sdsvtest: módulos del Simmons SDS-V (sin el plugin)
#include "AelitaTest.h" // aelitatest: motor de la Aelita (sin el plugin)
#include "AlisaTest.h"  // alisatest: motores de las Alisa 1377 y 1387 (sin el plugin)
#include "TouchpadTest.h" // touchpadtest: zonas y golpes del panel táctil (sin el plugin)
#include "TouchpadSlotsTest.h" // touchpadslotstest: eventos del panel táctil en Linux (sin el plugin)
#include "TouchHandsTest.h" // touchhandstest: dedos del panel táctil sobre el pad X/Y (sin el plugin)
#include "BassStationTest.h" // bassstationtest: motor del Bass Station Rack (sin el plugin)
static std::unique_ptr<juce::PropertiesFile> openConfig() { return nullptr; } // la pide Skin.h; skintest no lee ajustes
#include "../Source/UI/Skin.h" // skintest: las texturas se sueltan antes de descargar el plugin
#if JUCE_WINDOWS // sin windows.h: sus macros (near, far...) chocan con nombres de este fichero
extern "C" __declspec (dllimport) struct HINSTANCE__* __stdcall GetModuleHandleW (const wchar_t*);
#endif

namespace
{
constexpr double kSampleRate = 48000.0;

// ddsptest <carpeta de modelos> <referencia>: decodificador DDSP en sus tres rutas contra la salida de otra implementación.
// Referencia: por caso, int familia, int float16, y 200 tramas de 2 (f0 en Hz, dB) + 17 (estilo) + 146 (salida) float32
int ddspTest (const juce::File& folder, const juce::File& reference)
{
    juce::MemoryBlock data;
    if (! reference.loadFileAsData (data)) { std::printf ("ddsptest: no se puede leer la referencia\n"); return 1; }
    constexpr int frames = 200, record = 2 + Ddsp::kFirstStyle + Ddsp::kOut, floats = 2 + frames * record;
    const auto* f = static_cast<const float*> (data.getData());
    const auto cases = (int) (data.getSize() / sizeof (float)) / floats;
    Ddsp::Bank bank[2]; // float32 y float16
    for (const auto& file : folder.findChildFiles (juce::File::findFiles, true, "*.safetensors"))
        if (const auto e = Ddsp::Reader::load (file, bank[file.getFileName().contains ("fp16") ? 1 : 0]); e.isNotEmpty())
        { std::printf ("%s %s\n", file.getFileName().toRawUTF8(), e.toRawUTF8()); return 1; }
    bool have[5] = {};
    int skipped = 0; // casos de la referencia cuyo fichero (float32 o float16) no está en la carpeta
    for (int c = 0; c < cases; ++c) { int head[2]; std::memcpy (head, f + (size_t) c * (size_t) floats, sizeof (head)); have[juce::jlimit (0, 4, head[0])] |= bank[head[1] == 1 ? 1 : 0].get (head[0]) != nullptr; }
    bool ok = cases > 0;
    for (int i = 0; i < 5; ++i) if (! have[i]) { std::printf ("falta la familia %d\n", i); ok = false; } // con uno de los dos formatos basta
    const auto avx2 = juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3();
    for (int c = 0; c < cases; ++c, f += floats)
    {
        int head[2];
        std::memcpy (head, f, sizeof (head));
        const auto* m = bank[head[1] == 1 ? 1 : 0].get (head[0]);
        if (m == nullptr) { skipped++; continue; }
        for (int route = 0; route < 3; ++route) // Portable escalar, Portable AVX2, Native AVX2
        {
            if (route > 0 && ! avx2) continue;
            Ddsp::Decoder d;
            double worst = 0.0, sum = 0.0;
            const auto t0 = std::chrono::steady_clock::now();
            for (int t = 0; t < frames; ++t)
            {
                const auto* r = f + 2 + t * record;
                std::array<float, Ddsp::kStyle> s;
                const auto wide = Ddsp::widenStyle (std::vector<float> (r + 2, r + 2 + Ddsp::kFirstStyle));
                std::copy (wide.begin(), wide.end(), s.begin());
                float o[Ddsp::kOut];
                d.setStyle (*m, s, route > 0);
                if (route == 2) d.step<true> (*m, r[0], r[1], true, o); else d.step<false> (*m, r[0], r[1], route > 0, o);
                for (int k = 0; k < Ddsp::kOut; ++k)
                {
                    const auto e = std::abs ((double) o[k] - r[2 + Ddsp::kFirstStyle + k]);
                    worst = std::max (worst, e); sum += e * e;
                }
            }
            const auto us = std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count() / frames;
            const auto good = worst < 2.0e-3;
            ok = ok && good;
            std::printf ("%-10s %s %-15s error max. %.2e  RMS %.2e  %6.1f us/trama (con cambio de estilo)  %s\n", Ddsp::kFamilyIds[head[0]], head[1] == 1 ? "fp16" : "fp32",
                         route == 0 ? "Portable escalar" : route == 1 ? "Portable AVX2" : "Native AVX2", worst, std::sqrt (sum / (frames * Ddsp::kOut)), us, good ? "ok" : "FALLO");
        }
    }
    for (const auto& b : bank)
        for (const auto& fam : b.family)
            if (fam != nullptr)
                std::printf ("%s: %d registros, reparto desde la octava %d, %.0f %% dentro de lo entrenado\n", Ddsp::kFamilyIds[fam->index], (int) fam->regs.size(), fam->autoOctave, 100.0 * fam->autoFit);
    // Funciones Portable contra la biblioteca del sistema
    double ee = 0, le = 0, se = 0;
    for (int k = 0; k <= 200000; ++k)
    {
        const auto x = -40.0 + 80.0 * k / 200000.0, y = std::pow (10.0, -9.0 + 18.0 * k / 200000.0);
        ee = std::max (ee, std::abs (Ddsp::Math::expP (x) / std::exp (x) - 1.0));
        le = std::max (le, std::abs (Ddsp::Math::logP (y) - std::log (y)));
        double s, co, s2, c2; Ddsp::Math::sinCos<false> (x, s, co); Ddsp::Math::sinCos<true> (x, s2, c2);
        se = std::max ({ se, std::abs (s - s2), std::abs (co - c2) });
    }
    ok = ok && ee < 1.0e-10 && le < 1.0e-11 && se < 1.0e-11;
    std::printf ("Portable: exp %.1e (relativo), log %.1e, seno y coseno %.1e  %s\n", ee, le, se, ok ? "ok" : "FALLO");
    return ok ? 0 : 1;
}
constexpr int kBlockSize = 256;
constexpr double kSeconds = 10.0;

juce::AudioProcessorParameter* find (juce::AudioPluginInstance& p, const juce::String& name)
{
    for (auto* param : p.getParameters())
        if (param->getName (64) == name)
            return param;
    std::printf ("  [aviso] parámetro no encontrado: %s\n", name.toRawUTF8());
    return nullptr;
}

// Un valor del escenario: normalizado 0..1 o, con text, como texto del parámetro (las opciones de un desplegable por su
// nombre: un índice normalizado cambia de significado al añadir opciones; con "/9" los escenarios de motores medían otro
// motor desde que hay 17)
struct Value
{
    const char* name;
    float normalised = 0.0f;
    const char* text = nullptr;
};

struct Scenario
{
    const char* name;
    std::vector<Value> values;
    int notes;
    int eventEvery = 0; // > 0: un pitch bend cada N muestras (eventos densos: cada uno parte el render de las voces)
};

void run (juce::AudioPluginInstance& plugin, const Scenario& s)
{
    // Restablece a valores por defecto y aplica el escenario. Un parámetro que no existe o un texto que no es una de sus
    // opciones invalidan la medida: se dice y no se mide. Los valores que quedan se escriben como texto (el motor efectivo)
    for (auto* param : plugin.getParameters())
        param->setValue (param->getDefaultValue());
    juce::String applied;
    for (const auto& v : s.values)
    {
        auto* param = find (plugin, v.name);
        if (param == nullptr)
        {
            std::printf ("%-34s  NO MEDIDO: no existe el parámetro %s\n", s.name, v.name);
            return;
        }
        param->setValue (v.text != nullptr ? param->getValueForText (v.text) : v.normalised);
        const auto now = param->getText (param->getValue(), 64);
        if (v.text != nullptr && now != juce::String (juce::CharPointer_UTF8 (v.text)))
        {
            std::printf ("%-34s  NO MEDIDO: %s = \"%s\" no es una opción (queda \"%s\")\n", s.name, v.name, v.text, now.toRawUTF8());
            return;
        }
        if (param->isDiscrete() || v.text != nullptr)
            applied << (applied.isEmpty() ? "" : ", ") << v.name << " = " << now;
    }
    if (applied.isNotEmpty())
        std::printf ("%-34s  [%s]\n", s.name, applied.toRawUTF8());

    plugin.prepareToPlay (kSampleRate, kBlockSize);
    juce::AudioBuffer<float> buffer (2, kBlockSize);
    juce::MidiBuffer midi;

    const auto numBlocks = (int) (kSeconds * kSampleRate / kBlockSize);
    double total = 0.0, worst = 0.0;
    int worstBlock = -1, over50 = 0; // peor bloque y bloques por encima del 50 % de su duración
    std::vector<double> times;

    for (int b = 0; b < numBlocks; ++b)
    {
        midi.clear();
        if (b == 0)
            for (int n = 0; n < s.notes; ++n)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48 + 3 * n, (juce::uint8) 100), 0);
        if (s.eventEvery > 0) // barrido lento de ±1/8 del rango, para que el valor cambie en cada evento
            for (int i = (b == 0 ? 1 : 0); i < kBlockSize; i += s.eventEvery)
                midi.addEvent (juce::MidiMessage::pitchWheel (1, 8192 + (int) (1024.0 * std::sin (0.001 * (b * kBlockSize + i)))), i);

        buffer.clear();
        const auto t0 = std::chrono::high_resolution_clock::now();
        plugin.processBlock (buffer, midi);
        const auto t1 = std::chrono::high_resolution_clock::now();

        const auto dt = std::chrono::duration<double> (t1 - t0).count();
        if (b > 10) // descarta los primeros bloques (caches frías, asignaciones de arranque)
        {
            total += dt;
            if (dt > worst) { worst = dt; worstBlock = b; }
            if (dt > 0.5 * kBlockSize / kSampleRate) ++over50;
            times.push_back (dt);
        }
    }

    plugin.releaseResources();
    std::sort (times.begin(), times.end());
    const auto p99 = times[(size_t) (0.99 * (double) (times.size() - 1))];
    const auto audio = (numBlocks - 11) * kBlockSize / kSampleRate;
    std::printf ("%-34s  x%6.1f  CPU %5.2f %%  p99 %5.3f ms  peor %5.3f ms (bloque %d)  >50 %%: %d bloques\n",
                 s.name, audio / total, 100.0 * total / audio, 1000.0 * p99, 1000.0 * worst, worstBlock, over50);
}
}

// Enseña el editor del plugin durante unos segundos, para capturar un panel con el estado dado sin abrir el standalone ni
// tocar sus ajustes. Es un componente suelto y no una ventana de JUCE porque estas toman el foco del teclado al aparecer
int showEditor (juce::AudioPluginInstance& plugin, double seconds)
{
    const std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
    if (editor == nullptr)
    {
        std::printf ("el plugin no ha creado su editor\n");
        return 1;
    }
    juce::Component window;
    window.setName ("KoniBench editor");
    window.addAndMakeVisible (*editor);
    window.setSize (editor->getWidth(), editor->getHeight());
    window.addToDesktop (0);
    window.setVisible (true);

    auto* messages = juce::MessageManager::getInstance();
    juce::Timer::callAfterDelay (juce::roundToInt (1000.0 * seconds), [messages] { messages->stopDispatchLoop(); });
    messages->runDispatchLoop();
    return 0;
}

// Entrada y salida principales. withSeparateOutputs: también las de la Drum Machine, como un DAW que abre todas
void enableBuses (juce::AudioPluginInstance& plugin, bool withSeparateOutputs)
{
    auto layout = plugin.getBusesLayout();
    for (auto& bus : layout.inputBuses)
        bus = juce::AudioChannelSet::stereo();
    for (int i = 0; i < layout.outputBuses.size(); ++i)
    {
        const auto isOpen = i == 0 || withSeparateOutputs;
        layout.outputBuses.set (i, isOpen ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled());
    }
    if (! plugin.setBusesLayout (layout))
        std::printf ("aviso: el plugin no admite esas salidas\n");
}

// Modo render: KoniBench <vst3> render <salida.wav> <segundos> [Nombre=texto ...] [nota:inicio:duración:velocidad[:canal] ...]
// Los valores se dan como texto del parámetro ("Engine=Drum Machine", "Drum Tempo=120"). Mono a 48 kHz, 24 bits.
int render (juce::AudioPluginInstance& plugin, int argc, char** argv)
{
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[3])));
    const auto seconds = juce::String (argv[4]).getDoubleValue();
    struct Note { int note; double start, length; int velocity, channel; };
    std::vector<Note> notes;
    // Eventos de expresión: pb:t:valor:canal (pitch bend -8192..8191), cc:t:num:valor:canal, cp:t:valor:canal (presión de canal),
    // pat:t:nota:valor:canal (aftertouch polifónico); t en segundos
    struct Event { double time; juce::MidiMessage message; };
    std::vector<Event> events;
    auto stereo = false; // --stereo: WAV de 2 canales (por defecto, solo el izquierdo, como siempre)
    auto allOutputs = false; // --outs: WAV con todas las salidas, la principal y las 12 separadas (26 canales)
    // --realtime: render en tiempo real (sin setNonRealtime): lo que el plugin prepara fuera del hilo de audio no se hace en
    // el render (sin bucle de mensajes, solo lo de prepareToPlay; p. ej. las fuentes de SNES / N64)
    auto realtime = false;
    auto rate = kSampleRate; // --rate=<Hz>: frecuencia de muestreo del render (por defecto 48 kHz)
    auto editorSeconds = 0.0; // --editor=<s>: después del render, enseña el editor ese tiempo (showEditor)
    // Propiedades del estado del plugin: --sample=<wav> (samplePath, el sample del panel Sample), --osc2-sample=<wav>
    // (osc2SamplePath, el de Osc 2 en modo Sample) y --prop=<nombre>=<valor>
    std::vector<std::pair<juce::String, juce::String>> props;
    juce::File dumpState; // --dump-state=<fichero>: estado del plugin (tras parámetros y propiedades) en el formato de filterState del standalone
    juce::File loadState; // --load-state=<fichero.xml>: estado de partida en XML (p. ej. un proyecto de una versión anterior), antes de las propiedades
    // --host-bpm=<BPM> [--host-ppq=<negra inicial>]: transporte de host reproduciendo desde el inicio del render (sin él, sin host)
    std::optional<double> hostBpm;
    double hostPpq = 0.0;
    juce::AudioBuffer<float> input; // --input=<wav>: entrada de audio del plugin (moduladora del vocoder, entrada externa del Polivoks, clave del compresor)
    for (int a = 5; a < argc; ++a)
    {
        const juce::String arg = juce::String::fromUTF8 (argv[a]);
        if (arg == "--stereo")
            stereo = true;
        else if (arg == "--outs")
            allOutputs = true;
        else if (arg == "--realtime")
            realtime = true;
        else if (arg.startsWith ("--editor="))
            editorSeconds = arg.fromFirstOccurrenceOf ("=", false, false).getDoubleValue();
        else if (arg.startsWith ("--rate="))
            rate = arg.fromFirstOccurrenceOf ("=", false, false).getDoubleValue();
        else if (arg.startsWith ("--sample=") || arg.startsWith ("--osc2-sample="))
        {
            // Ruta relativa a la carpeta actual
            const auto path = arg.fromFirstOccurrenceOf ("=", false, false);
            props.push_back ({ arg.startsWith ("--sample=") ? "samplePath" : "osc2SamplePath",
                               juce::File::getCurrentWorkingDirectory().getChildFile (path).getFullPathName() });
        }
        else if (arg.startsWith ("--host-bpm="))
            hostBpm = arg.fromFirstOccurrenceOf ("=", false, false).getDoubleValue();
        else if (arg.startsWith ("--host-ppq="))
            hostPpq = arg.fromFirstOccurrenceOf ("=", false, false).getDoubleValue();
        else if (arg.startsWith ("--input="))
        {
            // Debe tener la frecuencia de --rate (dado antes) o la de por defecto: no se remuestrea
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (arg.fromFirstOccurrenceOf ("=", false, false));
            const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
            if (reader == nullptr || ! juce::approximatelyEqual (reader->sampleRate, rate))
            {
                std::printf ("--input: no se puede leer %s a %.0f Hz\n", file.getFullPathName().toRawUTF8(), rate);
                return 1;
            }
            input.setSize (2, (int) reader->lengthInSamples);
            reader->read (&input, 0, input.getNumSamples(), 0, true, true); // mono: se copia a los dos canales
        }
        else if (arg.startsWith ("--dump-state="))
            dumpState = juce::File::getCurrentWorkingDirectory().getChildFile (arg.fromFirstOccurrenceOf ("=", false, false));
        else if (arg.startsWith ("--load-state="))
            loadState = juce::File::getCurrentWorkingDirectory().getChildFile (arg.fromFirstOccurrenceOf ("=", false, false));
        else if (arg.startsWith ("--param=")) // parámetro por su ID y valor real (como en los presets de fábrica)
            props.push_back ({ "param:" + arg.fromFirstOccurrenceOf ("=", false, false).upToFirstOccurrenceOf ("=", false, false),
                               arg.fromFirstOccurrenceOf ("=", false, false).fromFirstOccurrenceOf ("=", false, false) });
        // --learn=<fuente>:<ID de parámetro o action:...>[@<motor>]: MIDI learn en el estado. Fuente: "74" (CC), "1+33" (par de
        // 14 bits), "bend", "nrpn1234"; @<motor>: índice del motor (sin él, global)
        else if (arg.startsWith ("--learn="))
            props.push_back ({ "learn:" + arg.fromFirstOccurrenceOf ("=", false, false).upToFirstOccurrenceOf (":", false, false),
                               arg.fromFirstOccurrenceOf ("=", false, false).fromFirstOccurrenceOf (":", false, false) });
        else if (arg.startsWith ("--prop="))
            props.push_back ({ arg.fromFirstOccurrenceOf ("=", false, false).upToFirstOccurrenceOf ("=", false, false),
                               arg.fromFirstOccurrenceOf ("=", false, false).fromFirstOccurrenceOf ("=", false, false) });
        else if (arg.containsChar ('='))
        {
            if (auto* param = find (plugin, arg.upToFirstOccurrenceOf ("=", false, false)))
                param->setValue (param->getValueForText (arg.fromFirstOccurrenceOf ("=", false, false)));
        }
        else if (arg.startsWith ("pb:") || arg.startsWith ("cc:") || arg.startsWith ("cp:") || arg.startsWith ("pat:") || arg.startsWith ("pc:"))
        {
            const auto p = juce::StringArray::fromTokens (arg, ":", "");
            const auto t = p[1].getDoubleValue();
            if (p[0] == "pb")       events.push_back ({ t, juce::MidiMessage::pitchWheel (p[3].getIntValue(), juce::jlimit (0, 16383, p[2].getIntValue() + 8192)) });
            else if (p[0] == "cc")  events.push_back ({ t, juce::MidiMessage::controllerEvent (p[4].getIntValue(), p[2].getIntValue(), p[3].getIntValue()) });
            else if (p[0] == "cp")  events.push_back ({ t, juce::MidiMessage::channelPressureChange (p[3].getIntValue(), p[2].getIntValue()) });
            else if (p[0] == "pc")  events.push_back ({ t, juce::MidiMessage::programChange (p[3].getIntValue(), p[2].getIntValue()) }); // pc:<s>:<programa 0-127>:<canal>
            else                    events.push_back ({ t, juce::MidiMessage::aftertouchChange (p[4].getIntValue(), p[2].getIntValue(), p[3].getIntValue()) });
        }
        else
        {
            const auto parts = juce::StringArray::fromTokens (arg, ":", "");
            notes.push_back ({ parts[0].getIntValue(), parts[1].getDoubleValue(), parts[2].getDoubleValue(), parts[3].getIntValue(),
                              parts.size() > 4 ? parts[4].getIntValue() : 1 }); // canal MIDI opcional (1..16)
        }
    }

    if (! props.empty() || loadState != juce::File())
    {
        juce::MemoryBlock state;
        plugin.getStateInformation (state);
        // El host VST3 de JUCE envuelve el estado: <VST3PluginState><IComponent>base64</IComponent>. Dentro, el bloque XML
        // binario del plugin (cabecera de 8 bytes + texto + 0) y, detrás, los datos privados del wrapper, que se conservan
        auto wrapper = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        auto* component = wrapper != nullptr ? wrapper->getChildByName ("IComponent") : nullptr;
        juce::MemoryBlock inner;
        if (component != nullptr && inner.fromBase64Encoding (component->getAllSubText()) && inner.getSize() > 8)
            if (auto xml = juce::AudioProcessor::getXmlFromBinary (inner.getData(), (int) inner.getSize()))
            {
                const auto oldLength = 9 + (size_t) juce::ByteOrder::littleEndianInt (static_cast<const char*> (inner.getData()) + 4);
                if (loadState != juce::File())
                {
                    if (auto loaded = juce::parseXML (loadState))
                        xml = std::move (loaded);
                    else
                        std::printf ("  [aviso] --load-state: no es un XML legible\n");
                }
                for (const auto& [name, value] : props)
                {
                    if (name.startsWith ("learn:"))
                    {
                        auto* learnXml = xml->getChildByName ("MIDILEARN");
                        if (learnXml == nullptr) learnXml = xml->createNewChildElement ("MIDILEARN");
                        auto* map = learnXml->createNewChildElement ("MAP");
                        map->setAttribute ("src", name.substring (6));
                        map->setAttribute ("param", value.upToFirstOccurrenceOf ("@", false, false));
                        if (value.containsChar ('@'))
                            map->setAttribute ("engine", value.fromFirstOccurrenceOf ("@", false, false).getIntValue());
                    }
                    else if (name.startsWith ("param:"))
                    {
                        if (auto* e = xml->getChildByAttribute ("id", name.substring (6)))
                            e->setAttribute ("value", value);
                        else
                            std::printf ("  [aviso] parámetro no encontrado en el estado: %s\n", name.substring (6).toRawUTF8());
                    }
                    else
                        xml->setAttribute (name, value);
                }
                juce::MemoryBlock updatedInner;
                juce::AudioProcessor::copyXmlToBinary (*xml, updatedInner);
                if (oldLength < inner.getSize())
                    updatedInner.append (static_cast<const char*> (inner.getData()) + oldLength, inner.getSize() - oldLength);
                component->deleteAllTextElements();
                component->addTextElement (updatedInner.toBase64Encoding());
                juce::MemoryBlock updated;
                juce::AudioProcessor::copyXmlToBinary (*wrapper, updated);
                plugin.setStateInformation (updated.getData(), (int) updated.getSize());
            }
        if (wrapper == nullptr || component == nullptr)
            std::printf ("  [aviso] estado VST3 con formato inesperado: no se aplicaron las propiedades\n");
    }

    if (dumpState != juce::File())
    {
        juce::MemoryBlock state;
        plugin.getStateInformation (state);
        auto wrapper = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        auto* component = wrapper != nullptr ? wrapper->getChildByName ("IComponent") : nullptr;
        juce::MemoryBlock inner;
        if (component != nullptr && inner.fromBase64Encoding (component->getAllSubText()))
            dumpState.replaceWithText (inner.toBase64Encoding());
    }

    plugin.setNonRealtime (! realtime); // un render es una exportación (el FM-1 avanza su emulador aquí en vez de en su hilo)
    // Host simulado (--host-bpm): tempo fijo, reproduciendo, posición = muestra del bloque
    struct BenchPlayHead : juce::AudioPlayHead
    {
        double bpm = 120.0, ppq0 = 0.0, sampleRate = 48000.0;
        juce::int64 sample = 0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setTimeInSamples (sample);
            info.setPpqPosition (ppq0 + (double) sample / sampleRate * bpm / 60.0);
            info.setIsPlaying (true);
            return info;
        }
    } playHead;
    if (hostBpm.has_value())
    {
        playHead.bpm = *hostBpm;
        playHead.ppq0 = hostPpq;
        playHead.sampleRate = rate;
        plugin.setPlayHead (&playHead);
    }
    plugin.prepareToPlay (rate, kBlockSize);
    const auto total = (int) (seconds * rate);
    const auto outChannels = allOutputs ? plugin.getTotalNumOutputChannels() : stereo ? 2 : 1;
    const auto bufferChannels = juce::jmax (2, outChannels);
    juce::AudioBuffer<float> result (outChannels, total);
    juce::AudioBuffer<float> buffer (bufferChannels, kBlockSize);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += kBlockSize)
    {
        const auto n = std::min (kBlockSize, total - pos);
        midi.clear();
        for (const auto& note : notes)
        {
            const auto on = (int) (note.start * rate), off = (int) ((note.start + note.length) * rate);
            if (on >= pos && on < pos + n)   midi.addEvent (juce::MidiMessage::noteOn (note.channel, note.note, (juce::uint8) note.velocity), on - pos);
            if (off >= pos && off < pos + n) midi.addEvent (juce::MidiMessage::noteOff (note.channel, note.note), off - pos);
        }
        for (const auto& e : events)
            if (const auto at = (int) (e.time * rate); at >= pos && at < pos + n)
                midi.addEvent (e.message, at - pos);
        buffer.setSize (bufferChannels, n, false, false, true);
        buffer.clear();
        if (const auto m = std::min (n, input.getNumSamples() - pos); m > 0)
            for (int c = 0; c < 2; ++c)
                buffer.copyFrom (c, 0, input, c, pos, m);
        playHead.sample = pos;
        plugin.processBlock (buffer, midi);
        for (int c = 0; c < outChannels; ++c)
            result.copyFrom (c, pos, buffer, c, 0, n);
    }
    plugin.releaseResources();

    out.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (out.createOutputStream());
    auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (outChannels).withBitsPerSample (24));
    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (result, 0, total))
    {
        std::printf ("no se pudo escribir %s\n", out.getFullPathName().toRawUTF8());
        return 1;
    }
    std::printf ("%s: %.2f s, pico %.3f, latencia %d muestras\n", out.getFullPathName().toRawUTF8(), seconds,
                 result.getMagnitude (0, total), plugin.getLatencySamples());
    if (editorSeconds > 0.0)
        return showEditor (plugin, editorSeconds);
    return 0;
}

// lyricstest: la letra del DDSP sin el plugin. Texto -> sílabas en las cuatro pronunciaciones, correcciones y orden de lectura
juce::String syllablesOf (const Ddsp::Lyrics::Score& score) // "in|tra|ui|mus", con "/" entre palabras
{
    juce::String names;
    for (int index = 0; index < score.size(); ++index)
    {
        if (index > 0)
            names += score.at (index).word == score.at (index - 1).word ? "|" : "/";
        names += Ddsp::Lyrics::nameOf (score.at (index));
    }
    return names;
}

// Lo que cantan numKeys teclas seguidas: sílabas sin separar, y un espacio entre teclas. El sorteo es una cuenta fija
juce::String keysOf (const Ddsp::Lyrics::Score& score, const Ddsp::Lyrics::ReaderSettings& settings, int numKeys)
{
    Ddsp::Lyrics::Reader reader;
    juce::Random random (1);
    const auto drawOther = [&random] (int before, int count)
    {
        const auto excludes = before >= 0 && before < count;
        const auto picked = random.nextInt (excludes ? count - 1 : count);
        return excludes && picked >= before ? picked + 1 : picked;
    };
    juce::StringArray keys;
    for (int key = 0; key < numKeys; ++key)
    {
        const auto passage = reader.next (score, settings, drawOther);
        juce::String sung;
        if (passage.isHeld)
            sung = "held";
        else if (passage.isOver)
            sung = "over";
        else
            for (int index = passage.first; index <= passage.last; ++index)
                sung += Ddsp::Lyrics::nameOf (score.at (index));
        keys.add (sung);
    }
    return keys.joinIntoString (" ");
}

int lyricsTest()
{
    using namespace Ddsp::Lyrics;
    int fails = 0;
    const auto check = [&fails] (const juce::String& got, const juce::String& wanted, const char* what)
    {
        const auto isRight = got == wanted;
        std::printf ("%s  %s: %s%s\n", isRight ? "OK   " : "FALLO", what, got.toRawUTF8(), isRight ? "" : (" (esperado " + wanted + ")").toRawUTF8());
        fails += isRight ? 0 : 1;
    };
    const auto split = [] (const char* text, int language) { return syllablesOf (*ScoreWriter::write (juce::String::fromUTF8 (text), language, {})); };

    // Latín: la V es una u breve; «um-ras» se parte a mano
    check (split ("intravimus limen lumen", churchLatin), "in|tra|ui|mus/li|men/lu|men", "Limen");
    check (split ("salva me, pacem meum", churchLatin), "sal|ua/me/pa|chem/me|um", "V, c suave y -eum");
    check (split ("redemptio _ _ salva", churchLatin), "rre|dem|ti|o|_|_/sal|ua", "alargar");
    check (split ("lumen _", churchLatin), "lu|me|_n", "alargar se lleva el final");
    check (split ("qua laus agnus hic", churchLatin), "kua/laus/a|nius/ik", "qu, au, gn, h");
    check (split ("per um-ras", churchLatin), "per/um|ras", "partir a mano");
    check (split ("est stella", churchLatin), "es/stel|la", "grupo inicial st");
    check (split ("caeli coelum c\xc3\xa6li", churchLatin), "che|li/che|lum/che|li", "ae, oe y æ");
    check (split ("\xc3\x86" "VUM \xc5\x8c" "RA", churchLatin), split ("aevum ora", churchLatin), "Æ y Ō mayúsculas");
    check (split ("po\xc3\xab" "ta f\xc5\x93" "dus", churchLatin), "po|e|ta/fe|dus", "la diéresis separa; œ");
    check (split ("sanguis lingua exiguus", churchLatin), "san|guis/lin|gua/ek|si|gu|us", "gu ante vocal");
    check (split ("Iubilate eius quia filiorum pii", churchLatin), "iu|bi|la|te/e|ius/kui|a/fi|li|o|rum/pi|i", "i consonante");
    check (split ("alleluia Maria", churchLatin), "al|le|lu|ia/ma|ri|a", "i entre vocales y tras consonante");
    // Latín clásico
    check (split ("Cicero caeli coepit", classicalLatin), "ki|ke|ro/kae|li/koe|pit", "c dura, ae y oe");
    check (split ("regina agnomen sanguis", classicalLatin), "rre|gi|na/ag|no|men/san|guis", "g dura y gn");
    check (split ("po\xc3\xab" "ta c\xc3\xa6li", classicalLatin), "po|e|ta/kae|li", "ë no es æ");
    check (split ("Volvo Gaius philosophia", classicalLatin), "uol|uo/ga|ius/pi|lo|so|pi|a", "v, i y ph");
    // Español de Castilla
    check (split ("jota gente gato guerra", spanish), "jo|ta/jen|te/ga|to/ge|rra", "j, g y gu");
    check (split ("yo llama calle rey", spanish), "yo/ya|ma/ka|ye/rrei", "y, ll");
    check (split ("zapato cielo maza", spanish), "za|pa|to/zie|lo/ma|za", "z y c suave");
    check (split ("ma\xc3\xb1" "ana ni\xc3\xb1o", spanish), "ma|nia|na/ni|nio", "ñ");
    check (split ("d\xc3\xad" "a tierra agua prueba", spanish), "di|a/tie|rra/a|gua/pru|e|ba", "diptongos e hiatos");
    check (split ("D\xc3\x8d" "A MA\xc3\x91" "ANA", spanish), "di|a/ma|nia|na", "mayúsculas con tilde");
    check (split ("mau, pum, con, leb", spanish), "mau/pum/kon/leb", "sílabas sueltas");
    check (split ("mau, pum, con, leb", churchLatin), "mau/pum/kon/leb", "sílabas sueltas en latín");
    check (split ("cara rosa honra tres amor", spanish), "ka|ra/rro|sa/on|rra/tres/a|mor", "r suave y fuerte");
    check (split ("Ky-ri-e En-ri-que", spanish), "ki|ri|e/en|rri|ke", "la r tras un guion");
    check (split ("rara carro", asWritten), "ra|ra/ka|rro", "como se escribe, rr es la fuerte");
    const auto softness = [] (const char* words, int language) // una cifra por sílaba: 1, no llega a cerrar
    {
        juce::String marks;
        const auto score = ScoreWriter::write (words, language, {});
        for (const auto& syllable : score->syllables)
            marks << (syllable.isSoft ? "1" : "0");
        return marks;
    };
    check (softness ("dedo lobo\nboga", spanish), "010101", "d, b y g entre vocales; duras al empezar la frase");
    check (softness ("ambos aldea algo", spanish), "0000001", "duras tras m y l, menos la g");
    check (softness ("domine deus", churchLatin), "00000", "en latín cierran");
    check (split ("vino zeta", asWritten), "vi|no/ze|ta", "como se escribe");
    check (split ("  ,;. \n\n 123 ", churchLatin), "", "sin letras");

    // Correcciones: solo valen si en ese lugar sigue la misma sílaba
    const auto original = ScoreWriter::write ("salva me", churchLatin, {});
    auto edited = original->written[1];
    edited.vowel = vowelO;
    Edits edits;
    edits.set (1, original->written[1], edited);
    check (syllablesOf (*ScoreWriter::write ("salva me", churchLatin, edits.toText())), "sal|uo/me", "corregir");
    check (syllablesOf (*ScoreWriter::write ("lumen me", churchLatin, edits.toText())), "lu|men/me", "la corrección no pasa a otra sílaba");

    // Orden de lectura
    const auto score = ScoreWriter::write ("limen lumen\nfides pura", churchLatin, {});
    const auto keys = [&score] (int unit, int order, int ending, int line, int count) { return keysOf (*score, { unit, order, ending, line }, count); };
    check (keys (unitSyllable, inOrder, endLoop, 1, 9), "li men lu men fi des pu ra li", "una sílaba por tecla, en bucle");
    check (keys (unitWord, inOrder, endLoop, 1, 5), "limen lumen fides pura limen", "una palabra por tecla");
    check (keys (unitPhrase, inOrder, endLoop, 1, 3), "limenlumen fidespura limenlumen", "una frase por tecla");
    check (keys (unitWord, inOrder, endLoop, 2, 3), "fides pura fides", "desde la línea 2");
    check (keys (unitWord, inOrder, endHold, 2, 3), "fides pura held", "al acabar, la última vocal");
    check (keys (unitWord, inOrder, endStop, 2, 4), "fides pura over over", "al acabar, silencio");
    check (keys (unitWord, inOrder, endLoop, 32, 2), "fides pura", "una línea que no existe es la última");
    check (keys (unitWord, randomWord, endLoop, 1, 4), "limen lumen limen lumen", "al azar nunca repite (dos palabras: se alternan)");

    // Al azar por sílabas: ninguna repetida seguida, todas de su línea
    const auto drawn = juce::StringArray::fromTokens (keys (unitSyllable, randomSyllable, endLoop, 2, 400), " ", {});
    int repeats = 0, outsiders = 0;
    const juce::StringArray secondLine { "fi", "des", "pu", "ra" };
    for (int index = 0; index < drawn.size(); ++index)
    {
        repeats += index > 0 && drawn[index] == drawn[index - 1] ? 1 : 0;
        outsiders += secondLine.contains (drawn[index]) ? 0 : 1;
    }
    check (juce::String (repeats) + " " + juce::String (outsiders), "0 0", "400 al azar: repetidas y de otra línea");

    const auto single = ScoreWriter::write ("mau", churchLatin, {});
    check (keysOf (*single, { unitSyllable, randomSyllable, endLoop, 1 }, 3), "mau mau mau", "al azar con una sola sílaba");
    std::printf ("lyricstest: %d fallos\n", fails);
    return fails == 0 ? 0 : 1;
}

// undotest: procesador mínimo con 2 parámetros y el mismo UndoHistory del plugin; gestos, propiedad y carga agrupada
namespace
{
struct TinyProcessor : juce::AudioProcessor
{
    TinyProcessor() : apvts (*this, nullptr, "P", { std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "a", 1 }, "A", 0.0f, 1.0f, 0.0f),
                                                    std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "b", 1 }, "B", 0.0f, 1.0f, 0.0f) }) {}
    const juce::String getName() const override { return "tiny"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
    APVTS apvts;
};

int undoTest()
{
    TinyProcessor proc;
    UndoHistory h;
    h.attach (proc, proc.apvts, { "perfMacros" });
    auto* a = proc.apvts.getParameter ("a");
    auto* b = proc.apvts.getParameter ("b");
    auto gesture = [] (juce::RangedAudioParameter* p, std::initializer_list<float> values)
    {
        p->beginChangeGesture();
        for (auto v : values) p->setValueNotifyingHost (v);
        p->endChangeGesture();
    };
    int fails = 0;
    auto near = [] (float x, float y) { return std::abs (x - y) < 1.0e-6f; };
    auto check = [&fails] (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok   " : "FALLO", what); fails += ok ? 0 : 1; };
    gesture (a, { 0.1f, 0.2f, 0.3f });                         // arrastre: 3 valores, un paso
    gesture (b, { 0.5f });
    check (h.canUndo() && h.undoName() == "B", "dos gestos -> dos pasos, el último es B");
    h.undo();
    check (near (b->getValue(), 0.0f) && near (a->getValue(), 0.3f), "undo: B vuelve a 0, A sigue en 0.3");
    h.undo();
    check (near (a->getValue(), 0.0f) && ! h.canUndo(), "undo: A vuelve a 0 (antes del arrastre entero)");
    h.redo(); h.redo();
    check (near (a->getValue(), 0.3f) && near (b->getValue(), 0.5f) && ! h.canRedo(), "redo x2: A 0.3, B 0.5");
    h.undo();
    gesture (a, { 0.9f });
    check (! h.canRedo(), "gesto nuevo tras undo borra el redo");
    a->setValueNotifyingHost (0.7f);                           // sin gesto (host, macro, MIDI): no entra
    check (h.undoName() == "A" && near (a->getValue(), 0.7f), "cambio sin gesto no crea paso");
    proc.apvts.state.setProperty ("perfMacros", "1|a|0|1", nullptr);
    check (h.undoName() == "perfMacros", "propiedad seguida = paso");
    proc.apvts.state.setProperty ("foldFx", true, nullptr);
    check (h.undoName() == "perfMacros", "propiedad no seguida no crea paso");
    h.undo();
    check (proc.apvts.state.getProperty ("perfMacros").toString().isEmpty(), "undo de la propiedad");
    h.beginGroup();                                             // carga de preset: un paso
    gesture (a, { 0.25f }); gesture (b, { 0.75f });
    proc.apvts.state.setProperty ("perfMacros", "2|b|0|1", nullptr);
    h.endGroup();
    check (h.undoName() == "Preset / 3 changes", "carga agrupada = un paso con 3 cambios");
    h.undo();
    check (near (a->getValue(), 0.7f) && near (b->getValue(), 0.0f) && proc.apvts.state.getProperty ("perfMacros").toString().isEmpty(),
           "undo de la carga: A 0.7 (su valor previo, puesto sin gesto), B 0, propiedad vacía");
    // Gestos seguidos sobre el mismo parámetro (rueda: un gesto por clic) se funden en un paso hasta tocar otro
    h.clear();
    a->setValueNotifyingHost (0.0f); b->setValueNotifyingHost (0.0f);
    gesture (a, { 0.1f }); gesture (a, { 0.2f }); gesture (a, { 0.3f });
    gesture (b, { 0.4f });
    gesture (a, { 0.5f }); gesture (a, { 0.6f });
    h.undo();
    check (near (a->getValue(), 0.3f) && near (b->getValue(), 0.4f), "rueda: dos gestos de A tras B = un paso (A vuelve a 0.3)");
    h.undo();
    check (near (b->getValue(), 0.0f), "B: su propio paso");
    h.undo();
    check (near (a->getValue(), 0.0f) && ! h.canUndo(), "tres gestos de A seguidos = un paso (A vuelve a 0)");
    h.redo();
    gesture (a, { 0.35f });
    check (h.canUndo() && ! h.canRedo(), "tras rehacer, un gesto del mismo parámetro abre paso nuevo");
    h.undo();
    check (near (a->getValue(), 0.3f), "...y deshacerlo vuelve al valor rehecho (0.3), no a 0");
    h.clear();
    gesture (a, { 0.8f }); gesture (a, { 0.3f });
    check (! h.canUndo(), "fundido que vuelve al valor de partida: sin paso");

    for (int i = 0; i < 250; ++i) gesture (i % 2 == 0 ? a : b, { (float) (i % 100) / 100.0f + 0.001f }); // alternos: no se funden
    int steps = 0; while (h.canUndo()) { h.undo(); ++steps; }
    check (steps == (int) UndoHistory::maxSteps, "tope de 200 pasos");
    proc.apvts.replaceState (juce::ValueTree ("P"));
    check (! h.canUndo() && ! h.canRedo(), "estado nuevo del host borra el historial");
    h.detach();
    std::printf ("%d fallos\n", fails);
    return fails;
}

// transporttest: graba 200 bloques de 512 con notas, relee WAV y .mid, reproduce el audio (a 48 y 44,1 kHz) y el .mid
int transportTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KoniTransportTest");
    dir.deleteRecursively();
    dir.createDirectory();
    constexpr double fs = 48000.0;
    constexpr int bs = 512, blocks = 200, total = bs * blocks;
    const auto signal = [] (int ch, juce::int64 n)
    {
        return ch == 0 ? 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 440.0 * (double) n / fs)
                       : (float) (n % 1000) / 1000.0f - 0.5f;
    };
    SessionTransport t;
    t.prepare (fs);

    // 1) REC
    const auto wav = dir.getChildFile ("take.wav");
    check (t.startRecording (wav, 120.0).isEmpty(), "REC arranca");
    std::vector<juce::int64> onTimes;
    juce::AudioBuffer<float> buf (2, bs);
    for (int b = 0; b < blocks; ++b)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < bs; ++i)
                buf.setSample (ch, i, signal (ch, (juce::int64) b * bs + i));
        juce::MidiBuffer midi;
        if (b % 20 == 3) { midi.addEvent (juce::MidiMessage::noteOn (1, 60 + b / 20, (juce::uint8) 100), 137); onTimes.push_back ((juce::int64) b * bs + 137); }
        if (b % 20 == 13) midi.addEvent (juce::MidiMessage::noteOff (1, 60 + b / 20), 5);
        t.injectMidi (midi, bs);
        t.captureMidi (midi);
        t.processAudio (buf);
    }
    const auto recSecs = t.recordedSeconds();
    check (t.stopRecording() == wav && std::abs (recSecs - total / fs) < 1.0e-9, "STOP cierra la toma: " + juce::String (recSecs, 4) + " s");
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (wav));
        check (r != nullptr && r->lengthInSamples == total && r->numChannels == 2 && r->bitsPerSample == 32 && r->usesFloatingPointData,
               "WAV: " + juce::String (r != nullptr ? r->lengthInSamples : -1) + " muestras, 2 canales, 32 bit float");
        juce::AudioBuffer<float> back (2, total);
        r->read (&back, 0, total, 0, true, true);
        float err = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < total; ++n)
                err = juce::jmax (err, std::abs (back.getSample (ch, n) - signal (ch, n)));
        check (err == 0.0f, "WAV bit a bit: error máximo " + juce::String (err));
    }
    const auto mid = wav.withFileExtension ("mid");
    {
        juce::FileInputStream in (mid);
        juce::MidiFile mf;
        check (in.openedOk() && mf.readFrom (in), ".mid hermano escrito");
        mf.convertTimestampTicksToSeconds();
        std::vector<juce::int64> fileOn;
        for (int k = 0; k < mf.getNumTracks(); ++k)
            for (const auto* e : *mf.getTrack (k))
                if (e->message.isNoteOn()) fileOn.push_back (std::llround (e->message.getTimeStamp() * fs));
        juce::int64 worst = fileOn.size() == onTimes.size() ? 0 : 1 << 30;
        for (size_t k = 0; k < juce::jmin (fileOn.size(), onTimes.size()); ++k) worst = juce::jmax (worst, std::abs (fileOn[k] - onTimes[k]));
        check (worst <= 13, juce::String ((int) fileOn.size()) + " notas en el .mid; error de tiempo máximo " + juce::String (worst) + " muestras (medio tick a 120 BPM = 12,5)");
    }

    // 2) PLAY del audio a 48 kHz: la toma es la fuente
    const auto playAudio = [&t] (int expectFrames, std::vector<float>& left)
    {
        juce::Thread::sleep (100); // precarga del hilo del transporte
        t.play();
        juce::AudioBuffer<float> out (2, bs);
        for (int guard = 0; t.isPlaying() && guard < 4 * expectFrames / bs; ++guard)
        {
            out.clear();
            juce::MidiBuffer none;
            t.injectMidi (none, bs);
            t.processAudio (out);
            for (int i = 0; i < bs; ++i) left.push_back (out.getSample (0, i));
            juce::Thread::sleep (2);
        }
    };
    check (t.getSource() == SessionTransport::Source::audio, "tras grabar, la fuente es la toma");
    {
        std::vector<float> left;
        playAudio (total, left);
        float err = left.size() >= (size_t) total ? 0.0f : 1.0f;
        for (int n = 0; n < juce::jmin (total, (int) left.size()); ++n) err = juce::jmax (err, std::abs (left[(size_t) n] - signal (0, n)));
        check (! t.isPlaying() && err == 0.0f, "PLAY 48 kHz: se para sola al final; error máximo " + juce::String (err) + "; drops " + juce::String (t.getDrops()));
    }
    // 3) PLAY a 44,1 kHz: remuestreo; el tono sigue en 440 Hz
    {
        t.prepare (44100.0);
        check (t.loadAudio (wav).isEmpty(), "carga del WAV a 44,1 kHz");
        std::vector<float> left;
        playAudio (total, left);
        int crossings = 0, first = -1, lastX = -1;
        const auto expect = juce::jmin ((int) left.size(), (int) std::floor (total * 44100.0 / fs));
        for (int n = 200; n < expect - 200; ++n) // sin los bordes: arranque del interpolador y corte a 0 al final
            if (left[(size_t) n - 1] < 0.0f && left[(size_t) n] >= 0.0f) { if (first < 0) first = n; lastX = n; ++crossings; }
        const auto f = lastX > first ? (crossings - 1) * 44100.0 / (lastX - first) : 0.0;
        check (std::abs (f - 440.0) < 0.05, "PLAY 44,1 kHz: tono " + juce::String (f, 3) + " Hz (440), " + juce::String ((int) left.size()) + " muestras");
        t.prepare (fs);
    }
    // 4) PLAY del .mid: mismos instantes que la toma
    {
        check (t.loadMidi (mid).isEmpty(), "carga del .mid");
        t.play();
        std::vector<juce::int64> got;
        int offs = 0;
        for (int b = 0; t.isPlaying() && b < 2 * blocks; ++b)
        {
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> out (2, bs);
            out.clear();
            t.injectMidi (midi, bs);
            t.processAudio (out);
            for (const auto m : midi)
            {
                if (m.getMessage().isNoteOn()) got.push_back ((juce::int64) b * bs + m.samplePosition);
                if (m.getMessage().isNoteOff()) ++offs;
            }
        }
        juce::int64 worst = got.size() == onTimes.size() ? 0 : 1 << 30;
        for (size_t k = 0; k < juce::jmin (got.size(), onTimes.size()); ++k) worst = juce::jmax (worst, std::abs (got[k] - onTimes[k]));
        check (! t.isPlaying() && offs == (int) got.size() && worst <= 13,
               "PLAY .mid: " + juce::String ((int) got.size()) + " notas, " + juce::String (offs) + " apagadas; error máximo " + juce::String (worst) + " muestras");
    }
    // 4a) Descargar la fuente: el .mid a media nota (se apaga) y el audio sonando; después PLAY no hace nada
    {
        const auto runBlock = [&t] (juce::MidiBuffer& midi, juce::AudioBuffer<float>& out)
        {
            midi.clear();
            out.clear();
            t.injectMidi (midi, bs);
            t.processAudio (out);
        };
        const auto isEmpty = [&t]
        {
            t.play();
            return ! t.isPlaying() && t.getSource() == SessionTransport::Source::none && t.getSourceName().isEmpty() && t.getLengthSeconds() == 0.0;
        };
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> out (2, bs);
        t.loadMidi (mid);
        t.setLoop (0.0, 1.0);
        t.play();
        auto noteOn = false;
        for (int b = 0; ! noteOn && b < blocks; ++b)
        {
            runBlock (midi, out);
            for (const auto m : midi) noteOn = noteOn || m.getMessage().isNoteOn();
        }
        t.unload();
        runBlock (midi, out);
        auto offs = 0;
        for (const auto m : midi) offs += m.getMessage().isNoteOff() ? 1 : 0;
        check (noteOn && offs == 1 && isEmpty() && t.getSong() == nullptr && t.getLoopB() < 0.0, "descargar el .mid sonando: apaga su nota y no queda nada cargado");

        t.loadAudio (wav);
        juce::Thread::sleep (100);
        t.play();
        runBlock (midi, out);
        const auto before = out.getMagnitude (0, bs);
        t.unload();
        runBlock (midi, out);
        check (before > 0.1f && out.getMagnitude (0, bs) == 0.0f && isEmpty(), "descargar el audio sonando: silencio y no queda nada cargado");
        check (mid.existsAsFile() && wav.existsAsFile(), "los ficheros siguen en el disco");
        check (t.loadMidi (mid).isEmpty() && t.getSource() == SessionTransport::Source::midi, "después se puede volver a cargar");
    }
    // 4b) Un .mid con SysEx (p. ej. patches propios de un juego para el MT-32): la importación los conserva y PLAY los inyecta
    {
        juce::MidiMessageSequence seq;
        const juce::uint8 sysex[] = { 0x41, 0x10, 0x16, 0x12, 0x20, 0x00, 0x00, 0x4B, 0x4F, 0x4E, 0x49, 0x00 }; // texto al LCD
        seq.addEvent (juce::MidiMessage::createSysExMessage (sysex, (int) sizeof (sysex)), 0.0);
        seq.addEvent (juce::MidiMessage::noteOn (2, 60, (juce::uint8) 100), 960.0);
        seq.addEvent (juce::MidiMessage::noteOff (2, 60), 1920.0);
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960);
        mf.addTrack (seq);
        const auto sx = dir.getChildFile ("sysex.mid");
        { juce::FileOutputStream os (sx); os.setPosition (0); os.truncate(); mf.writeTo (os); }
        check (t.loadMidi (sx).isEmpty(), "carga del .mid con SysEx");
        t.play();
        int sysexCount = 0, notes = 0;
        for (int b = 0; t.isPlaying() && b < 400; ++b)
        {
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> out (2, bs);
            out.clear();
            t.injectMidi (midi, bs);
            t.processAudio (out);
            for (const auto m : midi)
            {
                // El del fichero (texto al LCD, dirección 20 00 00). Además llega el reset del MT-32 (7F 00 00): el .mid anterior,
                // sin SysEx del MT-32, activó GM -> MT-32 y este lo desactiva
                sysexCount += m.getMessage().isSysEx() && m.getMessage().getSysExDataSize() > 4 && m.getMessage().getSysExData()[4] == 0x20 ? 1 : 0;
                notes += m.getMessage().isNoteOn() ? 1 : 0;
            }
        }
        t.stop();
        check (sysexCount == 1 && notes == 1, "PLAY .mid con SysEx: " + juce::String (sysexCount) + " SysEx y " + juce::String (notes) + " nota (1 y 1)");
        check (t.loadMidi (mid).isEmpty(), "vuelve a cargar el .mid de la toma");
    }
    // 5) PAUSE con una nota sonando: se apaga en el bloque siguiente
    {
        t.play();
        bool on = false, off = false;
        for (int b = 0; b < 6; ++b)
        {
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> out (2, bs);
            out.clear();
            t.injectMidi (midi, bs);
            t.processAudio (out);
            for (const auto m : midi) on |= m.getMessage().isNoteOn();
        }
        t.pause();
        juce::MidiBuffer midi;
        t.injectMidi (midi, bs);
        for (const auto m : midi) off |= m.getMessage().isNoteOff() && m.getMessage().getNoteNumber() == 60;
        check (on && off, "PAUSE apaga la nota que sonaba");
        t.stop();
    }
    // 6) Exportar el MIDI de la toma
    {
        const auto out = dir.getChildFile ("export.mid");
        const auto ok = t.exportMidi (out).isEmpty();
        check (ok && out.getSize() == mid.getSize() && out.getSize() > 0, "Export MIDI: " + juce::String (out.getSize()) + " bytes (igual que el .mid hermano)");
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// practicetest: práctica sobre un .mid (Transport/PlayAlong.h). Fichero de tipo 1 a 120 BPM y 4/4 (por defecto): melodía en el
// canal 1 (do5 en 2,0 / 2,5 / 3,0 s) y bajo en el canal 2 (do3 en 2,0 / 2,5 / 3,0 / 3,5 s). Comprueba el análisis, la pista
// silenciada, la cuenta previa (un compás, 2 s), el canal de tus notas, aciertos y fallos en Play, la espera de Wait y el salto
// de Follow
int practiceTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KoniPracticeTest");
    dir.deleteRecursively();
    dir.createDirectory();
    constexpr double fs = 48000.0;
    constexpr int bs = 512;
    const auto file = dir.getChildFile ("song.mid");
    {
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960); // 120 BPM: 960 ticks = 0,5 s
        juce::MidiMessageSequence melody, bass;
        melody.addEvent (juce::MidiMessage::textMetaEvent (3, "Melody"), 0.0);
        bass.addEvent (juce::MidiMessage::textMetaEvent (3, "Bass"), 0.0);
        bass.addEvent (juce::MidiMessage::controllerEvent (2, 7, 90), 0.0); // volumen: lo persigue el salto
        for (int k = 0; k < 3; ++k)
        {
            melody.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), 3840.0 + 960.0 * k);
            melody.addEvent (juce::MidiMessage::noteOff (1, 72), 3840.0 + 960.0 * k + 480.0);
        }
        for (int k = 0; k < 4; ++k)
        {
            bass.addEvent (juce::MidiMessage::noteOn (2, 48, (juce::uint8) 100), 3840.0 + 960.0 * k);
            bass.addEvent (juce::MidiMessage::noteOff (2, 48), 3840.0 + 960.0 * k + 480.0);
        }
        mf.addTrack (melody);
        mf.addTrack (bass);
        juce::FileOutputStream os (file);
        mf.writeTo (os, 1);
    }
    SessionTransport t;
    t.prepare (fs);
    check (t.loadMidi (file).isEmpty(), "carga del .mid");
    const auto song = t.getSong();
    int mel = -1;
    for (int k = 0; song != nullptr && k < (int) song->tracks.size(); ++k)
        if (song->tracks[(size_t) k].channel == 1) mel = k;
    check (song != nullptr && song->tracks.size() == 2 && mel >= 0 && song->suggested == mel && song->numNotes (mel) == 3
               && std::abs (song->firstBarSeconds - 2.0) < 1.0e-9,
           "análisis: " + juce::String (song != nullptr ? (int) song->tracks.size() : 0) + " pistas, melodía sugerida, 3 notas, compás de "
               + juce::String (song != nullptr ? song->firstBarSeconds : 0.0, 3) + " s");

    // Bloques: tus notas (canal 7) en los instantes de userAt (s del .mid); devuelve las notas que salen hacia el motor
    struct Out { double seconds; int channel, pitch; };
    const auto run = [&t] (int blocks, std::vector<double> userAt)
    {
        std::vector<Out> out;
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            const auto pos = t.practicePosition();
            if (! userAt.empty() && pos + bs / fs > userAt.front())
            {
                midi.addEvent (juce::MidiMessage::noteOn (7, 72, (juce::uint8) 100), 0);
                midi.addEvent (juce::MidiMessage::noteOff (7, 72), bs - 1);
                userAt.erase (userAt.begin());
            }
            t.routeUserMidi (midi);
            t.injectMidi (midi, bs);
            for (const auto m : midi)
                if (m.getMessage().isNoteOn())
                    out.push_back ({ pos + m.samplePosition / fs, m.getMessage().getChannel(), m.getMessage().getNoteNumber() });
        }
        return out;
    };
    const auto statuses = [&] { juce::String s; for (int i = 0; i < song->numNotes (mel); ++i) s << "phm"[song->statusOf (mel, i)]; return s; };

    // Play: la melodía no suena; el bajo sí, desplazado por la cuenta previa; tu nota sale por el canal 1
    t.selectTrack (mel);
    t.setPracticeMode (SessionTransport::practicePlay);
    t.play();
    {
        const auto first = t.practicePosition();
        const auto out = run (600, { 2.0 }); // 6,4 s
        int bass = 0, mine = 0, melodyFromFile = 0;
        double worst = 0.0;
        for (const auto& o : out)
        {
            if (o.channel == 2) { worst = juce::jmax (worst, std::abs (o.seconds - (2.0 + 0.5 * bass))); ++bass; }
            if (o.channel == 1) ++mine;
            if (o.channel == 7) ++melodyFromFile; // canal sin remapear: no debería salir
        }
        check (std::abs (first) < 1.0e-9 && bass == 4 && worst < 1.0 / fs + 1.0e-9,
               "Play: " + juce::String (bass) + " notas de bajo (4), error de tiempo " + juce::String (worst * fs, 2) + " muestras");
        check (mine == 1 && melodyFromFile == 0, "Play: la melodía del .mid no suena; tu nota sale por el canal 1 (" + juce::String (mine) + " nota)");
        check (statuses() == "hmm", "Play: estado de tus notas " + statuses() + " (hmm: acertada, fallada, fallada)");
    }
    // Cuenta previa: tras STOP, la posición vuelve a -2 s (un compás)
    t.stop();
    {
        juce::MidiBuffer midi;
        t.injectMidi (midi, bs);
        check (std::abs (t.practicePosition() + 2.0) < 1.0e-9, "STOP con pista elegida: cuenta previa desde " + juce::String (t.practicePosition(), 3) + " s (-2)");
    }
    // Wait: sin tocar, se para en la primera nota tuya (2,0 s) y el bajo de ese instante espera contigo
    t.setPracticeMode (SessionTransport::practiceWait);
    t.play();
    {
        const auto out = run (500, {});
        check (std::abs (t.practicePosition() - 2.0) < 1.0e-9 && t.isWaiting() && out.empty(),
               "Wait: parado en " + juce::String (t.practicePosition(), 4) + " s esperando; " + juce::String ((int) out.size()) + " notas del .mid (0)");
        const auto after = run (60, { 0.0 }); // tocas el do5: sigue hasta la siguiente (2,5 s; 60 bloques = 0,64 s)
        check (std::abs (t.practicePosition() - 2.5) < 1.0e-9 && after.size() == 2 && statuses() == "hpp",
               "Wait: tras tu nota, parado en " + juce::String (t.practicePosition(), 4) + " s; " + juce::String ((int) after.size())
                   + " notas (la tuya y el bajo); estado " + statuses());
    }
    // Follow: si tocas la siguiente antes de su hora, el .mid salta hasta ella
    t.stop();
    t.setPracticeMode (SessionTransport::practiceFollow);
    t.play();
    {
        run (500, {});
        run (2, { 0.0 });               // aciertas la de 2,0 s
        const auto before = t.practicePosition();
        run (1, { 0.0 });               // y la de 2,5 s en cuanto puedes, unos ms después
        const auto after = t.practicePosition();
        check (before < 2.1 && after >= 2.5 && after <= 2.5 + 2.0 * bs / fs && statuses() == "hhp",
               "Follow: de " + juce::String (before, 4) + " s salta a " + juce::String (after, 4) + " s; estado " + statuses());
    }
    // Salto (seekMidi) en pausa: posición exacta y estado perseguido (el CC 7 = 90 del canal 2, puesto en 0 s)
    t.pause();
    t.seekMidi (2.25);
    {
        juce::MidiBuffer midi;
        t.injectMidi (midi, bs);
        bool cc = false;
        for (const auto m : midi)
            cc |= m.getMessage().isControllerOfType (7) && m.getMessage().getChannel() == 2 && m.getMessage().getControllerValue() == 90;
        check (std::abs (t.practicePosition() - 2.25) < 1.0e-9 && cc,
               "Salto en pausa: posición " + juce::String (t.practicePosition(), 4) + " s (2,25); CC 7 del canal 2 perseguido: " + (cc ? "sí" : "no"));
    }
    t.stop();
    // Mute y solo (sin parte elegida): con el bajo en mute no suena; con la melodía en solo, solo ella. Tempo del fichero: 120
    check (std::abs (song->bpmAt (1.0) - 120.0) < 1.0e-9, "BPM del mapa de tempo: " + juce::String (song->bpmAt (1.0), 2) + " (120)");
    const auto countByChannel = [&run] (int blocks)
    {
        std::array<int, 17> n {};
        for (const auto& o : run (blocks, {})) ++n[(size_t) juce::jlimit (0, 16, o.channel)];
        return n;
    };
    int bassTrack = -1;
    for (int k = 0; k < (int) song->tracks.size(); ++k)
        if (song->tracks[(size_t) k].channel == 2) bassTrack = k;
    t.selectTrack (-1);
    t.stop();
    t.setTrackMute (bassTrack, true);
    t.play();
    {
        const auto n = countByChannel (400);
        check (n[1] == 3 && n[2] == 0, "Mute del bajo: " + juce::String (n[1]) + " notas de melodía (3), " + juce::String (n[2]) + " de bajo (0)");
    }
    t.stop();
    t.setTrackMute (bassTrack, false);
    t.setTrackSolo (mel, true);
    t.play();
    {
        const auto n = countByChannel (400);
        check (n[1] == 3 && n[2] == 0, "Solo de la melodía: " + juce::String (n[1]) + " notas de melodía (3), " + juce::String (n[2]) + " de bajo (0)");
    }
    t.stop();
    t.setTrackSolo (mel, false);
    t.play();
    {
        const auto n = countByChannel (400);
        check (n[1] == 3 && n[2] == 4, "Sin mute ni solo: " + juce::String (n[1]) + " de melodía (3), " + juce::String (n[2]) + " de bajo (4)");
    }
    t.stop();
    // GM -> MT-32: un .mid sin SysEx del MT-32 lo activa. Al tocar: SysEx de partes en los canales 1-8 y ritmo en el 10 (suma
    // 3E, la misma que el controlador de ScummVM), programa GM 25 -> 60 del MT-32, paneo 100 -> 27 y RPN 0 = 2 semitonos.
    // Al desactivarlo, reset del MT-32 (7F 00 00)
    {
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::programChange (1, 25), 0.0);
        seq.addEvent (juce::MidiMessage::controllerEvent (1, 10, 100), 0.0);
        seq.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 960.0);
        seq.addEvent (juce::MidiMessage::noteOff (1, 64), 1920.0);
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960);
        mf.addTrack (seq);
        const auto gm = dir.getChildFile ("gm.mid");
        { juce::FileOutputStream os (gm); mf.writeTo (os, 1); }
        check (t.loadMidi (gm).isEmpty() && t.getGmToMt32(), "GM -> MT-32 activado al cargar un .mid sin SysEx del MT-32");
        t.play();
        juce::MidiBuffer midi;
        t.injectMidi (midi, bs);
        const juce::uint8 assign[] = { 0xF0, 0x41, 0x10, 0x16, 0x12, 0x10, 0x00, 0x0D, 0, 1, 2, 3, 4, 5, 6, 7, 9, 0x3E, 0xF7 };
        bool sysexOk = false, programOk = false, panOk = false, rpnOk = false;
        for (const auto m : midi)
        {
            const auto* d = m.data;
            if (m.numBytes == (int) sizeof (assign) && std::equal (assign, assign + sizeof (assign), d)) sysexOk = true;
            if (m.numBytes == 2 && d[0] == 0xC0 && d[1] == 60) programOk = true;
            if (m.numBytes == 3 && d[0] == 0xB0 && d[1] == 10 && d[2] == 27) panOk = true;
            if (m.numBytes == 3 && d[0] == 0xB0 && d[1] == 6 && d[2] == 2) rpnOk = true;
        }
        check (sysexOk && programOk && panOk && rpnOk, juce::String ("GM -> MT-32 al tocar: SysEx de canales ") + (sysexOk ? "sí" : "no") + ", programa 25 -> 60 "
                   + (programOk ? "sí" : "no") + ", paneo 100 -> 27 " + (panOk ? "sí" : "no") + ", RPN 2 semitonos " + (rpnOk ? "sí" : "no"));
        t.setGmToMt32 (false);
        juce::MidiBuffer after;
        t.injectMidi (after, bs);
        const juce::uint8 reset[] = { 0xF0, 0x41, 0x10, 0x16, 0x12, 0x7F, 0x00, 0x00, 0x01, 0x00, 0xF7 };
        bool resetOk = false;
        for (const auto m : after)
            resetOk |= m.numBytes == (int) sizeof (reset) && std::equal (reset, reset + sizeof (reset), m.data);
        check (resetOk, juce::String ("GM -> MT-32 desactivado: reset del MT-32 ") + (resetOk ? "sí" : "no"));
        t.stop();
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// rhythmtest: ritmos de usuario en MIDI (Engines/UserRhythms.h). Ida y vuelta de los patrones de fábrica, compases de vals,
// tresillo y 32 pasos, e importación de un MIDI como lo exporta un DAW (tempo en otra pista, notas desplazadas, alias GM)
int rhythmTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    const auto fromPattern = [] (const RhythmPattern& p)
    {
        UserRhythms::Rhythm r;
        r.name = p.name;
        r.clear (p.numSteps, p.stepsPerBeat);
        for (const auto& [slot, lane] : p.lanes)
            r.lanes[(size_t) slot] = lane;
        return r;
    };
    const auto roundTrip = [] (const UserRhythms::Rhythm& r, UserRhythms::Rhythm& back, juce::String& error)
    {
        juce::MemoryOutputStream out;
        if (! UserRhythms::write (r, out)) { error = "write"; return false; }
        juce::MemoryInputStream in (out.getData(), out.getDataSize(), false);
        return UserRhythms::read (in, "x", back, error);
    };
    const auto same = [] (const UserRhythms::Rhythm& a, const UserRhythms::Rhythm& b)
    {
        if (a.numSteps != b.numSteps || a.stepsPerBeat != b.stepsPerBeat || a.name != b.name) return false;
        for (size_t s = 0; s < a.lanes.size(); ++s)
        {
            // Un carril sin golpes equivale a ninguno
            const auto empty = [] (const std::string& l) { return l.find_first_not_of ('.') == std::string::npos; };
            if (empty (a.lanes[s]) != empty (b.lanes[s])) return false;
            if (! empty (a.lanes[s]) && a.lanes[s] != b.lanes[s]) return false;
        }
        return true;
    };

    // 1) Los 29 patrones de fábrica: escribir y leer da el mismo patrón (longitud, rejilla, niveles y carriles)
    int ok = 0;
    juce::String bad;
    for (const auto& p : drumPatterns())
    {
        const auto r = fromPattern (p);
        UserRhythms::Rhythm back;
        juce::String error;
        if (roundTrip (r, back, error) && same (r, back)) ++ok; else bad << p.name << " (" << error << ") ";
    }
    check (ok == (int) drumPatterns().size(), "ida y vuelta de los patrones de fábrica: " + juce::String (ok) + " de "
           + juce::String ((int) drumPatterns().size()) + (bad.isNotEmpty() ? " | " + bad : juce::String()));

    // 2) Vals (12 pasos a 4 por tiempo, 3/4), tresillo (12 a 3, en 4/4) y dos compases (32)
    {
        UserRhythms::Rhythm r, back; juce::String e;
        r.name = "Waltz test"; r.clear (12, 4); r.lanes[(size_t) DrumSlot::BD] = "x..........."; r.lanes[(size_t) DrumSlot::CH] = "....x...x...";
        check (roundTrip (r, back, e) && back.numSteps == 12 && back.stepsPerBeat == 4 && same (r, back), "vals 12/4 (compás 3/4) " + e);
        r.name = "Shuffle test"; r.clear (12, 3); r.lanes[(size_t) DrumSlot::BD] = "x.....x....."; r.lanes[(size_t) DrumSlot::SD] = "...X.....X.."; r.lanes[(size_t) DrumSlot::CH] = "x.xx.xx.xx.x";
        check (roundTrip (r, back, e) && back.numSteps == 12 && back.stepsPerBeat == 3 && same (r, back), "tresillo 12/3 (corcheas de tresillo en 4/4) " + e);
        r.name = "Two bars"; r.clear (32, 4); r.lanes[(size_t) DrumSlot::BD] = "x...x...x...x...x...x...x...x.x."; r.lanes[(size_t) DrumSlot::OH] = std::string (31, '.') + "X";
        check (roundTrip (r, back, e) && back.numSteps == 32 && same (r, back), "dos compases (32 pasos, último paso con acento) " + e);
        // Casos que solo resuelve la marca de rejilla: tresillo con golpes solo en los tiempos y segundo compás vacío
        r.name = "Beats only"; r.clear (12, 3); r.lanes[(size_t) DrumSlot::BD] = "x..x..x..x..";
        check (roundTrip (r, back, e) && back.numSteps == 12 && back.stepsPerBeat == 3 && same (r, back), "tresillo solo en los tiempos (marca de rejilla) " + e);
        r.name = "Bar one only"; r.clear (32, 4); r.lanes[(size_t) DrumSlot::BD] = "x...x...x...x..." + std::string (16, '.');
        check (roundTrip (r, back, e) && back.numSteps == 32 && same (r, back), "32 pasos con el segundo compás vacío (marca de rejilla) " + e);
    }

    // 3) Importación como de un DAW: tipo 1, tempo en la pista 0, batería en la 1 con 480 ticks por negra, notas adelantadas
    //    o retrasadas 20 ticks, alias GM (35 = bombo, 44 = charles pedal), una nota fuera del mapa (33) y velocities intermedias
    {
        juce::MidiMessageSequence tempo, drums;
        tempo.addEvent (juce::MidiMessage::tempoMetaEvent (468750), 0.0); // 128 BPM
        tempo.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
        drums.addEvent (juce::MidiMessage::textMetaEvent (3, "DAW Beat"), 0.0);
        const auto at = [&drums] (int note, double tick, int vel) { drums.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) vel), tick); drums.addEvent (juce::MidiMessage::noteOff (10, note), tick + 60.0); };
        at (35, 0.0, 120);     // bombo 1 acento, paso 0 (carril AB desde el TR-707; en los demás kits suena su bombo)
        at (38, 960.0 + 20.0, 100); // caja normal, paso 8 (retrasada 20 ticks)
        at (44, 480.0 - 20.0, 60);  // charles suave, paso 4 (adelantado)
        at (33, 240.0, 100);   // por debajo del mapa GM (35-84) -> ignorada (la 60, bongo, tiene carril desde el kit TR-727)
        drums.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (480); mf.addTrack (tempo); mf.addTrack (drums);
        juce::MemoryOutputStream out; mf.writeTo (out, 1);
        juce::MemoryInputStream in (out.getData(), out.getDataSize(), false);
        UserRhythms::Rhythm r; juce::String e;
        const auto read = UserRhythms::read (in, "fallback", r, e);
        check (read && r.name == "DAW Beat" && r.numSteps == 16 && r.stepsPerBeat == 4, "MIDI de DAW: nombre, 16 pasos, semicorcheas " + e);
        check (read && r.lanes[(size_t) DrumSlot::AB].substr (0, 1) == "X" && r.lanes[(size_t) DrumSlot::SD][8] == 'x'
               && r.lanes[(size_t) DrumSlot::CH][4] == 'o' && r.ignored == 1,
               "cuantización ±20 ticks, 35 en AB, alias GM 44, niveles por velocity (120 X, 100 x, 60 o), 1 nota ignorada (33)");
    }

    // 3b) Carriles nuevos (MT, RD, el set latino del TR-727 y AB/ES del TR-707, antes de Bass): ida y vuelta de todos los
    //     carriles de percusión (cada uno en un paso distinto: 32 carriles en 32 pasos) y lectura de las notas de la 1.1.0: 45 sigue en LT, 47 va a MT,
    //     51 a RD, 58 a QJ, 62 a CGM; el Omnichord admite los carriles separados y no el set latino
    {
        UserRhythms::Rhythm r, back; juce::String e;
        r.name = "All lanes"; r.clear (32, 4);
        for (int s = 0; s < (int) DrumSlot::Bass; ++s)
        {
            r.lanes[(size_t) s].assign (32, '.');
            r.lanes[(size_t) s][(size_t) s] = 'x';
        }
        check (roundTrip (r, back, e) && same (r, back), "ida y vuelta de los " + juce::String ((int) DrumSlot::Bass) + " carriles de percusión " + e);

        juce::MidiMessageSequence drums;
        drums.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
        const int notes[] = { 45, 47, 51, 58, 62, 60 };
        for (int k = 0; k < (int) std::size (notes); ++k)
            drums.addEvent (juce::MidiMessage::noteOn (10, notes[k], (juce::uint8) 100), k * 24.0);
        juce::MidiFile mf; mf.setTicksPerQuarterNote (96); mf.addTrack (drums);
        juce::MemoryOutputStream out; mf.writeTo (out, 0);
        juce::MemoryInputStream in (out.getData(), out.getDataSize(), false);
        UserRhythms::Rhythm old; e.clear();
        const auto read = UserRhythms::read (in, "old", old, e);
        using S = DrumSlot;
        const auto at = [&old] (S s, int step) { const auto& l = old.lanes[(size_t) s]; return l.size() > (size_t) step && l[(size_t) step] == 'x'; };
        check (read && at (S::LT, 0) && at (S::MT, 1) && at (S::RD, 2) && at (S::QJ, 3) && at (S::CGM, 4) && at (S::BGH, 5) && old.ignored == 0,
               "notas 45/47/51/58/62/60 -> LT/MT/RD/QJ/CGM/BGH " + e);
        auto omni = old;
        const auto omniOk = UserRhythms::restrict (omni, UserRhythms::spec (UserRhythms::Target::omnichord), e);
        check (omniOk && ! omni.lanes[(size_t) S::MT].empty() && omni.lanes[(size_t) S::BGH].empty() && omni.ignored == 1,
               "Omnichord: carriles separados sí, bongo no (1 nota ignorada): " + juce::String (omni.ignored) + " " + e);
    }

    // 4) Ficheros que no son ritmos
    {
        juce::MemoryInputStream junk ("not midi", 8, false);
        UserRhythms::Rhythm r; juce::String e;
        // read antes que el mensaje: el orden de evaluación de los argumentos no está definido (MSVC, de derecha a izquierda)
        auto junkOk = UserRhythms::read (junk, "j", r, e);
        check (! junkOk && e.isNotEmpty(), "fichero que no es MIDI: rechazado (" + e + ")");
        juce::MidiMessageSequence melody; melody.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0.0);
        juce::MidiFile mf; mf.setTicksPerQuarterNote (96); mf.addTrack (melody);
        juce::MemoryOutputStream out; mf.writeTo (out, 0);
        juce::MemoryInputStream in (out.getData(), out.getDataSize(), false);
        e.clear();
        junkOk = UserRhythms::read (in, "m", r, e);
        check (! junkOk && e.contains ("channel 10"), "MIDI sin canal 10: rechazado (" + e + ")");
    }

    // 5) Omnichord: los 12 ritmos de fábrica con su bajo (canal 2) van y vuelven iguales; restrict los acepta
    {
        ok = 0; bad.clear();
        for (const auto& p : omnichordPatterns())
        {
            const auto r = fromPattern (p);
            UserRhythms::Rhythm back; juce::String error;
            const auto good = roundTrip (r, back, error) && same (r, back)
                              && UserRhythms::restrict (back, UserRhythms::spec (UserRhythms::Target::omnichord), error) && back.ignored == 0;
            if (good) ++ok; else bad << p.name << " (" << error << ") ";
        }
        check (ok == (int) omnichordPatterns().size(), "Omnichord: ida y vuelta con el bajo en el canal 2: " + juce::String (ok) + " de "
               + juce::String ((int) omnichordPatterns().size()) + (bad.isNotEmpty() ? " | " + bad : juce::String()));
    }

    // 6) restrict por motor: la caja de ritmos quita el bajo; el VL-1 deja sus 3 carriles, aplana niveles, conserva los
    //    golpes simultáneos (los resuelve el motor según Poly) y rechaza el tresillo
    {
        UserRhythms::Rhythm r; juce::String e;
        r.clear (16, 4);
        r.lanes[(size_t) DrumSlot::BD] = "X...x...o...x...";
        r.lanes[(size_t) DrumSlot::RS] = "x.x.............";
        r.lanes[(size_t) DrumSlot::CH] = "x.x.x...........";
        r.lanes[(size_t) DrumSlot::SD] = "....x...........";
        r.lanes[(size_t) DrumSlot::Bass] = "r.......f.......";
        auto d = r;
        const auto drumsOk = UserRhythms::restrict (d, UserRhythms::spec (UserRhythms::Target::drums), e);
        check (drumsOk && d.lanes[(size_t) DrumSlot::Bass].empty() && d.ignored == 2, "caja de ritmos: el bajo se ignora (2 notas) " + e);
        auto v = r;
        const auto vlOk = UserRhythms::restrict (v, UserRhythms::spec (UserRhythms::Target::vl1), e);
        // Los golpes simultáneos se conservan: el motor toca uno por paso sin Poly (BD > RS > CH) y todos con Poly
        check (vlOk && v.lanes[(size_t) DrumSlot::BD] == "x...x...x...x..." && v.lanes[(size_t) DrumSlot::RS] == "x.x............."
               && v.lanes[(size_t) DrumSlot::CH] == "x.x.x..........." && v.lanes[(size_t) DrumSlot::SD].empty() && v.ignored == 3,
               "VL-1: 3 carriles, sin niveles, golpes simultáneos conservados, 3 notas ignoradas (SD y bajo): " + juce::String (v.ignored) + " " + e);
        UserRhythms::Rhythm t; t.clear (12, 3); t.lanes[(size_t) DrumSlot::BD] = "x.....x.....";
        e.clear();
        const auto tripletOk = UserRhythms::restrict (t, UserRhythms::spec (UserRhythms::Target::vl1), e);
        check (! tripletOk && e.contains ("triplet"), "VL-1: tresillo rechazado (" + e + ")");
    }

    // 7) Patrones de duraciones (VL-1, H = 16 ticks = corchea, W = 32 = negra) a semicorcheas de 8 ticks: Rock 1 llena un
    //    compás; March (2 negras) se repite hasta 16 pasos; Waltz (3 negras) da el vals de 12
    {
        using S = DrumSlot;
        const int rockLane[] = { (int) S::BD, (int) S::RS, (int) S::CH, (int) S::CH, (int) S::BD, (int) S::RS, (int) S::CH, (int) S::RS };
        const int rockTicks[] = { 16, 16, 16, 16, 16, 16, 16, 16 };
        UserRhythms::Rhythm r;
        const auto rock = UserRhythms::fromDurations (rockLane, rockTicks, 8, 8, 32, r);
        check (rock && r.numSteps == 16 && r.lanes[(size_t) S::BD] == "x.......x......." && r.lanes[(size_t) S::RS] == "..x.......x...x."
               && r.lanes[(size_t) S::CH] == "....x.x.....x...", "duraciones: Rock 1 del VL-1 en 16 semicorcheas");
        const int marchLane[] = { (int) S::BD, (int) S::CH };
        const int marchTicks[] = { 32, 32 };
        const auto march = UserRhythms::fromDurations (marchLane, marchTicks, 2, 8, 32, r);
        check (march && r.numSteps == 16 && r.lanes[(size_t) S::BD] == "x.......x......." && r.lanes[(size_t) S::CH] == "....x.......x...",
               "duraciones: March (2 tiempos) repetida hasta 16 pasos");
        const int waltzLane[] = { (int) S::BD, (int) S::CH, (int) S::CH };
        const int waltzTicks[] = { 32, 32, 32 };
        const auto waltz = UserRhythms::fromDurations (waltzLane, waltzTicks, 3, 8, 32, r);
        check (waltz && r.isWaltz() && r.lanes[(size_t) S::CH] == "....x...x...", "duraciones: Waltz en el vals de 12 pasos");
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// tuningtest: lector Scala (.scl/.kbm) con valores derivados a mano
int tuningTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    const auto et = [] (int k) { return 440.0 * std::exp2 ((k - 69) / 12.0); };
    Tuning t;
    const KoniTuning::Scope scope (t);
    const auto hz = [&] (int k) { return et (k) * KoniTuning::ratio (k); };

    // 1) Sin afinación: ratio exactamente 1
    bool exact = true;
    for (int k = 0; k < 128; ++k) exact &= KoniTuning::ratio (k) == 1.0;
    check (exact, "sin escala: ratio == 1.0 exacto en las 128 teclas");

    // 2) 12-TET escrito como .scl (cents y la octava como razón 2/1): igual a 12-TET con error < 1e-12
    juce::String scl12 = "! 12tet.scl\n12-TET\n 12\n!\n";
    for (int i = 1; i < 12; ++i) scl12 << juce::String (i * 100) << ".0\n";
    scl12 << "2/1\n";
    check (t.load (scl12, {}, {}).isEmpty(), "carga de 12tet.scl");
    double worst = 0.0;
    for (int k = 0; k < 128; ++k) worst = juce::jmax (worst, std::abs (KoniTuning::ratio (k) - 1.0));
    check (worst < 1.0e-12, "12tet.scl = 12-TET: desviación máxima " + juce::String (worst, 3));

    // 3) Mesotónico de 1/4 de coma (meanquar.scl de la especificación): E4 (64) = 5/4 sobre C4 = 261,6256 · 1,25
    const juce::String mean = "! meanquar.scl\n!\n1/4-comma meantone scale. Pietro Aaron's temperament (1523)\n 12\n!\n 76.04900\n 193.15686\n 310.26303\n"
                              " 5/4\n 503.42157\n 579.47057\n 696.57843\n 25/16\n 889.73529\n 1006.84314\n 1082.89214\n 2/1\n";
    check (t.load (mean, {}, {}).isEmpty() && t.getScaleName().startsWith ("1/4-comma"), "carga de meanquar.scl; nombre = descripción");
    const auto c4 = 440.0 * std::exp2 (-9.0 / 12.0);
    check (std::abs (hz (64) - c4 * 1.25) < 1.0e-9 && std::abs (hz (60) - c4) < 1.0e-9 && std::abs (hz (72) - 2.0 * c4) < 1.0e-9,
           "meantone: C4 " + juce::String (hz (60), 4) + ", E4 " + juce::String (hz (64), 4) + " (5/4 = " + juce::String (c4 * 1.25, 4) + "), C5 " + juce::String (hz (72), 4));
    check (std::abs (hz (55) - c4 / 2.0 * std::exp2 (696.57843 / 1200.0)) < 1.0e-9, "meantone: G3 = C3 · 2^(696,57843/1200) (octava hacia abajo)");

    // 4) 31-EDO: tecla 61 = C4 · 2^(1/31); tecla 60 + 31 = C5
    juce::String edo = "31-EDO\n31\n";
    for (int i = 1; i <= 31; ++i) edo << juce::String (i * 1200.0 / 31.0, 6) << "\n";
    check (t.load (edo, {}, "31-EDO").isEmpty(), "carga de 31-EDO");
    check (std::abs (hz (61) / c4 - std::exp2 (1.0 / 31.0)) < 1.0e-6 && std::abs (hz (91) / c4 - 2.0) < 1.0e-6,
           "31-EDO: paso " + juce::String (1200.0 * std::log2 (hz (61) / c4), 4) + " cents (38,7097), tecla 91 = " + juce::String (hz (91) / c4, 6) + " · C4");

    // 5) .kbm: diatónica de 7 notas en las teclas blancas (negras = x), A4 = 432 Hz, octava formal = grado 7
    const juce::String dia = "Ptolemy diatonic\n7\n9/8\n5/4\n4/3\n3/2\n5/3\n15/8\n2/1\n";
    const juce::String kbm = "! white keys\n12\n0\n127\n60\n69\n432.0\n7\n! map\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n";
    check (t.load (dia, kbm, "dia").isEmpty(), "carga de diatónica + .kbm");
    // A4 (69) = grado 5 = 5/3 sobre C4 => C4 = 432 · 3/5 = 259,2; E4 = 5/4 · 259,2 = 324; C5 = 518,4; C3 = 129,6
    check (std::abs (hz (69) - 432.0) < 1.0e-9 && std::abs (hz (64) - 324.0) < 1.0e-9 && std::abs (hz (72) - 518.4) < 1.0e-9 && std::abs (hz (48) - 129.6) < 1.0e-9,
           "kbm: A4 " + juce::String (hz (69), 4) + " (432), E4 " + juce::String (hz (64), 4) + " (324), C5 " + juce::String (hz (72), 4) + " (518,4), C3 " + juce::String (hz (48), 4) + " (129,6)");
    check (t.isFiltered (61) && t.isFiltered (70) && ! t.isFiltered (60) && ! t.isFiltered (71), "kbm: negras sin mapear (x) se filtran; blancas no");
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100), 0);
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 1);
    t.filterNotes (midi);
    int ons = 0; for (const auto m : midi) ons += m.getMessage().isNoteOn() ? 1 : 0;
    t.reset();
    juce::MidiBuffer offs;
    offs.addEvent (juce::MidiMessage::noteOff (1, 61), 0);
    t.filterNotes (offs); // la escala ya no está, pero el note-off de la tecla quitada también se quita
    check (ons == 1 && offs.getNumEvents() == 0, "filterNotes: quita el note-on de la tecla x y su note-off aunque la escala cambie");
    check (KoniTuning::ratio (64) == 1.0, "reset: vuelve a 12-TET exacto");

    // 6) Errores
    check (t.load ("bad\nseven\n", {}, {}).isNotEmpty(), "rechaza un número de notas no numérico");
    check (t.load ("neg\n1\n-3/2\n", {}, {}).isNotEmpty(), "rechaza una razón negativa");
    check (t.load ("short\n3\n100.0\n", {}, {}).isNotEmpty(), "rechaza una escala con menos grados de los anunciados");
    check (t.load (dia, "12\n0\n127\n60\n69\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\nx\n", {}).isNotEmpty(), "rechaza una nota de referencia sin mapear");
    check (KoniTuning::ratio (64) == 1.0, "tras un error, la afinación anterior sigue (12-TET)");
    std::printf ("%d fallos\n", fails);
    return fails;
}

// sattest: media banda 2x de la saturación por voz (sin la curva): ganancia, retardo, rechazo de imágenes y de aliasing
// eqtest: EQ plano, salida de 0 a +6 dB; tras 960 muestras (20 ms a 48 kHz) la ganancia debe ser 6·(1 - e^-1) = 3,7927 dB
// con cualquier tamaño de bloque (antes, con bloques de 16 se aplicaba el coeficiente de 32: 5,19 dB, τ = 10 ms)
int eqTest()
{
    int fails = 0;
    const auto expected = 6.0 * (1.0 - std::exp (-1.0));
    for (const int block : { 7, 16, 32, 128 })
    {
        Equalizer eq;
        eq.prepare (48000.0);
        Eq::Settings flat, loud;
        loud.outputDb = 6.0;
        juce::AudioBuffer<float> buf (2, block);
        buf.clear();
        eq.process (buf, flat); // fija el estado inicial (0 dB)
        float last = 0.0f;
        for (int done = 0; done < 960; done += block)
        {
            const auto n = juce::jmin (block, 960 - done);
            juce::AudioBuffer<float> b (2, n);
            for (int ch = 0; ch < 2; ++ch) juce::FloatVectorOperations::fill (b.getWritePointer (ch), 1.0f, n);
            eq.process (b, loud);
            last = b.getSample (0, n - 1);
        }
        // La ganancia del último tramo es la del suavizado tras 960 muestras (se actualiza al empezar cada tramo)
        const auto db = 20.0 * std::log10 ((double) last);
        const auto ok = std::abs (db - expected) < 0.15;
        std::printf ("%s bloques de %3d: %.3f dB a los 20 ms (esperado %.3f)\n", ok ? "OK   " : "FALLO", block, db, expected);
        if (! ok) ++fails;
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// comptest: entrada continua (estímulo del detector) a -12 y -6 dB, umbral -30 dB, rodilla 0, ataque 1 ms, liberación 100 ms,
// 1 s por nivel a 48 kHz: ratio medido = 6 dB / (salida(-6) - salida(-12)) frente al del mando, en VCA y FET (realimentado;
// antes daba 2 - 1/R). Estabilidad: FET con ataque de 20 µs y ratio 20, la salida en régimen no oscila
int compTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    constexpr double fs = 48000.0;
    const auto run = [] (Compressor& c, const Compressor::Settings& st, float levelDb, int samples)
    {
        juce::AudioBuffer<float> b (2, 256);
        float last = 0.0f, lo = 1.0e9f, hi = -1.0e9f;
        const auto x = std::pow (10.0f, levelDb / 20.0f);
        for (int done = 0; done < samples; done += 256)
        {
            for (int ch = 0; ch < 2; ++ch) juce::FloatVectorOperations::fill (b.getWritePointer (ch), x, 256);
            c.process (b, nullptr, st);
            for (int i = 0; i < 256; ++i)
                if (done + i >= samples - 4800) { lo = std::min (lo, b.getSample (0, i)); hi = std::max (hi, b.getSample (0, i)); }
            last = b.getSample (0, 255);
        }
        return std::array<float, 3> { 20.0f * std::log10 (last), lo, hi };
    };
    for (const int mode : { (int) Compressor::vca, (int) Compressor::fet })
        for (const float ratio : { 4.0f, 10.0f, 20.0f })
        {
            Compressor c;
            c.prepare (fs);
            Compressor::Settings st;
            st.mode = mode; st.thresholdDb = -30.0f; st.ratio = ratio; st.kneeDb = 0.0f; st.attackMs = 1.0f; st.releaseMs = 100.0f;
            const auto a = run (c, st, -12.0f, 48000)[0];
            const auto b = run (c, st, -6.0f, 48000)[0];
            const auto measured = 6.0f / (b - a);
            check (std::abs (measured / ratio - 1.0f) < 0.01f, juce::String (mode == Compressor::fet ? "FET" : "VCA") + " mando "
                   + juce::String (ratio, 0) + ":1, medido " + juce::String (measured, 3) + ":1");
        }
    {
        Compressor c;
        c.prepare (fs);
        Compressor::Settings st;
        st.mode = Compressor::fet; st.thresholdDb = -30.0f; st.ratio = 20.0f; st.kneeDb = 0.0f; st.attackMs = 0.02f; st.releaseMs = 50.0f;
        const auto r = run (c, st, -6.0f, 24000);
        const auto ripple = 20.0f * std::log10 (r[2] / juce::jmax (1.0e-9f, r[1]));
        check (std::isfinite (r[0]) && ripple < 0.01f, "FET 20:1, ataque 20 µs: salida " + juce::String (r[0], 2) + " dB, rizado en régimen "
               + juce::String (ripple, 4) + " dB");
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

int satTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    constexpr double fs = 48000.0, pi = juce::MathConstants<double>::pi;
    // Amplitud y fase de una componente f en x (correlación con ventana de Hann sobre la segunda mitad: transitorio fuera)
    const auto tone = [] (const std::vector<double>& x, double f, double rate)
    {
        const auto n0 = x.size() / 2, n = x.size() - n0;
        std::complex<double> acc {}; double wsum = 0.0;
        for (size_t i = 0; i < n; ++i)
        {
            const auto w = 0.5 - 0.5 * std::cos (2.0 * pi * (double) i / (double) n);
            acc += w * x[n0 + i] * std::exp (std::complex<double> (0.0, -2.0 * pi * f * (double) (n0 + i) / rate));
            wsum += w;
        }
        return 2.0 * acc / wsum;
    };
    // 1) Subir y bajar: plano en la banda útil
    for (const auto f : { 100.0, 1000.0, 10000.0, 18000.0, 20000.0 })
    {
        VoiceSat::Upsampler2x up; VoiceSat::Downsampler2x down;
        std::vector<double> y;
        for (int i = 0; i < 48000; ++i)
        {
            const auto [e, o] = up.process (std::sin (2.0 * pi * f * i / fs));
            y.push_back (down.process (e, o));
        }
        const auto c = tone (y, f, fs);
        const auto delay = -std::arg (c * std::exp (std::complex<double> (0.0, pi / 2.0))) / (2.0 * pi * f) * fs; // sin = fase -π/2
        check (std::abs (20.0 * std::log10 (std::abs (c))) < 0.01, juce::String (f, 0) + " Hz: ganancia " + juce::String (20.0 * std::log10 (std::abs (c)), 4)
               + " dB, retardo " + juce::String (delay, 2) + " muestras");
    }
    // 2) Imagen del interpolador: 15 kHz -> su imagen en 48 - 15 = 33 kHz (a 96 kHz) debe quedar <= -99 dB
    {
        VoiceSat::Upsampler2x up; std::vector<double> y;
        for (int i = 0; i < 48000; ++i) { const auto [e, o] = up.process (std::sin (2.0 * pi * 15000.0 * i / fs)); y.push_back (e); y.push_back (o); }
        const auto img = std::abs (tone (y, 33000.0, 2.0 * fs)) / std::abs (tone (y, 15000.0, 2.0 * fs));
        check (20.0 * std::log10 (img) < -95.0, "imagen de 15 kHz en 33 kHz: " + juce::String (20.0 * std::log10 (img), 1) + " dB");
    }
    // 3) Diezmador: un tono de 30 kHz a 96 kHz se plegaría a 18 kHz; debe quedar <= -99 dB respecto a uno de 18 kHz
    {
        const auto run = [&] (double f)
        {
            VoiceSat::Downsampler2x down; std::vector<double> y;
            for (int i = 0; i < 48000; ++i)
                y.push_back (down.process (std::sin (2.0 * pi * f * (2 * i) / (2.0 * fs)), std::sin (2.0 * pi * f * (2 * i + 1) / (2.0 * fs))));
            return std::abs (tone (y, 18000.0, fs));
        };
        const auto rej = run (30000.0) / run (18000.0);
        check (20.0 * std::log10 (rej) < -95.0, "30 kHz plegado a 18 kHz: " + juce::String (20.0 * std::log10 (rej), 1) + " dB");
    }
    // 4) Volcado para medir aliasing fuera (KONI_SATDUMP=fichero): seno de C4 a 0,5 de pico, Hard, 24 dB, 72000 muestras
    if (const auto dumpPath = juce::SystemStats::getEnvironmentVariable ("KONI_SATDUMP", {}); dumpPath.isNotEmpty())
    {
        VoiceSat::Channel ch; ch.reset (VoiceSat::hard);
        const auto g = std::pow (10.0, 24.0 / 20.0), f0 = 440.0 * std::pow (2.0, -9.0 / 12.0);
        juce::File (dumpPath).deleteFile();
        juce::FileOutputStream out { juce::File (dumpPath) };
        for (int i = 0; i < 72000; ++i)
            out.writeFloat (ch.process (VoiceSat::hard, (float) (0.5 * std::sin (2.0 * pi * f0 * i / fs)), g, VoiceSat::makeup (VoiceSat::hard, g), 1.0f, 0.999f));
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}
// schedtest: planificador de las notas del agente (Source/Agent/AgentScheduler.h) a 44,1/48/96 kHz y bloques de 64/128/512,
// sin temporizadores. Las posiciones esperadas se calculan con enteros, aparte del planificador: entrega en la muestra
// exacta (también a 1, 7 y 31 muestras de otra nota), orden note-off antes que note-on, redisparo de la misma altura,
// secuencia larga en beats sin deriva, cancelación, capacidad y origen
int schedTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    struct Got { juce::int64 at; bool on; int note; };
    // Corre el planificador bloque a bloque hasta 'total' muestras; 'atBlock' se llama antes de cada bloque (programar, cancelar)
    const auto run = [] (AgentScheduler& s, double fs, int block, juce::int64 total, const std::function<void (int)>& atBlock)
    {
        std::vector<Got> got;
        juce::MidiBuffer midi;
        int b = 0;
        for (juce::int64 pos = 0; pos < total; pos += block, ++b)
        {
            atBlock (b);
            midi.clear();
            s.process (midi, block, fs, (juce::uint64) pos);
            for (const auto m : midi)
                got.push_back ({ pos + m.samplePosition, m.getMessage().isNoteOn(), m.getMessage().getNoteNumber() });
        }
        return got;
    };
    const auto find = [] (const std::vector<Got>& got, int note, bool on, int nth = 0)
    {
        for (const auto& g : got)
            if (g.note == note && g.on == on && nth-- == 0)
                return g.at;
        return (juce::int64) -1;
    };

    for (const int ifs : { 44100, 48000, 96000 })
        for (const int block : { 64, 128, 512 })
        {
            const auto fs = (double) ifs;
            const juce::String tag = juce::String (ifs) + " Hz, bloque " + juce::String (block) + ": ";
            // 1) Notas a 1, 7 y 31 muestras de A (0,25 s); el play llega en el bloque 3: origen = 3 · bloque
            {
                AgentScheduler s;
                const juce::int64 origin = 3 * block, a = origin + ifs / 4; // 0,25 s = fs/4 muestras exactas (fs múltiplo de 4)
                std::vector<AgentScheduler::Note> notes { { 60, 100, 0.25, 0.1 } };
                const int gaps[] = { 1, 7, 31 };
                for (int k = 0; k < 3; ++k)
                    notes.push_back ({ 61 + k, 100, 0.25 + gaps[k] / fs, 0.1 });
                const auto got = run (s, fs, block, ifs, [&] (int b) { if (b == 3) s.schedule (7u, notes); });
                auto exact = find (got, 60, true) == a && find (got, 60, false) == a + (juce::int64) std::llround (0.1 * fs);
                for (int k = 0; k < 3; ++k)
                    exact = exact && find (got, 61 + k, true) == a + gaps[k];
                check (exact && s.originOf (7u) == origin, tag + "A en la muestra " + juce::String (find (got, 60, true) - origin)
                       + " del origen; B a +1, +7, +31: " + juce::String (find (got, 61, true) - a) + ", " + juce::String (find (got, 62, true) - a)
                       + ", " + juce::String (find (got, 63, true) - a) + "; origen " + juce::String (s.originOf (7u)));
            }
            // 2) Misma altura: solapada (redisparo, suena hasta el final de la última) y contigua (off antes que on)
            {
                AgentScheduler s;
                std::vector<AgentScheduler::Note> notes { { 70, 100, 0.5, 0.2 }, { 70, 90, 0.6, 0.2 }, { 72, 100, 0.9, 0.1 }, { 72, 100, 1.0, 0.1 } };
                const auto got = run (s, fs, block, 2 * ifs, [&] (int b) { if (b == 0) s.schedule (1u, notes); });
                const auto t = [ifs] (int tenths) { return (juce::int64) ifs * tenths / 10; };
                const auto offs70 = std::count_if (got.begin(), got.end(), [] (const Got& g) { return g.note == 70 && ! g.on; });
                const auto redisparo = find (got, 70, true, 1) == t (6) && find (got, 70, false, 0) == t (6) && find (got, 70, false, 1) == t (8) && offs70 == 2;
                juce::int64 iOff = -1, iOn = -1;
                for (size_t i = 0; i < got.size(); ++i)
                    if (got[i].note == 72 && got[i].at == t (10))
                        (got[i].on ? iOn : iOff) = (juce::int64) i;
                check (redisparo && iOff >= 0 && iOn > iOff, tag + "redisparo de 70 en 0,6 s (off+on), un solo off final en 0,8 s; 72 contiguas: off antes que on en 1,0 s");
            }
            // 3) Secuencia larga en beats: semicorcheas a 128 BPM durante 30 s (256 notas), como las convierte el servidor
            //    (t = 60 / bpm · beat). Esperado con enteros: round(fs · 15 · k / 128)
            {
                AgentScheduler s;
                std::vector<AgentScheduler::Note> notes;
                for (int k = 0; k < 256; ++k)
                    notes.push_back ({ 36 + k % 48, 100, 60.0 / 128.0 * (k / 4.0), 60.0 / 128.0 * 0.1 });
                std::vector<Got> got;
                const auto okSched = s.canSchedule (256);
                got = run (s, fs, block, (juce::int64) 31 * ifs, [&] (int b) { if (b == 0) s.schedule (2u, notes); });
                juce::int64 worst = 0;
                int ons = 0;
                for (const auto& g : got)
                    if (g.on)
                    {
                        const auto k = (juce::int64) ons++;
                        const auto num = (juce::int64) ifs * 15 * k;
                        const auto want = (2 * num + 128) / 256; // round(num / 128), num >= 0
                        worst = std::max (worst, std::abs (g.at - want));
                    }
                check (okSched && ons == 256 && worst == 0, tag + "256 semicorcheas a 128 BPM en 30 s: " + juce::String (ons) + " notas, error máximo "
                       + juce::String (worst) + " muestras");
            }
        }

    // 4) Cancelación: una nota sonando (0,1-2,1 s) y otra futura (1,0 s); cancelar en el bloque de 0,5 s
    {
        AgentScheduler s;
        const double fs = 48000.0;
        const int block = 480;
        std::vector<AgentScheduler::Note> notes { { 60, 100, 0.1, 2.0 }, { 64, 100, 1.0, 0.5 } };
        const auto got = run (s, fs, block, 3 * 48000, [&] (int b) { if (b == 0) s.schedule (1u, notes); if (b == 50) s.cancel(); });
        const auto off60 = find (got, 60, false);
        check (off60 == 50 * block && find (got, 64, true) < 0 && find (got, 60, false, 1) < 0 && s.idle(),
               "cancelar: la nota que sonaba se suelta en el bloque de la cancelación (muestra " + juce::String (off60)
               + "), la futura no suena y no queda nada pendiente");
    }
    // 5) Capacidad: 512 notas pendientes; una más se rechaza entera antes de sonar
    {
        AgentScheduler s;
        std::vector<AgentScheduler::Note> notes (513, AgentScheduler::Note { 60, 100, 1.0, 0.1 });
        const auto rejected = ! s.schedule (1u, notes);
        notes.resize (512);
        const auto accepted = s.schedule (2u, notes);
        check (rejected && accepted && ! s.canSchedule (1), "capacidad: 513 notas rechazadas, 512 aceptadas, después ninguna más");
    }
    // 6) Origen: un segundo play toma su propio origen; originOf de otro número = -1
    {
        AgentScheduler s;
        std::vector<AgentScheduler::Note> notes { { 60, 100, 0.0, 0.1 } };
        run (s, 48000.0, 256, 48000, [&] (int b) { if (b == 2) s.schedule (5u, notes); if (b == 9) s.schedule (6u, notes); });
        check (s.originOf (6u) == 9 * 256 && s.originOf (5u) == -1, "origen del último play: " + juce::String (s.originOf (6u)) + " (bloque 9 de 256)");
    }
    const auto ons = [] (const std::vector<Got>& got) { return (int) std::count_if (got.begin(), got.end(), [] (const Got& g) { return g.on; }); };
    // 7) reset con la nota aún en la cola (antes del primer process): no suena nada y los créditos vuelven a 0
    {
        AgentScheduler s;
        std::vector<AgentScheduler::Note> notes { { 60, 100, 0.2, 0.1 } };
        s.schedule (1u, notes);
        s.reset();
        const auto got = run (s, 48000.0, 480, 48000, [] (int) {});
        check (ons (got) == 0 && s.reservedEvents() == 0 && s.idle(), "reset con la nota en la cola: " + juce::String (ons (got))
               + " note-on, créditos " + juce::String (s.reservedEvents()));
    }
    // 8) reset en el bloque de 0,5 s con 60 sonando (0,1-2,1 s) y 64 pendiente (1,0 s); 67 programada justo después del reset
    //    (mismo bloque, antes del process) y 69 un bloque más tarde: 60 se suelta una vez, 64 no suena, 67 y 69 sí, en su muestra
    {
        AgentScheduler s;
        const int block = 480;
        std::vector<AgentScheduler::Note> notes { { 60, 100, 0.1, 2.0 }, { 64, 100, 1.0, 0.5 } }, n67 { { 67, 100, 0.1, 0.2 } }, n69 { { 69, 100, 0.1, 0.2 } };
        const auto got = run (s, 48000.0, block, 3 * 48000, [&] (int b)
        {
            if (b == 0) s.schedule (1u, notes);
            if (b == 50) { s.reset(); s.schedule (2u, n67); }
            if (b == 51) s.schedule (3u, n69);
        });
        const auto off60 = find (got, 60, false);
        const auto ok = off60 == 50 * block && find (got, 60, false, 1) < 0 && find (got, 64, true) < 0
                        && find (got, 67, true) == 50 * block + 4800 && find (got, 67, false) == 50 * block + 4800 + 9600
                        && find (got, 69, true) == 51 * block + 4800 && s.reservedEvents() == 0 && s.idle();
        check (ok, "reset: 60 se suelta en " + juce::String (off60) + " (una vez), 64 no suena, 67 (tras el reset) en "
               + juce::String (find (got, 67, true)) + ", 69 en " + juce::String (find (got, 69, true)) + "; créditos " + juce::String (s.reservedEvents()));
    }
    // 9) cancelar con la cola de comandos llena: el corte no pasa por la cola
    {
        AgentScheduler s;
        std::vector<AgentScheduler::Note> one { { 60, 100, 0.5, 0.1 } };
        int accepted = 0;
        while (s.schedule ((juce::uint32) accepted + 1, one))
            ++accepted;
        s.cancel();
        auto got = run (s, 48000.0, 480, 48000, [] (int) {});
        const auto silent = ons (got) == 0 && s.reservedEvents() == 0;
        got = run (s, 48000.0, 480, 48000, [&] (int b) { if (b == 0) s.schedule (9999u, one); });
        check (accepted > 0 && silent && ons (got) == 1, "cancelar con la cola llena (" + juce::String (accepted)
               + " plays aceptados): nada suena, créditos a 0, el siguiente play suena");
    }
    // 10) Saturación concurrente: un hilo programa lotes al azar sin pausa y otro procesa bloques. Cada nota aceptada da
    //     exactamente un note-on, los lotes rechazados ninguno, cada note-on tiene su note-off y los créditos vuelven a 0
    {
        AgentScheduler s;
        std::atomic<bool> done { false };
        int acceptedNotes = 0, rejected = 0, attempts = 0;
        std::thread producer ([&]
        {
            juce::Random r (0x5EED);
            std::vector<AgentScheduler::Note> batch;
            for (attempts = 0; attempts < 200000; ++attempts)
            {
                batch.clear();
                const auto n = 1 + r.nextInt (64);
                for (int k = 0; k < n; ++k)
                    batch.push_back ({ 36 + r.nextInt (48), 100, r.nextDouble() * 0.05, 0.001 + r.nextDouble() * 0.02 });
                if (s.schedule ((juce::uint32) attempts + 1, batch))
                    acceptedNotes += n;
                else
                    ++rejected;
            }
            done = true;
        });
        int onCount = 0;
        std::array<int, 128> balance {};
        juce::MidiBuffer midi;
        for (juce::int64 pos = 0; ! (done && s.idle() && s.reservedEvents() == 0); pos += 64)
        {
            midi.clear();
            s.process (midi, 64, 48000.0, (juce::uint64) pos);
            for (const auto m : midi)
            {
                const auto msg = m.getMessage();
                balance[(size_t) msg.getNoteNumber()] += msg.isNoteOn() ? 1 : -1;
                onCount += msg.isNoteOn() ? 1 : 0;
            }
        }
        producer.join();
        const auto balanced = std::all_of (balance.begin(), balance.end(), [] (int b) { return b == 0; });
        // Tardíos: un play leído a medias (inicio en un bloque, notas en el siguiente) entregaría sus notas antes del bloque
        check (rejected > 0 && onCount == acceptedNotes && balanced && s.reservedEvents() == 0 && s.lateEventCount() == 0,
               "concurrente, " + juce::String (attempts) + " lotes: " + juce::String (acceptedNotes) + " notas aceptadas, "
               + juce::String (onCount) + " note-on, " + juce::String (rejected) + " lotes rechazados; on/off equilibrados: "
               + (balanced ? "sí" : "no") + "; créditos " + juce::String (s.reservedEvents()) + "; tardíos "
               + juce::String (s.lateEventCount()));
    }
    // 11) Play entero o nada: lotes de 64 notas que empiezan en 0 s (en la primera muestra del bloque que recibe el inicio)
    //     contra bloques de 16 muestras. Si el hilo de audio leyera el inicio sin sus notas, estas llegarían en un bloque
    //     posterior con su muestra ya pasada (tardías)
    {
        AgentScheduler s;
        std::atomic<bool> done { false };
        int accepted = 0;
        std::thread producer ([&]
        {
            std::vector<AgentScheduler::Note> batch;
            for (int k = 0; k < 64; ++k)
                batch.push_back ({ 36 + k, 100, 0.0, 0.0005 });
            for (juce::uint32 a = 1; accepted < 2000; ++a) // espera hueco (créditos) en vez de rechazar
                if (s.schedule (a, batch))
                    ++accepted;
                else
                    std::this_thread::yield();
            done = true;
        });
        juce::MidiBuffer midi;
        for (juce::int64 pos = 0; ! (done && s.idle() && s.reservedEvents() == 0); pos += 16)
        {
            midi.clear();
            s.process (midi, 16, 48000.0, (juce::uint64) pos);
        }
        producer.join();
        check (accepted == 2000 && s.lateEventCount() == 0,
               "plays de 64 notas en 0 s contra bloques de 16: " + juce::String (accepted) + " aceptados, "
               + juce::String (s.lateEventCount()) + " eventos tardíos (debe ser 0)");
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// calctest: calculadora del VL-1 (Source/Engines/VL1Calculator.h). Los tres casos de CCalculator::Test() del emulador de
// PolyValens, constante K, %, raíz, memoria, error por desbordamiento y por división entre 0, y el 0 a la izquierda
int calcTest()
{
    int fails = 0;
    using C = VL1Calculator;
    // Teclas como texto: cifras, . + - * / = ; r raíz, % porcentaje, p M+, m M-, R MR, c C, a AC, n +/-
    const auto run = [] (const char* keys)
    {
        C calc;
        for (const char* k = keys; *k != 0; ++k)
        {
            const auto ch = *k;
            int key = -1;
            if (ch >= '0' && ch <= '9') key = C::digit0 + (ch - '0');
            else switch (ch)
            {
                case '.': key = C::dot; break;          case '+': key = C::add; break;
                case '-': key = C::subtract; break;     case '*': key = C::multiply; break;
                case '/': key = C::divide; break;       case '=': key = C::equals; break;
                case 'r': key = C::keyTempoUp; break;   case '%': key = C::keyTempoDown; break;
                case 'p': key = C::keyOneKey; break;    case 'm': key = C::keyAutoPlay; break;
                case 'R': key = C::keyMusic; break;     case 'c': key = C::keyDel; break;
                case 'a': key = C::keyReset; break;     case 'n': key = C::plusMinus; break;
                default: break;
            }
            calc.input (key);
        }
        const auto& d = calc.display();
        return juce::String (calc.error() ? "E" : "") + (calc.memory() ? "M" : "") + (calc.constant() ? "K" : "")
             + (d.sign == '-' ? "-" : "") + juce::String (d.body);
    };
    const auto check = [&fails, &run] (const char* keys, const char* expected)
    {
        const auto got = run (keys);
        const auto ok = got == expected;
        std::printf ("%s %-22s -> %-12s (esperado %s)\n", ok ? "OK   " : "FALLO", keys, got.toRawUTF8(), expected);
        if (! ok) ++fails;
    };
    check ("53+123-63=", "113");                 // CCalculator::Test()
    check ("23-56*963=", "-31779");              // ídem
    check ("56*3-89/5.2+63=", "78.192307");      // ídem (8 cifras, truncado)
    check ("05", "5");                           // 0 a la izquierda sustituido
    check ("1.2.3", "1.23");                     // segundo punto ignorado
    check ("123456789", "12345678");             // 8 cifras como máximo
    check ("3++5=", "K8");                       // constante: 5 + 3
    check ("3++5==", "K11");                     // otra vez + 3
    check ("2**4=", "K8");                       // constante ×2: 2 · 4
    check ("200*5%", "10");                      // porcentaje
    check ("9r", "3");                           // raíz
    check ("2r", "1.4142135");                   // raíz truncada a 8 cifras
    check ("5p3pR", "M8");                       // M+ M+ MR
    check ("5p2m", "M2");                        // M+ M- (muestra el último número)
    check ("5p2mR", "M3");                       // memoria 5 - 2
    check ("5/0=", "E0.0000000");                // división entre 0 (con error no se quitan los ceros, como la referencia)
    check ("99999999+1=", "E1.0000000");         // desbordamiento: 10^8 / 10^8, sin quitar ceros (8 cifras en pantalla)
    check ("99999999+1=c+", "1");                // C borra el error; un operador quita los ceros
    check ("4n", "-4");                          // +/-
    check ("12+34a", "0");                       // AC
    check ("12+34c", "0");                       // C borra el segundo número
    return fails == 0 ? 0 : 1;
}

// monotest: filtro Mono / Legato (Source/Midi/MonoNoteFilter.h). Pila de prioridad a la última nota; All Notes Off (CC 123)
// y All Sound Off (CC 120) la vacían: soltar después la tecla que sonaba no debe volver a disparar la anterior
int monoTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    // Pasa una secuencia de mensajes (uno por bloque) y devuelve lo que sale, como texto
    const auto run = [] (std::initializer_list<juce::MidiMessage> msgs)
    {
        MonoNoteFilter f;
        f.prepare();
        juce::StringArray got;
        for (const auto& m : msgs)
        {
            juce::MidiBuffer b;
            b.addEvent (m, 0);
            f.process (b, MonoNoteFilter::last); // prioridad a la última nota (Key Priority = Last)
            for (const auto e : b)
            {
                const auto o = e.getMessage();
                got.add (o.isNoteOn() ? "on " + juce::String (o.getNoteNumber()) : o.isNoteOff() ? "off " + juce::String (o.getNoteNumber())
                                                                                              : "cc " + juce::String (o.getControllerNumber()));
            }
        }
        return got.joinIntoString (", ");
    };
    using M = juce::MidiMessage;
    const auto legato = run ({ M::noteOn (1, 60, (juce::uint8) 100), M::noteOn (1, 64, (juce::uint8) 100), M::noteOff (1, 64) });
    check (legato == "on 60, on 64, on 60", "prioridad a la última: C4, E4, soltar E4 -> vuelve C4 (" + legato + ")");
    const auto cc123 = run ({ M::noteOn (1, 60, (juce::uint8) 100), M::noteOn (1, 64, (juce::uint8) 100), M::allNotesOff (1), M::noteOff (1, 64) });
    check (cc123 == "on 60, on 64, cc 123", "CC 123 vacía la pila: soltar E4 después no redispara C4 (" + cc123 + ")");
    const auto cc120 = run ({ M::noteOn (1, 60, (juce::uint8) 100), M::noteOn (1, 64, (juce::uint8) 100), M::allSoundOff (1), M::noteOff (1, 64) });
    check (cc120 == "on 60, on 64, cc 120", "CC 120 igual (" + cc120 + ")");
    const auto after = run ({ M::noteOn (1, 60, (juce::uint8) 100), M::allNotesOff (1), M::noteOn (1, 67, (juce::uint8) 100), M::noteOff (1, 67) });
    check (after == "on 60, cc 123, on 67, off 67", "tras CC 123 la pila vuelve a funcionar (" + after + ")");
    std::printf ("%d fallos\n", fails);
    return fails;
}

// taptest: el reloj de AudioTap (seqlock) con un escritor y un lector a la vez y sin pausas. Cada bloque k escribe campos
// ligados entre sí (bpm = k, ppq = 2k, timeSamples = 3k, tempoBpm = k + 0,5, latencySamples = k mod 100000, frame = 16k);
// una copia mezclada de dos bloques rompería el invariante. Sin TSan en MSVC: la ausencia de carrera de datos se sostiene
// por construcción (todo acceso compartido es atómico), y esta prueba comprueba la coherencia de las copias
int tapTest()
{
    int fails = 0;
    const auto check = [&fails] (bool ok, const juce::String& what)
    {
        std::printf ("%s %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
        if (! ok) ++fails;
    };
    AudioTap tap (48000.0);
    juce::AudioBuffer<float> block (2, 16);
    block.clear();
    constexpr juce::int64 blocks = 2000000;
    std::atomic<bool> done { false };
    std::thread writer ([&]
    {
        for (juce::int64 k = 0; k < blocks; ++k)
        {
            AudioTap::Clock c;
            c.hasBpm = c.hasPpq = c.hasTime = c.playing = true;
            c.bpm = (double) k;
            c.ppq = 2.0 * (double) k;
            c.timeSamples = 3 * k;
            c.tempoBpm = (double) k + 0.5;
            c.latencySamples = (int) (k % 100000);
            tap.push (block, c);
        }
        done = true;
    });
    juce::int64 copies = 0, bad = 0, invalid = 0, last = -1, backwards = 0;
    while (! done)
    {
        const auto c = tap.clock();
        if (! c.valid) { ++invalid; continue; }
        ++copies;
        const auto k = (juce::int64) c.bpm;
        const auto coherent = c.ppq == 2.0 * (double) k && c.timeSamples == 3 * k && c.tempoBpm == (double) k + 0.5
                              && c.latencySamples == (int) (k % 100000) && c.frame == (juce::uint64) (16 * k) && c.blockSize == 16;
        bad += coherent ? 0 : 1;
        backwards += k < last ? 1 : 0; // un escritor: el bloque leído no retrocede
        last = k;
    }
    writer.join();
    const auto lastClock = tap.clock();
    check (copies > 1000 && bad == 0 && backwards == 0 && lastClock.bpm == (double) (blocks - 1),
           juce::String (blocks) + " bloques escritos, " + juce::String (copies) + " copias leídas a la vez: " + juce::String (bad)
           + " incoherentes, " + juce::String (backwards) + " hacia atrás, " + juce::String (invalid) + " sin copia estable");

    // Datos frente al escritor: cada muestra vale su posición (módulo 2^20, exacto en float). Se lee a la vez en el borde más
    // antiguo (start = escrito - capacidad, lo que antes se aceptaba, y el borde nuevo, escrito - capacidad + 1 s): todo lo
    // devuelto debe ser la muestra de su posición, nunca audio nuevo en una posición antigua
    {
        AudioTap data (48000.0);
        const auto cap = (juce::uint64) data.capacityFrames(), guard = (juce::uint64) 48000;
        std::atomic<bool> stop { false };
        // El lector solo acepta una lectura si el escritor no avanza mientras copia: cuántas salen depende de cómo reparta el
        // sistema los dos hilos. Por eso el escritor sigue hasta que haya bastantes (tope: 100 veces los bloques mínimos)
        constexpr juce::int64 enough = 100;
        constexpr int minBlocks = 40000, maxBlocks = 100 * minBlocks;
        std::atomic<juce::int64> accepted { 0 };
        std::thread w ([&]
        {
            juce::AudioBuffer<float> b (2, 512);
            juce::uint64 frame = 0;
            for (int k = 0; k < minBlocks || (accepted <= enough && k < maxBlocks); ++k)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const auto v = (float) ((frame + (juce::uint64) i) & 0xFFFFF);
                    b.setSample (0, i, v);
                    b.setSample (1, i, v);
                }
                data.pushEngine (b);
                data.push (b, {});
                frame += 512;
            }
            stop = true;
        });
        juce::int64 reads = 0, wrong = 0, oldEdgeAccepted = 0;
        while (! stop)
        {
            const auto end = data.framesWritten();
            if (end < cap + guard)
                continue;
            for (const auto start : { end - cap, end - cap + guard + 1 })
            {
                const auto got = data.range (start, 4096);
                ++reads;
                if (got.getNumSamples() == 0)
                    continue;
                ++accepted;
                oldEdgeAccepted += start == end - cap ? 1 : 0;
                for (int i = 0; i < got.getNumSamples(); ++i)
                    wrong += got.getSample (0, i) == (float) ((start + (juce::uint64) i) & 0xFFFFF) ? 0 : 1;
            }
        }
        w.join();
        check (accepted > enough && wrong == 0 && oldEdgeAccepted == 0,
               "lecturas en el borde antiguo a la vez que se escribe: " + juce::String (reads) + " pedidas, " + juce::String (accepted.load())
               + " devueltas, " + juce::String (wrong) + " muestras de otra posición; en escrito - capacidad: "
               + juce::String (oldEdgeAccepted) + " devueltas (debe ser 0: el escritor puede estar ahí)");
    }
    std::printf ("%d fallos\n", fails);
    return fails;
}

// Fórmulas de Math Models (Resources/formulas): el analizador SVG de JUCE debe leer lo que escribe matplotlib (glifos como
// <use> de trazados). Cada SVG se pinta a PNG en outDir (escala 2) y se comprueba que tiene tamaño y píxeles pintados
int formulaTest (const juce::File& dir, const juce::File& outDir)
{
    juce::ScopedJuceInitialiser_GUI init;
    outDir.createDirectory();
    auto failures = 0, count = 0;
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.svg"))
    {
        ++count;
        auto d = juce::Drawable::createFromImageFile (f);
        const auto b = d != nullptr ? d->getDrawableBounds() : juce::Rectangle<float>();
        auto painted = 0;
        if (! b.isEmpty())
        {
            juce::Image img (juce::Image::ARGB, (int) std::ceil (b.getWidth() * 2.0f), (int) std::ceil (b.getHeight() * 2.0f), true);
            {
                juce::Graphics g (img);
                d->drawWithin (g, img.getBounds().toFloat(), juce::RectanglePlacement::stretchToFit, 1.0f);
            }
            for (int y = 0; y < img.getHeight(); ++y)
                for (int x = 0; x < img.getWidth(); ++x)
                    painted += img.getPixelAt (x, y).getAlpha() > 128 ? 1 : 0;
            juce::FileOutputStream out (outDir.getChildFile (f.getFileNameWithoutExtension() + ".png"));
            out.setPosition (0);
            out.truncate();
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
        const auto ok = painted > 200;
        failures += ok ? 0 : 1;
        std::printf ("%-16s %7.1f x %5.1f  pintados %6d px  %s\n", f.getFileName().toRawUTF8(), b.getWidth(), b.getHeight(), painted,
                     ok ? "OK" : "FALLO");
    }
    std::printf ("%d SVG, %d fallos\n", count, failures);
    return count > 0 && failures == 0 ? 0 : 1;
}

// vl1rectest: melodía grabada del VL-1 (Source/Engines/VL1Recorder.h) contra el procedimiento de su manual (p. 16-22)
struct MelodyRig
{
    VL1Recorder recorder;

    void wait (int ticks)
    {
        for (int i = 0; i < ticks; ++i)
            recorder.tick();
    }

    // Toca una tecla en REC: suena gate ticks y la siguiente llega a los step
    void play (int key, int gate, int step)
    {
        recorder.record (key);
        wait (gate);
        recorder.closeNote (key);
        wait (step - gate);
    }

    // "nota:duración:distancia" de cada nota guardada
    juce::String stored() const
    {
        juce::StringArray words;
        for (int i = 0; i < recorder.size(); ++i)
        {
            const auto& note = recorder.note (i);
            words.add (juce::String (note.key) + ":" + juce::String (note.gate) + ":" + juce::String (note.step));
        }
        return words.joinIntoString (" ");
    }

    // Lo que toca Auto Play: "+nota@tick", "-@tick" al soltar y "fin@tick"
    juce::String heard (int ticks)
    {
        juce::StringArray words;
        for (int tick = 0; tick < ticks; ++tick)
        {
            const auto cue = recorder.tick();
            if (cue.releasesNote)
                words.add ("-@" + juce::String (tick));
            if (cue.noteToStart >= 0)
                words.add ("+" + juce::String (cue.noteToStart) + "@" + juce::String (tick));
            if (cue.hasFinished)
                words.add ("fin@" + juce::String (tick));
        }
        return words.joinIntoString (" ");
    }
};

int vl1RecorderTest()
{
    int fails = 0;
    const auto check = [&fails] (const char* what, const juce::String& got, const juce::String& expected)
    {
        const auto ok = got == expected;
        std::printf ("%s %-46s -> %s (esperado %s)\n", ok ? "OK   " : "FALLO", what, got.toRawUTF8(),
                     expected.toRawUTF8());
        if (! ok)
            ++fails;
    };
    const auto recordThree = [] (MelodyRig& rig)
    {
        rig.play (60, 6, 8);
        rig.play (62, 4, 16);
        rig.play (64, 10, 12);
    };
    {
        MelodyRig rig;
        recordThree (rig);
        check ("REC guarda duraciones y distancias", rig.stored(), "60:6:8 62:4:16 64:10:16");
        rig.recorder.startAutoPlay (1);
        check ("AUTO PLAY la repite igual", rig.heard (60), "+60@0 -@6 +62@8 -@12 +64@24 -@34 fin@34");
        rig.recorder.startAutoPlay (VL1Recorder::repeatPlays);
        const auto fourTimes = rig.heard (200);
        const auto numEvents = juce::StringArray::fromTokens (fourTimes, " ", {}).size();
        check ("DEL y AUTO PLAY: cuatro veces", juce::String (numEvents), "25");
        check ("  y acaba en 4 x 34 ticks", fourTimes.fromLastOccurrenceOf (" ", false, false), "fin@136");
    }
    {
        MelodyRig rig;
        recordThree (rig);
        rig.recorder.startAutoPlay (1);
        const auto before = rig.heard (10);
        rig.recorder.togglePause();
        const auto paused = rig.heard (50);
        rig.recorder.togglePause();
        check ("Pausa: calla y sigue donde estaba", before + " | " + paused + " | " + rig.heard (30),
               "+60@0 -@6 +62@8 |  | -@2 +64@14 -@24 fin@24");
    }
    {
        MelodyRig rig;
        recordThree (rig);
        rig.recorder.removePrevious();
        rig.play (65, 3, 5);
        check ("DEL y otra tecla: la sustituye", rig.stored(), "60:6:8 62:4:16 65:3:16");
        rig.recorder.rewind();
        rig.recorder.playNext (false);
        rig.recorder.playNext (false);
        rig.recorder.removePrevious();
        rig.recorder.record (63);
        rig.wait (2);
        rig.recorder.closeNote (63);
        check ("Corregir una de en medio no mueve el resto", rig.stored(), "60:6:8 63:2:16 65:3:16");
    }
    {
        MelodyRig rig;
        recordThree (rig);
        juce::String played;
        rig.recorder.rewind();
        for (int i = 0; i < 4; ++i)
            played << rig.recorder.playNext (false) << " ";
        check ("ONE KEY PLAY: en orden y vuelve a empezar", played.trim(), "60 62 64 60");
        check ("  sin cambiar lo grabado", rig.stored(), "60:6:8 62:4:16 64:10:16");
        rig.recorder.rewind();
        for (int i = 0; i < 3; ++i)
        {
            const auto key = rig.recorder.playNext (true);
            rig.wait (3);
            rig.recorder.closeNote (key);
            rig.wait (17);
        }
        check ("  en REC graba el ritmo con que se pulsa", rig.stored(), "60:3:20 62:3:20 64:3:16");
    }
    {
        MelodyRig rig;
        recordThree (rig);
        rig.recorder.rewind();
        rig.recorder.playNext (true);
        const auto isInserted = rig.recorder.record (61) == VL1Recorder::Stored::inserted;
        check ("Insertar en medio avisa", isInserted ? "sí" : "no", "sí");
        const auto insertedKey = juce::String (rig.recorder.note (1).key);
        check ("  y queda en su sitio", insertedKey + " " + juce::String (rig.recorder.size()), "61 4");
    }
    {
        MelodyRig rig;
        for (int i = 0; i < VL1Recorder::capacity; ++i)
            rig.play (60 + i % 12, 1, 2);
        const auto isFull = rig.recorder.record (72) == VL1Recorder::Stored::memoryFull;
        check ("La nota 101 no entra y se avisa", (isFull && rig.recorder.isOverflowShown() ? "sí " : "no ")
                                                       + juce::String (rig.recorder.size()), "sí 100");
        SharedMelody shared;
        shared.store (rig.recorder);
        SharedMelody restored;
        restored.fromText (shared.toText());
        MelodyRig loaded;
        restored.loadInto (loaded.recorder);
        check ("Guardar y cargar da la misma melodía", loaded.stored() == rig.stored() ? "igual" : "distinta", "igual");
    }
    {
        MelodyRig rig;
        const auto starts = rig.recorder.startAutoPlay (1);
        check ("Sin melodía no hace nada", juce::String (rig.recorder.playNext (false)) + (starts ? " sí" : " no"),
               "-1 no");
        SharedMelody damaged;
        damaged.fromText ("0 zz ffffffff");
        damaged.loadInto (rig.recorder);
        check ("Un texto dañado queda en rango", rig.stored(), "0:1:1 0:1:1 127:4095:8191");
    }
    std::printf ("%d fallos\n", fails);
    return fails == 0 ? 0 : 1;
}

// paiatest: secuenciador de la PAiA 3750 (Source/Engines/PaiaSequencer.h) contra el procedimiento de su manual (p. 17-21)
struct PaiaRig
{
    static constexpr double bpm = 120.0; // un evento cada 0,125 s = 6000 muestras
    static constexpr int samplesPerEvent = 6000;
    PaiaSequencer sequencer;
    StepClock::Transport transport;
    juce::String heard; // sonidos como cifras; una coma por evento de playEvents

    void run (int numSamples)
    {
        for (int done = 0; done < numSamples; done += kBlockSize)
            sequencer.process (juce::jmin (kBlockSize, numSamples - done), kSampleRate, bpm, transport,
                               [this] (int, int sound) { heard << sound; });
    }
    void tap (int pad)
    {
        sequencer.touch (pad, true);
        run (kBlockSize);
        sequencer.touch (pad, false);
        run (kBlockSize);
    }
    void tapAll (std::initializer_list<int> pads) { for (const auto pad : pads) tap (pad); }
    void resetIntoBridge()
    {
        sequencer.touch (PaiaSequencer::bridge, true);
        tap (PaiaSequencer::reset);
        sequencer.touch (PaiaSequencer::bridge, false);
    }
    // Lo que suena durante count eventos, separados por comas
    juce::String playEvents (int count)
    {
        heard.clear();
        for (int i = 0; i < count; ++i)
        {
            run (samplesPerEvent);
            heard << ",";
        }
        return heard;
    }
};

// Pasos que da el reloj de ritmos en 2 s, a 4 por negra, con su tempo propio a 60 BPM
int stepsInTwoSeconds (StepClock& clock, const StepClock::Transport& transport)
{
    int steps = 0;
    for (int done = 0; done < (int) (2.0 * kSampleRate); done += kBlockSize)
        clock.process (kBlockSize, kSampleRate, 60.0, 4, 0.0, transport, [&steps] (int, long long) { ++steps; });
    return steps;
}

int paiaTest()
{
    using P = PaiaSequencer;
    int fails = 0;
    const auto check = [&fails] (const char* what, const juce::String& got, const juce::String& expected)
    {
        const auto ok = got == expected;
        std::printf ("%s %-46s -> %s (esperado %s)\n", ok ? "OK   " : "FALLO", what, got.toRawUTF8(), expected.toRawUTF8());
        if (! ok) ++fails;
    };
    {
        StepClock clock;
        const StepClock::Transport stopped { 120.0, 8.3, false }, freeRun { 120.0, 8.3, true, true };
        check ("Sync, host parado: espera", juce::String (stepsInTwoSeconds (clock, stopped)), "0");
        check ("Free run: 16 pasos al tempo del host (120)", juce::String (stepsInTwoSeconds (clock, freeRun)), "16");
        stepsInTwoSeconds (clock, stopped);
        check ("Sync apagado tras esperar: 8 pasos a 60", juce::String (stepsInTwoSeconds (clock, {})), "8");
    }
    // Principal: 4 (BASS), REST, 5 (SNARE), REPEAT. Puente: 1 (CLAVE), 2 (TOM), REPEAT
    const auto programBoth = [] (PaiaRig& rig)
    {
        rig.tapAll ({ P::reset, P::program, 4, P::rest, 5, P::repeat });
        rig.resetIntoBridge();
        rig.tapAll ({ P::program, 1, 2, P::repeat, P::reset });
    };
    {
        PaiaRig rig;
        programBoth (rig);
        rig.sequencer.touch (P::play, true);
        rig.sequencer.touch (P::play, false);
        check ("RESET, PLAY: el patrón y su vuelta", rig.playEvents (7), "4,,5,4,,5,4,");
        rig.tap (P::reset);
        check ("RESET para", rig.playEvents (3), ",,,");
    }
    {
        PaiaRig rig;
        programBoth (rig);
        rig.tap (P::play);
        rig.sequencer.touch (P::bridge, true);
        rig.playEvents (3); // llega al REPEAT con BRIDGE tocado (el toque de PLAY ya ha tocado el primer evento)
        rig.sequencer.touch (P::bridge, false);
        check ("BRIDGE en la repetición: puente y vuelta", rig.playEvents (4), "2,4,,5,");
    }
    {
        PaiaRig rig;
        programBoth (rig);
        rig.heard.clear();
        rig.tapAll ({ P::rest, P::rest, P::rest, P::rest });
        check ("REST avanza a mano", rig.heard, "454");
    }
    {
        PaiaRig rig;
        rig.tapAll ({ P::reset, P::program });
        rig.sequencer.touch (4, true);
        check ("Pad mantenido en PROGRAM: se repite", rig.playEvents (3), "4,4,4,");
        check ("  y escribe un evento cada vez", juce::String (rig.sequencer.currentEvent()), "3");
    }
    {
        PaiaRig rig;
        programBoth (rig);
        rig.tap (P::play);
        rig.sequencer.touch (P::bridge, true);
        rig.sequencer.stop();
        check ("PANIC para PLAY", rig.playEvents (3), ",,,");
        check ("  y suelta los pads", rig.sequencer.isHeld (P::bridge) ? "tocado" : "suelto", "suelto");
        rig.tap (P::play);
        check ("  PLAY vuelve desde el principio", rig.playEvents (2), ",5,");
    }
    {
        PaiaRig rig;
        programBoth (rig);
        rig.transport = { 60.0, 0.0, false };
        rig.tap (P::play);
        check ("Sync, host parado: espera", rig.playEvents (2), ",,");
        rig.heard.clear();
        for (int block = 0; (block + 1) * kBlockSize <= 24000; ++block) // 0,5 s a 60 BPM: 2 eventos (a 120, serían 4)
        {
            rig.transport = { 60.0, (double) (block * kBlockSize) / kSampleRate, true };
            rig.run (kBlockSize);
        }
        check ("Sync: sigue el tempo del host", rig.heard + "@" + juce::String (rig.sequencer.currentEvent()), "4@2");
    }
    std::printf ("%d fallos\n", fails);
    return fails == 0 ? 0 : 1;
}

// skintest: las texturas de Skin.h retienen los dispositivos Direct3D de JUCE, y tienen que soltarse al cerrar JUCE y no al
// descargar el DLL (issue #2). Testigo: d3d10warp.dll, el adaptador por software que JUCE abre en cualquier equipo Windows
int skinTest()
{
    int fails = 0;
   #if JUCE_WINDOWS
    const auto check = [&fails] (const char* what, bool expected)
    {
        const auto loaded = GetModuleHandleW (L"d3d10warp.dll") != nullptr;
        std::printf ("%s Direct3D %s %s\n", loaded == expected ? "OK   " : "FALLO", loaded ? "abierto" : "cerrado", what);
        if (loaded != expected) ++fails;
    };
    for (int pass = 1; pass <= 2; ++pass) // la segunda: otra instancia sin descargar el DLL
    {
        {
            juce::ScopedJuceInitialiser_GUI init;
            const std::array<const juce::Image*, 4> tiles { &Skin::grainTile(), &Skin::circuitTile(), &Skin::brushedTile(), &Skin::walnutTile() };
            for (const auto* tile : tiles)
                if (! tile->isValid()) ++fails;
            check ("con las texturas dibujadas", true);
        }
        check ("tras cerrar JUCE", false);
    }
   #endif
    std::printf ("%d fallos\n", fails);
    return fails == 0 ? 0 : 1;
}

} // namespace

int main (int argc, char** argv)
{
    if (argc >= 4 && juce::String (argv[1]) == "formulatest")
        return formulaTest (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]),
                            juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]));
    if (argc >= 2 && juce::String (argv[1]) == "taptest")
        return tapTest();
    if (argc >= 2 && juce::String (argv[1]) == "lyricstest")
        return lyricsTest();
    if (argc >= 2 && juce::String (argv[1]) == "sattest")
        return satTest();
    if (argc >= 4 && juce::String (argv[1]) == "ddsptest")
        return ddspTest (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]));
    if (argc >= 2 && juce::String (argv[1]) == "eqtest")
        return eqTest();
    if (argc >= 2 && juce::String (argv[1]) == "comptest")
        return compTest();
    if (argc >= 2 && juce::String (argv[1]) == "schedtest")
        return schedTest();
    if (argc >= 2 && juce::String (argv[1]) == "calctest")
        return calcTest();
    if (argc >= 2 && juce::String (argv[1]) == "vl1rectest")
        return vl1RecorderTest();
    if (argc >= 2 && juce::String (argv[1]) == "paiatest")
        return paiaTest();
    if (argc >= 2 && juce::String (argv[1]) == "dmxtest")
        return DmxTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "sdsvtest")
        return SdsvTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "touchpadtest")
        return TouchpadTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "touchpadslotstest")
        return TouchpadSlotsTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "touchhandstest")
        return TouchHandsTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "aelitatest")
        return AelitaTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "alisatest")
        return AlisaTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "bassstationtest")
        return BassStationTest::run();
    if (argc >= 2 && juce::String (argv[1]) == "learntest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return LearnTest::run();
    }
    if (argc >= 2 && juce::String (argv[1]) == "skintest")
        return skinTest();
    if (argc >= 2 && juce::String (argv[1]) == "monotest")
        return monoTest();
    if (argc >= 2 && juce::String (argv[1]) == "tuningtest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return tuningTest();
    }
    if (argc >= 2 && juce::String (argv[1]) == "transporttest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return transportTest();
    }
    if (argc >= 2 && juce::String (argv[1]) == "practicetest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return practiceTest();
    }
    if (argc >= 2 && juce::String (argv[1]) == "rhythmtest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return rhythmTest();
    }
    if (argc >= 2 && juce::String (argv[1]) == "undotest")
    {
        juce::ScopedJuceInitialiser_GUI init;
        return undoTest();
    }
    // KoniBench syx <fichero.syx>: imprime nombre y los 155 bytes VCED de cada voz (para comparar con el empaquetador de prueba)
    if (argc >= 3 && juce::String (argv[1]) == "syx")
    {
        std::vector<Dx7Syx::Voice> voices;
        if (const auto error = Dx7Syx::loadVoices (juce::File (juce::String::fromUTF8 (argv[2])), voices); error.isNotEmpty())
        {
            std::printf ("error: %s\n", error.toRawUTF8());
            return 1;
        }
        for (const auto& v : voices)
        {
            std::printf ("%s|", v.name.toRawUTF8());
            for (const auto b : v.vced) std::printf (" %d", (int) b);
            std::printf ("\n");
        }
        return 0;
    }
    if (argc < 2)
    {
        std::printf ("uso: KoniBench <KoniSynth.vst3> [render <salida.wav> <segundos> [Nombre=texto ...] [nota:inicio:duración:velocidad ...]]\n");
        return 1;
    }

    juce::ScopedJuceInitialiser_GUI init;
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> types;
    format.findAllTypesForFile (types, juce::String::fromUTF8 (argv[1]));
    if (types.isEmpty())
    {
        std::printf ("no se encontró ningún plugin en %s\n", argv[1]);
        return 1;
    }

    juce::String error;
    auto plugin = format.createInstanceFromDescription (*types[0], kSampleRate, kBlockSize, error);
    if (plugin == nullptr)
    {
        std::printf ("error al cargar: %s\n", error.toRawUTF8());
        return 1;
    }
    enableBuses (*plugin, juce::StringArray (argv + 1, argc - 1).contains ("--outs"));
    if (argc >= 5 && juce::String (argv[2]) == "render")
        return render (*plugin, argc, argv);
    // params: nombre, pasos y texto de cada paso (hasta 64) por parámetro, separado por tabuladores (UTF-8)
    if (argc >= 3 && juce::String (argv[2]) == "params")
    {
        for (auto* param : plugin->getParameters())
        {
            const auto n = param->getNumSteps();
            juce::String line = param->getName (64) + "\t" + juce::String (n);
            for (int i = 0; n >= 2 && n <= 64 && i < n; ++i)
                line << "\t" << param->getText ((float) i / (float) (n - 1), 64);
            line << "\t|\t" << param->getText (0.0f, 64) << "\t" << param->getText (1.0f, 64) << "\t" << param->getCurrentValueAsText();
            for (const auto v : { 0.1f, 0.5f, 0.9f }) // ida y vuelta texto -> valor (lo que hace "Set value...")
                line << "\t" << v << "=" << param->getText (v, 64) << "=" << param->getText (param->getValueForText (param->getText (v, 64)), 64);
            std::printf ("%s\n", line.toRawUTF8());
        }
        return 0;
    }

    std::printf ("%s, %d parámetros, %.0f Hz, bloque %d, %.0f s por escenario\n\n",
                 plugin->getName().toRawUTF8(), plugin->getParameters().size(), kSampleRate, kBlockSize, kSeconds);

    const std::vector<Scenario> scenarios {
        { "1. Init, 8 notas", {}, 8 },
        { "2. Unisono 7 + filtro, 8 notas", { { "Unison Voices", 1.0f }, { "Resonance", 0.5f }, { "Filter Drive", 0.5f } }, 8 },
        { "3. Complex 2x + unisono 7, 8 notas", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f },
                                                  { "Timbre", 0.6f }, { "AM Depth", 0.3f } }, 8 },
        { "4. Todo activo, 8 notas", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f }, { "Timbre", 0.6f },
                                       { "Tube On", 1.0f }, { "Chorus On", 1.0f }, { "Echo On", 1.0f }, { "Reverb On", 1.0f },
                                       { "Media On", 1.0f }, { "LFO On", 1.0f } }, 8 },
        { "4b. Todo activo (repetición)", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f }, { "Timbre", 0.6f },
                                       { "Tube On", 1.0f }, { "Chorus On", 1.0f }, { "Echo On", 1.0f }, { "Reverb On", 1.0f },
                                       { "Media On", 1.0f }, { "LFO On", 1.0f } }, 8 },
        { "4c. Todo activo (repetición)", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f }, { "Timbre", 0.6f },
                                       { "Tube On", 1.0f }, { "Chorus On", 1.0f }, { "Echo On", 1.0f }, { "Reverb On", 1.0f },
                                       { "Media On", 1.0f }, { "LFO On", 1.0f } }, 8 },
        { "5. Solo efectos (sin notas)", { { "Tube On", 1.0f }, { "Chorus On", 1.0f }, { "Echo On", 1.0f },
                                           { "Reverb On", 1.0f }, { "Media On", 1.0f } }, 0 },
        { "6. Theremin fisico + efectos", { { "Engine", 0.0f, "Theremin" }, { "Theremin Volume", 0.8f }, { "Reverb On", 1.0f },
                                            { "Echo On", 1.0f }, { "Media On", 1.0f } }, 0 },
        // Motores retro (Engine por nombre)
        { "7. Stylophone", { { "Engine", 0.0f, "Stylophone" } }, 8 },
        { "8. Omnichord Rock 1, acorde", { { "Engine", 0.0f, "Omnichord" }, { "Omnichord Rhythm", 0.0f, "Rock 1" } }, 1 },
        { "9. Drum Machine 808 Electro", { { "Engine", 0.0f, "Drum Machine" }, { "Drum Pattern", 0.0f, "Electro" } }, 0 },
        { "9b. Mini Pops Slow Rock + Rock 1", { { "Engine", 0.0f, "Drum Machine" }, { "Drum Kit", 0.0f, "Mini Pops 7 (1966)" }, { "Drum Pattern", 0.0f, "Slow Rock" },
                                                { "Drum Pattern 2", 0.0f, "Rock 1" } }, 0 },
        { "10. FM 6-Op alg 32, 6 op, 8 notas", { { "Engine", 0.0f, "Yamaha DX7 (FM 6-Op)" }, { "FM Algorithm", 1.0f }, { "FM OP2 Level", 0.9f },
                                                 { "FM OP3 Level", 0.9f }, { "FM OP4 Level", 0.9f }, { "FM OP5 Level", 0.9f },
                                                 { "FM OP6 Level", 0.9f } }, 8 },
        { "11. 8-Bit/DPCM NES Poly, arpegio y vibrato", { { "Engine", 0.0f, "8-Bit/DPCM" }, { "8-Bit/DPCM Voice", 0.0f, "Poly" }, { "8-Bit/DPCM Arpeggio", 0.5f },
                                                   { "8-Bit/DPCM Vibrato Depth", 0.3f } }, 3 },
        { "12. 8-Bit/DPCM NES ruido corto", { { "Engine", 0.0f, "8-Bit/DPCM" }, { "8-Bit/DPCM Voice", 0.0f, "Noise" }, { "8-Bit/DPCM Noise Mode", 1.0f } }, 1 },
        { "13. Polivoks, 2 notas", { { "Engine", 0.0f, "Polivoks" }, { "Polivoks Resonance", 0.6f } }, 2 },
        { "14. ANS bandas de ruido", { { "Engine", 0.0f, "ANS" }, { "ANS Score", 0.0f, "Noise Bands" }, { "ANS Hold", 1.0f } }, 0 },
        { "15. Flanger + shifter + Leslie + muelles, 8 notas", { { "Flanger On", 1.0f }, { "Freq Shift On", 1.0f }, { "Leslie On", 1.0f },
                                                                 { "Spring On", 1.0f } }, 8 },
        { "16. Ampli JCM800 + 4x12 + compresor + limitador 5 ms, 8 notas", { { "Amp On", 1.0f }, { "Amp Gain", 0.8f },
                                                                             { "Comp On", 1.0f }, { "Limiter On", 1.0f },
                                                                             { "Limiter Lookahead", 0.0f, "5 ms" } }, 8 },
        // Osc 2: sierra frente a su wavetable (fuente propia desde el formato 8: Osc2 WT Level), con sync
        { "17. Osc 2 sierra + sync, 8 notas", { { "Osc2 Wave", 0.0f, "Saw Up" }, { "Osc2 Level", 1.0f }, { "Osc2 Sync", 1.0f }, { "Osc2 Semi", 0.8f } }, 8 },
        { "18. Osc 2 Wavetable + sync, 8 notas", { { "Osc2 Level", 0.0f }, { "Osc2 WT Level", 1.0f }, { "Osc2 Sync", 1.0f }, { "Osc2 Semi", 0.8f },
                                                    { "Osc2 WT Position", 0.5f }, { "Osc2 Wavetable", 0.5f } }, 8 }, // Harmonic Sweep: 3 / 6 (con None)
        // El 2 con Osc 3 en sierra a +1 octava (Osc3 Octave +1: normalizado 0,75 de -2..+2; Semi 0: 0,5): coste de Osc 3 frente al 2
        { "19. Unisono 7 + filtro + Osc 3 sierra, 8 notas", { { "Unison Voices", 1.0f }, { "Resonance", 0.5f }, { "Filter Drive", 0.5f },
                                                              { "Osc3 Level", 1.0f }, { "Osc3 Wave", 0.0f, "Saw Up" }, { "Osc3 Octave", 0.75f }, { "Osc3 Semi", 0.5f } }, 8 },
        // El 3 con Osc 2 / Osc 3 como modulador del Complex (Complex Mod Source: Osc 2 = 1/2, Osc 3 = 2/2), a nivel 0: coste del
        // modulador externo frente al interno
        { "20. Complex 2x + unisono 7, modulador Osc 2 sierra + sync", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f },
                                                                        { "Timbre", 0.6f }, { "AM Depth", 0.3f }, { "Complex Mod Source", 0.0f, "Osc 2" },
                                                                        { "Osc2 Sync", 1.0f }, { "Osc2 Semi", 0.8f } }, 8 },
        { "21. Complex 2x + unisono 7, modulador Osc 3", { { "Complex On", 1.0f }, { "Unison Voices", 1.0f }, { "FM Index", 0.5f },
                                                          { "Timbre", 0.6f }, { "AM Depth", 0.3f }, { "Complex Mod Source", 0.0f, "Osc 3" },
                                                          { "Osc3 Octave", 0.75f }, { "Osc3 Semi", 0.5f } }, 8 },
        // Eventos densos: con la subdivisión de 1 muestra del Synth (KoniSynth.cpp) cada evento parte el render de las voces
        { "22. Init, 8 notas + pitch bend cada 32 muestras", {}, 8, 32 },
        { "22b. Init, 8 notas + pitch bend cada 8 muestras", {}, 8, 8 },
        { "22c. Init, 8 notas + pitch bend cada muestra", {}, 8, 1 },
        { "23. Unisono 7 + filtro, 8 notas + pitch bend cada 8 muestras", { { "Unison Voices", 1.0f }, { "Resonance", 0.5f }, { "Filter Drive", 0.5f } }, 8, 8 },
        // Math Models (String Excite normalizado, 13 opciones con None: índice / 12), solo esa fuente: Osc 1 a 0 y String Level al 100 %
        { "24a. Math Models Noise Burst, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 1.0f / 12.0f } }, 8 },
        { "24b. Math Models Pick, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 2.0f / 12.0f } }, 8 },
        { "24c. Math Models Pick + Buzz 50 %, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 2.0f / 12.0f },
                                                         { "String Buzz", 0.5f } }, 8 },
        { "24d. Math Models Bow, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 3.0f / 12.0f } }, 8 },
        { "24e. Math Models Hammer, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 4.0f / 12.0f } }, 8 },
        { "24f. Math Models E-Bow, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 5.0f / 12.0f } }, 8 },
        { "24g. Math Models Modal (Soft Key, 4 modos), 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 6.0f / 12.0f } }, 8 },
        { "24i. Math Models Reed, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 7.0f / 12.0f } }, 8 },
        { "24j. Math Models Flute, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 8.0f / 12.0f } }, 8 },
        { "24k. Math Models Brass, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 9.0f / 12.0f } }, 8 },
        { "24l. Math Models Banded (Tuned Bar), 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 10.0f / 12.0f } }, 8 },
        { "24m. Math Models Shaker (Maraca), 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 11.0f / 12.0f } }, 8 },
        { "24o. Math Models Pick + Stiff 50 % + Tension 50 %, 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f },
                                                                         { "String Excite", 2.0f / 12.0f }, { "String Stiffness", 0.5f },
                                                                         { "String Tension Modulation", 0.5f } }, 8 },
        { "24n. Math Models Mallet (Soft Key), 8 notas", { { "Osc1 Level", 0.0f }, { "String Level", 1.0f }, { "String Excite", 12.0f / 12.0f } }, 8 },
        { "24h. Init sin Osc 1 (referencia de los 24)", { { "Osc1 Level", 0.0f } }, 8 },
        // DDSP: sin la carpeta de modelos (KONI_DDSP_MODELS o la de los ajustes) mide el silencio. El peor bloque es el dato clave: un
        // acorde simultáneo calcula las tramas de todas sus voces en el mismo bloque, cada 20 ms
        { "25a. DDSP Neural Network, 1 nota", { { "Engine", 0.0f, "DDSP Neural Network" } }, 1 },
        { "25b. DDSP Neural Network, 8 notas", { { "Engine", 0.0f, "DDSP Neural Network" } }, 8 },
        { "25c. DDSP Neural Network, 8 notas x 4 capas", { { "Engine", 0.0f, "DDSP Neural Network" }, { "DDSP Ensemble", 0.0f, "On" }, { "DDSP Ensemble Size", 0.0f, "4" } }, 8 },
    };

    // KoniBench <vst3> only=<texto>: solo los escenarios cuyo nombre lo contiene
    const auto only = argc > 2 ? juce::String::fromUTF8 (argv[2]) : juce::String();
    for (const auto& s : scenarios)
        if (! only.startsWith ("only=") || juce::String::fromUTF8 (s.name).contains (only.substring (5)))
            run (*plugin, s);

    return 0;
}

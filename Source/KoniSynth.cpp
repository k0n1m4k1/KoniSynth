// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "SimdUnison.h"
#include <BinaryData.h> // juce_add_binary_data (KoniSynthData): avatar del diálogo About
#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h> // menú Options y aviso de la ventana standalone
#endif

using APVTS = juce::AudioProcessorValueTreeState;

#include "Settings/Config.h" // config.settings: ajustes globales (skin, AVX2, Agent, favoritos...)
#include "Params/Attributes.h"

#include "Engines/RhythmPatterns.h"
#include "Engines/UserRhythms.h"
#include "Engines/Cr78Rhythms.h"

#include "Dsp/ModMatrix.h"
#include "Midi/GeneralMidi.h" // nombres de los programas GM (motor Gravis, reproductor MIDI)
#include "Engines/Sdsv.h"     // antes de los parámetros: de él salen los valores de partida de sus mandos
#include "Params/SdsvParams.h"
#include "Params/DeviceParams.h" // registro y textos comunes de los aparatos con panel propio (Aelita, Alisa)
#include "Engines/Aelita.h"   // antes de los parámetros: el texto de sus mandos sale de las leyes del motor
#include "Params/AelitaParams.h"
#include "Engines/Alisa.h"    // ídem
#include "Params/AlisaParams.h"
#include "Engines/BassStation.h" // ídem
#include "Params/BassStationParams.h"
#include "Params/Layout.h"

#include "Params/Help.h"

#include "Dsp/RandomClock.h"
#include "Dsp/Tuning.h"
#include "Params/Params.h"
#include "Params/PerfMacros.h"
#include "Params/UndoHistory.h"

#include "Presets/Factory.h"

#include "Presets/PresetManager.h"
#include "Agent/AudioTap.h"
#include "Agent/AgentScheduler.h"
#include "Agent/AgentSession.h"
#include "Transport/SessionTransport.h"
#include "Agent/AgentServer.h" // control por agente: inerte si está desactivado

#include "Dsp/OscillatorCore.h"
#include "Dsp/MinBlep.h"
#include "Dsp/Buchla259.h"
#include "Dsp/AnalogEnvelope.h"
#include "Dsp/VoiceSaturator.h"

#include "Engines/SynthData.h"
#include "Dsp/Filters.h"
#include "Import/Brr.h"
#include "Import/Spc.h"
#include "Import/Sf2.h"
#include "Import/SampleImport.h"
#include "Import/Dx7Syx.h"
#include "Dsp/FrameMacro.h"

#include "Engines/VoiceManager.h"
#include "Engines/Synth.h"

#include "Effects/PlateReverb.h"

#include "Effects/Chorus.h"

#include "Engines/Theremin.h"

#include "Dsp/StepClock.h" // antes del VL-1, que también lo usa

#include "Engines/VL1Demo.h"       // demo de la tecla MUSIC
#include "Engines/VL1Recorder.h"   // melodía grabada: antes del motor
#include "Engines/VL1.h"
#include "Engines/VL1Calculator.h" // modo CAL

#include "Engines/Stylophone.h"

#include "Dsp/Biquad.h"
#include "Dsp/BlepBuffer.h" // antes de la caja de ritmos: las ROM del TR-909 se reconstruyen con escalones de banda limitada

#include "Dsp/OnePole.h"

#include "Engines/PaiaSequencer.h"
#include "Engines/Dmx.h"
#include "Engines/DmxConsole.h" // su secuenciador: memoria, reproductor y teclas
#include "Engines/DmxStorage.h"
#include "Engines/DrumMachine.h"

#include "Engines/Omnichord.h"

#include "Engines/FmEngine.h"

#include "Engines/ChipEngine.h"

#include "Dsp/SincResampler.h"
#include "Dsp/ZohResampler.h"

#include "Engines/MegaDrive.h"

#include "Dsp/WaveSources.h"
#include "Engines/Snes.h"
#include "Engines/N64.h"
#include "Engines/Opll.h"
#include "Engines/OplGmBank.h" // banco GM de DMXOPL3 (modo GM del OPL)
#include "Engines/OplGold.h"   // etapa de salida de la AdLib Gold (TDA8425 + YM7128B)
#include "Engines/Opl.h"
#include "Engines/Mt32.h"
#include "Engines/Gus.h"
#include "Engines/Fm1.h" // M-VAVE FM-1: el firmware del usuario en el emulador de Source/Fm1
#include "Engines/Minimoog.h" // Minimoog Model D (motor 17)
#include "Engines/Ddsp.h"     // DDSP Neural Network (motor 18): modelos del usuario

#include "Engines/Polivoks.h"
#include "Midi/SplitAtEvents.h"   // reparto del bloque entre sus mensajes MIDI: Aelita y Alisa
#include "Engines/AelitaEngine.h" // Aelita (motor 19): parámetros y MIDI de Engines/Aelita.h
#include "Engines/AlisaEngine.h"  // Alisa 1377 y 1387 (motor 20): parámetros y MIDI de Engines/Alisa.h
#include "Engines/BassStationEngine.h" // Novation Bass Station Rack (motor 21): ídem de Engines/BassStation.h

#include "Engines/Ans.h"

#include "Effects/SpringReverb.h"
#include "Effects/Equalizer.h"
#include "Effects/Dynamics.h"
#include "Effects/AmpSim.h"

#include "Effects/FrequencyShifter.h"

#include "Effects/Leslie.h"

#include "Effects/Flanger.h"
#include "Effects/BbdDelay.h"

#include "Effects/Vocoder.h"

#include "Effects/Formant.h"

#include "Effects/Underwater.h"

#include "Effects/Media.h"
#include "Effects/EasterEgg.h"

#include "Midi/LearnButtons.h" // pulsadores de los paneles: destinos de MidiLearn
#include "Midi/MidiLearn.h"
#include "Midi/Controllers/ControllerProfile.h"
#include "Midi/Controllers/OxygenProMini.h"
#include "Midi/Controllers/CasioCtS400.h"
#include "Midi/Controllers/RefaceYc.h"
#include "Midi/Controllers/YamahaPsrEw425.h"
#include "Midi/Controllers/ArturiaKeyLab88Mk3.h"

#include "Midi/PadHand.h"
#include "Midi/TouchHands.h" // dedos de un panel táctil sobre el pad X/Y
#include "Midi/Arpeggiator.h"

#include "Midi/StepSequencer.h"
#include "Midi/ChordMemory.h"

#include "Midi/ScaleQuantizer.h"

#include "Midi/MonoNoteFilter.h"

//==============================================================================
class StemRenderer; // Transport/StemRenderer.h, tras el procesador (usa la clase completa)

class KoniSynthProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    // Entrada de audio (micro/línea) para el vocoder y el monitor; puede venir desactivada (layouts sin entrada).
    // offlineRender: instancia de Transport/StemRenderer.h (render de pistas); no arranca el agente MCP aunque esté activado
    explicit KoniSynthProcessor (bool offlineRender = false)
        : AudioProcessor (busesOfPlugin()),
          apvts (*this, nullptr, "PARAMS", createLayout()),
          presetManager (apvts),
          params (apvts)
    {
        for (int i = 0; i < Params::liveVoices; ++i) // 16 voces creadas; Voice Count decide cuántas se usan
        {
            auto* voice = new SynthVoice (params, sampleSlot, osc2SampleSlot, osc3SampleSlot, wavetableSlot, osc2WavetableSlot, osc3WavetableSlot, modalSlot);
            voice->cardIndex = i; // tarjeta de voz física (Tolerances: Per Voice Card)
            synth.addVoice (voice);
        }
        synth.assignMode = params.voiceAssign;
        // Unison: voz i de n con desafinación lineal de -Detune a +Detune; todas parten de la misma nota recordada para el glide
        synth.onStackVoice = [this] (KoniVoice& v, int i, int n)
        {
            if (i == 0) stackLastHz = params.lastNoteHz.load();
            else params.lastNoteHz = stackLastHz;
            if (auto* sv = dynamic_cast<SynthVoice*> (&v))
            {
                sv->stackCents = n > 1 ? params.voiceDetune->load() * (2.0f * (float) i / (float) (n - 1) - 1.0f) : 0.0f;
                sv->stackGain = 1.0f / std::sqrt ((float) n);
            }
        };
        monoSynth.addVoice (new SynthVoice (params, sampleSlot, osc2SampleSlot, osc3SampleSlot, wavetableSlot, osc2WavetableSlot, osc3WavetableSlot, modalSlot)); // Mono / Legato: una voz (el robo implementa la prioridad)
        {
            auto* pv = new SynthVoice (params, sampleSlot, osc2SampleSlot, osc3SampleSlot, wavetableSlot, osc2WavetableSlot, osc3WavetableSlot, modalSlot);
            pv->busInput = true; // Paraphonic: filtro y VCA únicos sobre el bus de las notas
            paraSynth.addVoice (pv);
        }
        // Cada evento MIDI en su muestra: VoiceManager parte el bloque en cada muestra con eventos (con juce::Synthesiser hacía
        // falta setMinimumRenderingSubdivisionSize (1, true): por defecto adelantaba eventos a menos de 32 muestras)
        // Pitch bend global del Synth en su muestra (el resto de motores lo leen por bloque, en el preprocesado del MIDI)
        synth.onMidiEvent = monoSynth.onMidiEvent = [this] (const juce::MidiMessage& m)
        {
            if (isGlobalBend (m))
                params.pitchBend = bendSemitones (m);
            // Paraphonic: teclas pulsadas hasta este evento (la voz que recibe el note-off sabe si quedan otras)
            if (m.isNoteOn()) ++params.paraHeld;
            else if (m.isNoteOff()) params.paraHeld = juce::jmax (0, params.paraHeld - 1);
            else if (m.isAllNotesOff() || m.isAllSoundOff()) params.paraHeld = 0;
        };
        perfMacros.attach (apvts);
        undoHistory.attach (*this, apvts, { PerfMacros::mapProp, PerfMacros::namesProp, chipMacrosProp, mdMacrosProp, snesMacrosProp,
                                            "presetName", "presetFactory", "dx7Voice", "dx7Bank", "fm1Firmware", ansUserProp,
                                            ddspLyricsProp, ddspLyricsEditsProp });
        presetManager.onBulkChange = [this] (bool begin) { if (begin) undoHistory.beginGroup(); else undoHistory.endGroup(); };

        migrateLegacyConfig(); // .txt de ajustes de versiones anteriores -> config.settings (Settings/Config.h)
        if (auto config = openConfig())
        {
            simdStatus().userEnabled = config->getBoolValue ("useAvx2", true);
            PresetManager::keepPlaySetup = config->getBoolValue ("keepPlaySetup", false);
            presetManager.ignoreKeepPlaySetup = offlineRender;
            if (! offlineRender && config->getBoolValue ("agentControl", false)) // desactivado por defecto
                setAgentEnabled (true, false);
        }
        // Solo para pruebas: KONISYNTH_SIMD=scalar|avx2 fija la ruta SIMD en este proceso sin tocar config.settings
        // (Tests/test_voice.py compara las dos; antes reescribía el fichero del usuario). avx2 sigue necesitando la CPU
        if (const auto forced = juce::SystemStats::getEnvironmentVariable ("KONISYNTH_SIMD", {}); forced == "scalar" || forced == "avx2")
            simdStatus().userEnabled = forced == "avx2";

        syncRandomState(); // semilla de la aleatoriedad reproducible (Dsp/RandomClock.h)
        startTimer (100); // libera datos retirados (DataSlot::collect) y genera la wavetable incluida elegida
        presetManager.onPresetFiles = [this] (std::optional<juce::String> sample, std::optional<juce::String> wavetable,
                                              std::optional<juce::String> cabIr, juce::String osc2SamplePath,
                                              std::optional<juce::String> osc2Wavetable, PresetManager::EngineSamplePaths engineSamples,
                                              juce::String osc3SamplePath, std::optional<juce::String> osc3Wavetable)
        {
            if (sample.has_value())    restoreSample (*sample);
            if (wavetable.has_value()) restoreWavetable (*wavetable);
            if (osc2Wavetable.has_value()) restoreWavetable (*osc2Wavetable, wtOsc2);
            if (osc3Wavetable.has_value()) restoreWavetable (*osc3Wavetable, wtOsc3);
            if (cabIr.has_value())     restoreCabIr (*cabIr);
            restoreSample (osc2SamplePath, osc2Sample);
            restoreSample (osc3SamplePath, osc3Sample);
            for (int k = 0; k < 4; ++k)
                if (engineSamples[(size_t) k].has_value())
                    restoreSample (*engineSamples[(size_t) k], dpcmSample + k);
        };
        // Sesión del agente: graba con el transporte de siempre (mismo fichero y carpeta que REC) y corta sus notas
        agentSession.startRecording = [this] (juce::File& file)
        {
            file = SessionTransport::newRecordingFile();
            return sessionTransport.startRecording (file, getDisplayBpm());
        };
        agentSession.stopRecording = [this] { return sessionTransport.stopRecording(); };
        agentSession.cancelAgentNotes = [this] { if (agentScheduler != nullptr) agentScheduler->cancel(); };
        tuning.setMtsEnabled (true); // MTS-ESP por defecto: sin maestro (o sin LIBMTS instalada) no cambia nada
        midiLearn.engineParam = apvts.getRawParameterValue ("engine"); // ámbito "este motor" de MIDI learn
        midiLearn.drumModelParam = apvts.getRawParameterValue ("drumModel");
        midiLearn.setParameters (getParameters());
        midiLearn.onSound = [this] (const LearnButtons::Sound& sound, bool isDown) { playFromMidi (sound, isDown); };
        // Asignaciones de fábrica: el PEDAL del Polivoks (motor 8) sigue a la rueda de modulación, su equivalente claro
        midiLearn.addFactory (8, apvts.getParameter ("pvPedal")->getParameterIndex());
        actionPoll.tick = [this] { pollActions(); };
        actionPoll.startTimerHz (50);
    }

    // La entrada, la salida y las salidas separadas de la Drum Machine, cerradas mientras el DAW no las abra
    static BusesProperties busesOfPlugin()
    {
        auto buses = BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
        for (int i = 0; i < DrumOutputs::maxOutputs; ++i)
            buses = buses.withOutput ("Drum " + juce::String (i + 1), juce::AudioChannelSet::stereo(), false);
        return buses;
    }

    ~KoniSynthProcessor() override
    {
        stopTimer();
        if (isDmxMemoryUnsaved)
            syncDmxMemory();
    }

    // Samples (which), mismo código para todos; cada uno con su DataSlot, su ruta en el estado y su aviso: 0 = la fuente Sample
    // del Synth, 1 = Osc 2 en modo Sample, y el propio de cada motor de consola (su "User Sample"): 2 = 8-Bit/DPCM, 3 = Mega
    // Drive (DAC), 4 = SNES, 5 = N64. Hasta la 1.0.0 los de consola usaban el 0 (se migra: PresetManager::engineSamples).
    // 6 = Osc 3 en modo Sample (1.0.1, añadido al final)
    static constexpr int sourceSample = 0, osc2Sample = 1, dpcmSample = 2, mdSample = 3, snesSample = 4, n64Sample = 5, osc3Sample = 6,
                         numSampleSlots = 7;

    // Las wavetables del motor Synth (which): 0 = la fuente Wavetable, 1 = Osc 2 y 2 = Osc 3 en modo Wavetable. Mismo código para
    // las tres; cada una con su DataSlot, su parámetro de tabla, su ruta en el estado y su aviso
    static constexpr int wtMain = 0, wtOsc2 = 1, wtOsc3 = 2, numWavetableSlots = 3;
    // Índices del parámetro de tabla (wtTable, osc2WtTable, osc3WtTable): 0 None (sin tabla), 1..6 las incluidas
    // (WavetableData::builtIn (índice - 1); 6 Glottal (LF), formato 28), 7 User File
    static constexpr int wtNone = 0, wtGlottal = 6, wtUserFile = 7;

    // Carga un sample (cualquier hilo salvo el de audio). item: elemento de un banco .sf2/.spc (Import/SampleImport.h).
    // Devuelve el error o una cadena vacía.
    juce::String loadSample (const juce::File& file, const juce::String& item = {}, int which = sourceSample)
    {
        juce::String error;
        auto data = SampleImport::load (file, item, error);
        if (data == nullptr)
            return error;
        publishSample (std::move (data), SampleImport::pathOf (file, item), which);
        return {};
    }

    // Del último sample cargado: nota raíz del formato (-1 = desconocida) y si trae bucle propio
    std::pair<int, bool> getSampleFormatInfo (int which = sourceSample) const
    {
        const juce::ScopedLock sl (sampleInfoLock);
        return { sampleInfos[(size_t) which].rootKey, sampleInfos[(size_t) which].hasLoop };
    }

    // Publica un sample ya decodificado en su DataSlot, con su texto informativo y su ruta en el estado
    void publishSample (std::unique_ptr<SampleData> data, const juce::String& path, int which)
    {
        {
            const juce::ScopedLock sl (sampleInfoLock);
            auto& info = sampleInfos[(size_t) which];
            info.text = data->name + (data->truncated ? " (truncated to 60 s)" : "");
            info.rootKey = data->rootKey;
            info.hasLoop = data->loopStart >= 0;
        }
        slotFor (which).replace (std::move (data));
        apvts.state.setProperty (pathPropFor (which), path, nullptr);
    }

    void clearSample (int which = sourceSample)
    {
        slotFor (which).replace (nullptr);
        if (apvts.state.hasProperty (pathPropFor (which))) // vacía = ausente: cargar un estado sin la propiedad no la crea
            apvts.state.setProperty (pathPropFor (which), juce::String(), nullptr);
        const juce::ScopedLock sl (sampleInfoLock);
        sampleInfos[(size_t) which].text = {};
    }

    // MT-32 (cualquier hilo salvo el de audio): busca las ROM y publica la máquina. Un intento por modelo y frecuencia; "Rescan"
    // o una carpeta nueva lo repiten
    // Frecuencia para la máquina: la del host o, antes de que la diga (el wrapper CLAP da 0 hasta activate), 48 kHz. La
    // comparan el temporizador y prepareToPlay: antes comparaban getSampleRate() (0) con los 48000 guardados, nunca casaba, y
    // la máquina se reconstruía cada 100 ms (y DataSlot sin audio no libera: la memoria crecía)
    double mt32TargetRate() const { return getSampleRate() > 0.0 ? getSampleRate() : 48000.0; }

    void rebuildMt32()
    {
        const juce::ScopedLock loadLock (engineLoadLock); // prepareToPlay (hilo del host) y temporizador
        mt32BuiltModel = (int) params.mt32Model->load();
        mt32BuiltQueue = (int) params.mt32Queue->load();
        mt32BuiltRom = (int) params.mt32Rom->load();
        mt32Rate = mt32TargetRate();
        juce::String report;
        auto machine = Mt32Machine::open (mt32RomFolder(), mt32BuiltModel, mt32Rate, report, 512u << juce::jlimit (0, 3, mt32BuiltQueue),
                                      mt32BuiltRom);
        mt32Engine.slot.replace (std::move (machine));
        const juce::ScopedLock sl (sampleInfoLock);
        mt32Status = report;
    }
    void setMt32Folder (const juce::File& folder) { setMt32RomFolder (folder); rebuildMt32(); }

    // FM-1 (hilo de mensajes). El firmware es un fichero del usuario, como un sample o el .syx del DX7: su ruta va en la
    // propiedad de estado "fm1Firmware" (preset y proyecto). Sin ella (presets de fábrica, None) no arranca ninguno: nada
    // suena solo al elegir el motor o un preset (antes, el último que arrancó o el primero de la carpeta). Si la del preset
    // falta o no se lee, aviso (Locate... / Ignore) y el motor queda sin firmware. Un intento al elegir el motor; Rescan lo
    // repite, y el temporizador si la propiedad cambia (preset, proyecto)
    void startFm1()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        fm1Tried = true;
        const auto folder = fm1FirmwareFolder();
        fm1StartedChoice = apvts.state.getProperty (fm1FirmwareProp).toString();
        fm1StartedMemory = apvts.state.getProperty (fm1MemoryProp).toString();
        juce::File file;
        if (fm1StartedChoice.isNotEmpty())
        {
            file = juce::File::isAbsolutePath (fm1StartedChoice) ? juce::File (fm1StartedChoice) : juce::File();
            if (! file.existsAsFile())
            {
                reportMissing (MissingFile::Kind::fm1Firmware, file, false);
                const juce::ScopedLock sl (sampleInfoLock);
                fm1StartError = "Firmware not found: " + fm1StartedChoice;
                return;
            }
        }
        juce::String status;
        if (! file.existsAsFile())
            status = folder.findChildFiles (juce::File::findFiles, true, "*.fwsc").isEmpty()
                         ? "No firmware: put your FM-1 .fwsc files in " + folder.getFullPathName()
                         : juce::String ("No firmware: choose one in Firmware");
        else if (! fm1Engine.start (file, status, fm1StartedMemory))
            status = file.getFileName() + ": " + status;
        const juce::ScopedLock sl (sampleInfoLock);
        fm1StartError = status;
    }
    void rescanFm1() { fm1Engine.stop(); startFm1(); }
    // PANIC del FM-1: la máquina se reinicia con su memoria guardada, como apagar y encender el aparato. El PANIC general
    // solo manda All Notes Off, que los loops, secuencias y notas retenidas de un firmware pueden ignorar; esto los para
    // siempre. Lo que no se guardó con SAVE se pierde, como en el aparato (hilo de mensajes)
    void fm1Panic()
    {
        if ((int) params.engine->load() != 16 || ! fm1Tried)
            return;
        fm1Engine.stop(); // (guarda en <firmware>.fm1save lo que el firmware escribió en su flash)
        if (const auto mem = fm1Engine.memoryBase64(); mem.isNotEmpty())
            apvts.state.setProperty (fm1MemoryProp, mem, nullptr);
        startFm1();
    }
    // RESET del FM-1: el firmware con la memoria de fábrica de su paquete. <firmware>.fm1save va a la papelera (recuperable;
    // si no se puede, no se toca nada) y la memoria del preset se vacía. false con el motivo en error (hilo de mensajes)
    bool fm1FactoryReset (juce::String& error)
    {
        if ((int) params.engine->load() != 16 || ! fm1Tried)
            return false;
        const auto fw = fm1Engine.loadedFile();
        if (fw == juce::File())
        {
            error = "No firmware is loaded.";
            return false;
        }
        const auto save = fw.withFileExtension ("fm1save");
        fm1Engine.stop (false); // (sin guardar: lo que hubiera escrito el firmware se descarta)
        if (save.existsAsFile() && ! save.moveToTrash())
        {
            error = "Cannot move " + save.getFullPathName() + " to the recycle bin; nothing was reset.";
            startFm1();
            return false;
        }
        apvts.state.setProperty (fm1MemoryProp, juce::String(), nullptr);
        fm1StartedMemory = {};
        startFm1();
        return true;
    }
    void setFm1Folder (const juce::File& folder) { setFm1FirmwareFolder (folder); rescanFm1(); }
    // los .fwsc de la carpeta de firmwares (el menú Firmware...) y el que está cargado
    juce::Array<juce::File> fm1Firmwares() const
    {
        auto all = fm1FirmwareFolder().findChildFiles (juce::File::findFiles, true, "*.fwsc");
        all.sort();
        return all;
    }
    juce::File fm1Loaded() const { return fm1Engine.isLive() ? fm1Engine.loadedFile() : juce::File(); } // vacío: None o parado
    // elegir un firmware (menú o Locate): su ruta entra en el estado (preset y proyecto) y arranca
    // file vacío = None: para el aparato y el preset queda sin firmware
    void chooseFm1 (const juce::File& file)
    {
        apvts.state.setProperty (fm1MemoryProp, juce::String(), nullptr); // (la memoria era del otro: este trae la suya)
        apvts.state.setProperty (fm1FirmwareProp, file == juce::File() ? juce::String() : file.getFullPathName(), nullptr);
        rescanFm1();
    }

    // Gravis UltraSound (cualquier hilo salvo el de audio): lee los patches de la carpeta y publica el juego. Una vez al elegir
    // el motor; "Rescan" o una carpeta nueva lo repiten
    void rebuildGus()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        gusBuilt = true;
        juce::String report;
        auto bank = GusBank::load (gusPatchFolder(), report);
        juce::StringArray names; // por índice del banco: el display los muestra sin tocar el banco (que se libera en el audio)
        if (bank != nullptr)
            for (const auto& p : bank->patches) names.add (p->name);
        gusEngine.slot.replace (std::move (bank));
        const juce::ScopedLock sl (sampleInfoLock);
        gusStatus = report;
        gusPatchNames = names;
    }
    void setGusFolder (const juce::File& folder) { setGusPatchFolder (folder); rebuildGus(); }

    // DDSP Neural Network (cualquier hilo salvo el de audio): lee los modelos de la carpeta y los publica. Una vez al elegir el
    // motor; "Rescan" o una carpeta nueva lo repiten. Primero la variante elegida (float16 o float32); las familias que solo estén
    // en la otra se cargan de ella
    void rebuildDdsp()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        ddspBuilt = true;
        const auto folder = ddspModelFolder();
        auto files = folder.findChildFiles (juce::File::findFiles, true, "*.safetensors");
        files.sort();
        auto bank = std::make_unique<Ddsp::Bank>();
        juce::StringArray problems;
        const auto precision = ddspModelPrecision();
        int found = 0;
        const auto readAll = [&] (const juce::String& version)
        {
            for (const auto pass : { precision, 1 - precision })
                for (const auto& f : files)
                    if (const auto error = Ddsp::Reader::load (f, *bank, pass, &found, version); error.isNotEmpty())
                        problems.addIfNotAlreadyThere (f.getFileName() + " " + error);
        };
        if (const auto chosen = ddspModelVersion(); chosen.isNotEmpty())
            readAll (chosen); // primero la versión elegida con Load...
        readAll ({});                 // y lo que ella no traiga, de las demás
        ddspFound = found; ddspWanted = precision;
        auto status = problems.joinIntoString ("; ");
        if (status.isEmpty() && ! bank->any()) status = "No model files (.safetensors) in " + folder.getFullPathName();
        ddspSlot.replace (bank->any() ? std::move (bank) : nullptr);
        const juce::ScopedLock sl (sampleInfoLock);
        ddspStatus = status;
    }
    void setDdspFolder (const juce::File& folder) { setDdspModelFolder (folder); rebuildDdsp(); }
    // Variante de los pesos: la elegida (0 float16, 1 float32) y las que hay en la carpeta (bit 0 fp16, bit 1 fp32)
    int ddspPrecision() const { return ddspWanted.load(); }
    int ddspVariants() const { return ddspFound.load(); }
    void setDdspPrecision (int precision) { setDdspModelPrecision (precision); rebuildDdsp(); }
    // Load...: ese fichero manda, así que fija también su variante y su versión
    void chooseDdspFile (const juce::File& file)
    {
        Ddsp::Bank probe; int found = 0;
        Ddsp::Reader::load (file, probe, -1, &found);
        if (found == 1 || found == 2) setDdspModelPrecision (found - 1);
        for (const auto& family : probe.family)
            if (family != nullptr)
                setDdspModelVersion (family->version);
        if (file.isAChildOf (ddspModelFolder())) rebuildDdsp(); else setDdspFolder (file.getParentDirectory());
    }
    // Auto Harmony desde el panel: el cantante part (0 S - 3 B) lleva la nota; part < 0, lo suelta
    void ddspSing (int part, int note) { ddspEngine.singRequest = part < 0 ? 0 : ((juce::jlimit (0, 3, part) + 1) << 8) | juce::jlimit (0, 127, note); }
    juce::String getDdspStatus() const { const juce::ScopedLock sl (sampleInfoLock); return ddspStatus; }
    DdspEngine::Monitor& getDdspMonitor() { return ddspEngine.monitor; }
    // Math (Portable / Native): propiedad de la instancia, como la calidad del ladder: con el proyecto, no en los presets
    bool isDdspNative() const { return ddspEngine.nativeMath.load(); }
    void setDdspNative (bool native) { apvts.state.setProperty (ddspMathProp, native ? 1 : 0, nullptr); ddspEngine.nativeMath = native; }
    DataSlot<Ddsp::Bank> ddspSlot; // la UI lo lee con withCurrent

    // Letra de las voces (Engines/DdspLyrics.h): el texto y las sílabas corregidas a mano, con el proyecto y los presets
    static constexpr const char* ddspLyricsProp = "ddspLyrics";
    static constexpr const char* ddspLyricsEditsProp = "ddspLyricsEdits";
    DataSlot<Ddsp::Lyrics::Score> ddspLyricsSlot; // la UI la lee con withCurrent

    void singDdspFrom (int syllable) { ddspEngine.lyricsRequest = syllable; } // la próxima tecla, desde esa sílaba
    void rewindDdspLyrics() { ddspEngine.lyricsRequest = DdspEngine::rewindLyrics; } // cualquier hilo

    // Nota de prueba del panel, en un motor suyo (hilo de mensajes): lo que sale de la red con los parámetros actuales
    void previewDdsp (DdspEngine& e, const Ddsp::Bank* bank, int key, float vel) const { e.preview (params, bank, key, vel); }

    // TR-909 (cualquier hilo salvo el de audio): lee las ROM de charles y platillos de su carpeta y las publica. Una vez al
    // elegir ese kit; "Rescan" o una carpeta nueva lo repiten. Son 96 KiB: se quedan cargadas aunque se cambie de kit
    void rebuildTr909Roms()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        tr909RomsBuilt = true;
        juce::String report;
        drumMachine.rom909.replace (Tr909Roms::load (tr909RomFolder(), report));
        const juce::ScopedLock sl (sampleInfoLock);
        tr909RomStatus = report;
    }
    void setTr909Folder (const juce::File& folder) { setTr909RomFolder (folder); rebuildTr909Roms(); }
    juce::String getTr909RomStatus() const { const juce::ScopedLock sl (sampleInfoLock); return tr909RomStatus; }
    // Charles y platillos que suenan con las ROM cargadas (0 = ninguno; la UI avisa)
    int tr909RomCount() const
    {
        int n = 0;
        drumMachine.rom909.withCurrent ([&n] (const Tr909Roms* r) { if (r != nullptr) for (auto p : r->present) n += p ? 1 : 0; });
        return n;
    }
    bool wantsTr909Roms() const { return (int) params.engine->load() == 5 && kitFromModel (params.drumModel->load()) == kit909; }

    // TR-727 (como el 909): sus cuatro ROM de sonido, de su carpeta. Sin ellas, el kit calla
    void rebuildTr727Roms()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        tr727RomsBuilt = true;
        juce::String report;
        drumMachine.rom727.replace (Tr727Roms::load (tr727RomFolder(), report));
        const juce::ScopedLock sl (sampleInfoLock);
        tr727RomStatus = report;
    }
    void setTr727Folder (const juce::File& folder) { setTr727RomFolder (folder); rebuildTr727Roms(); rhythmSeedTried[(size_t) UserRhythms::Target::tr727] = false; }
    juce::String getTr727RomStatus() const { const juce::ScopedLock sl (sampleInfoLock); return tr727RomStatus; }
    // ROM del TR-727 cargadas (0-4; la UI avisa si faltan)
    int tr727RomCount() const
    {
        int n = 0;
        drumMachine.rom727.withCurrent ([&n] (const Tr727Roms* r) { if (r != nullptr) for (auto p : r->present) n += p ? 1 : 0; });
        return n;
    }
    bool wantsTr727Roms() const { return (int) params.engine->load() == 5 && kitFromModel (params.drumModel->load()) == kit727; }

    // TR-707 (la misma plataforma; Tr727Roms con is707): sus cuatro ROM de sonido, de su carpeta. Sin ellas, el kit calla
    void rebuildTr707Roms()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        tr707RomsBuilt = true;
        juce::String report;
        drumMachine.rom707.replace (Tr727Roms::load (tr707RomFolder(), report, true));
        const juce::ScopedLock sl (sampleInfoLock);
        tr707RomStatus = report;
    }
    void setTr707Folder (const juce::File& folder) { setTr707RomFolder (folder); rebuildTr707Roms(); rhythmSeedTried[(size_t) UserRhythms::Target::tr707] = false; }
    juce::String getTr707RomStatus() const { const juce::ScopedLock sl (sampleInfoLock); return tr707RomStatus; }
    int tr707RomCount() const
    {
        int n = 0;
        drumMachine.rom707.withCurrent ([&n] (const Tr727Roms* r) { if (r != nullptr) for (auto p : r->present) n += p ? 1 : 0; });
        return n;
    }
    bool wantsTr707Roms() const { return (int) params.engine->load() == 5 && kitFromModel (params.drumModel->load()) == kit707; }
    // Los dos modelos de la plataforma por el kit (la UI del 727 sirve a los dos)
    int tr7RomCount (bool is707) const { return is707 ? tr707RomCount() : tr727RomCount(); }
    juce::String getTr7RomStatus (bool is707) const { return is707 ? getTr707RomStatus() : getTr727RomStatus(); }
    void rebuildTr7Roms (bool is707) { if (is707) rebuildTr707Roms(); else rebuildTr727Roms(); }
    void setTr7Folder (bool is707, const juce::File& folder) { if (is707) setTr707Folder (folder); else setTr727Folder (folder); }

    // DMX: sus 15 EPROM de sonido, de su carpeta. Sin ellas, el kit calla
    void rebuildDmxRoms()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        dmxRomsBuilt = true;
        juce::String report;
        drumMachine.romDmx.replace (Dmx::Roms::load (dmxRomFolder(), report));
        const juce::ScopedLock sl (sampleInfoLock);
        dmxRomStatus = report;
    }
    void setDmxFolder (const juce::File& folder)
    {
        setDmxRomFolder (folder);
        rebuildDmxRoms();
    }
    juce::String getDmxRomStatus() const
    {
        const juce::ScopedLock sl (sampleInfoLock);
        return dmxRomStatus;
    }
    int dmxRomCount() const
    {
        int count = 0;
        const auto readCount = [&count] (const Dmx::Roms* roms)
        {
            if (roms != nullptr)
                count = roms->count();
        };
        drumMachine.romDmx.withCurrent (readCount);
        return count;
    }
    bool wantsDmxRoms() const { return (int) params.engine->load() == 5 && getDrumKit() == kitDmx; }

    // Simmons SDS-V: las EPROM de su charles y su platillo, de su carpeta. Sin ellas callan esos dos módulos
    void rebuildSdsvRoms()
    {
        const juce::ScopedLock loadLock (engineLoadLock);
        sdsvRomsBuilt = true;
        juce::String report;
        drumMachine.romSdsv.replace (Sdsv::Roms::load (sdsvRomFolder(), report));
        const juce::ScopedLock sl (sampleInfoLock);
        sdsvRomStatus = report;
    }
    void setSdsvFolder (const juce::File& folder)
    {
        setSdsvRomFolder (folder);
        rebuildSdsvRoms();
    }
    juce::String getSdsvRomStatus() const
    {
        const juce::ScopedLock sl (sampleInfoLock);
        return sdsvRomStatus;
    }
    bool hasSdsvChip (int module) const
    {
        auto isLoaded = false;
        const auto readChip = [&isLoaded, module] (const Sdsv::Roms* roms)
        {
            isLoaded = roms != nullptr && roms->chipOf (module) != nullptr;
        };
        drumMachine.romSdsv.withCurrent (readChip);
        return isLoaded;
    }
    int sdsvRomCount() const { return (hasSdsvChip (Sdsv::hihat) ? 1 : 0) + (hasSdsvChip (Sdsv::cymbal) ? 1 : 0); }
    bool wantsSdsvRoms() const { return (int) params.engine->load() == 5 && getDrumKit() == kitSdsv; }
    juce::uint32 sdsvLitModules() const { return drumMachine.sdsvLitModules(); }

    // Salidas separadas de la Drum Machine (Engines/DrumOutputs.h). Es de la instancia, como la calidad del ladder: va
    // en el proyecto y los presets no la cambian. Hace falta aunque el DAW ya abra y cierre cada salida: algunos las abren
    // todas, y con ellas abiertas la batería desaparecería de la mezcla. Hilo de mensajes
    void setDrumSeparate (bool shouldBeSeparate)
    {
        apvts.state.setProperty (drumSeparateProp, shouldBeSeparate ? 1 : 0, nullptr);
        isDrumSeparate = shouldBeSeparate;
    }
    bool getDrumSeparate() const { return isDrumSeparate.load(); }

    // Canales de las salidas que el DAW tiene abiertas, dentro del bloque
    DrumOutputs::Destinations separateDestinations (juce::AudioBuffer<float>& ioBuffer) const
    {
        DrumOutputs::Destinations destinations;
        for (int i = 0; i < DrumOutputs::maxOutputs; ++i)
        {
            const auto* bus = getBus (false, i + 1);
            if (bus == nullptr || ! bus->isEnabled())
                continue;
            const auto first = getChannelIndexInProcessBlockBuffer (false, i + 1, 0);
            const auto numBusChannels = bus->getNumberOfChannels();
            if (first + numBusChannels > ioBuffer.getNumChannels())
                continue;
            auto& destination = destinations[(size_t) i];
            destination.left = ioBuffer.getWritePointer (first);
            destination.right = numBusChannels > 1 ? ioBuffer.getWritePointer (first + 1) : nullptr;
        }
        return destinations;
    }

    // Las separadas no pasan por los efectos, pero sí por el nivel del motor y Output Gain: así suman lo mismo que la
    // mezcla
    void applySeparateGain (juce::AudioBuffer<float>& ioBuffer, float gain)
    {
        for (const auto& destination : separateDestinations (ioBuffer))
            for (auto* channel : { destination.left, destination.right })
                if (channel != nullptr)
                    juce::AudioBuffer<float> (&channel, 1, ioBuffer.getNumSamples())
                        .applyGainRamp (0, ioBuffer.getNumSamples(), lastSeparateGain, gain);
        lastSeparateGain = gain;
    }

    // Voces que suenan (tarjeta * 3 + variación), un bit cada una
    juce::uint32 dmxPlayingVoices() const { return drumMachine.dmxPlayingVoices(); }

    // DMX: las teclas y el display de su secuenciador (hilo de mensajes)
    DmxSeq::Console& getDmxConsole() { return dmxConsole; }
    const DmxSeq::Console& getDmxConsole() const { return dmxConsole; }

    // Pasa al reproductor lo que ha cambiado y lo deja pendiente de guardar
    void publishDmxMemory()
    {
        drumMachine.dmxMemory.replace (std::make_unique<DmxSeq::Memory> (dmxConsole.getMemory()));
        isDmxMemoryUnsaved = true;
    }

    // Que la DMX tenga sus secuencias desde el primer bloque, también en un render sin bucle de mensajes. Solo hace
    // falta la primera vez. Si el host prepara desde otro hilo, la consola no se toca (es del hilo de mensajes): el
    // audio recibe su copia y el temporizador cargará la de la consola
    void prepareDmxMemory()
    {
        if (! wantsDmxRoms() || isDmxMemoryLoaded)
            return;
        if (juce::MessageManager::existsAndIsCurrentThread())
            syncDmxMemory();
        else
            drumMachine.dmxMemory.replace (std::make_unique<DmxSeq::Memory> (DmxSeq::loadMachineMemory()));
    }

    // Guarda los cambios. Sin ellos, relee el fichero si lo ha escrito otra instancia. Una vez por segundo, en el hilo
    // de mensajes
    void syncDmxMemory()
    {
        const auto file = DmxSeq::memoryFile();
        if (isDmxMemoryUnsaved && isDmxMemoryLoaded)
        {
            isDmxMemoryUnsaved = ! DmxSeq::writeMemory (file, dmxConsole.getMemory());
            dmxMemoryTime = file.getLastModificationTime();
            return;
        }
        if (isDmxMemoryLoaded && file.getLastModificationTime() == dmxMemoryTime)
            return;
        dmxConsole.setMemory (DmxSeq::loadMachineMemory());
        publishDmxMemory();
        isDmxMemoryUnsaved = false;
        isDmxMemoryLoaded = true;
        dmxMemoryTime = file.getLastModificationTime();
    }

    // Banco DX7 (.syx) del motor FM: la ruta va en la propiedad de estado "dx7Bank" (preset y proyecto). Sus voces, en
    // dx7BankVoices (hilo de mensajes: lista del bloque FM) y, ya convertidas a parámetros, en dx7ProgramSlot para el Program
    // Change, que el DX7 usa para elegir voz (0-31 = voz 1-32)
    static constexpr const char* dx7BankProp = "dx7Bank";
    juce::String loadDx7Bank (const juce::File& file) // hilo de mensajes; devuelve el error o vacío
    {
        std::vector<Dx7Syx::Voice> voices;
        if (const auto error = Dx7Syx::loadVoices (file, voices); error.isNotEmpty())
            return error;
        publishDx7Bank (std::move (voices), file.getFullPathName());
        apvts.state.setProperty (dx7BankProp, file.getFullPathName(), nullptr);
        return {};
    }
    const std::vector<Dx7Syx::Voice>& getDx7BankVoices() const { return dx7BankVoices; }
    int getDx7BankVersion() const { return dx7BankVersion; }
    // Elige una voz del banco desde la UI: un paso de deshacer (parámetros y pantalla)
    void selectDx7Voice (int index)
    {
        if (index < 0 || index >= (int) dx7BankVoices.size())
            return;
        undoHistory.beginGroup();
        Dx7Syx::apply (dx7BankVoices[(size_t) index], apvts);
        setDx7VoiceProperty (index);
        undoHistory.endGroup();
        setFmOperatorStatus (0x3F); // cargar una voz enciende los 6 operadores (FW:2610)
    }
    // OPERATOR ON-OFF del DX7 (botones 1-6 en EDIT): bit 5 = OP1 ... bit 0 = OP6, como M_PATCH_OPERATOR_STATUS_CURRENT. De la
    // instancia, no del preset (en el DX7 tampoco es de la voz). Cuenta desde la siguiente nota
    int getFmOperatorStatus() const { return fmEngine.operatorStatus.load(); }
    void setFmOperatorStatus (int status) { fmEngine.operatorStatus = status & 0x3F; }
    bool isFmOperatorOn (int op) const { return ((getFmOperatorStatus() >> (6 - op)) & 1) != 0; }
    void toggleFmOperator (int op) { if (op >= 1 && op <= 6) setFmOperatorStatus (getFmOperatorStatus() ^ (1 << (6 - op))); }
    float getPolivoksLfo() const { return polivoks.lfoOut.load (std::memory_order_relaxed); } // LED del МОДУЛЯТОР (-1..1)
    juce::String getGusStatus() const { const juce::ScopedLock sl (sampleInfoLock); return gusStatus; }
    // FM-1: estado (el error al arrancar, o el del emulador en marcha) y pantalla para la interfaz
    Fm1Engine::View getFm1View() const
    {
        auto v = fm1Engine.view();
        const juce::ScopedLock sl (sampleInfoLock);
        if (! v.live && fm1StartError.isNotEmpty())
            v.status = fm1StartError;
        return v;
    }
    bool takeFm1Screen (std::vector<uint16_t>& to, uint64_t& rev, bool& on) { return fm1Engine.takeScreen (to, rev, on); }
    void fm1Panel (const fm1::PanelAction& a) { fm1Engine.panel (a); }
    bool fm1TakeLeds (std::array<float, 41>& to, uint64_t& rev) { return fm1Engine.takeLeds (to, rev); }
    // La octava del teclado de KoniSynth (Z / X) cambió: con el motor FM-1, también OCT- / OCT+ del firmware (teclas 0 y 1 de
    // la matriz), una pulsación por octava. Su octava solo mueve sus 27 teclas: el MIDI que entra no se transpone (medido en
    // V15, GHOULBOX, GR!MM, Felucca y JIANT), así que el tono no cambia dos veces
    void fm1Octave (int steps)
    {
        if ((int) params.engine->load() != 16)
            return;
        for (int i = 0; i < std::abs (steps); ++i)
            fm1Engine.tap (steps < 0 ? 0 : 1);
    }
    // Latencia del FM-1 (ajuste global, config.settings): la cola del emulador. El host recibe la nueva en el siguiente bloque
    int fm1Latency() const { return (int) std::lround (fm1Engine.latencyMs()); }
    void setFm1Latency (int ms)
    {
        setFm1LatencyMs (ms);
        fm1Engine.setLatencyMs (ms);
    }
    juce::StringArray getGusPatchNames() const { const juce::ScopedLock sl (sampleInfoLock); return gusPatchNames; }
    const GusEngine::View& getGusView() const { return gusEngine.view; }
    bool hasGusBank() const { bool has = false; gusEngine.slot.withCurrent ([&has] (const GusBank* b) { has = b != nullptr; }); return has; }
    juce::String getMt32Status() const { const juce::ScopedLock sl (sampleInfoLock); return mt32Status; }
    juce::String getMt32Lcd() const { return mt32Engine.lcdText(); }
    bool getMt32Led() const { return mt32Engine.lcdLed(); }
    juce::StringArray getMt32ProgramNames() const { return mt32Engine.programNames(); }
    juce::StringArray getMt32ProgramGroups() const { return mt32Engine.programGroups(); }
    juce::uint32 getMt32ProgramNamesVersion() const { return mt32Engine.programNamesVersion(); }
    juce::uint32 getVl1Notes() const { return vl1.displayNotes(); }
    int getVl1Pulse() const { return vl1.rhythmPulse(); }
    int getDrumLed() const { return drumMachine.currentLed(); }
    // TAP de la 808 (DrumMachine::intro808 / fill808): intro = armar o desarmar la intro (parado); si no, pedir un fill-in
    void drum808Tap (bool intro) { if (intro) drumMachine.intro808.store (! drumMachine.intro808.load()); else drumMachine.fill808.store (true); }
    bool drum808IntroArmed() const { return drumMachine.intro808.load(); }
    // COMPOSE de la 808 (DrumMachine: composeArm...): armar antes de arrancar, recoger los compases grabados
    // CR-78: START/STOP (con FADE OUT, baja y luego para), tecla MANUAL de la variación y tiempo del compás (LED de TEMPO)
    void cr78StartStop() { drumMachine.startStop78.store (true); }
    // Ritmo de la Drum Machine parado por PANIC (botón, CC 120 o el agente) y su reanudación con Play (hilo de mensajes)
    bool isDrumRhythmStopped() const { return drumMachine.rhythmStoppedShown.load (std::memory_order_relaxed); }
    void resumeDrumRhythm() { drumMachine.resumeRhythm.store (true); }
    // Mini Pops 7: voces fijas (QUIJADA, GUIRO, TAMBOURINE) sonando sin ritmo, y su parada con Stop del lateral
    bool isMpFixedArmed() const { return drumMachine.fixedMpArmed.load (std::memory_order_relaxed); }
    void holdMpFixed (bool hold) { drumMachine.holdFixedMp.store (hold, std::memory_order_relaxed); }
    bool isOmniRhythmStopped() const { return omnichord.rhythmStoppedShown.load (std::memory_order_relaxed); }
    void resumeOmniRhythm() { omnichord.resumeRhythm.store (true); }
    void cr78SelectStopped() { drumMachine.hold78.store (true); } // tecla de ritmo con el CR-78 parado: elige sin arrancar
    void cr78Manual() { drumMachine.manual78.store (true); }
    int get78Beat() const { return drumMachine.beat78.load (std::memory_order_relaxed); }
    bool is78Running() const { return drumMachine.running78.load (std::memory_order_relaxed); }
    void arm808Compose (int start, bool edit) { drumMachine.composeEditArm.store (edit); drumMachine.composeArm.store (start); }
    void cancel808Compose() { drumMachine.composeArm.store (-1); }
    bool is808Composing() const { return drumMachine.composing.load(); }
    bool take808ComposeEnded() { return drumMachine.composeEnded.exchange (false); }
    int take808Composed (int i) { return drumMachine.composed[(size_t) i].exchange (0); }
    int get808ComposeEnd() const { return drumMachine.composeEnd.load(); }
    int get808Playing() const { return drumMachine.playing808.load (std::memory_order_relaxed); }
    int get808BasicAb() const { return drumMachine.basicAb808.load (std::memory_order_relaxed); }
    void set808LoopIf (bool on) { drumMachine.loopIf808.store (on); }
    // TR-606 (DrumMachine: stepReset606...): STEP RESET, salto al D.S., compás de arranque de TRACK PLAY (índice en la memoria
    // de 704), patrón que suena (1-32; 0 nada) y compás de la pista que suena (índice; -1 fuera de TRACK PLAY)
    void drum606StepReset() { drumMachine.stepReset606.store (true); }
    // PAiA 3750: pads de su secuenciador (PaiaSequencer::Pad); el audio los aplica en el bloque siguiente
    void paiaTouch (int pad, bool down) { drumMachine.paia.touch (pad, down); }
    bool isPaiaHeld (int pad) const { return drumMachine.paia.isHeld (pad); }
    int getPaiaScore() const { return drumMachine.paia.score.load(); }
    void setPaiaScore (int i) { drumMachine.paia.score.store (juce::jlimit (0, 1, i)); }
    bool getPaiaSave() const { return paiaSave.load(); }
    void setPaiaSave (bool on) { paiaSave.store (on); }
    // LED: bit 0 PROGRAM, 1 BRIDGE, 2 en marcha (PLAY)
    int getPaiaLeds() const
    {
        const auto& paia = drumMachine.paia;
        return (paia.isProgramming() ? 1 : 0) | (paia.isInBridge() ? 2 : 0) | (paia.isPlaying() ? 4 : 0);
    }
    int getPaiaCounter() const { return drumMachine.paia.currentEvent(); }
    void drum606Segno() { drumMachine.segno606.store (true); }
    void set606TrackStart (int index) { drumMachine.trackStart606.store (index); }
    int get606Playing() const { return drumMachine.playing606.load (std::memory_order_relaxed); }
    int get606Bar() const { return drumMachine.bar606.load (std::memory_order_relaxed); }
    // TR-909 (DrumMachine: block909...): bloque de dos teclas (último patrón 1-96; 0 ninguno), STOP/CONT (el siguiente arranque
    // sigue donde se paró), CYCLE, compás de arranque de TRACK PLAY; patrón que suena (1-96; 0 nada), compás de la pista (-1
    // fuera de TRACK PLAY) y si la pista acabó
    void set909Block (int last) { drumMachine.block909.store (last); }
    void drum909Continue() { drumMachine.cont909.store (true); }
    void drum909Restart() { drumMachine.restart909.store (true); } // START tras el final de una pista
    void set909Cycle (bool on) { drumMachine.cycle909.store (on); }
    bool get909Cycle() const { return drumMachine.cycle909.load(); }
    void set909TrackStart (int bar) { drumMachine.trackStart909.store (bar); }
    int get909Playing() const { return drumMachine.playing909.load (std::memory_order_relaxed); }
    void set909Guide (bool on) { drumMachine.guide909.store (on); } // TAP WRITE: guía de Rim Shot en cada negra
    float get909Phase() const { return drumMachine.phase909.load (std::memory_order_relaxed); } // fase en el paso (0-1)
    // TR-727 (DrumMachine: cont727, playing727): STOP/CONT sigue donde se paró; patrón que suena (1-64; 0 nada)
    void drum727Continue() { drumMachine.cont727.store (true); }
    void drum727Restart() { drumMachine.restart727.store (true); } // START tras el final de una pista
    void set727TrackStart (int bar) { drumMachine.trackStart727.store (bar); } // compás de arranque de TRACK PLAY (0-...)
    void set727Single (bool on) { drumMachine.single727.store (on); }   // STEP / TAP WRITE: solo el patrón, sin su cadena
    void set727Guide (bool on) { drumMachine.guide727.store (on); }     // TAP WRITE: guía de agogó alto en cada negra
    int get727Playing() const { return drumMachine.playing727.load (std::memory_order_relaxed); }
    int get727Bar() const { return drumMachine.bar727.load (std::memory_order_relaxed); }
    bool get727Ended() const { return drumMachine.ended727.load (std::memory_order_relaxed); }
    float get727Phase() const { return drumMachine.phase727.load (std::memory_order_relaxed); }
    int get909Bar() const { return drumMachine.bar909.load (std::memory_order_relaxed); }
    bool get909Ended() const { return drumMachine.ended909.load (std::memory_order_relaxed); }
    // Como TRACK 1 + PATTERN 1 al encender el aparato: el banco I vuelve a la memoria de fábrica del ROM v1.0 (borra sus 48
    // patrones y sus 4 pistas). false si la carpeta de ROM no tiene ese ROM
    bool load909Factory()
    {
        const auto ok = UserRhythms::Tr909Factory::loadFactory (tr909RomFolder());
        if (ok)
            updateUserRhythms (UserRhythms::Target::tr909, true);
        return ok;
    }
    // TR-808: sus 16 memorias (A y B) vuelven a los ritmos de fábrica (UserRhythms::Tr808Factory); las pistas se conservan
    bool load808Factory()
    {
        const auto ok = UserRhythms::Tr808Factory::write();
        updateUserRhythms (UserRhythms::Target::tr808, true);
        return ok;
    }
    bool has909FactoryRom() const { return UserRhythms::Tr909Factory::findV1 (tr909RomFolder()).getSize() > 0; }
    // TR-727: como encender con las dos teclas, la memoria vuelve a la de fábrica del ROM de programa OS v1.0 (borra los 64
    // patrones y las 4 pistas). false si la carpeta de ROM no tiene ese ROM
    bool load727Factory()
    {
        const auto ok = UserRhythms::Tr727Factory::loadFactory (tr727RomFolder());
        if (ok)
            updateUserRhythms (UserRhythms::Target::tr727, true);
        return ok;
    }
    bool has727FactoryRom() const { return UserRhythms::Tr727Factory::findProgram (tr727RomFolder()).getSize() > 0; }
    // TR-707: igual, desde su ROM de programa (la imagen de fábrica se busca en él: Tr727Factory)
    bool load707Factory()
    {
        const auto ok = UserRhythms::Tr727Factory::loadFactory (tr707RomFolder(), UserRhythms::Target::tr707);
        if (ok)
            updateUserRhythms (UserRhythms::Target::tr707, true);
        return ok;
    }
    bool has707FactoryRom() const { return UserRhythms::Tr727Factory::findProgram (tr707RomFolder(), UserRhythms::Target::tr707).getSize() > 0; }
    // Kit interno que suena (DrumMachine.h DrumKitId, de drumModel): el editor de ritmos atenúa los carriles que no tiene
    int getDrumKit() const { return kitFromModel (params.drumModel->load()); }
    // Paso del ritmo que suena (-1 parado) para el editor de ritmos de cada motor
    long long getRhythmStep (UserRhythms::Target t) const
    {
        return t == UserRhythms::Target::omnichord ? omnichord.currentStep() : t == UserRhythms::Target::vl1 ? vl1.currentStep()
                                                                                                            : drumMachine.currentStep();
    }
    bool hasMt32Machine() const { bool has = false; mt32Engine.slot.withCurrent ([&has] (const Mt32Machine* m) { has = m != nullptr; }); return has; }
    // Hay tabla publicada en la wavetable which (las incluidas siempre; User File, solo con su fichero cargado) / hay sample
    // cargado en el slot which (hilo de UI; la tira SIGNAL apaga el LED de una capa vacía)
    bool hasWavetable (int which) const { bool has = false; tableSlot (which).withCurrent ([&has] (const WavetableData* w) { has = w != nullptr; }); return has; }
    bool hasSample (int which) const { bool has = false; slotFor (which).withCurrent ([&has] (const SampleData* s) { has = s != nullptr; }); return has; }

    // LED de monitor de los paneles de consola: canales del motor que han sonado desde la última lectura (la pone a 0).
    // 8-Bit: bits de ChipEngine::emitMix. Sin bloquear: un entero atómico que escribe el hilo de audio
    int takeChipActivity() { return chipEngine.takeActivity(); }
    // Ídem para un LED de actividad de todo el motor (Mega Drive, N64): cuenta los bloques en que su salida, antes de los
    // efectos, pasó de -80 dBFS. Contador y no bandera: cada panel guarda el último valor visto, así varios paneles (con
    // temporizador aunque estén ocultos) no se quitan el aviso entre ellos
    juce::uint32 engineSoundCount() const { return engineSound.load (std::memory_order_relaxed); }

    // Panel del Minimoog: lámpara OVERLOAD (1 = la entrada del filtro pasó de 1,2 V) y las dos ruedas, para dibujarlas.
    // Rueda de tono en -1..1 (semitonos / Bend Range) y de modulación en 0..1. Lectura atómica desde el hilo de mensajes
    float getMinimoogOverload() const { return minimoog.overloadOut.load (std::memory_order_relaxed); }
    float getWheelPitch() const
    {
        const auto range = juce::jmax (0.01f, params.bendRange->load());
        return juce::jlimit (-1.0f, 1.0f, params.pitchBend.load() / range);
    }
    float getWheelMod() const { return params.modWheel.load(); }
    float getAlisaLampGlow() const { return alisa.lampGlow(); } // piloto del modulador, de 0 a 1
    bool isBassStationLfoLit() const { return bassStation.isLfoLit(); } // piloto SPEED

    // Hilo de audio: tras el render del motor, antes de los efectos (la cola de un eco no enciende el LED de la consola)
    void markEngineSound (const juce::AudioBuffer<float>& b)
    {
        if (b.getMagnitude (0, b.getNumSamples()) > 1.0e-4f) // -80 dBFS
            engineSound.fetch_add (1, std::memory_order_relaxed);
    }
    std::atomic<juce::uint32> engineSound { 0 };

    juce::String getSampleInfo (int which = sourceSample) const
    {
        const juce::ScopedLock sl (sampleInfoLock);
        return sampleInfos[(size_t) which].text;
    }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override
    {
        VoiceSat::TriodeModel::tables(); // tablas de los modos Triode y Diode Clipper de la saturación: aquí y no en el hilo de audio
        VoiceSat::ClipperModel::tables();
        randomAnchorPending = true; // un render offline empieza aquí: anclaje de la aleatoriedad
        if (agentTap != nullptr)
        {
            if (agentScheduler != nullptr && agentTap->sampleRate() != sampleRate)
                agentScheduler->reset(); // notas del agente programadas a la frecuencia anterior: se descartan
            agentTap->prepare (sampleRate); // otra frecuencia: la captura se vacía y, si hace falta, se amplía
        }
        sessionTransport.prepare (sampleRate);
        // Una vez por proceso; decide si la ruta AVX2 es utilizable. Con KONISYNTH_SIMD_BENCH, su informe de medida va a
        // config.settings (clave simdBench)
        if (const auto bench = runSimdSelfTest(); bench.isNotEmpty())
            setConfigText ("simdBench", bench);
        synth.setCurrentPlaybackSampleRate (sampleRate);
        monoSynth.setCurrentPlaybackSampleRate (sampleRate);
        paraSynth.setCurrentPlaybackSampleRate (sampleRate);
        // Paraphonic: envolventes compartidas de un bloque (sin asignar en el audio; un bloque mayor congela la última muestra)
        params.paraAmp.assign ((size_t) juce::jmax (samplesPerBlock, 8192), 0.0f);
        params.paraFilter.assign (params.paraAmp.size(), 0.0f);
        params.paraBusL.assign (params.paraAmp.size(), 0.0f);
        params.paraBusR.assign (params.paraAmp.size(), 0.0f);
        params.duoHigh.assign (params.paraAmp.size(), -1.0f);
        duoHeld.reset();
        paraAmpEnv.setSampleRate (sampleRate);
        paraFilterEnv.setSampleRate (sampleRate);
        paraAmpEnv.reset();
        paraFilterEnv.reset();
        paraKeys = 0;
        monoFilter.prepare();
        keyboardState.reset();
        theremin.prepare (sampleRate);
        vl1.prepare (sampleRate);
        stylophone.prepare (sampleRate);
        omnichord.prepare (sampleRate);
        drumMachine.prepare (sampleRate);
        updateUserRhythms(); // un render sin bucle de mensajes (bounce, KoniBench) también tiene el banco desde el primer bloque
        prepareDmxMemory();
        fmEngine.prepare (sampleRate);
        chipEngine.prepare (sampleRate, samplesPerBlock);
        polivoks.prepare (sampleRate);
        minimoog.prepare (sampleRate);
        aelita.prepare (sampleRate);
        alisa.prepare (sampleRate);
        bassStation.prepare (sampleRate);
        ddspEngine.prepare (sampleRate);
        ansEngine.prepare (sampleRate);
        easterEgg.prepare (sampleRate);
        mdEngine.prepare (sampleRate, samplesPerBlock);
        snesEngine.prepare (sampleRate, samplesPerBlock);
        n64Engine.prepare (sampleRate, samplesPerBlock);
        updateConsoleSources(); // fuentes de fábrica de N64 y samples de SNES / N64, antes del primer bloque
        oplEngine.prepare (sampleRate, samplesPerBlock);
        mt32Engine.prepare (sampleRate, samplesPerBlock);
        gusEngine.prepare (sampleRate, samplesPerBlock);
        fm1Engine.prepare (sampleRate, samplesPerBlock);
        fm1Engine.setLatencyMs (fm1LatencyMs()); // (ajuste global: lo último que guardó cualquier instancia)
        if ((int) params.engine->load() == 14 && mt32TargetRate() != mt32Rate) // la conversión de Munt depende de la frecuencia
            rebuildMt32();
        if ((int) params.engine->load() == 15 && ! gusBuilt) // Gravis: los patches, la primera vez (también sin editor: KoniBench)
            rebuildGus();
        if ((int) params.engine->load() == 18 && ! ddspBuilt) // DDSP: los modelos, igual
            rebuildDdsp();
        if (wantsTr909Roms() && ! tr909RomsBuilt) // TR-909: sus ROM, la primera vez (también sin editor: KoniBench)
            rebuildTr909Roms();
        if (wantsTr727Roms() && ! tr727RomsBuilt) // TR-727, igual
            rebuildTr727Roms();
        if (wantsTr707Roms() && ! tr707RomsBuilt) // TR-707, igual
            rebuildTr707Roms();
        if (wantsDmxRoms() && ! dmxRomsBuilt) // DMX, igual
            rebuildDmxRoms();
        if (wantsSdsvRoms() && ! sdsvRomsBuilt) // SDS-V, igual
            rebuildSdsvRoms();
        if ((int) params.engine->load() == 16 && ! fm1Tried) // FM-1: el firmware, la primera vez (también sin editor)
            startFm1();
        updateAnsScore(); // la partitura existe antes del primer bloque (no espera al temporizador)
        updateBuiltInWavetable();
        updateMacros();
        updateDdspLyrics();
        perfMacros.update();
        flanger.prepare (sampleRate);
        freqShifter.prepare (sampleRate);
        leslie.prepare (sampleRate);
        spring.prepare (sampleRate);
        equalizer.prepare (sampleRate);
        transient.prepare (sampleRate);
        compressor.prepare (sampleRate);
        deEsser.prepare (sampleRate);
        limiter.prepare (sampleRate);
        ampSim.prepare (sampleRate, samplesPerBlock);
        setLatencySamples (currentLatency());
        arp.prepare (sampleRate);
        sequencer.prepare (sampleRate);
        chordMemory.prepare();
        noteScale.prepare();
        vocoder.prepare (sampleRate);
        formant.prepare (sampleRate);
        inputMono.assign ((size_t) juce::jmax (samplesPerBlock, 1), 0.0f);
        inputLeft.assign ((size_t) juce::jmax (samplesPerBlock, 1), 0.0f);
        inputRight.assign ((size_t) juce::jmax (samplesPerBlock, 1), 0.0f);
        lastInputGain = juce::Decibels::decibelsToGain (params.inputGain->load());

        echo.prepare ({ sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) getMainBusNumOutputChannels() });
        echo.setMaximumDelayInSamples ((int) std::ceil (sampleRate * 1.1)); // 1000 ms máx + 10 % de margen
        echoDelay.reset (sampleRate, 0.05); // 50 ms de rampa al girar Time: sin clicks
        for (auto& b : bbd) b.prepare (sampleRate);

        // Válvula: 2x (1 etapa) con half-band IIR polifásico: su latencia se comunica al host con la válvula encendida (currentLatency)
        tubeOversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) getMainBusNumOutputChannels(), 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            true, false);
        tubeOversampling->initProcessing ((size_t) samplesPerBlock);
        maxBlockSize = samplesPerBlock;
        dcCoef = 1.0f - juce::MathConstants<float>::twoPi * 10.0f / (float) sampleRate; // DC blocker a 10 Hz

        chorus.prepare (sampleRate, samplesPerBlock);
        media.prepare (sampleRate, samplesPerBlock, getMainBusNumOutputChannels());
        underwater.prepare (sampleRate);

        reverb.prepare (sampleRate);

        lastGain = gainLinearFromDb (params.gain->load());
        lastEngineTrim = gainLinearFromDb (engineTrimFor ((int) params.engine->load()));
        lastSeparateGain = lastEngineTrim * lastGain;
    }

    void releaseResources() override {}

    // Bypass del host: silencio (el de JUCE deja pasar el bus de entrada, activo por defecto para el vocoder y el monitor:
    // juce_AudioProcessor.cpp, processBypassed) y, como los note-off de ese tiempo no llegan a los motores, All Notes Off
    // (CC 123) en los 16 canales al volver; también tras reset (el host lo llama al parar el procesamiento). No el PANIC
    // completo: ese pausa el reproductor, para los ritmos, corta las colas y cierra la sesión del agente
    void processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        buffer.clear();
        notesOffRequested = true;
    }
    void reset() override { notesOffRequested = true; }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto& out = layouts.getMainOutputChannelSet();
        const auto& in  = layouts.getMainInputChannelSet();
        for (int bus = 1; bus < layouts.outputBuses.size(); ++bus) // salidas separadas de la Drum Machine
        {
            const auto& separate = layouts.getChannelSet (false, bus);
            if (! separate.isDisabled() && separate != juce::AudioChannelSet::mono()
                && separate != juce::AudioChannelSet::stereo())
                return false;
        }
        return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
            && (in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
    }

    // All Sound Off (CC 120 con valor 0, en el canal de entrada) a mitad de bloque: el bloque se parte en su posición; lo de
    // antes suena como sin el evento y lo de después empieza con el panic (como un CC 120 al principio de un bloque). Antes el
    // panic se aplicaba al principio del bloque que lo traía: hasta un bloque de adelanto (medido: 224 muestras, 4,7 ms a
    // 256 / 48 kHz). El segundo tramo ve la misma posición del host que el primero (sin efecto tras el panic, que para todo)
    void processBlock (juce::AudioBuffer<float>& ioBuffer, juce::MidiBuffer& midi) override
    {
        if (notesOffRequested.exchange (false)) // tras un bypass o un reset del host (processBlockBypassed)
        {
            // Delante de lo que traiga el bloque: addEvent pone un evento detrás de los de su misma muestra, y las notas de la
            // muestra 0 (la primera al dar a Play) se apagaban nada más empezar
            splitHead.clear();
            for (int ch = 1; ch <= 16; ++ch)
            {
                const juce::uint8 off[3] { (juce::uint8) (0xB0 | (ch - 1)), 123, 0 };
                splitHead.addEvent (off, 3, 0);
            }
            splitHead.addEvents (midi, 0, -1, 0);
            midi.clear();
            midi.addEvents (splitHead, 0, -1, 0);
        }
        const auto n = ioBuffer.getNumSamples();
        const auto cut = allSoundOffAt (midi);
        if (cut <= 0 || cut >= n)
        {
            processSegment (ioBuffer, midi);
            return;
        }
        splitHead.clear();
        splitTail.clear();
        for (const auto m : midi)
            if (m.samplePosition < cut)
                splitHead.addEvent (m.data, m.numBytes, m.samplePosition);
            else
                splitTail.addEvent (m.data, m.numBytes, m.samplePosition - cut);
        juce::AudioBuffer<float> head (ioBuffer.getArrayOfWritePointers(), ioBuffer.getNumChannels(), 0, cut);
        juce::AudioBuffer<float> tail (ioBuffer.getArrayOfWritePointers(), ioBuffer.getNumChannels(), cut, n - cut);
        processSegment (head, splitHead);
        processSegment (tail, splitTail);
        midi.clear();
        midi.addEvents (splitHead, 0, -1, 0);
        midi.addEvents (splitTail, 0, -1, cut);
    }

    // Posición del primer All Sound Off válido del bloque (-1 si no hay): CC 120 con valor 0 (los demás valores los descarta
    // el filtro de mensajes de modo) en el canal de entrada elegido, o en cualquiera
    int allSoundOffAt (const juce::MidiBuffer& midi) const
    {
        const auto inChannel = (int) params.midiInChannel->load();
        for (const auto m : midi)
            if (m.numBytes == 3 && (m.data[0] & 0xf0) == 0xb0 && m.data[1] == 120 && m.data[2] == 0
                && (inChannel <= 0 || (m.data[0] & 0x0f) + 1 == inChannel))
                return m.samplePosition;
        return -1;
    }

    // Pitch bend global: el de cualquier canal o, en MPE, solo el del maestro (canal 1); en semitonos con el Bend Range
    bool isGlobalBend (const juce::MidiMessage& m) const
    {
        return m.isPitchWheel() && ! (params.mpeOn->load() > 0.5f && m.getChannel() != 1);
    }
    float bendSemitones (const juce::MidiMessage& m) const
    {
        return (float) (m.getPitchWheelValue() - 8192) / 8192.0f * params.bendRange->load();
    }

    // Teclas que eligen un sonido: la Drum Machine y las partes de ritmo del MT-32 y del GUS
    bool keysPickSounds() const
    {
        const auto engine = (int) params.engine->load();
        return engine == 5 || (engine == 14 && params.mt32Mode->load() > 0.5f) || (engine == 15 && params.gusMode->load() > 0.5f);
    }

    // Pad X/Y en los motores que se tocan por notas: las suyas se añaden a las del bloque. El Theremin y el DDSP leen su pad ellos
    // mismos, y donde cada tecla es un sonido no hay altura que deslizar. Al cambiar de motor, la nota mantenida (Hold) se apaga
    void playPadHand (juce::MidiBuffer& midi, int numSamples, bool hasOtherNotes)
    {
        constexpr int thereminIndex = 1, ddspIndex = 18, channel = 1;
        constexpr float velocity = 0.8f; // como las placas del Stylophone: el pad no mide la fuerza
        const auto engine = (int) params.engine->load();
        if (engine != padEngine && soundingPad != nullptr)
            silencePad (soundingPad);
        padEngine = engine;
        const auto* levelId = engine == thereminIndex ? "thereminVolume" : "padY";
        soundingPad = apvts.getParameter (levelId)->getValue() > 0.0f ? levelId : nullptr;

        PadHand::Input hand;
        const auto range = PadHand::Range::fromOctaves ((int) params.padLow->load(), (int) params.padHigh->load());
        hand.pitch = range.pitchOf (params.padX->load());
        if (engine != thereminIndex && engine != ddspIndex && ! keysPickSounds())
            hand.y = params.padY->load();
        if ((int) params.scaleMode->load() != ScaleQuantizer::off)
            hand.scaleMask = ScaleQuantizer::absoluteMask ((int) params.scaleType->load(), (int) params.scaleRoot->load());
        hand.widestOffset = takesPitchByMidi() ? PadHand::midiRange : range.width();
        hand.hasOtherNotes = hasOtherNotes;
        hand.touch = touchHands.padTouch();
        const auto notes = padHand.advance (numSamples / getSampleRate(), hand);
        const auto play = [&] (const juce::MidiMessage& message)
        {
            midi.addEvent (message, 0);
            keyboardState.processNextMidiEvent (message); // el piano en pantalla la muestra
        };
        if (notes.on != PadHand::noNote)
            play (juce::MidiMessage::noteOn (channel, notes.on, velocity));
        if (notes.off != PadHand::noNote)
            play (juce::MidiMessage::noteOff (channel, notes.off));
        params.padBend = padHand.offset();
    }

    // Dedos de un panel táctil sobre el pad X/Y (Midi/TouchHands.h): sus notas se añaden a las del bloque. El Theremin
    // y el DDSP leen ellos mismos el último dedo, como hacen con el pad; en las baterías tocan zonas (TouchpadDrums.h)
    void playTouchHands (juce::MidiBuffer& midi, int numSamples)
    {
        constexpr int thereminIndex = 1, ddspIndex = 18;
        const auto snaps = touchSnaps.load (std::memory_order_relaxed);
        const auto movesLevel = touchMovesLevel.load (std::memory_order_relaxed);
        const auto range = PadHand::Range::fromOctaves ((int) params.padLow->load(), (int) params.padHigh->load());
        auto scaleMask = 0; // todas las notas
        if ((int) params.scaleMode->load() != ScaleQuantizer::off)
            scaleMask = ScaleQuantizer::absoluteMask ((int) params.scaleType->load(), (int) params.scaleRoot->load());
        const auto engine = (int) params.engine->load();
        const auto isTheremin = engine == thereminIndex, isDdsp = engine == ddspIndex;
        const auto newest = isTheremin || isDdsp ? touchFingers.newest() : TouchFingers::Finger {};
        const auto newestLevel = movesLevel ? newest.y : 1.0f;
        params.thereminTouch = { isTheremin && newest.isDown, newest.x, newestLevel, snaps, scaleMask };
        params.ddspPadX = params.padX->load();
        params.ddspPadY = params.padY->load();
        if (isDdsp && newest.isDown)
        {
            const auto snapped = (float) PadHand::nearestInScale (range.pitchOf (newest.x), scaleMask);
            params.ddspPadX = snaps ? range.positionOf (snapped) : newest.x;
            params.ddspPadY = newestLevel;
        }

        for (const auto metadata : midi)
            if (const auto message = metadata.getMessage(); message.isNoteOn())
                touchHands.rest (message.getChannel());

        TouchHands::Input input;
        input.seconds = numSamples / getSampleRate();
        input.range = range;
        input.scaleMask = scaleMask;
        input.snapsToNotes = snaps;
        input.movesLevel = movesLevel;
        input.following = touchFollowing();
        input.widestOffset = takesPitchByMidi() ? PadHand::midiRange : range.width();
        input.isActive = ! isTheremin && ! isDdsp && ! keysPickSounds();
        touchHands.advance (touchFingers, input, [&] (const juce::MidiMessage& message)
        {
            midi.addEvent (message, 0);
            keyboardState.processNextMidiEvent (message); // el piano en pantalla la muestra
        });
        for (size_t channel = 0; channel < params.touchBend.size(); ++channel)
        {
            const auto& voice = touchHands.voiceOf ((int) channel + 1);
            params.touchBend[channel] = voice.offset;
            params.touchGain[channel] = voice.gain;
        }
    }

    TouchHands::Following touchFollowing() const
    {
        if (voicesFollowChannels())
            return TouchHands::Following::ownVoices;
        return touchSingleVoice ? TouchHands::Following::lastFinger : TouchHands::Following::shared;
    }

    // El Synth con una voz (o un grupo de Unison) por nota: cada una puede seguir a su dedo. El arpegiador, el
    // secuenciador y Chord Memory hacen notas nuevas, que ya no son de ningún dedo
    bool voicesFollowChannels() const
    {
        constexpr int synthIndex = 0, polyMode = 0, unisonMode = 3;
        const auto mode = params.activeVoiceMode();
        const auto hasOwnVoices = mode == polyMode || (mode == unisonMode && params.unisonPoly);
        const auto isOn = [] (const std::atomic<float>* option) { return option->load() > 0.5f; };
        const auto makesNotes = isOn (params.arpOn) || isOn (params.seqOn) || isOn (params.chordOn);
        return (int) params.engine->load() == synthIndex && hasOwnVoices && ! makesNotes;
    }

    void silencePad (const char* levelId) // suelta la nota que mantiene ese pad
    {
        if (auto* level = apvts.getParameter (levelId); level->getValue() > 0.0f)
            level->setValueNotifyingHost (0.0f);
    }

    // Motores que solo reciben la altura por MIDI: MT-32, GUS y FM-1
    bool takesPitchByMidi() const
    {
        const auto engine = (int) params.engine->load();
        return engine >= 14 && engine <= 16;
    }

    // Pad de KEYS en esos motores: pitch bend con el rango abierto a 24 semitonos (RPN 0) mientras dura el desvío; después
    // vuelve el suyo, 12 en el MT-32 y 2 en los demás. Va delante de las notas del bloque
    void sendPadBend (juce::MidiBuffer& midi)
    {
        constexpr int centre = 8192, channel = 1;
        const auto bend = params.padBend.load();
        const auto isBent = bend != 0.0f;
        if (! takesPitchByMidi() || (! isBent && ! padRangeOpen))
            return;
        bendScratch.clear();
        const auto sendRange = [this] (int semitones)
        {
            for (const auto [controller, value] : { std::pair (101, 0), std::pair (100, 0), std::pair (6, semitones), std::pair (101, 127), std::pair (100, 127) })
                bendScratch.addEvent (juce::MidiMessage::controllerEvent (channel, controller, value), 0);
        };
        if (isBent && ! padRangeOpen)
            sendRange ((int) PadHand::midiRange);
        const auto wheel = juce::jlimit (0, 16383, centre + juce::roundToInt ((float) centre * bend / PadHand::midiRange));
        if (wheel != padWheel || isBent != padRangeOpen)
            bendScratch.addEvent (juce::MidiMessage::pitchWheel (channel, wheel), 0);
        if (! isBent)
            sendRange ((int) params.engine->load() == 14 ? 12 : 2);
        padWheel = wheel;
        padRangeOpen = isBent;
        bendScratch.addEvents (midi, 0, -1, 0);
        midi.swapWith (bendScratch);
    }

    void processSegment (juce::AudioBuffer<float>& ioBuffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const KoniTuning::Scope tuningScope (tuning); // los motores leen la afinación de esta instancia (Dsp/Tuning.h)
        const auto numSamples  = ioBuffer.getNumSamples();
        const auto numChannels = juce::jmin (getMainBusNumOutputChannels(), ioBuffer.getNumChannels());

        // Entrada: media de los canales de entrada × Input Gain (rampa por bloque), leída antes de limpiar el buffer
        // (entrada y salida comparten buffer). Bloque mayor que el anunciado: se amplía (asignación excepcional).
        if ((int) inputMono.size() < numSamples)
            inputMono.resize ((size_t) numSamples);
        if ((int) inputLeft.size() < numSamples) // Input Stereo: L y R por separado (asignación excepcional, como inputMono)
        {
            inputLeft.resize ((size_t) numSamples);
            inputRight.resize ((size_t) numSamples);
        }
        const auto numInputs = juce::jmin (getTotalNumInputChannels(), ioBuffer.getNumChannels());
        const auto inputGain = juce::Decibels::decibelsToGain (params.inputGain->load());
        float peakL = 0.0f, peakR = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float s = 0.0f;
            for (int ch = 0; ch < numInputs; ++ch)
                s += ioBuffer.getSample (ch, i);
            const auto g = lastInputGain + (inputGain - lastInputGain) * (float) i / (float) numSamples;
            inputMono[(size_t) i] = numInputs > 0 ? g * s / (float) numInputs : 0.0f;
            inputLeft[(size_t) i] = numInputs > 0 ? g * ioBuffer.getSample (0, i) : 0.0f;
            inputRight[(size_t) i] = numInputs > 1 ? g * ioBuffer.getSample (1, i) : inputLeft[(size_t) i];
            if (numInputs > 0)
            {
                peakL = std::max (peakL, std::abs (g * ioBuffer.getSample (0, i)));
                peakR = std::max (peakR, std::abs (g * ioBuffer.getSample (numInputs > 1 ? 1 : 0, i)));
            }
        }
        lastInputGain = inputGain;
        // Medidor IN: el máximo hasta que la UI lo lea (sin bloqueo: si la UI lee entre la carga y el guardado se pierde un pico)
        if (peakL > inputPeak[0].load (std::memory_order_relaxed)) inputPeak[0].store (peakL, std::memory_order_relaxed);
        if (peakR > inputPeak[1].load (std::memory_order_relaxed)) inputPeak[1].store (peakR, std::memory_order_relaxed);

        ioBuffer.clear();
        // Vista con solo los canales de salida (con entrada estéreo y salida mono el buffer trae 2 canales)
        juce::AudioBuffer<float> buffer (ioBuffer.getArrayOfWritePointers(), numChannels, numSamples);

        // Canal MIDI de entrada: con un canal elegido se descartan los mensajes de canal de los demás (teclados que mandan el
        // acompañamiento por otros canales); los de sistema pasan siempre. Antes del teclado en pantalla, que no se filtra
        // (los filtros usan midiFilterScratch, reservado, y devuelven lo que queda a midi, que ya tiene sitio para todo lo
        // que traía: sin reservar ni liberar memoria en el hilo de audio; antes, un MidiBuffer local en cada bloque)
        const auto keepOnly = [&] (auto keep)
        {
            midiFilterScratch.clear();
            for (const auto metadata : midi)  // (SysEx, sin canal: pasa sin copiarlo a un MidiMessage, que reservaría memoria)
                if (metadata.numBytes > 3 || keep (metadata.getMessage()))
                    midiFilterScratch.addEvent (metadata.data, metadata.numBytes, metadata.samplePosition);
            midi.clear();
            midi.addEvents (midiFilterScratch, 0, -1, 0);
        };
        if (const auto inChannel = (int) params.midiInChannel->load(); inChannel > 0)
            keepOnly ([inChannel] (const juce::MidiMessage& m) { return m.getChannel() == 0 || m.getChannel() == inChannel; });
        // Anunciadores MIDI y HOLD: lo que llega del host (ya filtrado por canal), antes del teclado en pantalla
        if (! midi.isEmpty())
        {
            midiInBlocks.fetch_add (1, std::memory_order_relaxed);
            for (const auto metadata : midi)
                if (metadata.numBytes <= 3)
                    if (const auto m = metadata.getMessage(); m.isController() && m.getControllerNumber() == 64)
                    sustainDown.store (m.getControllerValue() >= 64, std::memory_order_relaxed);
        }

        // CC 120-127 son mensajes de modo de canal y la especificación MIDI exige valor 0 (salvo Local Control 122 y
        // Mono Mode 126, que KoniSynth no implementa). JUCE no mira el valor (juce_MidiMessage.cpp:648-663): un knob de
        // controlador asignado a esos CC (posible en el Oxygen Pro) cortaría el sonido al girarlo. Se descartan si valor != 0.
        {
            bool modeJunk = false;
            for (const auto metadata : midi)
            {
                if (metadata.numBytes > 3)
                    continue;
                const auto m = metadata.getMessage();
                if (m.isController() && m.getControllerNumber() >= 120 && m.getControllerValue() != 0)
                {
                    modeJunk = true;
                    if (midiLearn.learning.load() >= 0)
                        midiLearn.rejectedCc.store (m.getControllerNumber());
                }
            }
            if (modeJunk)
                keepOnly ([] (const juce::MidiMessage& m)
                          { return ! (m.isController() && m.getControllerNumber() >= 120 && m.getControllerValue() != 0); });
        }

        // Origen de las notas con el agente al control (Agent/AgentSession.h): las del usuario son las del controlador (aquí,
        // antes del .mid del transporte) y las del teclado en pantalla (diferencia tras mezclarlo, más abajo); las del agente
        // entran después, por su planificador. Sin el control, no se cuenta nada
        const auto agentInControl = agentSession.inControl.load (std::memory_order_relaxed);
        const auto noteOns = [&midi] { int n = 0; for (const auto m : midi) n += m.numBytes <= 3 && m.getMessage().isNoteOn() ? 1 : 0; return n; };
        int userNoteOns = agentInControl ? noteOns() : 0;
        // Práctica sobre un .mid (Transport/PlayAlong.h): lo que hay ahora en midi es tuyo (controlador); va al canal de tu pista
        // y se compara con sus notas. Sin pista elegida, no cambia nada
        sessionTransport.setTargetMt32 ((int) params.engine->load() == 14); // GM -> MT-32 solo con el motor MT-32
        sessionTransport.routeUserMidi (midi);
        // MIDI learn y All Sound Off (CC 120) solo con lo del host y el controlador, antes de añadir el .mid: un CC 120 de un
        // fichero (habitual en los GM) es "silencia ese canal" para el motor, no el PANIC completo, que además pausaba el
        // propio reproductor; y los CC del fichero no deben mover parámetros aprendidos ni aprenderse. JUCE trata el CC 120
        // como All Notes Off con release (juce_Synthesiser.cpp:278), pero "sound off" del controlador debe silenciar ya, colas
        // de efectos incluidas -> panic completo (processBlock parte el bloque en su posición, así que aquí llega al principio)
        // Ruedas de pitch y modulación (MidiLearn: destinos wheel): lo asignado a una rueda sale como pitch bend o CC 1 en la
        // muestra de su fuente (learnedScratch); las ruedas de la pantalla (KEYS), al principio del bloque
        learnedScratch.clear();
        const auto takeWheels = [this] (int pos)
        {
            for (int k = 0; k < MidiLearn::wheelCount; ++k)
            {
                int ch = 1;
                if (const auto v = midiLearn.takeWheel (k, ch); v >= 0)
                    learnedScratch.addEvent (k == MidiLearn::wheelPitch ? juce::MidiMessage::pitchWheel (ch, v)
                                                                        : juce::MidiMessage::controllerEvent (ch, 1, v),
                                             pos);
            }
        };
        if (const auto v = screenWheel[MidiLearn::wheelPitch].exchange (-1); v >= 0)
            learnedScratch.addEvent (juce::MidiMessage::pitchWheel (1, v), 0);
        if (const auto v = screenWheel[MidiLearn::wheelMod].exchange (-1); v >= 0)
            learnedScratch.addEvent (juce::MidiMessage::controllerEvent (1, 1, v), 0);
        // Notas asignadas por MIDI learn (pads): se quitan, para que no toquen además el motor. noteScratch: las demás
        const auto watchesNotes = midiLearn.watchesNotes();
        noteScratch.clear();
        for (const auto metadata : midi)
        {
            auto isTaken = false;
            if (metadata.numBytes <= 3) // (SysEx: ni CC 120 ni MIDI learn)
            {
                const auto message = metadata.getMessage();
                if (message.isAllSoundOff())
                    panicRequested = true;
                learnedSample = metadata.samplePosition;
                isTaken = midiLearn.handle (message, getParameters(), isGlobalBend (message));
                takeWheels (metadata.samplePosition);
            }
            if (watchesNotes && ! isTaken)
                noteScratch.addEvent (metadata.data, metadata.numBytes, metadata.samplePosition);
        }
        if (watchesNotes)
        {
            midi.clear(); // no se intercambian: noteScratch perdería el sitio que tiene reservado
            midi.addEvents (noteScratch, 0, -1, 0);
        }
        learnedSample = juce::jmax (0, numSamples - 1);
        midiLearn.endBlock (getParameters()); // MSB de 14 bits sin su LSB en este bloque
        takeWheels (juce::jmax (0, numSamples - 1));
        // Pitch bend del controlador que ya no es la rueda (asignado por MIDI learn a un destino, u otra fuente asignada a la
        // rueda de pitch): deja de doblar el tono. Cada bend global se cambia por uno centrado en su canal (así también vuelve
        // al centro el que estaba doblado al asignarlo). CC 1 que ya no es la rueda de modulación: se quita. Después, lo de las
        // ruedas. Antes del .mid del transporte, cuyos bend y CC 1 siguen sonando
        // (Bend asignado a un destino: se centra. Solo otra fuente en la rueda de pitch: se quita, sin saltos al centro)
        const auto bendCentred = midiLearn.bendTaken(), pitchTaken = midiLearn.pitchTaken(), modTaken = midiLearn.modTaken();
        bool rewrite = ! learnedScratch.isEmpty();
        if (! rewrite && (pitchTaken || modTaken))
            for (const auto metadata : midi)
                if (metadata.numBytes <= 3)
                    if (const auto m = metadata.getMessage(); (pitchTaken && isGlobalBend (m)) || (modTaken && m.isControllerOfType (1)))
                        rewrite = true;
        if (rewrite)
        {
            bendScratch.clear();
            for (const auto metadata : midi)
            {
                if (metadata.numBytes <= 3)
                {
                    const auto m = metadata.getMessage();
                    if (pitchTaken && isGlobalBend (m))
                    {
                        if (bendCentred)
                            bendScratch.addEvent (juce::MidiMessage::pitchWheel (m.getChannel(), 8192), metadata.samplePosition);
                        continue;
                    }
                    if (modTaken && m.isControllerOfType (1))
                        continue;
                }
                bendScratch.addEvent (metadata.data, metadata.numBytes, metadata.samplePosition);
            }
            bendScratch.addEvents (learnedScratch, 0, -1, 0); // tras los del controlador en la misma muestra
            midi.swapWith (bendScratch);
        }
        // Transporte: eventos del .mid en reproducción (antes de leer bend, rueda y CC) y notas que deja al parar
        sessionTransport.injectMidi (midi, numSamples);
        const auto beforeKeyboard = agentInControl ? noteOns() : 0;
        tuning.beginBlock (midi); // MTS-ESP: ¿hay maestro? y SysEx MTS del controlador

        // Program change del DX7, bend, rueda y CC 74 (también del .mid). El pitch bend global del Synth se aplica en su muestra
        // (synth.onMidiEvent); el de los demás motores, aquí (su suavizado es por tiempo: no depende del bloque)
        const auto bendAtEvent = (int) params.engine->load() == 0;
        for (const auto metadata : midi)
        {
            if (metadata.numBytes > 3)
                continue; // (SysEx: sin copiarlo, que reserva memoria en el hilo de audio)
            const auto message = metadata.getMessage();
            if (message.isProgramChange() && (int) params.engine->load() == 6)
                applyDx7Program (message.getProgramChangeNumber());
            if (isGlobalBend (message))
            {
                if (! bendAtEvent)
                    params.pitchBend = bendSemitones (message);
                wheelShown[MidiLearn::wheelPitch].store (message.getPitchWheelValue(), std::memory_order_relaxed);
            }
            else if (message.isControllerOfType (74))
                params.channelTimbre[(size_t) juce::jlimit (1, 16, message.getChannel()) - 1].store ((float) message.getControllerValue() / 127.0f);
            else if (message.isControllerOfType (1))
            {
                params.modWheel = (float) message.getControllerValue() / 127.0f;
                wheelShown[MidiLearn::wheelMod].store (message.getControllerValue(), std::memory_order_relaxed);
                // Mando que sigue a la rueda de modulación por asignación de fábrica (el PEDAL del Polivoks), si no tiene otra
                if (const auto t = midiLearn.followsModWheel(); t >= 0 && t < getParameters().size())
                    if (auto* prm = getParameters()[t]; std::abs (prm->getValue() - params.modWheel.load()) > 1.0e-6f)
                        prm->setValueNotifyingHost (params.modWheel.load());
            }
        }
        perfMacros.apply(); // macros de interpretación: tras el MIDI learn, antes de leer los parámetros del bloque
        if (midiLearn.takeAction (MidiLearn::actionPanic)) // botón PANIC asignado a un CC: en este mismo bloque
            panicRequested = true;
        // Botonera del VL-1 por MIDI learn en PLAY: en este mismo bloque (un ritmo elegido con RHYTHM arranca sin los 20 ms
        // del sondeo). En CAL quedan para pollActions: la calculadora es del hilo de mensajes
        if (! vl1.isCalMode())
            for (int k = MidiLearn::actionVl1Reset; k <= MidiLearn::actionVl1OneKey; ++k)
                if (midiLearn.takeAction (k))
                    vl1PlayKey (VL1Calculator::keyReset + (k - MidiLearn::actionVl1Reset));

        if (panicRequested.exchange (false))
            panic();
        // Calidad del ladder pedida: se aplica cuando no suena ninguna voz del Synth (también justo tras un panic). Así todas las
        // voces usan siempre el mismo modo y ninguna cambia de frecuencia interna ni de estados a mitad de una nota
        if (const auto q = filterQualityRequested.load(); q != params.ladderQuality.load() && ! anySynthVoiceActive())
            params.ladderQuality.store (q);
        if (const auto q = satQualityRequested.load(); q != params.satQuality.load() && ! anySynthVoiceActive()) // ídem, Saturation
            params.satQuality.store (q);

        if (sessionTransport.isPracticing())
        {
            // Practicando: el teclado en pantalla aparte, para llevar sus notas a tu pista como las del controlador. Las del
            // controlador y del .mid ya están en midi: el teclado las muestra igual (sin SysEx: no se copian mensajes largos)
            for (const auto metadata : midi)
                if (metadata.numBytes <= 3)
                    keyboardState.processNextMidiEvent (metadata.getMessage());
            keyboardScratch.clear();
            keyboardState.processNextMidiBuffer (keyboardScratch, 0, numSamples, true);
            sessionTransport.routeUserMidi (keyboardScratch);
            midi.addEvents (keyboardScratch, 0, -1, 0);
        }
        else
            keyboardState.processNextMidiBuffer (midi, 0, numSamples, true); // mezcla las notas del teclado en pantalla
        const auto hasOtherNotes = noteOns() > 0; // antes de añadir las de los dedos
        playTouchHands (midi, numSamples);
        playPadHand (midi, numSamples, hasOtherNotes || touchHands.playsOwnVoices());
        if (agentInControl)
        {
            userNoteOns += noteOns() - beforeKeyboard; // teclado en pantalla
            if (userNoteOns > 0)
                agentSession.userNotes.fetch_add (userNoteOns, std::memory_order_relaxed);
        }
        // Notas de play del agente, en su muestra exacta (Agent/AgentScheduler.h); sin agente, nulo. La posición en la captura
        // es la del inicio de este bloque (el tap lo recibe al final)
        if (auto* scheduler = agentSchedulerActive.load (std::memory_order_acquire))
        {
            const auto* tap = agentTapActive.load (std::memory_order_acquire);
            scheduler->process (midi, numSamples, getSampleRate(), tap != nullptr ? tap->framesWritten() : 0);
        }
        sessionTransport.captureMidi (midi); // REC: lo que entra al motor (controlador, teclado y .mid), antes de secuenciador y arpegiador
        {
            // Transpose y escala (Midi/ScaleQuantizer.h). En la Drum Machine y la parte de ritmo del MT-32 la nota elige el
            // sonido: ahí no se transpone ni se ajusta
            noteScale.process (midi, (int) params.keyTranspose->load(), (int) params.scaleMode->load(), (int) params.scaleRoot->load(),
                           (int) params.scaleType->load(), (int) params.scaleRound->load(), keysPickSounds());
        }
        tuning.filterNotes (midi); // teclas sin mapear del .kbm ('x') o filtradas por el maestro MTS-ESP

        // Arpegiador: sustituye las notas por el patrón (tempo y posición del host si los hay)
        StepClock::Transport transport; // reloj de los ritmos de VL-1, Omnichord y Drum Machine (vacío con Sync apagado)
        AudioTap::Clock tapClock;       // lo mismo, para el agente (solo se publica con el control por agente activo)
        {
            Arpeggiator::HostTime host;
            std::optional<juce::int64> hostSamples;
            if (auto* hostPlayHead = getPlayHead())
                if (const auto pos = hostPlayHead->getPosition())
                {
                    if (const auto bpm = pos->getBpm()) host.bpm = *bpm;
                    if (const auto ppq = pos->getPpqPosition()) host.ppq = *ppq;
                    host.playing = pos->getIsPlaying();
                    if (const auto ts = pos->getTimeInSamples()) hostSamples = *ts;
                }
            const auto isRolling = host.playing || sessionTransport.isPlaying();
            if (isRolling && ! wasRolling)
                rewindDdspLyrics(); // al arrancar, la letra desde el principio
            wasRolling = isRolling;
            params.tempoBpm = host.bpm.value_or ((double) params.arpBpm->load());
            // Ritmos de los motores emulados (VL-1, Omnichord, Drum Machine): con Sync siguen al host si da BPM y PPQ
            // (StepClock / VL1); si no, su reloj propio, y el display enseña ese tempo
            const auto rhythmSync = params.rhythmSync->load() > 0.5f;
            {
                const auto eng = (int) params.engine->load();
                const auto rhythmEngine = eng == 2 || eng == 4 || eng == 5;
                const auto fromHost = rhythmEngine ? rhythmSync && host.bpm.has_value() && host.ppq.has_value() : host.bpm.has_value();
                auto shown = params.tempoBpm.load();
                if (rhythmEngine && ! fromHost)
                    shown = eng == 5 ? params.drumTempo->load()
                          : eng == 4 ? params.omniTempo->load()
                                     : 60.0 / (32.0 * (0.0055 + (9.0 - params.vl1Tempo->load()) * 0.00098)); // VL-1: negra = 32 ticks de (5,5 + (9 - tempo)·0,98) ms
                params.displayBpm.store ((float) shown, std::memory_order_relaxed);
                params.displayBpmFromHost.store (fromHost, std::memory_order_relaxed);
                tapClock.displayBpm = (float) shown;
                tapClock.displayFromHost = fromHost;
            }
            tapClock.hasBpm = host.bpm.has_value();
            tapClock.bpm = host.bpm.value_or (0.0);
            tapClock.hasPpq = host.ppq.has_value();
            tapClock.ppq = host.ppq.value_or (0.0);
            tapClock.playing = host.playing;
            tapClock.hasTime = hostSamples.has_value();
            tapClock.timeSamples = hostSamples.value_or (0);
            tapClock.tempoBpm = params.tempoBpm.load();
            updateRandomClock (host.playing ? hostSamples : std::nullopt, numSamples); // antes del arpegiador (usa aleatorio)
            if (rhythmSync)
                transport = rhythmTransport (host, numSamples);
            chordMemory.trackInput (midi); // teclas pulsadas, para Learn
            sequencer.process (midi, numSamples, params, host); // si está activo, sustituye las notas antes que el arpegiador
            // Chord Memory: tras el secuenciador (cada paso, un acorde). Con el arpegiador, antes (chordIntoArp: el acorde se
            // arpegia) o después (cada nota del arpegio, un acorde)
            const auto arpRuns = params.seqOn->load() < 0.5f;
            const auto chordFirst = arpRuns && params.chordIntoArp->load() > 0.5f;
            // Cambio de orden (Into Arp, Seq o un preset) con notas sonando: las teclas que recuerdan Chord Memory y el
            // arpegiador cambian de origen y sus note-off ya no llegarían. Se sueltan todas (al motor, en la muestra 0, antes
            // de lo que traiga el bloque) y se olvidan las teclas pulsadas: para seguir, se vuelven a pulsar
            if (chordFirst != lastChordFirst)
            {
                orderFlush.clear();
                chordMemory.releaseAll (orderFlush);
                arp.releaseAll (orderFlush);
                lastChordFirst = chordFirst;
            }
            const auto chord = [&]
            {
                chordMemory.process (midi, params.chordOn->load() > 0.5f, (int) params.chordType->load(),
                                     (int) params.chordInversion->load(), (int) params.chordOctave->load());
            };
            if (chordFirst)
                chord();
            if (arpRuns)
                arp.process (midi, numSamples, params, host);
            if (! chordFirst)
                chord();
            if (! orderFlush.isEmpty())
            {
                orderFlush.addEvents (midi, 0, -1, 0); // mismo instante: tras los note-off
                midi.swapWith (orderFlush);
                orderFlush.clear();
            }
        }

        sendPadBend (midi);

        // Motor: Synth (voces), Theremin, Casio VL-1 o Stylophone; al cambiar de motor se cortan las notas para que no queden congeladas
        const auto engine = (int) params.engine->load();
        const auto thereminOn = engine == 1;
        const auto vl1On = engine == 2;
        const auto styloOn = engine == 3;
        const auto omniOn = engine == 4;
        const auto drumOn = engine == 5;
        const auto fmOn = engine == 6;
        const auto chipOn = engine == 7;
        const auto pvOn = engine == 8;
        const auto ansOn = engine == 9;
        const auto mdOn = engine == 10;
        const auto snesOn = engine == 11;
        const auto n64On = engine == 12;
        const auto oplOn = engine == 13;
        const auto mt32On = engine == 14;
        const auto gusOn = engine == 15;
        const auto fm1On = engine == 16;
        const auto mmOn = engine == 17;
        const auto ddspOn = engine == 18;
        const auto aelitaOn = engine == 19;
        const auto alisaOn = engine == 20;
        const auto bassStationOn = engine == 21;
        if (thereminOn)
        {
            if (! thereminWasOn)
            {
                allVoicesOff();
                theremin.reset();
            }
            theremin.render (buffer, midi, params);
        }
        else if (vl1On)
        {
            if (! vl1WasOn)
            {
                allVoicesOff();
                vl1.reset();
            }
            vl1.render (buffer, midi, params, transport, rhythmBank (UserRhythms::Target::vl1));
        }
        else if (styloOn)
        {
            if (! styloWasOn)
            {
                allVoicesOff();
                stylophone.reset();
            }
            stylophone.render (buffer, midi, params);
        }
        else if (omniOn)
        {
            if (! omniWasOn)
            {
                allVoicesOff();
                omnichord.reset();
            }
            omnichord.render (buffer, midi, params, transport, rhythmBank (UserRhythms::Target::omnichord));
        }
        else if (drumOn)
        {
            if (! drumWasOn)
            {
                allVoicesOff();
                drumMachine.reset();
            }
            const auto separateOutputs = separateDestinations (ioBuffer);
            drumMachine.separateOutputs = isDrumSeparate.load() ? &separateOutputs : nullptr;
            drumMachine.render (buffer, midi, params, transport, rhythmBank (UserRhythms::Target::drums), rhythmBank (UserRhythms::Target::tr808),
                                rhythmBank (UserRhythms::Target::tr606), rhythmBank (UserRhythms::Target::tr909),
                                rhythmBank (getDrumKit() == kit707 ? UserRhythms::Target::tr707 : UserRhythms::Target::tr727));
            drumMachine.separateOutputs = nullptr; // apunta a los canales de este bloque
        }
        else if (fmOn)
        {
            if (! fmWasOn)
            {
                allVoicesOff();
                fmEngine.reset();
            }
            fmEngine.render (buffer, midi, params);
        }
        else if (chipOn)
        {
            if (! chipWasOn)
            {
                allVoicesOff();
                chipEngine.reset();
            }
            chipEngine.render (buffer, midi, params, dpcmSampleSlot.current.load (std::memory_order_acquire), chipMacroSlot.current.load (std::memory_order_acquire));
        }
        else if (pvOn)
        {
            if (! pvWasOn)
            {
                allVoicesOff();
                polivoks.reset();
            }
            polivoks.render (buffer, midi, params, inputMono.data()); // la entrada de audio va al canal ВНЕШ. del mezclador
        }
        else if (oplOn)
        {
            if (! oplWasOn)
            {
                allVoicesOff();
                oplEngine.reset();
            }
            oplEngine.render (buffer, midi, params);
        }
        else if (mt32On)
        {
            if (! mt32WasOn)
            {
                allVoicesOff();
                mt32Engine.reset();
            }
            mt32Engine.render (buffer, midi, params);
        }
        else if (gusOn)
        {
            if (! gusWasOn)
            {
                allVoicesOff();
                gusEngine.reset();
            }
            gusEngine.render (buffer, midi, params);
        }
        else if (fm1On)
        {
            if (! fm1WasOn)
            {
                allVoicesOff();
                fm1Engine.reset();
            }
            fm1Engine.render (buffer, midi, isNonRealtime());
        }
        else if (mmOn)
        {
            if (! mmWasOn)
            {
                allVoicesOff();
                minimoog.reset();
            }
            minimoog.render (buffer, midi, params, inputMono.data()); // la entrada de audio va a EXTERNAL INPUT del mezclador
        }
        else if (ddspOn)
        {
            if (! ddspWasOn)
            {
                allVoicesOff();
                ddspEngine.reset();
            }
            ddspEngine.render (buffer, midi, params, ddspSlot.current.load(), ddspLyricsSlot.current.load());
        }
        else if (aelitaOn)
        {
            if (! aelitaWasOn)
            {
                allVoicesOff();
                aelita.reset();
            }
            aelita.render (buffer, midi, params);
        }
        else if (alisaOn)
        {
            if (! alisaWasOn)
            {
                allVoicesOff();
                alisa.reset();
            }
            alisa.render (buffer, midi, params);
        }
        else if (bassStationOn)
        {
            if (! bassStationWasOn)
            {
                allVoicesOff();
                bassStation.reset();
            }
            bassStation.render (buffer, midi, params, inputMono.data()); // la entrada, a EXTERNAL AUDIO INPUT
        }
        else if (n64On)
        {
            if (! n64WasOn)
            {
                allVoicesOff();
                n64Engine.reset();
            }
            n64Engine.render (buffer, midi, params, n64SampleSlot.current.load (std::memory_order_acquire),
                              n64FactorySlot.current.load (std::memory_order_acquire), n64UserSlot.current.load (std::memory_order_acquire),
                              isNonRealtime(), (int) params.n64SampleRoot->load());
            markEngineSound (buffer);
        }
        else if (snesOn)
        {
            if (! snesWasOn)
            {
                allVoicesOff();
                snesEngine.reset();
            }
            snesEngine.render (buffer, midi, params, snesSampleSlot.current.load (std::memory_order_acquire),
                               snesUserSlot.current.load (std::memory_order_acquire), isNonRealtime(), (int) params.snesSampleRoot->load(),
                               snesMacroSlot.current.load (std::memory_order_acquire));
        }
        else if (mdOn)
        {
            if (! mdWasOn)
            {
                allVoicesOff();
                mdEngine.reset();
            }
            mdEngine.render (buffer, midi, params, mdSampleSlot.current.load (std::memory_order_acquire),
                             mdDacSlot.current.load (std::memory_order_acquire), isNonRealtime(), (int) params.mdSampleRoot->load(),
                             mdMacroSlot.current.load (std::memory_order_acquire));
            markEngineSound (buffer);
        }
        else if (ansOn)
        {
            if (! ansWasOn)
            {
                allVoicesOff();
                ansEngine.reset();
            }
            ansEngine.render (buffer, midi, params, ansSlot.current.load (std::memory_order_acquire));
        }
        else
        {
            // Poly: 8 voces. Mono/Legato: filtro monofónico + 1 voz. Unison: filtro monofónico + las 8 voces en cada nota
            // (VoiceManager::stackAll). Al cambiar de modo se corta lo que sonaba
            const auto mode = params.activeVoiceMode();
            // Unison: voces por nota (Unison Stack 1/2/4/8); con todas las voces en una nota, la línea monofónica de siempre
            const auto voiceCount = 8 + 4 * juce::jlimit (0, 2, (int) params.voiceCount->load());
            const auto stackVoices = 1 << juce::jlimit (0, 3, (int) params.unisonStack->load());
            const auto unisonAll = mode == 3 && stackVoices >= voiceCount;
            const auto stackPoly = mode == 3 && ! unisonAll ? stackVoices : 1;
            const auto mono = mode == 1 || mode == 2 || mode == 5, stacked = unisonAll, para = mode == 4;
            if (mono != lastMono || stacked != synth.stackAll || para != lastPara || stackPoly != synth.stackSize
                || (mode == 3) != (lastVoiceMode == 3) || voiceCount != synth.getActiveVoices())
            {
                synth.allNotesOff (0, false);
                monoSynth.allNotesOff (0, false);
                monoFilter.reset();
                lastMono = mono;
                lastPara = para;
                paraKeys = params.paraHeld = 0;
                paraSustain = paraSostenuto = false;
                duoHeld.reset();
                paraAmpEnv.reset();
                paraFilterEnv.reset();
                synth.stackAll = stacked;
                synth.stackSize = stackPoly;
                synth.setActiveVoices (voiceCount);
                params.unisonPoly = mode == 3 && ! unisonAll;
                lastVoiceMode = mode;
                for (int i = 0; i < synth.getNumVoices(); ++i) // fuera de Unison, sin desafinación ni ganancia de la pila
                    if (auto* v = dynamic_cast<SynthVoice*> (synth.getVoice (i)); v != nullptr && ! stacked && stackPoly == 1)
                    {
                        v->stackCents = 0.0f;
                        v->stackGain = 1.0f;
                    }
            }
            if (mode == 5)
                renderDuoHigh (midi, numSamples); // antes del filtro monofónico: con las teclas tal cual
            if (mono || stacked) // Duophonic: Osc 1 (la voz) con la tecla más grave, como el ARP Odyssey
                monoFilter.process (midi, mode == 5 ? (int) MonoNoteFilter::low : (int) params.keyPriority->load());
            if (para)
            {
                renderParaEnvelopes (midi, numSamples);
                std::fill (params.paraBusL.begin(), params.paraBusL.end(), 0.0f);
                std::fill (params.paraBusR.begin(), params.paraBusR.end(), 0.0f);
            }
            if (mono)
                monoSynth.renderNextBlock (buffer, midi, 0, numSamples);
            else
                synth.renderNextBlock (buffer, midi, 0, numSamples);
            if (para) // el filtro y el VCA únicos: la voz del bus, tras las de las notas (que han llenado el bus)
            {
                auto* pv = dynamic_cast<SynthVoice*> (paraSynth.getVoice (0));
                if (pv != nullptr && ! pv->isVoiceActive())
                {
                    paraSynth.noteOn (1, paraKeyNote, 1.0f); // velocidad 1: nivel 0,2, el de una voz (el bus lleva la de cada nota)
                    pv->centerPan();
                }
                if (pv != nullptr)
                    pv->setKeyNote (paraKeyNote);
                paraSynth.renderNextBlock (buffer, {}, 0, numSamples);
            }
            else if (paraSynth.getVoice (0)->isVoiceActive())
                paraSynth.allNotesOff (0, false);
        }
        padHand.applyLevel (buffer, numSamples);
        // Nivel fijo del motor (engineTrimDb, Layout.h), con rampa por bloque al cambiar de motor
        {
            const auto trim = gainLinearFromDb (engineTrimFor (engine));
            if (trim != 1.0f || lastEngineTrim != 1.0f)
                buffer.applyGainRamp (0, numSamples, lastEngineTrim, trim);
            lastEngineTrim = trim;
        }
        thereminWasOn = thereminOn;
        vl1WasOn = vl1On;
        styloWasOn = styloOn;
        omniWasOn = omniOn;
        drumWasOn = drumOn;
        fmWasOn = fmOn;
        chipWasOn = chipOn;
        pvWasOn = pvOn;
        ansWasOn = ansOn;
        mdWasOn = mdOn;
        snesWasOn = snesOn;
        n64WasOn = n64On;
        oplWasOn = oplOn;
        mt32WasOn = mt32On;
        gusWasOn = gusOn;
        fm1WasOn = fm1On;
        mmWasOn = mmOn;
        ddspWasOn = ddspOn;
        aelitaWasOn = aelitaOn;
        alisaWasOn = alisaOn;
        bassStationWasOn = bassStationOn;

        // Captura "engine" del agente: la salida del motor con sus efectos propios, antes de todo lo añadido (Agent/AudioTap.h)
        if (auto* tap = agentTapActive.load (std::memory_order_acquire))
            tap->pushEngine (buffer);
        if (liveEngineWanted.load (std::memory_order_relaxed)) // vista LIVE del display de onda, punto ENGINE
            pushToLiveEngine (buffer);

        // Vocoder: la salida del motor es la portadora y la entrada la moduladora
        const auto vocoderOn = params.vocoderOn->load() > 0.5f;
        if (vocoderOn)
        {
            if (! vocoderWasOn)
                vocoder.reset();
            vocoder.process (buffer, inputMono.data(), params);
        }
        vocoderWasOn = vocoderOn;

        // Monitor: la entrada entra en la cadena de efectos (micro como fuente: válvula, echo, reverb, soporte...)
        // Input Stereo: L a L y R a R; Mono (por defecto): la media en los dos canales
        if (const auto monitor = params.inputMonitor->load(); monitor > 0.0f)
        {
            const auto stereoIn = params.inputStereo->load() > 0.5f;
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.addFrom (ch, 0, stereoIn ? (ch == 0 ? inputLeft.data() : inputRight.data()) : inputMono.data(), numSamples, monitor);
        }

        // Cadena de efectos: los 6 grupos en el orden elegido (fxOrder; por defecto COLOR, AMP, DYNAMICS, MOD FX, ENSEMBLE,
        // SPACE, el de siempre). OUTPUT (soporte, Gain, Mono y limitador) va siempre al final, como el máster
        const auto fxOrder = fxOrderPacked.load (std::memory_order_relaxed);
        for (int slot = 0; slot < numFxGroups; ++slot)
        {
            switch ((int) (fxOrder >> (4 * slot)) & 0xF)
            {
                case fxColor:
                {
                // Crush: sample & hold a Crush Rate (fase acumulada: tasas no enteras sin deriva) y cuantización a 2^bits niveles
                // repartidos en [-1, 1] (paso 2/(2^bits - 1); el 0 no es un nivel exacto). Sin antialias: el aliasing es el carácter buscado
                if (params.crushOn->load() > 0.5f)
                {
                    const auto steps = std::exp2 (params.crushBits->load()) - 1.0f;
                    const auto holdInc = params.crushRate->load() / (float) getSampleRate();
                    const auto mix = params.crushMix->load();
                    const auto drive = juce::Decibels::decibelsToGain (params.crushDrive->load());
                    for (int i = 0; i < numSamples; ++i)
                    {
                        crushPhase += holdInc;
                        const auto take = crushPhase >= 1.0f;
                        if (take)
                            crushPhase -= std::floor (crushPhase);
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto x = buffer.getSample (ch, i);
                            if (take)
                            {
                                const auto c = juce::jlimit (-1.0f, 1.0f, x * drive);
                                crushHeld[(size_t) ch] = (std::round ((c + 1.0f) * 0.5f * steps) / steps * 2.0f - 1.0f) / drive;
                            }
                            buffer.setSample (ch, i, x + mix * (crushHeld[(size_t) ch] - x));
                        }
                    }
                }

                // Filtro de formantes (tras el crush, antes de la válvula)
                if (params.formantOn->load() > 0.5f)
                {
                    if (! formantWasOn)
                        formant.reset();
                    formant.process (buffer, params, params.formantTune->load() > 0.5f ? lowestSynthHz() : 0.0);
                }
                formantWasOn = params.formantOn->load() > 0.5f;

                processTube (buffer);

                // Ecualizador (tras la válvula, antes de la modulación): ver Effects/Equalizer.h
                const auto eqOn = params.eqOn->load() > 0.5f;
                if (eqOn)
                {
                    if (! eqWasOn) equalizer.reset();
                    static constexpr int orders[] = { 1, 2, 4, 0 }; // 0 = un polo (6 dB/oct), Effects/Equalizer.h
                    Eq::Settings es;
                    es.lowCut = params.eqLowCut->load(); es.highCut = params.eqHighCut->load();
                    es.lowFreq = params.eqLowFreq->load(); es.lowGain = params.eqLowGain->load();
                    es.lowBell = params.eqLowBell->load() > 0.5f; es.lowQ = params.eqLowQ->load();
                    es.mid1Freq = params.eqMid1Freq->load(); es.mid1Gain = params.eqMid1Gain->load(); es.mid1Q = params.eqMid1Q->load();
                    es.mid2Freq = params.eqMid2Freq->load(); es.mid2Gain = params.eqMid2Gain->load(); es.mid2Q = params.eqMid2Q->load();
                    es.highFreq = params.eqHighFreq->load(); es.highGain = params.eqHighGain->load(); es.outputDb = params.eqOutput->load();
                    es.lowCutOrder = orders[juce::jlimit (0, 3, (int) params.eqLowCutSlope->load())];
                    es.highCutOrder = orders[juce::jlimit (0, 3, (int) params.eqHighCutSlope->load())];
                    std::array<bool, 6> bandOn {};
                    for (size_t b = 0; b < 6; ++b) bandOn[b] = params.eqBandOn[b]->load() > 0.5f;
                    Eq::bypass (es, bandOn);
                    equalizer.process (buffer, es);
                }
                eqWasOn = eqOn;
                    break;
                }
                case fxAmp:
                {
                // Ampli + pantalla (tras el color, antes de la dinámica): ver Effects/AmpSim.h
                const auto ampOn = params.ampOn->load() > 0.5f;
                if (ampOn)
                {
                    if (! ampWasOn) ampSim.reset();
                    AmpSim::Settings as;
                    as.model = (int) params.ampModel->load(); as.cab = (int) params.cabType->load();
                    as.gain = params.ampGain->load(); as.bass = params.ampBass->load(); as.mid = params.ampMid->load();
                    as.treble = params.ampTreble->load(); as.presence = params.ampPresence->load(); as.master = params.ampMaster->load();
                    as.sag = params.ampSag->load(); as.outputDb = params.ampOutput->load(); as.cabMix = params.cabMix->load();
                    as.valve = (int) params.ampValve->load();
                    ampSim.process (buffer, as);
                }
                ampWasOn = ampOn;
                    break;
                }
                case fxDynamics:
                {
                // Dinámica: transitorios y compresor (tras el EQ, antes de la modulación): ver Effects/Dynamics.h
                const auto transOn = params.transOn->load() > 0.5f;
                if (transOn)
                {
                    if (! transWasOn) transient.reset();
                    transient.process (buffer, params.transAttack->load(), params.transSustain->load());
                }
                transWasOn = transOn;
                // De-esser / banda dinámica: tras el transient, antes del compresor (Effects/Dynamics.h)
                const auto deessOn = params.deessOn->load() > 0.5f;
                if (deessOn)
                {
                    if (! deessWasOn) deEsser.reset();
                    DeEsser::Settings ds;
                    ds.freq = params.deessFreq->load(); ds.thresholdDb = params.deessThreshold->load();
                    ds.rangeDb = params.deessRange->load(); ds.q = params.deessQ->load();
                    deEsser.process (buffer, ds);
                }
                else
                    deEsser.meterGr.store (0.0f, std::memory_order_relaxed);
                deessWasOn = deessOn;
                const auto compOn = params.compOn->load() > 0.5f;
                if (compOn)
                {
                    if (! compWasOn) compressor.reset();
                    Compressor::Settings cs;
                    cs.mode = juce::jlimit (0, 2, (int) params.compMode->load());
                    cs.thresholdDb = params.compThreshold->load(); cs.ratio = params.compRatio->load();
                    cs.attackMs = params.compAttack->load(); cs.releaseMs = params.compRelease->load();
                    cs.kneeDb = params.compKnee->load(); cs.makeupDb = params.compMakeup->load(); cs.mix = params.compMix->load();
                    cs.scHpf = params.compScHpf->load(); cs.external = (int) params.compSource->load() == 1;
                    compressor.process (buffer, inputMono.data(), cs);
                }
                else
                    compressor.meterGr.store (0.0f, std::memory_order_relaxed);
                compWasOn = compOn;
                    break;
                }
                case fxModFx:
                {
                // Phaser: 4 pasa-todo de 1er orden en serie, y = a·x + x1 - a·y1 con a = (t - 1)/(t + 1), t = tan(π·fc/fs).
                // fc = 1 kHz · 2^(3·Depth·lfo) (±3 octavas a Depth 100 %: rango elegido, no medido del Small Stone); LFO seno con el
                // canal derecho desfasado 90°; Color realimenta la salida de la 4ª etapa a la entrada.
                if (params.phaserOn->load() > 0.5f)
                {
                    const auto sr = getSampleRate();
                    const auto inc = params.phaserRate->load() / sr;
                    const auto depth = 3.0 * params.phaserDepth->load();
                    const auto fb = params.phaserFeedback->load();
                    const auto mix = params.phaserMix->load();
                    for (int i = 0; i < numSamples; ++i)
                    {
                        phaserPhase += inc;
                        if (phaserPhase >= 1.0) phaserPhase -= 1.0;
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto lfo = std::sin (juce::MathConstants<double>::twoPi * (phaserPhase + 0.25 * ch));
                            const auto fc = juce::jlimit (20.0, 0.45 * sr, 1000.0 * std::exp2 (depth * lfo));
                            const auto t = std::tan (juce::MathConstants<double>::pi * fc / sr);
                            const auto a = (float) ((t - 1.0) / (t + 1.0));
                            auto& st = phaserState[(size_t) ch];
                            const auto x = buffer.getSample (ch, i);
                            auto v = x + fb * st.last;
                            for (int k = 0; k < 4; ++k)
                            {
                                const auto y = a * v + st.x1[(size_t) k] - a * st.y1[(size_t) k];
                                st.x1[(size_t) k] = v;
                                st.y1[(size_t) k] = y;
                                v = y;
                            }
                            st.last = v;
                            buffer.setSample (ch, i, (1.0f - mix) * x + mix * v);
                        }
                    }
                }

                // Flanger y desplazador de frecuencia (tras el phaser, antes del chorus)
                const auto flangerOn = params.flangerOn->load() > 0.5f;
                if (flangerOn)
                {
                    if (! flangerWasOn) flanger.reset();
                    flanger.process (buffer, params.flangerRate->load(), params.flangerRange->load(), params.flangerColor->load(),
                                     params.flangerMatrix->load() > 0.5f, params.flangerMix->load());
                }
                flangerWasOn = flangerOn;
                const auto fshiftOn = params.fshiftOn->load() > 0.5f;
                if (fshiftOn)
                {
                    if (! fshiftWasOn) freqShifter.reset();
                    freqShifter.process (buffer, params.fshiftHz->load(), params.fshiftBalance->load(), params.fshiftMix->load());
                }
                fshiftWasOn = fshiftOn;
                    break;
                }
                case fxEnsemble:
                {
                const auto chorusOn = params.chorusOn->load() > 0.5f;
                if (chorusOn)
                {
                    if (! chorusWasOn)
                        chorus.reset();
                    chorus.process (buffer, (int) params.chorusMode->load(), params.chorusDepth->load(), params.chorusMix->load());
                }
                chorusWasOn = chorusOn;

                // Leslie (después del chorus, antes del eco: el altavoz y luego la sala)
                const auto leslieOn = params.leslieOn->load() > 0.5f;
                if (leslieOn)
                {
                    if (! leslieWasOn) leslie.reset();
                    leslie.process (buffer, (int) params.leslieSpeed->load(), params.leslieDrive->load(), params.leslieMix->load());
                }
                leslieWasOn = leslieOn;
                    break;
                }
                case fxSpace:
                {
                // Echo de cinta: d = línea con tiempo modulado (wow/flutter), t = pasa-bajos(d) (Tone),
                // y = x + mix·t,  línea <- x + feedback·tanh(1,5·t)/1,5 (pendiente 1 en 0: lineal a nivel bajo, acota la autooscilación)
                const auto sampleRate = (float) getSampleRate();
                // Modo BBD (Effects/BbdDelay.h): la línea es el BBD con sus filtros (Tone = corte); el tiempo, 25-640 ms, fija su
                // reloj y Wow lo modula; sin el pasa-bajos de Tone en el lazo (ya filtran los del BBD)
                const auto echoOn = params.echoOn->load() > 0.5f;
                const auto bbdMode = params.echoMode->load() > 0.5f;
                const auto echoSync = juce::jlimit (0, 7, (int) params.echoSync->load());
                auto echoMs = echoSync == 0 ? params.echoTime->load()
                                            : juce::jlimit (10.0f, 1000.0f, (float) (60000.0 / params.tempoBpm.load()) * kEchoBeats[echoSync]);
                if (bbdMode) echoMs = juce::jlimit (25.0f, 640.0f, echoMs);
                const auto echoTarget = echoMs * 0.001f * sampleRate;

                if (echoOn)
                {
                    if (! echoWasOn || echoModeWas != (int) bbdMode) // al reactivar o cambiar de modo: sin ecos residuales ni barrido de tiempo
                    {
                        echo.reset();
                        for (auto& b : bbd) b.reset();
                        echoDelay.setCurrentAndTargetValue (echoTarget);
                        toneState = {};
                        echoModeWas = (int) bbdMode;
                    }

                    echoDelay.setTargetValue (echoTarget);
                    const auto feedback = params.echoFeedback->load();
                    const auto mix      = params.echoMix->load();
                    const auto toneCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * params.echoTone->load() / sampleRate);
                    const auto wowDepth = params.echoWow->load() * sampleRate;   // en muestras por segundo de desviación
                    constexpr auto twoPi = juce::MathConstants<float>::twoPi;
                    const auto pingPong = numChannels == 2 && params.echoPingPong->load() > 0.5f;
                    if (bbdMode)
                        for (auto& b : bbd) b.setCutoff (params.echoTone->load());

                    for (int i = 0; i < numSamples; ++i)
                    {
                        wowPhase     += 0.5f / sampleRate;
                        flutterPhase += 6.3f / sampleRate;
                        if (wowPhase >= 1.0f)     wowPhase -= 1.0f;
                        if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;

                        // ±2 ms a 0,5 Hz -> ±0,63 % de pitch; ±0,15 ms a 6,3 Hz -> ±0,59 % (a Wow 100 %)
                        const auto mod = wowDepth * (0.002f * std::sin (twoPi * wowPhase) + 0.00015f * std::sin (twoPi * flutterPhase));
                        const auto delay = echoDelay.getNextValue() + mod;

                        if (bbdMode)
                        {
                            // y = x + mix·b,  BBD <- x + feedback·tanh(1,5·b)/1,5 (como en Tape); ping-pong: L <- mono + b_R, R <- b_L
                            const auto seconds = juce::jlimit (0.02, 0.7, (double) delay / sampleRate);
                            auto& out = toneState; // salida del BBD de la muestra anterior
                            const auto xl = buffer.getSample (0, i), xr = numChannels > 1 ? buffer.getSample (1, i) : 0.0f;
                            const auto fbL = feedback * std::tanh (1.5f * out[0]) / 1.5f, fbR = feedback * std::tanh (1.5f * out[1]) / 1.5f;
                            if (pingPong)
                            {
                                out[0] = bbd[0].process (0.5f * (xl + xr) + fbR, seconds);
                                out[1] = bbd[1].process (fbL, seconds);
                            }
                            else
                            {
                                out[0] = bbd[0].process (xl + fbL, seconds);
                                if (numChannels > 1) out[1] = bbd[1].process (xr + fbR, seconds);
                            }
                            buffer.setSample (0, i, xl + mix * out[0]);
                            if (numChannels > 1) buffer.setSample (1, i, xr + mix * out[1]);
                            continue;
                        }
                        if (pingPong)
                        {
                            // L <- entrada en mono + realimentación de R; R <- realimentación de L: repeticiones L, R, L...
                            const auto xl = buffer.getSample (0, i), xr = buffer.getSample (1, i);
                            for (int ch = 0; ch < 2; ++ch)
                            {
                                auto& t = toneState[(size_t) ch];
                                t += toneCoef * (echo.popSample (ch, delay) - t);
                            }
                            const auto tl = toneState[0], tr = toneState[1];
                            echo.pushSample (0, 0.5f * (xl + xr) + feedback * std::tanh (1.5f * tr) / 1.5f);
                            echo.pushSample (1, feedback * std::tanh (1.5f * tl) / 1.5f);
                            buffer.setSample (0, i, xl + mix * tl);
                            buffer.setSample (1, i, xr + mix * tr);
                            continue;
                        }
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto x = buffer.getSample (ch, i);
                            const auto d = echo.popSample (ch, delay);
                            auto& t = toneState[(size_t) ch];
                            t += toneCoef * (d - t);
                            echo.pushSample (ch, x + feedback * std::tanh (1.5f * t) / 1.5f);
                            buffer.setSample (ch, i, x + mix * t);
                        }
                    }
                }
                echoWasOn = echoOn;

                // Reverb de placa (Dattorro). Mezcla seco/húmedo a potencia constante, como el chorus
                const auto ambientOn = params.ambientOn->load() > 0.5f;

                if (ambientOn)
                {
                    if (! ambientWasOn)
                        reverb.reset();

                    reverb.process (buffer, params.ambientSize->load(), params.reverbDecay->load(), params.reverbPredelay->load(),
                                    params.reverbDiffusion->load(), params.reverbDamp->load(), params.reverbTone->load(),
                                    params.reverbMod->load(), params.reverbWidth->load(), params.reverbFreeze->load() > 0.5f,
                                    params.ambientMix->load());
                }
                ambientWasOn = ambientOn;

                // Reverb de muelles (tras la de placa)
                const auto springOn = params.springOn->load() > 0.5f;
                if (springOn)
                {
                    if (! springWasOn) spring.reset();
                    spring.process (buffer, params.springDecay->load(), params.springMix->load());
                }
                springWasOn = springOn;
                    break;
                }
                default: break;
            }
        }

        // Media: la mezcla completa se "graba" en el soporte (antes del Gain, como un máster)
        const auto mediaOn = params.mediaOn->load() > 0.5f;
        if (mediaOn)
        {
            if (! mediaWasOn)
            {
                media.reset();
                underwater.reset();
            }
            if ((int) params.mediaType->load() == 5)
                underwater.process (buffer, params.mediaAge->load(), params.mediaNoise->load(), params.mediaWow->load(), params.mediaDrive->load());
            else
                media.process (buffer, (int) params.mediaType->load(), params.mediaAge->load(),
                               params.mediaNoise->load(), params.mediaWow->load(), params.mediaDrive->load());
        }
        mediaWasOn = mediaOn;

        const auto g = gainLinearFromDb (params.gain->load()); // (en dB: Layout.h)
        buffer.applyGainRamp (0, numSamples, lastGain, g); // rampa por bloque: evita zipper noise
        lastGain = g;
        applySeparateGain (ioBuffer, lastEngineTrim * g);
        // Mono Bass: paso alto Linkwitz-Riley de 4.º orden (dos Butterworth de 2.º orden, Q 0,7071) en el lado S = (L - R) / 2;
        // el centro M = (L + R) / 2 intacto. Bajo la frecuencia, L = R. Coeficientes al cambiar la frecuencia (por bloque)
        const auto monoBassOn = params.monoBass->load() > 0.5f && buffer.getNumChannels() >= 2;
        if (monoBassOn)
        {
            const auto f = params.monoBassFreq->load();
            if (! monoBassWasOn) monoBassZ = {};
            if (f != monoBassFreqLast) { monoBassC = Eq::highPass (f, 0.70710678118654752, getSampleRate()); monoBassFreqLast = f; }
            auto* l = buffer.getWritePointer (0);
            auto* r = buffer.getWritePointer (1);
            const auto& q = monoBassC;
            for (int i = 0; i < numSamples; ++i)
            {
                const double m = 0.5 * ((double) l[i] + r[i]);
                double v = 0.5 * ((double) l[i] - r[i]);
                for (auto& z : monoBassZ)
                {
                    const auto y = q.b0 * v + z[0];
                    z[0] = q.b1 * v - q.a1 * y + z[1];
                    z[1] = q.b2 * v - q.a2 * y;
                    v = y;
                }
                l[i] = (float) (m + v);
                r[i] = (float) (m - v);
            }
        }
        monoBassWasOn = monoBassOn;
        if (params.monoOut->load() > 0.5f && buffer.getNumChannels() >= 2)
        {
            auto* l = buffer.getWritePointer (0);
            auto* r = buffer.getWritePointer (1);
            for (int i = 0; i < numSamples; ++i)
                l[i] = r[i] = 0.5f * (l[i] + r[i]);
        }

        // Limitador: lo último de la cadena (tras Gain y Mono). La anticipación (y el sobremuestreo del ampli) es latencia:
        // se comunica al host al cambiar
        const auto lookahead = currentLookahead();
        if (const auto total = currentLatency(); total != getLatencySamples())
            setLatencySamples (total);
        const auto limOn = params.limOn->load() > 0.5f;
        if (limOn)
        {
            if (! limWasOn) limiter.reset();
            limiter.process (buffer, params.limCeiling->load(), params.limRelease->load(), lookahead);
        }
        else
            limiter.meterGr.store (0.0f, std::memory_order_relaxed);
        limWasOn = limOn;

        easterEgg.render (buffer); // huevo de pascua del About: se suma al final, fuera de la cadena (solo con el About abierto)
        // Volumen del MIDI Music Player: ganancia de toda la salida, como el volumen de un reproductor; antes de REC y del display
        // (se graba y se ve lo que se oye). Al 100 % no toca el búfer (bit a bit igual)
        if (const auto v = playerVolume.load (std::memory_order_relaxed); v != 1.0f || lastPlayerVolume != 1.0f)
        {
            buffer.applyGainRamp (0, numSamples, lastPlayerVolume, v); // rampa por bloque: sin zipper noise
            lastPlayerVolume = v;
        }
        sessionTransport.processAudio (buffer); // PLAY de un fichero de audio (se suma) y REC de lo que sale
        pushToScope (buffer);
        if (auto* tap = agentTapActive.load (std::memory_order_acquire)) // control por agente (F3); desactivado: nulo
        {
            tapClock.latencySamples = getLatencySamples();
            tap->push (buffer, tapClock);
        }
        sampleSlot.blocksDone.fetch_add (1, std::memory_order_release); // ver DataSlot
        for (auto& b : rhythmBanks) b.slot.blocksDone.fetch_add (1, std::memory_order_release);
        osc2SampleSlot.blocksDone.fetch_add (1, std::memory_order_release);
        osc3SampleSlot.blocksDone.fetch_add (1, std::memory_order_release);
        modalSlot.blocksDone.fetch_add (1, std::memory_order_release);
        for (auto* slot : { &dpcmSampleSlot, &mdSampleSlot, &snesSampleSlot, &n64SampleSlot })
            slot->blocksDone.fetch_add (1, std::memory_order_release);
        snesUserSlot.blocksDone.fetch_add (1, std::memory_order_release);
        n64UserSlot.blocksDone.fetch_add (1, std::memory_order_release);
        mdDacSlot.blocksDone.fetch_add (1, std::memory_order_release);
        n64FactorySlot.blocksDone.fetch_add (1, std::memory_order_release);
        ansSlot.blocksDone.fetch_add (1, std::memory_order_release);
        chipMacroSlot.blocksDone.fetch_add (1, std::memory_order_release);
        mdMacroSlot.blocksDone.fetch_add (1, std::memory_order_release);
        snesMacroSlot.blocksDone.fetch_add (1, std::memory_order_release);
        wavetableSlot.blocksDone.fetch_add (1, std::memory_order_release);
        osc2WavetableSlot.blocksDone.fetch_add (1, std::memory_order_release);
        osc3WavetableSlot.blocksDone.fetch_add (1, std::memory_order_release);
        mt32Engine.slot.blocksDone.fetch_add (1, std::memory_order_release);
        gusEngine.slot.blocksDone.fetch_add (1, std::memory_order_release);
        ddspSlot.blocksDone.fetch_add (1, std::memory_order_release);
        ddspLyricsSlot.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.rom909.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.rom727.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.rom707.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.romDmx.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.romSdsv.blocksDone.fetch_add (1, std::memory_order_release);
        drumMachine.dmxMemory.blocksDone.fetch_add (1, std::memory_order_release);
        dx7ProgramSlot.blocksDone.fetch_add (1, std::memory_order_release);
    }

    // Ring buffer mono para el osciloscopio: escribe el hilo de audio, lee el de UI (lock-free).
    static constexpr int scopeSize = 4096; // potencia de 2: índice = pos & (scopeSize - 1)
    std::array<std::atomic<float>, scopeSize> scopeLeft {}, scopeRight {}; // display (UI/Visualizer.h): L y R
    std::atomic<int> scopeWritePos { 0 };
    // Pico de la entrada de audio por canal (L, R; con entrada mono, los dos iguales) tras Input Gain, el máximo desde la última
    // lectura: el audio lo sube, la UI lo lee y lo pone a 0 (exchange). Medidores IN del Mixer (UI/MixerPanel.h)
    std::array<std::atomic<float>, 2> inputPeak {};
    // Vista LIVE del display de onda (UI/WaveView.h): punto ENGINE = la salida del motor antes del vocoder y los efectos,
    // (L + R) / 2, mismo tamaño que el del osciloscopio (85 ms a 48 kHz). Solo se escribe mientras la vista lo pide
    // (liveEngineWanted): una escritura atómica por muestra. El punto OUTPUT es el búfer del osciloscopio
    std::array<std::atomic<float>, scopeSize> liveEngine {};
    std::atomic<int> liveEngineWritePos { 0 };
    std::atomic<bool> liveEngineWanted { false };

    void pushToLiveEngine (const juce::AudioBuffer<float>& buffer)
    {
        const auto numChannels = buffer.getNumChannels();
        if (numChannels == 0)
            return;
        auto pos = liveEngineWritePos.load (std::memory_order_relaxed);
        const auto* l = buffer.getReadPointer (0);
        const auto* r = buffer.getReadPointer (numChannels > 1 ? 1 : 0);
        for (int i = 0; i < buffer.getNumSamples(); ++i, ++pos)
            liveEngine[(size_t) (pos & (scopeSize - 1))].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed);
        liveEngineWritePos.store (pos, std::memory_order_release);
    }

    // Últimas n muestras (mono) del punto LIVE pedido, de la más antigua a la más reciente; devuelve cuántas (hilo de UI)
    int readLive (bool output, float* dst, int n) const
    {
        n = juce::jlimit (0, scopeSize - 1, n);
        const auto pos = (output ? scopeWritePos : liveEngineWritePos).load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i)
        {
            const auto idx = (size_t) ((pos - n + i) & (scopeSize - 1));
            dst[i] = output ? 0.5f * (scopeLeft[idx].load (std::memory_order_relaxed) + scopeRight[idx].load (std::memory_order_relaxed))
                            : liveEngine[idx].load (std::memory_order_relaxed);
        }
        return n;
    }
    // Anunciadores del display (UI/Visualizer.h): bloques con MIDI de entrada del host (para el destello MIDI) y pedal de
    // sustain (CC 64 >= 64) según ese MIDI
    std::atomic<juce::uint32> midiInBlocks { 0 };
    std::atomic<bool> sustainDown { false };
    // Tempo efectivo para el LED del editor (lo escribe processBlock)
    float getDisplayBpm() const noexcept       { return params.displayBpm.load (std::memory_order_relaxed); }
    bool isDisplayBpmFromHost() const noexcept { return params.displayBpmFromHost.load (std::memory_order_relaxed); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    // Cola: release (hasta 4 s) + RT60 de la reverb + predelay, mínimo 5 s. Con Freeze la cola es indefinida:
    // se informa del máximo del parámetro (30 s) en lugar de infinito.
    double getTailLengthSeconds() const override
    {
        const auto reverbTail = params.ambientOn->load() > 0.5f
                                    ? (params.reverbFreeze->load() > 0.5f ? 30.0 : (double) params.reverbDecay->load())
                                      + 0.001 * params.reverbPredelay->load()
                                    : 0.0;
        // release (hasta 20 s; antes se suponían 4) + eco + reverbs, en serie como la cadena. El eco cae 60 dB en
        // t·ln(10⁻³)/ln(fb) (1 s al 99 %: 687 s), así que se acota a 30 s como Freeze; con fb >= 1 autooscila (sin final)
        const auto gap = echoGapSeconds();
        const auto fb = (double) params.echoFeedback->load();
        const auto echoTail = gap <= 0.0 || fb <= 0.0 ? gap
                            : fb >= 1.0           ? 30.0
                                                  : juce::jmin (30.0, gap * std::log (1.0e-3) / std::log (fb));
        const auto release = juce::jmax (4.0, (double) params.release->load());
        return juce::jmax (5.0, release + echoTail + reverbTail
                                + (params.springOn->load() > 0.5f ? (double) params.springDecay->load() : 0.0));
    }

    // Tiempo entre repeticiones del eco (s), 0 si está apagado: Render Stems no da la cola por acabada con un silencio más
    // corto que este (entre dos ecos de una nota corta hay hasta 1 s de silencio)
    // Pulsos por repetición de cada opción de Echo Sync (0 = Free, Echo Time en ms; D = con puntillo, T = tresillo)
    static constexpr float kEchoBeats[] = { 0.0f, 1.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

    double echoGapSeconds() const
    {
        if (params.echoOn->load() < 0.5f)
            return 0.0;
        const auto sync = juce::jlimit (0, 7, (int) params.echoSync->load());
        const auto ms = sync == 0 ? params.echoTime->load()
                                  : juce::jlimit (10.0f, 1000.0f, (float) (60000.0 / params.tempoBpm.load()) * kEchoBeats[sync]);
        return 0.001 * ms;
    }

    int getNumPrograms() override                              { return 1; }
    int getCurrentProgram() override                           { return 0; }
    void setCurrentProgram (int) override                      {}
    const juce::String getProgramName (int) override           { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = apvts.copyState().createXml())
        {
            // Valor real guardado = punto fijo de real(normalizado(v)) (curvas pow en float: el viaje de ida y vuelta mueve el
            // último bit). Así guardar, cargar y volver a guardar da los mismos bytes (clap-validator,
            // state-reproducibility-binary); diferencia con el valor sin ajustar: 1-2 ulp, inaudible
            for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
                if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (e->getStringAttribute ("id"))))
                {
                    const auto original = (float) e->getDoubleAttribute ("value");
                    auto v = original;
                    for (int i = 0; i < 4; ++i)
                    {
                        const auto next = (float) p->convertFrom0to1 (p->convertTo0to1 (v));
                        if (next == v) break;
                        v = next;
                    }
                    if (v != original)
                        e->setAttribute ("value", (double) v);
                }
            // Asignaciones de MIDI learn globales y por motor (las del preset van en su propiedad "midiMap")
            writeLearnMaps (*xml->createNewChildElement ("MIDILEARN"), false);
            // KSL de los operadores OPL en dB/oct (PresetManager::swapOplKsl) y sample propio de los motores de consola
            // (PresetManager::engineSamples): un estado sin estas marcas es anterior
            xml->setAttribute (kslDbAttribute, 1);
            xml->setAttribute (engineSamplesAttribute, 1);
            xml->setAttribute (mt32QueueAttribute, 1); // mt32Queue con 4 tamaños (512..4096); sin la marca: { 1024, 4096 }
            xml->setAttribute (oplModelAttribute, 1);  // oplModel con el OPL (YM3526) delante; sin la marca, un índice menos
            xml->setAttribute (noneFirstAttribute, 1); // stringExcite y las tablas con None delante; sin la marca, un índice menos
            xml->setAttribute (sawUpDownAttribute, 1); // formas con Saw Up / Saw Down; sin la marca, los índices del formato 12
            xml->setAttribute (ladderPolesAttribute, 1); // filterMode con LP 18 y LP 6; sin la marca, los índices del formato 13
            xml->setAttribute (oscModSourcesAttribute, 1); // fuentes de la matriz con Osc 2 / Osc 3; sin la marca, Noise = 12
            xml->setAttribute (osc1PitchDestAttribute, 1); // destinos de la matriz en su orden lógico; sin la marca, los del formato 15
            xml->setAttribute (complexDestsAttribute, 1); // destinos AM Depth, Symmetry y Timbre Mod; sin la marca, WT Position = 17
            xml->setAttribute (layerMakeupAttribute, 1); // Level de Math Model y tablas con LayerMakeup; sin la marca, sin ella
            xml->setAttribute (styloS1Attribute, 1); // styloModel con el S-1 en el índice 1; sin la marca, Gen X-2 = 1
            xml->setAttribute (rhythms33Attribute, 1); // 33 ritmos de fábrica antes de User 1-8; sin la marca, 29
            xml->setAttribute (rhythms46Attribute, 1); // y los 13 clásicos del 909 detrás; sin la marca, User 1 = 34
            xml->setAttribute (rhythms58Attribute, 1); // y los 12 latinos del 727 detrás; sin la marca, User 1 = 47
            xml->setAttribute (tr707Attribute, 1);     // drumModel con el TR-707 en el 5 (el 727, en el 6); sin la marca, 727 = 5
            xml->setAttribute (paiaAttribute, 1);      // drumModel con la PAiA 3750 en el 1; sin la marca, un índice menos desde el 1
            xml->setAttribute (dmxAttribute, 1);       // drumModel con la DMX en el 4; sin la marca, un índice menos desde el 4
            // drumModel con el SDS-V en el 6; sin la marca, un índice menos desde el 6
            xml->setAttribute (sdsvAttribute, 1);
            // Los 20 ritmos de la Mini Pops 7 tras los latinos; sin la marca, User 1 = 59
            xml->setAttribute (rhythms78Attribute, 1);
            xml->setAttribute (format27Attribute, 1);  // ancho propio de Osc 2 y Feedback con la ley del preamplificador (formato 27)
        xml->setAttribute (glottalAttribute, 1);   // tablas con Glottal (LF) en el 6; sin la marca, User File era el 6
            // Melodía grabada del VL-1: con el proyecto, como la que mantienen las pilas del aparato; no en los presets
            xml->setAttribute (vl1MelodyAttribute, vl1.melody.toText());
            xml->setAttribute (dmxProtectAttribute, dmxConsole.isProtected ? 1 : 0); // MEMORY PROTECT de la DMX
            // PAiA 3750: SAVE y SCORE; con SAVE en ON, su memoria (256 bytes en hexadecimal) va con el proyecto, como la pila que
            // la mantiene en el aparato. Con SAVE en off se pierde al cerrar, como al apagarlo (MANUAL-NOTES.md §3.1)
            {
                auto* e = xml->createNewChildElement ("PAIA");
                e->setAttribute ("save", paiaSave.load() ? 1 : 0);
                e->setAttribute ("score", drumMachine.paia.score.load());
                if (paiaSave.load())
                {
                    juce::String hex;
                    for (const auto& b : drumMachine.paia.memory)
                        hex << juce::String::toHexString ((int) b.load()).paddedLeft ('0', 2);
                    e->setAttribute ("memory", hex);
                }
            }
            copyXmlToBinary (*xml, dest);
        }
    }
    static constexpr const char* kslDbAttribute = "kslDb";
    static constexpr const char* engineSamplesAttribute = "engineSamples";
    static constexpr const char* mt32QueueAttribute = "mt32Queue4";
    static constexpr const char* oplModelAttribute = "oplModel5";
    static constexpr const char* noneFirstAttribute = "noneFirst";
    static constexpr const char* sawUpDownAttribute = "sawUpDown";
    static constexpr const char* ladderPolesAttribute = "ladderPoles";
    static constexpr const char* oscModSourcesAttribute = "oscModSources";
    static constexpr const char* osc1PitchDestAttribute = "osc1PitchDest";
    static constexpr const char* complexDestsAttribute = "complexDests";
    static constexpr const char* layerMakeupAttribute = "layerMakeup";
    static constexpr const char* styloS1Attribute = "styloS1";
    static constexpr const char* rhythms33Attribute = "rhythms33";
    static constexpr const char* rhythms46Attribute = "rhythms46";
    static constexpr const char* rhythms58Attribute = "rhythms58";
    static constexpr const char* rhythms78Attribute = "rhythms78";
    static constexpr const char* tr707Attribute = "drumModel707";
    static constexpr const char* paiaAttribute = "drumModelPaia";
    static constexpr const char* dmxAttribute = "drumModelDmx";
    static constexpr const char* sdsvAttribute = "drumModelSdsv";
    static constexpr const char* vl1MelodyAttribute = "vl1Melody";
    static constexpr const char* dmxProtectAttribute = "dmxProtect";
    static constexpr const char* format27Attribute = "osc2PwFeedback";
    static constexpr const char* glottalAttribute = "wtGlottal";
    //==============================================================================
    // MIDI learn: destino <-> id estable (parámetro por su ID, "action:<id>", "fm1:...") y asignaciones <-> XML / texto.
    // Un MAP lleva param (destino), src ("cc74", "cc1+33", "bend", "nrpn1234"; sin src, el cc de antes de 1.1.0) y engine
    // (índice del motor; sin él, global). Los de versiones anteriores solo traen cc y param: globales, como sonaban
    juce::String learnTargetId (int target) const
    {
        const auto& all = getParameters();
        if (MidiLearn::isParam (target))
            if (auto* p = target < all.size() ? dynamic_cast<juce::AudioProcessorParameterWithID*> (all[target]) : nullptr)
                return p->paramID;
        if (MidiLearn::isAction (target))
            return juce::String ("action:") + MidiLearn::actionId (target - MidiLearn::actionBase);
        if (MidiLearn::isFm1 (target))
            return MidiLearn::fm1Id (target - MidiLearn::fm1Base);
        if (MidiLearn::isWheel (target))
            return MidiLearn::wheelId (target - MidiLearn::wheelBase);
        if (MidiLearn::isPanel (target))
            return juce::String ("panel:") + MidiLearn::panelId (target - MidiLearn::panelBase);
        if (MidiLearn::isButton (target))
            return "button:" + midiLearn.buttons.idOf (target - MidiLearn::buttonBase);
        return {};
    }
    int learnTargetFromId (const juce::String& id)
    {
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
            return p->getParameterIndex();
        if (id.startsWith ("action:"))
            for (int k = 0; k < MidiLearn::numActions; ++k)
                if (id.fromFirstOccurrenceOf (":", false, false) == MidiLearn::actionId (k))
                    return MidiLearn::actionBase + k;
        if (const auto fk = MidiLearn::fm1FromId (id); fk >= 0)
            return MidiLearn::fm1Base + fk;
        if (const auto wk = MidiLearn::wheelFromId (id); wk >= 0)
            return MidiLearn::wheelBase + wk;
        if (const auto pk = MidiLearn::panelFromId (id); pk >= 0)
            return MidiLearn::panelBase + pk;
        const auto name = id.fromFirstOccurrenceOf (":", false, false);
        const auto button = id.startsWith ("button:") ? name
                          : id.startsWith ("panel:") ? LearnButtons::idFromPanel (name) : juce::String();
        if (const auto index = button.isNotEmpty() ? midiLearn.buttons.indexOf (button) : -1; index >= 0)
            return MidiLearn::buttonBase + index;
        return -1;
    }
    // Fuente guardada; un número suelto es un CC ("74", "1+33": el cc de antes de 1.1.0 y KoniBench --learn)
    static std::optional<MidiLearn::Entry> learnSource (const juce::String& text)
    {
        auto s = text.trim();
        if (s.isNotEmpty() && juce::CharacterFunctions::isDigit (s[0]))
            s = "cc" + s;
        return MidiLearn::parseSource (s);
    }
    //==============================================================================
    // Pulsadores asignados por MIDI learn (Midi/LearnButtons.h)

    // Desde una nota o un CC (hilo de audio). Las notas suenan en su muestra; lo demás, al empezar el bloque
    void playFromMidi (const LearnButtons::Sound& sound, bool isDown)
    {
        if (sound.kind != LearnButtons::Sound::Kind::note)
        {
            playPanelSound (sound, isDown);
            return;
        }
        constexpr int drumChannel = 10;
        const auto velocity = (juce::uint8) sound.velocity;
        learnedScratch.addEvent (isDown ? juce::MidiMessage::noteOn (drumChannel, sound.number, velocity)
                                        : juce::MidiMessage::noteOff (drumChannel, sound.number),
                                 learnedSample);
    }

    // Desde el teclado numérico (hilo de mensajes): suena al empezar el bloque siguiente
    void playFromKeyboard (const LearnButtons::Sound& sound, bool isDown)
    {
        constexpr int drumChannel = 10;
        if (sound.kind != LearnButtons::Sound::Kind::note)
            playPanelSound (sound, isDown);
        else if (isDown)
            keyboardState.noteOn (drumChannel, sound.number, (float) sound.velocity / 127.0f);
        else
            keyboardState.noteOff (drumChannel, sound.number, 0.0f);
    }

    // Instrumentos que no se tocan con notas: los atiende su secuenciador en el bloque (cualquier hilo)
    void playPanelSound (const LearnButtons::Sound& sound, bool isDown)
    {
        if (sound.kind == LearnButtons::Sound::Kind::paiaPad)
            drumMachine.paia.touch (sound.number, isDown);
        else if (sound.kind == LearnButtons::Sound::Kind::dmxDrum && isDown)
            drumMachine.touchDmxKey (sound.number);
        else if (sound.kind == LearnButtons::Sound::Kind::sdsvPad && isDown)
            drumMachine.touchSdsvPad (sound.number, sound.velocity);
    }

    // Pulsa o suelta lo asignado a una tecla del teclado numérico (UI/NumpadKeys.h; hilo de mensajes)
    void pressLearnTarget (int target, bool isDown)
    {
        const auto play = [this] (const LearnButtons::Sound& sound, bool isSoundDown)
        {
            playFromKeyboard (sound, isSoundDown);
        };
        if (MidiLearn::isButton (target))
            midiLearn.buttons.press (target - MidiLearn::buttonBase, isDown, play);
        else if (MidiLearn::isFm1 (target))
            midiLearn.fm1KeyState[(size_t) (target - MidiLearn::fm1Base)].store (isDown ? 1 : 0);
        else if (MidiLearn::isAction (target) && isDown)
            midiLearn.actionPending[(size_t) (target - MidiLearn::actionBase)].store (true);
        else if (MidiLearn::isParam (target) && isDown)
            toggleParameter (*getParameters()[target]);
    }

    static void toggleParameter (juce::AudioProcessorParameter& param)
    {
        param.beginChangeGesture();
        param.setValueNotifyingHost (param.getValue() < 0.5f ? 1.0f : 0.0f);
        param.endChangeGesture();
    }

    //==============================================================================
    // Asignaciones en orden fijo (ámbito, tipo, número, destino): el mismo estado da los mismos bytes (clap-validator)
    std::vector<MidiLearn::Entry> sortedLearnEntries() const
    {
        auto list = midiLearn.entries();
        std::sort (list.begin(), list.end(), [] (const MidiLearn::Entry& a, const MidiLearn::Entry& b)
                   { return std::tie (a.scope, a.kind, a.number, a.target) < std::tie (b.scope, b.kind, b.number, b.target); });
        return list;
    }
    // Escribe los MAP de las asignaciones globales y de motor (onlyScope >= 0: solo ese ámbito). Las del preset, nunca: van
    // en su propiedad. Para el estado del proyecto y los presets MIDI (ventana MIDI Mappings)
    void writeLearnMaps (juce::XmlElement& parent, int onlyScope = -1) const
    {
        for (const auto& e : sortedLearnEntries())
        {
            if (e.scope == MidiLearn::scopePreset || (onlyScope >= 0 && e.scope != onlyScope))
                continue;
            const auto id = learnTargetId (e.target);
            if (id.isEmpty())
                continue;
            auto* map = parent.createNewChildElement ("MAP");
            if (e.kind == MidiLearn::Kind::cc)
                map->setAttribute ("cc", e.number); // lo leen las versiones anteriores
            map->setAttribute ("src", MidiLearn::sourceId (e));
            map->setAttribute ("param", id);
            if (e.scope != MidiLearn::scopeGlobal)
                map->setAttribute ("engine", e.scope - 1);
        }
    }
    // Añade los MAP de parent (no borra nada antes); los que no se entienden se saltan. Devuelve cuántos no cupieron
    int readLearnMaps (const juce::XmlElement& parent)
    {
        int full = 0;
        for (auto* map : parent.getChildWithTagNameIterator ("MAP"))
        {
            auto e = learnSource (map->hasAttribute ("src") ? map->getStringAttribute ("src") : map->getStringAttribute ("cc"));
            const auto target = learnTargetFromId (map->getStringAttribute ("param"));
            if (! e.has_value() || target < 0)
                continue;
            e->target = target;
            e->scope = MidiLearn::engineScope (map->getIntAttribute ("engine", -1));
            if (! midiLearn.assign (*e))
                ++full;
        }
        return full;
    }
    // Asignaciones del preset <-> su propiedad "midiMap" ("param=src;param=src"). Hilo de mensajes (pollActions)
    static constexpr const char* presetLearnProp = "midiMap";
    juce::String presetLearnText() const
    {
        juce::StringArray parts;
        for (const auto& e : sortedLearnEntries())
            if (e.scope == MidiLearn::scopePreset)
                if (const auto id = learnTargetId (e.target); id.isNotEmpty())
                    parts.add (id + "=" + MidiLearn::sourceId (e));
        return parts.joinIntoString (";");
    }
    void applyPresetLearnText (const juce::String& text)
    {
        midiLearn.clearScope (MidiLearn::scopePreset);
        for (const auto& part : juce::StringArray::fromTokens (text, ";", ""))
        {
            auto e = learnSource (part.fromLastOccurrenceOf ("=", false, false));
            const auto target = learnTargetFromId (part.upToLastOccurrenceOf ("=", false, false));
            if (! e.has_value() || target < 0)
                continue;
            e->target = target;
            e->scope = MidiLearn::scopePreset;
            midiLearn.assign (*e);
        }
    }
    // Sincroniza la propiedad y las asignaciones del preset: si la propiedad cambió (preset o proyecto cargado, deshacer),
    // manda ella; si cambió una asignación del preset (Learn, Clear, ventana), se escribe en la propiedad (marca el "*")
    void syncPresetLearn()
    {
        const auto prop = apvts.state.getProperty (presetLearnProp).toString();
        if (prop != shownPresetLearn)
        {
            shownPresetLearn = prop;
            applyPresetLearnText (prop);
            midiLearn.presetChanged = false;
        }
        else if (midiLearn.presetChanged.exchange (false))
        {
            shownPresetLearn = presetLearnText();
            apvts.state.setProperty (presetLearnProp, shownPresetLearn, nullptr);
        }
    }
    juce::String shownPresetLearn; // último "midiMap" aplicado o escrito (hilo de mensajes)

    // Grupos de la cadena de efectos (bloques COLOR..SPACE del editor), en su orden de siempre
    enum FxGroup { fxColor = 0, fxAmp, fxDynamics, fxModFx, fxEnsemble, fxSpace, numFxGroups };

    // "3,0,1,2,4,5" -> orden; si no es una permutación de los 6 grupos, el de siempre
    static std::array<int, 6> parseFxOrder (const juce::String& text)
    {
        std::array<int, 6> order { 0, 1, 2, 3, 4, 5 };
        juce::StringArray parts;
        parts.addTokens (text, ",", {});
        if (parts.size() != numFxGroups)
            return order;
        std::array<bool, 6> seen {};
        std::array<int, 6> read {};
        for (int i = 0; i < numFxGroups; ++i)
        {
            const auto g = parts[i].trim().getIntValue();
            if (! parts[i].trim().containsOnly ("0123456789") || g < 0 || g >= numFxGroups || seen[(size_t) g])
                return order;
            seen[(size_t) g] = true;
            read[(size_t) i] = g;
        }
        return read;
    }
    std::array<int, 6> getFxOrder() const { return parseFxOrder (apvts.state.getProperty (fxOrderProp).toString()); }
    // Hilo de mensajes (editor): el orden por defecto se guarda como propiedad vacía (los presets no la escriben)
    void setFxOrder (const std::array<int, 6>& order)
    {
        juce::StringArray parts;
        for (const auto g : order) parts.add (juce::String (g));
        const auto isDefault = order == std::array<int, 6> { 0, 1, 2, 3, 4, 5 };
        apvts.state.setProperty (fxOrderProp, isDefault ? juce::String() : parts.joinIntoString (","), nullptr);
        refreshFxOrder();
        refreshModalRecipe();
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
            {
                if (auto* learnXml = xml->getChildByName ("MIDILEARN"))
                {
                    midiLearn.clearAllButPreset();
                    readLearnMaps (*learnXml);
                    xml->removeChildElement (learnXml, true); // no debe entrar en el ValueTree de parámetros
                }
                dmxConsole.isProtected = xml->getIntAttribute (dmxProtectAttribute, 0) != 0;
                xml->removeAttribute (dmxProtectAttribute);
                // PAiA 3750: SAVE, SCORE y la memoria (sin ella, vacía: el aparato recién encendido sin SAVE)
                {
                    const auto* e = xml->getChildByName ("PAIA");
                    paiaSave.store (e == nullptr || e->getIntAttribute ("save", 1) != 0);
                    drumMachine.paia.score.store (e != nullptr ? juce::jlimit (0, 1, e->getIntAttribute ("score", 0)) : 0);
                    const auto hex = e != nullptr ? e->getStringAttribute ("memory") : juce::String();
                    for (size_t i = 0; i < drumMachine.paia.memory.size(); ++i)
                        drumMachine.paia.memory[i].store ((std::uint8_t) (hex.length() >= (int) (2 * i + 2) ? hex.substring ((int) (2 * i), (int) (2 * i + 2)).getHexValue32() : 0));
                    if (e != nullptr)
                        xml->removeChildElement (xml->getChildByName ("PAIA"), true);
                }

                // La nota que mantenía un pad con Hold no vuelve a sonar al abrir el proyecto. Sin Hold, un nivel distinto de 0 es
                // del DAW: se respeta
                if (xml->getBoolAttribute ("padHold"))
                    for (const auto* id : { "padY", "thereminVolume" })
                        if (auto* level = xml->getChildByAttribute ("id", id))
                            level->setAttribute ("value", 0.0);

                // Estados anteriores al KSL del OPL en dB/oct (sin la marca kslDb="1"): con OPL2/OPL3 se intercambian 1 y 2 para que suene
                // igual. La marca no se queda en el estado: la pone getStateInformation al guardar
                if (xml->getIntAttribute (kslDbAttribute, 0) != 1)
                {
                    const auto param = [&xml] (const juce::String& id) { return xml->getChildByAttribute ("id", id); };
                    PresetManager::swapOplKsl ([&param] (const juce::String& id, float def)
                                               { const auto* e = param (id); return e != nullptr ? (float) e->getDoubleAttribute ("value") : def; },
                                               [&param] (const juce::String& id, float v)
                                               { if (auto* e = param (id)) e->setAttribute ("value", (double) v); });
                }
                xml->removeAttribute (kslDbAttribute);

                // Estados anteriores a Output Gain (sin outputGain): "gain" lineal 0..1 (sin él, el 0,5 de entonces) pasa a dB con el
                // mismo nivel, descontando el nivel fijo del motor del estado (engineTrimDb, que ahora va antes). "gain" se quita
                if (xml->getChildByAttribute ("id", "outputGain") == nullptr)
                {
                    auto* old = xml->getChildByAttribute ("id", "gain");
                    const auto* eng = xml->getChildByAttribute ("id", "engine");
                    const auto* legacyTheremin = xml->getChildByAttribute ("id", "thereminOn"); // (antes de "engine": abajo)
                    const auto engine = eng != nullptr ? juce::roundToInt (eng->getDoubleAttribute ("value"))
                                      : legacyTheremin != nullptr && legacyTheremin->getDoubleAttribute ("value") > 0.5 ? 1 : 0;
                    const auto lin = old != nullptr ? (float) old->getDoubleAttribute ("value") : 0.5f;
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "outputGain");
                    e->setAttribute ("value", (double) juce::jlimit (gainDbMin, gainDbMax, gainDbFromLinear (lin) - engineTrimFor (engine)));
                    if (old != nullptr)
                        xml->removeChildElement (old, true);
                }

                // Estados anteriores al sample propio de los motores de consola (sin la marca engineSamples="1"): el motor de
                // consola del proyecto usaba el de la fuente Sample; se le copian fichero y región para que suene igual
                if (xml->getIntAttribute (engineSamplesAttribute, 0) != 1)
                {
                    const auto param = [&xml] (const juce::String& id) { return xml->getChildByAttribute ("id", id); };
                    const auto get = [&param] (const juce::String& id, float def)
                                     { const auto* e = param (id); return e != nullptr ? (float) e->getDoubleAttribute ("value") : def; };
                    const auto engine = juce::roundToInt (get ("engine", 0.0f));
                    if (const auto k = PresetManager::engineSampleFor (engine);
                        k >= 0 && xml->getStringAttribute (samplePathProp.toString()).isNotEmpty())
                    {
                        xml->setAttribute (PresetManager::engineSamples()[(size_t) k].attribute, xml->getStringAttribute (samplePathProp.toString()));
                        PresetManager::copySampleRegionToEngine (get, [&xml, &param] (const juce::String& id, float v)
                        {
                            auto* e = param (id);
                            if (e == nullptr)
                            {
                                e = xml->createNewChildElement ("PARAM");
                                e->setAttribute ("id", id);
                            }
                            e->setAttribute ("value", (double) v);
                        });
                    }
                }
                xml->removeAttribute (engineSamplesAttribute);

                // Estados guardados antes de "engine": <PARAM id="thereminOn" value="1"/> -> engine = Theremin
                if (auto* legacy = xml->getChildByAttribute ("id", "thereminOn"); legacy != nullptr && xml->getChildByAttribute ("id", "engine") == nullptr)
                {
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "engine");
                    e->setAttribute ("value", legacy->getDoubleAttribute ("value") > 0.5 ? 1.0 : 0.0);
                }

                // Estados anteriores a la tabla propia de Osc 2 (sin osc2WtTable): Osc 2 leía la de la fuente Wavetable;
                // se le da la misma tabla y el mismo fichero para que suene igual. En ellos osc2Wave tenía Wavetable y Sample
                // en 4.º y 5.º lugar: se remapea (PresetManager::osc2WaveFromFormat3)
                if (xml->getChildByAttribute ("id", "osc2WtTable") == nullptr)
                {
                    if (auto* wave2 = xml->getChildByAttribute ("id", "osc2Wave"))
                        wave2->setAttribute ("value", PresetManager::osc2WaveFromFormat3 (juce::roundToInt (wave2->getDoubleAttribute ("value"))));
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "osc2WtTable");
                    const auto* main = xml->getChildByAttribute ("id", "wtTable");
                    e->setAttribute ("value", main != nullptr ? main->getDoubleAttribute ("value") : 0.0);
                    if (! xml->hasAttribute (osc2WtPathProp.toString()))
                        xml->setAttribute (osc2WtPathProp.toString(), xml->getStringAttribute (wtPathProp.toString()));
                }

                // Estados anteriores a osc3Octave (hasta la 1.0.0-beta): subOctave y Semi ±24 -> Oct y Semi ±12, misma afinación
                // (PresetManager::osc3FromSub). subOctave se quita: ya no es un parámetro
                if (xml->getChildByAttribute ("id", "osc3Octave") == nullptr)
                {
                    auto* sub = xml->getChildByAttribute ("id", "subOctave");
                    auto* semi = xml->getChildByAttribute ("id", "osc3Semi");
                    const auto [octave, semis] = PresetManager::osc3FromSub (sub != nullptr ? juce::roundToInt (sub->getDoubleAttribute ("value")) : 0,
                                                                            semi != nullptr ? juce::roundToInt (semi->getDoubleAttribute ("value")) : 0);
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "osc3Octave");
                    e->setAttribute ("value", octave);
                    if (semi != nullptr)
                        semi->setAttribute ("value", semis);
                    if (sub != nullptr)
                        xml->removeChildElement (sub, true);
                }

                // Estados anteriores a los 4 tamaños de la cola del MT-32 (sin la marca mt32Queue4): { 1024, 4096 } -> { 512, 1024,
                // 2048, 4096 }, mismo tamaño (PresetManager::mt32QueueFromFormat8)
                if (! xml->hasAttribute (mt32QueueAttribute))
                    if (auto* q = xml->getChildByAttribute ("id", "mt32Queue"))
                        q->setAttribute ("value", PresetManager::mt32QueueFromFormat8 (juce::roundToInt (q->getDoubleAttribute ("value"))));
                // Como kslDb: la marca no se queda en el estado (si se quedara, al guardar cambiaría el orden de los atributos y el
                // estado no sería igual byte a byte tras cargarlo: clap-validator, state-reproducibility-binary)
                xml->removeAttribute (mt32QueueAttribute);

                // Estados anteriores al formato 8 (sin osc2WtLevel): Wavetable / Sample de Osc 2 y Osc 3 eran formas de onda
                // (osc2Wave / osc3Wave 10 y 11); pasan a fuentes con su nivel (PresetManager::splitOscFamilies)
                if (xml->getChildByAttribute ("id", "osc2WtLevel") == nullptr)
                    PresetManager::splitOscFamilies (
                        [&xml] (const char* id, float def)
                        {
                            const auto* e = xml->getChildByAttribute ("id", id);
                            return e != nullptr ? (float) e->getDoubleAttribute ("value") : def;
                        },
                        [&xml] (const char* id, float v)
                        {
                            auto* e = xml->getChildByAttribute ("id", id);
                            if (e == nullptr)
                            {
                                e = xml->createNewChildElement ("PARAM");
                                e->setAttribute ("id", id);
                            }
                            e->setAttribute ("value", (double) v);
                        });

                // Estados anteriores al OPL (YM3526) en oplModel (sin la marca oplModel5): sus índices (OPL2 0, OPL3 1, OPLL 2,
                // VRC7 3) suben uno. Va la última: las migraciones de arriba leen oplModel con los índices antiguos
                if (xml->getIntAttribute (oplModelAttribute, 0) != 1)
                    if (auto* m = xml->getChildByAttribute ("id", "oplModel"))
                        m->setAttribute ("value", PresetManager::oplModelFromFormat9 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (oplModelAttribute);
                // Estados anteriores a None en stringExcite y en las tablas (sin la marca noneFirst): sus índices suben uno; sin el
                // valor, el defecto anterior (Noise Burst, Basic Shapes). Va tras la copia de wtTable a osc2WtTable (índices antiguos)
                if (xml->getIntAttribute (noneFirstAttribute, 0) != 1)
                    for (const auto* id : { "stringExcite", "wtTable", "osc2WtTable", "osc3WtTable" })
                    {
                        auto* m = xml->getChildByAttribute ("id", id);
                        if (m == nullptr)
                        {
                            m = xml->createNewChildElement ("PARAM");
                            m->setAttribute ("id", id);
                            m->setAttribute ("value", 0.0);
                        }
                        m->setAttribute ("value", PresetManager::noneFirstFromFormat11 (id, juce::roundToInt (m->getDoubleAttribute ("value"))));
                    }
                xml->removeAttribute (noneFirstAttribute);
                // Estados anteriores a la tabla Glottal (LF) (formato 28): User File pasa de 6 a 7. Va tras noneFirst y antes de
                // LayerMakeup, que lee la compensación por el índice actual
                if (xml->getIntAttribute (glottalAttribute, 0) != 1)
                    for (const auto* id : { "wtTable", "osc2WtTable", "osc3WtTable" })
                        if (auto* m = xml->getChildByAttribute ("id", id))
                            m->setAttribute ("value", PresetManager::glottalFromFormat27 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (glottalAttribute);
                // Estados anteriores a Saw Up / Saw Down (sin la marca sawUpDown): los índices de las formas (sin el valor, el
                // defecto, que es la misma forma)
                if (xml->getIntAttribute (sawUpDownAttribute, 0) != 1)
                    for (const auto* id : PresetManager::sawDownIds)
                        if (auto* m = xml->getChildByAttribute ("id", id))
                            m->setAttribute ("value", PresetManager::sawDownFromFormat12 (id, juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (sawUpDownAttribute);
                if (xml->getIntAttribute (ladderPolesAttribute, 0) != 1) // anteriores a LP 18 / LP 6
                    if (auto* m = xml->getChildByAttribute ("id", "filterMode"))
                        m->setAttribute ("value", PresetManager::ladderPolesFromFormat13 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (ladderPolesAttribute);
                if (xml->getIntAttribute (oscModSourcesAttribute, 0) != 1) // anteriores a las fuentes Osc 2 / Osc 3 de la matriz
                    for (int i = 1; i <= ModMatrix::numSlots; ++i)
                        if (auto* m = xml->getChildByAttribute ("id", "mtxSrc" + juce::String (i)))
                            m->setAttribute ("value", PresetManager::modSourceFromFormat14 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (oscModSourcesAttribute);
                if (xml->getIntAttribute (osc1PitchDestAttribute, 0) != 1) // anteriores a Osc 1 Pitch (destinos del formato 15)
                    for (int i = 1; i <= ModMatrix::numSlots; ++i)
                        if (auto* m = xml->getChildByAttribute ("id", "mtxDst" + juce::String (i)))
                            m->setAttribute ("value", PresetManager::modDestinationFromFormat15 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (osc1PitchDestAttribute);
                if (xml->getIntAttribute (complexDestsAttribute, 0) != 1) // anteriores a AM Depth, Symmetry y Timbre Mod
                    for (int i = 1; i <= ModMatrix::numSlots; ++i)
                        if (auto* m = xml->getChildByAttribute ("id", "mtxDst" + juce::String (i)))
                            m->setAttribute ("value", PresetManager::modDestinationFromFormat25 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (complexDestsAttribute);
                if (xml->getIntAttribute (layerMakeupAttribute, 0) != 1) // anteriores a LayerMakeup: Level / compensación (suena igual)
                    PresetManager::layerMakeupFromFormat16 (
                        [&xml] (const char* id) { auto* m = xml->getChildByAttribute ("id", id); return m != nullptr ? (float) m->getDoubleAttribute ("value") : 0.0f; },
                        [&xml] (const char* id, float v) { if (auto* m = xml->getChildByAttribute ("id", id)) m->setAttribute ("value", v); });
                xml->removeAttribute (layerMakeupAttribute);
                if (xml->getIntAttribute (styloS1Attribute, 0) != 1) // anteriores al S-1 en styloModel: Gen X-2 pasa de 1 a 2
                    if (auto* m = xml->getChildByAttribute ("id", "styloModel"))
                        m->setAttribute ("value", PresetManager::styloModelFromFormat19 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (styloS1Attribute);
                if (xml->getIntAttribute (rhythms33Attribute, 0) != 1) // anteriores a los 4 ritmos de techno: User 1-8 suben 4
                    for (const auto* id : { "drumPattern", "drumPattern2" })
                        if (auto* m = xml->getChildByAttribute ("id", id))
                            m->setAttribute ("value", PresetManager::drumPatternFromFormat20 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (rhythms33Attribute);
                if (xml->getIntAttribute (rhythms46Attribute, 0) != 1) // anteriores a los clásicos del 909 en la lista: User 1-8 suben 13
                    for (const auto* id : { "drumPattern", "drumPattern2" })
                        if (auto* m = xml->getChildByAttribute ("id", id))
                            m->setAttribute ("value", PresetManager::drumPatternFromFormat21 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (rhythms46Attribute);
                if (xml->getIntAttribute (rhythms58Attribute, 0) != 1) // anteriores a los latinos del 727 en la lista: User 1-8 suben 12
                    for (const auto* id : { "drumPattern", "drumPattern2" })
                        if (auto* m = xml->getChildByAttribute ("id", id))
                            m->setAttribute ("value", PresetManager::drumPatternFromFormat22 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (rhythms58Attribute);
                // Anteriores a los ritmos de la Mini Pops 7 en la lista: User 1-8 suben 20
                if (xml->getIntAttribute (rhythms78Attribute, 0) != 1)
                    for (const auto* id : { "drumPattern", "drumPattern2" })
                        if (auto* pattern = xml->getChildByAttribute ("id", id))
                        {
                            const auto oldIndex = juce::roundToInt (pattern->getDoubleAttribute ("value"));
                            pattern->setAttribute ("value", PresetManager::drumPatternFromFormat30 (oldIndex));
                        }
                xml->removeAttribute (rhythms78Attribute);
                if (xml->getIntAttribute (tr707Attribute, 0) != 1) // anteriores al TR-707 en drumModel: el 727 pasa de 5 a 6
                    if (auto* m = xml->getChildByAttribute ("id", "drumModel"))
                        m->setAttribute ("value", PresetManager::drumModelFromFormat23 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (tr707Attribute);
                if (xml->getIntAttribute (paiaAttribute, 0) != 1) // anteriores a la PAiA 3750 en drumModel: del CR-78 en adelante, +1
                    if (auto* m = xml->getChildByAttribute ("id", "drumModel"))
                        m->setAttribute ("value", PresetManager::drumModelFromFormat24 (juce::roundToInt (m->getDoubleAttribute ("value"))));
                xml->removeAttribute (paiaAttribute);
                if (xml->getIntAttribute (dmxAttribute, 0) != 1) // anteriores a la DMX en drumModel: del TR-606 en adelante, +1
                    if (auto* model = xml->getChildByAttribute ("id", "drumModel"))
                    {
                        const auto oldIndex = juce::roundToInt (model->getDoubleAttribute ("value"));
                        model->setAttribute ("value", PresetManager::drumModelFromFormat28 (oldIndex));
                    }
                xml->removeAttribute (dmxAttribute);
                // Anteriores al SDS-V en drumModel: del TR-909 en adelante, +1
                if (xml->getIntAttribute (sdsvAttribute, 0) != 1)
                    if (auto* model = xml->getChildByAttribute ("id", "drumModel"))
                    {
                        const auto oldIndex = juce::roundToInt (model->getDoubleAttribute ("value"));
                        model->setAttribute ("value", PresetManager::drumModelFromFormat29 (oldIndex));
                    }
                xml->removeAttribute (sdsvAttribute);
                // Estados anteriores al formato 27: Osc 2 usaba pulseWidth (se copia a osc2PulseWidth) y el Feedback tenía la ley
                // de ganancia lineal (la misma ganancia en pequeña señal con la ley actual; PresetManager::migrateFormat26)
                if (xml->getIntAttribute (format27Attribute, 0) != 1)
                {
                    const auto param = [&xml] (const juce::String& id) { return xml->getChildByAttribute ("id", id); };
                    PresetManager::migrateFormat26 (
                        [&param] (const juce::String& id, float def) { const auto* m = param (id); return m != nullptr ? (float) m->getDoubleAttribute ("value") : def; },
                        [&param, &xml] (const juce::String& id, float v)
                        {
                            auto* m = param (id);
                            if (m == nullptr) { m = xml->createNewChildElement ("PARAM"); m->setAttribute ("id", id); }
                            m->setAttribute ("value", (double) v);
                        },
                        param ("osc2PulseWidth") != nullptr);
                }
                xml->removeAttribute (format27Attribute);
                // Estados anteriores a pvRangeMode (sin ese PARAM): con DETUNE o ENV AMOUNT fuera del rango original, Extended
                if (xml->getChildByAttribute ("id", "pvRangeMode") == nullptr)
                    PresetManager::polivoksRangeFromFormat17 (
                        [&xml] (const char* id, float def) { auto* m = xml->getChildByAttribute ("id", id); return m != nullptr ? (float) m->getDoubleAttribute ("value") : def; },
                        [&xml] (const char* id, float v)
                        {
                            auto* m = xml->createNewChildElement ("PARAM");
                            m->setAttribute ("id", id);
                            m->setAttribute ("value", v);
                        });
                // Estados anteriores a drumModel (1.1.0, 6 kits): el kit sale de drumKit, cuyos índices 0-2 son los mismos
                // (sin drumKit, su defecto: TR-808). Es la única lectura de drumKit: después no elige kit
                if (xml->getChildByAttribute ("id", "drumModel") == nullptr)
                {
                    const auto* legacy = xml->getChildByAttribute ("id", "drumKit");
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "drumModel");
                    e->setAttribute ("value", (double) PresetManager::drumModelFromFormat24 (legacy != nullptr ? juce::jlimit (0, 2, juce::roundToInt (legacy->getDoubleAttribute ("value"))) : 2));
                }
                // Estados anteriores a seqLength (1.1.0, 32 pasos): la longitud sale de seqSteps (1-16; sin él, su defecto 16,
                // que es el de seqLength). Se escribe siempre: un PARAM ausente dejaría el valor que tenía la instancia. Es la
                // única lectura de seqSteps
                if (xml->getChildByAttribute ("id", "seqLength") == nullptr)
                {
                    const auto* legacy = xml->getChildByAttribute ("id", "seqSteps");
                    auto* e = xml->createNewChildElement ("PARAM");
                    e->setAttribute ("id", "seqLength");
                    e->setAttribute ("value", legacy != nullptr ? (double) juce::jlimit (1, 16, juce::roundToInt (legacy->getDoubleAttribute ("value"))) : 16.0);
                }
                // Pasos 17-32 ausentes (estados de 16 pasos): sus defectos (Layout.h: nota 0, On, sin Tie), no lo que tuviera la
                // instancia. Con 16 pasos o menos no suenan; así, al alargar el patrón, el proyecto se abre siempre igual
                static constexpr std::pair<const char*, double> stepDefaults[] { { "stepNote", 0.0 }, { "stepOn", 1.0 }, { "stepTie", 0.0 } };
                for (int i = 17; i <= seqMaxSteps; ++i)
                    for (const auto& [base, def] : stepDefaults)
                        if (const auto id = juce::String (base) + juce::String (i); xml->getChildByAttribute ("id", id) == nullptr)
                        {
                            auto* e = xml->createNewChildElement ("PARAM");
                            e->setAttribute ("id", id);
                            e->setAttribute ("value", def);
                        }

                // Sin el atributo (proyectos anteriores), la melodía queda vacía
                vl1.melody.fromText (xml->getStringAttribute (vl1MelodyAttribute));
                vl1.melodyLoadRequest = true;
                xml->removeAttribute (vl1MelodyAttribute);
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                syncPresetLearn(); // asignaciones del preset ("midiMap"): ya, sin esperar al sondeo (render sin bucle de mensajes)
                presetManager.invalidateSnapshot();
                perfMacros.update();
                syncRandomState();
                filterQualityRequested = juce::jlimit (0, 2, (int) apvts.state.getProperty (filterQualityProp, 0)); // sin ella: Classic
                isDrumSeparate = (int) apvts.state.getProperty (drumSeparateProp, 0) == 1; // sin ella: todo a la mezcla
                ddspEngine.nativeMath = (int) apvts.state.getProperty (ddspMathProp, 0) == 1; // sin ella: Portable
                satQualityRequested = juce::jlimit (0, 2, (int) apvts.state.getProperty (satQualityProp, 0));
                fxOrderText = "?"; // fuerza la relectura
                refreshFxOrder();
                chordLearnedText = "?";
                refreshChordLearned();
                refreshModalRecipe();

                restoreFiles (apvts.state.getProperty (samplePathProp).toString(), apvts.state.getProperty (wtPathProp).toString());
                restoreSample (apvts.state.getProperty (osc2SamplePathProp).toString(), osc2Sample); // sin la propiedad (proyectos anteriores): sin fichero
                restoreSample (apvts.state.getProperty (osc3SamplePathProp).toString(), osc3Sample); // ídem (anteriores a la 1.0.1)
                for (int which = dpcmSample; which <= n64Sample; ++which)
                    restoreSample (apvts.state.getProperty (pathPropFor (which)).toString(), which);
                restoreWavetable (apvts.state.getProperty (osc2WtPathProp).toString(), wtOsc2);
                restoreWavetable (apvts.state.getProperty (osc3WtPathProp).toString(), wtOsc3); // sin la propiedad: la tabla incluida
                restoreCabIr (apvts.state.getProperty (cabIrPathProp).toString());
                updateDx7Bank(); // el banco .syx ya, como los samples: sin esperar al temporizador (un render sin bucle de mensajes no lo cargaba)
                restoreTuning();
                // El host debe releer los valores: el wrapper CLAP lo traduce a params->rescan (clap-validator,
                // state-reproducibility); en VST3 es el aviso de valores cambiados
                updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
            }
    }

    // Microafinación (Dsp/Tuning.h). El estado guarda el texto de la escala y del mapa (el proyecto no depende de los
    // ficheros); los presets no la llevan: es de la sesión, como la afinación de un piano. Hilo de mensajes
    juce::String loadTuningFile (const juce::File& file)
    {
        const auto text = file.loadFileAsString();
        const auto isKbm = file.hasFileExtension ("kbm");
        auto scl = isKbm ? tuning.getScl() : text;
        if (scl.isEmpty())
            scl = twelveTet();
        const auto kbm = isKbm ? text : tuning.getKbm();
        const auto name = isKbm ? (tuning.hasScala() ? tuning.getScaleName() : juce::String ("12-TET")) + " / " + file.getFileNameWithoutExtension()
                                : file.getFileNameWithoutExtension();
        if (const auto error = tuning.load (scl, kbm, name); error.isNotEmpty())
            return file.getFileName() + ": " + error;
        apvts.state.setProperty (tuningSclProp, tuning.getScl(), nullptr);
        apvts.state.setProperty (tuningKbmProp, tuning.getKbm(), nullptr);
        apvts.state.setProperty (tuningNameProp, tuning.getScaleName(), nullptr);
        return {};
    }

    void resetTuning()
    {
        tuning.reset();
        for (const auto& id : { tuningSclProp, tuningKbmProp, tuningNameProp })
            apvts.state.removeProperty (id, nullptr);
    }

    void setMtsEnabled (bool on)
    {
        tuning.setMtsEnabled (on);
        apvts.state.setProperty (mtsProp, on, nullptr);
    }

    Tuning tuning;

    // Ficheros de un preset de usuario o de un proyecto. Sample: ruta vacía = quitar el sample. Wavetable: solo si la tabla elegida
    // es "User File". Fichero ausente o ilegible: se conserva la ruta (al guardar no se pierde la referencia) y se avisa en la UI.
    void restoreFiles (const juce::String& samplePath, const juce::String& wavetablePath)
    {
        restoreSample (samplePath);
        restoreWavetable (wavetablePath);
    }

    void restoreSample (const juce::String& samplePath, int which = sourceSample)
    {
        if (samplePath.isEmpty())
        {
            clearSample (which);
        }
        else
        {
            const auto file = SampleImport::fileOf (samplePath);
            const auto error = file.existsAsFile() ? loadSample (file, SampleImport::itemOf (samplePath), which) : juce::String ("File not found");
            if (error.isNotEmpty())
            {
                slotFor (which).replace (nullptr);
                apvts.state.setProperty (pathPropFor (which), samplePath, nullptr);
                {
                    const juce::ScopedLock sl (sampleInfoLock);
                    sampleInfos[(size_t) which].text = (file.existsAsFile() ? "(unreadable) " : "(missing) ") + file.getFileName();
                }
                reportMissing (missingKindFor (which), file, file.existsAsFile());
            }
        }
    }

    void restoreWavetable (const juce::String& wavetablePath, int which = wtMain)
    {
        if ((int) tableParam (which)->load() == wtUserFile && wavetablePath.isNotEmpty())
        {
            const juce::File file (wavetablePath);
            const auto error = file.existsAsFile() ? loadWavetable (file, which) : juce::String ("File not found");
            if (error.isNotEmpty())
            {
                apvts.state.setProperty (tablePathProp (which), wavetablePath, nullptr);
                reportMissing (which == wtOsc2 ? MissingFile::Kind::osc2Wavetable : which == wtOsc3 ? MissingFile::Kind::osc3Wavetable
                                                                                                    : MissingFile::Kind::wavetable,
                               file, file.existsAsFile());
            }
        }
    }

    // IR de pantalla del usuario (cualquier hilo salvo el de audio). Hasta 3 s (las de caja duran 20-500 ms); la convolución la
    // recorta (silencio inicial y final) y la normaliza. Devuelve el error o una cadena vacía
    juce::String loadCabIr (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
            return "Not an audio file this build can read (WAV, AIFF, FLAC...).";
        const auto len = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) (3.0 * reader->sampleRate));
        if (len <= 0)
            return "The file is empty.";
        juce::AudioBuffer<float> ir ((int) juce::jmin (2u, reader->numChannels), len);
        reader->read (&ir, 0, len, 0, true, ir.getNumChannels() > 1);
        ampSim.setUserIr (std::move (ir), reader->sampleRate);
        apvts.state.setProperty (cabIrPathProp, file.getFullPathName(), nullptr);
        const juce::ScopedLock sl (sampleInfoLock);
        cabIrInfo = file.getFileNameWithoutExtension();
        return {};
    }

    void clearCabIr()
    {
        ampSim.clearUserIr();
        if (apvts.state.hasProperty (cabIrPathProp)) // vacía = ausente (como el sample)
            apvts.state.setProperty (cabIrPathProp, juce::String(), nullptr);
        const juce::ScopedLock sl (sampleInfoLock);
        cabIrInfo = {};
    }

    juce::String getCabIrInfo() const
    {
        const juce::ScopedLock sl (sampleInfoLock);
        return cabIrInfo;
    }

    // Como el sample: ruta vacía = sin IR; fichero ausente o ilegible = se conserva la ruta y se avisa
    void restoreCabIr (const juce::String& path)
    {
        if (path.isEmpty()) { clearCabIr(); return; }
        const juce::File file (path);
        const auto error = file.existsAsFile() ? loadCabIr (file) : juce::String ("File not found");
        if (error.isNotEmpty())
        {
            ampSim.clearUserIr();
            apvts.state.setProperty (cabIrPathProp, path, nullptr);
            {
                const juce::ScopedLock sl (sampleInfoLock);
                cabIrInfo = (file.existsAsFile() ? "(unreadable) " : "(missing) ") + file.getFileName();
            }
            reportMissing (MissingFile::Kind::cabIr, file, file.existsAsFile());
        }
    }

    // Avisos de ficheros no encontrados: los produce cualquier hilo (el host puede restaurar el estado fuera del de mensajes)
    // y los consume el editor, uno a uno
    struct MissingFile
    {
        enum class Kind { sample, wavetable, cabIr, osc2Sample, osc2Wavetable, dpcmSample, mdSample, snesSample, n64Sample, osc3Sample, osc3Wavetable,
                          dx7Bank, fm1Firmware };
        Kind kind;
        juce::File file;
        bool unreadable = false;
    };
    static MissingFile::Kind missingKindFor (int which)
    {
        using K = MissingFile::Kind;
        static constexpr K kinds[numSampleSlots] = { K::sample, K::osc2Sample, K::dpcmSample, K::mdSample, K::snesSample, K::n64Sample,
                                                     K::osc3Sample };
        return kinds[juce::jlimit (0, numSampleSlots - 1, which)];
    }
    static int sampleWhichFor (MissingFile::Kind kind) // -1 si no es un sample
    {
        for (int w = 0; w < numSampleSlots; ++w)
            if (missingKindFor (w) == kind)
                return w;
        return -1;
    }

    void reportMissing (MissingFile::Kind kind, const juce::File& file, bool unreadable)
    {
        const juce::ScopedLock sl (missingLock);
        for (const auto& m : missing)
            if (m.kind == kind && m.file == file)
                return;
        missing.push_back ({ kind, file, unreadable });
    }

    std::optional<MissingFile> popMissing()
    {
        const juce::ScopedLock sl (missingLock);
        if (missing.empty())
            return std::nullopt;
        auto m = missing.front();
        missing.erase (missing.begin());
        return m;
    }

    // Aleatoriedad (Dsp/RandomClock.h). Semilla de instancia y modo en el estado del proyecto (hilo de mensajes)
    const Params& getParams() const { return params; } // solo lectura (anillos de la matriz en el editor)
    bool isRandomLocked() const { return ! randomFree.load(); }
    void setRandomLocked (bool locked)
    {
        apvts.state.setProperty (randomFreeProp, ! locked, nullptr);
        syncRandomState();
    }
    void newRandomSeed()
    {
        apvts.state.setProperty (randomSeedProp, juce::String::toHexString ((juce::int64) juce::Random().nextInt64()), nullptr);
        syncRandomState();
    }

    // Lee (o crea) la semilla y el modo del estado; pide un anclaje para aplicarlos
    void syncRandomState()
    {
        auto hex = apvts.state.getProperty (randomSeedProp).toString();
        if (hex.isEmpty())
        {
            hex = juce::String::toHexString ((juce::int64) juce::Random().nextInt64());
            apvts.state.setProperty (randomSeedProp, hex, nullptr);
        }
        instanceSeed.store ((juce::uint64) hex.getHexValue64());
        randomFree.store ((bool) apvts.state.getProperty (randomFreeProp, false));
        randomAnchorPending = true;
    }

private:
    // Inicio de bloque (hilo de audio): posición, modo y, si toca, anclaje = resiembra de todos los generadores
    void updateRandomClock (std::optional<juce::int64> hostPos, int numSamples)
    {
        auto& rc = params.randomClock;
        rc.fs = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
        rc.locked = ! randomFree.load();
        rc.seed = rc.locked ? instanceSeed.load() : sessionSeed;
        const auto playing = rc.locked && hostPos.has_value();
        const auto pos = playing ? *hostPos : localSamples;
        const auto jumped = playing && (! rc.playing || pos != rc.timeline + lastClockBlock);
        rc.playing = playing;
        rc.timeline = pos;
        rc.eventOffset = 0;
        localSamples += numSamples;
        lastClockBlock = numSamples;
        // Deriva común del motor Synth: generadores de la semilla vigente; valores al inicio y al final del bloque
        if (rc.seed != commonSeed)
        {
            commonSeed = rc.seed;
            commonPink.init (KoniRandom::key (rc.seed, 0xC0FFEEull), 0.005, 8);
            temperaturePink.init (KoniRandom::key (rc.seed, 0x7E4Dull), 0.002, 5);
        }
        rc.blockLength = juce::jmax (1, numSamples);
        rc.commonA = commonPink.at (rc.seconds (0));
        rc.commonB = commonPink.at (rc.seconds (numSamples));
        rc.temperatureA = temperaturePink.at (rc.seconds (0));
        rc.temperatureB = temperaturePink.at (rc.seconds (numSamples));
        if (rc.locked && (jumped || randomAnchorPending.exchange (false)))
        {
            rc.liveCounter = 0;
            params.panAlternate = 0; // Voice Pan Alternate: la primera nota del render, siempre al mismo lado
            const auto base = KoniRandom::key (rc.seed, (juce::uint64) pos);
            auto seedFor = [base] (juce::uint64 stream) { return (juce::int64) KoniRandom::key (base, stream); };
            theremin.reseed (seedFor (1)); stylophone.reseed (seedFor (2)); drumMachine.reseed (seedFor (3));
            polivoks.reseed (seedFor (4)); ansEngine.reseed (seedFor (5)); arp.reseed (seedFor (6)); minimoog.reseed (seedFor (10)); ddspEngine.reseed (seedFor (11));
            aelita.reseed (seedFor (12));
            alisa.reseed (seedFor (13));
            bassStation.reseed (seedFor (14));
            media.reseed (seedFor (7)); underwater.reseed (seedFor (8)); omnichord.reseed (seedFor (9));
            for (int i = 0; i < synth.getNumVoices(); ++i)
                if (auto* v = dynamic_cast<SynthVoice*> (synth.getVoice (i))) v->reseed (seedFor (100u + (juce::uint64) i));
            for (int i = 0; i < monoSynth.getNumVoices(); ++i)
                if (auto* v = dynamic_cast<SynthVoice*> (monoSynth.getVoice (i))) v->reseed (seedFor (200u + (juce::uint64) i));
            if (auto* v = dynamic_cast<SynthVoice*> (paraSynth.getVoice (0))) v->reseed (seedFor (300u));
        }
    }

    static inline const juce::Identifier randomSeedProp { "randomSeed" }, randomFreeProp { "randomFree" };
    std::atomic<juce::uint64> instanceSeed { 1 };
    std::atomic<bool> randomFree { false }, randomAnchorPending { true };
    const juce::uint64 sessionSeed = (juce::uint64) juce::Random().nextInt64();
    juce::int64 localSamples = 0;
    int lastClockBlock = 0;
    KoniRandom::Pink commonPink, temperaturePink;
    juce::uint64 commonSeed = 0;

public:
    // Frecuencia de la nota más grave que suena en el Synth (poly, mono y bus parafónico; release incluido); 0 si ninguna.
    // La usa Tune F1 del filtro de formantes. Hilo de audio
    double lowestSynthHz() const
    {
        auto hz = 0.0;
        for (const auto* s : { &synth, &monoSynth, &paraSynth })
            for (int i = 0; i < s->getNumVoices(); ++i)
                if (const auto* v = dynamic_cast<const SynthVoice*> (s->getVoice (i)); v != nullptr && v->isVoiceActive())
                    hz = hz > 0.0 ? std::min (hz, v->noteFrequency()) : v->noteFrequency();
        return hz;
    }

    // ¿Suena alguna voz del Synth (poly o mono, release incluido)? Hilo de audio
    bool anySynthVoiceActive() const
    {
        for (const auto* s : { &synth, &monoSynth })
            for (int i = 0; i < s->getNumVoices(); ++i)
                if (s->getVoice (i)->isVoiceActive())
                    return true;
        return false;
    }

    // Corta todas las voces sin release (poly y mono) y vacía la pila del modo monofónico. Hilo de audio.
    void allVoicesOff()
    {
        synth.allNotesOff (0, false);
        monoSynth.allNotesOff (0, false);
        paraSynth.allNotesOff (0, false);
        monoFilter.reset();
    }

    // Panic: lo pide la UI (botón) o el CC 120; se ejecuta al principio del siguiente bloque de audio
    void requestPanic() { panicRequested = true; }

    // Botonera del VL-1 (VL1Calculator::Key; hilo de mensajes): la pulsan la pantalla del motor, el teclado del ordenador
    // y las acciones con MIDI learn. En CAL todo va a la calculadora; en PLAY, lo que hace cada botón según el manual
    // (caps. VI y X), y DEL, ML-C, AUTO PLAY y ONE KEY PLAY, los de la melodía grabada (caps. VII y VIII)
    void vl1Key (int key)
    {
        if (vl1.isCalMode())
            vl1Calc.input (key);
        else
            vl1PlayKey (key);
    }
    // PLAY: solo atómicos y parámetros (setValueNotifyingHost, como MIDI learn): vale desde el hilo de mensajes y el de audio
    void vl1PlayKey (int key)
    {
        const auto setPlain = [this] (const char* id, float v)
        {
            if (auto* prm = apvts.getParameter (id))
                prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        };
        const auto demoOn = vl1.demoPlaying.load() || vl1.demoRequest.load() > 0;
        switch (key)
        {
            case VL1Calculator::keyReset: // para ritmo, notas y demo
                setPlain ("vl1Rhythm", 0.0f);
                vl1.resetRequest = true;
                break;
            case VL1Calculator::keyMusic: // demo; otra vez, la para (manual, cap. X)
                if (demoOn)
                    vl1.demoRequest = -1;
                else
                {
                    setPlain ("vl1Rhythm", 0.0f);
                    setPlain ("vl1Tempo", 4.0f);   // "A Standard tempo is set at (4)"
                    vl1.demoRequest = 1;
                }
                break;
            case VL1Calculator::keyTempoUp:
            case VL1Calculator::keyTempoDown:
            {
                const auto t = juce::roundToInt (params.vl1Tempo->load()) + (key == VL1Calculator::keyTempoUp ? 1 : -1);
                setPlain ("vl1Tempo", (float) juce::jlimit (-9, 9, t));
                break;
            }
            // RHYTHM: en el aparato solo arma la elección (RHYTHM + tecla 0-9) y el ritmo se para con RESET (manual, cap. VI),
            // que además borra la elección. Añadido de KoniSynth: con un ritmo en marcha, RHYTHM lo para (vl1Rhythm = Off, el
            // selector lo enseña) sin armar nada; las teclas siguen sonando como notas. Play/Stop (toggleVl1Rhythm) lo reanuda
            case VL1Calculator::keyRhythm:
            {
                if (demoOn) break;
                if (const auto running = juce::roundToInt (params.vl1Rhythm->load()); running > 0)
                {
                    vl1LastRhythm = running;
                    setPlain ("vl1Rhythm", 0.0f);
                    vl1.rhythmArmed = false;
                }
                else
                    vl1.rhythmArmed = true; // como el aparato: espera la tecla, sin límite de tiempo
                break;
            }
            // Melodía grabada (Engines/VL1Recorder.h). ML-C solo actúa en REC: borra la melodía y deja el tempo a 0
            // (VL1.cpp del emulador, OnMlc)
            case VL1Calculator::keyDel:
                vl1.melodyKeys.fetch_or (VL1::deleteKey);
                break;
            case VL1Calculator::keyMlc:
                if (vl1.mode.load() != VL1::Mode::rec || demoOn)
                    break;
                setPlain ("vl1Rhythm", 0.0f);
                setPlain ("vl1Tempo", 0.0f);
                vl1.melodyKeys.fetch_or (VL1::clearKey);
                break;
            case VL1Calculator::keyAutoPlay:
                vl1.melodyKeys.fetch_or (VL1::autoPlayKey);
                break;
            case VL1Calculator::keyOneKey:
                vl1.melodyKeys.fetch_or (VL1::oneKeyPlayKey);
                break;
            default:
                break;
        }
    }
    // Modo del selector del VL-1 (de la instancia, no se guarda: arranca en PLAY). Cambiarlo para el ritmo (manual, cap. VI)
    void setVl1Mode (VL1::Mode newMode)
    {
        const auto oldMode = vl1.mode.load();
        if (newMode == oldMode)
            return;
        if (auto* prm = apvts.getParameter ("vl1Rhythm"))
            prm->setValueNotifyingHost (0.0f);
        vl1.rhythmArmed = false;
        vl1.mode = newMode;
        vl1.resetRequest = true;
        if (oldMode == VL1::Mode::cal && vl1Adsr)
            applyVl1AdsrMemory();
    }
    VL1::Mode getVl1Mode() const { return vl1.mode.load(); }
    bool isVl1CalMode() const { return vl1.isCalMode(); }
    // Melodía grabada: para la botonera y la pantalla
    bool hasVl1Melody() const { return vl1.melody.size() > 0; }
    bool isVl1AutoPlayOn() const { return vl1.autoPlayOn.load(); }
    bool isVl1RepeatArmed() const { return vl1.repeatArmed.load(); }
    bool isVl1MemoryFull() const { return vl1.memoryFull.load(); }
    void setVl1OneKeyHeld (bool held) { vl1.oneKeyHeld = held; }
    // Selector de sonido en ADSR (manual, cap. IX): en PLAY el sonido es el código de 8 cifras de la memoria de la
    // calculadora. Se lee al pasar a PLAY y al encender el selector en PLAY. De la instancia, no se guarda: arranca apagado
    void setVl1Adsr (bool on)
    {
        vl1Adsr = on;
        if (on && ! vl1.isCalMode())
            applyVl1AdsrMemory();
    }
    bool isVl1Adsr() const { return vl1Adsr; }
    // Memoria -> Sound, A, D, SL, ST, R, V, T. El número se lee alineado a la derecha: un 0 inicial no se teclea
    // ("02357806" = "2357806", manual cap. IX). Supuesto: una memoria negativa, con decimales o en error no cambia el sonido
    // (el manual no dice qué hace el aparato). Un paso de deshacer
    bool applyVl1AdsrMemory()
    {
        const auto v = vl1Calc.memoryValue();
        if (vl1Calc.error() || v < 0.0 || v > 99999999.0 || v != std::floor (v))
            return false;
        auto code = (juce::int64) v;
        static constexpr const char* ids[8] = { "vl1Sound", "vl1Attack", "vl1Decay", "vl1SustainLevel", "vl1SustainTime",
                                                "vl1Release", "vl1Vibrato", "vl1Tremolo" };
        int digit[8] {};
        for (int i = 7; i >= 0; --i, code /= 10)
            digit[i] = (int) (code % 10);
        undoHistory.beginGroup();
        for (int i = 0; i < 8; ++i)
            if (auto* prm = apvts.getParameter (ids[i]))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) digit[i]));
                prm->endChangeGesture();
            }
        undoHistory.endGroup();
        return true;
    }
    bool isVl1DemoPlaying() const { return vl1.demoPlaying.load() || vl1.demoRequest.load() > 0; }
    bool isVl1RhythmArmed() const { return vl1.rhythmArmed.load(); }
    // Play/Stop de la caja de ritmos del VL-1 (añadido de KoniSynth; el aparato no tiene ese botón): con un ritmo en marcha
    // lo para (vl1Rhythm = Off); si no, arranca el último que sonó en esta instancia (March, el primero, si ninguno). Hilo de
    // mensajes (botón de la cabecera de VL-1 Rhythm y su MIDI learn, desde pollActions)
    void toggleVl1Rhythm()
    {
        if (isVl1DemoPlaying() || vl1.isCalMode())
            return;
        auto* prm = apvts.getParameter ("vl1Rhythm");
        if (prm == nullptr)
            return;
        const auto running = juce::roundToInt (params.vl1Rhythm->load());
        if (running > 0 && vl1.rhythmStoppedShown.load (std::memory_order_relaxed))
        {
            vl1.resumeRhythm.store (true); // parado por PANIC: Play lo reanuda desde el principio
            return;
        }
        if (running > 0)
            vl1LastRhythm = running;
        vl1.rhythmArmed = false;
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (running > 0 ? 0.0f : (float) juce::jmax (1, vl1LastRhythm.load())));
        prm->endChangeGesture();
    }
    bool isVl1RhythmRunning() const
    {
        return juce::roundToInt (params.vl1Rhythm->load()) > 0 && ! vl1.rhythmStoppedShown.load (std::memory_order_relaxed);
    }
    // Último ritmo que sonó (valor de vl1Rhythm; 0 = ninguno), para Play/Stop. Atómico: vl1PlayKey corre en el hilo de
    // mensajes (pantalla, teclado del ordenador) y en el de audio (botón asignado por MIDI learn)
    std::atomic<int> vl1LastRhythm { 0 };
    int getVl1TempoShown() const { return vl1.tempoShown.load(); }
    void setVl1TempoHeld (bool held) { vl1.tempoHeld = held; }
    const VL1Calculator& getVl1Calc() const { return vl1Calc; }

    // Calidad del ladder del Synth: 0 Classic (1x), 1 Balanced (2x + ADAA), 2 High Quality (4x). Es de la instancia, como la
    // afinación: va en el estado del proyecto y los presets no la llevan (no está en su lista de propiedades). Hilo de mensajes
    void setFilterQuality (int q)
    {
        q = juce::jlimit (0, 2, q);
        apvts.state.setProperty (filterQualityProp, q, nullptr);
        filterQualityRequested = q;
    }
    int getFilterQuality() const { return filterQualityRequested.load(); }
    bool isFilterQualityPending() const { return filterQualityRequested.load() != params.ladderQuality.load(); }
    void applyFilterQualityNow() { requestPanic(); } // corta las voces: el modo pedido se aplica en ese mismo bloque

    // Calidad de la saturación por voz del Synth: 0 Classic (2x), 1 High (4x), 2 Ultra (8x). De la instancia, como la del
    // ladder (estado del proyecto, no presets); se aplica sin voces sonando o con Apply now (panic). Hilo de mensajes
    void setSatQuality (int q)
    {
        q = juce::jlimit (0, 2, q);
        apvts.state.setProperty (satQualityProp, q, nullptr);
        satQualityRequested = q;
    }
    int getSatQuality() const { return satQualityRequested.load(); }
    bool isSatQualityPending() const { return satQualityRequested.load() != params.satQuality.load(); }

    juce::MidiKeyboardState keyboardState;
    SessionTransport sessionTransport; // REC / STOP / PLAY (Transport/SessionTransport.h); inactivo hasta pulsar
    juce::MidiBuffer keyboardScratch = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }(); // teclado en pantalla al practicar
    juce::MidiBuffer midiFilterScratch = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }(); // filtros de canal y de CC 120-127
    // Note-off al cambiar el orden Chord Memory / arpegiador, y el orden del bloque anterior (hilo de audio)
    juce::MidiBuffer orderFlush = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }();
    juce::MidiBuffer bendScratch = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }(); // bend asignado por MIDI learn
    // Lo que sale de lo asignado por MIDI learn: ruedas y notas de los pulsadores de los paneles
    juce::MidiBuffer learnedScratch = [] { juce::MidiBuffer b; b.ensureSize (1024); return b; }();
    // El MIDI del bloque sin las notas asignadas
    // Con sitio para un banco de voces del DX7 (SysEx de 4104 bytes) sin reservar memoria en el hilo de audio
    static constexpr size_t noteScratchBytes = 16384;
    juce::MidiBuffer noteScratch = []
    {
        juce::MidiBuffer buffer;
        buffer.ensureSize (noteScratchBytes);
        return buffer;
    }();
    int learnedSample = 0; // muestra del mensaje que atiende midiLearn (hilo de audio)
    // Ruedas de pitch y modulación de la pantalla (KEYS, UI/PlayDock.h): screenWheel, el valor a mandar (pitch 0-16383, mod
    // 0-127; -1 nada; el audio lo recoge al principio del bloque); wheelShown, el último bend global y CC 1 que llegaron a
    // los motores (controlador, asignaciones, pantalla y .mid), para dibujarlas
    std::array<std::atomic<int>, MidiLearn::wheelCount> screenWheel { -1, -1 };
    PadHand padHand;         // altura y nivel del pad X/Y (UI/XyPad.h)
    TouchFingers touchFingers;            // los dedos del panel táctil sobre él (UI/TouchpadPlayer.h)
    TouchHands touchHands;                // y las notas que tocan
    // Lo que el pad a la vista dice de ellos: con SNAP van de nota en nota; el motor tiene una sola voz; Y es el nivel
    std::atomic<bool> touchSnaps { false }, touchSingleVoice { false }, touchMovesLevel { true };
    const void* touchpadOwner = nullptr;  // el pad que recibe el panel táctil; solo del hilo de mensajes
    int padEngine = -1;        // el motor del último bloque; -1, ninguno aún
    const char* soundingPad = nullptr; // el nivel del pad que sonaba en él; nulo, ninguno
    int padWheel = 8192;       // último pitch bend mandado por sendPadBend
    bool padRangeOpen = false; // con el rango abierto a 24 semitonos
    std::array<std::atomic<int>, MidiLearn::wheelCount> wheelShown { 8192, 0 };
    bool lastChordFirst = true;
    juce::MidiBuffer splitHead = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }(),  // processBlock partido en un CC 120
                     splitTail = [] { juce::MidiBuffer b; b.ensureSize (4096); return b; }();
    // Volumen del MIDI Music Player (ganancia lineal, 0-1). Solo mientras el reproductor está abierto: al abrirlo toma el
    // guardado en config.settings (midiPlayerVolume) y al cerrarlo (o el editor) vuelve a 1, sin tocar el guardado
    std::atomic<float> playerVolume { 1.0f };
    float lastPlayerVolume = 1.0f; // hilo de audio

    // Botones de transporte por MIDI learn (MidiLearn::actionRecord/Stop/Play): el hilo de audio los marca y aquí se
    // ejecutan en el hilo de mensajes (crean y cierran ficheros). 50 Hz: hasta 20 ms desde el CC. Tras sessionTransport:
    // se destruye antes que él
    void pollActions()
    {
        if (midiLearn.takeAction (MidiLearn::actionRecord))
        {
            if (sessionTransport.isRecording()) sessionTransport.stopRecording();
            else sessionTransport.startRecording (SessionTransport::newRecordingFile(), getDisplayBpm());
        }
        if (midiLearn.takeAction (MidiLearn::actionStop))
            sessionTransport.stop();
        if (midiLearn.takeAction (MidiLearn::actionPlay))
        {
            if (sessionTransport.isPlaying()) sessionTransport.pause();
            else sessionTransport.play();
        }
        if (midiLearn.takeAction (MidiLearn::actionRevoke))
            agentSession.revoke ("Control taken back (MIDI), agent session closed.");
        if (midiLearn.takeAction (MidiLearn::actionFm1Panic))
            fm1Panic();
        // VL-1: botonera por MIDI learn (mismo orden que VL1Calculator::keyReset..keyOneKey), teclas de la calculadora
        // tocadas en CAL y el ritmo elegido con RHYTHM + tecla (al parámetro, que el motor ya está tocando)
        for (int k = MidiLearn::actionVl1Reset; k <= MidiLearn::actionVl1OneKey; ++k)
            if (midiLearn.takeAction (k))
                vl1Key (VL1Calculator::keyReset + (k - MidiLearn::actionVl1Reset));
        if (midiLearn.takeAction (MidiLearn::actionVl1Adsr))
            setVl1Adsr (! vl1Adsr);
        for (int key; (key = vl1.popCalcKey()) >= 0;)
            vl1Calc.input (key);
        if (const auto r = vl1.rhythmPicked.exchange (-1); r >= 0)
            if (auto* prm = apvts.getParameter ("vl1Rhythm"))
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r + 1)));
        if (vl1.rhythmEnded.exchange (false)) // el ritmo acabó con la melodía grabada
            if (auto* prm = apvts.getParameter ("vl1Rhythm"))
                prm->setValueNotifyingHost (prm->convertTo0to1 (0.0f));
        if (midiLearn.takeAction (MidiLearn::actionVl1RhythmRun))
            toggleVl1Rhythm();
        syncPresetLearn(); // asignaciones de MIDI learn del preset <-> su propiedad "midiMap"
        // Play reanuda el último ritmo que sonó (elegido con el selector, RHYTHM + tecla o un preset)
        if (const auto running = juce::roundToInt (params.vl1Rhythm->load()); running > 0)
            vl1LastRhythm = running;
        // mandos del panel del FM-1 asignados a un CC (MidiLearn::handleFm1): al aparato
        for (int k = 0; k < 14; ++k)
            if (const auto down = midiLearn.fm1KeyState[(size_t) k].exchange (-1); down >= 0)
                fm1Engine.panel ({ fm1::PanelAction::Key, (uint8_t) k, down });
        for (int e = 0; e < 7; ++e)
            if (const auto clicks = midiLearn.fm1Clicks[(size_t) e].exchange (0); clicks != 0)
            {
                fm1Engine.panel ({ fm1::PanelAction::Enc, (uint8_t) e, clicks });
                fm1EncFromMidi[(size_t) e].fetch_add (clicks); // (el encoder de la interfaz gira lo mismo)
            }
        if (const auto v = midiLearn.fm1MasterValue.exchange (-1); v >= 0)
        {
            fm1Engine.panel ({ fm1::PanelAction::Adc, 4, v });
            fm1MasterFromMidi.store (v); // (la perilla de la interfaz lo sigue)
        }
        agentSession.tick(); // caducidad, señal de vida y notas del usuario mientras el agente tiene el control
    }
    struct ActionPoll : juce::Timer { std::function<void()> tick; void timerCallback() override { tick(); } };
    ActionPoll actionPoll;
    EasterEgg easterEgg;
    APVTS apvts;
    PresetManager presetManager;
    MidiLearn midiLearn;
    PerfMacros perfMacros; // macros de interpretación (Params/PerfMacros.h); attach() en el constructor
    UndoHistory undoHistory; // tras apvts: se destruye (y se desengancha) antes que él

    // Control por agente (Agent/AgentServer.h): nullptr = desactivado, sin hilo, socket ni fichero. Declarado tras apvts,
    // presetManager y undoHistory: se destruye (y se para) antes que ellos. Hilo de mensajes
    bool isAgentEnabled() const { return agentServer != nullptr; }
    int agentPort() const { return agentServer != nullptr ? agentServer->getPort() : 0; }
    int agentClients() const { return agentServer != nullptr ? agentServer->connectedClients() : 0; }
    bool setAgentEnabled (bool on, bool persist = true)
    {
        if (on && agentServer == nullptr)
        {
            if (agentTap == nullptr) // se crean una vez y no se liberan hasta destruir el procesador (ver Agent/AudioTap.h)
                agentTap = std::make_unique<AudioTap> (getSampleRate());
            if (agentScheduler == nullptr)
                agentScheduler = std::make_unique<AgentScheduler>();
            agentServer = std::make_unique<AgentServer> (AgentServer::Host { apvts, presetManager, undoHistory, JucePlugin_VersionString,
                                                                              keyboardState, *agentTap, *agentScheduler,
                                                                              [this] { requestPanic(); }, agentSession,
                                                                              [this] (const juce::var& r, juce::String& e) { return renderStems (r, e); },
                                                                              [this] { return renderStatus(); }, [this] { cancelStems(); } });
            if (agentServer->start())
            {
                agentTapActive.store (agentTap.get(), std::memory_order_release);
                agentSchedulerActive.store (agentScheduler.get(), std::memory_order_release);
            }
            else
                agentServer.reset();
        }
        else if (! on)
        {
            agentSession.revoke ("Agent control turned off, agent session closed.");
            agentTapActive.store (nullptr, std::memory_order_release);
            agentServer.reset();
        }
        if (persist)
            if (auto config = openConfig())
            {
                config->setValue ("agentControl", on);
                config->saveIfNeeded();
            }
        return isAgentEnabled() == on;
    }
    std::unique_ptr<AudioTap> agentTap;            // salida reciente para el agente (F3); nullptr hasta la primera activación
    std::atomic<AudioTap*> agentTapActive { nullptr }; // lo que lee processBlock: nulo con el control desactivado
    // Notas de play del agente (S2). Publicado desde la primera activación y no se retira al desactivar: el stop del
    // servidor le manda cancelar y el hilo de audio debe recibirlo para soltar las notas que sonaban. Después queda
    // ocioso (comprobar su cola vacía por bloque: dos cargas atómicas)
    std::unique_ptr<AgentScheduler> agentScheduler;
    std::atomic<AgentScheduler*> agentSchedulerActive { nullptr };
    // Cesión del transporte al agente (Agent/AgentSession.h). Existe siempre (sin agente, inactiva); antes que el servidor:
    // se destruye después que él
    AgentSession agentSession;
    // Tras tap, planificador y sesión: se destruye antes que ellos (su stop manda cancelar al planificador)
    std::unique_ptr<AgentServer> agentServer;

    // Render de pistas de un .mid (Transport/StemRenderer.h): uno a la vez, con sus propias instancias del procesador; vive
    // con este procesador (sigue aunque se cierre el editor). Hilo de mensajes. Definidas tras StemRenderer.h
    juce::var renderStems (const juce::var& request, juce::String& error);
    juce::var renderStatus();
    void cancelStems();
    std::shared_ptr<StemRenderer> stemRenderer; // shared_ptr: se crea donde la clase está completa
    juce::var lastStemResult;

private:
    // Silencio inmediato: corta voces sin release y vacía todos los estados con memoria (colas de echo, reverb, chorus,
    // soporte, oversampling y theremin). Hilo de audio.
    // PANIC: silencio total desde este bloque. Todos los motores y efectos vuelven a reposo (sus reset ya se usan en este
    // hilo al cambiar de motor o encender un efecto), el transporte se pone en pausa, se descartan las notas del agente y los
    // ritmos que suenan solos (Drum Machine, Omnichord, VL-1, ANS con Hold) quedan parados hasta la siguiente nota (Drum
    // Machine, Omnichord y VL-1: también hasta que se elige otro ritmo, o Play; solo el motor activo: otro motor no los deja
    // parados para cuando se elijan). ARP (también el enclavado) y SEQ sueltan sus notas y esperan a la siguiente tecla; el
    // MIDI Music Player queda en pausa. FM-1: su firmware puede seguir tocando lo suyo (bucles, secuencias); para eso está
    // el PANIC de su display, que lo reinicia. Lo que se toca
    // con un control mantenido (Theremin, monitor de entrada) vuelve a sonar en cuanto llega su señal
    void panic()
    {
        silencePad ("padY");
        silencePad ("thereminVolume");
        padHand.reset();
        touchHands.forgetNotes();
        allVoicesOff();
        keyboardState.allNotesOff (0); // suelta también las teclas pulsadas en pantalla
        agentSession.revokeRequested.store (true); // PANIC también cierra la sesión del agente (AgentSession::tick)
        theremin.reset();
        const auto engineNow = (int) params.engine->load();
        vl1.reset();
        if (engineNow == 2)
            vl1.stopRhythm (params);
        stylophone.reset();
        omnichord.reset();
        if (engineNow == 4)
            omnichord.stopRhythm();
        drumMachine.reset();
        if (engineNow == 5)
            drumMachine.stopRhythm();
        fmEngine.reset();
        chipEngine.reset();
        polivoks.reset();
        minimoog.reset(); ddspEngine.reset();
        aelita.reset();
        alisa.reset();
        bassStation.reset();
        ansEngine.reset();
        ansEngine.stopHold();
        mdEngine.reset();
        mdEngine.settleOutput();
        snesEngine.reset();
        snesEngine.settleOutput();
        n64Engine.reset();
        oplEngine.reset();
        mt32Engine.reset();
        gusEngine.reset();
        fm1Engine.reset();
        flanger.reset();
        freqShifter.reset();
        leslie.reset();
        spring.reset();
        underwater.reset();
        sessionTransport.pauseFromAudioThread();
        if (auto* scheduler = agentSchedulerActive.load (std::memory_order_acquire))
            scheduler->reset(); // notas programadas por play: fuera, y se sueltan las que sonaban
        arp.reset();
        sequencer.reset();
        noteScale.reset();
        equalizer.reset();
        ampSim.reset();
        transient.reset();
        deEsser.reset();
        monoBassZ = {};
        compressor.reset();
        limiter.reset();
        vocoder.reset();
        crushHeld = {};
        formant.reset();
        phaserState = {};
        echo.reset();
        toneState = {};
        for (auto& b : bbd) b.reset();
        reverb.reset();
        chorus.reset();
        media.reset();
        if (tubeOversampling != nullptr)
            tubeOversampling->reset();
        dcState = {};
    }

    // Válvula: y = (tanh(g·x + B) - tanh(B)) · comp. B desplaza el punto de trabajo (asimetría -> armónicos pares);
    // restar tanh(B) quita el DC estático y el DC blocker el dinámico. comp normaliza para que una señal de pico 0,3
    // salga con pico ~0,3 a cualquier drive.
    void processTube (juce::AudioBuffer<float>& buffer)
    {
        const auto on = params.tubeOn->load() > 0.5f;
        if (on && ! tubeWasOn)
        {
            tubeOversampling->reset();
            dcState = {};
        }
        tubeWasOn = on;

        if (! on)
            return;

        const auto g = juce::Decibels::decibelsToGain (params.tubeDrive->load());
        const auto B = params.tubeBias->load();
        const auto offset = std::tanh (B);
        const auto comp = 0.3f / (0.5f * (std::tanh (0.3f * g + B) - std::tanh (-0.3f * g + B)));

        auto shape = [&] (float* data, size_t n)
        {
            for (size_t i = 0; i < n; ++i)
                data[i] = (std::tanh (g * data[i] + B) - offset) * comp;
        };

        // Por trozos de como mucho maxBlockSize (el tamaño con el que se preparó el sobremuestreo), como AmpSim: un bloque
        // mayor que el anunciado sigue sobremuestreado, con el mismo retardo y el estado de los filtros al día (antes iba
        // sin sobremuestreo, con aliasing y sin el retardo que sí cuenta la latencia)
        juce::dsp::AudioBlock<float> all (buffer);
        const auto total = buffer.getNumSamples(), step = juce::jmax (1, maxBlockSize);
        for (int off = 0; off < total; off += step)
        {
            auto block = all.getSubBlock ((size_t) off, (size_t) juce::jmin (step, total - off));
            auto up = tubeOversampling->processSamplesUp (block);
            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
                shape (up.getChannelPointer (ch), up.getNumSamples());
            tubeOversampling->processSamplesDown (block);
        }

        // DC blocker: y[n] = x[n] - x[n-1] + R·y[n-1]
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            auto& [x1, y1] = dcState[(size_t) ch];
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const auto x = data[i];
                y1 = x - x1 + dcCoef * y1;
                x1 = x;
                data[i] = y1;
            }
        }
    }

    void pushToScope (const juce::AudioBuffer<float>& buffer)
    {
        const auto numChannels = buffer.getNumChannels();
        if (numChannels == 0)
            return;

        auto pos = scopeWritePos.load (std::memory_order_relaxed);

        const auto* l = buffer.getReadPointer (0);
        const auto* r = buffer.getReadPointer (numChannels > 1 ? 1 : 0);
        for (int i = 0; i < buffer.getNumSamples(); ++i, ++pos)
        {
            scopeLeft[(size_t) (pos & (scopeSize - 1))].store (l[i], std::memory_order_relaxed);
            scopeRight[(size_t) (pos & (scopeSize - 1))].store (r[i], std::memory_order_relaxed);
        }

        scopeWritePos.store (pos, std::memory_order_release);
    }

    Params params;
    VoiceManager synth { params.randomClock }, monoSynth { params.randomClock }; // Engines/VoiceManager.h: anotan la posición de cada note-on
    MonoNoteFilter monoFilter;
    bool lastMono = false, lastPara = false;
    int lastVoiceMode = -1; // Voice Mode del bloque anterior (cambio de modo: se corta lo que sonaba)
    // Paraphonic: las envolventes de amplitud y de filtro compartidas (mismos parámetros y curva que las de la voz). Cada note-on
    // las redispara desde su nivel (como el redisparo de Mono); el último note-off las suelta
    SynthEnvelope paraAmpEnv, paraFilterEnv;
    int paraKeys = 0, paraKeyNote = 60;
    VoiceManager paraSynth { params.randomClock }; // la voz del bus parafónico (filtro y VCA únicos), creada en el constructor

    void renderParaEnvelopes (const juce::MidiBuffer& midi, int numSamples)
    {
        const auto analogCurve = (int) params.envCurve->load() == 1;
        paraAmpEnv.setParameters ({ params.attack->load(), params.decay->load(), params.sustain->load(), params.release->load() }, analogCurve);
        paraFilterEnv.setParameters ({ params.filterAttack->load(), params.filterDecay->load(), params.filterSustain->load(),
                                       params.filterRelease->load() }, analogCurve);
        const auto n = juce::jmin (numSamples, (int) params.paraAmp.size());
        int pos = 0;
        const auto runTo = [&] (int end)
        {
            for (; pos < end; ++pos)
            {
                params.paraAmp[(size_t) pos] = paraAmpEnv.getNextSample();
                params.paraFilter[(size_t) pos] = paraFilterEnv.getNextSample();
            }
        };
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            runTo (juce::jlimit (0, n, m.samplePosition)); // el evento cuenta desde su muestra (como en las voces)
            if (msg.isNoteOn())
            {
                ++paraKeys;
                paraKeyNote = msg.getNoteNumber(); // la que sigue el filtro único (Key Track), desde el bloque siguiente
                paraAmpEnv.noteOn();
                paraFilterEnv.noteOn();
            }
            else if (msg.isNoteOff() || msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                paraKeys = msg.isNoteOff() ? juce::jmax (0, paraKeys - 1) : 0;
                if (! msg.isNoteOff()) // como el gestor de voces: All Notes Off suelta también los pedales
                    paraSustain = paraSostenuto = false;
                releaseParaIfFree();
            }
            // Pedales (fase 5): con el sustain pisado, o con el sostenuto pisado cuando había teclas, la envolvente común no se
            // suelta con la última tecla, sino al levantar el pedal (las voces de esas notas las retiene el gestor de voces)
            else if (msg.isSustainPedalOn())
                paraSustain = true;
            else if (msg.isSustainPedalOff())
            {
                paraSustain = false;
                releaseParaIfFree();
            }
            else if (msg.isSostenutoPedalOn())
                paraSostenuto = paraKeys > 0;
            else if (msg.isSostenutoPedalOff())
            {
                paraSostenuto = false;
                releaseParaIfFree();
            }
        }
        runTo (n);
    }
    // Duophonic: la tecla más aguda pulsada en cada muestra del bloque (-1 sin teclas), para Osc 2
    std::bitset<128> duoHeld;
    void renderDuoHigh (const juce::MidiBuffer& midi, int numSamples)
    {
        const auto n = juce::jmin (numSamples, (int) params.duoHigh.size());
        const auto highest = [this] { for (int k = 127; k >= 0; --k) if (duoHeld[(size_t) k]) return (float) k; return -1.0f; };
        auto current = highest();
        int pos = 0;
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            for (const auto end = juce::jlimit (0, n, m.samplePosition); pos < end; ++pos)
                params.duoHigh[(size_t) pos] = current;
            if (msg.isNoteOn()) duoHeld.set ((size_t) msg.getNoteNumber());
            else if (msg.isNoteOff()) duoHeld.reset ((size_t) msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) duoHeld.reset();
            current = highest();
        }
        for (; pos < n; ++pos)
            params.duoHigh[(size_t) pos] = current;
    }

    void releaseParaIfFree()
    {
        if (paraKeys == 0 && ! paraSustain && ! paraSostenuto)
        {
            paraAmpEnv.noteOff();
            paraFilterEnv.noteOff();
        }
    }
    bool paraSustain = false, paraSostenuto = false; // pedales vistos por las envolventes comunes de Paraphonic
    double stackLastHz = 0.0; // Unison: nota recordada antes de la pila (el glide de las 8 voces parte de ella)
    Theremin theremin;
    bool thereminWasOn = false;
    VL1 vl1;
    VL1Calculator vl1Calc; // modo CAL del VL-1 (hilo de mensajes)

    // Transporte de los ritmos con Sync: el del host. Parado y con Free run, uno propio a su tempo, para tocar o
    // escuchar un ritmo sin poner en marcha el host. El VL-1 cuenta desde ppq: vuelve a 0 cada vez que su ritmo
    // arranca, y espera en 0 mientras está parado (PANIC, o el final de la melodía) para reanudarse desde el principio
    StepClock::Transport rhythmTransport (const Arpeggiator::HostTime& host, int numSamples)
    {
        const auto isVl1Running = params.vl1Rhythm->load() > 0.5f;
        const auto startsVl1 = isVl1Running && ! wasVl1Running;
        wasVl1Running = isVl1Running;
        const auto runsFree = ! host.playing && host.bpm.has_value() && params.rhythmFree->load() > 0.5f;
        const auto isVl1Halted = vl1.rhythmStoppedShown.load (std::memory_order_relaxed);
        if (! runsFree || startsVl1 || isVl1Halted)
            freeRhythmBeats = 0.0;
        if (! runsFree)
            return { host.bpm, host.ppq, host.playing };
        const StepClock::Transport own { host.bpm, freeRhythmBeats, true, true };
        freeRhythmBeats += *host.bpm / 60.0 * numSamples / getSampleRate();
        return own;
    }
    double freeRhythmBeats = 0.0; // negras desde que corre libre (hilo de audio)
    bool wasVl1Running = false;
    bool vl1Adsr = false;  // selector de sonido del VL-1 en ADSR (hilo de mensajes)
    bool vl1WasOn = false;
    Stylophone stylophone;
    bool styloWasOn = false;
    Omnichord omnichord;
    bool omniWasOn = false;
    DrumMachine drumMachine;
    std::atomic<bool> paiaSave { true }; // PAiA 3750: interruptor SAVE (getStateInformation guarda su memoria con él en ON)

    // Lo que las teclas de la DMX necesitan del plugin. Parar y arrancar son sus dos parámetros, como en los demás kits
    struct DmxHost : DmxSeq::ConsoleHost
    {
        explicit DmxHost (KoniSynthProcessor& processor) : koni (processor) {}

        DmxSeq::Player::Selection selection() const override
        {
            return { juce::roundToInt (koni.params.dmxSequence->load()) - 1,
                     juce::roundToInt (koni.params.dmxSong->load()) - 1 };
        }
        void select (DmxSeq::Player::Selection wanted) override
        {
            setParameter ("dmxSong", (float) (wanted.song + 1));
            setParameter ("dmxSequence", (float) (wanted.sequence + 1));
        }
        bool isHalted() const override { return koni.isDrumRhythmStopped(); }
        void resume() override
        {
            koni.resumeDrumRhythm();
            // El audio lo confirma en el bloque siguiente. Hasta entonces, la consola ya lo cuenta en marcha
            koni.drumMachine.rhythmStoppedShown.store (false, std::memory_order_relaxed);
        }
        int tempo() const override { return juce::roundToInt (koni.params.drumTempo->load()); }
        void setTempo (int beatsPerMinute) override { setParameter ("drumTempo", (float) beatsPerMinute); }
        void strike (int drum) override { koni.drumMachine.touchDmxKey (drum); }
        void beep() override { koni.drumMachine.beepDmx(); }
        void memoryChanged() override { koni.publishDmxMemory(); }

    private:
        void setParameter (const char* id, float value)
        {
            auto* parameter = koni.apvts.getParameter (id);
            const auto normalised = parameter->convertTo0to1 (value);
            if (parameter->getValue() == normalised)
                return;
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (normalised);
            parameter->endChangeGesture();
        }

        KoniSynthProcessor& koni;
    };
    DmxHost dmxHost { *this };
    DmxSeq::Console dmxConsole { drumMachine.dmxPlayer, dmxHost };
    std::atomic<bool> isDmxMemoryLoaded { false }; // la lee prepareToPlay, quizá en otro hilo
    bool isDmxMemoryUnsaved = false;
    juce::Time dmxMemoryTime; // fecha del fichero que se leyó o se escribió
    bool drumWasOn = false;
    FmEngine fmEngine;
    bool fmWasOn = false;
    ChipEngine chipEngine;
    bool chipWasOn = false;
    PolivoksEngine polivoks;
    MinimoogEngine minimoog;
    AelitaEngine aelita;
    bool aelitaWasOn = false;
    AlisaEngine alisa;
    bool alisaWasOn = false;
    BassStationEngine bassStation;
    bool bassStationWasOn = false;
    DdspEngine ddspEngine;
    bool pvWasOn = false;
    AnsEngine ansEngine;
    bool ansWasOn = false;
    MegaDriveEngine mdEngine;
    bool mdWasOn = false;
    SnesEngine snesEngine;
    bool snesWasOn = false;
    N64Engine n64Engine;
    OplEngine oplEngine;
    bool n64WasOn = false, oplWasOn = false, mt32WasOn = false, gusWasOn = false, fm1WasOn = false, mmWasOn = false, ddspWasOn = false;
    Mt32Engine mt32Engine;
    GusEngine gusEngine;
    Fm1Engine fm1Engine; // (su hilo se para en su destructor)
    bool fm1Tried = false; // se intentó arrancar el firmware con el motor elegido (Rescan lo repite)
    std::atomic<int> ddspFound { 0 }, ddspWanted { 0 }; // variantes de los modelos: las que hay y la elegida
    bool ddspBuilt = false; // se intentó leer la carpeta de modelos DDSP (una vez; Rescan lo repite)
    juce::String ddspStatus; // protegido por sampleInfoLock
    bool gusBuilt = false; // se intentó leer la carpeta de patches (una vez; Rescan lo repite)
    bool tr909RomsBuilt = false; // se intentó leer la carpeta de ROM del TR-909 (una vez; Rescan lo repite)
    juce::String tr909RomStatus; // protegido por sampleInfoLock
    bool tr727RomsBuilt = false; // ídem, TR-727
    juce::String tr727RomStatus; // protegido por sampleInfoLock
    bool tr707RomsBuilt = false; // ídem, TR-707
    juce::String tr707RomStatus; // protegido por sampleInfoLock
    bool dmxRomsBuilt = false;   // ídem, DMX
    juce::String dmxRomStatus;   // protegido por sampleInfoLock
    bool sdsvRomsBuilt = false;  // ídem, SDS-V
    juce::String sdsvRomStatus;  // protegido por sampleInfoLock
    double mt32Rate = 0.0;
    // rebuildMt32, rebuildGus y startFm1: los llaman prepareToPlay (algunos hosts lo hacen fuera del hilo de mensajes) y el
    // temporizador; como updateConsoleSources con consoleSourcesLock, no deben solaparse
    juce::CriticalSection engineLoadLock;
    int mt32BuiltModel = -1, mt32BuiltQueue = 0, mt32BuiltRom = 0; // con qué se construyó la máquina: si cambian, se reconstruye
    juce::String mt32Status; // protegido por sampleInfoLock
    juce::String gusStatus;  // protegido por sampleInfoLock
    juce::String fm1StartError; // protegido por sampleInfoLock
    // memoria del aparato (Fm1Engine: lo que el firmware guardó en su flash) en Base64, preset y proyecto; vacía: la del fichero
    static constexpr const char* fm1MemoryProp = "fm1Memory";
    static constexpr const char* fm1FirmwareProp = "fm1Firmware"; // ruta del .fwsc (preset y proyecto); vacía: el primero
    juce::String fm1StartedChoice; // la ruta con la que arrancó (para rearrancar si el estado trae otra)
    juce::String fm1StartedMemory; // y la memoria (fm1MemoryProp), o la última que publicó la máquina
public:
    std::atomic<int> fm1MasterFromMidi { -1 }; // MASTER del FM-1 movido por un CC (la interfaz lo recoge); -1 nada
    std::array<std::atomic<int>, 7> fm1EncFromMidi {}; // clics de cada encoder movido por un CC, sin recoger por la interfaz
private:
    juce::StringArray gusPatchNames; // nombres por índice del banco; protegido por sampleInfoLock
    AnsSlot ansSlot;
    MacroSlot chipMacroSlot, mdMacroSlot, snesMacroSlot;
    std::array<juce::int64, 3> macroHash { -1, -1, -1 };
    juce::String ddspLyricsSource;     // de lo que salió la letra publicada
    juce::uint64 ddspLyricsCount = 0;  // letras publicadas
    bool wasRolling = false;           // hilo de audio: el host o el transporte propio, en el bloque anterior
    int ansShown = -1;
    juce::int64 ansUserHash = 0;
    std::atomic<int> ansVersion { 0 };
    BbdFlanger flanger;
    FrequencyShifter freqShifter;
    LeslieSpeaker leslie;
    SpringReverb spring;
    Equalizer equalizer;
    bool eqWasOn = false;
public:
    Compressor compressor; // público: el diálogo lee sus medidores
    Limiter limiter;
    DeEsser deEsser; // público como el compresor: la UI puede leer su reducción
private:
    TransientShaper transient;
    AmpSim ampSim;
    bool ampWasOn = false;
    bool transWasOn = false, compWasOn = false, limWasOn = false, deessWasOn = false;
    // Mono Bass (OUTPUT): dos secciones de paso alto en el lado
    Eq::Coeffs monoBassC;
    std::array<std::array<double, 2>, 2> monoBassZ {};
    float monoBassFreqLast = -1.0f;
    bool monoBassWasOn = false;
    // Latencia total (muestras): sobremuestreo del ampli (encendido) + anticipación del limitador
    int currentLatency() const
    {
        const auto amp = params.ampOn != nullptr && params.ampOn->load() > 0.5f ? ampSim.latency() : 0;
        // Sobremuestreo IIR de la válvula (2x) y del motor Polivoks (4x): JUCE da su retardo de fase a frecuencia muy baja
        // (juce_Oversampling.cpp:285-289), el que interesa para alinear pistas; redondeado a muestras enteras
        const auto tube = params.tubeOn->load() > 0.5f && tubeOversampling != nullptr ? (int) std::lround (tubeOversampling->getLatencyInSamples()) : 0;
        const auto pv = (int) params.engine->load() == 8 ? polivoks.latency() : 0;
        // FM-1: la cola del emulador por delante del audio (30 ms por defecto) y su remuestreador
        const auto fm1 = (int) params.engine->load() == 16 ? fm1Engine.latencySamples (getSampleRate()) : 0;
        return amp + tube + pv + fm1 + currentLookahead();
    }
    // Latencia del limitador (muestras): solo con el limitador encendido y la anticipación activa
    int currentLookahead() const
    {
        static constexpr double ms[] = { 0.0, 1.0, 2.0, 5.0 };
        if (params.limOn == nullptr || params.limOn->load() < 0.5f) return 0;
        return Limiter::lookaheadSamples (ms[juce::jlimit (0, 3, (int) params.limLookahead->load())], getSampleRate());
    }
    bool flangerWasOn = false, fshiftWasOn = false, leslieWasOn = false, springWasOn = false;
    Arpeggiator arp;
    StepSequencer sequencer;
public:
    ChordMemory chordMemory; // Midi/ChordMemory.h; la interfaz lee las teclas pulsadas para Learn
    // Learn de Chord Memory (hilo de mensajes): las teclas pulsadas, como intervalos, a la propiedad "chordLearned" (va con el
    // preset). Devuelve el número de notas aprendidas (0: no había teclas pulsadas, no cambia nada)
    int learnChord()
    {
        const auto held = chordMemory.heldNotes();
        if (held.empty())
            return 0;
        juce::StringArray parts;
        for (size_t i = 0; i < held.size() && i < (size_t) ChordMemory::maxNotes; ++i)
            parts.add (juce::String (held[i] - held.front()));
        apvts.state.setProperty (chordLearnedProp, parts.joinIntoString (","), nullptr);
        refreshChordLearned();
        return parts.size();
    }
    static inline const juce::Identifier chordLearnedProp { "chordLearned" };
    juce::String chordLearnedText { "?" };
    void refreshChordLearned()
    {
        const auto text = apvts.state.getProperty (chordLearnedProp).toString();
        if (text == chordLearnedText)
            return;
        chordLearnedText = text;
        chordMemory.setLearned (ChordMemory::parse (text));
    }
private:
    ScaleQuantizer noteScale; // Transpose y escala de las notas de entrada (pie del teclado)
    Vocoder vocoder;
    bool vocoderWasOn = false;
    FormantFilter formant;
    bool formantWasOn = false;
    float crushPhase = 0.0f;
    struct PhaserChannel { std::array<float, 4> x1 {}, y1 {}; float last = 0.0f; };
    std::array<PhaserChannel, 2> phaserState {};
    double phaserPhase = 0.0;
    std::array<float, 2> crushHeld {};
    std::vector<float> inputMono;
    std::vector<float> inputLeft, inputRight; // la entrada por canal (Input Stereo), con Input Gain
    float lastInputGain = 1.0f;
    SampleSlot sampleSlot, osc2SampleSlot, osc3SampleSlot;
    SampleSlot dpcmSampleSlot, mdSampleSlot, snesSampleSlot, n64SampleSlot; // sample propio de cada motor de consola
    // Lo que Mega Drive, SNES y N64 tocan de esos samples (PCM de 8 bits del DAC, BRR, VADPCM) y las fuentes de fábrica de
    // N64, preparados fuera del hilo de audio (updateConsoleSources) con la clave de lo último publicado
    DataSlot<MegaDriveEngine::DacSource> mdDacSlot;
    DataSlot<SnesEngine::UserSource> snesUserSlot;
    DataSlot<N64Engine::UserSource> n64UserSlot;
    DataSlot<N64Engine::Factory> n64FactorySlot;
    MegaDriveEngine::DacKey mdDacKey;
    SnesEngine::UserKey snesUserKey;
    N64Engine::UserKey n64UserKey;
    N64Engine::FactoryKey n64FactoryKey;
    juce::CriticalSection consoleSourcesLock;

    // Hilo de mensajes (temporizador de 100 ms y prepareToPlay): prepara lo que haya cambiado (sample, Start, Length, Loop,
    // tasa, ADPCM) y lo publica; render lo toma en el bloque siguiente. El sample se lee bajo el cerrojo de su DataSlot (no
    // puede liberarse mientras se codifica). Coste en este hilo, solo al cambiar: hasta ~40 ms con un sample de SNES de 5 s
    // y ~200 ms al reconstruir las fuentes de N64 (medida externa del mismo código cuando iba en el audio)
    void updateConsoleSources()
    {
        const juce::ScopedLock sl (consoleSourcesLock); // (algunos hosts llaman a prepareToPlay desde otro hilo)
        mdDacSlot.collect();
        snesUserSlot.collect();
        n64UserSlot.collect();
        n64FactorySlot.collect();
        if (const auto fk = N64Engine::factoryKey (params); ! (fk == n64FactoryKey))
        {
            n64FactoryKey = fk;
            n64FactorySlot.replace (N64Engine::buildFactory (fk));
        }
        mdSampleSlot.withCurrent ([this] (const SampleData* s)
        {
            if (const auto k = MegaDriveEngine::dacKey (s, params); ! (k == mdDacKey))
            {
                mdDacKey = k;
                mdDacSlot.replace (MegaDriveEngine::buildDac (k));
            }
        });
        snesSampleSlot.withCurrent ([this] (const SampleData* s)
        {
            if (const auto k = SnesEngine::userKey (s, params); ! (k == snesUserKey))
            {
                snesUserKey = k;
                snesUserSlot.replace (k.sample != nullptr ? SnesEngine::buildUserSource (k) : nullptr);
            }
        });
        n64SampleSlot.withCurrent ([this] (const SampleData* s)
        {
            if (const auto k = N64Engine::userKey (s, params); ! (k == n64UserKey))
            {
                n64UserKey = k;
                n64UserSlot.replace (k.sample != nullptr ? N64Engine::buildUserSource (k) : nullptr);
            }
        });
    }
    WavetableSlot wavetableSlot, osc2WavetableSlot, osc3WavetableSlot;
    juce::CriticalSection missingLock;
    std::vector<MissingFile> missing;
    // Tabla cargada en cada slot (wtMain, wtOsc2, wtOsc3), como índice del parámetro (wtNone = sin tabla); -1 = fichero
    std::array<std::atomic<int>, numWavetableSlots> builtInLoaded { -1, -1, -1 };
    static inline const juce::Identifier wtPathProp { "wtPath" }, osc2WtPathProp { "osc2WtPath" }, osc3WtPathProp { "osc3WtPath" };
    WavetableSlot& tableSlot (int which) { return which == wtOsc2 ? osc2WavetableSlot : which == wtOsc3 ? osc3WavetableSlot : wavetableSlot; }
    const WavetableSlot& tableSlot (int which) const { return which == wtOsc2 ? osc2WavetableSlot : which == wtOsc3 ? osc3WavetableSlot : wavetableSlot; }
    std::atomic<float>* tableParam (int which) const { return which == wtOsc2 ? params.osc2WtTable : which == wtOsc3 ? params.osc3WtTable : params.wtTable; }
    static const juce::Identifier& tablePathProp (int which) { return which == wtOsc2 ? osc2WtPathProp : which == wtOsc3 ? osc3WtPathProp : wtPathProp; }
    static const char* tableParamId (int which) { return which == wtOsc2 ? "osc2WtTable" : which == wtOsc3 ? "osc3WtTable" : "wtTable"; }
    juce::CriticalSection sampleInfoLock;
    // Por sample (sourceSample, osc2Sample...): texto para la UI, nota raíz del formato (-1 = desconocida) y bucle propio
    struct SampleInfo { juce::String text; int rootKey = -1; bool hasLoop = false; };
    std::array<SampleInfo, numSampleSlots> sampleInfos;
    static inline const juce::Identifier samplePathProp { "samplePath" }, osc2SamplePathProp { "osc2SamplePath" },
                                         dpcmSamplePathProp { "dpcmSamplePath" }, mdSamplePathProp { "mdSamplePath" },
                                         snesSamplePathProp { "snesSamplePath" }, n64SamplePathProp { "n64SamplePath" },
                                         osc3SamplePathProp { "osc3SamplePath" };
    SampleSlot& slotFor (int which) { return *sampleSlots()[(size_t) juce::jlimit (0, numSampleSlots - 1, which)]; }
    const SampleSlot& slotFor (int which) const { return *const_cast<KoniSynthProcessor*> (this)->sampleSlots()[(size_t) juce::jlimit (0, numSampleSlots - 1, which)]; }
    std::array<SampleSlot*, numSampleSlots> sampleSlots() { return { &sampleSlot, &osc2SampleSlot, &dpcmSampleSlot, &mdSampleSlot, &snesSampleSlot, &n64SampleSlot,
                                                                      &osc3SampleSlot }; }
    static const juce::Identifier& pathPropFor (int which)
    {
        static const std::array<const juce::Identifier*, numSampleSlots> props { &samplePathProp, &osc2SamplePathProp, &dpcmSamplePathProp,
                                                                                 &mdSamplePathProp, &snesSamplePathProp, &n64SamplePathProp,
                                                                                 &osc3SamplePathProp };
        return *props[(size_t) juce::jlimit (0, numSampleSlots - 1, which)];
    }
    static inline const juce::Identifier cabIrPathProp { "cabIrPath" }; // mismo nombre que el atributo del preset
    // Receta de Math Models > Modal (propiedad de texto "modalRecipe", también en los presets; Engines/SynthData.h). El audio lee
    // la última receta válida publicada; una no válida no se publica y su error queda en modalError
    static inline const juce::Identifier modalRecipeProp { "modalRecipe" };
    ModalSlot modalSlot;
    juce::String modalRecipeText { "?" }, modalError; // modalError: protegido por sampleInfoLock
    void refreshModalRecipe()
    {
        const auto text = apvts.state.getProperty (modalRecipeProp).toString();
        if (text == modalRecipeText)
            return;
        modalRecipeText = text;
        juce::String error;
        if (auto recipe = ModalRecipe::parse (text, error))
            modalSlot.replace (std::move (recipe));
        const juce::ScopedLock sl (sampleInfoLock);
        modalError = error;
    }
public:
    // Hilo de mensajes (diálogo Formula...): fija la receta; el error (vacío si es válida) se lee con getModalError
    void setModalRecipe (const juce::String& text) { apvts.state.setProperty (modalRecipeProp, text, nullptr); refreshModalRecipe(); }
    juce::String getModalRecipe() const { return apvts.state.getProperty (modalRecipeProp).toString(); }
    juce::String getModalError() const { const juce::ScopedLock sl (sampleInfoLock); return modalError; }
    // Hilo de mensajes (diálogo Formula...): la onda de Math Models con los parámetros actuales, en una voz propia a 48 kHz
    // (no toca las del sintetizador). gateSamples: muestra en la que se suelta la tecla (Bow y E-Bow)
    static constexpr double mathPreviewRate = 48000.0;
    void renderMathPreview (std::vector<float>& out, double f0, float velocity, int gateSamples)
    {
        if (mathPreviewVoice == nullptr)
        {
            mathPreviewVoice = std::make_unique<SynthVoice> (params, sampleSlot, osc2SampleSlot, osc3SampleSlot, wavetableSlot, osc2WavetableSlot, osc3WavetableSlot, modalSlot);
            mathPreviewVoice->setCurrentPlaybackSampleRate (mathPreviewRate);
        }
        mathPreviewVoice->renderMathPreview (out.data(), (int) out.size(), f0, velocity, gateSamples);
    }
private:
    std::unique_ptr<SynthVoice> mathPreviewVoice;
    // Orden de la cadena de efectos (propiedad de texto "fxOrder", también en los presets: los 6 grupos separados por comas;
    // vacía o no válida = el orden de siempre). El audio lee la copia empaquetada: 4 bits por posición
    static inline const juce::Identifier fxOrderProp { "fxOrder" };
    static constexpr juce::uint32 defaultFxOrder = 0x543210;
    std::atomic<juce::uint32> fxOrderPacked { defaultFxOrder };
    juce::String fxOrderText;
    void refreshFxOrder()
    {
        const auto text = apvts.state.getProperty (fxOrderProp).toString();
        if (text == fxOrderText && fxOrderText.isNotEmpty())
            return;
        fxOrderText = text;
        fxOrderPacked.store (packFxOrder (parseFxOrder (text)), std::memory_order_relaxed);
    }
    static juce::uint32 packFxOrder (const std::array<int, 6>& order)
    {
        juce::uint32 packed = 0;
        for (int slot = 0; slot < numFxGroups; ++slot)
            packed |= (juce::uint32) order[(size_t) slot] << (4 * slot);
        return packed;
    }
    static inline const juce::Identifier tuningSclProp { "tuningScl" }, tuningKbmProp { "tuningKbm" }, tuningNameProp { "tuningName" },
                                         mtsProp { "mtsEsp" };

    static juce::String twelveTet()
    {
        juce::String t = "12-TET\n12\n";
        for (int i = 1; i <= 12; ++i) t << juce::String (i * 100) << ".0\n";
        return t;
    }

    // Estado del host o del proyecto: escala guardada y MTS-ESP (activo por defecto: sin maestro no hace nada)
    void restoreTuning()
    {
        tuning.setMtsEnabled ((bool) apvts.state.getProperty (mtsProp, true));
        const auto scl = apvts.state.getProperty (tuningSclProp).toString();
        if (scl.isEmpty() || tuning.load (scl, apvts.state.getProperty (tuningKbmProp).toString(), apvts.state.getProperty (tuningNameProp).toString()).isNotEmpty())
            tuning.reset();
    }
    juce::String cabIrInfo; // protegido por sampleInfoLock

    // Hilo de mensajes: libera datos retirados y, si la tabla elegida es una incluida distinta de la cargada, la genera
    // (64 fotogramas × 11 niveles: 704 FFT de 2048 puntos, fuera del hilo de audio)
    void timerCallback() override
    {
        for (auto* slot : sampleSlots())
            slot->collect();
        wavetableSlot.collect();
        ampSim.collectIr();
        updateConsoleSources();
        osc2WavetableSlot.collect();
        osc3WavetableSlot.collect();
        ansSlot.collect();
        updateAnsScore();
        chipMacroSlot.collect();
        mdMacroSlot.collect();
        snesMacroSlot.collect();
        mt32Engine.slot.collect();
        gusEngine.slot.collect();
        drumMachine.rom909.collect();
        drumMachine.rom727.collect();
        drumMachine.rom707.collect();
        drumMachine.romDmx.collect();
        drumMachine.romSdsv.collect();
        drumMachine.dmxMemory.collect();
        if (wantsDmxRoms())
            dmxConsole.poll();
        updateDx7Bank();
        for (auto& b : rhythmBanks) b.slot.collect();
        // Ficheros de ritmos de usuario: una vez por segundo, y solo los bancos que puede sonar el motor elegido (antes, los 8
        // bancos, unos 300 ficheros por segundo con cualquier motor y sin editor). Al cambiar de motor o de kit, en ese tic
        if (const auto key = activeRhythmKey(); ++rhythmPollTicks >= 10 || key != rhythmPollKey)
        {
            if (key != rhythmPollKey)
                rhythmSeedTried = {}; // al volver al motor, una nueva oportunidad de sembrar su memoria de fábrica
            rhythmPollKey = key;
            rhythmPollTicks = 0;
            if (wantsDmxRoms() || isDmxMemoryUnsaved)
                syncDmxMemory();
            for (int t = 0; t < (int) UserRhythms::Target::count; ++t)
                if (rhythmTargetActive ((UserRhythms::Target) t))
                    updateUserRhythms ((UserRhythms::Target) t, false);
        }
        if ((int) params.engine->load() == 14 && ((int) params.mt32Model->load() != mt32BuiltModel || (int) params.mt32Queue->load() != mt32BuiltQueue
                                                  || (int) params.mt32Rom->load() != mt32BuiltRom
                                                  || mt32TargetRate() != mt32Rate))
            rebuildMt32(); // solo con el motor elegido: desactivado no carga ROM ni ocupa memoria
        if ((int) params.engine->load() == 15 && ! gusBuilt)
            rebuildGus(); // igual: los patches solo se leen con el Gravis elegido
        if ((int) params.engine->load() == 18 && ! ddspBuilt)
            rebuildDdsp(); // y los modelos, con el DDSP elegido
        ddspSlot.collect();
        ddspLyricsSlot.collect();
        if (wantsTr909Roms() && ! tr909RomsBuilt)
            rebuildTr909Roms(); // y las ROM del TR-909, con ese kit elegido
        if (wantsTr727Roms() && ! tr727RomsBuilt)
            rebuildTr727Roms(); // y las del TR-727
        if (wantsTr707Roms() && ! tr707RomsBuilt)
            rebuildTr707Roms(); // y las del TR-707
        if (wantsDmxRoms() && ! dmxRomsBuilt)
            rebuildDmxRoms(); // y las de la DMX
        if (wantsSdsvRoms() && ! sdsvRomsBuilt)
            rebuildSdsvRoms(); // y las del SDS-V
        if ((int) params.engine->load() == 16)
        {
            if (! fm1Tried)
                startFm1();
            else if (apvts.state.getProperty (fm1FirmwareProp).toString() != fm1StartedChoice)
                rescanFm1(); // un proyecto cargado con otro firmware
            else
            {
                // la memoria del aparato (SAVE): un preset o proyecto que trae otra la carga (reinicia el aparato con ella);
                // si no, la propiedad sigue a la máquina, para que el preset y el proyecto guarden la que tiene. Vacía (presets
                // de fábrica): no se toca la memoria
                const auto wanted = apvts.state.getProperty (fm1MemoryProp).toString();
                const auto now = fm1Engine.memoryBase64();
                if (wanted.isNotEmpty() && wanted != fm1StartedMemory && wanted != now)
                    rescanFm1();
                else if (now.isNotEmpty() && now != wanted)
                {
                    fm1StartedMemory = now;
                    apvts.state.setProperty (fm1MemoryProp, now, nullptr);
                }
            }
        }
        else if (fm1Tried)
        {
            fm1Engine.stop(); // sin el FM-1 elegido, su hilo no gasta CPU ni memoria
            fm1Tried = false;
        }
        updateMacros();
        updateDdspLyrics();
        perfMacros.update();
        updateBuiltInWavetable();
        refreshFxOrder(); // un preset cargado puede traer otro orden de la cadena de efectos
        refreshChordLearned(); // o otro acorde aprendido de Chord Memory
        refreshModalRecipe(); // o otra receta de Modal
        modalSlot.collect();
    }

    // Ritmos de usuario de la caja de ritmos, el Omnichord y el VL-1 (Engines/UserRhythms.h): un banco por motor, se relee
    // si cambia la firma de sus ficheros (tamaño y fecha) y se publica con DataSlot. Hilo de mensajes o prepare. El editor
    // de ritmos llama aquí tras guardar
public:
    void updateUserRhythms (bool force = false)
    {
        for (int t = 0; t < (int) UserRhythms::Target::count; ++t)
            updateUserRhythms ((UserRhythms::Target) t, force);
    }
    void updateUserRhythms (UserRhythms::Target t, bool force)
    {
        auto& b = rhythmBanks[(size_t) t];
        // Primera vez (sin carpeta TR-909): la memoria de fábrica, si la carpeta de ROM tiene el ROM v1.0. La carpeta de ROM
        // (config.settings) solo se lee entonces: esto se llama en cada sondeo de los ficheros
        if (t == UserRhythms::Target::tr909 && ! UserRhythms::folder (t).isDirectory())
            UserRhythms::Tr909Factory::seedIfMissing (tr909RomFolder());
        // El 727 y el 707, desde su ROM de programa (sin carpeta o con la carpeta vacía; la carpeta de ROM solo se lee entonces)
        // Una vez por activación del motor o por carpeta de ROM elegida (sin ROM de programa la carpeta sigue vacía: antes se
        // releía config.settings en cada sondeo)
        if ((t == UserRhythms::Target::tr727 || t == UserRhythms::Target::tr707) && ! rhythmSeedTried[(size_t) t])
        {
            rhythmSeedTried[(size_t) t] = true;
            if (const auto dir = UserRhythms::folder (t); ! dir.isDirectory() || dir.getNumberOfChildFiles (juce::File::findFiles) == 0)
                UserRhythms::Tr727Factory::seedIfMissing (t == UserRhythms::Target::tr707 ? tr707RomFolder() : tr727RomFolder(), t);
        }
        if (t == UserRhythms::Target::tr808 && ! UserRhythms::folder (t).isDirectory()) // y la 808, sus ritmos de fábrica
            UserRhythms::Tr808Factory::seedIfMissing();
        const auto sig = UserRhythms::signature (t);
        if (! force && sig == b.signature && b.slot.current.load() != nullptr)
            return;
        b.signature = sig;
        b.slot.replace (UserRhythms::loadBank (t));
    }
private:
    // Banco DX7: si la ruta del estado cambió (preset, proyecto, deshacer), se relee; si falta o no se puede leer, se avisa
    // (Locate... / Ignore) y la lista queda vacía. Después, la voz elegida por Program Change pasa a la pantalla (dx7Voice)
    void updateDx7Bank()
    {
        dx7ProgramSlot.collect();
        if (const auto path = apvts.state.getProperty (dx7BankProp).toString(); path != dx7BankLoaded)
        {
            std::vector<Dx7Syx::Voice> voices;
            if (path.isNotEmpty())
            {
                const auto file = juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();
                if (file == juce::File() || Dx7Syx::loadVoices (file, voices).isNotEmpty())
                {
                    voices.clear();
                    reportMissing (MissingFile::Kind::dx7Bank, file, file.existsAsFile());
                }
            }
            publishDx7Bank (std::move (voices), path);
        }
        if (const auto n = dx7ProgramPending.exchange (-1); n >= 0 && n < (int) dx7BankVoices.size())
            undoHistory.withoutRecording ([this, n] { setDx7VoiceProperty (n); }); // MIDI: no es un paso de deshacer
    }
    void publishDx7Bank (std::vector<Dx7Syx::Voice> voices, const juce::String& path)
    {
        auto programs = std::make_unique<Dx7Programs>();
        for (const auto& v : voices)
            programs->voices.push_back (Dx7Syx::normalised (v, apvts));
        dx7ProgramSlot.replace (voices.empty() ? nullptr : std::move (programs));
        dx7BankVoices = std::move (voices);
        dx7BankLoaded = path;
        ++dx7BankVersion;
    }
    // "n|NOMBRE" de la pantalla del DX7: n = posición en el banco; 0 si el fichero era una voz suelta
    void setDx7VoiceProperty (int index)
    {
        const auto number = dx7BankVoices.size() == 1 ? 0 : index + 1;
        apvts.state.setProperty ("dx7Voice", juce::String (number) + "|" + dx7BankVoices[(size_t) index].name, nullptr);
    }
    // Hilo de audio: Program Change con el motor FM. Escribe los parámetros ya convertidos (sin reservar memoria; como el
    // MIDI learn, sin gesto: no es un paso de deshacer) antes de que el motor lea el bloque; la pantalla, en el temporizador
    void applyDx7Program (int program)
    {
        const auto* bank = dx7ProgramSlot.current.load (std::memory_order_acquire);
        if (bank == nullptr || program < 0 || program >= (int) bank->voices.size())
            return;
        for (const auto& [p, value] : bank->voices[(size_t) program])
            p->setValueNotifyingHost (value);
        dx7ProgramPending.store (program);
    }
    struct Dx7Programs { std::vector<std::vector<std::pair<juce::RangedAudioParameter*, float>>> voices; };
    DataSlot<Dx7Programs> dx7ProgramSlot;
    std::vector<Dx7Syx::Voice> dx7BankVoices; // hilo de mensajes
    juce::String dx7BankLoaded;
    int dx7BankVersion = 0;
    std::atomic<int> dx7ProgramPending { -1 };

    struct RhythmBank { DataSlot<UserRhythms::Bank> slot; juce::String signature; };
    std::array<RhythmBank, (size_t) UserRhythms::Target::count> rhythmBanks;
    int rhythmPollTicks = 0;
    int rhythmPollKey = -1;
    std::array<bool, (size_t) UserRhythms::Target::count> rhythmSeedTried {};
    // Motor y kit elegidos (cambia -> sondeo inmediato) y bancos que pueden sonar con ellos: el VL-1 y el Omnichord, el suyo;
    // la caja de ritmos, el común (Rhythm Library) y la memoria de su kit (DrumMachine::render: memory808... solo suenan con
    // su kit). Los demás se releen al volver a su motor
    int activeRhythmKey() const { return (int) params.engine->load() * 16 + getDrumKit(); }
    bool rhythmTargetActive (UserRhythms::Target t) const
    {
        using T = UserRhythms::Target;
        switch ((int) params.engine->load())
        {
            case 2: return t == T::vl1;
            case 4: return t == T::omnichord;
            case 5:
            {
                const auto kit = getDrumKit();
                return t == T::drums || (t == T::tr808 && kit == kit808) || (t == T::tr606 && kit == kit606)
                    || (t == T::tr909 && kit == kit909) || (t == T::tr727 && kit == kit727) || (t == T::tr707 && kit == kit707);
            }
            default: return false;
        }
    }
    const UserRhythms::Bank* rhythmBank (UserRhythms::Target t) const // hilo de audio
    {
        return rhythmBanks[(size_t) t].slot.current.load (std::memory_order_acquire);
    }

    // Wavetable incluida elegida y aún no generada: se genera (FFT, fuera del hilo de audio). Temporizador y prepareToPlay:
    // un render offline sin bucle de mensajes (bounce, KoniBench) también la tiene desde el primer bloque
    void updateBuiltInWavetable()
    {
        for (const auto which : { wtMain, wtOsc2, wtOsc3 })
        {
            const auto table = (int) tableParam (which)->load();
            auto& loaded = builtInLoaded[(size_t) which];
            if (table == wtUserFile)
            {
                loaded = -1;
            }
            else if (table != loaded) // None: sin tabla (la capa calla); las incluidas, generadas
            {
                tableSlot (which).replace (table == wtNone ? nullptr : WavetableData::builtIn (table - 1));
                loaded = table;
            }
        }
    }

    // Letra del DDSP: se vuelve a leer cuando cambian el texto, las correcciones o la pronunciación. Hilo de mensajes o prepare
    void updateDdspLyrics()
    {
        const auto text = apvts.state.getProperty (ddspLyricsProp).toString();
        const auto edits = apvts.state.getProperty (ddspLyricsEditsProp).toString();
        const auto language = juce::roundToInt (params.ddspLyricsLanguage->load());
        const auto source = juce::String (language) + "\n" + edits + "\n" + text;
        if (source == ddspLyricsSource)
            return;
        ddspLyricsSource = source;
        auto score = Ddsp::Lyrics::ScoreWriter::write (text, language, edits);
        score->id = ++ddspLyricsCount;
        ddspLyricsSlot.replace (std::move (score));
    }

    // Macros por frame (Dsp/FrameMacro.h): texto en las propiedades de estado "chipMacros", "mdMacros" y "snesMacros"; se
    // publican interpretadas cuando cambian. Texto con errores: se publica vacío (el editor muestra el error).
    // Hilo de mensajes o prepare
    void updateMacros()
    {
        const std::array<std::pair<const char*, MacroSlot*>, 3> targets { { { chipMacrosProp, &chipMacroSlot },
                                                                             { mdMacrosProp, &mdMacroSlot },
                                                                             { snesMacrosProp, &snesMacroSlot } } };
        for (size_t k = 0; k < targets.size(); ++k)
        {
            const auto text = apvts.state.getProperty (targets[k].first).toString();
            const auto h = text.hashCode64();
            if (h == macroHash[k])
                continue;
            macroHash[k] = h;
            auto set = std::make_unique<MacroSet>();
            if (MacroSet::parse (text, *set).isNotEmpty() || set->empty())
                set.reset();
            targets[k].second->replace (std::move (set));
        }
    }

public:
    static constexpr const char* chipMacrosProp = "chipMacros";
    static constexpr const char* mdMacrosProp = "mdMacros";
    static constexpr const char* snesMacrosProp = "snesMacros";

private:
    // ANS: partitura de fábrica (generada) o del usuario (estado "ansUser", comprimida en base64). Hilo de mensajes o prepare
    void updateAnsScore()
    {
        const auto ansIdx = (int) params.ansScore->load();
        if (ansIdx < 6)
        {
            if (ansIdx != ansShown)
            {
                ansSlot.replace (AnsScore::factory (ansIdx));
                ansShown = ansIdx;
                ++ansVersion;
            }
        }
        else
        {
            const auto text = apvts.state.getProperty (ansUserProp).toString();
            const auto h = text.hashCode64();
            if (ansShown != 6 || h != ansUserHash)
            {
                ansSlot.replace (decodeAnsScore (text));
                ansShown = 6;
                ansUserHash = h;
                ++ansVersion;
            }
        }
    }

public:
    // Carga una wavetable del usuario (cualquier hilo salvo el de audio) y selecciona "User File" en la tabla de 'which'.
    // Devuelve el error o "".
    juce::String loadWavetable (const juce::File& file, int which = wtMain)
    {
        juce::String error;
        auto data = WavetableData::fromFile (file, error);
        if (data == nullptr)
            return error;
        tableSlot (which).replace (std::move (data));
        builtInLoaded[(size_t) which] = -1;
        apvts.state.setProperty (tablePathProp (which), file.getFullPathName(), nullptr);
        if (auto* p = apvts.getParameter (tableParamId (which)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) wtUserFile));
        return {};
    }

    // Copia de los fotogramas de nivel 0 para dibujarlos (hilo de mensajes): hasta maxFrames fotogramas, cada uno con 'points' puntos
    std::vector<std::vector<float>> getWavetableOverview (int maxFramesToDraw, int points, int which = wtMain) const
    {
        std::vector<std::vector<float>> out;
        tableSlot (which).withCurrent ([&] (const WavetableData* wt)
        {
            if (wt == nullptr)
                return;
            const auto count = juce::jmin (maxFramesToDraw, wt->numFrames);
            for (int k = 0; k < count; ++k)
            {
                const auto f = count > 1 ? (int) std::round ((double) k * (wt->numFrames - 1) / (count - 1)) : 0;
                const auto* t = wt->table (f, 0);
                std::vector<float> frame ((size_t) points);
                for (int i = 0; i < points; ++i)
                    frame[(size_t) i] = t[(size_t) i * WavetableData::frameSize / (size_t) points];
                out.push_back (std::move (frame));
            }
        });
        return out;
    }

    int getSequencerStep() const { return sequencer.uiStep.load(); }

    // ANS (hilo de mensajes)
    AnsScore copyAnsScore() const
    {
        AnsScore copy;
        ansSlot.withCurrent ([&copy] (const AnsScore* d) { if (d != nullptr) copy = *d; });
        return copy;
    }
    int getAnsColumn() const { return ansEngine.playColumn.load(); }
    int getAnsVersion() const { return ansVersion.load(); }
    void setAnsUserScore (std::unique_ptr<AnsScore> score)
    {
        juce::MemoryOutputStream mo;
        {
            juce::GZIPCompressorOutputStream gz (mo, 9);
            gz.write (score->cells.data(), score->cells.size());
        }
        const auto text = mo.getMemoryBlock().toBase64Encoding();
        apvts.state.setProperty (ansUserProp, text, nullptr);
        ansUserHash = text.hashCode64();
        ansSlot.replace (std::move (score));
        ansShown = 6;
        ++ansVersion;
        if (auto* prm = apvts.getParameter ("ansScore"))
            prm->setValueNotifyingHost (prm->convertTo0to1 (6.0f));
    }

    static std::unique_ptr<AnsScore> decodeAnsScore (const juce::String& text)
    {
        auto score = std::make_unique<AnsScore>();
        juce::MemoryBlock block;
        if (text.isEmpty() || ! block.fromBase64Encoding (text))
            return score;
        juce::MemoryInputStream mi (block, false);
        juce::GZIPDecompressorInputStream gz (mi);
        gz.read (score->cells.data(), (int) score->cells.size());
        return score;
    }

    static constexpr const char* ansUserProp = "ansUser";

    juce::String getWavetableName (int which = wtMain) const
    {
        juce::String name;
        tableSlot (which).withCurrent ([&] (const WavetableData* wt) { if (wt != nullptr) name = wt->name; });
        return name;
    }

    // Resumen de la forma de onda del sample para dibujarla: pares (mín, máx) por columna, y duración en muestras / frecuencia
    std::vector<std::pair<float, float>> getSampleOverview (int columns, int& lengthOut, double& rateOut, int which = sourceSample) const
    {
        std::vector<std::pair<float, float>> out;
        lengthOut = 0;
        rateOut = 44100.0;
        slotFor (which).withCurrent ([&] (const SampleData* d)
        {
            if (d == nullptr || columns <= 0)
                return;
            const auto& m = d->levels[0];
            lengthOut = (int) m.size();
            rateOut = d->sampleRate;
            out.resize ((size_t) columns, { 0.0f, 0.0f });
            for (int c = 0; c < columns; ++c)
            {
                const auto from = (size_t) ((double) c * m.size() / columns);
                const auto to = juce::jmax (from + 1, (size_t) ((double) (c + 1) * m.size() / columns));
                float lo = 1.0f, hi = -1.0f;
                for (auto k = from; k < to && k < m.size(); ++k)
                {
                    lo = juce::jmin (lo, m[k]);
                    hi = juce::jmax (hi, m[k]);
                }
                out[(size_t) c] = { lo, hi };
            }
        });
        return out;
    }

private:
    Chorus chorus;
    bool chorusWasOn = false;
    Media media;
    Underwater underwater;
    bool mediaWasOn = false;
    std::atomic<bool> panicRequested { false };
    std::atomic<bool> notesOffRequested { false }; // All Notes Off pendiente tras un bypass o un reset del host
    static inline const juce::Identifier filterQualityProp { "filterQuality" }, ddspMathProp { "ddspMath" };
    std::atomic<int> filterQualityRequested { 0 };
    static inline const juce::Identifier drumSeparateProp { "drumSeparate" };
    std::atomic<bool> isDrumSeparate { false };
    float lastSeparateGain = 1.0f; // ganancia de las salidas separadas en el bloque anterior
    static inline const juce::Identifier satQualityProp { "satQuality" };
    std::atomic<int> satQualityRequested { 0 };

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> echo;
    juce::SmoothedValue<float> echoDelay;
    std::array<float, 2> toneState {}; // 2 = máximo de canales (isBusesLayoutSupported)
    std::array<BbdLine, 2> bbd;        // modo BBD del Echo (Effects/BbdDelay.h)
    float wowPhase = 0.0f, flutterPhase = 0.0f;
    bool echoWasOn = false;
    int echoModeWas = -1;

    std::unique_ptr<juce::dsp::Oversampling<float>> tubeOversampling;
    std::array<std::pair<float, float>, 2> dcState {}; // (x[n-1], y[n-1]) por canal
    float dcCoef = 0.999f;
    int maxBlockSize = 0;
    bool tubeWasOn = false;

    PlateReverb reverb;
    bool ambientWasOn = false;

    float lastGain = 0.5f;
    float lastEngineTrim = 1.0f; // nivel fijo del motor del bloque anterior (lineal; engineTrimDb)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KoniSynthProcessor)
};

#include "Transport/StemRenderer.h" // render de pistas: necesita KoniSynthProcessor completo

// Render de pistas pedido por el agente (render_stems) o por la UI. Hilo de mensajes
inline juce::var KoniSynthProcessor::renderStems (const juce::var& req, juce::String& error)
{
    const juce::File mid (req.getProperty ("mid", juce::var()).toString());
    const juce::File outDir (req.getProperty ("outDir", juce::var()).toString());
    if (! juce::File::isAbsolutePath (mid.getFullPathName()) || ! mid.existsAsFile()) { error = "mid: absolute path of an existing .mid"; return {}; }
    if (! juce::File::isAbsolutePath (outDir.getFullPathName())) { error = "outDir: absolute path of a folder"; return {}; }
    const auto rate = (double) req.getProperty ("sampleRate", 48000.0);
    if (rate != 44100.0 && rate != 48000.0 && rate != 88200.0 && rate != 96000.0) { error = "sampleRate: 44100, 48000, 88200 or 96000"; return {}; }
    juce::FileInputStream in (mid);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in, true)) { error = "not a valid MIDI file: " + mid.getFileName(); return {}; }
    const auto song = PlayAlongSong::analyse (mf);
    juce::MemoryBlock base;
    getStateInformation (base);
    const auto& presets = presetManager.getPresets();
    const auto presetIndex = [&presets] (const juce::var& v) -> int
    {
        if (v.isVoid()) return -1;
        if (v.isInt() || v.isInt64() || v.isDouble()) return juce::isPositiveAndBelow ((int) v, (int) presets.size()) ? (int) v : -2;
        for (size_t i = 0; i < presets.size(); ++i)
            if (presets[i].name == v.toString()) return (int) i;
        return -2;
    };
    const auto fileFor = [&outDir, &mid] (int k, const juce::String& name)
    {
        const auto label = k < 0 ? juce::String ("All tracks") : juce::String (k + 1).paddedLeft ('0', 2) + " " + name;
        return outDir.getChildFile (juce::File::createLegalFileName (mid.getFileNameWithoutExtension() + " - " + label) + ".wav");
    };
    std::vector<StemRenderer::Stem> stems;
    if ((bool) req.getProperty ("multitimbral", false))
        stems.push_back ({ -1, base, presetIndex (req.getProperty ("preset", juce::var())), fileFor (-1, {}) });
    else if (const auto* list = req.getProperty ("tracks", juce::var()).getArray(); list != nullptr && ! list->isEmpty())
        for (const auto& t : *list)
        {
            const auto k = (int) t.getProperty ("track", -1);
            if (! juce::isPositiveAndBelow (k, (int) song->tracks.size())) { error = "track " + juce::String (k) + ": the file has " + juce::String (song->tracks.size()) + " tracks"; return {}; }
            stems.push_back ({ k, base, presetIndex (t.getProperty ("preset", juce::var())), fileFor (k, song->tracks[(size_t) k].name) });
        }
    else
        for (int k = 0; k < (int) song->tracks.size(); ++k)
            stems.push_back ({ k, base, -1, fileFor (k, song->tracks[(size_t) k].name) });
    for (const auto& s : stems)
        if (s.presetIndex == -2) { error = "unknown preset"; return {}; }
    if (stemRenderer == nullptr)
        stemRenderer = std::make_shared<StemRenderer>();
    juce::Array<juce::var> files;
    for (const auto& s : stems) files.add (s.file.getFullPathName());
    lastStemResult = juce::var();
    error = stemRenderer->start (mid, std::move (stems), rate, [this] (const StemRenderer::Result& r)
    {
        auto o = std::make_unique<juce::DynamicObject>();
        o->setProperty ("ok", r.ok);
        o->setProperty ("cancelled", r.cancelled);
        o->setProperty ("message", r.message);
        juce::Array<juce::var> written;
        for (const auto& f : r.files) written.add (f.getFullPathName());
        o->setProperty ("files", written);
        o->setProperty ("seconds", r.seconds);
        lastStemResult = juce::var (o.release());
    }, (bool) req.getProperty ("mix", false) ? outDir.getChildFile (juce::File::createLegalFileName (mid.getFileNameWithoutExtension() + " - Mix") + ".wav") : juce::File());
    if (error.isNotEmpty()) return {};
    auto o = std::make_unique<juce::DynamicObject>();
    if ((bool) req.getProperty ("mix", false))
        files.add (outDir.getChildFile (juce::File::createLegalFileName (mid.getFileNameWithoutExtension() + " - Mix") + ".wav").getFullPathName());
    o->setProperty ("files", files);
    return juce::var (o.release());
}

inline juce::var KoniSynthProcessor::renderStatus()
{
    auto o = std::make_unique<juce::DynamicObject>();
    o->setProperty ("running", stemRenderer != nullptr && stemRenderer->isRunning());
    o->setProperty ("progress", stemRenderer != nullptr ? stemRenderer->progress() : 0.0);
    o->setProperty ("result", lastStemResult);
    return juce::var (o.release());
}

inline void KoniSynthProcessor::cancelStems() { if (stemRenderer != nullptr) stemRenderer->cancel(); }

#include "UI/Skin.h" // antes que cualquier UI: Skin::c() en todos los colores
#include "UI/WheelGate.h" // antes de Widgets: KoniLookAndFeel y los mandos con rueda la consultan
#include "UI/Overlay.h" // antes de Widgets: el menú de parámetro abre "Set value..." en un Overlay
#include "UI/MatrixUi.h" // antes de Widgets: la perilla es destino de las fuentes de la matriz
#include "UI/Widgets.h"
#include "UI/LearnedButton.h" // pulsadores asignables de los paneles
#include "UI/NumpadKeys.h"    // teclas del teclado numérico asignadas
#include "UI/MissingFrame.h" // borde rojo de los botones de cargar cuando faltan ficheros del usuario
#include "UI/SourceTabs.h"
#include "UI/PatchBay.h"
#include "UI/ModSources.h"

#include "UI/Displays.h"
#include "UI/TransportPanel.h"
#include "UI/MidiMusicPlayer.h"
#include "UI/StemRenderPanel.h"
#include "UI/AgentPanel.h"
#include "UI/Arcade.h"
#include "UI/BrandDemo.h"
#include "UI/PlayAlongView.h"
#include "UI/Visualizer.h"

#include "UI/PresetBar.h"
#include "UI/PresetBrowser.h"

#include "UI/StylophonePad.h"
#include "UI/DdspPad.h"

#include "UI/About.h"

#include "UI/SamplePanel.h"

#include "UI/WavetablePanel.h"

#include "UI/FilterView.h"
#include "UI/ModViews.h"
#include "UI/WaveView.h"

#include "UI/SequencerPanel.h"
#include "UI/MathModelPanel.h"

#include "UI/RhythmEditor.h"

#include "UI/AlgorithmDiagram.h" // diagrama de algoritmo de FmPanel y OplPanel
#include "UI/FmPanel.h"
#include "UI/Dx7Panel.h" // panel del motor FM 6-Op con la disposición del DX7
#include "UI/PolivoksPanel.h" // panel del motor Polivoks con la disposición del aparato
#include "UI/PanelSwitch.h"    // interruptor deslizante de los paneles de Theremin y Stylophone
#include "UI/CommonControls.h" // qué controles comunes no actúan en cada motor (ScaleBar, PlayDock)
#include "UI/ScaleBar.h"
#include "UI/TouchpadPlayer.h" // panel táctil sobre los pads X/Y
#include "UI/TouchpadPointer.h" // y el puntero quieto mientras toca (macOS y Linux)
#include "UI/PadControls.h" // opciones y menú comunes a los pads X/Y
#include "UI/XyPad.h"       // el pad, con una cara por tipo de motor:
#include "UI/NoteFace.h"     // los que se tocan por notas
#include "UI/ThereminFace.h" // y el Theremin
#include "UI/ThereminPanel.h"  // panel del motor Theremin con la estética del aparato (tras ModViews: LfoView)
#include "UI/StylophonePanel.h" // paneles 1968 / S-1 / Gen X-2 del motor Stylophone (tras ModViews: StageEnvView)
#include "UI/OmnichordPanel.h"  // paneles OM-27 / OM-84 del motor Omnichord: botones de acorde, placa y ritmos
#include "UI/Vl1Panel.h"        // panel del motor Casio VL-1 con la disposición del aparato (tras Displays: Vl1Display)
#include "UI/ChipPanel.h"       // panel del motor 8-Bit/DPCM con el aspecto de cada consola (tras Vl1Panel: VlLook)
#include "UI/MegaDrivePanel.h"  // panel del motor Mega Drive con el aspecto de la consola (tras ChipPanel: ChipControl)
#include "UI/SnesPanel.h"       // panel del motor SNES con el aspecto de la consola (tras ChipPanel)
#include "UI/N64Panel.h"        // panel del motor N64 con el aspecto de la consola (tras ChipPanel)
#include "UI/MinimoogPanel.h"   // panel del motor Minimoog con la disposición del aparato (tras Vl1Panel: VlLook)
#include "UI/DevicePanel.h"     // base de los paneles de la Aelita y la Alisa (tras Vl1Panel: VlLook)
#include "UI/AelitaPanel.h"     // panel del motor Aelita con la disposición del aparato
#include "UI/AlisaPanel.h"      // panel del motor Alisa: una cara por modelo, 1377 y 1387
#include "UI/BassStationPanel.h" // panel del Novation Bass Station Rack
#include "UI/DdspPanel.h"       // panel del motor DDSP Neural Network (maqueta User/UI/DDSP-ML v3_C)
#include "UI/DdspTabs.h"        // sus cuatro tableros en un módulo con pestañas (tras SourceTabs: paintFolderTab)
#include "UI/Mt32Panel.h"       // panel del motor Roland MT-32 con el frontal del aparato (tras Displays: Mt32Lcd, y ChipPanel)
#include "UI/OplBoardPanel.h"   // panel del motor OPL: la placa de cada modelo (tras ChipPanel: ChipButton, RackSurface)
#include "UI/GusPanel.h"        // panel del motor Gravis UltraSound: la tarjeta (tras Displays: GusDisplay)
#include "UI/DrumKitPanel.h"  // paneles de los kits TR-808, CR-78 y Mini Pops 7 de la Drum Machine

#include "UI/MdPanel.h"
#include "UI/OplPanel.h"
#include "UI/MacroPanel.h"
#include "UI/PerfMacroPanel.h"
#include "UI/EqPanel.h"
#include "UI/MixerPanel.h"
#include "UI/DynamicsPanel.h"
#include "UI/FxViews.h"
#include "UI/MatrixPanel.h"

#include "UI/AnsPanel.h"

#include "UI/SettingsPanel.h"
#include "UI/ControllerSetupPanel.h"
#include "UI/MidiMappingsPanel.h"
#include "UI/DrumSounds.h"     // golpes de cada kit con su nota (tras RhythmEditor: nombres de los carriles)
#include "UI/TouchpadDeviceBox.h" // elegir el panel táctil
#include "UI/TouchpadPanel.h"     // sus zonas en las baterías
#include "UI/TouchpadAreaPanel.h" // y su área en los demás motores

#include "UI/AgentCard.h"
#include "UI/SignalStrip.h" // tras AlgorithmDiagram (portadoras de FM 6-Op y Mega Drive)
#include "UI/PlayDock.h"    // zona PLAY del teclado (arpegiador, secuenciador, Chord Memory): tras SequencerPanel, antes del editor
#include "UI/Editor.h"
#include "UI/MinimalEditor.h" // editor raíz: el completo o MinimalDAW (ventana ligera)

juce::AudioProcessorEditor* KoniSynthProcessor::createEditor() { return new KoniEditorHost (*this); }

// Punto de entrada que JUCE usa tanto para el VST3 como para el Standalone.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KoniSynthProcessor(); }

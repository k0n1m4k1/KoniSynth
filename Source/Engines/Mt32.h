// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Motor Roland MT-32 / CM-32L (1987; síntesis LA: parciales PCM + sintéticos, reverb digital, LCD de 20 caracteres) con Munt
// mt32emu 2.8.3 (LGPL-2.1+, Source/ThirdParty/mt32emu), sin modificar: fidelidad al aparato con sus bugs (desbordamiento del DAC
// de la 1.ª generación, reverb y mensajes del LCD según la ROM). Las ROM (control + PCM) son de Roland y no se incluyen: el usuario
// las deja en una carpeta y se identifican por tamaño y SHA-1 (ROMInfo de Munt); las mitades y los pares Mux se fusionan.
// Salida analógica ACCURATE (filtro de salida del aparato, 48 kHz) convertida a la frecuencia del host.
// Hilos: la máquina se construye en el de mensajes (abrir cuesta ~decenas de ms: tablas y ROM) y se publica por DataSlot; desde
// entonces solo la toca el hilo de audio. El LCD se copia en el audio y la UI lo lee con un contador de secuencia.
// Extraído como cabecera: se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación.
#pragma once

#include <mt32emu.h>

struct Mt32Machine
{
    // Los ArrayFile de Munt apuntan a estos bloques: viven tanto como la máquina
    std::vector<std::unique_ptr<juce::MemoryBlock>> data;
    std::vector<std::unique_ptr<MT32Emu::ArrayFile>> files;
    const MT32Emu::ROMImage* control = nullptr;
    const MT32Emu::ROMImage* pcm = nullptr;
    // Solo el hilo de audio, tras publicarse (DataSlot entrega punteros const)
    mutable MT32Emu::Synth synth;
    mutable std::unique_ptr<MT32Emu::SampleRateConverter> converter;
    juce::String description;
    bool firstGeneration = false, cm32l = false;

    ~Mt32Machine()
    {
        converter.reset();
        synth.close();
        if (control != nullptr) MT32Emu::ROMImage::freeROMImage (control);
        if (pcm != nullptr)     MT32Emu::ROMImage::freeROMImage (pcm);
    }

    // ROM de control por índice del parámetro mt32Rom - 1 (nombres cortos de ROMInfo.cpp de Munt; los pares Mux _a/_b se
    // fusionan en la completa, que da este nombre)
    static constexpr const char* romNames[] = { "ctrl_mt32_1_04", "ctrl_mt32_1_05", "ctrl_mt32_1_06", "ctrl_mt32_1_07", "ctrl_mt32_bluer",
                                                "ctrl_mt32_2_03", "ctrl_mt32_2_04", "ctrl_mt32_2_06", "ctrl_mt32_2_07",
                                                "ctrl_cm32l_1_00", "ctrl_cm32l_1_02", "ctrl_cm32ln_1_00" };

    // Busca y abre una pareja control + PCM. model: 0 = MT-32 (1.ª generación primero), 1 = CM-32L. Si falta el modelo pedido
    // y hay el otro, abre el otro y lo dice en 'report'. rom: 0 = Auto; 1-12 = romNames[rom - 1], que manda sobre el modelo; si
    // no está en la carpeta, Auto y 'report' lo dice. nullptr si no hay pareja válida. queueSize: eventos de la cola MIDI de
    // Munt (parámetro mt32Queue; solo aquí: redimensionarla reserva memoria y la vacía, no se puede en el hilo de audio)
    static std::unique_ptr<Mt32Machine> open (const juce::File& folder, int model, double hostRate, juce::String& report,
                                              MT32Emu::Bit32u queueSize = 1024, int rom = 0)
    {
        using namespace MT32Emu;
        auto m = std::make_unique<Mt32Machine>();
        struct Found { const ROMImage* image; const ROMInfo* info; };
        std::vector<Found> full;
        std::vector<std::pair<File*, const ROMInfo*>> partial;
        for (const auto& f : folder.findChildFiles (juce::File::findFiles, true))
        {
            const auto size = f.getSize();
            if (size != 32768 && size != 65536 && size != 131072 && size != 262144 && size != 524288 && size != 1048576)
                continue;
            auto block = std::make_unique<juce::MemoryBlock>();
            if (! f.loadFileAsData (*block))
                continue;
            auto file = std::make_unique<ArrayFile> (static_cast<const Bit8u*> (block->getData()), block->getSize());
            const auto* info = ROMInfo::getROMInfo (file.get());
            if (info == nullptr)
                continue;
            if (info->pairType == ROMInfo::Full)
            {
                if (const auto* image = ROMImage::makeROMImage (file.get()))
                    full.push_back ({ image, image->getROMInfo() });
            }
            else
            {
                partial.push_back ({ file.get(), info });
            }
            m->data.push_back (std::move (block));
            m->files.push_back (std::move (file));
        }
        // Mitades (L/H) y pares Mux (A/B): la segunda de cada par apunta a su compañera (pairROMInfo)
        for (const auto& [file, info] : partial)
            if (info->pairROMInfo != nullptr)
                for (const auto& [other, otherInfo] : partial)
                    if (otherInfo == info->pairROMInfo)
                        if (const auto* image = ROMImage::makeROMImage (other, file))
                            full.push_back ({ image, image->getROMInfo() });

        auto rank = [] (const char* name, int wantModel)
        {
            static const char* mt32[] = { "ctrl_mt32_1_07", "ctrl_mt32_1_06", "ctrl_mt32_1_05", "ctrl_mt32_1_04", "ctrl_mt32_bluer",
                                          "ctrl_mt32_2_07", "ctrl_mt32_2_06", "ctrl_mt32_2_04", "ctrl_mt32_2_03" };
            static const char* cm[] = { "ctrl_cm32l_1_02", "ctrl_cm32l_1_00", "ctrl_cm32ln_1_00" };
            const auto n = juce::String (name);
            for (int i = 0; i < (int) std::size (mt32); ++i) if (n == mt32[i]) return wantModel == 0 ? i : 100 + i;
            for (int i = 0; i < (int) std::size (cm); ++i)   if (n == cm[i])   return wantModel == 1 ? i : 100 + i;
            return 1000;
        };
        const Found* control = nullptr;
        const juce::String wanted = rom >= 1 && rom <= (int) std::size (romNames) ? romNames[rom - 1] : "";
        for (const auto& c : full)
            if (c.info->type == ROMInfo::Control && wanted == c.info->shortName)
                control = &c;
        if (control != nullptr)
            model = wanted.startsWith ("ctrl_cm32l") ? 1 : 0; // la versión elegida fija el modelo (y el aviso de abajo)
        for (const auto& c : full)
            if (control == nullptr && c.info->type == ROMInfo::Control && rank (c.info->shortName, model) < 1000
                && (control == nullptr || rank (c.info->shortName, model) < rank (control->info->shortName, model)))
                control = &c;
        const Found* pcm = nullptr;
        if (control != nullptr)
        {
            const auto isCm = juce::String (control->info->shortName).startsWith ("ctrl_cm32l");
            for (const auto& c : full)
                if (c.info->type == ROMInfo::PCM && juce::String (c.info->shortName) == (isCm ? "pcm_cm32l" : "pcm_mt32"))
                    pcm = &c;
        }
        for (const auto& c : full) // las que no se usan
            if (&c != control && &c != pcm)
                ROMImage::freeROMImage (c.image);
        if (control == nullptr || pcm == nullptr)
        {
            if (control != nullptr) ROMImage::freeROMImage (control->image);
            if (pcm != nullptr)     ROMImage::freeROMImage (pcm->image);
            report = control == nullptr ? "No MT-32 / CM-32L control ROM in " + folder.getFullPathName()
                                        : juce::String ("Control ROM found (") + control->info->description + ") but not its PCM ROM in "
                                              + folder.getFullPathName();
            return nullptr;
        }
        m->control = control->image;
        m->pcm = pcm->image;
        const auto name = juce::String (control->info->shortName);
        m->cm32l = name.startsWith ("ctrl_cm32l");
        m->firstGeneration = name.startsWith ("ctrl_mt32_1_") || name.startsWith ("ctrl_mt32_bluer");
        if (! m->synth.open (*m->control, *m->pcm, AnalogOutputMode_ACCURATE))
        {
            report = "Munt could not open the ROM pair " + juce::String (control->info->description);
            return nullptr;
        }
        // Fidelidad: Munt activa por defecto NiceAmpRamp ("we prefer the quality improvement over the emulation accuracy",
        // Synth.h): aquí arranca apagado, como el aparato (NicePanning y NicePartialMixing ya vienen apagados). Los tres son
        // parámetros (mt32Nice*) que aplica el render. El retardo MIDI de cable (DELAY_SHORT_MESSAGES_ONLY) se conserva
        m->synth.setNiceAmpRampEnabled (false);
        // Los mensajes pasan por la cola de Munt (render): búfer de SysEx preasignado para no reservar memoria en el hilo de
        // audio (sin él, Munt hace new por cada SysEx encolado). 32 KB: varios volcados completos de parches
        m->synth.configureMIDIEventQueueSysexStorage (32768);
        m->synth.setMIDIEventQueueSize (queueSize); // potencia de 2: 1024 (la de Munt) o 4096
        m->converter = std::make_unique<SampleRateConverter> (m->synth, hostRate, SamplerateConversionQuality_GOOD);
        m->description = juce::String (control->info->description) + " + " + pcm->info->description;
        report = (model == 1) != m->cm32l ? m->description + juce::String (" (the other model was not found)") : m->description;
        if (wanted.isNotEmpty() && wanted != name)
            report += " (the chosen ROM version is not in the folder: Auto)";
        return m;
    }
};

using Mt32Slot = DataSlot<Mt32Machine>;

struct Mt32Engine
{
    static constexpr int lcdSize = 20; // MT32Emu::Display::LCD_TEXT_SIZE
    Mt32Slot slot;

    void prepare (double, int maxBlock) { interleaved.assign ((size_t) juce::jmax (1, maxBlock) * 2, 0.0f); }
    void reset() { silencePending = true; }

    // Teclado: Part (la parte 1-5 de mt32Part, canales 2-6 del MT-32, con el Program del panel) o Rhythm (canal 10). Multi (aparte): canales MIDI tal cual,
    // para ficheros .mid del MT-32 (partes en los canales 2-9 y ritmo en el 10). SysEx siempre (patches propios y mensajes del LCD)
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p)
    {
        const auto* m = slot.current.load (std::memory_order_acquire);
        if (m == nullptr)
            return;
        auto& synth = m->synth;
        if (m != lastMachine) // máquina nueva: sus ajustes se reenvían y sus nombres de programa se publican
        {
            lastMachine = m;
            lastReverb = lastDac = lastProgram = lastNice = lastDelay = lastPartVolume = lastMasterVolume = -1;
            namesRefreshes = 1;
        }
        if (silencePending)
        {
            silencePending = false;
            synth.flushMIDIQueue(); // lo que quede en la cola se ejecuta ya: ninguna nota encolada suena después del silencio
            for (juce::uint32 ch = 0; ch < 16; ++ch)
            {
                synth.playMsgNow (0xB0 | ch | (123u << 8)); // All Notes Off
                synth.playMsgNow (0xB0 | ch | (64u << 8));  // pedal arriba
            }
            // All Notes Off deja las notas en su release y la reverb sigue (el MT-32 no atiende All Sound Off, CC 120, y el
            // reset de Munt borraría los patches cargados por SysEx): la salida queda cerrada hasta la siguiente nota, mientras
            // la máquina agota sus colas. Antes, con ROM reales, quedaban -37 dBFS tras el panic
            gated = true;
        }
        const auto reverb = p.mt32Reverb->load() > 0.5f ? 1 : 0;
        if (reverb != lastReverb) { lastReverb = reverb; synth.setReverbEnabled (reverb != 0); }
        auto dac = juce::jlimit (0, 4, (int) p.mt32Dac->load());
        if (dac != lastDac)
        {
            lastDac = dac;
            static const MT32Emu::DACInputMode modes[] = { MT32Emu::DACInputMode_NICE, MT32Emu::DACInputMode_PURE, MT32Emu::DACInputMode_GENERATION1,
                                       MT32Emu::DACInputMode_GENERATION2 };
            synth.setDACInputMode (dac == 0 ? (m->firstGeneration ? MT32Emu::DACInputMode_GENERATION1 : MT32Emu::DACInputMode_GENERATION2)
                                            : modes[dac - 1]);
        }
        const auto nice = (p.mt32NiceAmp->load() > 0.5f ? 1 : 0) | (p.mt32NicePan->load() > 0.5f ? 2 : 0) | (p.mt32NiceMix->load() > 0.5f ? 4 : 0);
        if (nice != lastNice)
        {
            lastNice = nice;
            synth.setNiceAmpRampEnabled ((nice & 1) != 0);
            synth.setNicePanningEnabled ((nice & 2) != 0);
            synth.setNicePartialMixingEnabled ((nice & 4) != 0);
        }
        // Retardo del cable MIDI (parámetro mt32MidiDelay): solo afecta a los mensajes que entran desde ahora (Synth.cpp, playMsg)
        if (const auto delay = juce::jlimit (0, 2, (int) p.mt32MidiDelay->load()); delay != lastDelay)
        {
            lastDelay = delay;
            static const MT32Emu::MIDIDelayMode delays[] = { MT32Emu::MIDIDelayMode_IMMEDIATE, MT32Emu::MIDIDelayMode_DELAY_SHORT_MESSAGES_ONLY,
                                                             MT32Emu::MIDIDelayMode_DELAY_ALL };
            synth.setMIDIDelayMode (delays[delay]);
        }
        const auto multi = p.mt32Multi->load() > 0.5f;
        if (multi != lastMulti)
        {
            // Cambio de modo: sin Multitimbral todos los canales van a la parte 1 (o al ritmo), así que los CC de un .mid (CC 7
            // = 0 de otra pista, expresión, pedal) se quedaban en la parte del teclado y la dejaban muda al conmutar. Se apagan
            // las notas y cada canal vuelve a sus controladores de arranque: Reset All Controllers (expresión 100, bend,
            // modulación, pedal: Part::resetAllControllers) y volumen 102, que da el nivel de arranque 80 (102 · 100 / 127 =
            // 80,3 -> 80: Part::setVolume y Synth::open). El paneo no se toca: el de arranque sale de la ROM de control
            lastMulti = multi;
            lastPartVolume = -1; // el volumen 102 de abajo pisa el de VOLUME: se reenvía
            synth.flushMIDIQueue();
            for (juce::uint32 ch = 0; ch < 16; ++ch)
            {
                synth.playMsgNow (0xB0 | ch | (123u << 8));             // All Notes Off
                synth.playMsgNow (0xB0 | ch | (121u << 8));             // Reset All Controllers
                synth.playMsgNow (0xB0 | ch | (7u << 8) | (102u << 16)); // volumen
            }
        }
        const auto mode = multi ? 2 : juce::jlimit (0, 1, (int) p.mt32Mode->load());
        // Parte del teclado (PART 1-5 del panel): parte n en el canal MIDI n + 1 (0-based: n), la asignación de fábrica
        const auto partChannel = (juce::uint32) juce::jlimit (1, 5, (int) p.mt32Part->load());
        const auto keysChannel = mode == 1 ? 9u : partChannel;
        const auto program = juce::jlimit (1, 128, (int) p.mt32Program->load());
        if (mode == 0 && (program != lastProgram || (int) partChannel != lastPartChannel))
        {
            lastProgram = program;
            lastPartChannel = (int) partChannel;
            synth.playMsgNow (0xC0u | partChannel | ((juce::uint32) (program - 1) << 8));
        }
        // VOLUME del panel: el de la parte del teclado (o del ritmo), como CC 7 = v · 127 / 100 redondeado (80 -> 102, el de
        // arranque). Con Multitimbral no: los volúmenes son los del .mid
        const auto partVolume = juce::jlimit (0, 100, (int) p.mt32PartVolume->load());
        const auto volumeKey = (partVolume << 4) | (int) keysChannel;
        if (mode != 2 && volumeKey != lastPartVolume)
        {
            lastPartVolume = volumeKey;
            const auto cc = (juce::uint32) juce::roundToInt ((float) partVolume * 127.0f / 100.0f);
            synth.playMsgNow (0xB0u | keysChannel | (7u << 8) | (cc << 16));
        }
        // MASTER VOLUME del panel: área de sistema, dirección 10 00 16 (DT1 sin cabecera ni checksum, como Synth::writeSysex
        // recibe la parte de datos de un mensaje; dispositivo 0x10, el de fábrica)
        if (const auto master = juce::jlimit (0, 100, (int) p.mt32MasterVolume->load()); master != lastMasterVolume)
        {
            lastMasterVolume = master;
            const MT32Emu::Bit8u data[] = { 0x10, 0x00, 0x16, (MT32Emu::Bit8u) master };
            synth.writeSysex (0x10, data, (MT32Emu::Bit32u) sizeof (data));
        }

        const auto n = out.getNumSamples();
        int done = 0;
        auto renderTo = [&] (int end)
        {
            while (done < end)
            {
                const auto chunk = juce::jmin (end - done, (int) interleaved.size() / 2);
                m->converter->getOutputSamples (interleaved.data(), (unsigned int) chunk);
                for (int i = 0; i < chunk; ++i)
                {
                    const auto g = gated ? 0.0f : 1.0f; // corte seco, como el panic del resto de motores
                    const auto l = g * interleaved[(size_t) (2 * i)], r = g * interleaved[(size_t) (2 * i + 1)];
                    if (out.getNumChannels() >= 2) { out.addSample (0, done + i, l); out.addSample (1, done + i, r); }
                    else if (out.getNumChannels() == 1) out.addSample (0, done + i, 0.5f * (l + r));
                }
                done += chunk;
            }
        };
        for (const auto meta : midi)
        {
            renderTo (juce::jlimit (0, n, meta.samplePosition));
            if (meta.numBytes > 0 && meta.data[0] == 0xF0) // SysEx: los bytes del búfer, sin copiarlos a un MidiMessage
            {
                if (! synth.playSysex (meta.data, (MT32Emu::Bit32u) meta.numBytes))
                    synth.playSysexNow (meta.data, (MT32Emu::Bit32u) meta.numBytes); // no cabe en el búfer
                namesRefreshes = 2;
                continue;
            }
            const auto msg = meta.getMessage();
            // Todo por la cola de Munt, en orden de llegada. Con playMsgNow, si la nota necesita abortar una poly (single-assign o
            // sin parciales libres) Munt sale sin tocarla (Part::playPoly) y se pierde: medido, 1 de cada 2 notas repetidas. La
            // cola la reintenta al terminar el aborto (Synth.cpp, doRenderStreams) y aplica el retardo MIDI de cable
            if (msg.isSysEx())
            {
                if (! synth.playSysex (msg.getRawData(), (MT32Emu::Bit32u) msg.getRawDataSize()))
                    synth.playSysexNow (msg.getRawData(), (MT32Emu::Bit32u) msg.getRawDataSize()); // no cabe en el búfer
                namesRefreshes = 2; // puede reescribir patches o timbres: dos lecturas, por si la cola lo ejecuta más tarde
                continue;
            }
            const auto* raw = msg.getRawData();
            const auto size = msg.getRawDataSize();
            if (size < 1 || raw[0] < 0x80 || raw[0] >= 0xF0)
                continue;
            auto status = (juce::uint32) raw[0];
            if ((status & 0xF0) == 0x90 && size > 2 && raw[2] > 0)
                gated = false; // tras un panic, la primera nota vuelve a abrir la salida
            if (mode != 2)
                status = (status & 0xF0) | keysChannel; // canal de la parte elegida (2-6) o el 10: ritmo
            if (mode == 0 && (status & 0xF0) == 0xC0)
                continue; // en Part el programa lo fija el panel (Program)
            const auto d1 = size > 1 ? (juce::uint32) raw[1] : 0u, d2 = size > 2 ? (juce::uint32) raw[2] : 0u;
            if (! synth.playMsg (status | (d1 << 8) | (d2 << 16)))
                synth.playMsgNow (status | (d1 << 8) | (d2 << 16)); // cola llena (512 a 4096 eventos, mt32Queue)
        }
        renderTo (n);

        // LCD y LED MIDI MESSAGE cada 1200 muestras (25 ms a 48 kHz; lo dibuja la UI): el LED parpadea 80 ms por mensaje
        // (Display.cpp, BLINK_TIME_MILLIS) y con la lectura antigua a ~10 Hz se perdían parpadeos. Seqlock de un escritor
        lcdCountdown -= n;
        if (lcdCountdown <= 0)
        {
            lcdCountdown = 1200;
            char text[lcdSize + 1] {};
            led.store (synth.getDisplayState (text, false), std::memory_order_relaxed);
            lcdSeq.fetch_add (1, std::memory_order_acq_rel);
            for (int i = 0; i < (int) lcdSize + 1; ++i)
                lcd[(size_t) i].store (text[i], std::memory_order_relaxed);
            lcdSeq.fetch_add (1, std::memory_order_release);
            if (namesRefreshes > 0)
            {
                --namesRefreshes;
                publishProgramNames (synth);
            }
        }
    }

    // Nombre de cada programa (1-128) según la memoria del aparato: patch -> timbre (grupo A/B/memoria/ritmo y número,
    // PatchParam en Structures.h) -> nombre del timbre, que viene de la ROM o de un SysEx. Patches en la dirección SysEx
    // 05 00 00, lineal (5 << 14) = 0x14000 (MT32EMU_MEMADDR, Structures.h), 8 bytes cada uno. ~128 lecturas de memoria
    void publishProgramNames (MT32Emu::Synth& synth)
    {
        namesSeq.fetch_add (1, std::memory_order_acq_rel);
        for (int p = 0; p < numPrograms; ++p)
        {
            MT32Emu::Bit8u patch[2] {};
            synth.readMemory (0x14000u + (MT32Emu::Bit32u) p * 8u, 2, patch);
            char name[nameSize + 1] {};
            if (! synth.getSoundName (name, patch[0], patch[1]))
                name[0] = 0; // timbre mudo o fuera de rango
            for (int i = 0; i < nameSize; ++i)
                names[(size_t) (p * nameSize + i)].store (name[i], std::memory_order_relaxed);
            // Grupo de sonido del timbre (botón SOUND GROUP del panel): de la tabla de grupos de la ROM de control. Munt pide un
            // búfer de al menos 8 caracteres con el nulo (Synth.h, getSoundGroupName)
            char group[groupSize] {};
            if (! synth.getSoundGroupName (group, patch[0], patch[1]))
                group[0] = 0;
            for (int i = 0; i < groupSize; ++i)
                groups[(size_t) (p * groupSize + i)].store (group[i], std::memory_order_relaxed);
        }
        namesSeq.fetch_add (1, std::memory_order_release);
        namesVersion.fetch_add (1, std::memory_order_release);
    }

    // Hilo de mensajes: nombres de los 128 programas (vacíos sin máquina) y su versión (cambia al reescribirlos)
    juce::StringArray programNames() const
    {
        char text[numPrograms * nameSize] {};
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const auto s0 = namesSeq.load (std::memory_order_acquire);
            if ((s0 & 1) != 0) continue;
            for (size_t i = 0; i < names.size(); ++i)
                text[i] = names[i].load (std::memory_order_relaxed);
            if (namesSeq.load (std::memory_order_acquire) == s0)
                break;
        }
        juce::StringArray out;
        for (int p = 0; p < numPrograms; ++p)
            out.add (juce::String (juce::CharPointer_ASCII (text + p * nameSize), (size_t) nameSize).trimEnd()); // se detiene en el nulo
        return out;
    }
    // Hilo de mensajes: grupo de sonido de los 128 programas (vacíos sin máquina); misma versión que los nombres
    juce::StringArray programGroups() const
    {
        char text[numPrograms * groupSize] {};
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const auto s0 = namesSeq.load (std::memory_order_acquire);
            if ((s0 & 1) != 0) continue;
            for (size_t i = 0; i < groups.size(); ++i)
                text[i] = groups[i].load (std::memory_order_relaxed);
            if (namesSeq.load (std::memory_order_acquire) == s0)
                break;
        }
        juce::StringArray out;
        for (int p = 0; p < numPrograms; ++p)
            out.add (juce::String (juce::CharPointer_ASCII (text + p * groupSize), (size_t) groupSize - 1).trimEnd());
        return out;
    }
    juce::uint32 programNamesVersion() const { return namesVersion.load (std::memory_order_acquire); }
    bool lcdLed() const { return led.load (std::memory_order_relaxed); }

    // Hilo de mensajes: texto del LCD (vacío si aún no hay máquina)
    juce::String lcdText() const
    {
        char text[lcdSize + 1] {};
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const auto s0 = lcdSeq.load (std::memory_order_acquire);
            if ((s0 & 1) != 0) continue;
            for (int i = 0; i < (int) lcdSize + 1; ++i)
                text[i] = lcd[(size_t) i].load (std::memory_order_relaxed);
            if (lcdSeq.load (std::memory_order_acquire) == s0)
                break;
        }
        text[lcdSize] = 0;
        return juce::String (juce::CharPointer_ASCII (text));
    }

private:
    std::vector<float> interleaved;
    const Mt32Machine* lastMachine = nullptr;
    int lastReverb = -1, lastDac = -1, lastProgram = -1, lastNice = -1, lastDelay = -1, lcdCountdown = 0;
    int lastPartChannel = -1, lastPartVolume = -1, lastMasterVolume = -1;
    bool lastMulti = false;
    bool silencePending = false;
    bool gated = false;    // salida cerrada tras un panic, hasta la siguiente nota
    int namesRefreshes = 0; // lecturas pendientes de los nombres de programa (máquina nueva o SysEx)
    std::atomic<juce::uint32> lcdSeq { 0 };
    std::array<std::atomic<char>, lcdSize + 1> lcd {};
    std::atomic<bool> led { false };
    static constexpr int numPrograms = 128, nameSize = 10, groupSize = 8; // TimbreParam::CommonParam::name: 10 caracteres
    std::atomic<juce::uint32> namesSeq { 0 }, namesVersion { 0 };
    std::array<std::atomic<char>, (size_t) numPrograms * nameSize> names {};
    std::array<std::atomic<char>, (size_t) numPrograms * groupSize> groups {};
};

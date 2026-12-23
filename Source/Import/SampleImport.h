// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (JUCE ya incluido). No es una cabecera independiente.
#pragma once

//==============================================================================
// Carga de samples y bancos del usuario (KoniSynth no incluye ningún sample): audio (WAV/AIFF/FLAC/OGG), SoundFont 2 (.sf2),
// BRR de la SNES (.brr), instantáneas del APU de la SNES (.spc) e instrumentos multimuestra (.sfz y programas Keygroup .xpm
// de MPC: zonas por tecla y velocidad, SampleData::zones). Los bancos guardan el elemento elegido en la ruta, tras
// '|' (carácter no válido en nombres de fichero de Windows): "banco.sf2|preset=0:24;zone=2", "juego.spc|sample=5". Así los
// presets y el estado del plugin no cambian de formato.
struct SampleImport
{
    static constexpr const char* fileFilter = "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.sf2;*.sfz;*.xpm;*.brr;*.spc;*.dmc";

    static juce::File fileOf (const juce::String& path) { return juce::File (path.containsChar ('|') ? path.upToLastOccurrenceOf ("|", false, false) : path); }
    static juce::String itemOf (const juce::String& path) { return path.containsChar ('|') ? path.fromLastOccurrenceOf ("|", false, false) : juce::String(); }
    static juce::String pathOf (const juce::File& file, const juce::String& item) { return item.isEmpty() ? file.getFullPathName() : file.getFullPathName() + "|" + item; }

    // Formatos con varios samples dentro: hay que elegir uno (Editor::chooseSampleItem)
    static bool isBank (const juce::File& f) { return f.hasFileExtension ("sf2;spc"); }

    static int itemValue (const juce::String& item, const juce::String& key, int fallback)
    {
        for (const auto& part : juce::StringArray::fromTokens (item, ";", ""))
            if (part.upToFirstOccurrenceOf ("=", false, false).trim() == key)
                return part.fromFirstOccurrenceOf ("=", false, false).getIntValue();
        return fallback;
    }

    static std::unique_ptr<SampleData> load (const juce::File& file, const juce::String& item, juce::String& error)
    {
        if (file.hasFileExtension ("brr")) return loadBrrFile (file, error);
        if (file.hasFileExtension ("dmc")) return loadDmcFile (file, error);
        if (file.hasFileExtension ("spc")) return loadSpc (file, item, error);
        if (file.hasFileExtension ("sf2")) return loadSf2 (file, item, error);
        if (file.hasFileExtension ("sfz")) return loadSfz (file, error);
        if (file.hasFileExtension ("xpm")) return loadXpm (file, error);
        return SampleData::fromFile (file, error);
    }

    //==========================================================================================================================
    // Multimuestra. Límites: 512 zonas y 40 M muestras en total en el nivel 0 (160 MB; con los niveles diezmados ~310 MB);
    // cada fichero, 60 s como máximo (SampleData). Un fichero que usan varias zonas se carga una vez
    struct ZoneLoader
    {
        static constexpr int maxZones = 512;
        static constexpr long long maxTotalSamples = 40'000'000;
        std::vector<SampleData::Zone> zones;
        std::vector<std::shared_ptr<SampleData>> owned;
        std::map<juce::String, std::shared_ptr<SampleData>> byPath;
        long long total = 0;
        juce::StringArray missing;

        std::shared_ptr<SampleData> fileData (const juce::File& f, juce::String& error)
        {
            const auto key = f.getFullPathName();
            if (const auto it = byPath.find (key); it != byPath.end())
                return it->second;
            if (! f.existsAsFile())
            {
                missing.addIfNotAlreadyThere (f.getFileName());
                return nullptr;
            }
            juce::String e;
            std::shared_ptr<SampleData> d (SampleData::fromFile (f, e, false));
            if (d == nullptr)
            {
                missing.addIfNotAlreadyThere (f.getFileName() + " (" + e + ")");
                return nullptr;
            }
            total += d->length();
            if (total > maxTotalSamples)
            {
                error = "The instrument is too large (more than 40 million samples in total).";
                return nullptr;
            }
            byPath[key] = d;
            owned.push_back (d);
            return d;
        }

        bool add (SampleData::Zone z, std::shared_ptr<SampleData> d, juce::String& error)
        {
            if ((int) zones.size() >= maxZones)
            {
                error = "Too many zones (the limit is " + juce::String (maxZones) + ").";
                return false;
            }
            z.data = std::move (d);
            zones.push_back (std::move (z));
            return true;
        }

        // Pico común 1 (conserva el nivel relativo entre zonas), niveles diezmados y el objeto que se publica: copia de la zona
        // que suena en C4 a velocidad 100 más la lista de zonas
        std::unique_ptr<SampleData> finish (const juce::String& name, juce::String& error)
        {
            if (error.isNotEmpty())
                return nullptr;
            if (zones.empty())
            {
                error = "No playable zones in " + name + (missing.isEmpty() ? juce::String() : ". Missing: " + missing.joinIntoString (", "));
                return nullptr;
            }
            float peak = 0.0f;
            for (const auto& d : owned)
                for (const auto s : d->levels[0])
                    peak = juce::jmax (peak, std::abs (s));
            for (auto& d : owned)
            {
                if (peak > 0.0f)
                    for (auto& s : d->levels[0])
                        s /= peak;
                d->buildLevels (false);
            }
            auto data = std::make_unique<SampleData>();
            data->zones = zones;
            const auto* z = data->zoneFor (60, 100);
            data->levels = z->data->levels;
            data->blockPeaks = z->data->blockPeaks;
            data->sampleRate = z->data->sampleRate;
            data->loopStart = z->data->loopStart;
            data->loopEnd = z->data->loopEnd;
            data->rootKey = z->root;
            for (const auto& d : owned)
                data->truncated = data->truncated || d->truncated;
            data->name = name + " (" + juce::String ((int) zones.size()) + " zones"
                         + (missing.isEmpty() ? juce::String() : ", " + juce::String (missing.size()) + " files missing") + ")";
            return data;
        }
    };

    // Nota SFZ: número (0-127) o nombre con octava, c4 = 60 (sfzformat.com, "pitch_keycenter"); c#4, db4, c-1 = 0
    static int sfzNote (const juce::String& value)
    {
        const auto t = value.trim().toLowerCase();
        if (t.isEmpty())
            return -1;
        if (t.containsOnly ("-0123456789"))
            return t.getIntValue();
        static constexpr int pcs[7] = { 9, 11, 0, 2, 4, 5, 7 }; // a b c d e f g
        const auto c = t[0];
        if (c < 'a' || c > 'g')
            return -1;
        int i = 1, pc = pcs[c - 'a'];
        if (t[1] == '#') { ++pc; ++i; }
        else if (t[1] == 'b' && t.length() > 2) { --pc; ++i; }
        return 12 * (t.substring (i).getIntValue() + 1) + pc;
    }

    // SFZ (sfzformat.com): cabeceras <control> (default_path), <global>, <master>, <group> y <region>; cada región hereda los
    // opcodes de las cabeceras que la preceden. Se leen sample, lokey, hikey, key, pitch_keycenter, lovel, hivel, tune
    // (cents), transpose (semitonos), volume (dB), loop_mode, loop_start y loop_end. El resto (envolventes, filtros,
    // round robin, #define) se ignora: el motor Synth pone los suyos. Las regiones de generador (sample=*sine...) no suenan
    static std::unique_ptr<SampleData> loadSfz (const juce::File& file, juce::String& error)
    {
        const auto raw = file.loadFileAsString();
        juce::String text;
        {
            juce::MemoryOutputStream out;
            for (int i = 0, n = raw.length(); i < n; ++i)
            {
                if (raw[i] == '/' && i + 1 < n && raw[i + 1] == '/')
                {
                    while (i < n && raw[i] != '\n') ++i;
                    out << "\n";
                    continue;
                }
                if (raw[i] == '/' && i + 1 < n && raw[i + 1] == '*')
                {
                    const auto e = raw.indexOf (i + 2, "*/");
                    i = e < 0 ? n : e + 1;
                    out << " ";
                    continue;
                }
                if (raw[i] == '#' && (i == 0 || raw[i - 1] == '\n')) // #define, #include: no se admiten
                {
                    while (i < n && raw[i] != '\n') ++i;
                    continue;
                }
                out << juce::String::charToString (raw[i]);
            }
            text = out.toString();
        }

        using Ops = std::map<juce::String, juce::String>;
        // opcode=valor; el valor llega hasta el nombre del opcode siguiente (los nombres de fichero pueden llevar espacios)
        auto parse = [] (const juce::String& segment, Ops& into)
        {
            const auto s = segment.replaceCharacters ("\r\n\t", "   ");
            const auto n = s.length();
            int i = 0;
            while (i < n)
            {
                while (i < n && s[i] == ' ') ++i;
                const auto eq = s.indexOfChar (i, '=');
                if (eq < 0)
                    break;
                const auto key = s.substring (i, eq).trim();
                auto end = n;
                if (const auto next = s.indexOfChar (eq + 1, '='); next >= 0)
                {
                    auto k = next;
                    while (k > eq + 1 && s[k - 1] != ' ') --k;
                    end = k;
                }
                into[key] = s.substring (eq + 1, end).trim();
                i = juce::jmax (end, eq + 1);
            }
        };

        ZoneLoader zl;
        Ops control, global, master, group, region, ignored;
        Ops* current = &ignored;
        bool inRegion = false;
        auto addRegion = [&]
        {
            Ops o = global;
            for (const auto* layer : { &master, &group, &region })
                for (const auto& [k, v] : *layer) o[k] = v;
            auto get = [&] (const char* k) { const auto it = o.find (k); return it != o.end() ? it->second : juce::String(); };
            auto sample = get ("sample");
            if (sample.isEmpty() || sample.startsWithChar ('*'))
                return;
            const auto path = (control.count ("default_path") ? control["default_path"] : juce::String()) + sample;
            const auto f = file.getParentDirectory().getChildFile (path.replaceCharacter ('\\', '/'));
            auto d = zl.fileData (f, error);
            if (d == nullptr)
                return;
            SampleData::Zone z;
            if (const auto k = sfzNote (get ("key")); k >= 0)
                z.loKey = z.hiKey = z.root = k;
            if (const auto k = sfzNote (get ("lokey")); k >= 0) z.loKey = k;
            if (const auto k = sfzNote (get ("hikey")); k >= 0) z.hiKey = k;
            if (const auto k = sfzNote (get ("pitch_keycenter")); k >= 0) z.root = k;
            if (get ("lovel").isNotEmpty()) z.loVel = get ("lovel").getIntValue();
            if (get ("hivel").isNotEmpty()) z.hiVel = get ("hivel").getIntValue();
            z.cents = get ("tune").getDoubleValue() + 100.0 * get ("transpose").getDoubleValue();
            z.gain = juce::Decibels::decibelsToGain (get ("volume").getFloatValue());
            const auto mode = get ("loop_mode").isNotEmpty() ? get ("loop_mode") : get ("loopmode");
            const auto ls = get ("loop_start").isNotEmpty() ? get ("loop_start") : get ("loopstart");
            const auto le = get ("loop_end").isNotEmpty() ? get ("loop_end") : get ("loopend");
            if ((mode == "loop_continuous" || mode == "loop_sustain") && le.getIntValue() > ls.getIntValue() + 1
                && le.getIntValue() < d->length() && d->loopStart < 0)
            {
                d->loopStart = ls.getIntValue();
                d->loopEnd = le.getIntValue() + 1; // SFZ: loop_end es la última muestra del bucle, incluida
            }
            zl.add (std::move (z), d, error);
        };

        for (int i = 0, n = text.length(); i < n && error.isEmpty();)
        {
            if (text[i] == '<')
            {
                const auto close = text.indexOfChar (i, '>');
                if (close < 0)
                    break;
                const auto header = text.substring (i + 1, close).trim();
                if (inRegion) { addRegion(); region.clear(); inRegion = false; }
                if (header == "region")        { region.clear(); current = &region; inRegion = true; }
                else if (header == "group")    { group.clear(); current = &group; }
                else if (header == "master")   { master.clear(); group.clear(); current = &master; }
                else if (header == "global")   { global.clear(); master.clear(); group.clear(); current = &global; }
                else if (header == "control")  { current = &control; }
                else                           { ignored.clear(); current = &ignored; }
                i = close + 1;
                continue;
            }
            const auto next = text.indexOfChar (i, '<');
            const auto end = next < 0 ? n : next;
            parse (text.substring (i, end), *current);
            i = end;
        }
        if (inRegion && error.isEmpty())
            addRegion();
        return zl.finish (file.getFileName(), error);
    }

    // Programa Keygroup de MPC (.xpm, XML de MPC 2.x): Program/Instruments/Instrument con LowNote y HighNote y sus Layers
    // (SampleName sin extensión, en la carpeta del programa; VelStart, VelEnd, RootNote, TuneCoarse, TuneFine, Volume).
    // RootNote va desplazado en 1: medido en la colección MPC Beats (F9 Club Piano X), la capa "...-060 C3" con RootNote 61
    // suena a 261,66 Hz (MIDI 60,00). LowNote/HighNote van de 0 a 127 (la primera zona empieza en 0 y la última acaba en 127).
    // TuneFine en cents y Volume lineal: [E] sin documentación pública de Akai; los programas medidos los traen a 0 y 1.
    // Los programas de pads (Drum) no son instrumentos de teclado: se cargan sus samples uno a uno
    static std::unique_ptr<SampleData> loadXpm (const juce::File& file, juce::String& error)
    {
        const auto xml = juce::XmlDocument::parse (file);
        auto* program = xml != nullptr ? xml->getChildByName ("Program") : nullptr;
        if (program == nullptr)
        {
            error = "Not an MPC program: " + file.getFileName();
            return nullptr;
        }
        if (program->getStringAttribute ("type") != "Keygroup")
        {
            error = "Only MPC Keygroup programs are instruments. For a drum program, load its samples one by one.";
            return nullptr;
        }
        const auto folder = file.getParentDirectory();
        auto findSample = [&folder] (const juce::String& name)
        {
            for (const auto* ext : { ".wav", ".WAV", ".aif", ".aiff", ".flac" })
                if (const auto f = folder.getChildFile (name + ext); f.existsAsFile())
                    return f;
            for (const auto& entry : juce::RangedDirectoryIterator (folder, false, "*", juce::File::findFiles))
                if (entry.getFile().getFileNameWithoutExtension().equalsIgnoreCase (name))
                    return entry.getFile();
            return folder.getChildFile (name + ".wav"); // no existe: ZoneLoader lo anota como ausente
        };
        auto num = [] (const juce::XmlElement* e, const char* tag, double fallback)
        {
            const auto t = e->getChildElementAllSubText (tag, {}).trim();
            return t.isEmpty() ? fallback : t.getDoubleValue();
        };
        ZoneLoader zl;
        if (auto* instruments = program->getChildByName ("Instruments"))
            for (auto* ins : instruments->getChildWithTagNameIterator ("Instrument"))
            {
                const auto lo = (int) num (ins, "LowNote", 0), hi = (int) num (ins, "HighNote", 127);
                const auto insCents = 100.0 * num (ins, "TuneCoarse", 0) + num (ins, "TuneFine", 0);
                if (auto* layers = ins->getChildByName ("Layers"))
                    for (auto* layer : layers->getChildWithTagNameIterator ("Layer"))
                    {
                        const auto name = layer->getChildElementAllSubText ("SampleName", {}).trim();
                        if (name.isEmpty() || layer->getChildElementAllSubText ("Active", "True").trim() != "True")
                            continue;
                        auto d = zl.fileData (findSample (name), error);
                        if (error.isNotEmpty())
                            return nullptr;
                        if (d == nullptr)
                            continue;
                        SampleData::Zone z;
                        z.loKey = juce::jlimit (0, 127, lo);
                        z.hiKey = juce::jlimit (z.loKey, 127, hi);
                        z.loVel = (int) num (layer, "VelStart", 0);
                        z.hiVel = (int) num (layer, "VelEnd", 127);
                        z.root = juce::jlimit (0, 127, (int) num (layer, "RootNote", 61) - 1);
                        z.cents = insCents + 100.0 * num (layer, "TuneCoarse", 0) + num (layer, "TuneFine", 0);
                        z.gain = (float) juce::jlimit (0.0, 4.0, num (layer, "Volume", 1.0));
                        if (! zl.add (std::move (z), d, error))
                            return nullptr;
                    }
            }
        return zl.finish (program->getChildElementAllSubText ("ProgramName", file.getFileNameWithoutExtension()).trim(), error);
    }

    // .dmc (DPCM de la NES, bytes en bruto): cada bit, del menos significativo al más, sube (1) o baja (0) 2 un nivel de 7 bits
    // (0-127) que parte de 64, como el canal DMC (Engines/ChipEngine.h, encodeDpcm y el paso del DMC). Se decodifica a la tasa 15
    // NTSC (1 789 773 / 54 = 33 144 Hz) para los demás motores y se guardan los bytes para el 8-Bit/DPCM
    static std::unique_ptr<SampleData> loadDmcFile (const juce::File& file, juce::String& error)
    {
        juce::MemoryBlock block;
        if (! file.loadFileAsData (block) || block.getSize() == 0)
        {
            error = "Empty or unreadable DPCM file: " + file.getFileName();
            return nullptr;
        }
        auto data = std::make_unique<SampleData>();
        data->sampleRate = 1789772.73 / 54.0;
        data->name = file.getFileName();
        const auto* b = static_cast<const uint8_t*> (block.getData());
        data->dpcm.assign (b, b + block.getSize());
        data->levels[0].resize (block.getSize() * 8);
        int level = 64;
        for (size_t i = 0; i < block.getSize() * 8; ++i)
        {
            if ((b[i >> 3] >> (i & 7)) & 1) { if (level <= 125) level += 2; }
            else if (level >= 2) level -= 2;
            data->levels[0][i] = (float) (level - 64) / 64.0f;
        }
        data->buildLevels();
        return data;
    }

    // BRR: bloques decodificados a 32 kHz (1:1 en el S-DSP) para los demás motores, y los originales para el motor SNES
    static std::unique_ptr<SampleData> fromBrr (const uint8_t* bytes, int blocks, int loopBlock, const juce::String& name)
    {
        auto data = std::make_unique<SampleData>();
        data->sampleRate = 32000.0;
        data->name = name;
        data->brr.assign (bytes, bytes + (size_t) blocks * 9);
        data->brr[(size_t) (blocks - 1) * 9] |= 1; // garantiza el End en el último bloque
        const auto loops = (data->brr[(size_t) (blocks - 1) * 9] & 2) != 0 && loopBlock >= 0 && loopBlock < blocks;
        data->brrLoopBlock = loops ? loopBlock : -1;
        if (loops)
        {
            data->loopStart = loopBlock * 16;
            data->loopEnd = blocks * 16;
        }
        const auto pcm = Brr::decode (data->brr.data(), blocks);
        data->levels[0].resize (pcm.size());
        for (size_t i = 0; i < pcm.size(); ++i)
            data->levels[0][i] = (float) pcm[i] / 32768.0f;
        data->buildLevels();
        return data;
    }

    // .brr: bloques de 9 bytes; si el tamaño es 9·n + 2, los 2 primeros bytes son el desplazamiento del bucle en bytes
    // (convención de los ripeadores y de los editores de SNES); si es 9·n, el bucle (si lo hay) vuelve al principio
    static std::unique_ptr<SampleData> loadBrrFile (const juce::File& file, juce::String& error)
    {
        juce::MemoryBlock block;
        if (! file.loadFileAsData (block) || block.getSize() < 9 || (block.getSize() % 9 != 0 && block.getSize() % 9 != 2))
        {
            error = "Not a BRR file (9-byte blocks, optionally a 2-byte loop header): " + file.getFileName();
            return nullptr;
        }
        const auto* b = static_cast<const uint8_t*> (block.getData());
        const auto header = block.getSize() % 9 == 2 ? 2 : 0;
        const auto loopOffset = header != 0 ? (int) (b[0] | (b[1] << 8)) : 0;
        const auto total = (block.getSize() - (size_t) header) / 9;
        auto blocks = Brr::chainLength (b + header, block.getSize() - (size_t) header, false);
        if (blocks == 0)
            blocks = (int) total;
        return fromBrr (b + header, blocks, loopOffset % 9 == 0 ? loopOffset / 9 : -1, file.getFileName());
    }

    static std::unique_ptr<SampleData> loadSpc (const juce::File& file, const juce::String& item, juce::String& error)
    {
        const auto spc = SpcFile::load (file, error);
        if (spc == nullptr)
            return nullptr;
        const auto index = itemValue (item, "sample", spc->samples.front().index);
        const auto it = std::find_if (spc->samples.begin(), spc->samples.end(), [index] (const SpcFile::Sample& s) { return s.hasIndex (index); });
        if (it == spc->samples.end())
        {
            error = "Sample " + juce::String (index) + " not found in " + file.getFileName();
            return nullptr;
        }
        const auto title = spc->game.isNotEmpty() ? spc->game + (spc->song.isNotEmpty() ? " - " + spc->song : juce::String()) : file.getFileName();
        return fromBrr (spc->ram() + it->start, it->blocks, it->loopBlock, title + ", " + SpcFile::describe (*it).upToFirstOccurrenceOf ("  ", false, false));
    }

    static std::unique_ptr<SampleData> loadSf2 (const juce::File& file, const juce::String& item, juce::String& error)
    {
        const auto sf = Sf2File::load (file, error);
        if (sf == nullptr)
            return nullptr;
        const auto key = item.isNotEmpty() ? item.fromFirstOccurrenceOf ("preset=", false, false).upToFirstOccurrenceOf (";", false, false) : juce::String();
        const auto bank = key.upToFirstOccurrenceOf (":", false, false).getIntValue(), program = key.fromFirstOccurrenceOf (":", false, false).getIntValue();
        auto it = std::find_if (sf->presets.begin(), sf->presets.end(), [&] (const Sf2File::Preset& p) { return p.bank == bank && p.program == program; });
        if (key.isEmpty())
            it = sf->presets.begin();
        if (it == sf->presets.end())
        {
            error = "Preset " + key + " not found in " + file.getFileName();
            return nullptr;
        }
        const auto zoneIndex = juce::jlimit (0, (int) it->zones.size() - 1, itemValue (item, "zone", Sf2File::defaultZone (*it)));
        const auto& z = it->zones[(size_t) zoneIndex];
        const auto& h = sf->sampleHeaders[(size_t) z.sample];
        const auto frames = (long long) (sf->smplSize / 2);
        const auto start = (long long) h.start + z.startOffset, end = (long long) h.end + z.endOffset;
        if (start < 0 || end > frames || end - start < 4)
        {
            error = "Sample \"" + h.name + "\" points outside the sample data of " + file.getFileName();
            return nullptr;
        }
        auto data = std::make_unique<SampleData>();
        // Afinación de la zona (corrección del sample + coarse/fine): equivale a reproducir el sample a otra frecuencia
        data->sampleRate = h.rate * std::exp2 ((h.correction + z.fine + 100.0 * z.coarse) / 1200.0);
        data->name = it->name + " / " + h.name;
        const auto length = std::min (end - start, (long long) (60.0 * h.rate));
        data->truncated = length < end - start;
        const auto* pcm = static_cast<const uint8_t*> (sf->data.getData()) + sf->smplOffset + (size_t) start * 2;
        data->levels[0].resize ((size_t) length);
        for (long long i = 0; i < length; ++i)
            data->levels[0][(size_t) i] = (float) (int16_t) (uint16_t) (pcm[i * 2] | (pcm[i * 2 + 1] << 8)) / 32768.0f;
        const auto loopStart = (long long) h.loopStart + z.loopStartOffset - start, loopEnd = (long long) h.loopEnd + z.loopEndOffset - start;
        if ((z.mode == 1 || z.mode == 3) && loopStart >= 0 && loopEnd <= length && loopEnd - loopStart >= 2)
        {
            data->loopStart = (int) loopStart;
            data->loopEnd = (int) loopEnd;
        }
        data->rootKey = z.rootKey >= 0 && z.rootKey <= 127 ? z.rootKey : (h.originalPitch <= 127 ? h.originalPitch : 60);
        data->buildLevels();
        return data;
    }
};

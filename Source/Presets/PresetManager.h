// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Presets: fábrica (solo lectura) + usuario (un .xml por preset en %APPDATA%\KoniSynth\Presets).
// El preset actual se guarda como propiedad de apvts.state, así viaja con el estado del plugin.
// Versión del formato (atributo formatVersion; sin él = 1): al cargar, migrateValues lleva los valores de un formato
// anterior al actual; un preset de un formato posterior se carga con lo que se entiende y se avisa (lastLoadNote).
// Favoritos: un fichero de texto (una clave por línea) junto a la carpeta de presets.
// Todo salvo invalidateSnapshot() se llama solo desde el hilo de mensajes.
class PresetManager
{
public:
    struct Preset
    {
        juce::String name;
        bool factory = false;
        juce::File file;
        juce::String category = "Init";
        int engine = 0; // índice del parámetro "engine" que deja el preset (navegador: filtro por motor)
        juce::String playHint; // cómo tocarlo (FactoryPreset::playHint; en los de usuario, el que se guardó con él)
        int playLow = -1, playHigh = -1; // rango recomendado (notas MIDI; -1 = sin rango)
        // Categoría escrita en el fichero si no es una de presetCategories() (preset de una versión posterior): la lista lo
        // muestra en Init, pero Save la conserva en vez de reescribirla como Init. Vacía si es conocida
        juce::String unknownCategory {};
        // Etiquetas (1.2.1, Factory.h predefinedTags): las guardadas con el preset (atributo presetTags en los de usuario; las
        // editadas de un preset de fábrica, en config.settings) o, si no trae ninguna guardada, las de síntesis deducidas de su
        // configuración (synthesisTags). Sustituyen a las marcas "(s)" y "(π)" que se añadían tras el nombre
        juce::StringArray tags {};

        juce::String displayName() const { return name; }
    };

    // Etiquetas de síntesis deducidas de la configuración (reglas en Factory.h, synthesisTagNames). get (id): valor real del
    // parámetro en el preset (su valor por defecto si no lo trae); samplePath, osc2SamplePath y osc3SamplePath: ficheros de las
    // fuentes Sample del Synth (vacío = ninguno). Valores en el formato actual (los de usuario, ya migrados)
    template <typename Get>
    static juce::StringArray synthesisTags (Get&& get, const juce::String& samplePath, const juce::String& osc2SamplePath,
                                            const juce::String& osc3SamplePath)
    {
        juce::StringArray t;
        const auto add = [&t] (const char* tag) { t.addIfNotAlreadyThere (tag); };
        const auto on = [&get] (const char* id) { return get (id) > 0.0f; };
        const auto index = [&get] (const char* id) { return juce::roundToInt (get (id)); };
        switch (index ("engine"))
        {
            case 0: // Synth: las fuentes que suenan
                if (on ("osc1Level") || on ("osc2Level") || on ("subLevel")) add ("Analog");
                if (on ("complexOn") && on ("fmIndex")) add ("FM");
                if ((on ("wtLevel") && index ("wtTable") != 0) || (on ("osc2WtLevel") && index ("osc2WtTable") != 0)
                    || (on ("osc3WtLevel") && index ("osc3WtTable") != 0))
                    add ("Wavetable");
                if ((on ("sampleLevel") && samplePath.isNotEmpty()) || (on ("osc2SampleLevel") && osc2SamplePath.isNotEmpty())
                    || (on ("osc3SampleLevel") && osc3SamplePath.isNotEmpty()))
                    add ("Sample");
                if (on ("stringLevel") && index ("stringExcite") != 0) add ("Math");
                break;
            // Theremin, Stylophone, Omnichord, Polivoks, Minimoog, Aelita, Alisa y Bass Station
            case 1: case 3: case 4: case 8: case 17: case 19: case 20: case 21:
                add ("Analog");
                break;
            case 2: add ("Chip"); break;                                     // Casio VL-1
            case 5:                                                          // Drum Machine: según el kit
            {
                // Índices de drumModel (Layout.h): 4 DMX, 8 TR-707 y 9 TR-727, todo muestras; 6 SDS-V y 7 TR-909,
                // charles y platillos de ROM
                const auto kit = index ("drumModel");
                const auto isAllSamples = kit == 4 || kit >= 8;
                const auto hasSampledCymbals = kit == 6 || kit == 7;
                if (! isAllSamples)
                    add ("Analog");
                if (isAllSamples || hasSampledCymbals)
                    add ("Sample");
                break;
            }
            case 6: case 13: case 16: add ("FM"); break;                     // FM 6-Op, OPL, M-VAVE FM-1
            case 7: add ("Chip"); if (index ("chipVoice") == 5) add ("Sample"); break; // 8-Bit; DPCM
            case 9: case 18: add ("Additive"); break;                        // ANS; DDSP (suma de armónicos)
            case 10:                                                         // Mega Drive: según la voz
            {
                const auto v = index ("mdVoice"); // FM, FM + PSG, PSG Tone, PSG Noise, DAC Sample, FM Ch3 Special
                if (v == 0 || v == 1 || v == 5) add ("FM");
                if (v >= 1 && v <= 3) add ("Chip");
                if (v == 4) add ("Sample");
                break;
            }
            case 11: case 12: case 15: add ("Sample"); break;                // SNES, N64, Gravis UltraSound
            case 14: add ("LA"); break;                                      // MT-32
            default: break;
        }
        return t;
    }

    // Etiquetas de síntesis del sonido actual (la propuesta del diálogo al guardar)
    juce::StringArray currentSynthesisTags() const
    {
        return synthesisTags ([this] (const char* id)
                              {
                                  auto* p = apvts.getParameter (id);
                                  return p != nullptr ? p->convertFrom0to1 (p->getValue()) : 0.0f;
                              },
                              apvts.state.getProperty (sampleAttribute).toString(), apvts.state.getProperty (osc2SampleAttribute).toString(),
                              apvts.state.getProperty (osc3SampleAttribute).toString());
    }

    // Todas las etiquetas que ofrece el diálogo: las predefinidas, en su orden, y después las propias del usuario (config.settings,
    // clave customTags) y las que traigan presets importados, por orden alfabético
    juce::StringArray allTags() const
    {
        auto out = predefinedTags();
        juce::StringArray extra = customTags;
        for (const auto& p : presets)
            for (const auto& t : p.tags)
                if (! out.contains (t)) extra.addIfNotAlreadyThere (t);
        extra.sortNatural();
        for (const auto& t : extra)
            out.addIfNotAlreadyThere (t);
        return out;
    }
    bool isCustomTag (const juce::String& t) const { return ! predefinedTags().contains (t); }

    // Texto de una etiqueta: sin espacios a los lados ni el separador ';' (el de presetTags); vacío = no válida
    static juce::String cleanTag (const juce::String& t) { return t.removeCharacters (";\t\r\n").trim().substring (0, 40); }
    // osc2Wave / osc3Wave hasta el formato 7: Wavetable y Sample eran las opciones 10 y 11 (splitOscFamilies)
    static constexpr int legacyWaveTable = 10, legacyWaveSample = 11;

    // Cómo tocar el preset actual: propiedades del estado (no son parámetros). Las fija la carga de un preset, se pueden
    // editar desde el teclado en pantalla (cuentan como cambio sin guardar, "*") y las escribe Save / Save As
    static inline const juce::Identifier playHintProp { "playHint" }, playLowProp { "playLow" }, playHighProp { "playHigh" };

    // 1: hasta la 0.6 (sin atributo). 2: formatVersion y pluginVersion; thereminOn ya migrado a engine. 3: Osc 2 en modo Sample, con su
    // fichero (atributo osc2SamplePath). 4: tabla propia de Osc 2 en modo Wavetable (osc2WtTable, fichero en osc2WtPath) y
    // osc2Wave con Wavetable y Sample al final de la lista. 5: KSL de los operadores OPL en dB/oct (antes, en OPL2/OPL3, el valor
    // de registro: 1 = 3 dB/oct, 2 = 1,5 dB/oct). 6: sample propio de cada motor de consola (dpcmSamplePath, mdSamplePath,
    // snesSamplePath, n64SamplePath y sus parámetros de región); antes usaban el de la fuente Sample del Synth.
    // Sin cambio de formato (1.0.1): Osc 3 con Wavetable y Sample al final de osc3Wave (los índices anteriores no cambian),
    // osc3Sync / osc3WtPosition / osc3WtTable / osc3Sample* (ausentes: su valor por defecto) y los ficheros osc3SamplePath y
    // osc3WtPath (ausentes: sin fichero); complexModSource con Noise al final. 7 (1.0.1): Osc 3 con Oct -2..+2 (osc3Octave) en vez
    // de subOctave ("-1 oct" / "-2 oct") y Semi ±12 en vez de ±24 (osc3FromSub). 8 (1.0.1): Wavetable y Sample de Osc 2 / Osc 3
    // dejan de ser formas de onda y pasan a fuentes con su nivel (splitOscFamilies). 9 (1.0.1): cola MIDI del MT-32 con 4 tamaños
    // (mt32QueueFromFormat8). 10 (1.0.0): oplModel con el OPL (YM3526) delante de OPL2 (oplModelFromFormat9). 11 (1.1.0): gain
    // (lineal 0..1, 0,5 por defecto) pasa a outputGain en dB con el mismo nivel menos el nivel fijo del motor (engineTrimDb).
    // 12 (1.1.0): stringExcite, wtTable, osc2WtTable y osc3WtTable con None delante (capa apagada / sin tabla, nuevo valor por
    // defecto): los índices suben uno y, sin el valor, era el defecto anterior (Noise Burst, Basic Shapes)
    // 13 (1.1.0): Saw Up y Saw Down (en ese orden) en las formas de los osciladores y del LFO; nombres de las mezclas con su aparato
    // 14 (1.1.0): LP 18 y LP 6 del ladder en filterMode (tras LP 24 y tras LP 12)
    // 15 (1.1.0): Osc 2 y Osc 3 como fuentes de la matriz, delante de Noise (mtxSrc1..8: Noise pasa de 12 a 14)
    // 18 (1.1.0): pvRangeMode del Polivoks; los anteriores con DETUNE o ENV AMOUNT fuera del rango original, en Extended
    // 19 (1.1.0): secuenciador de 32 pasos; seqLength (1-32) sustituye a seqSteps (1-16), que solo se lee para migrar
    // 20 (1.1.0): styloModel con el S-1 entre 1968 y Gen X-2 (orden por año): Gen X-2 pasa de 1 a 2 (styloModelFromFormat19)
    // 21 (1.1.0): 4 ritmos de fábrica nuevos (Techno, Acid House, Acid Techno, Progressive House) tras los 29 anteriores, antes de
    // User 1-8: en drumPattern / drumPattern2, User 1-8 pasan de 30-37 a 34-41 (drumPatternFromFormat20)
    // 22 (1.1.0): los 13 clásicos del 909 en la biblioteca de ritmos (RhythmPatterns.h rhythmLibrary), tras los 33 de KoniSynth:
    // User 1-8 pasan de 34-41 a 47-54 (drumPatternFromFormat21)
    // 23 (1.1.0): 12 ritmos latinos para el set del TR-727 en la biblioteca, tras los clásicos del 909: User 1-8 pasan de 47-54
    // a 59-66 (drumPatternFromFormat22)
    // 24 (1.1.0): el TR-707 en drumModel, en su orden (índice 5, antes del 727): el TR-727 pasa de 5 a 6 (drumModelFromFormat23)
    // 25 (1.1.0): la PAiA 3750 (1977) en drumModel, en su orden (índice 1): del CR-78 en adelante, +1 (drumModelFromFormat24)
    // 26 (1.1.1): AM Depth, Symmetry y Timbre Mod en los destinos de la matriz, tras Timbre: las posiciones WT (17-19) suben tres
    // 27 (1.2.1): ancho de pulso propio de Osc 2 (osc2PulseWidth = pulseWidth, el que usaba) y Feedback con la ley del
    // preamplificador del Minimoog (feedbackFromFormat26: la misma ganancia en pequeña señal)
    // 28 (1.2.1): tabla Glottal (LF) entre Formant Sweep y User File en wtTable / osc2WtTable / osc3WtTable: User File pasa de 6
    // a 7 (glottalFromFormat27)
    // 29 (posterior a la 1.3.0): la Oberheim DMX (1981) en drumModel, en su orden (índice 4): del TR-606 en adelante, +1
    // (drumModelFromFormat28)
    // 30 (1.4.0): el Simmons SDS-V (1981) en drumModel, en su orden (índice 6): del TR-909 en adelante, +1
    // (drumModelFromFormat29)
    // 31 (1.4.0): los 20 ritmos de fábrica de la Mini Pops 7 en la biblioteca, tras los latinos: User 1-8 pasan de 59-66 a
    // 79-86 (drumPatternFromFormat30)
    static constexpr int formatVersion = 31;
    static int glottalFromFormat27 (int index) { return index >= 6 ? index + 1 : index; }
    // Feedback del formato 26 (ganancia x, tope 1) -> ley actual 27,6·audioTaper(x') (Synth.h): x' = log81(1 + 80·x/27,6)
    static float feedbackFromFormat26 (float x) { return x > 0.0f ? (float) (std::log1p (80.0 * x / 27.6) / std::log (81.0)) : 0.0f; }
    // Formato 26 -> 27 sobre valores reales (presets y estados de proyecto): get (id, defecto) y set (id, valor)
    template <typename Get, typename Set>
    static void migrateFormat26 (Get&& get, Set&& set, bool hasOsc2Pw)
    {
        if (! hasOsc2Pw)
            set ("osc2PulseWidth", get ("pulseWidth", 0.5f));
        set ("voiceFeedback", feedbackFromFormat26 (get ("voiceFeedback", 0.0f)));
    }
    static int modDestinationFromFormat25 (int index) { return index >= 17 ? index + 3 : index; }
    static int styloModelFromFormat19 (int index) { return index >= 1 ? index + 1 : index; }
    static int drumPatternFromFormat20 (int index) { return index > 29 ? index + 4 : index; } // 0 = Off, 1-29 de fábrica
    static int drumPatternFromFormat21 (int index) { return index > 33 ? index + 13 : index; } // 0 = Off, 1-33 de fábrica
    static int drumPatternFromFormat22 (int index) { return index > 46 ? index + 12 : index; } // 0 = Off, 1-46 de la biblioteca
    static int drumPatternFromFormat30 (int index) { return index > 58 ? index + 20 : index; } // 0 = Off, 1-58 de la biblioteca
    static int drumModelFromFormat23 (int index) { return index >= 5 ? index + 1 : index; }    // 5 = TR-727 -> 6
    static int drumModelFromFormat24 (int index) { return index >= 1 ? index + 1 : index; }    // 1 = CR-78 -> 2
    static int drumModelFromFormat28 (int index) { return index >= 4 ? index + 1 : index; }    // 4 = TR-606 -> 5
    static int drumModelFromFormat29 (int index) { return index >= 6 ? index + 1 : index; }    // 6 = TR-909 -> 7
    static int modSourceFromFormat14 (int index) { return index >= 12 ? index + 2 : index; }
    // Formato 15 -> 16 (1.1.0): destinos de la matriz en su orden lógico, con Osc 1 Pitch (Dsp/ModMatrix.h)
    static int modDestinationFromFormat15 (int index)
    {
        static constexpr int map[] { 0, 1, 3, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 4, 11, 19 };
        return index >= 0 && index < (int) std::size (map) ? map[index] : index;
    }

    // filterMode hasta el formato 13: LP 24 0, LP 12 1, BP 12 2 .. Dual LP 13; desde el 14, LP 24 0, LP 18 1, LP 12 2, LP 6 3,
    // BP 12 4 ..: LP 12 sube uno y lo demás dos. También lo usa setStateInformation
    static int ladderPolesFromFormat13 (int index) { return index <= 0 ? 0 : index == 1 ? 2 : index + 2; }

    // Hasta el formato 12: formas wave/osc2Wave/osc3Wave/modWave Sine 0, Triangle 1, Saw 2 (subía), Square 3, Tri-Saw 4 ..
    // Juno 9; LFO Sine 0, Triangle 1, Saw 2 (bajaba), Square 3, S&H 4, Random 5. Desde el 13, Saw Up 2 y Saw Down 3: en los
    // osciladores suben uno los índices desde Square; en el LFO, desde Saw (era Saw Down). También lo usa setStateInformation
    static int sawDownFromFormat12 (const juce::String& id, int index)
    {
        const auto lfo = id == "lfoShape" || id == "lfo2Shape";
        return index >= (lfo ? 2 : 3) ? index + 1 : index;
    }
    static constexpr const char* sawDownIds[] { "wave", "osc2Wave", "osc3Wave", "modWave", "lfoShape", "lfo2Shape" };

    // Hasta el formato 11: stringExcite Noise Burst 0 .. Mallet 11; tablas Basic Shapes 0 .. User File 5. Desde el 12, None 0 y
    // los demás un índice más. También lo usa KoniSynthProcessor::setStateInformation con los proyectos anteriores
    static int noneFirstFromFormat11 (const juce::String& id, int index)
    {
        return juce::jlimit (1, id == "stringExcite" ? 12 : 6, index + 1);
    }

    // oplModel hasta el formato 9: OPL2 0, OPL3 1, OPLL 2, VRC7 3; desde el 10, OPL (YM3526) 0 y los demás un índice más
    static int oplModelFromFormat9 (int index) { return juce::jlimit (1, 4, index + 1); }

    // mt32Queue hasta el formato 8: { 1024, 4096 }; desde el 9: { 512, 1024, 2048, 4096 }. Mismo tamaño de cola.
    // También lo usa KoniSynthProcessor::setStateInformation con los proyectos anteriores
    static int mt32QueueFromFormat8 (int index) { return index == 1 ? 3 : 1; }

    explicit PresetManager (APVTS& s) : apvts (s)
    {
        loadFavorites();
        loadTagSettings();
        refresh();
        if (! apvts.state.hasProperty (nameProp))
            setCurrent (presets.front()); // "Init" = valores por defecto
    }

    static juce::File userDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("KoniSynth").getChildFile ("Presets");
    }

    void refresh()
    {
        presets.clear();
        for (const auto& f : factoryPresets())
        {
            int engine = 0;
            for (const auto& v : f.values)
                if (v.id == "engine") engine = juce::roundToInt (v.value);
            presets.push_back ({ f.name, true, {}, f.category, engine, f.playHint, f.playLow, f.playHigh });
            // Etiquetas: las editadas por el usuario (config.settings) o las deducidas
            if (const auto it = factoryTags.find (f.name); it != factoryTags.end())
                presets.back().tags = it->second;
            else
                presets.back().tags = synthesisTags ([this, &f] (const char* id)
                                                     {
                                                         for (const auto& v : f.values)
                                                             if (v.id == id) return v.value;
                                                         return defaultValue (id);
                                                     }, f.samplePath, f.osc2SamplePath, juce::String()); // sin sample de Osc 3
        }

        auto files = userDirectory().findChildFiles (juce::File::findFiles, false, "*.xml");
        files.sort();
        for (const auto& f : files)
        {
            // Categoría del preset de usuario: atributo presetCategory (sin él, presets anteriores -> "Init")
            juce::String category ("Init"), hint;
            int engine = 0, low = -1, high = -1;
            const auto xml = juce::XmlDocument::parse (f);
            if (xml != nullptr && xml->hasTagName (xmlTag))
            {
                category = legacyCategory (xml->getStringAttribute (categoryAttribute, "Init"));
                hint = xml->getStringAttribute (playHintAttribute);
                low = xml->getIntAttribute (playLowAttribute, -1);
                high = xml->getIntAttribute (playHighAttribute, -1);
                engine = juce::roundToInt (xml->hasAttribute ("engine") ? xml->getDoubleAttribute ("engine")
                                                                        : (xml->getDoubleAttribute ("thereminOn") > 0.5 ? 1.0 : 0.0));
            }
            const auto known = presetCategories().contains (category);
            presets.push_back ({ f.getFileNameWithoutExtension(), false, f, known ? category : juce::String ("Init"), engine, hint, low, high,
                                 known ? juce::String() : category });
            if (xml != nullptr && xml->hasTagName (xmlTag))
            {
                // Etiquetas: las guardadas (presetTags, también vacío = ninguna); sin el atributo (anteriores a la 1.2.1), las
                // deducidas de sus valores ya migrados al formato actual
                if (xml->hasAttribute (tagsAttribute))
                    presets.back().tags = splitTags (xml->getStringAttribute (tagsAttribute));
                else
                {
                    std::map<juce::String, float> real;
                    for (int i = 0; i < xml->getNumAttributes(); ++i)
                        real[xml->getAttributeName (i)] = xml->getAttributeValue (i).getFloatValue();
                    migrateValues (real, xml->getIntAttribute (formatAttribute, 1));
                    presets.back().tags = synthesisTags ([this, &real] (const char* id)
                                                         {
                                                             const auto it = real.find (id);
                                                             return it != real.end() ? it->second : defaultValue (id);
                                                         },
                                                         xml->getStringAttribute (sampleAttribute), xml->getStringAttribute (osc2SampleAttribute),
                                                         xml->getStringAttribute (osc3SampleAttribute));
                }
            }
        }
    }

    // Valor real por defecto de un parámetro (0 si no existe)
    float defaultValue (const char* id) const
    {
        auto* p = apvts.getParameter (id);
        return p != nullptr ? p->convertFrom0to1 (p->getDefaultValue()) : 0.0f;
    }

    // presetTags: etiquetas separadas por ';'
    static juce::StringArray splitTags (const juce::String& text)
    {
        juce::StringArray out;
        for (const auto& t : juce::StringArray::fromTokens (text, ";", ""))
            if (const auto c = cleanTag (t); c.isNotEmpty()) out.addIfNotAlreadyThere (c);
        return out;
    }

    const std::vector<Preset>& getPresets() const { return presets; }

    // Favoritos (navegador). Clave: "F:" fábrica / "U:" usuario + nombre. Tienen un orden propio, el del usuario (las teclas
    // 1-9 cargan los nueve primeros); uno nuevo va al final. Las claves de presets que ya no existen se conservan en el
    // fichero (un preset de usuario renombrado fuera vuelve a su sitio) pero no cuentan para la posición
    bool isFavorite (size_t index) const { return index < presets.size() && favorites.count (favoriteKey (presets[index])) > 0; }
    void toggleFavorite (size_t index)
    {
        if (index >= presets.size()) return;
        const auto key = favoriteKey (presets[index]);
        if (favorites.erase (key)) favoriteOrder.removeString (key);
        else favorites.insert (key), favoriteOrder.add (key);
        saveFavorites();
    }

    // Índices de los presets favoritos que existen, en el orden del usuario
    std::vector<size_t> favoriteIndices() const
    {
        std::map<juce::String, size_t> byKey;
        for (size_t i = 0; i < presets.size(); ++i)
            byKey.emplace (favoriteKey (presets[i]), i);
        std::vector<size_t> out;
        for (const auto& k : favoriteOrder)
            if (const auto it = byKey.find (k); it != byKey.end())
                out.push_back (it->second);
        return out;
    }

    // Mueve el favorito del preset index delante del favorito del preset before (o al final si before no es favorito)
    void moveFavorite (size_t index, size_t before)
    {
        if (! isFavorite (index) || index == before) return;
        const auto key = favoriteKey (presets[index]);
        favoriteOrder.removeString (key);
        const auto at = isFavorite (before) ? favoriteOrder.indexOf (favoriteKey (presets[before])) : -1;
        favoriteOrder.insert (at, key); // -1: al final
        saveFavorites();
    }

    // Aviso de la última carga (preset de un formato posterior o con ajustes desconocidos); vacío si no hubo nada
    juce::String lastLoadNote;

    // Índice del preset de fábrica con ese nombre; -1 si no existe
    int factoryIndex (const juce::String& name) const
    {
        for (size_t i = 0; i < presets.size(); ++i)
            if (presets[i].factory && presets[i].name == name)
                return (int) i;
        return -1;
    }

    // Motor cargado ahora (índice del parámetro "engine"): el selector de la barra filtra por él
    int currentEngine() const
    {
        const auto* v = apvts.getRawParameterValue ("engine");
        return v != nullptr ? juce::roundToInt (v->load()) : 0;
    }

    int currentIndex() const
    {
        const auto name = apvts.state.getProperty (nameProp).toString();
        const bool factory = apvts.state.getProperty (factoryProp);

        for (size_t i = 0; i < presets.size(); ++i)
            if (presets[i].factory == factory && presets[i].name == name)
                return (int) i;
        return -1;
    }

    bool currentIsUser() const
    {
        const auto i = currentIndex();
        return i >= 0 && ! presets[(size_t) i].factory;
    }

    // Hilo de mensajes. Toda la carga es un solo paso de deshacer (onBulkChange true al empezar, false al terminar)
    juce::Result load (int index)
    {
        if (onBulkChange) onBulkChange (true);
        const auto result = loadInternal (index);
        if (onBulkChange) onBulkChange (false);
        return result;
    }

    std::function<void (bool begin)> onBulkChange;

    // "Keep ARP, SEQ and CHORD across presets" (pie del teclado, UI/ScaleBar.h): ajuste global (config.settings, clave
    // keepPlaySetup; apagado por defecto), común a las instancias del proceso. Encendido, cargar un preset (menú, navegador,
    // favoritos, motor, agente) no cambia el arpegiador, el secuenciador, Chord Memory ni el acorde aprendido. Arp BPM (Tempo)
    // también se queda: si no, el patrón que suena cambiaría de velocidad con cada preset. Lo conservado pasa a ser la
    // referencia del "*": cargar no marca el preset como modificado. Restaurar un proyecto no pasa por aquí
    static inline std::atomic<bool> keepPlaySetup { false };
    bool ignoreKeepPlaySetup = false; // render de pistas (Transport/StemRenderer.h): cada pista, con su preset completo
    static bool isPlaySetup (const juce::String& id)
    {
        return id.startsWith ("arp") || id.startsWith ("seq") || id.startsWith ("chord") // "chordLearned" es propiedad, no parámetro
            || id.startsWith ("stepNote") || id.startsWith ("stepOn") || id.startsWith ("stepTie");
    }

private:
    juce::Result loadInternal (int index)
    {
        const auto& preset = presets[(size_t) index];
        lastLoadNote = {};
        auto target = targetValues (preset, &lastLoadNote);
        if (! target)
            return juce::Result::fail ("Cannot read preset file:\n" + preset.file.getFullPathName());

        const auto keepPlay = keepPlaySetup.load() && ! ignoreKeepPlaySetup;
        for (auto* p : rangedParameters())
        {
            if (keepPlay && isPlaySetup (p->getParameterID()))
                continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost ((*target)[p->getParameterID()]);
            p->endChangeGesture();
        }

        setCurrent (preset);
        apvts.state.setProperty (playHintProp, preset.playHint, nullptr);
        apvts.state.setProperty (playLowProp, preset.playLow, nullptr);
        apvts.state.setProperty (playHighProp, preset.playHigh, nullptr);
        // Propiedades de texto (macros por frame, Dsp/FrameMacro.h): las del preset; si no las trae, vacías
        for (const auto* prop : textProperties())
        {
            if (keepPlay && isPlaySetup (prop)) // el acorde aprendido
                continue;
            juce::String value;
            if (preset.factory)
            {
                for (const auto& f : factoryPresets())
                    if (f.name == preset.name)
                        for (const auto& [id, v] : f.properties)
                            if (id == prop) value = v;
            }
            else if (const auto xml = juce::XmlDocument::parse (preset.file); xml != nullptr)
            {
                value = xml->getStringAttribute (prop);
            }
            apvts.state.setProperty (prop, value, nullptr);
        }
        markClean();


        // Ficheros del preset (sample, wavetable, IR). Los presets de usuario anteriores a la 0.3 no tienen estos atributos:
        // entonces no se tocan los ficheros cargados. Los de fábrica quitan los dos samples del Synth (no llevan ninguno) y
        // no tocan wavetable ni IR. El de Osc 2 en modo Sample no se hereda nunca: sin el atributo
        // (formato < 3) se quita, para que un preset no se guarde con el fichero de otro. El de Osc 3 (1.0.1), igual: sin el
        // atributo (presets anteriores), sin fichero. La tabla de Osc 3 sin el atributo no se toca (osc3WtTable ausente: Basic
        // Shapes en los presets anteriores al formato 12, None en los demás; ninguna usa fichero)
        if (! preset.factory)
            if (const auto xml = juce::XmlDocument::parse (preset.file); xml != nullptr && xml->hasAttribute ("ansUser"))
                apvts.state.setProperty ("ansUser", xml->getStringAttribute ("ansUser"), nullptr);
        if (onPresetFiles)
        {
            if (preset.factory)
            {
                for (const auto& f : factoryPresets())
                    if (f.name == preset.name)
                        onPresetFiles (f.samplePath, std::nullopt, std::nullopt, f.osc2SamplePath, std::nullopt, {}, juce::String(), std::nullopt);
            }
            else if (const auto xml = juce::XmlDocument::parse (preset.file); xml != nullptr)
            {
                // Tabla de Osc 2: su atributo; en un formato < 4 Osc 2 leía la de la fuente Wavetable (mismo fichero)
                const char* osc2Table = xml->hasAttribute (osc2WavetableAttribute) ? osc2WavetableAttribute
                                      : xml->getIntAttribute (formatAttribute, 1) < 4 && xml->hasAttribute (wavetableAttribute) ? wavetableAttribute : nullptr;
                // Samples de los motores de consola: su atributo; en un formato < 6, el motor del preset usaba el de la fuente Sample
                EngineSamplePaths consoles;
                for (size_t k = 0; k < 4; ++k)
                    if (xml->hasAttribute (engineSamples()[k].attribute))
                        consoles[k] = xml->getStringAttribute (engineSamples()[k].attribute);
                if (const auto k = engineSampleFor (xml->getIntAttribute ("engine", 0));
                    xml->getIntAttribute (formatAttribute, 1) < 6 && k >= 0 && xml->getStringAttribute (sampleAttribute).isNotEmpty())
                    consoles[(size_t) k] = xml->getStringAttribute (sampleAttribute);
                onPresetFiles (xml->hasAttribute (sampleAttribute) ? std::optional<juce::String> (xml->getStringAttribute (sampleAttribute)) : std::nullopt,
                               xml->hasAttribute (wavetableAttribute) ? std::optional<juce::String> (xml->getStringAttribute (wavetableAttribute)) : std::nullopt,
                               xml->hasAttribute (cabIrAttribute) ? std::optional<juce::String> (xml->getStringAttribute (cabIrAttribute)) : std::nullopt,
                               xml->getStringAttribute (osc2SampleAttribute),
                               osc2Table != nullptr ? std::optional<juce::String> (xml->getStringAttribute (osc2Table)) : std::nullopt, consoles,
                               xml->getStringAttribute (osc3SampleAttribute),
                               xml->hasAttribute (osc3WavetableAttribute) ? std::optional<juce::String> (xml->getStringAttribute (osc3WavetableAttribute))
                                                                          : std::nullopt);
            }
        }
        snapshotFiles(); // tras onPresetFiles (síncrono): las rutas que deja el preset, también las de ficheros que faltan
        return juce::Result::ok();
    }

    // Rutas de los ficheros del preset (propiedades de estado con el mismo nombre que su atributo en el .xml): samples de la
    // fuente Sample, Osc 2, Osc 3 y los motores de consola, wavetables de la fuente, Osc 2 y Osc 3, e IR de pantalla. No son
    // parámetros: isDirty las compara aparte para que cargar, cambiar o quitar un fichero marque el "*" y permita Save
    std::vector<juce::String> filePathProperties() const
    {
        std::vector<juce::String> ids { sampleAttribute, osc2SampleAttribute, osc3SampleAttribute, wavetableAttribute,
                                        osc2WavetableAttribute, osc3WavetableAttribute, cabIrAttribute };
        for (const auto& e : engineSamples())
            ids.push_back (e.attribute);
        return ids;
    }
    void snapshotFiles()
    {
        fileSnapshot.clear();
        for (const auto& id : filePathProperties())
            fileSnapshot[id] = apvts.state.getProperty (juce::Identifier (id)).toString();
    }

public:
    // Propiedades de estado de texto que forman parte de un preset: macros por frame de cada motor de consola,
    // asignaciones y nombres de las macros de interpretación (Params/PerfMacros.h), la voz DX7 cargada de un .syx
    // ("n|NOMBRE", pantalla del FM 6-Op; vacía en los de fábrica) y la ruta de ese .syx ("dx7Bank": su lista de voces en el
    // bloque FM y el Program Change; si falta al cargar, aviso con Locate... / Ignore)
    // (array estático: un std::initializer_list devuelto por valor apuntaría a un array temporal ya destruido)
    // y el orden de la cadena de efectos ("fxOrder"; vacío = el de siempre) y la receta de Math Models > Modal ("modalRecipe";
    // vacía = Soft Key, Engines/SynthData.h)
    // y la memoria del FM-1 ("fm1Memory", Base64: lo que su firmware guardó con SAVE; Engines/Fm1.h)
    // y el acorde aprendido de Chord Memory ("chordLearned": intervalos separados por comas; Midi/ChordMemory.h)
    // y las asignaciones de MIDI learn del preset ("midiMap": "param=src;...", KoniSynthProcessor::syncPresetLearn)
    // y la letra de las voces del DDSP con sus correcciones (Engines/DdspLyrics.h)
    static const std::array<const char*, 15>& textProperties()
    {
        static const std::array<const char*, 15> list { "chipMacros", "mdMacros", "snesMacros", "perfMacros", "perfMacroNames", "dx7Voice", "fxOrder",
                                                        "modalRecipe", "dx7Bank", "fm1Firmware", "fm1Memory", "chordLearned", "midiMap",
                                                        "ddspLyrics", "ddspLyricsEdits" };
        return list;
    }

    // Lo instala el procesador: aplica las rutas de fichero de un preset (hilo de mensajes). nullopt = no tocar ese fichero;
    // osc2SamplePath y osc3SamplePath siempre llegan (vacías = sin fichero). engineSamples: los de 8-Bit/DPCM, Mega Drive, SNES y N64
    using EngineSamplePaths = std::array<std::optional<juce::String>, 4>;
    std::function<void (std::optional<juce::String> samplePath, std::optional<juce::String> wavetablePath,
                        std::optional<juce::String> cabIrPath, juce::String osc2SamplePath,
                        std::optional<juce::String> osc2WavetablePath, EngineSamplePaths engineSamples,
                        juce::String osc3SamplePath, std::optional<juce::String> osc3WavetablePath)> onPresetFiles;

    // Sample propio de los motores de consola: atributo del preset (= propiedad del estado del procesador), motor que lo usa y
    // prefijo de sus parámetros de región (el DPCM no tenía región: no se copia)
    struct EngineSample { const char* attribute; int engine; const char* params; };
    static const std::array<EngineSample, 4>& engineSamples()
    {
        static const std::array<EngineSample, 4> list { { { "dpcmSamplePath", 7, nullptr }, { "mdSamplePath", 10, "mdSample" },
                                                          { "snesSamplePath", 11, "snesSample" }, { "n64SamplePath", 12, "n64Sample" } } };
        return list;
    }
    // Antes de tener sample propio (presets de formato < 6, proyectos sin la marca engineSamples), el motor de consola del preset
    // usaba el de la fuente Sample: índice en engineSamples() del motor 'engine', o -1
    static int engineSampleFor (int engine)
    {
        for (int k = 0; k < 4; ++k)
            if (engineSamples()[(size_t) k].engine == engine)
                return k;
        return -1;
    }

    juce::Result validateName (const juce::String& name) const
    {
        if (name.isEmpty())
            return juce::Result::fail ("The name cannot be empty.");
        if (juce::File::createLegalFileName (name) != name)
            return juce::Result::fail ("The name contains characters not allowed in file names.");
        for (const auto& f : factoryPresets())
            if (f.name.equalsIgnoreCase (name))
                return juce::Result::fail ("\"" + name + "\" is a factory preset name.");
        return juce::Result::ok();
    }

    bool userPresetExists (const juce::String& name) const { return fileFor (name).existsAsFile(); }

    // Exportar e importar presets de usuario (navegador). Un preset viaja como su .xml tal cual; el banco, como un .zip con
    // los .xml en la raíz. Los ficheros a los que apunta (samples, IR, wavetables) no viajan: el preset guarda sus rutas y, si
    // faltan al cargarlo, se avisa con Locate... / Ignore
    // Exportar: el fichero del preset con sus etiquetas escritas (presetTags), también las deducidas de un preset anterior a la
    // 1.2.1 que aún no las guardó: quien lo importa ve las mismas
    juce::Result exportPreset (size_t index, const juce::File& dest) const
    {
        if (index >= presets.size() || presets[index].factory)
            return juce::Result::fail ("Only user presets can be exported.");
        const auto text = exportText (presets[index]);
        if (text.isEmpty() || ! dest.replaceWithText (text))
            return juce::Result::fail ("Could not write " + dest.getFullPathName() + ".");
        return juce::Result::ok();
    }

    juce::Result exportAll (const juce::File& dest) const
    {
        juce::ZipFile::Builder zip;
        int n = 0;
        for (const auto& p : presets)
            if (! p.factory && p.file.existsAsFile())
                if (const auto text = exportText (p); text.isNotEmpty())
                    zip.addEntry (std::make_unique<juce::MemoryInputStream> (text.toRawUTF8(), text.getNumBytesAsUTF8(), true), 9, p.file.getFileName(),
                                  p.file.getLastModificationTime()), ++n;
        if (n == 0)
            return juce::Result::fail ("There are no user presets to export.");
        dest.deleteFile(); // FileOutputStream añade al final de un fichero existente (el selector ya confirmó sobrescribir)
        juce::FileOutputStream out (dest);
        if (! out.openedOk() || ! zip.writeToStream (out, nullptr))
            return juce::Result::fail ("Could not write " + dest.getFullPathName() + ".");
        return juce::Result::ok();
    }

    // Presets legibles de un .xml o de un .zip (solo los .xml del archivo, sin sus carpetas): etiqueta KoniSynthPreset, nombre
    // válido (validateName: no el de un preset de fábrica) y hasta 4 MB cada uno (un preset ocupa unos 30 kB). La versión de
    // formato no se comprueba aquí: al cargarlo, migrateValues lo trae al actual o avisa si es de una versión posterior
    struct Incoming { juce::String name, text; };
    std::vector<Incoming> readImport (const juce::File& f, juce::StringArray& rejected) const
    {
        constexpr juce::int64 maxBytes = 4 << 20;
        std::vector<Incoming> out;
        const auto accept = [&] (const juce::String& fileName, const juce::String& text)
        {
            const auto name = fileName.upToLastOccurrenceOf (".", false, false);
            const auto xml = juce::XmlDocument::parse (text);
            if (xml == nullptr || ! xml->hasTagName (xmlTag))
                rejected.add (fileName + ": not a KoniSynth preset");
            else if (auto r = validateName (name); r.failed())
                rejected.add (fileName + ": " + r.getErrorMessage());
            else
                out.push_back ({ name, text });
        };
        if (f.hasFileExtension ("zip"))
        {
            juce::ZipFile zip (f);
            for (int i = 0; i < zip.getNumEntries(); ++i)
            {
                const auto* e = zip.getEntry (i);
                const auto fileName = e->filename.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
                if (! fileName.endsWithIgnoreCase (".xml"))
                    continue;
                if (e->uncompressedSize > maxBytes) { rejected.add (fileName + ": too large"); continue; }
                if (std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i)); in != nullptr)
                    accept (fileName, in->readEntireStreamAsString());
                else
                    rejected.add (fileName + ": could not be read");
            }
        }
        else if (f.getSize() > maxBytes)
            rejected.add (f.getFileName() + ": too large");
        else
            accept (f.getFileName(), f.loadFileAsString());
        return out;
    }

    // Escribe un preset importado en la carpeta de usuario (sobrescribe si existe: la confirmación la pide la UI)
    juce::Result writeImported (const Incoming& p)
    {
        userDirectory().createDirectory();
        if (! fileFor (p.name).replaceWithText (p.text))
            return juce::Result::fail ("Could not write " + fileFor (p.name).getFullPathName() + ".");
        // Sus etiquetas propias pasan a la lista del usuario (las ofrece el diálogo aunque luego se borre el preset)
        if (const auto xml = juce::XmlDocument::parse (p.text); xml != nullptr && xml->hasAttribute (tagsAttribute))
        {
            rememberCustomTags (splitTags (xml->getStringAttribute (tagsAttribute)));
            saveTagSettings();
        }
        return juce::Result::ok();
    }

    // Texto de un preset de usuario para exportarlo, con presetTags = sus etiquetas (vacío si no se puede leer)
    juce::String exportText (const Preset& p) const
    {
        auto xml = juce::XmlDocument::parse (p.file);
        if (xml == nullptr || ! xml->hasTagName (xmlTag))
            return {};
        xml->setAttribute (tagsAttribute, p.tags.joinIntoString (";"));
        return xml->toString();
    }

    // Crea o sobrescribe (la confirmación de sobrescritura la pide la UI). tags: las elegidas en el diálogo; sin ellas (agente
    // MCP), las de síntesis del sonido actual
    juce::Result saveAs (const juce::String& name, const juce::String& category, std::optional<juce::StringArray> tags = std::nullopt)
    {
        if (auto r = validateName (name); r.failed())
            return r;

        // La indicación y el rango del estado (los del preset actual, editados o no) pasan al nuevo
        const auto file = fileFor (name);
        if (auto r = write (file, category, tags ? *tags : currentSynthesisTags()); r.failed())
            return r;

        refresh();
        setCurrent ({ name, false, file, category });
        markClean();
        return juce::Result::ok();
    }

    // Sobrescribe el preset de usuario actual con los valores actuales.
    juce::Result save()
    {
        if (! currentIsUser())
            return juce::Result::fail ("Only user presets can be overwritten.");

        const auto& current = presets[(size_t) currentIndex()];
        if (auto r = write (current.file, current.unknownCategory.isNotEmpty() ? current.unknownCategory : current.category, current.tags); r.failed())
            return r;

        refresh(); // la indicación y el rango guardados pasan a la lista (navegador, display)
        markClean();
        return juce::Result::ok();
    }

    juce::Result rename (const juce::String& newName)
    {
        if (! currentIsUser())
            return juce::Result::fail ("Only user presets can be renamed.");
        const auto& p = presets[(size_t) currentIndex()];
        return editPreset ((size_t) currentIndex(), newName, p.unknownCategory.isNotEmpty() ? p.unknownCategory : p.category, p.tags);
    }

    // Diálogo Edit preset: nombre, categoría y etiquetas del preset index, sin tocar sus valores (no guarda el sonido actual).
    // De fábrica, solo las etiquetas (config.settings, clave factoryTags). Si es el preset cargado, lo sigue siendo
    juce::Result editPreset (size_t index, const juce::String& newName, const juce::String& category, const juce::StringArray& tags)
    {
        if (index >= presets.size())
            return juce::Result::fail ("No preset selected.");
        const auto old = presets[index]; // copia: refresh rehace la lista
        const auto wasCurrent = (int) index == currentIndex();
        juce::StringArray clean;
        for (const auto& t : tags)
            if (const auto c = cleanTag (t); c.isNotEmpty()) clean.addIfNotAlreadyThere (c);
        rememberCustomTags (clean);

        if (old.factory)
        {
            factoryTags[old.name] = clean;
            saveTagSettings();
            refresh();
            return juce::Result::ok();
        }

        auto file = old.file;
        if (newName != old.name)
        {
            if (auto r = validateName (newName); r.failed())
                return r;
            const auto target = fileFor (newName);
            // En Windows los nombres no distinguen mayúsculas: "pad" -> "Pad" es el mismo fichero.
            if (target.existsAsFile() && ! newName.equalsIgnoreCase (old.name))
                return juce::Result::fail ("A user preset named \"" + newName + "\" already exists.");
            if (! old.file.moveFileTo (target))
                return juce::Result::fail ("Cannot rename:\n" + old.file.getFullPathName());
            file = target;

            // El favorito (y su puesto en el orden propio) sigue al preset: la clave lleva el nombre
            const auto oldKey = favoriteKey (old), newKey = juce::String ("U:") + newName;
            if (oldKey != newKey && favorites.erase (oldKey) > 0)
            {
                favorites.insert (newKey);
                const auto at = favoriteOrder.indexOf (oldKey);
                if (at >= 0) favoriteOrder.set (at, newKey); else favoriteOrder.add (newKey);
                saveFavorites();
            }
        }
        if (auto r = rewriteInfo (file, category, clean); r.failed())
            return r;

        refresh();
        if (wasCurrent)
            setCurrent ({ newName, false, file, presetCategories().contains (category) ? category : juce::String ("Init") });
        return juce::Result::ok();
    }

    // Etiquetas propias: crear, renombrar (en todos los presets que la llevan) y borrar (se quita de todos). Las predefinidas no
    // se renombran ni se borran: solo se quitan de cada preset
    juce::Result addCustomTag (const juce::String& tag)
    {
        const auto t = cleanTag (tag);
        if (t.isEmpty()) return juce::Result::fail ("Empty tag.");
        if (allTags().contains (t)) return juce::Result::ok();
        customTags.add (t);
        saveTagSettings();
        return juce::Result::ok();
    }
    juce::Result renameTag (const juce::String& from, const juce::String& to) { return replaceTag (from, cleanTag (to)); }
    juce::Result removeTag (const juce::String& tag) { return replaceTag (tag, {}); }

    juce::Result remove()
    {
        if (! currentIsUser())
            return juce::Result::fail ("Only user presets can be deleted.");

        const auto file = presets[(size_t) currentIndex()].file;
        if (! file.deleteFile())
            return juce::Result::fail ("Cannot delete:\n" + file.getFullPathName());

        refresh();
        setCurrent ({}); // sin preset; los parámetros se quedan como están
        return juce::Result::ok();
    }

    // true si algún parámetro difiere del preset cargado (tolerancia 1e-4 en escala 0..1).
    bool isDirty()
    {
        const auto index = currentIndex();
        if (index < 0)
            return false;

        if (! ensureSnapshot (index))
            return false;

        for (auto* p : rangedParameters())
            if (std::abs (p->getValue() - snapshot[p->getParameterID()]) > 1.0e-4f)
                return true;
        for (const auto& [prop, text] : textSnapshot) // macros editadas (sin referencia tras restaurar el host: no se comparan)
            if (apvts.state.getProperty (prop).toString() != text)
                return true;
        for (const auto& [prop, path] : fileSnapshot) // sample, wavetable o IR cargado, cambiado o quitado
            if (apvts.state.getProperty (juce::Identifier (prop)).toString() != path)
                return true;
        return false;
    }

    void invalidateSnapshot() { snapshotValid = false; } // seguro desde cualquier hilo

    // Valor normalizado (0..1) de un parámetro en el preset cargado: la misma referencia que el "*" de isDirty. Sin preset
    // cargado, o si el parámetro no forma parte de los presets (el pad del theremin), nada. Lo consultan los mandos varias
    // veces por segundo (Knob: marca del valor del preset): el índice del preset se recalcula solo si cambia el preset
    // cargado o la lista. Hilo de mensajes
    std::optional<float> presetValue (const juce::String& id)
    {
        refreshReference();
        if (refIndex < 0 || refIndex >= (int) presets.size() || ! ensureSnapshot (refIndex))
            return std::nullopt;
        const auto it = snapshot.find (id);
        if (it == snapshot.end())
            return std::nullopt;
        return it->second;
    }

    // Sello de la referencia de presetValue: cambia al cambiar el preset cargado o la lista, al rehacerse la instantánea
    // (guardar, restaurar el host) y al invalidarse. Los mandos (ParamMarkHub, UI/Widgets.h) solo vuelven a comparar su
    // valor con el preset cuando cambia; si no, les basta su propio cambio de valor. tick: el del temporizador común, para
    // comprobar el estado una sola vez por tic aunque lo pidan cientos de mandos. Hilo de mensajes
    int referenceStamp (juce::uint64 tick)
    {
        if (tick != stampTick)
        {
            stampTick = tick;
            refreshReference();
            if (const bool valid = snapshotValid.load(); valid != stampValid)
            {
                stampValid = valid;
                ++refStamp;
            }
        }
        return refStamp;
    }

private:
    void refreshReference()
    {
        const auto name = apvts.state.getProperty (nameProp).toString();
        const bool factory = apvts.state.getProperty (factoryProp);
        if (name != refName || factory != refFactory || presets.size() != refCount)
        {
            refName = name;
            refFactory = factory;
            refCount = presets.size();
            refIndex = currentIndex();
            ++refStamp;
        }
    }

    using Values = std::map<juce::String, float>; // id -> valor normalizado 0..1

    static inline const juce::Identifier nameProp { "presetName" }, factoryProp { "presetFactory" };
    static constexpr const char* xmlTag = "KoniSynthPreset";
    static constexpr const char* categoryAttribute = "presetCategory"; // no es un ID de parámetro: targetValues lo ignora
    static constexpr const char* playHintAttribute = "playHint";       // texto: tampoco es un parámetro
    static constexpr const char* playLowAttribute = "playLow", * playHighAttribute = "playHigh"; // notas MIDI del rango
    static constexpr const char* formatAttribute = "formatVersion", * versionAttribute = "pluginVersion";
    static constexpr const char* tagsAttribute = "presetTags";         // etiquetas separadas por ';' (1.2.1; sin cambio de formato)

    std::set<juce::String> favorites; // búsqueda (isFavorite se llama por fila y por recuento de filtro)
    juce::StringArray favoriteOrder;  // las mismas claves, en el orden del usuario
    static inline const juce::String favoritesOrderedMark { "#ordered" };
    static juce::String favoriteKey (const Preset& p) { return (p.factory ? "F:" : "U:") + p.name; }
    // En config.settings (clave favorites), con el mismo texto que el favorites.txt de versiones anteriores (marca de orden y
    // una clave por línea), que se migra y se borra
    void loadFavorites()
    {
        juce::StringArray lines;
        lines.addLines (configText ("favorites", "favorites.txt"));
        const auto ordered = lines.size() > 0 && lines[0].trim() == favoritesOrderedMark;
        for (const auto& l : lines)
            if (const auto k = l.trim(); k.isNotEmpty() && ! k.startsWithChar ('#') && favorites.insert (k).second)
                favoriteOrder.add (k);
        // Fichero anterior al orden propio (sin la marca): el orden que tenían las teclas 1-9, por nombre (natural)
        if (! ordered)
            std::stable_sort (favoriteOrder.begin(), favoriteOrder.end(), [] (const juce::String& a, const juce::String& b)
                              { return a.substring (2).compareNatural (b.substring (2)) < 0; });
    }
    void saveFavorites() const
    {
        setConfigText ("favorites", favoritesOrderedMark + "\n" + favoriteOrder.joinIntoString ("\n"));
    }

    // Etiquetas en config.settings: customTags (una por línea) y factoryTags (las editadas de cada preset de fábrica: una línea
    // por preset, "nombre<tab>etiqueta;etiqueta"; una línea sin etiquetas = el usuario quitó todas)
    juce::StringArray customTags;
    std::map<juce::String, juce::StringArray> factoryTags;
    void loadTagSettings()
    {
        customTags.clear();
        for (const auto& l : juce::StringArray::fromLines (configText ("customTags")))
            if (const auto t = cleanTag (l); t.isNotEmpty()) customTags.addIfNotAlreadyThere (t);
        factoryTags.clear();
        for (const auto& l : juce::StringArray::fromLines (configText ("factoryTags")))
            if (const auto tab = l.indexOfChar ('\t'); tab > 0)
                factoryTags[l.substring (0, tab)] = splitTags (l.substring (tab + 1));
    }
    void saveTagSettings() const
    {
        setConfigText ("customTags", customTags.joinIntoString ("\n"));
        juce::StringArray lines;
        for (const auto& [name, tags] : factoryTags)
            lines.add (name + "\t" + tags.joinIntoString (";"));
        setConfigText ("factoryTags", lines.joinIntoString ("\n"));
    }
    // Las etiquetas nuevas que no son predefinidas pasan a la lista propia (las ofrece el diálogo aunque ningún preset las lleve)
    void rememberCustomTags (const juce::StringArray& tags)
    {
        for (const auto& t : tags)
            if (isCustomTag (t) && ! customTags.contains (t)) customTags.add (t);
    }

    // Categoría y etiquetas en el fichero de un preset de usuario, sin tocar el resto
    juce::Result rewriteInfo (const juce::File& file, const juce::String& category, const juce::StringArray& tags) const
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (xmlTag))
            return juce::Result::fail ("Cannot read preset file:\n" + file.getFullPathName());
        if (category.isNotEmpty())
            xml->setAttribute (categoryAttribute, category);
        xml->setAttribute (tagsAttribute, tags.joinIntoString (";"));
        return xml->writeTo (file) ? juce::Result::ok() : juce::Result::fail ("Cannot write:\n" + file.getFullPathName());
    }

    // Renombra (to no vacío) o quita (to vacío) una etiqueta propia en la lista, en los presets de usuario y en los de fábrica
    // editados. Si to ya existe, los presets que llevaban las dos se quedan con una
    juce::Result replaceTag (const juce::String& from, const juce::String& to)
    {
        if (! isCustomTag (from))
            return juce::Result::fail ("Predefined tags cannot be renamed or deleted.");
        const auto swap = [&from, &to] (juce::StringArray tags)
        {
            const auto at = tags.indexOf (from);
            if (at < 0) return tags;
            tags.remove (at);
            if (to.isNotEmpty() && ! tags.contains (to)) tags.insert (at, to);
            return tags;
        };
        for (const auto& p : presets)
            if (! p.factory && p.tags.contains (from))
                if (auto r = rewriteInfo (p.file, {}, swap (p.tags)); r.failed())
                    return r;
        for (auto& [name, tags] : factoryTags)
            tags = swap (tags);
        const auto at = customTags.indexOf (from);
        customTags.removeString (from);
        if (to.isNotEmpty() && ! allTags().contains (to)) customTags.insert (at, to);
        saveTagSettings();
        refresh();
        return juce::Result::ok();
    }
    // Mismos nombres que las propiedades de estado del procesador (samplePathProp, osc2SamplePathProp, osc3SamplePathProp, wtPathProp,
    // osc2WtPathProp, osc3WtPathProp)
    static constexpr const char* sampleAttribute = "samplePath";
    static constexpr const char* osc2SampleAttribute = "osc2SamplePath", * osc3SampleAttribute = "osc3SamplePath";
    static constexpr const char* wavetableAttribute = "wtPath", * osc2WavetableAttribute = "osc2WtPath", * osc3WavetableAttribute = "osc3WtPath";
    static constexpr const char* cabIrAttribute = "cabIrPath";

    // Parámetros que forman parte de un preset. Quedan fuera los de interpretación (los pads X/Y):
    // tocar no debe marcar el preset como modificado ni guardarse en él.
    juce::Array<juce::RangedAudioParameter*> rangedParameters() const
    {
        juce::Array<juce::RangedAudioParameter*> result;
        for (auto* p : apvts.processor.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                if (const auto& id = rp->getParameterID();
                    id != "thereminPitch" && id != "thereminVolume" && id != "padX" && id != "padY" && id != "padLow" && id != "padHigh")
                    result.add (rp);
        return result;
    }

    juce::File fileFor (const juce::String& name) const { return userDirectory().getChildFile (name + ".xml"); }

    void setCurrent (const Preset& p)
    {
        apvts.state.setProperty (nameProp, p.name, nullptr);
        apvts.state.setProperty (factoryProp, p.factory, nullptr);
    }

    // Referencia de los valores del preset: tras restaurar el estado el host, se recalcula sin aplicarla
    bool ensureSnapshot (int index)
    {
        if (snapshotValid)
            return true;
        auto target = targetValues (presets[(size_t) index]);
        if (! target)
            return false;
        snapshot = std::move (*target);
        textSnapshot.clear();
        snapshotFiles(); // sin referencia del preset para los ficheros: los del estado restaurado
        snapshotValid = true;
        ++refStamp;
        return true;
    }

    void markClean()
    {
        snapshot.clear();
        for (auto* p : rangedParameters())
            snapshot[p->getParameterID()] = p->getValue();
        textSnapshot.clear();
        for (const auto* prop : textProperties())
            if (juce::String (prop) != "fm1Memory") // (la memoria del FM-1 la cambia el propio aparato al arrancar: no marca el "*")
                textSnapshot[prop] = apvts.state.getProperty (prop).toString();
        for (const auto& prop : { playHintProp, playLowProp, playHighProp }) // editar cómo tocarlo también marca el "*"
            textSnapshot[prop.toString()] = apvts.state.getProperty (prop).toString();
        snapshotFiles(); // Save / Save As: los ficheros guardados. En una carga, loadInternal la repite tras restaurarlos
        snapshotValid = true;
        ++refStamp;
    }

    // Migración de un formato anterior (valores en unidades reales, por ID). Un paso por versión; cada uno deja el formato
    // siguiente. Para añadir uno: subir formatVersion y añadir aquí "if (from < N) { ... }"
    static void migrateValues (std::map<juce::String, float>& real, int from)
    {
        // 18 -> 19: la longitud del patrón pasa de seqSteps (1-16) a seqLength (1-32), con el mismo valor; sin seqSteps, su
        // defecto (16), que es el de seqLength. Los pasos 17-32 no vienen en el preset: quedan por defecto y no suenan
        if (from < 19 && real.count ("seqLength") == 0 && real.count ("seqSteps") != 0)
            real["seqLength"] = (float) juce::jlimit (1, 16, juce::roundToInt (real["seqSteps"]));
        // 19 -> 20: el S-1 entra en styloModel en el índice 1; el Gen X-2 (1) pasa a 2
        if (from < 20)
            if (const auto it = real.find ("styloModel"); it != real.end())
                it->second = (float) styloModelFromFormat19 (juce::roundToInt (it->second));
        // 20 -> 21: ritmos de fábrica nuevos delante de User 1-8
        if (from < 21)
            for (const auto* id : { "drumPattern", "drumPattern2" })
                if (const auto it = real.find (id); it != real.end())
                    it->second = (float) drumPatternFromFormat20 (juce::roundToInt (it->second));
        // 21 -> 22: los clásicos del 909 delante de User 1-8
        if (from < 22)
            for (const auto* id : { "drumPattern", "drumPattern2" })
                if (const auto it = real.find (id); it != real.end())
                    it->second = (float) drumPatternFromFormat21 (juce::roundToInt (it->second));
        // 22 -> 23: los latinos del 727 delante de User 1-8
        if (from < 23)
            for (const auto* id : { "drumPattern", "drumPattern2" })
                if (const auto it = real.find (id); it != real.end())
                    it->second = (float) drumPatternFromFormat22 (juce::roundToInt (it->second));
        // 23 -> 24: el TR-707 delante del TR-727 en drumModel
        if (from < 24)
            if (const auto it = real.find ("drumModel"); it != real.end())
                it->second = (float) drumModelFromFormat23 (juce::roundToInt (it->second));
        // 24 -> 25: la PAiA 3750 delante del CR-78 en drumModel
        if (from < 25)
            if (const auto it = real.find ("drumModel"); it != real.end())
                it->second = (float) drumModelFromFormat24 (juce::roundToInt (it->second));
        // 28 -> 29: la DMX delante del TR-606 en drumModel
        if (from < 29)
            if (const auto it = real.find ("drumModel"); it != real.end())
                it->second = (float) drumModelFromFormat28 (juce::roundToInt (it->second));
        // 29 -> 30: el SDS-V delante del TR-909 en drumModel
        if (from < 30)
            if (const auto it = real.find ("drumModel"); it != real.end())
                it->second = (float) drumModelFromFormat29 (juce::roundToInt (it->second));
        // 30 -> 31: los ritmos de la Mini Pops 7 delante de User 1-8
        if (from < 31)
            for (const auto* id : { "drumPattern", "drumPattern2" })
                if (const auto it = real.find (id); it != real.end())
                    it->second = (float) drumPatternFromFormat30 (juce::roundToInt (it->second));
        if (from < 2) // 1 -> 2: presets anteriores a "engine": thereminOn = 1 -> engine = Theremin
            if (real.count ("engine") == 0 && real.count ("thereminOn") != 0)
                real["engine"] = real["thereminOn"] > 0.5f ? 1.0f : 0.0f;
        // 2 -> 3: ningún valor cambia. osc2Wave no podía valer Sample (5) y los parámetros osc2Sample* ausentes toman su valor
        // por defecto; el fichero de Osc 2 (osc2SamplePath) ausente se quita al cargar (loadInternal)
        if (from < 4) // 3 -> 4: Osc 2 leía la tabla de la fuente Wavetable; su tabla propia empieza siendo la misma.
        {             // osc2Wave: Wavetable (4) y Sample (5) pasan al final (10, 11) y las mezclas 6..11 a 4..9
            if (real.count ("osc2WtTable") == 0)
                real["osc2WtTable"] = real.count ("wtTable") != 0 ? real["wtTable"] : 0.0f;
            if (const auto it = real.find ("osc2Wave"); it != real.end())
                it->second = (float) osc2WaveFromFormat3 (juce::roundToInt (it->second));
        }
        if (from < 5) // 4 -> 5: KSL del OPL en dB/oct; con OPL2/OPL3 se intercambian 1 y 2 para que suene igual
            swapOplKslIfRegisterOrder (real);
        if (from < 6) // 5 -> 6: el motor de consola del preset toma la región de la fuente Sample para su sample propio
            copySampleRegionToEngine ([&real] (const juce::String& id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; },
                                      [&real] (const juce::String& id, float v) { real[id] = v; });
        if (from < 7) // 6 -> 7: subOctave + Semi ±24 -> osc3Octave + Semi ±12, con la misma afinación
        {
            const auto get = [&real] (const char* id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; };
            const auto [octave, semi] = osc3FromSub (juce::roundToInt (get ("subOctave", 0.0f)), juce::roundToInt (get ("osc3Semi", 0.0f)));
            real["osc3Octave"] = (float) octave;
            real["osc3Semi"] = (float) semi;
            real.erase ("subOctave");
        }
        if (from < 8) // 7 -> 8: Wavetable / Sample de Osc 2 y Osc 3, de forma de onda a fuente con su nivel
            splitOscFamilies ([&real] (const char* id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; },
                              [&real] (const char* id, float v) { real[id] = v; });
        if (from < 9) // 8 -> 9: cola del MT-32 de { 1024, 4096 } a { 512, 1024, 2048, 4096 }
            if (const auto it = real.find ("mt32Queue"); it != real.end())
                it->second = (float) mt32QueueFromFormat8 (juce::roundToInt (it->second));
        if (from < 10) // 9 -> 10: el OPL (YM3526) entra delante de OPL2 en oplModel
            if (const auto it = real.find ("oplModel"); it != real.end())
                it->second = (float) oplModelFromFormat9 (juce::roundToInt (it->second));
        if (from < 11) // 10 -> 11: gain lineal 0..1 (0,5 por defecto) -> outputGain en dB, mismo nivel (engineTrimDb va antes)
        {
            const auto engine = real.count ("engine") != 0 ? juce::roundToInt (real["engine"]) : 0;  // (thereminOn ya migrado: paso 2)
            real["outputGain"] = juce::jlimit (gainDbMin, gainDbMax,
                                               gainDbFromLinear (real.count ("gain") != 0 ? real["gain"] : 0.5f) - engineTrimFor (engine));
            real.erase ("gain");
        }
        if (from < 12) // 11 -> 12: None (0) delante en Math Model y en las tres tablas
            for (const auto* id : { "stringExcite", "wtTable", "osc2WtTable", "osc3WtTable" })
                real[id] = (float) noneFirstFromFormat11 (id, real.count (id) != 0 ? juce::roundToInt (real[id]) : 0);
        if (from < 16) // 15 -> 16: destinos de la matriz en su orden lógico, con Osc 1 Pitch
            for (int i = 1; i <= ModMatrix::numSlots; ++i)
                if (const auto it = real.find ("mtxDst" + juce::String (i)); it != real.end())
                    it->second = (float) modDestinationFromFormat15 (juce::roundToInt (it->second));
        if (from < 28) // 27 -> 28: Glottal (LF) delante de User File en las tres tablas (tras el paso 11 -> 12)
            for (const auto* id : { "wtTable", "osc2WtTable", "osc3WtTable" })
                if (const auto it = real.find (id); it != real.end())
                    it->second = (float) glottalFromFormat27 (juce::roundToInt (it->second));
        if (from < 27) // 26 -> 27: ancho de Osc 2 y ley del Feedback
            migrateFormat26 ([&real] (const juce::String& id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; },
                             [&real] (const juce::String& id, float v) { real[id] = v; }, real.count ("osc2PulseWidth") != 0);
        if (from < 26) // 25 -> 26 (tras el paso anterior, que deja los índices del formato 16)
            for (int i = 1; i <= ModMatrix::numSlots; ++i)
                if (const auto it = real.find ("mtxDst" + juce::String (i)); it != real.end())
                    it->second = (float) modDestinationFromFormat25 (juce::roundToInt (it->second));
        if (from < 15) // 14 -> 15: Osc 2 y Osc 3 delante de Noise en las fuentes de la matriz
            for (int i = 1; i <= ModMatrix::numSlots; ++i)
                if (const auto it = real.find ("mtxSrc" + juce::String (i)); it != real.end())
                    it->second = (float) modSourceFromFormat14 (juce::roundToInt (it->second));
        if (from < 14 && real.count ("filterMode") != 0) // 13 -> 14: LP 18 y LP 6 en filterMode
            real["filterMode"] = (float) ladderPolesFromFormat13 (juce::roundToInt (real["filterMode"]));
        if (from < 13) // 12 -> 13: Saw Up / Saw Down. Sin el valor, el defecto, que es la misma forma (Osc 3: Square, ahora 4)
            for (const auto* id : sawDownIds)
                if (real.count (id) != 0)
                    real[id] = (float) sawDownFromFormat12 (id, juce::roundToInt (real[id]));
        if (from < 17) // 16 -> 17 (al final: con los índices ya migrados): Level de Math Model y de las tablas / su compensación
            layerMakeupFromFormat16 ([&real] (const char* id) { return real.count (id) != 0 ? real[id] : 0.0f; },
                                     [&real] (const char* id, float v) { real[id] = v; });
        if (from < 18) // 17 -> 18: rango Original del Polivoks
            polivoksRangeFromFormat17 ([&real] (const char* id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; },
                                       [&real] (const char* id, float v) { real[id] = v; });
    }

public:
    // Formato 17 -> 18: pvRangeMode (nuevo, Original por defecto) limita DETUNE a -4,98..+3,86 st, ENV AMOUNT a >= 0, y
    // ЧАСТОТА del LFO, GLIDE y los tiempos de las envolventes a los del esquema (PolivoksRange). Un preset o estado anterior
    // con valores fuera pasa a Extended para sonar igual. get (id, defecto) y set (id, valor), en valores reales (también los
    // estados sin pvRangeMode: setStateInformation). Los defectos, los de Layout.h
    template <typename Get, typename Set>
    static void polivoksRangeFromFormat17 (Get get, Set set)
    {
        namespace R = PolivoksRange;
        const auto outside = [&get] (const char* id, float def, float lo, float hi) { const auto v = get (id, def); return v < lo || v > hi; };
        if (outside ("pvDetune", 0.0f, R::detuneMin, R::detuneMax) || get ("pvEnvAmount", 3000.0f) < 0.0f
            || outside ("pvLfoRate", 5.0f, R::lfoRateMin, R::lfoRateMax) || outside ("pvGlide", 0.0f, 0.0f, R::glideMax)
            || outside ("pvFAttack", 0.005f, R::attackMin, R::timeMax) || outside ("pvAAttack", 0.005f, R::attackMin, R::timeMax)
            || outside ("pvFDecay", 0.4f, R::filterDecayMin, R::filterDecayMax) || outside ("pvADecay", 0.4f, R::ampDecayMin, R::timeMax)
            || outside ("pvFRelease", 0.2f, R::releaseMin, R::timeMax) || outside ("pvARelease", 0.2f, R::releaseMin, R::timeMax))
            set ("pvRangeMode", 1.0f);
    }

    // Formato 16 -> 17: la capa suena ahora con la compensación LayerMakeup (Engines/SynthData.h); su Level se divide por ella
    // para que suene igual. get (id) y set (id, valor), en valores reales (también los estados: setStateInformation)
    template <typename Get, typename Set>
    static void layerMakeupFromFormat16 (Get get, Set set)
    {
        const auto scale = [&] (const char* level, float db)
        {
            if (const auto v = get (level); v > 0.0f && db != 0.0f)
                set (level, v / LayerMakeup::gain (db));
        };
        scale ("stringLevel", LayerMakeup::stringDb (juce::roundToInt (get ("stringExcite"))));
        scale ("wtLevel", LayerMakeup::tableDb (juce::roundToInt (get ("wtTable"))));
        scale ("osc2WtLevel", LayerMakeup::tableDb (juce::roundToInt (get ("osc2WtTable"))));
        scale ("osc3WtLevel", LayerMakeup::tableDb (juce::roundToInt (get ("osc3WtTable"))));
    }
private:

public:
    // Formato 7 -> 8: si osc2Wave (u osc3Wave) era Wavetable (10) o Sample (11), esa fuente toma el nivel del oscilador, el
    // oscilador queda a 0 con su forma por defecto (Saw / Square) y, si era el modulador del Complex (Osc 2 / Osc 3), el
    // modulador pasa a la fuente (Osc 2 WT 4, Osc 2 Sample 5, Osc 3 WT 6, Osc 3 Sample 7): suena igual. get (id, por defecto) y
    // set (id, valor), en valores reales. También lo usa KoniSynthProcessor::setStateInformation con los proyectos anteriores
    template <typename Get, typename Set>
    static void splitOscFamilies (Get&& get, Set&& set)
    {
        struct Family { const char* wave; float defaultWave; const char* level; const char* wtLevel; const char* sampleLevel;
                        int modSource, wtModSource; };
        for (const auto& f : { Family { "osc2Wave", 2.0f, "osc2Level", "osc2WtLevel", "osc2SampleLevel", 1, 4 },
                               Family { "osc3Wave", 3.0f, "subLevel", "osc3WtLevel", "osc3SampleLevel", 2, 6 } })
        {
            const auto wave = juce::roundToInt (get (f.wave, f.defaultWave));
            if (wave != legacyWaveTable && wave != legacyWaveSample)
                continue;
            const auto sampled = wave == legacyWaveSample;
            set (sampled ? f.sampleLevel : f.wtLevel, get (f.level, 0.0f)); // osc2Level y subLevel valen 0 por defecto
            set (f.level, 0.0f);
            set (f.wave, f.defaultWave);
            if (juce::roundToInt (get ("complexModSource", 0.0f)) == f.modSource)
                set ("complexModSource", (float) (f.wtModSource + (sampled ? 1 : 0)));
        }
    }
private:

public:
    // Osc 3 hasta la 1.0.0-beta (subOctave 0 = -1 oct, 1 = -2 oct; Semi -24..+24, lo que pasara se acotaba ahí) -> Oct -2..+2 y
    // Semi -12..+12, misma afinación: total = base + Semi semitonos; Oct = total/12 redondeado (acotado a ±2) y Semi el resto.
    // Exacto de -36 a +12 st, todo lo que cabía con -1 oct; con -2 oct y Semi < -12 (de -48 a -37 st) se queda en -36.
    // Ejemplos: (-1 oct, +24) -> (+1, 0); (-1 oct, -24) -> (-2, -12); (-1 oct, +19) -> (+1, -5); (-1 oct, -5) -> (-1, -5).
    // También lo usa KoniSynthProcessor::setStateInformation con los proyectos anteriores
    static std::pair<int, int> osc3FromSub (int subOctave, int semi)
    {
        const auto total = (subOctave == 1 ? -24 : -12) + juce::jlimit (-24, 24, semi);
        const auto octave = juce::jlimit (-2, 2, (int) std::lround (total / 12.0));
        return { octave, juce::jlimit (-12, 12, total - 12 * octave) };
    }
private:

public:
    // Región (Root, Start, Length, Loop) de la fuente Sample -> la del sample propio del motor de consola del preset (presets de
    // formato < 6 y proyectos sin la marca engineSamples). get (id, por defecto) y set (id, valor), en valores reales
    template <typename Get, typename Set>
    static void copySampleRegionToEngine (Get&& get, Set&& set)
    {
        const auto k = engineSampleFor (juce::roundToInt (get ("engine", 0.0f)));
        if (k < 0 || engineSamples()[(size_t) k].params == nullptr)
            return;
        const juce::String to (engineSamples()[(size_t) k].params);
        set (to + "Root", get ("sampleRoot", 60.0f));
        set (to + "Start", get ("sampleStart", 0.0f));
        set (to + "Length", get ("sampleLength", 0.0f));
        set (to + "Loop", get ("sampleLoop", 0.0f));
    }
private:

public:
    // KSL de los operadores OPL guardado como valor de registro (presets de formato < 5 y proyectos sin el atributo kslDb):
    // en OPL2/OPL3 (oplModel 0, 1) el registro 1 era 3 dB/oct y el 2, 1,5 dB/oct; en dB/oct van al revés. OPLL y VRC7 no
    // cambian (su registro ya era monótono). get (id, por defecto) lee y set (id, valor) escribe el valor real de un parámetro
    template <typename Get, typename Set>
    static void swapOplKsl (Get&& get, Set&& set)
    {
        if (juce::roundToInt (get ("engine", 0.0f)) != 13 || juce::roundToInt (get ("oplModel", 0.0f)) > 1)
            return;
        for (int op = 1; op <= 4; ++op)
        {
            const auto id = "opl" + juce::String (op) + "Ksl";
            if (const auto k = juce::roundToInt (get (id, 0.0f)); k == 1 || k == 2)
                set (id, (float) (3 - k));
        }
    }
private:
    static void swapOplKslIfRegisterOrder (std::map<juce::String, float>& real)
    {
        swapOplKsl ([&real] (const juce::String& id, float def) { const auto it = real.find (id); return it != real.end() ? it->second : def; },
                    [&real] (const juce::String& id, float v) { real[id] = v; });
    }

public:
    // osc2Wave del formato 3 (Sine, Triangle, Saw, Square, Wavetable, Sample, mezclas) al actual (mezclas, Wavetable, Sample).
    // También lo usa KoniSynthProcessor::setStateInformation con los proyectos anteriores
    static int osc2WaveFromFormat3 (int v)
    {
        return v == 4 ? 10 : v == 5 ? 11 : v >= 6 ? v - 2 : v;
    }
private:

    // Valores normalizados que deja el preset; los ausentes vuelven al valor por defecto. note: aviso para la UI (formato
    // posterior o atributos que no son parámetros conocidos)
    std::optional<Values> targetValues (const Preset& preset, juce::String* note = nullptr) const
    {
        std::map<juce::String, float> real;

        if (preset.factory)
        {
            for (const auto& f : factoryPresets())
                if (f.name == preset.name)
                    for (const auto& [id, v] : f.values)
                        real[id] = v;
        }
        else
        {
            const auto xml = juce::XmlDocument::parse (preset.file);
            if (xml == nullptr || ! xml->hasTagName (xmlTag))
                return std::nullopt;

            for (int i = 0; i < xml->getNumAttributes(); ++i)
                real[xml->getAttributeName (i)] = xml->getAttributeValue (i).getFloatValue();

            const auto version = xml->getIntAttribute (formatAttribute, 1);
            migrateValues (real, version);

            if (note != nullptr)
            {
                // Atributos que no son parámetros ni propiedades conocidas: de una versión posterior o renombrados
                juce::StringArray known { formatAttribute, versionAttribute, categoryAttribute, tagsAttribute, playHintAttribute, playLowAttribute, playHighAttribute,
                                          sampleAttribute, osc2SampleAttribute, osc3SampleAttribute, wavetableAttribute, osc2WavetableAttribute,
                                          osc3WavetableAttribute, cabIrAttribute, "ansUser", "thereminOn", "subOctave", "gain" };
                for (const auto& e : engineSamples()) known.add (e.attribute);
                for (const auto* prop : textProperties()) known.add (prop);
                for (auto* p : rangedParameters()) known.add (p->getParameterID());
                juce::StringArray unknown;
                for (int i = 0; i < xml->getNumAttributes(); ++i)
                    if (! known.contains (xml->getAttributeName (i)))
                        unknown.add (xml->getAttributeName (i));
                if (version > formatVersion)
                    *note << "This preset was saved by a newer KoniSynth (" << xml->getStringAttribute (versionAttribute, "?")
                          << ", preset format " << version << "; this version reads up to " << formatVersion << "). ";
                if (! unknown.isEmpty())
                    *note << juce::String (unknown.size()) << " setting" << (unknown.size() == 1 ? "" : "s")
                          << " not known by this version " << (unknown.size() == 1 ? "was" : "were") << " ignored: " << unknown.joinIntoString (", ", 0, 8)
                          << (unknown.size() > 8 ? "..." : "") << ".";
            }
        }

        // Presets sin drumModel (1.1.0; los de fábrica y los de usuario anteriores, sin cambio de formato): el kit sale de
        // drumKit, con los mismos índices 0-2. Sin ninguno de los dos, los dos por defecto (TR-808)
        if (real.count ("drumModel") == 0 && real.count ("drumKit") != 0)
            real["drumModel"] = (float) drumModelFromFormat24 (juce::jlimit (0, 2, juce::roundToInt (real["drumKit"])));

        Values out;
        for (auto* p : rangedParameters())
        {
            const auto it = real.find (p->getParameterID());
            out[p->getParameterID()] = it != real.end() ? p->convertTo0to1 (it->second) : p->getDefaultValue();
        }
        return out;
    }

    juce::Result write (const juce::File& file, const juce::String& category, const juce::StringArray& tags) const
    {
        if (auto r = file.getParentDirectory().createDirectory(); r.failed())
            return r;

        juce::XmlElement xml (xmlTag);
        xml.setAttribute (formatAttribute, formatVersion);
        xml.setAttribute (versionAttribute, JucePlugin_VersionString);
        xml.setAttribute (categoryAttribute, category);
        xml.setAttribute (tagsAttribute, tags.joinIntoString (";")); // vacío = sin etiquetas (no se deducen al cargar)
        // Cómo tocarlo: del estado (lo que trajo el preset o lo editado en el teclado); sin indicación ni rango, no se escribe
        if (const auto hint = apvts.state.getProperty (playHintProp).toString(); hint.isNotEmpty())
            xml.setAttribute (playHintAttribute, hint);
        const int low = apvts.state.getProperty (playLowProp, -1), high = apvts.state.getProperty (playHighProp, -1);
        if (low >= 0 && high >= low)
        {
            xml.setAttribute (playLowAttribute, low);
            xml.setAttribute (playHighAttribute, high);
        }
        // Rutas de los ficheros (no son parámetros: van en el estado). Vacías = sin fichero
        xml.setAttribute (sampleAttribute, apvts.state.getProperty (sampleAttribute).toString());
        xml.setAttribute (osc2SampleAttribute, apvts.state.getProperty (osc2SampleAttribute).toString());
        xml.setAttribute (osc3SampleAttribute, apvts.state.getProperty (osc3SampleAttribute).toString());
        for (const auto& e : engineSamples())
            xml.setAttribute (e.attribute, apvts.state.getProperty (e.attribute).toString());
        xml.setAttribute (wavetableAttribute, apvts.state.getProperty (wavetableAttribute).toString());
        xml.setAttribute (osc2WavetableAttribute, apvts.state.getProperty (osc2WavetableAttribute).toString());
        xml.setAttribute (osc3WavetableAttribute, apvts.state.getProperty (osc3WavetableAttribute).toString());
        xml.setAttribute (cabIrAttribute, apvts.state.getProperty (cabIrAttribute).toString());
        if (const auto ans = apvts.state.getProperty ("ansUser").toString(); ans.isNotEmpty())
            xml.setAttribute ("ansUser", ans); // partitura del ANS dibujada por el usuario
        const bool fm1 = apvts.getRawParameterValue ("engine") != nullptr && (int) apvts.getRawParameterValue ("engine")->load() == 16;
        for (const auto* prop : textProperties())
            if (const auto text = apvts.state.getProperty (prop).toString(); text.isNotEmpty()
                && (fm1 || juce::String (prop) != "fm1Memory")) // (la memoria del FM-1, solo en sus presets)
                xml.setAttribute (prop, text);
        for (auto* p : rangedParameters())
            xml.setAttribute (p->getParameterID(), p->convertFrom0to1 (p->getValue()));

        return xml.writeTo (file) ? juce::Result::ok()
                                  : juce::Result::fail ("Cannot write:\n" + file.getFullPathName());
    }

    APVTS& apvts;
    std::vector<Preset> presets;
    Values snapshot;
    juce::String refName;          // presetValue: preset de la última consulta y su índice
    bool refFactory = false;
    size_t refCount = 0;
    int refIndex = -1;
    int refStamp = 0;              // referenceStamp
    juce::uint64 stampTick = 0;
    bool stampValid = false;
    std::atomic<bool> snapshotValid { false };
    std::map<juce::String, juce::String> textSnapshot;
    std::map<juce::String, juce::String> fileSnapshot; // rutas de los ficheros del preset (filePathProperties)
};

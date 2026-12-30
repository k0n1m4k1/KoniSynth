// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Reparto de un panel táctil en zonas de batería: filas de zonas que llenan toda la superficie, sin huecos muertos.
// Cada zona toca una nota. Sin dependencias del plugin: la prueba touchpadtest de KoniBench la incluye sola
#pragma once

class TouchpadZones
{
public:
    // De dónde sale la fuerza, porque el panel no mide la presión: del punto donde cae el dedo dentro de su zona o de
    // un valor propio de cada zona
    enum class Strength { centre, edge, fixed };

    static constexpr int accentVelocity = 100;  // desde aquí, los kits de dos niveles tocan con acento
    static constexpr int softestVelocity = 40;  // en el punto más flojo de una zona
    static constexpr int defaultVelocity = 110; // la propia de una zona nueva
    static constexpr float smallestSide = 0.08f; // de una zona, como parte de la superficie

    struct Zone
    {
        int note = 36;
        int velocity = defaultVelocity; // solo cuenta con Strength::fixed
        float width = 1.0f;             // parte del ancho; las de una fila suman 1
        bool operator== (const Zone&) const = default;
    };
    struct Row
    {
        float height = 1.0f; // parte del alto; las filas suman 1
        std::vector<Zone> zones;
        bool operator== (const Row&) const = default;
    };
    struct Place // una zona concreta
    {
        size_t row = 0, column = 0;
        bool operator== (const Place&) const = default;
    };

    Strength strength = Strength::centre;
    int loudest = 127; // la fuerza máxima cuando depende del punto

    bool operator== (const TouchpadZones&) const = default;

    //==========================================================================
    // Divisiones de partida, con las notas General MIDI de cada golpe, de arriba abajo y de izquierda a derecha
    struct Split
    {
        const char* name;
        std::vector<std::vector<int>> notes;
    };

    static const std::vector<Split>& splits()
    {
        constexpr int bass = 36, snare = 38, closedHat = 42, openHat = 46, cymbal = 49;
        constexpr int lowTom = 41, midTom = 47, highTom = 50;
        static const std::vector<Split> list {
            { "1", { { bass } } },
            { "2, side by side", { { snare, bass } } },
            { "2, stacked", { { snare }, { bass } } },
            { "2 and 1", { { snare, closedHat }, { bass } } },
            { "1 and 2", { { cymbal }, { snare, bass } } },
            { "4", { { closedHat, cymbal }, { snare, bass } } },
            { "5", { { highTom, lowTom, cymbal }, { snare, bass } } },
            { "6", { { highTom, midTom, lowTom }, { closedHat, snare, bass } } },
            { "7", { { cymbal, highTom, midTom, lowTom }, { closedHat, snare, bass } } },
            { "8", { { cymbal, highTom, midTom, lowTom }, { closedHat, openHat, snare, bass } } },
            { "9, for both hands",
              { { cymbal, highTom, midTom, lowTom }, { closedHat, snare, bass, snare, closedHat } } },
        };
        return list;
    }
    static constexpr size_t defaultSplit = 9; // ocho zonas

    TouchpadZones() { useSplit (splits()[defaultSplit]); }

    void useSplit (const Split& split) // a partes iguales
    {
        rows.clear();
        for (const auto& notes : split.notes)
        {
            Row row { 1.0f / (float) split.notes.size(), {} };
            for (const auto note : notes)
                row.zones.push_back ({ note, defaultVelocity, 1.0f / (float) notes.size() });
            rows.push_back (std::move (row));
        }
    }

    bool hasShapeOf (const Split& split) const // mismo número de zonas en cada fila, sean cuales sean sus tamaños
    {
        if (rows.size() != split.notes.size())
            return false;
        for (size_t index = 0; index < rows.size(); ++index)
            if (rows[index].zones.size() != split.notes[index].size())
                return false;
        return true;
    }

    //==========================================================================
    const std::vector<Row>& getRows() const { return rows; }
    const Zone& at (Place place) const { return rows[place.row].zones[place.column]; }
    Zone& at (Place place) { return rows[place.row].zones[place.column]; }
    bool contains (Place place) const { return place.row < rows.size() && place.column < rows[place.row].zones.size(); }

    juce::Rectangle<float> areaOf (Place place) const // de 0 a 1
    {
        juce::Rectangle<float> area (0.0f, 0.0f, at (place).width, rows[place.row].height);
        for (size_t row = 0; row < place.row; ++row)
            area.translate (0.0f, rows[row].height);
        for (size_t column = 0; column < place.column; ++column)
            area.translate (rows[place.row].zones[column].width, 0.0f);
        return area;
    }

    // Zona de un punto de 0 a 1. Los bordes de la superficie caen en la última fila o zona, aunque las sumas no den 1
    // exacto
    Place placeAt (float x, float y) const
    {
        Place place;
        auto bottom = rows[0].height;
        while (y >= bottom && place.row + 1 < rows.size())
        {
            ++place.row;
            bottom += rows[place.row].height;
        }
        const auto& zones = rows[place.row].zones;
        auto right = zones[0].width;
        while (x >= right && place.column + 1 < zones.size())
        {
            ++place.column;
            right += zones[place.column].width;
        }
        return place;
    }

    int velocityAt (Place place, float x, float y) const // de 1 a 127
    {
        if (strength == Strength::fixed)
            return at (place).velocity;
        const auto closeness = edgeCloseness (areaOf (place), { x, y });
        const auto lost = strength == Strength::centre ? closeness : 1.0f - closeness;
        const auto softest = juce::jmin (softestVelocity, loudest);
        return juce::roundToInt ((float) loudest - lost * (float) (loudest - softest));
    }

    // Parte de la zona, desde su centro, donde está la línea entre el golpe normal y el acento; 0 si no hay
    float accentReach() const
    {
        if (strength == Strength::fixed || loudest <= accentVelocity)
            return 0.0f;
        const auto reach = (float) (loudest - accentVelocity) / (float) (loudest - softestVelocity);
        return strength == Strength::centre ? reach : 1.0f - reach;
    }

    //==========================================================================
    // Bordes: mueve el que separa una zona de la siguiente, o una fila de la de abajo, sin dejar a ninguna por debajo
    // del mínimo. position: dónde se quiere, de 0 a 1
    void moveColumnBorder (Place left, float position)
    {
        auto& zones = rows[left.row].zones;
        shareOut (zones[left.column].width, zones[left.column + 1].width, position - areaOf (left).getX());
    }

    void moveRowBorder (size_t upper, float position)
    {
        shareOut (rows[upper].height, rows[upper + 1].height, position - areaOf ({ upper, 0 }).getY());
    }

    //==========================================================================
    // Texto para guardarlo en el proyecto (JSON en una línea). Un texto dañado o de otra versión da el reparto de
    // partida
    juce::String toText() const
    {
        juce::Array<juce::var> savedRows;
        for (const auto& row : rows)
        {
            juce::Array<juce::var> savedZones;
            for (const auto& zone : row.zones)
                savedZones.add (object ({ { "note", zone.note },
                                          { "velocity", zone.velocity },
                                          { "width", zone.width } }));
            savedRows.add (object ({ { "height", row.height }, { "zones", savedZones } }));
        }
        const auto saved = object ({ { "strength", (int) strength }, { "loudest", loudest }, { "rows", savedRows } });
        return juce::JSON::toString (saved, true);
    }

    static TouchpadZones fromText (const juce::String& text)
    {
        const auto saved = juce::JSON::parse (text);
        TouchpadZones zones;
        const auto* savedRows = saved["rows"].getArray();
        if (savedRows == nullptr || savedRows->isEmpty() || savedRows->size() > maxRows)
            return zones;

        std::vector<Row> rows;
        for (const auto& savedRow : *savedRows)
        {
            const auto row = readRow (savedRow);
            if (row.zones.empty())
                return zones;
            rows.push_back (row);
        }
        normalise (rows, &Row::height);
        zones.rows = std::move (rows);
        zones.strength = (Strength) juce::jlimit (0, (int) Strength::fixed, (int) saved["strength"]);
        zones.loudest = juce::jlimit (1, 127, (int) saved["loudest"]);
        return zones;
    }

private:
    static constexpr int maxRows = 4, maxColumns = 8;

    // 0 en el centro de la zona y 1 en cualquier punto de su borde, tenga la forma que tenga
    static float edgeCloseness (juce::Rectangle<float> area, juce::Point<float> point)
    {
        const auto offset = point - area.getCentre();
        const auto across = std::abs (offset.x) / (0.5f * area.getWidth());
        const auto down = std::abs (offset.y) / (0.5f * area.getHeight());
        return juce::jlimit (0.0f, 1.0f, juce::jmax (across, down));
    }

    static void shareOut (float& first, float& second, float wantedFirst)
    {
        const auto both = first + second;
        first = juce::jlimit (smallestSide, both - smallestSide, wantedFirst);
        second = both - first;
    }

    static juce::var object (std::initializer_list<std::pair<const char*, juce::var>> properties)
    {
        auto* result = new juce::DynamicObject(); // la var se queda con él
        for (const auto& [name, value] : properties)
            result->setProperty (name, value);
        return result;
    }

    static Row readRow (const juce::var& saved) // sin zonas si no vale
    {
        const auto* savedZones = saved["zones"].getArray();
        if (savedZones == nullptr || savedZones->size() > maxColumns)
            return {};
        Row row { (float) saved["height"], {} };
        for (const auto& savedZone : *savedZones)
        {
            const auto note = juce::jlimit (0, 127, (int) savedZone["note"]);
            const auto velocity = juce::jlimit (1, 127, (int) savedZone["velocity"]);
            row.zones.push_back ({ note, velocity, (float) savedZone["width"] });
        }
        normalise (row.zones, &Zone::width);
        return row;
    }

    // Deja las partes sumando 1. Con una que no llega al mínimo (o que no es un número), todas iguales
    template <typename Part>
    static void normalise (std::vector<Part>& parts, float Part::*size)
    {
        auto total = 0.0f;
        for (const auto& part : parts)
            total += part.*size;
        const auto isUsable = std::all_of (parts.begin(), parts.end(), [total, size] (const Part& part)
        {
            constexpr float tolerance = 0.999f; // el redondeo del texto
            return part.*size >= tolerance * smallestSide * total && total > 0.0f && std::isfinite (total);
        });
        for (auto& part : parts)
            part.*size = isUsable ? part.*size / total : 1.0f / (float) parts.size();
    }

    std::vector<Row> rows; // nunca vacío, ni ninguna de sus filas
};

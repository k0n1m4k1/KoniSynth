// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa JUCE y SimdUnison.h. No es una cabecera
// independiente.
#pragma once

//==============================================================================
// DDSP Neural Network: modelo y decodificador. Técnica: Engel et al., «DDSP: Differentiable Digital Signal Processing»,
// ICLR 2020. Un decodificador (MLP 256 -> GRU 512 -> MLP) convierte f0, sonoridad y vectores aprendidos en 80 amplitudes de
// armónicos y 65 bandas de ruido, 50 veces por segundo. KoniSynth no incluye los pesos: el usuario los descarga aparte y los
// carga como una ROM (safetensors con el manifiesto en __metadata__).
#if defined (__clang__)
 #pragma clang fp contract (off) // los FMA son explícitos: mismos bits en todos los sistemas (Math: Portable)
#endif

namespace Ddsp
{
constexpr int kLayer = 256, kState = 512;                  // ancho de las capas y estado de la GRU
constexpr int kHarm = 80, kBands = 65;
constexpr int kOut = 1 + kHarm + kBands;                   // amplitud, armónicos y ruido

// Estilo: los vectores aprendidos, uno detrás de otro. Son los del formato 2, cuyos modelos de voces conocen los fonemas. Los del
// formato 1 son más cortos y no llevan el fonema siguiente: se rellenan con ceros, que no cambian el resultado
constexpr int kZ = 10;                                     // intérprete, y si es mujer u hombre
constexpr int kVowel = 8, kNext = 8;                       // vocal (o fonema) y fonema siguiente
constexpr int kTech = 3, kEffort = 2;                      // técnica y esfuerzo
constexpr int kVowelStart = kZ, kNextStart = kVowelStart + kVowel;
constexpr int kTechStart = kNextStart + kNext, kEffortStart = kTechStart + kTech;
constexpr int kStyle = kEffortStart + kEffort;
constexpr int kFirstZ = 8, kFirstVowel = 4;                // en el formato 1
constexpr int kFirstStyle = kFirstZ + kFirstVowel + kTech + kEffort;
constexpr int kPhones = 47;                                // fonemas del formato 2

constexpr int kSlots = 6;                                  // vocales y técnicas por familia, como máximo
constexpr int kMaxRegs = 5;
constexpr double kModelFs = 44100.0, kFrameSeconds = 0.02;

constexpr int kFamilies = 5;
static const char* const kFamilyIds[kFamilies] = { "voices", "strings", "brass", "woodwinds", "saxophones" };
static const char* const kFamilyNames[kFamilies] = { "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" };

//==============================================================================
// Funciones elementales. Portable: aproximaciones propias, solo + - * / (IEEE 754: mismos bits en cualquier sistema).
// Native: las de la biblioteca del sistema
namespace Math
{
constexpr double ln2 = 0.6931471805599453;

// Polinomio por Horner, del coeficiente de mayor grado al independiente
template <typename... Coefficients> inline double polynomial (double x, double highest, Coefficients... others)
{
    auto sum = highest;
    ((sum = sum * x + others), ...);
    return sum;
}

inline double expP (double x)
{
    x = std::min (std::max (x, -700.0), 700.0);
    const auto k = std::floor (x * 1.4426950408889634 + 0.5);
    const auto r = (x - k * 0.693147180369123816490) - k * 1.90821492927058770002e-10; // ln 2 en dos partes
    // Taylor hasta r^9 con |r| <= 0,347: error relativo < 0,347^10 / 10! = 7e-12
    const auto mantissa = polynomial (r, 1.0 / 362880.0, 1.0 / 40320.0, 1.0 / 5040.0, 1.0 / 720.0, 1.0 / 120.0, 1.0 / 24.0, 1.0 / 6.0, 0.5, 1.0, 1.0);
    const auto bits = (juce::uint64) ((juce::int64) k + 1023) << 52;
    double scale;
    std::memcpy (&scale, &bits, sizeof (scale));
    return mantissa * scale;
}

inline double logP (double x) // x > 0 normalizado
{
    juce::uint64 bits;
    std::memcpy (&bits, &x, sizeof (bits));
    auto exponent = (int) ((bits >> 52) & 2047) - 1023;
    bits = (bits & 0x000FFFFFFFFFFFFFull) | 0x3FF0000000000000ull; // solo la mantisa, en [1, 2)
    double mantissa;
    std::memcpy (&mantissa, &bits, sizeof (mantissa));
    if (mantissa > juce::MathConstants<double>::sqrt2)
    {
        mantissa *= 0.5;
        ++exponent;
    }
    // ln m = 2 atanh s, s = (m - 1) / (m + 1), |s| <= 0,1716: serie hasta s^13, error < 5e-13
    const auto s = (mantissa - 1.0) / (mantissa + 1.0);
    const auto series = polynomial (s * s, 1.0 / 13.0, 1.0 / 11.0, 1.0 / 9.0, 1.0 / 7.0, 0.2, 1.0 / 3.0, 1.0);
    return 2.0 * s * series + exponent * ln2;
}

template <bool native> inline double exp (double x) { return native ? std::exp (x) : expP (x); }
template <bool native> inline double log (double x) { return native ? std::log (x) : logP (x); }
template <bool native> inline double sigmoid (double x) { return 1.0 / (1.0 + exp<native> (-x)); }
template <bool native> inline double tanh (double x) { return native ? std::tanh (x) : 1.0 - 2.0 / (1.0 + expP (2.0 * x)); }

// 2 sigmoid(x)^ln(10) + 1e-7: la salida positiva del decodificador. sigmoid^a = exp (-a ln (1 + e^-x))
template <bool native> inline double expSigmoid (double x)
{
    constexpr double ln10 = 2.302585092994046;
    return 2.0 * exp<native> (-ln10 * log<native> (1.0 + exp<native> (-x))) + 1.0e-7;
}

// Seno y coseno de 2 pi t (t en ciclos). Portable: los del ángulo mitad por Taylor (|a| <= pi/2; resto < 5e-14) y fórmulas del
// ángulo doble
template <bool native> inline void sinCos (double t, double& sine, double& cosine)
{
    if constexpr (native)
    {
        sine = std::sin (juce::MathConstants<double>::twoPi * t);
        cosine = std::cos (juce::MathConstants<double>::twoPi * t);
    }
    else
    {
        const auto half = (t - std::floor (t + 0.5)) * 3.141592653589793;
        const auto square = half * half;
        const auto halfSine = half * polynomial (square, 1.0 / 355687428096000.0, -1.0 / 1307674368000.0, 1.0 / 6227020800.0, -1.0 / 39916800.0,
                                                 1.0 / 362880.0, -1.0 / 5040.0, 1.0 / 120.0, -1.0 / 6.0, 1.0);
        const auto halfCosine = polynomial (square, 1.0 / 20922789888000.0, -1.0 / 87178291200.0, 1.0 / 479001600.0, -1.0 / 3628800.0,
                                            1.0 / 40320.0, -1.0 / 720.0, 1.0 / 24.0, -0.5, 1.0);
        sine = 2.0 * halfSine * halfCosine;
        cosine = 1.0 - 2.0 * halfSine * halfSine;
    }
}

inline double dbToGain (double db) { return expP (db * 0.11512925464970229); }    // ln 10 / 20
inline double semitones (double st) { return expP (st * 0.057762265046662105); }  // ln 2 / 12
} // namespace Math

//==============================================================================
// Rutas escalares de los tres núcleos (las AVX2, en SimdAvx2.cpp). En ARM el FMA es de hardware y std::fma da los mismos bits
// que AVX2. En x86 sin FMA, std::fma se emula por software (inviable aquí): producto y suma por separado, que difiere en los
// últimos bits
#if defined (__x86_64__) || defined (_M_X64) || defined (__i386__) || defined (_M_IX86)
inline float  mulAdd (float a, float b, float c)    { return a * b + c; }
inline double mulAdd (double a, double b, double c) { return a * b + c; }
#else
inline float  mulAdd (float a, float b, float c)    { return std::fma (a, b, c); }
inline double mulAdd (double a, double b, double c) { return std::fma (a, b, c); }
#endif

// sum (64 filas) += panel de la matriz por x. La casilla AVX2 y la autoprueba mandan, como en los demás motores
inline void multiplyPanel (bool avx2, const float* weights, const float* x, int cols, float* sum)
{
    if (avx2)
    {
        konisimd::ddspPanelAvx2 (weights, x, cols, sum);
        return;
    }
    for (int col = 0; col < cols; ++col)
    {
        const auto* column = weights + (size_t) col * (size_t) konisimd::kDdspPanel;
        for (int row = 0; row < konisimd::kDdspPanel; ++row)
            sum[row] = mulAdd (column[row], x[col], sum[row]);
    }
}

// Suma de armónicos por Clenshaw en kDdspBlock muestras, dividida por sin (fase):
// out[i] = sum_k (amplitude_k + step_k fraction_i) sin (k fase_i) / sin (fase_i)
inline void oscBank (bool avx2, const double* amplitude, const double* step, int count, const double* fraction, const double* twiceCosine, double* out)
{
    if (avx2)
    {
        konisimd::ddspOscAvx2 (amplitude, step, count, fraction, twiceCosine, out);
        return;
    }
    double last[konisimd::kDdspBlock] = {}, beforeLast[konisimd::kDdspBlock] = {};
    for (int k = count - 1; k >= 0; --k)
    {
        for (int i = 0; i < konisimd::kDdspBlock; ++i)
        {
            const auto next = mulAdd (twiceCosine[i], last[i], mulAdd (step[k], fraction[i], amplitude[k]) - beforeLast[i]);
            beforeLast[i] = last[i];
            last[i] = next;
        }
    }
    std::copy (last, last + konisimd::kDdspBlock, out);
}

// y[i] = sum_t ir[t] x[i - t] en kDdspBlock muestras
inline void fir (bool avx2, const float* ir, int taps, const float* x, float* y)
{
    if (avx2)
    {
        konisimd::ddspFirAvx2 (ir, taps, x, y);
        return;
    }
    float sum[konisimd::kDdspBlock] = {};
    for (int t = 0; t < taps; ++t)
        for (int i = 0; i < konisimd::kDdspBlock; ++i)
            sum[i] = mulAdd (ir[t], x[i - t], sum[i]);
    std::copy (sum, sum + konisimd::kDdspBlock, y);
}

//==============================================================================
// Matriz en paneles de 64 filas guardados por columnas (el último, relleno con ceros)
struct Matrix
{
    int cols = 0, panels = 0;
    std::vector<float> weights;

    // Columnas [firstCol, endCol) de una matriz de rows x sourceCols guardada por filas
    void set (const std::vector<float>& source, int rows, int sourceCols, int firstCol, int endCol)
    {
        constexpr auto panelRows = konisimd::kDdspPanel;
        cols = endCol - firstCol;
        panels = (rows + panelRows - 1) / panelRows;
        weights.assign ((size_t) (panels * panelRows * cols), 0.0f);
        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < cols; ++col)
            {
                const auto target = (row / panelRows * cols + col) * panelRows + row % panelRows;
                weights[(size_t) target] = source[(size_t) (row * sourceCols + firstCol + col)];
            }
        }
    }

    void addProduct (bool avx2, const float* x, float* sum) const // sum: panels x 64
    {
        const auto panelSize = (size_t) (konisimd::kDdspPanel * cols);
        for (int p = 0; p < panels; ++p)
            multiplyPanel (avx2, weights.data() + (size_t) p * panelSize, x, cols, sum + p * konisimd::kDdspPanel);
    }
};

struct Columns // un grupo de columnas que cambia de sitio
{
    int from, to, count;
};

constexpr Columns kFirstStyleColumns[] = {
    { 0, 0, kFirstZ },
    { kFirstZ, kVowelStart, kFirstVowel },
    { kFirstZ + kFirstVowel, kTechStart, kTech },
    { kFirstZ + kFirstVowel + kTech, kEffortStart, kEffort } };

// Filas del formato 1 con las columnas del 2. Las que no existían quedan a cero
inline std::vector<float> widenStyle (const std::vector<float>& source)
{
    const auto rows = source.size() / (size_t) kFirstStyle;
    std::vector<float> wide (rows * (size_t) kStyle, 0.0f);
    for (size_t row = 0; row < rows; ++row)
        for (const auto& columns : kFirstStyleColumns)
            for (int k = 0; k < columns.count; ++k)
                wide[row * (size_t) kStyle + (size_t) (columns.to + k)] = source[row * (size_t) kFirstStyle + (size_t) (columns.from + k)];
    return wide;
}

inline std::vector<float> padRows (const std::vector<float>& source, int cols, int wideCols) // con ceros al final de cada fila
{
    const auto rows = source.size() / (size_t) cols;
    std::vector<float> wide (rows * (size_t) wideCols, 0.0f);
    for (size_t row = 0; row < rows; ++row)
        std::copy_n (source.begin() + (std::ptrdiff_t) (row * (size_t) cols), cols, wide.begin() + (std::ptrdiff_t) (row * (size_t) wideCols));
    return wide;
}

struct Norm // LayerNorm
{
    std::vector<float> gain, bias;
};

struct InputLayer // de f0, de la sonoridad o del estilo a kLayer valores
{
    std::vector<float> weight, bias;
    Norm norm;
};

struct Register
{
    juce::String name;
    std::vector<int> performers;                 // filas de performerTable
    std::array<float, kZ> medoid {}, centroid {}, type {};
    float lo = 40.0f, hi = 80.0f;                // f0 p5 y p95 (MIDI; media de los intérpretes en semitonos)
    float top = -15.0f;                          // p95 de la sonoridad entrenada (dB): lo que oye el modelo a velocidad 127
};

struct Family
{
    int index = 0;
    std::vector<Register> regs;
    juce::StringArray vowels, techniques;

    // Red. Las columnas del estilo van en matrices aparte: su producto se guarda (Decoder)
    InputLayer f0Layer, loudnessLayer, styleLayer;
    Matrix gruInput, gruStyle, gruState;
    Matrix hiddenInput, hiddenStyle, output;
    std::vector<float> gruInputBias, gruStateBias, hiddenBias, outputBias;
    Norm hiddenNorm;
    std::vector<float> performerTable, vowelTable, techniqueTable, effortTable; // vectores aprendidos, uno por fila

    // Formato 2: la red canta también las consonantes, con el fonema de cada trama y el siguiente. vowelTable son sus primeras filas
    bool singsPhones = false;
    std::vector<float> phoneTable, nextTable;

    // Fichero del que sale
    juce::String file, license, version;
    bool half = false; // float16
    juce::int64 fileBytes = 0;
    int parameters = 0;

    // Reparto por altura: registros por el centro de su tesitura (sin Countertenor: un solo cantante), una octava Do-Si cada
    // uno; la primera octava, la que deja más notas del reparto dentro de lo entrenado
    std::vector<int> autoOrder;
    int autoOctave = 2;
    float autoFit = 0.0f;

    int autoRegister (double note) const
    {
        if (autoOrder.empty())
            return 0;
        const auto place = (int) std::floor (note / 12.0) - 1 - autoOctave;
        return autoOrder[(size_t) juce::jlimit (0, (int) autoOrder.size() - 1, place)];
    }

    void buildAuto()
    {
        for (int r = 0; r < (int) regs.size(); ++r)
            if (regs[(size_t) r].name != "Countertenor")
                autoOrder.push_back (r);
        if (autoOrder.empty())
            return;
        const auto twiceCentre = [this] (int r) { return regs[(size_t) r].lo + regs[(size_t) r].hi; };
        std::stable_sort (autoOrder.begin(), autoOrder.end(), [&] (int a, int b) { return twiceCentre (a) < twiceCentre (b); });

        int best = -1;
        for (int octave = 1; octave <= 4; ++octave)
        {
            const auto inside = notesInsideTraining (octave);
            if (inside <= best)
                continue;
            best = inside;
            autoOctave = octave;
        }
        autoFit = (float) best / (float) (12 * autoOrder.size());
    }

    // Mezcla de dos registros: en Voices, solo del mismo sexo (0-1 mujeres, 2-4 hombres); en instrumentos, vecinos
    bool canBlend (int a, int b) const
    {
        if (a == b)
            return false;
        return index == 0 ? (a < 2) == (b < 2) : std::abs (a - b) == 1;
    }

private:
    int notesInsideTraining (int firstOctave) const // del reparto que empieza en firstOctave
    {
        int inside = 0;
        for (int place = 0; place < (int) autoOrder.size(); ++place)
        {
            const auto& r = regs[(size_t) autoOrder[(size_t) place]];
            const auto lowest = 12 * (firstOctave + place + 1);
            for (int note = lowest; note < lowest + 12; ++note)
                inside += (float) note >= r.lo && (float) note <= r.hi ? 1 : 0;
        }
        return inside;
    }
};

// Lo cargado de la carpeta de modelos
struct Bank
{
    std::array<std::unique_ptr<Family>, kFamilies> family;

    const Family* get (int f) const { return juce::isPositiveAndBelow (f, kFamilies) ? family[(size_t) f].get() : nullptr; }
    bool any() const { return std::any_of (family.begin(), family.end(), [] (const auto& f) { return f != nullptr; }); }
};

//==============================================================================
// Fichero safetensors: u64 LE con la longitud de la cabecera, JSON y datos (float32 o float16)
class TensorFile
{
public:
    explicit TensorFile (const juce::File& file) : map (file, juce::MemoryMappedFile::readOnly) {}

    juce::String readHeader() // devuelve el error, o vacío
    {
        constexpr juce::uint64 lengthBytes = 8, largestHeader = 16u * 1024u * 1024u;
        const auto* data = static_cast<const juce::uint8*> (map.getData());
        const auto size = (juce::uint64) map.getSize();
        if (data == nullptr || size < 2 * lengthBytes)
            return "cannot be read";
        const auto length = juce::ByteOrder::littleEndianInt64 (data);
        if (length > size - lengthBytes || length > largestHeader)
            return "is not a safetensors file";
        header = juce::JSON::parse (juce::String::fromUTF8 (reinterpret_cast<const char*> (data + lengthBytes), (int) length));
        values = data + lengthBytes + length;
        valueBytes = size - lengthBytes - length;
        return {};
    }

    juce::var metadata() const { return header["__metadata__"]; }
    bool isHalf (const juce::String& name) const { return describe (name)["dtype"].toString() == "F16"; }

    // Valores por filas. rows = 0: las que traiga. Si falta, o no tiene la forma pedida, vacío y damaged
    std::vector<float> read (const juce::String& name, int rows, int cols)
    {
        const auto place = locate (name, rows, cols);
        std::vector<float> out (place.count);
        for (size_t i = 0; i < out.size(); ++i)
            out[i] = place.half ? halfToFloat (juce::ByteOrder::littleEndianShort (place.data + 2 * i)) : readFloat (place.data + 4 * i);
        const auto isFinite = [] (float v) { return std::isfinite (v); };
        if (out.empty() || ! std::all_of (out.begin(), out.end(), isFinite))
            damaged = true;
        return out;
    }

    bool damaged = false;

private:
    struct Place
    {
        const juce::uint8* data = nullptr;
        size_t count = 0; // 0: no vale
        bool half = false;
    };

    juce::var describe (const juce::String& name) const { return header[juce::Identifier (name)]; }

    Place locate (const juce::String& name, int wantedRows, int wantedCols) const
    {
        constexpr int maxRows = 4096;
        const auto tensor = describe (name);
        const auto* shape = tensor["shape"].getArray();
        const auto* offsets = tensor["data_offsets"].getArray();
        const auto type = tensor["dtype"].toString();
        if (shape == nullptr || offsets == nullptr || offsets->size() != 2 || (type != "F16" && type != "F32"))
            return {};
        const auto rows = shape->size() > 0 ? (int) shape->getReference (0) : 0;
        const auto cols = shape->size() > 1 ? (int) shape->getReference (1) : 1;
        if (rows <= 0 || rows > maxRows || cols != wantedCols || (wantedRows > 0 && rows != wantedRows))
            return {};
        const auto start = (juce::int64) offsets->getReference (0), end = (juce::int64) offsets->getReference (1);
        if (start < 0 || end < start || (juce::uint64) end > valueBytes)
            return {};
        Place place;
        place.half = type == "F16";
        const auto count = (size_t) rows * (size_t) cols;
        if ((juce::uint64) (end - start) != (juce::uint64) count * (place.half ? 2u : 4u))
            return {};
        place.data = values + start;
        place.count = count;
        return place;
    }

    static float readFloat (const juce::uint8* source)
    {
        const auto bits = juce::ByteOrder::littleEndianInt (source);
        float value;
        std::memcpy (&value, &bits, sizeof (value));
        return value;
    }

    static float halfToFloat (juce::uint16 bits)
    {
        const auto exponent = (bits >> 10) & 31, mantissa = bits & 1023;
        if (exponent == 31)
            return 0.0f; // inf y NaN no existen en un modelo válido
        const auto magnitude = exponent == 0 ? std::ldexp ((float) mantissa, -24) : std::ldexp (1.0f + (float) mantissa / 1024.0f, exponent - 15);
        return (bits & 0x8000) != 0 ? -magnitude : magnitude;
    }

    juce::MemoryMappedFile map;
    juce::var header;
    const juce::uint8* values = nullptr;
    juce::uint64 valueBytes = 0;
};

//==============================================================================
// Lector de modelos de KoniSynth: cada fichero trae una familia o varias, descritas en su manifiesto
struct Reader
{
    // Añade a bank las familias del fichero que aún no estén. Devuelve el error, o vacío.
    // precision: 0 solo float16, 1 solo float32, -1 cualquiera. found acumula lo que trae el fichero (bit 0 fp16, bit 1 fp32).
    // version: si no está vacía, solo los ficheros de esa versión de los modelos
    static juce::String load (const juce::File& file, Bank& bank, int precision = -1, int* found = nullptr, const juce::String& version = {})
    {
        TensorFile tensors (file);
        if (const auto error = tensors.readHeader(); error.isNotEmpty())
            return error;
        const auto metadata = tensors.metadata();
        if (metadata["format"].toString() != "konisynth-ddsp")
            return "is not a KoniSynth DDSP model";
        if (const auto format = metadata["format_version"].toString(); format != "1" && format != "2")
            return "needs a newer KoniSynth (format " + format + ")";
        if (version.isNotEmpty() && metadata["models_version"].toString() != version)
            return {};
        const auto manifest = juce::JSON::parse (metadata["konisynth"].toString());
        const auto* families = manifest["families"].getArray();
        if (families == nullptr)
            return "has no manifest";

        juce::String lastError;
        for (const auto& description : *families)
        {
            const auto index = familyIndex (description["family"].toString());
            if (index < 0)
                continue;
            const auto stored = tensors.isHalf (description["tensor_prefix"].toString() + "gru.weight_ih_l0") ? 0 : 1;
            if (found != nullptr)
                *found |= 1 << stored;
            auto& slot = bank.family[(size_t) index];
            if (slot != nullptr || (precision >= 0 && precision != stored))
                continue;
            auto family = std::make_unique<Family>();
            family->index = index;
            family->half = stored == 0;
            family->file = file.getFileName();
            family->fileBytes = file.getSize();
            family->license = metadata["license"].toString();
            family->version = metadata["models_version"].toString();
            if (const auto error = readFamily (tensors, description, *family); error.isNotEmpty())
                lastError = error + " (" + kFamilyIds[index] + ")";
            else
                slot = std::move (family);
        }
        return lastError;
    }

private:
    static int familyIndex (const juce::String& id) // -1: de una versión posterior
    {
        for (int i = 0; i < kFamilies; ++i)
            if (id == kFamilyIds[i])
                return i;
        return -1;
    }

    static juce::String readFamily (TensorFile& tensors, const juce::var& description, Family& family)
    {
        const auto isPlayable = (int) description["fs"] == 44100 && (int) description["hop"] == 882
                             && (int) description["harmonics"] == kHarm && (int) description["noise_bands"] == kBands;
        if (! isPlayable)
            return "has a family this version cannot play";
        tensors.damaged = false;
        family.singsPhones = (int) description["style_sizes"]["phone"] == kVowel;
        readNetwork (tensors, description["tensor_prefix"].toString(), family);
        if (tensors.damaged)
            return "is damaged";
        family.vowels = readNames (description["vowels"]);
        family.techniques = readNames (description["techniques"]);
        family.parameters = (int) description["parameters"];
        if (! readRegisters (description, family))
            return "has no usable registers";
        family.buildAuto();
        return {};
    }

    static void readNetwork (TensorFile& tensors, const juce::String& prefix, Family& family)
    {
        constexpr int gruRows = 3 * kState;                     // puertas r y z, y candidato n
        constexpr int gruCols = 3 * kLayer;                     // f0, sonoridad y estilo
        constexpr int hiddenCols = kState + 3 * kLayer;         // estado, f0, sonoridad y estilo
        const auto vector = [&] (const char* name, int size) { return tensors.read (prefix + name, size, 1); };

        const auto gruInput = tensors.read (prefix + "gru.weight_ih_l0", gruRows, gruCols);
        const auto gruState = tensors.read (prefix + "gru.weight_hh_l0", gruRows, kState);
        const auto hidden = tensors.read (prefix + "out.0.0.weight", kLayer, hiddenCols);
        const auto output = tensors.read (prefix + "out.1.weight", kOut, kLayer);
        family.gruInputBias = vector ("gru.bias_ih_l0", gruRows);
        family.gruStateBias = vector ("gru.bias_hh_l0", gruRows);
        family.hiddenBias = vector ("out.0.0.bias", kLayer);
        family.hiddenNorm = { vector ("out.0.1.weight", kLayer), vector ("out.0.1.bias", kLayer) };
        family.outputBias = vector ("out.1.bias", kOut);
        family.f0Layer = readInputLayer (tensors, prefix + "mf.", 1);
        family.loudnessLayer = readInputLayer (tensors, prefix + "mp.", 1);
        family.styleLayer = readInputLayer (tensors, prefix + "me.", family.singsPhones ? kStyle : kFirstStyle);
        if (family.singsPhones)
            readPhoneTables (tensors, prefix, family);
        else
            readFirstTables (tensors, prefix, family);
        family.techniqueTable = tensors.read (prefix + "temb.weight", kSlots, kTech);
        family.effortTable = tensors.read (prefix + "eemb.weight", 3, kEffort);
        if (tensors.damaged)
            return;
        family.gruInput.set (gruInput, gruRows, gruCols, 0, 2 * kLayer);
        family.gruStyle.set (gruInput, gruRows, gruCols, 2 * kLayer, gruCols);
        family.gruState.set (gruState, gruRows, kState, 0, kState);
        family.hiddenInput.set (hidden, kLayer, hiddenCols, 0, kState + 2 * kLayer);
        family.hiddenStyle.set (hidden, kLayer, hiddenCols, kState + 2 * kLayer, hiddenCols);
        family.output.set (output, kOut, kLayer, 0, kLayer);
    }

    static void readPhoneTables (TensorFile& tensors, const juce::String& prefix, Family& family)
    {
        family.performerTable = tensors.read (prefix + "emb.weight", 0, kZ);
        family.phoneTable = tensors.read (prefix + "phone.weight", kPhones, kVowel);
        family.nextTable = tensors.read (prefix + "next.weight", kPhones, kNext);
        if (! tensors.damaged)
            family.vowelTable.assign (family.phoneTable.begin(), family.phoneTable.begin() + kSlots * kVowel);
    }

    static void readFirstTables (TensorFile& tensors, const juce::String& prefix, Family& family) // formato 1
    {
        family.styleLayer.weight = widenStyle (family.styleLayer.weight);
        family.performerTable = padRows (tensors.read (prefix + "emb.weight", 0, kFirstZ), kFirstZ, kZ);
        family.vowelTable = padRows (tensors.read (prefix + "vemb.weight", kSlots, kFirstVowel), kFirstVowel, kVowel);
    }

    static InputLayer readInputLayer (TensorFile& tensors, const juce::String& prefix, int inputs)
    {
        InputLayer layer;
        layer.weight = tensors.read (prefix + "0.weight", kLayer, inputs);
        layer.bias = tensors.read (prefix + "0.bias", kLayer, 1);
        layer.norm.gain = tensors.read (prefix + "1.weight", kLayer, 1);
        layer.norm.bias = tensors.read (prefix + "1.bias", kLayer, 1);
        return layer;
    }

    static juce::StringArray readNames (const juce::var& list)
    {
        juce::StringArray names;
        if (const auto* array = list.getArray())
            for (const auto& name : *array)
                names.add (name.toString());
        return names;
    }

    static bool readRegisters (const juce::var& description, Family& family)
    {
        const auto* names = description["registers"].getArray();
        const auto* performers = description["performers"].getArray();
        const auto* types = description["type_rows"].getArray();
        if (names == nullptr || performers == nullptr || types == nullptr || names->isEmpty() || names->size() > kMaxRegs)
            return false;
        for (const auto& name : *names)
        {
            Register r;
            r.name = name.toString();
            if (! readPerformers (*performers, family, r))
                return false;
            placeCharacters (*types, family, r);
            family.regs.push_back (std::move (r));
        }
        return true;
    }

    static int numPerformers (const Family& family) { return (int) family.performerTable.size() / kZ; }

    // Los intérpretes del registro, y la media de sus tesituras y de su sonoridad
    static bool readPerformers (const juce::Array<juce::var>& performers, const Family& family, Register& r)
    {
        const auto toMidi = [] (double hz) { return 69.0 + 12.0 * std::log2 (std::max (hz, 1.0) / 440.0); };
        double low = 0.0, high = 0.0, top = 0.0;
        for (const auto& performer : performers)
        {
            if (performer["group"].toString() != r.name)
                continue;
            const auto row = (int) performer["index"];
            const auto* f0 = performer["f0_p5_p95"].getArray();
            const auto* loudness = performer["pw_sound_p5_p95"].getArray();
            if (! juce::isPositiveAndBelow (row, numPerformers (family)) || f0 == nullptr || loudness == nullptr)
                return false;
            if (f0->size() != 2 || loudness->size() != 2)
                return false;
            r.performers.push_back (row);
            low += toMidi ((double) f0->getReference (0));
            high += toMidi ((double) f0->getReference (1));
            top += (double) loudness->getReference (1);
        }
        if (r.performers.empty())
            return false;
        const auto count = (double) r.performers.size();
        r.lo = (float) (low / count);
        r.hi = (float) (high / count);
        r.top = (float) (top / count);
        return true;
    }

    // Los tres puntos del mando Character: la media, el intérprete más cercano a ella (medoide) y el genérico del registro
    static void placeCharacters (const juce::Array<juce::var>& types, const Family& family, Register& r)
    {
        const auto vectorOf = [&family] (int row) { return family.performerTable.begin() + row * kZ; };
        for (const auto row : r.performers)
            for (int k = 0; k < kZ; ++k)
                r.centroid[(size_t) k] += vectorOf (row)[k] / (float) r.performers.size();

        auto shortest = std::numeric_limits<float>::max();
        for (const auto row : r.performers)
        {
            auto distance = 0.0f;
            for (int k = 0; k < kZ; ++k)
                distance += juce::square (vectorOf (row)[k] - r.centroid[(size_t) k]);
            if (distance >= shortest)
                continue;
            shortest = distance;
            std::copy_n (vectorOf (row), kZ, r.medoid.begin());
        }

        r.type = r.centroid;
        for (const auto& type : types)
        {
            const auto row = (int) type["row"];
            if (type["group"].toString() == r.name && juce::isPositiveAndBelow (row, numPerformers (family)))
                std::copy_n (vectorOf (row), kZ, r.type.begin());
        }
    }
};

//==============================================================================
// Estado del decodificador de una instancia. Lo que solo depende del estilo (intérprete, vocal, técnica y esfuerzo) se guarda y
// se recalcula al cambiar: por trama quedan las columnas de f0, sonoridad y estado
struct Decoder
{
    const Family* styleOf = nullptr;   // familia del estilo guardado; nulo: hay que recalcularlo
    std::array<float, 17> activity {}; // 5 salidas de la primera capa, 7 del estado de la GRU y 5 de la última: las dibuja el panel

    void reset() { state.fill (0.0f); }

    void setStyle (const Family& family, const std::array<float, kStyle>& newStyle, bool avx2)
    {
        if (styleOf == &family && isCurrentStyle (newStyle))
            return;
        styleOf = &family;
        style = newStyle;
        alignas (32) float layer[kLayer];
        for (int i = 0; i < kLayer; ++i)
        {
            double sum = family.styleLayer.bias[(size_t) i];
            for (int k = 0; k < kStyle; ++k)
                sum += (double) family.styleLayer.weight[(size_t) (i * kStyle + k)] * style[(size_t) k];
            layer[i] = (float) sum;
        }
        normalise (layer, family.styleLayer.norm);
        std::copy (family.gruInputBias.begin(), family.gruInputBias.end(), gruStyleSum.begin());
        family.gruStyle.addProduct (avx2, layer, gruStyleSum.data());
        std::copy (family.hiddenBias.begin(), family.hiddenBias.end(), hiddenStyleSum.begin());
        family.hiddenStyle.addProduct (avx2, layer, hiddenStyleSum.data());
    }

    // Una trama: out = amplitud, 80 armónicos y 65 bandas (antes de expSigmoid)
    template <bool native> void step (const Family& family, double f0, double db, bool avx2, float* out)
    {
        alignas (32) float input[kState + 2 * kLayer]; // estado nuevo, f0 y sonoridad
        auto* f0Part = input + kState;
        auto* loudnessPart = f0Part + kLayer;
        const auto note = 12.0 * Math::log<native> (juce::jlimit (1.0, 20000.0, f0) / 440.0) / Math::ln2 + 69.0;
        applyLayer (family.f0Layer, note / 127.0, f0Part);
        applyLayer (family.loudnessLayer, db / 80.0 + 1.0, loudnessPart);
        updateState<native> (family, f0Part, avx2);
        std::copy (state.begin(), state.end(), input);

        alignas (32) float hidden[kLayer], padded[3 * konisimd::kDdspPanel] = {}; // las 146 salidas, en 3 paneles
        std::copy (hiddenStyleSum.begin(), hiddenStyleSum.end(), hidden);
        family.hiddenInput.addProduct (avx2, input, hidden);
        normalise (hidden, family.hiddenNorm);
        std::copy (family.outputBias.begin(), family.outputBias.end(), padded);
        family.output.addProduct (avx2, hidden, padded);
        std::copy (padded, padded + kOut, out);
        sampleActivity (f0Part, hidden);
    }

private:
    bool isCurrentStyle (const std::array<float, kStyle>& other) const
    {
        auto largest = 0.0f;
        for (size_t k = 0; k < style.size(); ++k)
            largest = std::max (largest, std::abs (other[k] - style[k]));
        return largest < 1.0e-6f;
    }

    static void applyLayer (const InputLayer& layer, double value, float* out) // capa de una sola entrada
    {
        for (int i = 0; i < kLayer; ++i)
            out[i] = (float) (layer.weight[(size_t) i] * value + layer.bias[(size_t) i]);
        normalise (out, layer.norm);
    }

    static void normalise (float* x, const Norm& norm) // LayerNorm y LeakyReLU (0,01)
    {
        double mean = 0.0, variance = 0.0;
        for (int i = 0; i < kLayer; ++i)
            mean += x[i];
        mean /= kLayer;
        for (int i = 0; i < kLayer; ++i)
        {
            const auto difference = x[i] - mean;
            variance += difference * difference;
        }
        const auto scale = 1.0 / std::sqrt (variance / kLayer + 1.0e-5);
        for (int i = 0; i < kLayer; ++i)
        {
            const auto y = (x[i] - mean) * scale * norm.gain[(size_t) i] + norm.bias[(size_t) i];
            x[i] = (float) (y >= 0.0 ? y : 0.01 * y);
        }
    }

    template <bool native> void updateState (const Family& family, const float* input, bool avx2) // GRU de PyTorch: puertas r, z, n
    {
        alignas (32) float fromInput[3 * kState], fromState[3 * kState];
        std::copy (gruStyleSum.begin(), gruStyleSum.end(), fromInput);
        family.gruInput.addProduct (avx2, input, fromInput);
        std::copy (family.gruStateBias.begin(), family.gruStateBias.end(), fromState);
        family.gruState.addProduct (avx2, state.data(), fromState);
        for (int i = 0; i < kState; ++i)
        {
            const auto reset = Math::sigmoid<native> ((double) fromInput[i] + fromState[i]);
            const auto keep = Math::sigmoid<native> ((double) fromInput[kState + i] + fromState[kState + i]);
            const auto candidate = Math::tanh<native> (fromInput[2 * kState + i] + reset * fromState[2 * kState + i]);
            auto& value = state[(size_t) i];
            value = (float) ((1.0 - keep) * candidate + keep * value);
        }
    }

    void sampleActivity (const float* f0Part, const float* hidden) // repartidas por cada capa
    {
        for (int i = 0; i < 5; ++i)
        {
            activity[(size_t) i] = f0Part[51 * i];
            activity[(size_t) (12 + i)] = hidden[51 * i];
        }
        for (int i = 0; i < 7; ++i)
            activity[(size_t) (5 + i)] = state[(size_t) (73 * i)];
    }

    alignas (32) std::array<float, kState> state {};
    alignas (32) std::array<float, 3 * kState> gruStyleSum {}; // sesgo y columnas del estilo, ya multiplicadas
    alignas (32) std::array<float, kLayer> hiddenStyleSum {};
    std::array<float, kStyle> style {};
};
} // namespace Ddsp

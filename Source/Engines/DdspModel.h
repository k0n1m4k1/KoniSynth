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
constexpr int kFamilies = 5, kD = 256, kH = 512, kHarm = 80, kBands = 65, kOut = 1 + kHarm + kBands, kStyle = 17;
constexpr int kZ = 8, kVowel = 4, kTech = 3, kEffort = 2, kSlots = 6, kMaxRegs = 5;
constexpr double kModelFs = 44100.0, kFrameSeconds = 0.02;
static const char* const kFamilyIds[kFamilies] = { "voices", "strings", "brass", "woodwinds", "saxophones" };
static const char* const kFamilyNames[kFamilies] = { "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" };

//==============================================================================
// Funciones elementales. Portable: aproximaciones propias, solo + - * / (IEEE 754: mismos bits en cualquier sistema).
// Native: las de la biblioteca del sistema
namespace Math
{
inline double expP (double x)
{
    x = std::min (std::max (x, -700.0), 700.0);
    const auto k = std::floor (x * 1.4426950408889634 + 0.5);
    const auto r = (x - k * 0.693147180369123816490) - k * 1.90821492927058770002e-10; // ln 2 en dos partes
    // Taylor hasta r^9 con |r| <= 0,347: error relativo < 0,347^10 / 10! = 7e-12
    auto p = 1.0 / 362880.0;
    p = p * r + 1.0 / 40320.0; p = p * r + 1.0 / 5040.0; p = p * r + 1.0 / 720.0; p = p * r + 1.0 / 120.0;
    p = p * r + 1.0 / 24.0;    p = p * r + 1.0 / 6.0;    p = p * r + 0.5;         p = p * r + 1.0;        p = p * r + 1.0;
    const auto bits = (juce::uint64) ((juce::int64) k + 1023) << 52;
    double scale;
    std::memcpy (&scale, &bits, sizeof (scale));
    return p * scale;
}

inline double logP (double x) // x > 0 normalizado
{
    juce::uint64 bits;
    std::memcpy (&bits, &x, sizeof (bits));
    auto e = (int) ((bits >> 52) & 2047) - 1023;
    bits = (bits & 0x000FFFFFFFFFFFFFull) | 0x3FF0000000000000ull;
    double m;
    std::memcpy (&m, &bits, sizeof (m));
    if (m > 1.4142135623730951) { m *= 0.5; ++e; }
    // ln m = 2 atanh s, s = (m - 1) / (m + 1), |s| <= 0,1716: serie hasta s^13, error < 5e-13
    const auto s = (m - 1.0) / (m + 1.0), s2 = s * s;
    auto p = 1.0 / 13.0;
    p = p * s2 + 1.0 / 11.0; p = p * s2 + 1.0 / 9.0; p = p * s2 + 1.0 / 7.0; p = p * s2 + 0.2; p = p * s2 + 1.0 / 3.0; p = p * s2 + 1.0;
    return 2.0 * s * p + e * 0.6931471805599453;
}

template <bool native> inline double exp (double x) { return native ? std::exp (x) : expP (x); }
template <bool native> inline double log (double x) { return native ? std::log (x) : logP (x); }
template <bool native> inline double sigmoid (double x) { return 1.0 / (1.0 + exp<native> (-x)); }
template <bool native> inline double tanh (double x) { return native ? std::tanh (x) : 1.0 - 2.0 / (1.0 + expP (2.0 * x)); }

// 2 sigmoid(x)^ln(10) + 1e-7: la salida positiva del decodificador. sigmoid^a = exp (-a ln (1 + e^-x))
template <bool native> inline double expSigmoid (double x)
{
    return 2.0 * exp<native> (-2.302585092994046 * log<native> (1.0 + exp<native> (-x))) + 1.0e-7;
}

// sin y cos de 2 pi t (t en ciclos). Portable: seno y coseno del ángulo mitad por Taylor (|a| <= pi/2; resto < 5e-14) y
// fórmulas del ángulo doble
template <bool native> inline void sinCos (double t, double& s, double& c)
{
    if (native)
    {
        s = std::sin (juce::MathConstants<double>::twoPi * t); c = std::cos (juce::MathConstants<double>::twoPi * t);
        return;
    }
    const auto a = (t - std::floor (t + 0.5)) * 3.141592653589793, a2 = a * a;
    auto p = 1.0 / 355687428096000.0;
    p = p * a2 - 1.0 / 1307674368000.0; p = p * a2 + 1.0 / 6227020800.0; p = p * a2 - 1.0 / 39916800.0; p = p * a2 + 1.0 / 362880.0;
    p = p * a2 - 1.0 / 5040.0;          p = p * a2 + 1.0 / 120.0;        p = p * a2 - 1.0 / 6.0;        p = p * a2 + 1.0;
    auto q = 1.0 / 20922789888000.0;
    q = q * a2 - 1.0 / 87178291200.0;   q = q * a2 + 1.0 / 479001600.0;  q = q * a2 - 1.0 / 3628800.0;  q = q * a2 + 1.0 / 40320.0;
    q = q * a2 - 1.0 / 720.0;           q = q * a2 + 1.0 / 24.0;         q = q * a2 - 0.5;              q = q * a2 + 1.0;
    const auto sh = p * a;
    s = 2.0 * sh * q;
    c = 1.0 - 2.0 * sh * sh;
}
inline double dbToGain (double db) { return expP (db * 0.11512925464970229); }
inline double semitones (double st) { return expP (st * 0.057762265046662105); }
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

// La casilla AVX2 y la autoprueba mandan, como en los demás motores
inline void panel (bool avx2, const float* w, const float* x, int cols, float* acc)
{
    if (avx2) { konisimd::ddspPanelAvx2 (w, x, cols, acc); return; }
    for (int j = 0; j < cols; ++j, w += konisimd::kDdspPanel)
    {
        const auto v = x[j];
        for (int r = 0; r < konisimd::kDdspPanel; ++r)
            acc[r] = mulAdd (w[r], v, acc[r]);
    }
}

// Suma de armónicos por Clenshaw en kDdspBlock muestras: b[i] = sum_k (a_k + d_k fr_i) sin (k ph_i) / sin (ph_i)
inline void oscBank (bool avx2, const double* a, const double* d, int count, const double* fr, const double* c2, double* b)
{
    if (avx2) { konisimd::ddspOscAvx2 (a, d, count, fr, c2, b); return; }
    double b1[konisimd::kDdspBlock] = {}, b2[konisimd::kDdspBlock] = {};
    for (int k = count - 1; k >= 0; --k)
        for (int i = 0; i < konisimd::kDdspBlock; ++i)
        {
            const auto t = mulAdd (c2[i], b1[i], mulAdd (d[k], fr[i], a[k]) - b2[i]);
            b2[i] = b1[i]; b1[i] = t;
        }
    std::copy (b1, b1 + konisimd::kDdspBlock, b);
}

// y[i] = sum_t ir[t] x[i - t] en kDdspBlock muestras
inline void fir (bool avx2, const float* ir, int taps, const float* x, float* y)
{
    if (avx2) { konisimd::ddspFirAvx2 (ir, taps, x, y); return; }
    float acc[konisimd::kDdspBlock] = {};
    for (int t = 0; t < taps; ++t)
        for (int i = 0; i < konisimd::kDdspBlock; ++i)
            acc[i] = mulAdd (ir[t], x[i - t], acc[i]);
    std::copy (acc, acc + konisimd::kDdspBlock, y);
}

//==============================================================================
// Matriz en paneles de 64 filas guardados por columnas (el último, relleno con ceros)
struct Matrix
{
    int rows = 0, cols = 0, panels = 0;
    std::vector<float> w;

    void set (const float* src, int r, int c, int c0, int c1) // columnas [c0, c1) de una matriz r x c por filas
    {
        constexpr auto P = konisimd::kDdspPanel;
        rows = r; cols = c1 - c0; panels = (r + P - 1) / P;
        w.assign ((size_t) (panels * P * cols), 0.0f);
        for (int i = 0; i < r; ++i)
            for (int j = c0; j < c1; ++j)
                w[(size_t) ((i / P) * P * cols + (j - c0) * P + i % P)] = src[i * c + j];
    }
    // y (panels x 64) += W x
    void mul (bool avx2, const float* x, float* y) const
    {
        for (int p = 0; p < panels; ++p)
            panel (avx2, w.data() + (size_t) p * (size_t) (konisimd::kDdspPanel * cols), x, cols, y + p * konisimd::kDdspPanel);
    }
};

struct Norm { std::vector<float> g, b; }; // LayerNorm

struct Register
{
    juce::String name;
    std::vector<int> performers;                 // filas de emb
    std::array<float, kZ> medoid {}, centroid {}, type {};
    float lo = 40.0f, hi = 80.0f;                // f0 p5 y p95 (MIDI; media de los intérpretes en semitonos)
    float top = -15.0f;                          // p95 de la sonoridad entrenada (dB): lo que oye el modelo a velocidad 127
};

struct Family
{
    int index = 0;
    std::vector<Register> regs;
    juce::StringArray vowels, techniques;
    Matrix ihAB, ihE, hh, o0Y, o0E, o1;
    std::vector<float> bih, bhh, bo0, bo1, mfW, mfB, mpW, mpB, meW, meB, emb, vemb, temb, eemb;
    Norm mf, mp, me, o0;
    juce::String file, license, version;
    bool half = false;
    juce::int64 fileBytes = 0;
    int parameters = 0;

    // Reparto por altura: registros por el centro de su tesitura (sin Countertenor: un solo cantante), una octava Do-Si cada
    // uno; la primera octava, la que deja más notas del reparto dentro de lo entrenado
    std::vector<int> autoOrder;
    int autoOctave = 2;
    float autoFit = 0.0f;
    int autoRegister (double note) const
    {
        if (autoOrder.empty()) return 0;
        const auto i = (int) std::floor (note / 12.0) - 1 - autoOctave;
        return autoOrder[(size_t) juce::jlimit (0, (int) autoOrder.size() - 1, i)];
    }
    void buildAuto()
    {
        for (int r = 0; r < (int) regs.size(); ++r)
            if (regs[(size_t) r].name != "Countertenor") autoOrder.push_back (r);
        const auto centre = [this] (int r) { return regs[(size_t) r].lo + regs[(size_t) r].hi; };
        std::stable_sort (autoOrder.begin(), autoOrder.end(), [&] (int a, int b) { return centre (a) < centre (b); });
        int best = -1;
        for (int o = 1; o <= 4; ++o)
        {
            int inside = 0;
            for (int i = 0; i < (int) autoOrder.size(); ++i)
                for (int n = 12 * (o + i + 1), e = n + 12; n < e; ++n)
                    inside += (float) n >= regs[(size_t) autoOrder[(size_t) i]].lo && (float) n <= regs[(size_t) autoOrder[(size_t) i]].hi ? 1 : 0;
            if (inside > best) { best = inside; autoOctave = o; }
        }
        autoFit = autoOrder.empty() ? 0.0f : (float) best / (float) (12 * autoOrder.size());
    }
    // Mezcla de dos registros: en Voices, solo del mismo sexo (0-1 mujeres, 2-4 hombres); en instrumentos, vecinos
    bool canBlend (int a, int b) const
    {
        if (a == b) return false;
        return index == 0 ? (a < 2) == (b < 2) : std::abs (a - b) == 1;
    }
};

// Lo cargado de la carpeta de modelos
struct Bank
{
    std::array<std::unique_ptr<Family>, kFamilies> family;
    const Family* get (int f) const { return juce::isPositiveAndBelow (f, kFamilies) ? family[(size_t) f].get() : nullptr; }
    bool any() const { for (auto& f : family) if (f != nullptr) return true; return false; }
};

//==============================================================================
// Lector de safetensors (u64 LE con la longitud de la cabecera + JSON + datos; float32 o float16)
struct Reader
{
    static float halfToFloat (juce::uint16 h)
    {
        const auto e = (h >> 10) & 31, m = h & 1023;
        const auto v = e == 0 ? std::ldexp ((float) m, -24) : std::ldexp (1.0f + (float) m / 1024.0f, e - 15);
        return e == 31 ? 0.0f : (h & 0x8000) != 0 ? -v : v; // (inf y NaN no existen en un modelo válido)
    }

    // Añade a bank las familias del fichero que aún no estén. Devuelve el error, o vacío
    // precision: 0 solo float16, 1 solo float32, -1 cualquiera. found acumula lo que trae el fichero (bit 0 fp16, bit 1 fp32)
    static juce::String load (const juce::File& file, Bank& bank, int precision = -1, int* found = nullptr)
    {
        juce::MemoryMappedFile map (file, juce::MemoryMappedFile::readOnly);
        const auto* data = static_cast<const juce::uint8*> (map.getData());
        const auto size = (juce::uint64) map.getSize();
        if (data == nullptr || size < 16) return "cannot be read";
        const auto n = juce::ByteOrder::littleEndianInt64 (data);
        if (n > size - 8 || n > 16u * 1024u * 1024u) return "is not a safetensors file";
        const auto header = juce::JSON::parse (juce::String::fromUTF8 (reinterpret_cast<const char*> (data + 8), (int) n));
        const auto meta = header["__metadata__"];
        if (meta["format"].toString() != "konisynth-ddsp") return "is not a KoniSynth DDSP model";
        if (meta["format_version"].toString() != "1") return "needs a newer KoniSynth (format " + meta["format_version"].toString() + ")";
        const auto manifest = juce::JSON::parse (meta["konisynth"].toString());
        const auto* families = manifest["families"].getArray();
        if (families == nullptr) return "has no manifest";

        const auto* base = data + 8 + n;
        const auto dataSize = size - 8 - n;
        bool ok = true, half = false;
        juce::String prefix;
        // Tensor por nombre: floats por filas; comprueba forma y límites
        const auto tensor = [&] (const char* name, int rows, int cols) -> std::vector<float>
        {
            const auto t = header[juce::Identifier (prefix + name)];
            const auto* shape = t["shape"].getArray();
            const auto* off = t["data_offsets"].getArray();
            const auto type = t["dtype"].toString();
            const auto bytes = type == "F16" ? 2u : 4u;
            if (shape == nullptr || off == nullptr || off->size() != 2 || (type != "F16" && type != "F32")) { ok = false; return {}; }
            const auto r = shape->size() > 0 ? (int) shape->getReference (0) : 0, c = shape->size() > 1 ? (int) shape->getReference (1) : 1;
            const auto a = (juce::int64) off->getReference (0), b = (juce::int64) off->getReference (1);
            if (r <= 0 || r > 4096 || c != cols || (rows > 0 && r != rows) || a < 0 || b < a || (juce::uint64) b > dataSize
                || (juce::uint64) (b - a) != (juce::uint64) r * (juce::uint64) c * bytes) { ok = false; return {}; }
            half = type == "F16";
            std::vector<float> out ((size_t) r * (size_t) c);
            const auto* src = base + a;
            for (size_t i = 0; i < out.size(); ++i)
                if (bytes == 2) out[i] = halfToFloat (juce::ByteOrder::littleEndianShort (src + 2 * i));
                else { const auto u = juce::ByteOrder::littleEndianInt (src + 4 * i); std::memcpy (&out[i], &u, 4); }
            for (auto v : out) if (! std::isfinite (v)) { ok = false; break; }
            return out;
        };

        juce::String error;
        for (const auto& f : *families)
        {
            const auto id = f["family"].toString();
            int index = -1;
            for (int i = 0; i < kFamilies; ++i) if (id == kFamilyIds[i]) index = i;
            if (index < 0) continue;
            const auto stored = header[juce::Identifier (f["tensor_prefix"].toString() + "gru.weight_ih_l0")]["dtype"].toString() == "F16" ? 0 : 1;
            if (found != nullptr) *found |= 1 << stored;
            if (bank.family[(size_t) index] != nullptr || (precision >= 0 && precision != stored)) continue;
            if ((int) f["fs"] != 44100 || (int) f["hop"] != 882 || (int) f["harmonics"] != kHarm || (int) f["noise_bands"] != kBands)
            { error = "has a family this version cannot play (" + id + ")"; continue; }
            prefix = f["tensor_prefix"].toString();
            ok = true;
            auto m = std::make_unique<Family>();
            m->index = index;
            const auto ih = tensor ("gru.weight_ih_l0", 3 * kH, 3 * kD), hh = tensor ("gru.weight_hh_l0", 3 * kH, kH),
                       o0 = tensor ("out.0.0.weight", kD, kH + 3 * kD), o1 = tensor ("out.1.weight", kOut, kD);
            m->bih = tensor ("gru.bias_ih_l0", 3 * kH, 1); m->bhh = tensor ("gru.bias_hh_l0", 3 * kH, 1);
            m->bo0 = tensor ("out.0.0.bias", kD, 1);       m->bo1 = tensor ("out.1.bias", kOut, 1);
            m->o0.g = tensor ("out.0.1.weight", kD, 1);    m->o0.b = tensor ("out.0.1.bias", kD, 1);
            m->mfW = tensor ("mf.0.weight", kD, 1);        m->mfB = tensor ("mf.0.bias", kD, 1);
            m->mf.g = tensor ("mf.1.weight", kD, 1);       m->mf.b = tensor ("mf.1.bias", kD, 1);
            m->mpW = tensor ("mp.0.weight", kD, 1);        m->mpB = tensor ("mp.0.bias", kD, 1);
            m->mp.g = tensor ("mp.1.weight", kD, 1);       m->mp.b = tensor ("mp.1.bias", kD, 1);
            m->meW = tensor ("me.0.weight", kD, kStyle);   m->meB = tensor ("me.0.bias", kD, 1);
            m->me.g = tensor ("me.1.weight", kD, 1);       m->me.b = tensor ("me.1.bias", kD, 1);
            m->emb = tensor ("emb.weight", 0, kZ);         m->vemb = tensor ("vemb.weight", kSlots, kVowel);
            m->temb = tensor ("temb.weight", kSlots, kTech); m->eemb = tensor ("eemb.weight", 3, kEffort);
            if (! ok) { error = "is damaged (" + id + ")"; continue; }
            m->ihAB.set (ih.data(), 3 * kH, 3 * kD, 0, 2 * kD); m->ihE.set (ih.data(), 3 * kH, 3 * kD, 2 * kD, 3 * kD);
            m->hh.set (hh.data(), 3 * kH, kH, 0, kH);
            m->o0Y.set (o0.data(), kD, kH + 3 * kD, 0, kH + 2 * kD); m->o0E.set (o0.data(), kD, kH + 3 * kD, kH + 2 * kD, kH + 3 * kD);
            m->o1.set (o1.data(), kOut, kD, 0, kD);
            if (const auto* a = f["vowels"].getArray())     for (auto& v : *a) m->vowels.add (v.toString());
            if (const auto* a = f["techniques"].getArray()) for (auto& v : *a) m->techniques.add (v.toString());
            m->license = meta["license"].toString(); m->version = meta["models_version"].toString();
            m->file = file.getFileName(); m->fileBytes = file.getSize(); m->half = half; m->parameters = (int) f["parameters"];
            if (! readRegisters (f, *m)) { error = "has no usable registers (" + id + ")"; continue; }
            m->buildAuto();
            bank.family[(size_t) index] = std::move (m);
        }
        return error;
    }

    static bool readRegisters (const juce::var& f, Family& m)
    {
        const auto* regs = f["registers"].getArray();
        const auto* perf = f["performers"].getArray();
        const auto* types = f["type_rows"].getArray();
        const auto rows = (int) m.emb.size() / kZ;
        if (regs == nullptr || perf == nullptr || types == nullptr || regs->isEmpty() || regs->size() > kMaxRegs) return false;
        for (const auto& name : *regs)
        {
            Register r;
            r.name = name.toString();
            double lo = 0, hi = 0, top = 0;
            for (const auto& p : *perf)
            {
                if (p["group"].toString() != r.name) continue;
                const auto row = (int) p["index"];
                const auto* f0 = p["f0_p5_p95"].getArray();
                const auto* pw = p["pw_sound_p5_p95"].getArray();
                if (row < 0 || row >= rows || f0 == nullptr || pw == nullptr || f0->size() != 2 || pw->size() != 2) return false;
                r.performers.push_back (row);
                const auto midi = [] (double hz) { return 69.0 + 12.0 * std::log2 (std::max (hz, 1.0) / 440.0); };
                lo += midi ((double) f0->getReference (0)); hi += midi ((double) f0->getReference (1)); top += (double) pw->getReference (1);
            }
            const auto n = r.performers.size();
            if (n == 0) return false;
            r.lo = (float) (lo / (double) n); r.hi = (float) (hi / (double) n); r.top = (float) (top / (double) n);
            for (auto row : r.performers)
                for (int k = 0; k < kZ; ++k) r.centroid[(size_t) k] += m.emb[(size_t) (row * kZ + k)] / (float) n;
            auto best = std::numeric_limits<float>::max();
            for (auto row : r.performers) // medoide: el intérprete más cercano al centroide
            {
                float d = 0.0f;
                for (int k = 0; k < kZ; ++k) { const auto e = m.emb[(size_t) (row * kZ + k)] - r.centroid[(size_t) k]; d += e * e; }
                if (d < best) { best = d; std::copy_n (m.emb.begin() + row * kZ, kZ, r.medoid.begin()); }
            }
            r.type = r.centroid;
            for (const auto& t : *types)
                if (t["group"].toString() == r.name)
                    if (const auto row = (int) t["row"]; row >= 0 && row < rows) std::copy_n (m.emb.begin() + row * kZ, kZ, r.type.begin());
            m.regs.push_back (std::move (r));
        }
        return true;
    }
};

//==============================================================================
// Estado del decodificador de una instancia. Lo que solo depende del estilo (z, vocal, técnica, esfuerzo) se guarda y se
// recalcula al cambiar: por trama quedan las columnas de f0, sonoridad y estado
struct Decoder
{
    alignas (32) std::array<float, kH> h {};
    alignas (32) std::array<float, 3 * kH> gie {};
    alignas (32) std::array<float, kD> poe {};
    std::array<float, kStyle> style {};
    const Family* styleOf = nullptr;
    std::array<float, 17> activity {}; // 5 salidas de la primera capa, 7 del estado de la GRU y 5 de la última: las dibuja el panel

    void reset() { h.fill (0.0f); }

    static void normLeaky (float* x, const Norm& n)
    {
        double m = 0.0, v = 0.0;
        for (int i = 0; i < kD; ++i) m += x[i];
        m /= kD;
        for (int i = 0; i < kD; ++i) { const auto d = x[i] - m; v += d * d; }
        const auto r = 1.0 / std::sqrt (v / kD + 1.0e-5);
        for (int i = 0; i < kD; ++i)
        {
            const auto y = (x[i] - m) * r * n.g[(size_t) i] + n.b[(size_t) i];
            x[i] = (float) (y >= 0.0 ? y : 0.01 * y);
        }
    }

    void setStyle (const Family& m, const std::array<float, kStyle>& s, bool avx2)
    {
        if (styleOf == &m)
        {
            float d = 0.0f;
            for (int i = 0; i < kStyle; ++i) d = std::max (d, std::abs (s[(size_t) i] - style[(size_t) i]));
            if (d < 1.0e-6f) return;
        }
        styleOf = &m; style = s;
        alignas (32) float e[kD];
        for (int i = 0; i < kD; ++i)
        {
            double a = m.meB[(size_t) i];
            for (int k = 0; k < kStyle; ++k) a += (double) m.meW[(size_t) (i * kStyle + k)] * s[(size_t) k];
            e[i] = (float) a;
        }
        normLeaky (e, m.me);
        std::copy (m.bih.begin(), m.bih.end(), gie.begin());
        m.ihE.mul (avx2, e, gie.data());
        std::copy (m.bo0.begin(), m.bo0.end(), poe.begin());
        m.o0E.mul (avx2, e, poe.data());
    }

    // Una trama: o = 1 global + 80 armónicos + 65 bandas (antes de expSigmoid)
    template <bool native> void step (const Family& m, double f0, double db, bool avx2, float* o)
    {
        alignas (32) float x[kH + 2 * kD]; // [estado nuevo | f0 | sonoridad]
        const auto sf = (12.0 * Math::log<native> (juce::jlimit (1.0, 20000.0, f0) / 440.0) / 0.6931471805599453 + 69.0) / 127.0;
        const auto sp = db / 80.0 + 1.0;
        for (int i = 0; i < kD; ++i)
        {
            x[kH + i] = (float) (m.mfW[(size_t) i] * sf + m.mfB[(size_t) i]);
            x[kH + kD + i] = (float) (m.mpW[(size_t) i] * sp + m.mpB[(size_t) i]);
        }
        normLeaky (x + kH, m.mf);
        normLeaky (x + kH + kD, m.mp);
        alignas (32) float gi[3 * kH], gh[3 * kH];
        std::copy (gie.begin(), gie.end(), gi);
        m.ihAB.mul (avx2, x + kH, gi);
        std::copy (m.bhh.begin(), m.bhh.end(), gh);
        m.hh.mul (avx2, h.data(), gh);
        for (int i = 0; i < kH; ++i) // GRU de PyTorch: puertas r, z, n
        {
            const auto r = Math::sigmoid<native> ((double) gi[i] + gh[i]);
            const auto z = Math::sigmoid<native> ((double) gi[kH + i] + gh[kH + i]);
            const auto n = Math::tanh<native> (gi[2 * kH + i] + r * gh[2 * kH + i]);
            h[(size_t) i] = x[i] = (float) ((1.0 - z) * n + z * h[(size_t) i]);
        }
        alignas (32) float p[kD], y[3 * konisimd::kDdspPanel] = {};
        std::copy (poe.begin(), poe.end(), p);
        m.o0Y.mul (avx2, x, p);
        normLeaky (p, m.o0);
        std::copy (m.bo1.begin(), m.bo1.end(), y);
        m.o1.mul (avx2, p, y);
        std::copy (y, y + kOut, o);
        for (int i = 0; i < 5; ++i) { activity[(size_t) i] = x[kH + 51 * i]; activity[(size_t) (12 + i)] = p[51 * i]; }
        for (int i = 0; i < 7; ++i) activity[(size_t) (5 + i)] = x[73 * i];
    }
};
} // namespace Ddsp

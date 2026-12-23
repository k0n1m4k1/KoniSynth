// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Includes material from fm1-emu by Joakim Eriksson (MIT); that material keeps its own copyright and licence (see THIRD-PARTY-NOTICES.txt)
// Port a C++ del intérprete de referencia de fm1-emu (crate fm1-core, lib.rs; Joakim Eriksson, licencia MIT). Ver
// Fm1Cpu.h. Los comentarios de campos y de muestras del corpus resumen los del original; las cifras de muestras son
// las que da fm1-emu, no medidas nuestras.
#include "Fm1Cpu.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <string_view>
#if (defined(_WIN32) && defined(_M_X64))
 #include <intrin.h>
#elif (defined(__linux__) && defined(__x86_64__))
 #include <cpuid.h>
#endif

namespace fm1
{
namespace
{
using sv = std::string_view;

constexpr uint16_t kRouteSyntax = 30, kRouteFpu = 31;
constexpr uint8_t kRawPopRetsMask = 0x80 | 27;  // la forma de 4 bytes de la ruta 27 (d1 e8 <máscara>)

bool has (sv h, sv n) noexcept { return h.find (n) != sv::npos; }

// split_once para patrones cortos
bool split2 (sv h, sv n, sv& a, sv& b) noexcept
{
    const auto i = h.find (n);
    if (i == sv::npos)
        return false;
    a = h.substr (0, i);
    b = h.substr (i + n.size());
    return true;
}

bool stripPrefix (sv& s, sv p) noexcept
{
    if (! s.starts_with (p)) return false;
    s.remove_prefix (p.size());
    return true;
}

bool stripSuffix (sv& s, sv p) noexcept
{
    if (! s.ends_with (p)) return false;
    s.remove_suffix (p.size());
    return true;
}

uint32_t sx8 (uint32_t x) noexcept { return (uint32_t) (int32_t) (int8_t) (uint8_t) x; }
uint32_t sx16 (uint32_t x) noexcept { return (uint32_t) (int32_t) (int16_t) (uint16_t) x; }
uint32_t bswap32 (uint32_t x) noexcept
{
    return (x >> 24) | ((x >> 8) & 0xff00u) | ((x << 8) & 0xff0000u) | (x << 24);
}
uint32_t brev32 (uint32_t x) noexcept
{
    uint32_t r = 0;
    for (int i = 0; i < 32; ++i)
        r |= ((x >> i) & 1u) << (31 - i);
    return r;
}

// a + b + cin con las banderas (resta: a + ~b + 1; con préstamo: a + ~b + C)
uint32_t addFlags (uint32_t a, uint32_t b, uint32_t cin, uint32_t& f) noexcept
{
    const uint64_t w = (uint64_t) a + b + cin;
    const auto r = (uint32_t) w;
    f = (r >> 31) * kFlagN | (uint32_t) (w >> 32) * kFlagC | (uint32_t) (r == 0) * kFlagZ
      | (((a ^ r) & (b ^ r)) >> 31) * kFlagV;
    return r;
}

uint32_t alu (Fm1Pre::AluOp op, uint32_t a, uint32_t b) noexcept
{
    switch (op)
    {
        case Fm1Pre::Add:    return a + b;
        case Fm1Pre::Sub:    return a - b;
        case Fm1Pre::RSub:   return b - a;
        case Fm1Pre::And:    return a & b;
        case Fm1Pre::AndNot: return a & ~b;
        case Fm1Pre::Or:     return a | b;
        case Fm1Pre::Xor:    return a ^ b;
        case Fm1Pre::Mul:    return a * b;
        case Fm1Pre::Shl:    return a << (b & 31);
        case Fm1Pre::Shr:    return a >> (b & 31);
        case Fm1Pre::Sar:    return (uint32_t) ((int32_t) a >> (b & 31));
    }
    return 0;
}

// <<<, __builtin_pi32v2_qasl: desplazamiento a la izquierda saturado al rango con signo de 32 bits
uint32_t qasl (uint32_t x, uint32_t n) noexcept
{
    const auto v = (int64_t) (int32_t) x;
    if (v == 0) return 0;
    if (n >= 32) return v < 0 ? 0x80000000u : 0x7fffffffu;
    return (uint32_t) (int32_t) std::clamp<int64_t> (v << n, INT32_MIN, INT32_MAX);
}

// ---- comparaciones -----------------------------------------------------------------------------------------------
enum class Cond { Eq, Ne, LtU, GtU, LeU, GeU, LtS, GtS, LeS, GeS, FEq, FUne, FLt, FUge, FLe, FUgt, FGe, FUlt, FGt, FUle };

Cond condOfFam (uint64_t fam, bool alt) noexcept
{
    switch (fam)
    {
        case 0:  return alt ? Cond::Ne : Cond::Eq;
        case 1:  return alt ? Cond::LtU : Cond::GeU;
        case 4:  return alt ? Cond::LeU : Cond::GtU;
        case 5:  return alt ? Cond::LtS : Cond::GeS;
        case 8:  return alt ? Cond::FUne : Cond::FEq;
        case 9:  return alt ? Cond::FLt : Cond::FUge;
        case 12: return alt ? Cond::FLe : Cond::FUgt;
        case 13: return alt ? Cond::FUlt : Cond::FGe;
        case 14: return alt ? Cond::FUle : Cond::FGt;
        default: return alt ? Cond::LeS : Cond::GtS;
    }
}

// Comparación en coma flotante sobre los bits de los registros (NaN: las ordenadas dan falso, las no ordenadas cierto)
bool fcond (Cond c, uint32_t l, uint32_t r) noexcept
{
    const auto x = std::bit_cast<float> (l), y = std::bit_cast<float> (r);
    switch (c)
    {
        case Cond::FEq:  return x == y;
        case Cond::FUne: return ! (x == y);
        case Cond::FLt:  return x < y;
        case Cond::FUge: return ! (x < y);
        case Cond::FLe:  return x <= y;
        case Cond::FUgt: return ! (x <= y);
        case Cond::FGe:  return x >= y;
        case Cond::FUlt: return ! (x >= y);
        case Cond::FGt:  return x > y;
        default:         return ! (x > y);
    }
}

bool condEval (Cond c, uint32_t l, uint32_t r) noexcept
{
    switch (c)
    {
        case Cond::Eq:  return l == r;
        case Cond::Ne:  return l != r;
        case Cond::LtU: return l < r;
        case Cond::GtU: return l > r;
        case Cond::LeU: return l <= r;
        case Cond::GeU: return l >= r;
        case Cond::LtS: return (int32_t) l < (int32_t) r;
        case Cond::GtS: return (int32_t) l > (int32_t) r;
        case Cond::LeS: return (int32_t) l <= (int32_t) r;
        case Cond::GeS: return (int32_t) l >= (int32_t) r;
        default:        return fcond (c, l, r);
    }
}

// Condición común a todas las familias if: fam = byte1 & 7 de las formas de 4 bytes (e8 ==, e9 >= u, ec > u,
// ed >= s, ee > s), también el código de familia de las de inmediato (f8/f9/fc/fd/fe) y de 6 bytes (4x ff); alt
// invierte a !=, <, <=. fam >= 8: la comparación en coma flotante (iff).
bool cmpCond (uint64_t fam, bool alt, uint32_t a, uint32_t b) noexcept
{
    if (fam >= 8)
        return fcond (condOfFam (fam, alt), a, b);
    bool base;
    switch (fam)
    {
        case 0:  base = a == b; break;
        case 1:  base = a >= b; break;
        case 4:  base = a > b; break;
        case 5:  base = (int32_t) a >= (int32_t) b; break;
        default: base = (int32_t) a > (int32_t) b; break;
    }
    return base != alt;
}

// ---- FPU (3f e5) -------------------------------------------------------------------------------------------------
// Conversiones saturadas como "as" de Rust: NaN -> 0, fuera de rango -> el extremo
int32_t f2i (float x) noexcept
{
    if (std::isnan (x)) return 0;
    if (x >= 2147483648.0f) return INT32_MAX;
    if (x < -2147483648.0f) return INT32_MIN;
    return (int32_t) x;
}
uint32_t f2u (float x) noexcept
{
    if (std::isnan (x) || x <= 0.0f) return 0;
    if (x >= 4294967296.0f) return UINT32_MAX;
    return (uint32_t) x;
}
// Redondeo al par más cercano sin depender del modo de redondeo del hilo
float roundTiesEven (float x) noexcept
{
    const float f = std::floor (x);
    const float d = x - f;
    if (d > 0.5f) return f + 1.0f;
    if (d < 0.5f) return f;
    return std::fmod (f, 2.0f) == 0.0f ? f : f + 1.0f;
}

// Operación binaria 0 +, 1 -, 2 *, 3 /, 5 fmin, 6 fmax sobre (a, b); unaria "K f" sobre a: K 0..3 ftoi, 4..7 ftou,
// c..f ftof (un float entero), redondeo por K & 3 (0 al par más cercano, 1 truncar, 2 techo, 3 suelo); 0x8f itof,
// 0x9f utof. Las operaciones 7 y 8 son d += a * b y d -= a * b sin fusionar (el producto se redondea antes de sumar).
// Supuesto (fm1-emu): el redondeo y los subnormales del hardware no se han medido. Si el hilo tiene FTZ/DAZ activos
// (ScopedNoDenormals), los subnormales se pierden aquí y no en fm1-emu.
uint32_t fpuD (uint8_t op, uint32_t d, uint32_t a, uint32_t b) noexcept
{
    const auto x = std::bit_cast<float> (a), y = std::bit_cast<float> (b);
    const auto rnd = [x] (uint8_t k) -> float
    {
        switch (k & 3)
        {
            case 0:  return roundTiesEven (x);
            case 1:  return std::trunc (x);
            case 2:  return std::ceil (x);
            default: return std::floor (x);
        }
    };
    switch (op)
    {
        case 0: return std::bit_cast<uint32_t> (x + y);
        case 1: return std::bit_cast<uint32_t> (x - y);
        case 2: return std::bit_cast<uint32_t> (x * y);
        case 3: return std::bit_cast<uint32_t> (x / y);
        case 5: return std::bit_cast<uint32_t> (std::fmin (x, y));
        case 6: return std::bit_cast<uint32_t> (std::fmax (x, y));
        case 7: { const float p = x * y; return std::bit_cast<uint32_t> (std::bit_cast<float> (d) + p); }
        case 8: { const float p = x * y; return std::bit_cast<uint32_t> (std::bit_cast<float> (d) - p); }
        case 0x8f: return std::bit_cast<uint32_t> ((float) (int32_t) a);
        case 0x9f: return std::bit_cast<uint32_t> ((float) a);
        default:
        {
            const uint8_t k = op >> 4;
            if (k <= 3) return (uint32_t) f2i (rnd (k));
            if (k <= 7) return f2u (rnd (k));
            return std::bit_cast<uint32_t> (rnd (k));
        }
    }
}

// (op, d, a, b) de una instrucción FPU
void decodeFpu (uint64_t raw, uint8_t& op, uint8_t& d, uint8_t& a, uint8_t& b) noexcept
{
    const auto b2 = (uint8_t) (raw >> 16), b3 = (uint8_t) (raw >> 24);
    if ((b2 & 0xf) == 0xf) { op = b2; d = b3 >> 4; a = b3 & 0xf; b = 0; }
    else                   { op = b2 & 0xf; d = b3 >> 4; a = b2 >> 4; b = b3 & 0xf; }
}

// ---- familias decodificadas por sus campos -------------------------------------------------------------------------
using Rhs = Fm1Pre::Rhs;
using AluOp = Fm1Pre::AluOp;

struct Alu4 { bool dstMem; uint8_t dst; int32_t memOff; uint8_t src; AluOp op; Rhs rhs; };

int32_t sext6x4 (uint64_t v) noexcept
{
    const auto x = (int32_t) (v & 0x3f);
    return 4 * ((x & 0x20) != 0 ? x - 0x40 : x);
}

// Las ALU de 4 bytes con byte1 = e0/e1/e8/eb/ef (verificadas por fm1-emu en todas sus muestras de V13, isa-notes):
//   e0 b4 / e1 90 / e1 f0   R = R op R: d = bits(28,31) a = bits(20,23) b = bits(24,27), subop bits(16,19):
//                           b4 {0 +, 2 -}, 90 {0 |, 1 ^, 2 &}, f0 {0 *}
//   e1 op4 0..3             R = R + sext14(bits(16,27) | op4 << 12)
//   e1 op4 4/5/6/7, e       R = R |, ^, &, &~, * compuesto;  e0 op4 e/f: R +, - compuesto
//   e0 op4 a                R = compuesto - R          (d = bits(0,3), s = bits(28,31))
//   e8 64 / 68              [R+off] op= R: base = bits(28,31) src = bits(24,27) off = 4·sext6(bits(18,23))
//   eb / ef                 [R+off] op= imm: base = bits(28,31) off = 4·sext6(bits(0,5)), bits(6,7) eligen la op
bool decodeAlu4 (uint64_t raw, Alu4& out) noexcept
{
    const auto b0 = (uint32_t) (raw & 0xff);
    auto b1 = (uint32_t) ((raw >> 8) & 0xff);
    if (b1 == 0xf0) b1 = 0xe0;  // f0/f1: las gemelas que fijan banderas (impresas con " #")
    else if (b1 == 0xf1) b1 = 0xe1;
    const auto op4 = b0 >> 4;
    const auto code = (uint32_t) ((raw >> 24) & 0xf);
    const auto m = (uint32_t) ((raw >> 16) & 0xff);
    const auto imm12 = (uint32_t) ((raw >> 16) & 0xfff);
    const auto comp = composedImm (code, m);
    const auto dLo = (uint8_t) (b0 & 0xf);
    const auto sHi = (uint8_t) ((raw >> 28) & 0xf);
    const auto regDst = [&] (AluOp op, Rhs rhs) { out = { false, dLo, 0, sHi, op, rhs }; return true; };
    const auto imm = [] (uint32_t x) { return Rhs { Fm1Pre::RhsImm, x }; };

    if ((b0 == 0xb4 && b1 == 0xe0) || ((b0 == 0x90 || b0 == 0xc8 || b0 == 0x94 || b0 == 0xf0) && b1 == 0xe1))
    {
        // formas de tres registros; c8 = desplazamientos por registro, 94 = R op (1 << R). (b4 e1 es el extractor
        // de campo de bits, no una suma.)
        const auto sub = (uint32_t) ((raw >> 16) & 0xf);
        AluOp op;
        if (b0 == 0xb4 && sub == 0) op = Fm1Pre::Add;
        else if (b0 == 0xb4 && sub == 2) op = Fm1Pre::Sub;
        else if ((b0 == 0x90 || b0 == 0x94) && sub == 0) op = Fm1Pre::Or;
        else if ((b0 == 0x90 || b0 == 0x94) && sub == 1) op = Fm1Pre::Xor;
        else if ((b0 == 0x90 || b0 == 0x94) && sub == 2) op = Fm1Pre::And;
        else if (b0 == 0x94 && sub == 3) op = Fm1Pre::AndNot;  // 94 e1 A3 DB: rD = rA & ~(1 << rB)
        else if (b0 == 0xf0 && sub == 0) op = Fm1Pre::Mul;
        else if (b0 == 0xc8 && sub == 0) op = Fm1Pre::Shl;
        else if (b0 == 0xc8 && sub == 2) op = Fm1Pre::Shr;
        else if (b0 == 0xc8 && sub == 3) op = Fm1Pre::Sar;
        else return false;
        const auto rr = (uint32_t) ((raw >> 24) & 0xf);
        out = { false, sHi, 0, (uint8_t) ((raw >> 20) & 0xf), op,
                Rhs { b0 == 0x94 ? Fm1Pre::RhsBit : Fm1Pre::RhsReg, rr } };
        return true;
    }
    if (b1 == 0xe0)
    {
        if (op4 == 0xe) return regDst (Fm1Pre::Add, imm (comp));
        if (op4 == 0xf) return regDst (Fm1Pre::Sub, imm (comp));
        if (op4 == 0xa) return regDst (Fm1Pre::RSub, imm (comp));
        return false;
    }
    if (b1 == 0xe1)
    {
        if (op4 <= 3)
        {
            auto x = imm12 | (op4 << 12);
            if ((x & 0x2000) != 0) x |= ~0x3fffu;
            return regDst (Fm1Pre::Add, imm (x));
        }
        switch (op4)
        {
            case 4:   return regDst (Fm1Pre::Or, imm (comp));
            case 5:   return regDst (Fm1Pre::Xor, imm (comp));
            case 6:   return regDst (Fm1Pre::And, imm (comp));
            case 7:   return regDst (Fm1Pre::AndNot, imm (comp));
            case 0xe: return regDst (Fm1Pre::Mul, imm (comp));
            default:  return false;
        }
    }
    if (b1 == 0xe8 && (b0 == 0x6c || b0 == 0x6d))
    {
        // [R+#i] <<= #n (6c e8): base bits 28-31, desplazamiento en palabras bits 18-23, cuenta bits 24-27, op bits
        // 16-17 como los de e1; 6d e8: lo mismo con 16 más en la cuenta
        AluOp op;
        switch ((raw >> 16) & 3)
        {
            case 0: op = Fm1Pre::Shl; break;
            case 2: op = Fm1Pre::Shr; break;
            case 3: op = Fm1Pre::Sar; break;
            default: return false;
        }
        out = { true, 0, sext6x4 (raw >> 18), sHi, op, imm ((uint32_t) ((raw >> 24) & 0xf) + 16 * (b0 & 1)) };
        return true;
    }
    if (b1 == 0xe8 && b0 == 0x66)
    {
        // [R+#i] op= 1 << R (66 e8): el formato de 64 e8 con operando de bit; op {0 |, 1 ^, 2 &, 3 &~}
        static constexpr AluOp ops[] = { Fm1Pre::Or, Fm1Pre::Xor, Fm1Pre::And, Fm1Pre::AndNot };
        out = { true, 0, sext6x4 (raw >> 18), sHi, ops[(raw >> 16) & 3], Rhs { Fm1Pre::RhsBit, (uint32_t) ((raw >> 24) & 0xf) } };
        return true;
    }
    if (b1 == 0xe8 && (b0 == 0x64 || b0 == 0x68 || b0 == 0x6e))
    {
        // 6e e8: [R+#i] <<= R / >>= R / >>>= R, la gemela por registro de 6c e8 (1 es el <<<= saturado, no se toma)
        const auto sub = (raw >> 16) & 3;
        AluOp op;
        if (b0 == 0x64 && sub == 0) op = Fm1Pre::Or;
        else if (b0 == 0x64 && sub == 1) op = Fm1Pre::Xor;
        else if (b0 == 0x64 && sub == 2) op = Fm1Pre::And;
        else if (b0 == 0x68 && sub == 0) op = Fm1Pre::Add;
        else if (b0 == 0x68 && sub == 2) op = Fm1Pre::Sub;
        else if (b0 == 0x6e && sub == 0) op = Fm1Pre::Shl;
        else if (b0 == 0x6e && sub == 2) op = Fm1Pre::Shr;
        else if (b0 == 0x6e && sub == 3) op = Fm1Pre::Sar;
        else return false;
        out = { true, 0, sext6x4 (raw >> 18), sHi, op, Rhs { Fm1Pre::RhsReg, (uint32_t) ((raw >> 24) & 0xf) } };
        return true;
    }
    if (b1 == 0xeb || b1 == 0xef)
    {
        const auto sel = (b0 >> 6) & 3;
        AluOp op;
        uint32_t x;
        if (b1 == 0xef) { static constexpr AluOp ops[] = { Fm1Pre::Or, Fm1Pre::Xor, Fm1Pre::And, Fm1Pre::AndNot }; op = ops[sel]; x = comp; }
        else if (sel == 2) { op = Fm1Pre::Add; x = comp; }
        else if (sel == 3) { op = Fm1Pre::Add; x = (imm12 & 0x800) != 0 ? (imm12 | ~0xfffu) : imm12; }
        else return false;
        out = { true, 0, sext6x4 (raw), sHi, op, imm (x) };
        return true;
    }
    return false;
}

struct BitTest { uint8_t reg; Rhs mask; bool ne; int64_t off; };

int64_t sextN (uint64_t v, unsigned bits) noexcept
{
    const auto x = (int64_t) (v & ((1ull << bits) - 1));
    return (x & ((int64_t) 1 << (bits - 1))) != 0 ? x - ((int64_t) 1 << bits) : x;
}

// if ((rN & mask) ==/!= 0) goto #off, tres codificaciones (1358 muestras de V13 según fm1-emu):
//   6 bytes 60/61 ff: reg = bits(28,31), bit0 = !=, mask compuesta (bits(24,27), bits(16,23)), off = 2·sext16(bits(32,47))
//   4 bytes 5x e8:    reg = bits(0,3), mask = 1 << bits(27,31), bit25 = !=, off = 2·sext9(bits(16,23) | bit24 << 8)
//   4 bytes fa/fb:    reg = bits(0,3), mask = r[bits(4,7)], byte1 fb = !=, off = 2·sext16(bits(16,31))
bool decodeBitTest (uint64_t raw, uint8_t len, BitTest& out) noexcept
{
    const auto b0 = (uint32_t) (raw & 0xff), b1 = (uint32_t) ((raw >> 8) & 0xff);
    if (len == 6 && b1 == 0xff && (b0 >> 1) == 0x30)
    {
        out = { (uint8_t) ((raw >> 28) & 0xf), Rhs { Fm1Pre::RhsImm, composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff)) },
                (b0 & 1) != 0, 2 * sextN (raw >> 32, 16) };
        return true;
    }
    if (len == 4 && b1 == 0xe8 && (b0 >> 4) == 5)
    {
        out = { (uint8_t) (raw & 0xf), Rhs { Fm1Pre::RhsImm, 1u << ((raw >> 27) & 0x1f) }, ((raw >> 25) & 1) != 0,
                2 * sextN (((raw >> 16) & 0xff) | (((raw >> 24) & 1) << 8), 9) };
        return true;
    }
    if (len == 4 && (b1 == 0xfa || b1 == 0xfb))
    {
        out = { (uint8_t) (raw & 0xf), Rhs { Fm1Pre::RhsReg, (uint32_t) ((raw >> 4) & 0xf) }, (b1 & 1) != 0,
                2 * sextN (raw >> 16, 16) };
        return true;
    }
    return false;
}

// if[s] (rA <op> rB) goto #off: 4 bytes (byte1 e8/e9/ec/ed/ee, bit7 alt, A = bits(28,31), B = bits(0,3),
// off = 2·sext9(bits(16,23) | bit24 << 8)) y 6 bytes (4x ff: fam = bits(1,3), bit0 alt, A = bits(28,31),
// B = bits(24,27), off = 2·sext16(bits(32,47))). Bit 27 / bit 23: la comparación en coma flotante (familias 8..).
bool decodeCmpRrBranch (uint64_t raw, uint8_t len, uint64_t& fam, bool& alt, int& a, int& b, int64_t& off) noexcept
{
    const auto b0 = raw & 0xff, b1 = (raw >> 8) & 0xff;
    if (len == 4 && (b1 == 0xe8 || b1 == 0xe9 || b1 == 0xec || b1 == 0xed || b1 == 0xee) && (b0 & 0x70) == 0)
    {
        const auto f = (int64_t) (((raw >> 16) & 0xff) | (((raw >> 24) & 1) << 8));
        off = 2 * ((f & 0x100) != 0 ? f - 0x200 : f);
        fam = (b1 & 7) | (((raw >> 27) & 1) << 3);
        alt = (b0 & 0x80) != 0;
        a = (int) ((raw >> 28) & 0xf);
        b = (int) (raw & 0xf);
        return true;
    }
    if (len == 6 && b1 == 0xff && (b0 >> 4) == 4)
    {
        fam = ((b0 >> 1) & 7) | (((raw >> 23) & 1) << 3);
        alt = (b0 & 1) != 0;
        a = (int) ((raw >> 28) & 0xf);
        b = (int) ((raw >> 24) & 0xf);
        off = 2 * (int64_t) (int16_t) (uint16_t) (raw >> 32);
        return true;
    }
    return false;
}

// Acceso de 64 bits a un par de registros rH_rL = d[...] / d[...] = rH_rL (el bajo en la dirección menor).
//   5x ec: par = bits(29,31), store = bit16, base = bits(20,23),
//          off = 4·sext9(bits(18,19) | bits(24,27) << 2 | bit0 << 6 | bit1 << 7 | bit2 << 8); el modo:
//          50..57, bit17 a 0 d[R+#], a 1 d[++R=#]; 58..5f, bit17 a 0 d[R++=#]; a 1: índice bits(24,27), bits(1,2)
//          el modo (58 d[R+R], 5c d[++R=R], 5e d[R++=R]).
//   d0 e9: relativo a sp, off = bits(17,27) << 1.
struct PairMem { int pair; bool store; int base; int32_t off; int index; bool pre, post; };  // base/index -1 = ninguno

PairMem decodePairMem (uint64_t raw) noexcept
{
    const auto pair = (int) ((raw >> 29) & 7);
    const bool store = ((raw >> 16) & 1) != 0;
    if (((raw >> 8) & 0xff) != 0xec)
        return { pair, store, -1, (int32_t) (((raw >> 17) & 0x7ff) << 1), -1, false, false };
    const auto base = (int) ((raw >> 20) & 0xf);
    const auto f = (int32_t) (((raw >> 18) & 3) | (((raw >> 24) & 0xf) << 2) | ((raw & 1) << 6) | (((raw >> 1) & 1) << 7)
                              | (((raw >> 2) & 1) << 8));
    const auto off = 4 * ((f & 0x100) != 0 ? f - 0x200 : f);
    const bool bit17 = ((raw >> 17) & 1) != 0;
    if ((raw & 8) == 0) return { pair, store, base, off, -1, bit17, false };
    if (! bit17) return { pair, store, base, off, -1, false, true };
    return { pair, store, base, 0, (int) ((raw >> 24) & 0xf), (raw & 6) == 4, (raw & 6) == 6 };
}

// ¿Un salto a pc desde dentro de una parte then que empieza en ts salió de la construcción hacia atrás? No una
// llamada (vuelve a la construcción): una llamada pone rets en su propio siguiente pc, y nada más lo hace.
bool predLeftBack (uint32_t pc, uint32_t ts, uint32_t nextPc, uint32_t rets) noexcept { return pc < ts && rets != nextPc; }

struct IfBlock { uint64_t fam; bool alt; int reg; Rhs rhs; uint32_t thenUnits, elseUnits; };

// Bloque predicado if[s] (rA <op> x) { (4 bytes, byte1 e8/e9/ea/ec/ed/ee): rA = bits(0,3); nibble alto h de byte0:
// h & 3 = 1 registro (rB = bits(24,27)), 2 inmediato compuesto, 3 sext12(bits(16,27)); bit7 invierte (familia ea de
// prueba de bits: h = 2 == 0, h = 3 != 0, forma registro bit 23 = != 0). Tamaños en bits(28,31): then = bits(30,31) + 1
// instrucciones, else = bits(28,29) (2057 bloques del corpus según fm1-emu).
bool decodeIfBlock (uint64_t raw, IfBlock& out) noexcept
{
    const auto b0 = raw & 0xff, b1 = (raw >> 8) & 0xff;
    if (! (b1 == 0xe8 || b1 == 0xe9 || b1 == 0xea || b1 == 0xec || b1 == 0xed || b1 == 0xee))
        return false;
    const auto h = b0 >> 4;
    auto fam = b1 & 7;
    Rhs rhs;
    bool alt;
    const auto comp = [raw] { return composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff)); };
    if (fam == 2 && (h & 7) == 1)                      { rhs = { Fm1Pre::RhsReg, (uint32_t) ((raw >> 24) & 0xf) }; alt = ((raw >> 23) & 1) != 0; }
    else if (fam == 2 && ((h & 7) == 2 || (h & 7) == 3)) { rhs = { Fm1Pre::RhsImm, comp() }; alt = (h & 1) != 0; }
    else if ((h & 7) == 1)                             { rhs = { Fm1Pre::RhsReg, (uint32_t) ((raw >> 24) & 0xf) }; alt = (h & 8) != 0; }
    else if ((h & 7) == 2)                             { rhs = { Fm1Pre::RhsImm, comp() }; alt = (h & 8) != 0; }
    else if ((h & 7) == 3)
    {
        // sext12, salvo las familias sin signo (e9 >=, ec >), que extienden con ceros
        auto x = (uint32_t) ((raw >> 16) & 0xfff);
        if ((x & 0x800) != 0 && ! (fam == 1 || fam == 4)) x |= ~0xfffu;
        rhs = { Fm1Pre::RhsImm, x };
        alt = (h & 8) != 0;
    }
    else return false;
    // bit 23 de la forma registro (no en la familia de prueba de bits): la comparación en coma flotante
    if (fam != 2 && (h & 7) == 1 && ((raw >> 23) & 1) != 0)
        fam |= 8;
    out = { fam, alt, (int) (raw & 0xf), rhs, (uint32_t) ((raw >> 30) & 3) + 1, (uint32_t) ((raw >> 28) & 3) };
    return true;
}

// dc [++rB=rI] / de [rB++=rI] (byte1 ec palabra, ed media, ee byte): dato bits(28,31), base bits(20,23), índice
// bits(24,27); bits(16,19): bit16 store, bit17 carga con signo (ec: bit17 a 1 = esta forma por registro), en un store
// de media palabra bit17 = la mitad alta.
struct IdxInc { bool pre; uint8_t w; bool store, sign, high; int d, b, i; };

bool idxInc (uint64_t raw, IdxInc& out) noexcept
{
    bool pre;
    switch (raw & 0xff) { case 0xdc: pre = true; break; case 0xde: pre = false; break; default: return false; }
    uint8_t w;
    switch ((raw >> 8) & 0xff) { case 0xec: w = 4; break; case 0xed: w = 2; break; case 0xee: w = 1; break; default: return false; }
    const auto sub = (raw >> 16) & 0xf;
    const bool store = (sub & 1) != 0, bit17 = (sub & 2) != 0;
    if ((sub & 8) != 0 || (w == 4 && ! bit17) || (w == 1 && store && bit17))
        return false;
    out = { pre, w, store, ! store && w != 4 && bit17, store && w == 2 && bit17,
            (int) ((raw >> 28) & 0xf), (int) ((raw >> 20) & 0xf), (int) ((raw >> 24) & 0xf) };
    return true;
}

// d8|d9|dc|dd e9 OO RX: accesos de byte / media palabra relativos a sp, R = bits(28,31), off12 = X << 8 | OO:
//   dc rR = b[sp+off] (u), dd (s); d9 rR = h[sp+off] (s) (off impar no es instrucción);
//   d8 la media palabra en off & ~1, bit 0 = store h[sp+off] = rR, si no carga (u).
struct SpMem { uint8_t d; uint32_t off; uint8_t w; bool sign, store; };

bool spMemRaw (uint64_t raw, SpMem& out) noexcept
{
    if (((raw >> 8) & 0xff) != 0xe9)
        return false;
    const auto b2 = (raw >> 16) & 0xff, b3 = (raw >> 24) & 0xff;
    const auto d = (uint8_t) (b3 >> 4);
    const auto off = (uint32_t) (((b3 & 0xf) << 8) | b2);
    switch (raw & 0xff)
    {
        case 0xdc: out = { d, off, 1, false, false }; return true;
        case 0xdd: out = { d, off, 1, true, false }; return true;
        case 0xd9: if ((off & 1) != 0) return false; out = { d, off, 2, true, false }; return true;
        case 0xd8: out = { d, off & ~1u, 2, false, (off & 1) != 0 }; return true;
        default:   return false;
    }
}

// Rutas 18 y 19, accesos de 4 bytes con incremento: dato bits(28,31), base bits(20,23), f = bits(16,19) | bits(24,27) << 4;
// el ancho por byte1 (ec palabra, ed media, ee byte). Detalle de campos: decode_inc_mem de fm1-core.
struct IncMem { int d, b; uint8_t w; bool store, sign; int32_t inc; bool pre, post; };

IncMem decodeIncMem (uint8_t route, uint64_t raw) noexcept
{
    const uint8_t w = ((raw >> 8) & 0xff) == 0xec ? 4 : ((raw >> 8) & 0xff) == 0xed ? 2 : 1;
    const auto d = (int) ((raw >> 28) & 0xf), b = (int) ((raw >> 20) & 0xf);
    const auto f = (uint32_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 0xf) << 4));
    bool store, sign;
    int32_t inc;
    if (w == 1)
    {
        inc = (raw & 1) != 0 ? (int32_t) f - 256 : (int32_t) f;
        store = ((raw >> 1) & 1) != 0;
        sign = ((raw >> 2) & 1) != 0;
    }
    else if (w == 4 && route == 18)
    {
        const auto o = (int32_t) (((raw >> 18) & 3) | (((raw >> 24) & 0xf) << 2) | ((raw & 1) << 6) | (((raw >> 1) & 1) << 7)
                                  | (((raw >> 2) & 1) << 8));
        store = ((raw >> 16) & 1) != 0;
        inc = 4 * ((o & 0x100) != 0 ? o - 0x200 : o);
        sign = false;
    }
    else if (w == 4)
    {
        const auto x = (f & ~1u) | ((uint32_t) (raw & 7) << 8);
        inc = (x & 0x400) != 0 ? (int32_t) x - 0x800 : (int32_t) x;
        store = ((raw >> 16) & 1) != 0;
        sign = false;
    }
    else
    {
        const auto x = (f & ~1u) | ((uint32_t) (raw & 1) << 8) | ((uint32_t) ((raw >> 1) & 1) << 9);
        inc = (x & 0x200) != 0 ? (int32_t) x - 0x400 : (int32_t) x;
        store = ((raw >> 16) & 1) != 0;
        sign = ((raw >> 2) & 1) != 0;
    }
    const bool wordOff = route == 18 && w == 4 && ((raw >> 17) & 1) == 0;
    return { d, b, w, store, sign, inc, route == 18 && ! wordOff, route == 19 };
}

// 5x ed: medias palabras; dato bits(28,31), base bits(20,23), bit16 store, bit 2 de byte0 con signo (carga) / la mitad
// alta (store), bit 3 preincremento; off = sext10(byte0 & 3 << 8 | bits(24,27) << 4 | bits(17,19) << 1) en bytes
struct HalfMem { int d, b; bool store, flag, pre; int32_t off; };

bool halfMem (uint64_t raw, HalfMem& out) noexcept
{
    if (((raw >> 8) & 0xff) != 0xed || (raw & 0xf0) != 0x50)
        return false;
    const auto b0 = raw & 0xff, b2 = (raw >> 16) & 0xff, b3 = (raw >> 24) & 0xff;
    const auto x = (int32_t) (((b0 & 3) << 8) | ((b3 & 15) << 4) | (b2 & 14));
    out = { (int) (b3 >> 4), (int) (b2 >> 4), (b2 & 1) != 0, (b0 & 4) != 0, (b0 & 8) != 0, (x & 512) != 0 ? x - 1024 : x };
    return true;
}

// 78..7b e0 0S DS: rD = sat16(rS), S 1 con signo, 0 sin signo
bool sat16Raw (uint64_t raw, uint8_t& d, uint8_t& s, bool& sign) noexcept
{
    const auto b1 = (raw >> 8) & 0xff;
    if (! (b1 == 0xe0 || b1 == 0xf0) || (raw & 0xfc) != 0x78 || ((raw >> 16) & 0xfe) != 0)
        return false;
    d = (uint8_t) ((raw >> 28) & 0xf);
    s = (uint8_t) ((raw >> 24) & 0xf);
    sign = ((raw >> 16) & 1) != 0;
    return true;
}

// Formas DSP de los builtins del compilador (ruta 41); d = bits(28,31)
enum class Dsp { None, QaslImm, QaslReg, Cls, MinMax, BrevAdd };

Dsp dspRaw (uint64_t raw) noexcept
{
    const auto b1r = (raw >> 8) & 0xff;
    const bool pair = b1r == 0xf0 || b1r == 0xf1 || b1r == 0xf4;
    const auto b1 = pair ? (b1r ^ 0x10) : b1r;
    const auto b0 = raw & 0xff;
    if (b0 == 0xc0 && b1 == 0xe1 && ((raw >> 25) & 7) == 2) return Dsp::QaslImm;
    if (b0 == 0xc8 && b1 == 0xe1 && ((raw >> 16) & 0xf) == 1) return Dsp::QaslReg;
    if (b0 == 0x80 && b1 == 0xe1 && ((raw >> 16) & 0xff) == 1) return Dsp::Cls;
    if (b0 == 0xb0 && b1 == 0xe0 && ((raw >> 16) & 0xff) == 0) return Dsp::BrevAdd;
    if ((b0 == 0x34 || b0 == 0x35) && b1 == 0xe4 && ((raw >> 17) & 7) == 0) return Dsp::MinMax;
    return Dsp::None;
}

// Movimientos de bloque con base registro: "[R+] = {..}" / "{..} = [R+]" y las formas R++, -R, --R.
// (store, actualiza la base, hacia abajo)
bool blockForm (sv s, bool& store, bool& wb, bool& down) noexcept
{
    sv m, a, b;
    if (s.starts_with ('['))
    {
        if (! split2 (s.substr (1), "] = {", a, b)) return false;
        store = true;
        m = a;
    }
    else if (s.starts_with ('{'))
    {
        if (! split2 (s, "} = [", a, b)) return false;
        if (! stripSuffix (b, "]")) return false;
        store = false;
        m = b;
    }
    else return false;
    if (m == "R+")  { wb = false; down = false; return true; }
    if (m == "R++") { wb = true;  down = false; return true; }
    if (m == "-R")  { wb = false; down = true;  return true; }
    if (m == "--R") { wb = true;  down = true;  return true; }
    return false;
}

// ---- entradas sin tabla (las de decode_any) --------------------------------------------------------------------
#define FM1_RAW(id, nm, syn, can, ln) \
    const Fm1IsaEntry id { nm, syn, can, ln, 0u, 0ull, 0ull, nullptr, 0, nullptr, 0, nullptr, 0 };

const Fm1SlotSpec kSregSlots[] = { { 0, 1, { { 28, 31 } }, 0, 0, 0, 0 } };
const Fm1SlotSpec kCarrySlots[] = {
    { 0, 1, { { 28, 31 } }, 0, 0, 0, 0 },
    { 0, 1, { { 20, 23 } }, 0, 0, 0, 0 },
    { 0, 1, { { 24, 27 } }, 0, 0, 0, 0 },
};

FM1_RAW (kPairOpRaw, "pair_op_raw", "r1_r0 pair op (raw)", "r1_r0 pair op (raw)", 4)
FM1_RAW (kPairOpPairRaw, "pair_op_raw", "r1_r0 pair op (raw)  #", "r1_r0 pair op (raw)", 4)
FM1_RAW (kDspCraw, "dsp_craw", "R = dsp(R, R) (raw)", "R = dsp(R, R) (raw)", 4)
FM1_RAW (kDspPairCraw, "dsp_craw", "R = dsp(R, R) (raw)  #", "R = dsp(R, R) (raw)", 4)
FM1_RAW (kSsatCraw, "ssat_craw", "R = R +|- R (ssat)", "R = R +|- R (ssat)", 4)
FM1_RAW (kSsatPairCraw, "ssat_craw", "R = R +|- R (ssat)  #", "R = R +|- R (ssat)", 4)
FM1_RAW (kRotCraw, "rot_craw", "R = R <> #i", "R = R <> #i", 4)
FM1_RAW (kRotPairCraw, "rot_pair_craw", "R = R <> #i  #", "R = R <> #i", 4)
FM1_RAW (kSat16Craw, "sat16_craw", "R = sat16(R) (raw)", "R = sat16(R) (raw)", 4)
FM1_RAW (kSat16PairCraw, "sat16_craw", "R = sat16(R) (raw)  #", "R = sat16(R) (raw)", 4)
FM1_RAW (kByteSetPairCraw, "byte_set_craw", "R.b# = #i (raw)  #", "R.b# = #i (raw)", 4)
FM1_RAW (kByteSetCraw, "byte_set_craw", "R.b# = #i (raw)", "R.b# = #i (raw)", 4)
FM1_RAW (kPairSpCraw, "pair_sp_craw", "d[sp+#i] = R_R (raw)", "d[sp+#i] = R_R (raw)", 4)
FM1_RAW (kRev8Craw, "rev8_craw", "R = rev8(R)", "R = rev8(R)", 4)
FM1_RAW (kRev8PairCraw, "rev8_craw", "R = rev8(R)  #", "R = rev8(R)", 4)
FM1_RAW (kRev16Craw, "rev8_craw", "R = rev16(R)", "R = rev16(R)", 4)
FM1_RAW (kRev16PairCraw, "rev8_craw", "R = rev16(R)  #", "R = rev16(R)", 4)
FM1_RAW (kPopcntCraw, "rev8_craw", "R = popcnt(R)", "R = popcnt(R)", 4)
FM1_RAW (kPopcntPairCraw, "rev8_craw", "R = popcnt(R)  #", "R = popcnt(R)", 4)
FM1_RAW (kCmpRrBranch6Craw, "if_r_op_r_goto_i_craw", "if (R op R) goto #i (raw)", "if (R op R) goto #i (raw)", 6)
FM1_RAW (kIdxIncCraw, "idx_inc_craw", "[R++=R] = R (raw)", "[R++=R] = R (raw)", 4)
FM1_RAW (kBitTestEqCraw, "if_bit_test_craw", "if ((R & #h) == 0) goto #i", "if ((R & #h) == 0) goto #i", 6)
FM1_RAW (kBitTestNeCraw, "if_bit_test_craw", "if ((R & #h) != 0) goto #i", "if ((R & #h) != 0) goto #i", 6)
FM1_RAW (kIfBlockCraw, "if_block_craw", "if (R op x) { (raw)", "if (R op x) { (raw)", 4)
FM1_RAW (kAlu4Craw, "alu4_craw", "R op= (alu4 raw)", "R op= (alu4 raw)", 4)
FM1_RAW (kPostIncCraw, "post_inc_craw", "[R++=#i] = R (raw)", "[R++=#i] = R (raw)", 4)
FM1_RAW (kWordMemCraw, "word_mem_craw", "[R+#i] = R (word raw)", "[R+#i] = R (word raw)", 4)
FM1_RAW (kRetsPushMaskCraw, "sp_mov_rets_mask_craw", "[--sp] = {rets, R*4}", "[--sp] = {rets, R*4}", 4)
FM1_RAW (kPcPopMaskCraw, "pc_mask_mov_sp_craw", "{pc, R*4} = [sp++]", "{pc, R*4} = [sp++]", 4)
FM1_RAW (kFpuMacCraw, "fpu_mac_craw", "R += R * R (f)", "R += R * R (f)", 4)
FM1_RAW (kFpuMacPairCraw, "fpu_mac_craw", "R += R * R (f) #", "R += R * R (f)", 4)
FM1_RAW (kHalfMemCraw, "half_mem_craw", "h[R+#i] (raw)", "h[R+#i] (raw)", 4)
FM1_RAW (kSpLoadCraw, "sp_load_craw", "R = b|h[sp+#i] (raw)", "R = b|h[sp+#i] (raw)", 4)
FM1_RAW (kMov2Craw, "mov2_craw", "R_R = R_R (raw)", "R_R = R_R (raw)", 2)
FM1_RAW (kMov2PairCraw, "mov2_craw", "R_R = R_R  #", "R_R = R_R", 2)
FM1_RAW (kClzCraw, "clz_pair_craw", "R = clz(R) (raw)", "R = clz(R) (raw)", 4)
FM1_RAW (kClzPairCraw, "clz_pair_craw", "R = clz(R)  #", "R = clz(R)", 4)
FM1_RAW (kSpWordCraw, "sp_word_craw", "R = [sp+#i] (raw)", "R = [sp+#i] (raw)", 4)
FM1_RAW (kRetsPopMaskCraw, "rets_mask_mov_sp_craw", "{rets, R*4} = [sp++]", "{rets, R*4} = [sp++]", 4)
#undef FM1_RAW

#define FM1_SLOTTED(nm, syn, can, slots) \
    { nm, syn, can, 4, 0u, 0ull, 0ull, nullptr, 0, nullptr, 0, slots, (uint8_t) (sizeof (slots) / sizeof (slots[0])) }

const Fm1IsaEntry kAdcCraw = FM1_SLOTTED ("adc_craw", "R = R + R + c", "R = R + R + c", kCarrySlots);
const Fm1IsaEntry kAdcPairCraw = FM1_SLOTTED ("adc_pair_craw", "R = R + R + c #", "R = R + R + c", kCarrySlots);
const Fm1IsaEntry kSbcCraw = FM1_SLOTTED ("sbc_craw", "R = R - R - !c", "R = R - R - !c", kCarrySlots);
const Fm1IsaEntry kSbcPairCraw = FM1_SLOTTED ("sbc_pair_craw", "R = R - R - !c #", "R = R - R - !c", kCarrySlots);

// 64 e0 00 XY rX = Y y 64 e0 80 XY Y = rX, Y registro especial: 0 reti, 1 rete, 3 rets, 5 psr, 6 cnum, b icfg, c usp,
// d ssp, e sp (cnum no se escribe nunca)
#define FM1_SREG(syn, can) FM1_SLOTTED ("sreg_mov_craw", syn, can, kSregSlots)
const Fm1IsaEntry kSregRead[9] = {
    FM1_SREG ("R = reti", "R = reti"), FM1_SREG ("R = rete", "R = rete"), FM1_SREG ("R = rets", "R = rets"),
    FM1_SREG ("R = psr", "R = psr"), FM1_SREG ("R = cnum", "R = cnum"), FM1_SREG ("R = icfg", "R = icfg"),
    FM1_SREG ("R = usp", "R = usp"), FM1_SREG ("R = ssp", "R = ssp"), FM1_SREG ("R = sp", "R = sp") };
const Fm1IsaEntry kSregWrite[9] = {
    FM1_SREG ("reti = R", "reti = R"), FM1_SREG ("rete = R", "rete = R"), FM1_SREG ("rets = R", "rets = R"),
    FM1_SREG ("psr = R", "psr = R"), FM1_SREG ("cnum = R", "cnum = R"), FM1_SREG ("icfg = R", "icfg = R"),
    FM1_SREG ("usp = R", "usp = R"), FM1_SREG ("ssp = R", "ssp = R"), FM1_SREG ("sp = R", "sp = R") };
const Fm1IsaEntry kSregReadPair[9] = {
    FM1_SREG ("R = reti  #", "R = reti"), FM1_SREG ("R = rete  #", "R = rete"), FM1_SREG ("R = rets  #", "R = rets"),
    FM1_SREG ("R = psr  #", "R = psr"), FM1_SREG ("R = cnum  #", "R = cnum"), FM1_SREG ("R = icfg  #", "R = icfg"),
    FM1_SREG ("R = usp  #", "R = usp"), FM1_SREG ("R = ssp  #", "R = ssp"), FM1_SREG ("R = sp  #", "R = sp") };
const Fm1IsaEntry kSregWritePair[9] = {
    FM1_SREG ("reti = R  #", "reti = R"), FM1_SREG ("rete = R  #", "rete = R"), FM1_SREG ("rets = R  #", "rets = R"),
    FM1_SREG ("psr = R  #", "psr = R"), FM1_SREG ("cnum = R  #", "cnum = R"), FM1_SREG ("icfg = R  #", "icfg = R"),
    FM1_SREG ("usp = R  #", "usp = R"), FM1_SREG ("ssp = R  #", "ssp = R"), FM1_SREG ("sp = R  #", "sp = R") };
#undef FM1_SREG
#undef FM1_SLOTTED

const Fm1IsaEntry* sregMoveRaw (uint64_t win) noexcept
{
    bool pair;
    switch (win & 0xffff) { case 0xe064: pair = false; break; case 0xf064: pair = true; break; default: return nullptr; }
    bool write;
    switch ((win >> 16) & 0xff) { case 0x00: write = false; break; case 0x80: write = true; break; default: return nullptr; }
    int i;
    switch ((win >> 24) & 0xf)
    {
        case 0: i = 0; break;
        case 1: i = 1; break;
        case 3: i = 2; break;
        case 5: i = 3; break;
        case 6: if (write) return nullptr; i = 4; break;
        case 0xb: i = 5; break;
        case 0xc: i = 6; break;
        case 0xd: i = 7; break;
        case 0xe: i = 8; break;
        default: return nullptr;
    }
    return write ? (pair ? &kSregWritePair[i] : &kSregWrite[i]) : (pair ? &kSregReadPair[i] : &kSregRead[i]);
}

// b8 e0 / b8 f0 con bits(16,19) = 0: rD = rA + rB + c; 2: rD = rA - rB - !c (rD bits(28,31), rA bits(20,23),
// rB bits(24,27)); las clases de la tabla solo encajaban con los registros del corpus
const Fm1IsaEntry* carryOpRaw (uint64_t win) noexcept
{
    if ((win & 0xff) != 0xb8) return nullptr;
    bool pair;
    switch ((win >> 8) & 0xff) { case 0xe0: pair = false; break; case 0xf0: pair = true; break; default: return nullptr; }
    switch ((win >> 16) & 0xf)
    {
        case 0:  return pair ? &kAdcPairCraw : &kAdcCraw;
        case 2:  return pair ? &kSbcPairCraw : &kSbcCraw;
        default: return nullptr;
    }
}

// Las formas DSP cuyos formatos fijó el ensamblador del fabricante para todo registro: antes que la tabla
const Fm1IsaEntry* preTableRaw (uint64_t raw) noexcept
{
    const auto b1r = (raw >> 8) & 0xff;
    const bool head = b1r == 0xf0 || b1r == 0xf1 || b1r == 0xf4;
    const auto b1 = head ? (b1r ^ 0x10) : b1r;
    const auto pick = [head] (const Fm1IsaEntry& plain, const Fm1IsaEntry& pair) { return head ? &pair : &plain; };
    const auto b0 = raw & 0xff;
    if (b0 == 0x39 && b1 == 0xe4) return pick (kSsatCraw, kSsatPairCraw);
    if (b0 == 0xde && b1 == 0xe1 && (raw & 0x04100000) == 0) return pick (kPairOpRaw, kPairOpPairRaw);
    if (b0 == 0xdf && b1 == 0xe1 && (raw & 0x001e0000) == 0) return pick (kPairOpRaw, kPairOpPairRaw);
    if (b0 == 0xd4 && b1 == 0xe1 && (raw & 0x1cf00000) == 0) return pick (kPairOpRaw, kPairOpPairRaw);
    if (b0 == 0xdc && b1 == 0xe1 && (raw & 0x10ff0000) == 0) return pick (kPairOpRaw, kPairOpPairRaw);
    if (b0 == 0x20 && b1 == 0xe0 && ((raw >> 24) & 3) == 0) return pick (kByteSetCraw, kByteSetPairCraw);
    if (b0 == 0x70 && b1 == 0xe0 && ((raw >> 16) & 0xff) == 0x80) return pick (kRev8Craw, kRev8PairCraw);
    if (b0 >= 0x78 && b0 <= 0x7b && b1 == 0xe0 && ((raw >> 16) & 0xfe) == 0) return pick (kSat16Craw, kSat16PairCraw);
    if (dspRaw (raw) != Dsp::None) return pick (kDspCraw, kDspPairCraw);
    return nullptr;
}
} // namespace

// ---- decode_any ------------------------------------------------------------------------------------------------------
static const Fm1IsaEntry* decodeAnyUncached (uint64_t win, uint64_t& raw) noexcept
{
    const auto w32 = win & 0xffffffffull;
    raw = w32;
    SpMem spm;
    if (auto* e = carryOpRaw (win)) return e;
    if (spMemRaw (win, spm)) return &kSpLoadCraw;
    if (auto* e = sregMoveRaw (win)) return e;
    if (auto* e = preTableRaw (w32)) return e;
    if (auto* e = decodeWin (win)) { raw = win; return e; }

    const auto b0 = win & 0xff, b1 = (win >> 8) & 0xff, lo16 = win & 0xffff, lo24 = win & 0xffffff;
    if ((b1 == 0xe1 || b1 == 0xf1) && (b0 == 0xd0 || b0 == 0xd8 || b0 == 0xf8 || b0 == 0xfc || b0 == 0xfe || b0 == 0xf6))
    {
        raw = win;  // 64 bits de pares que el corpus nunca mostró (p. ej. r3_r2 >>>= 39)
        return b1 == 0xf1 ? &kPairOpPairRaw : &kPairOpRaw;
    }
    if (lo16 == 0xe8d9) return &kRetsPushMaskCraw;
    if (lo16 == 0xe8d1) return &kRetsPopMaskCraw;
    if (lo16 == 0xe8d5) return &kPcPopMaskCraw;
    if (lo16 == 0xe9d4) return &kSpWordCraw;
    HalfMem hm;
    if (halfMem (w32, hm)) return &kHalfMemCraw;
    if (lo24 == 0x00e180) return &kClzCraw;
    if (lo24 == 0x00f180) return &kClzPairCraw;
    if ((b1 == 0x15 || b1 == 0xd5) && (win & 0x11) == 0) return (win & 0x8000) != 0 ? &kMov2PairCraw : &kMov2Craw;
    if ((lo16 == 0xe53f || lo16 == 0xf53f) && (((win >> 16) & 0xf) == 7 || ((win >> 16) & 0xf) == 8))
        return lo16 == 0xf53f ? &kFpuMacPairCraw : &kFpuMacCraw;
    Alu4 a4;
    if (decodeAlu4 (w32, a4)) return &kAlu4Craw;
    if (b0 >= 0xd0 && b0 <= 0xd7 && b1 == 0xec) return &kWordMemCraw;
    if ((b1 == 0xed && b0 >= 0xd0 && b0 <= 0xd7) || (b1 == 0xee && b0 >= 0xd0 && b0 <= 0xd5)
        || (b1 == 0xec && b0 >= 0xd8 && b0 <= 0xdf && ((win >> 17) & 1) == 0))
        return &kPostIncCraw;
    if (auto* e = sregMoveRaw (win)) return e;
    if ((win & 0xfe) == 0x60 && b1 == 0xff)
    {
        raw = win & 0xffffffffffffull;
        return (win & 1) == 0 ? &kBitTestEqCraw : &kBitTestNeCraw;
    }
    IfBlock ib;
    if (decodeIfBlock (w32, ib) && (b1 != 0xea || (win & 0x80) == 0)) return &kIfBlockCraw;
    if (lo16 == 0xe9d0) return &kPairSpCraw;
    if (lo24 == 0x00e070) return &kRev8Craw;
    if (lo24 == 0x00f070) return &kRev8PairCraw;
    if (lo24 == 0x40e070) return &kRev16Craw;
    if (lo24 == 0x40f070) return &kRev16PairCraw;
    if (lo24 == 0xc0e070) return &kPopcntCraw;
    if (lo24 == 0xc0f070) return &kPopcntPairCraw;
    IdxInc ii;
    if (idxInc (w32, ii)) return &kIdxIncCraw;
    if (b1 == 0xff && (b0 >> 4) == 4 && ((win >> 16) & 0xff) == 0)
    {
        raw = win & 0xffffffffffffull;
        return &kCmpRrBranch6Craw;
    }
    if ((lo16 == 0xe1c4 || lo16 == 0xf1c4) && (win & 0x0e000000) == 0)
        return lo16 == 0xf1c4 ? &kRotPairCraw : &kRotCraw;
    return nullptr;
}

// decode_any con memoria: es una función pura de la ventana, así que guardar el resultado por ventana da lo mismo. La tabla
// se recorre entera en cada fallo (2916 clases), y blockEnd vuelve a decodificar el cuerpo de cada if {} predicado cada vez
// que se ejecuta: sin esta memoria era el 42 % del tiempo del emulador (medido con KoniFm1Run --hostprofile). Mapeo directo de
// 2^12 ventanas por hilo (96 KiB); una colisión solo vuelve a decodificar.
const Fm1IsaEntry* decodeAny (uint64_t win, uint64_t& raw) noexcept
{
    struct Memo { uint64_t win; const Fm1IsaEntry* e; uint64_t raw; };
    constexpr unsigned kBits = 12;
    thread_local Memo memo[1u << kBits] {};
    auto& m = memo[(win * 0x9e3779b97f4a7c15ull) >> (64 - kBits)];
    if (m.e != nullptr && m.win == win)
    {
        raw = m.raw;
        return m.e;
    }
    const auto* e = decodeAnyUncached (win, raw);
    if (e != nullptr)
        m = { win, e, raw };
    return e;
}

// ---- route_of ----------------------------------------------------------------------------------------------------------
static uint16_t routeOf (const Fm1IsaEntry& e, uint64_t raw, bool alu4, bool bittest) noexcept
{
    const sv name (e.name), syn (e.syntax);
    const auto len = e.len;
    const auto b1 = (raw >> 8) & 0xff;
    IdxInc ii;
    uint8_t d8, s8;
    bool sg;
    if (len == 4 && idxInc (raw, ii)) return 32;
    if (len == 4 && sat16Raw (raw, d8, s8, sg)) return 34;
    if (bittest) return 0;
    if (alu4) return 1;
    if (name == "nop" || name == "csync" || name == "sti_r" || name == "cli_r") return 2;
    if (name == "lockclr" || name == "lockset") return 3;
    if (name == "r_mov_i_l2") return 4;
    if (name == "sp_mov_i") return 5;
    if (name == "ssp_mov_i") return 6;
    if (name == "usp_mov_i") return 7;
    if (name == "r_mov_h") return 8;
    if (name == "r_i_or_r" || name == "r_i_and_r") return 9;
    if (name == "r_mov_r_lsl_i" || name == "r_mov_r_lsr_i" || name == "r_mov_r_asr_i") return 10;
    if (len == 4 && name.starts_with ("if_r_") && has (name, "_i_goto_i")
        && (b1 == 0xf8 || b1 == 0xf9 || b1 == 0xfc || b1 == 0xfd || b1 == 0xfe))
        return 11;
    if (len == 6 && name.starts_with ("if") && has (name, "_i_goto_i") && b1 == 0xff && (raw & 0xc0) == 0) return 12;
    {
        uint64_t fam; bool alt; int a, b; int64_t off;
        if (name.starts_with ("if") && has (name, "_r_goto_i") && decodeCmpRrBranch (raw, len, fam, alt, a, b, off)) return 13;
    }
    IfBlock ib;
    if (name.starts_with ("if") && ! has (name, "goto") && len == 4 && decodeIfBlock (raw, ib)) return 14;
    if (len == 2 && b1 == 0x17) return 15;
    if (len == 4 && has (syn, "d[") && ((raw & 0xfff0) == 0xec50 || (raw & 0xffff) == 0xe9d0)) return 16;
    if (len == 4 && (raw & 0xf8) == 0x50 && (b1 == 0xec || b1 == 0xed || b1 == 0xee) && has (syn, "[R+") && ! has (syn, "[R+R"))
        return 17;
    // accesos de palabra con desplazamiento negativo (d4..d7 ec)
    if (len == 4 && (raw & 0xfc) == 0xd4 && b1 == 0xec && has (syn, "[")) return 18;
    if (name == "word_mem_craw") return 18;
    if (len == 4 && (has (syn, "[++R=#i]") || has (syn, "[++R=-#i]")) && (b1 == 0xec || b1 == 0xed || b1 == 0xee)
        && ((raw & 0xf8) == 0x58 || (raw & 0xff) == 0xd0))
        return 18;
    if (len == 4 && (raw & 0xf0) == 0xd0 && (b1 == 0xec || b1 == 0xed || b1 == 0xee) && has (syn, "++=")) return 19;
    if (len == 4 && (raw & 0xff) == 0xd8 && (b1 == 0xec || b1 == 0xed || b1 == 0xee)) return 20;
    {
        const auto b0 = raw & 0xff;
        if (len == 4 && (b1 == 0xe1 || b1 == 0xf1) && (b0 == 0xd0 || b0 == 0xd8 || b0 == 0xf8 || b0 == 0xfc || b0 == 0xfe || b0 == 0xf6)
            && syn.starts_with ('r') && has (syn, "_r"))
            return 21;
    }
    if (name == "pair_op_raw") return 21;
    // (como en fm1-core: la condición de f070 no exige longitud 4)
    if ((len == 4 && (raw & 0xffff) == 0xe070) || (raw & 0xffff) == 0xf070) return 22;
    if (name == "testset_b_r" || name == "testset_r") return 23;
    if (name == "ifeq_goto_i" || name == "ifne_goto_i") return 24;
    if (name == "if_ret_eq_i_goto_i" || name == "if_ret_ne_i_goto_i") return 25;
    if (name == "sp_mov_rets_r_1" || name == "sp_mov_rets_r_2" || name == "sp_mov_rets_r_3" || name == "sp_mov_rets_r_4"
        || name == "sp_mov_rets_r_6" || name == "sp_mov_rets_r_7" || name == "sp_mov_rets_mask_craw")
        return 26;
    if (name == "rets_r_1_mov_sp" || name == "rets_r_2_mov_sp" || name == "rets_r_3_mov_sp" || name == "rets_r_4_mov_sp"
        || name == "rets_r_6_mov_sp" || name == "rets_r_8_mov_sp" || name == "rets_mask_mov_sp_craw")
        return 27;
    if (name == "pc_r_1_mov_sp" || name == "pc_r_2_mov_sp" || name == "pc_r_3_mov_sp" || name == "pc_r_4_mov_sp"
        || name == "pc_r_mov_sp" || name == "pc_mask_mov_sp_craw")
        return 28;
    if (name == "sp_word_craw") return 33;
    if (name == "half_mem_craw") return 35;
    if (name == "clz_pair_craw") return 36;
    if (name == "sp_load_craw") return 37;
    if (name == "mov2_craw") return 38;
    if (name == "ssat_craw") return 39;
    if (name == "dsp_craw") return 41;
    if (name == "byte_set_craw") return 40;
    if (name == "rep_i_r" || name == "rep_i_i") return 29;
    if (name.starts_with ("fpu_")) return kRouteFpu;
    return kRouteSyntax;
}

static void computeFast (const Fm1IsaEntry& e, uint64_t raw, Fm1Pre& p) noexcept;

// Micro-op para las rutas crudas más ejecutadas (medido 2026-11-14 con --profile: 1, 11, 17, 4, 10 y 20 son el 34,7 % de
// las instrucciones de cpu0 en Felucca y el 25,1 % en la V15): los mismos campos que execRoute saca de raw en cada
// ejecución, resueltos una vez, y la misma semántica (las variantes que no encajan siguen por execRoute). La ruta de
// referencia (fastPath = false) sigue por execRoute: la prueba diferencial las compara
static void computeFastRaw (uint64_t raw, Fm1Pre& pre, uint8_t len) noexcept
{
    switch (pre.route)
    {
        case 1:  // ALU de 4 bytes: registro (las aritméticas con banderas, como aluF) o lectura-modificación-escritura
            if (pre.aluRhs.kind == Fm1Pre::RhsBit)
            {
                // R = R op (1 << R) (94 e1; op |, ^, & o &~, sin banderas): FastAluR con fidx = el operando es 1 << (rB & 31)
                // (medido: 19,5 M de 828 M instrucciones de HYP-1 en 4 s fuera del JIT por no tener micro-op)
                if (pre.aluDstMem || (pre.aluOp != Fm1Pre::Or && pre.aluOp != Fm1Pre::Xor && pre.aluOp != Fm1Pre::And
                                      && pre.aluOp != Fm1Pre::AndNot))
                    return;
                pre.fast = Fm1Pre::FastAluR;
                pre.fidx = true;
                pre.fd = pre.aluDst;
                pre.fa = pre.aluSrc;
                pre.fb = (uint8_t) (pre.aluRhs.v & 15);
                pre.fcond = (uint8_t) pre.aluOp;
                return;
            }
            if (! pre.aluDstMem)
            {
                pre.fast = pre.aluRhs.kind == Fm1Pre::RhsReg ? Fm1Pre::FastAluR : Fm1Pre::FastAluI;
                pre.fd = pre.aluDst;
                pre.fa = pre.aluSrc;
                pre.fb = (uint8_t) (pre.aluRhs.v & 15);
                pre.fimm = pre.aluRhs.v;
                pre.fcond = (uint8_t) pre.aluOp;
                return;
            }
            {
                uint8_t op;
                switch (pre.aluOp)
                {
                    case Fm1Pre::Or:  op = Fm1Pre::OpOr; break;
                    case Fm1Pre::And: op = Fm1Pre::OpAnd; break;
                    case Fm1Pre::Xor: op = Fm1Pre::OpXor; break;
                    case Fm1Pre::Add: op = Fm1Pre::OpAdd; break;
                    case Fm1Pre::Sub: op = Fm1Pre::OpSub; break;
                    // (medido con 12 notas: GHOULBOX, Melodee, AMB-1 y Mutable Dreams cortaban un bloque ~0,6 M veces en 4 s
                    // por un "[R+#i] &= #h" o "<<= #i" sin micro-op). a & ~b con b inmediato = a & (~b)
                    case Fm1Pre::AndNot:
                        if (pre.aluRhs.kind != Fm1Pre::RhsImm) return;
                        op = Fm1Pre::OpAnd;
                        break;
                    case Fm1Pre::Shl: case Fm1Pre::Shr: case Fm1Pre::Sar:
                        if (pre.aluRhs.kind != Fm1Pre::RhsImm) return;
                        op = pre.aluOp == Fm1Pre::Shl ? Fm1Pre::OpShl : pre.aluOp == Fm1Pre::Shr ? Fm1Pre::OpShr : Fm1Pre::OpSar;
                        break;
                    default: return;
                }
                pre.fast = Fm1Pre::FastStX;
                pre.fmode = Fm1Pre::MemRImm;
                pre.fa = pre.aluSrc;
                pre.fimm = (uint32_t) pre.aluMemOff;
                pre.fw = 4;
                pre.fcond = op;
                if (pre.aluRhs.kind == Fm1Pre::RhsReg)
                {
                    pre.fsrc = Fm1Pre::SrcReg;
                    pre.fd = (uint8_t) (pre.aluRhs.v & 15);
                }
                else
                {
                    pre.fsrc = Fm1Pre::SrcImm;
                    pre.foff = (int64_t) (pre.aluOp == Fm1Pre::AndNot ? ~pre.aluRhs.v : pre.aluRhs.v);
                }
            }
            return;
        case 0:  // salto por prueba de bit (decode_bittest)
            pre.fast = Fm1Pre::FastBitBr;
            pre.fa = pre.btReg;
            pre.fmode = (uint8_t) pre.btMask.kind;
            pre.fb = (uint8_t) (pre.btMask.v & 15);
            pre.fimm = pre.btMask.v;
            pre.fcond = pre.btNe ? 1 : 0;
            pre.foff = pre.btOff;
            return;
        case 12:  // if (R op #i) goto de 6 bytes
        {
            const auto b0 = raw & 0xff;
            const auto fam = (b0 >> 1) & 7;
            uint32_t imm;
            if ((b0 & 0x20) != 0)
                imm = composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff));
            else
            {
                imm = (uint32_t) ((raw >> 16) & 0xfff);
                if ((imm & 0x800) != 0 && ! (fam == 1 || fam == 4)) imm |= ~0xfffu;
            }
            pre.fast = Fm1Pre::FastBrI;
            pre.fa = (uint8_t) ((raw >> 28) & 0xf);
            pre.fimm = imm;
            pre.fcond = (uint8_t) condOfFam (fam, (b0 & 1) != 0);
            pre.foff = 2 * (int64_t) (int16_t) (uint16_t) (raw >> 32);
            return;
        }
        case 13:  // if (R op R) goto (decodificada en computePre)
            pre.fast = Fm1Pre::FastBrR;
            pre.fa = pre.cbA;
            pre.fb = pre.cbB;
            pre.fcond = (uint8_t) condOfFam (pre.cbFam, pre.cbAlt);
            pre.foff = pre.cbOff;
            return;
        case 26:  // [--sp] = {rets, ...}
        case 28:  // {pc, ...} = [sp++]
        {
            uint32_t mask = 0;
            if (len == 4)  // (d9 / d5 e8 <máscara>; la de 2 bytes, un rango)
                mask = (uint32_t) ((raw >> 16) & 0xffff);
            else
            {
                const auto n = (int) (raw & 0xf);
                for (int i = std::min (n, 4); i <= std::max (n, 3); ++i)
                    mask |= 1u << i;
            }
            pre.fast = pre.route == 26 ? Fm1Pre::FastPushRets : Fm1Pre::FastPopRetPc;
            pre.fimm = mask;
            return;
        }
        case 2:  // nop / csync / sti R / cli R
            pre.fast = Fm1Pre::FastNop;
            return;
        case 37:  // R = b|h[sp+#i] (raw): la carga, FastLd sobre sp (ldW, como execRaw); el store (write16), por execRaw
        {
            SpMem m {};
            if (spMemRaw (raw, m) && ! m.store)
            {
                pre.fast = Fm1Pre::FastLd;
                pre.fd = m.d;
                pre.fimm = m.off;
                pre.fw = m.w;
                pre.fsign = m.sign;
                pre.fsp = true;
                pre.fidx = false;
            }
            else
                pre.fast = Fm1Pre::FastExecRaw;
            return;
        }
        case 16: case 18: case 19: case 21: case 22: case 32: case 33: case 34: case 35: case 36: case 38: case 39:
        case 40: case 41:  // (las de execRoute que van a execRaw: datos, sin salto)
        case kRouteFpu:    // (la FPU: sin ella, cada operación de coma flotante cortaba los bloques del JIT; DUB-1, HYP-1)
            pre.fast = Fm1Pre::FastExecRaw;
            return;
        case 8:  // R = #h (composedImm, como su caso en execRoute)
            pre.fast = Fm1Pre::FastMovI;
            pre.fd = (uint8_t) ((raw >> 28) & 0xf);
            pre.fimm = composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff));
            return;
        case 15:  // R = R.b0|.l (u|s) (xx 17): d = bits(0,2), s = bits(4,6), bit3 = con signo, bit7 = media palabra
        {
            const bool sign = (raw & 8) != 0, half = (raw & 0x80) != 0;
            pre.fast = Fm1Pre::FastPart;
            pre.fd = (uint8_t) (raw & 7);
            pre.fa = (uint8_t) ((raw >> 4) & 7);
            pre.fsh = (uint8_t) ((half ? 2 : 0) + (sign ? 1 : 0));  // FastPart: 0 b0 (u), 1 b0 (s), 2 l (u), 3 l (s)
            return;
        }
        case 4:  // R = #i de 2 bytes
            pre.fast = Fm1Pre::FastMovI;
            pre.fd = (uint8_t) ((raw & 7) | (((raw >> 7) & 1) << 3));
            pre.fimm = ((raw & 0xc0) == 0xc0 && ((raw >> 8) & 0xff) == 0x14)
                           ? 0u : (uint32_t) ((raw >> 8) & 0x1f) | ((uint32_t) ((raw >> 3) & 7) << 5);
            return;
        case 10:  // R = R << >> >>> #i de 2 bytes; cuenta 0 = 32
        {
            auto shc = (uint32_t) ((raw >> 8) & 0x1f);
            if (shc == 0) shc = 32;
            pre.fast = Fm1Pre::FastShift;
            pre.fd = (uint8_t) (raw & 7);
            pre.fa = (uint8_t) ((raw >> 4) & 7);
            pre.fimm = shc;
            pre.fidx = false;
            pre.fcond = pre.nameKind == 1 ? 1 : pre.nameKind == 2 ? 2 : 0;
            return;
        }
        case 11:  // if (R op #i) goto de 4 bytes
        {
            const auto fam = (raw >> 8) & 0xff;
            const bool alt = (raw & 0x80) != 0;
            const auto imm10 = (uint32_t) (((raw >> 25) & 0x7f) | (((raw >> 4) & 7) << 7));
            const auto immS = (imm10 & 0x200) != 0 ? (imm10 | ~0x3ffu) : imm10;
            const auto f = (int64_t) (((raw >> 16) & 0xff) | (((raw >> 24) & 1) << 8));
            Cond c;
            uint32_t imm = immS;
            if (fam == 0xf8) c = alt ? Cond::Ne : Cond::Eq;
            else if (fam == 0xf9) { c = alt ? Cond::LtU : Cond::GeU; imm = imm10; }
            else if (fam == 0xfc) { c = alt ? Cond::LeU : Cond::GtU; imm = imm10; }
            else if (fam == 0xfd) c = alt ? Cond::LtS : Cond::GeS;
            else if (fam == 0xfe && ! alt) c = Cond::GtS;
            else c = Cond::LeS;
            pre.fast = Fm1Pre::FastBrI;
            pre.fa = (uint8_t) (raw & 0xf);
            pre.fimm = imm;
            pre.fcond = (uint8_t) c;
            pre.foff = 2 * ((f & 0x100) != 0 ? f - 0x200 : f);  // desde pc + 4 (la instrucción mide 4)
            return;
        }
        case 17:  // R = [rB+#i] / [rB+#i] = R, palabra, media o byte
        {
            const uint8_t w = ((raw >> 8) & 0xff) == 0xec ? 4 : ((raw >> 8) & 0xff) == 0xed ? 2 : 1;
            const auto fv = (uint32_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 0xf) << 4));
            bool store, sign;
            int32_t off;
            if (w == 1)
            {
                off = (raw & 1) != 0 ? (int32_t) fv - 256 : (int32_t) fv;
                store = ((raw >> 1) & 1) != 0;
                sign = ((raw >> 2) & 1) != 0;
            }
            else
            {
                const auto x = (fv & ~1u) | ((uint32_t) (raw & 1) << 8) | ((uint32_t) ((raw >> 1) & 1) << 9);
                off = (x & 0x200) != 0 ? (int32_t) x - 0x400 : (int32_t) x;
                store = ((raw >> 16) & 1) != 0;
                sign = w == 2 && ((raw >> 2) & 1) != 0;
            }
            pre.fast = store ? Fm1Pre::FastSt : Fm1Pre::FastLd;
            pre.fd = (uint8_t) ((raw >> 28) & 0xf);
            pre.fa = (uint8_t) ((raw >> 20) & 0xf);
            pre.fimm = (uint32_t) off;
            pre.fw = w;
            pre.fsign = sign;
            pre.fsp = false;
            pre.fidx = false;
            return;
        }
        case 20:  // [rB + rI << s], indexado
        {
            const auto kind = (raw >> 8) & 0xff;
            const auto sub = (raw >> 16) & 0xf;
            const auto op = sub & 3;
            uint8_t w;
            bool store = false, sign = false;
            if (kind == 0xec && op == 2) w = 4;
            else if (kind == 0xec && op == 3) { w = 4; store = true; }
            else if (kind == 0xed && op == 0) w = 2;
            else if (kind == 0xed && op == 1) { w = 2; store = true; }
            else if (kind == 0xed && op == 2) { w = 2; sign = true; }
            else if (kind == 0xee && op == 0) w = 1;
            else if (kind == 0xee && op == 1) { w = 1; store = true; }
            else if (kind == 0xee && op == 2) { w = 1; sign = true; }
            else return;  // (sin semántica: execRoute falla como antes)
            pre.fast = store ? Fm1Pre::FastSt : Fm1Pre::FastLd;
            pre.fd = (uint8_t) ((raw >> 28) & 0xf);
            pre.fa = (uint8_t) ((raw >> 20) & 0xf);
            pre.fb = (uint8_t) ((raw >> 24) & 0xf);
            pre.fsh = (uint8_t) ((sub & 8) != 0 ? (kind == 0xec ? 2 : 1) : 0);
            pre.fw = w;
            pre.fsign = sign;
            pre.fsp = false;
            pre.fidx = true;
            return;
        }
        default: return;
    }
}

void computePre (const Fm1IsaEntry& e, uint64_t raw, Fm1Pre& pre) noexcept
{
    pre = {};
    Alu4 a4;
    if (e.len == 4 && decodeAlu4 (raw, a4))
    {
        pre.hasAlu4 = true;
        pre.aluDstMem = a4.dstMem;
        pre.aluDst = a4.dst;
        pre.aluSrc = a4.src;
        pre.aluOp = a4.op;
        pre.aluRhs = a4.rhs;
        pre.aluMemOff = a4.memOff;
    }
    BitTest bt;
    if (sv (e.name).starts_with ("if") && decodeBitTest (raw, e.len, bt))
    {
        pre.hasBitTest = true;
        pre.btReg = bt.reg;
        pre.btMask = bt.mask;
        pre.btNe = bt.ne;
        pre.btOff = bt.off;
    }
    pre.route = routeOf (e, raw, pre.hasAlu4, pre.hasBitTest);
    if (pre.route == 13)
    {
        uint64_t fam = 0;
        bool alt = false;
        int a = 0, b = 0;
        int64_t off = 0;
        decodeCmpRrBranch (raw, e.len, fam, alt, a, b, off);
        pre.cbFam = (uint8_t) fam;
        pre.cbAlt = alt;
        pre.cbA = (uint8_t) a;
        pre.cbB = (uint8_t) b;
        pre.cbOff = off;
    }
    {
        const sv nm (e.name);
        switch (pre.route)
        {
            case 3:  pre.nameKind = nm == "lockset" ? 1 : 0; break;
            case 9:  pre.nameKind = has (nm, "and") ? 1 : 0; break;
            case 10: pre.nameKind = has (nm, "lsr") ? 1 : has (nm, "asr") ? 2 : 0; break;
            case 25: pre.nameKind = has (nm, "ne") ? 1 : 0; break;
            case 29: pre.nameKind = nm == "rep_i_r" ? 1 : 0; break;
            default: break;
        }
    }
    if (pre.route == 14)
    {
        IfBlock blk {};
        decodeIfBlock (raw, blk);
        pre.cbFam = (uint8_t) blk.fam;
        pre.cbAlt = blk.alt;
        pre.cbA = (uint8_t) blk.reg;
        pre.ibRhs = blk.rhs;
        pre.ibThen = (uint8_t) blk.thenUnits;
        pre.ibElse = (uint8_t) blk.elseUnits;
    }
    sv s (e.syntax);
    while (! s.empty() && s.back() == ' ') s.remove_suffix (1);
    pre.pairHead = s.ends_with ('#');
    if (pre.route == kRouteSyntax)
        computeFast (e, raw, pre);
    else
        computeFastRaw (raw, pre, e.len);
}

// ---- Cpu ----------------------------------------------------------------------------------------------------------------
// La caché de instrucciones es de correspondencia directa sobre el índice de media palabra: 256 K líneas cubren 512 KiB
// de código XIP sin solaparse; el código por debajo de la XIP (RAM) tiene 64 K líneas propias detrás (fm1-core).
static constexpr uint32_t kIcacheBits = 18, kIcacheRamBits = 16;
static constexpr size_t kIcacheLines = ((size_t) 1 << kIcacheBits) + ((size_t) 1 << kIcacheRamBits);

static size_t icacheSlot (uint32_t pc) noexcept
{
    if (pc < 0x02000000u)
        return ((size_t) 1 << kIcacheBits) + ((pc >> 1) & ((1u << kIcacheRamBits) - 1));
    return (pc >> 1) & ((1u << kIcacheBits) - 1);
}

Cpu::Cpu (uint32_t entry) : pc (entry)
{
    std::fill (std::begin (notCounted), std::end (notCounted), 0xffffffffu);
    predSkips.reserve (kMaxPred);
    irqLevels.reserve (32);
}

bool Cpu::irqReady (uint8_t prio) const noexcept
{
    return ie && (sregStore[0] & 0x100) != 0 && repEnd == 0 && predSkips.empty() && ! pairPending && holdIrq == 0
        && (irqLevels.empty() || (prio > irqLevels.back() && nestOk));
}

void Cpu::interrupt (uint32_t handler, uint8_t prio)
{
    sregStore[1] = pc;
    // Desde usuario la ISR corre en ssp (el sp de usuario espera en usp); desde supervisor sigue en la misma pila
    const auto depth = std::min<size_t> (irqLevels.size(), 31);
    if (user)
    {
        userIrq |= 1u << depth;
        usp = sp;
        sp = ssp;
        user = false;
    }
    else
        userIrq &= ~(1u << depth);
    irqLevels.push_back (prio);
    nestOk = false;
    pc = handler;
}

bool Cpu::plainState (PlainState& o) const noexcept
{
    if (pairPending || ! predSkips.empty() || repEnd != 0 || holdIrq != 0 || ! irqLevels.empty())
        return false;
    o.pc = pc;
    std::memcpy (o.regs, regs, sizeof regs);
    o.sp = sp; o.ssp = ssp; o.usp = usp;
    o.user = user; o.userIrq = userIrq; o.rets = rets;
    o.repStart = repStart; o.repCount = repCount;
    o.cc = cc; o.flags = flags;
    std::memcpy (o.sregStore, sregStore, sizeof sregStore);
    o.ie = ie; o.nestOk = nestOk;
    return true;
}

void Cpu::setPlainState (const PlainState& s) noexcept
{
    pc = s.pc;
    std::memcpy (regs, s.regs, sizeof regs);
    sp = s.sp; ssp = s.ssp; usp = s.usp;
    user = s.user; userIrq = s.userIrq; rets = s.rets;
    repStart = s.repStart; repEnd = 0; repCount = s.repCount;
    predSkips.clear();
    cc = s.cc; flags = s.flags;
    std::memcpy (sregStore, s.sregStore, sizeof sregStore);
    pairPending = false;
    ie = s.ie;
    irqLevels.clear();
    nestOk = s.nestOk;
    holdIrq = 0;
}

int64_t Cpu::skipCountedLoop (Bus& bus, uint32_t room)
{
    if (! fastPath || repEnd != 0 || ! predSkips.empty() || pairPending)
        return 0;
    const auto head = pc;
    // Segunda forma: contador volátil en la RAM, "[A] += 1; R = [A]; if (R < L) goto cabeza" (el delay de GHOULBOX:
    // for (volatile uint32_t i = 0; i < n; i++)). Ni la suma en memoria ni la carga tocan las banderas
    {
        const Line* l0 = fetch (bus, head);
        const Line* l1 = l0 != nullptr ? fetch (bus, head + l0->len) : nullptr;
        const Line* l2 = l1 != nullptr ? fetch (bus, head + l0->len + l1->len) : nullptr;
        if (l0 == nullptr || l1 == nullptr || l2 == nullptr)
        {
            fault = Fault::None;
            return -1;
        }
        const auto &a = l0->pre, &b = l1->pre, &c = l2->pre;
        // la suma: micro-op de almacenamiento (FastStX) o ALU de 4 bytes con destino en memoria (ruta 1; alu() sin banderas)
        int baseReg = -1;  // -1: sp
        uint32_t off = 0;
        bool addOne = false;
        if (a.fast == Fm1Pre::FastStX)
        {
            addOne = a.fcond == Fm1Pre::OpAdd && a.fsrc == Fm1Pre::SrcImm && a.foff == 1 && a.fw == 4
                && (a.fmode == Fm1Pre::MemRImm || a.fmode == Fm1Pre::MemSpImm || a.fmode == Fm1Pre::MemSp);
            baseReg = a.fmode == Fm1Pre::MemRImm ? a.fa : -1;
            off = a.fmode == Fm1Pre::MemSp ? 0 : a.fimm;
        }
        else if (a.fast == Fm1Pre::FastNone && a.route == 1)
        {
            addOne = a.aluDstMem && a.aluOp == Fm1Pre::Add && a.aluRhs.kind == Fm1Pre::RhsImm && a.aluRhs.v == 1;
            baseReg = a.aluSrc;
            off = (uint32_t) a.aluMemOff;
        }
        if (addOne && ! a.pairHead && ! b.pairHead && ! c.pairHead)
        {
            const auto end = head + l0->len + l1->len + l2->len;
            const bool load = b.fast == Fm1Pre::FastLd && b.fw == 4 && ! b.fidx;
            // el salto: micro-op (FastBrR) o comparación entre registros de la ruta 13
            Cond cond = Cond::Eq;
            int ra = -1, rb = -1;
            int64_t boff = 0;
            if (c.fast == Fm1Pre::FastBrR)
            {
                cond = (Cond) c.fcond;
                ra = c.fa;
                rb = c.fb;
                boff = c.foff;
            }
            else if (c.fast == Fm1Pre::FastNone && c.route == 13)
            {
                cond = condOfFam (c.cbFam, c.cbAlt);
                ra = c.cbA;
                rb = c.cbB;
                boff = c.cbOff;
            }
            const bool less = (cond == Cond::LtU || cond == Cond::LtS) && ra == b.fd && rb != b.fd && rb >= 0
                && (uint32_t) ((int64_t) end + boff) == head;
            if (! load || ! less || baseReg == b.fd || (! b.fsp && b.fa == b.fd))
                return -1;
            const auto addr = (baseReg >= 0 ? regs[baseReg] : sp) + off;
            const auto addrLd = (b.fsp ? sp : regs[b.fa]) + b.fimm;
            // solo la RAM de datos (0x01C00000, 1 MiB: kRamBase de Fm1Soc.h): sin efectos al leerla ni al escribirla
            if (addr != addrLd || (addr & 3) != 0 || addr < 0x01c00000u || addr >= 0x01d00000u)
                return -1;
            // vueltas que quedan desde la cabeza: el menor m >= 1 con !(i + m < L), con i el contador actual
            const auto i = bus.read32 (addr), lim = regs[rb];
            const bool sgn = cond == Cond::LtS;
            const int64_t iv = sgn ? (int64_t) (int32_t) i : (int64_t) i, lv = sgn ? (int64_t) (int32_t) lim : (int64_t) lim;
            const uint64_t m = iv + 1 < lv ? (uint64_t) (lv - iv) : 1;
            constexpr uint64_t len3 = 3;
            const auto rounds = std::min<uint64_t> (m - 1, room / len3);  // al menos la última vuelta, en el intérprete
            if (rounds == 0)
                return 0;
            const auto v = i + (uint32_t) rounds;
            bus.write32 (addr, v);
            regs[b.fd] = v;
            insnCount += rounds * len3;
            holdIrq = 0;
            return (int64_t) (rounds * len3);
        }
    }
    int reg = -1;
    uint32_t d = 0, len = 0, at = head;
    for (int i = 0; i < 4; ++i)
    {
        const Line* l = fetch (bus, at);
        if (l == nullptr)
        {
            fault = Fault::None;  // (la instrucción fallará igual al ejecutarla)
            return -1;
        }
        const auto& p = l->pre;
        if (p.pairHead)
            return -1;
        ++len;
        const auto next = at + l->len;
        if (p.fast == Fm1Pre::FastAluI && p.fcond == Fm1Pre::Add && p.fd == p.fa)
        {
            if (reg >= 0)
                return -1;  // una sola suma
            reg = p.fd;
            d = p.fimm;
        }
        else if (p.fast == Fm1Pre::FastBrI && (Cond) p.fcond == Cond::Ne)
        {
            if (reg < 0 || p.fa != reg || (uint32_t) ((int64_t) next + p.foff) != head || d == 0)
                return -1;
            // Vueltas hasta salir desde la cabeza: el menor m >= 1 con R + m·d == C (mod 2^32). Con d = 2^t·u (u impar):
            // hace falta que 2^t divida C - R, y m = ((C - R) >> t)·u^-1 mod 2^(32-t)
            const auto diff = p.fimm - regs[reg];
            const auto t = (unsigned) std::countr_zero (d);
            if (diff == 0 || (diff & ((1u << t) - 1)) != 0)
                return 0;  // no sale en esta vuelta de 2^32 (o ya está en C): el intérprete
            const uint32_t u = d >> t;
            uint32_t inv = u;  // inverso de u módulo 2^32 (Newton: cada paso dobla los bits correctos)
            for (int k = 0; k < 5; ++k)
                inv *= 2u - u * inv;
            const uint64_t mask = (1ull << (32 - t)) - 1;
            const auto m = ((uint64_t) (diff >> t) * inv) & mask;
            const auto rounds = std::min<uint64_t> (m - 1, room / len);  // al menos la última vuelta, en el intérprete
            if (rounds == 0)
                return 0;
            regs[reg] += (uint32_t) (rounds - 1) * d;
            regs[reg] = aluF (Fm1Pre::Add, regs[reg], d);  // la última suma saltada, con sus banderas
            insnCount += rounds * len;
            holdIrq = 0;
            return (int64_t) (rounds * len);
        }
        else if (p.route != 2)
            return -1;  // solo nop / csync en el cuerpo
        at = next;
    }
    return -1;
}

Cpu::RoundState Cpu::roundState() const noexcept
{
    RoundState s;
    s.pc = pc;
    std::memcpy (s.regs, regs, sizeof regs);
    s.flags = flags;
    s.loopHint = loopHint;
    s.holdIrq = holdIrq;
    s.cc = cc;
    s.insns = insnCount;
    return s;
}

void Cpu::setRoundState (const RoundState& s) noexcept
{
    pc = s.pc;
    std::memcpy (regs, s.regs, sizeof regs);
    flags = s.flags;
    loopHint = s.loopHint;
    holdIrq = s.holdIrq;
    cc = s.cc;
    insnCount = s.insns;
}

bool Cpu::sameRound (const RoundState& a) const noexcept
{
    return pc == a.pc && flags == a.flags && cc == a.cc && std::memcmp (regs, a.regs, sizeof regs) == 0;
}

bool Cpu::waitOp (Bus& bus, uint32_t at, uint32_t& written, bool& back)
{
    const Line* l = fetch (bus, at);
    if (l == nullptr)
    {
        fault = Fault::None;
        return false;
    }
    const auto& p = l->pre;
    if (p.pairHead)
        return false;
    switch (p.fast)
    {
        case Fm1Pre::FastLd: case Fm1Pre::FastAluI: case Fm1Pre::FastAluR: case Fm1Pre::FastMov: case Fm1Pre::FastMovI:
        case Fm1Pre::FastShift:
            written |= 1u << (p.fd & 15);
            return true;
        case Fm1Pre::FastBrI:
            back |= p.foff < 0;
            return true;
        case Fm1Pre::FastBrR: case Fm1Pre::FastNop:
            return true;
        default:
            return false;
    }
}

uint32_t Cpu::doRti() noexcept
{
    // vuelve al modo del que vino la interrupción; sin ninguna en curso, a usuario
    bool toUser = true;
    if (! irqLevels.empty())
    {
        irqLevels.pop_back();
        toUser = ((userIrq >> std::min<size_t> (irqLevels.size(), 31)) & 1) != 0;
    }
    if (toUser && ! user)
    {
        ssp = sp;
        sp = usp;
        user = true;
    }
    nestOk = ! irqLevels.empty();  // de vuelta en una ISR externa: se interrumpió con reti en su pila
    return sregStore[1];           // reti
}

// icfg al leerlo: byte bajo, las prioridades de ISR en curso; bit 9, la habilitación global de sti / cli
uint32_t Cpu::icfg() const noexcept
{
    uint32_t active = 0;
    for (auto p : irqLevels)
        active |= 1u << (p & 31);
    return (sregStore[0] & ~0x2ffu) | active | (ie ? 0x200u : 0u);
}

static int sregIndex (sv n) noexcept
{
    if (n == "icfg") return 0;
    if (n == "reti") return 1;
    if (n == "retx") return 2;
    if (n == "rete") return 3;
    if (n == "sspn") return 4;
    if (n == "sr4") return 6;
    return 5;
}

uint32_t Cpu::sreg (const char* name) const noexcept
{
    const sv n (name);
    if (n == "cnum") return coreId;
    if (n == "icfg") return icfg();
    if (n == "psr") return (sregStore[5] & ~0xfu) | flags;
    return sregStore[sregIndex (n)];
}

uint32_t Cpu::sregNamed (const char* n, size_t len) const noexcept
{
    const sv s (n, len);
    if (s == "rets") return rets;
    if (s == "sp") return sp;
    if (s == "ssp") return ssp;
    if (s == "usp") return usp;
    if (s == "cnum") return coreId;
    if (s == "icfg") return icfg();
    if (s == "psr") return (sregStore[5] & ~0xfu) | flags;
    return sregStore[sregIndex (s)];
}

void Cpu::setSreg (const char* n, size_t len, uint32_t val) noexcept
{
    const sv s (n, len);
    if (s == "psr")
        flags = val & 0xf;
    if (s == "icfg")
        return setIcfg (val);  // icfg = R: el bit 9 es la habilitación global, como al leerlo
    sregStore[sregIndex (s)] = val;
}

void Cpu::setSregNamed (const char* n, size_t len, uint32_t val) noexcept
{
    const sv s (n, len);
    if (s == "rets") rets = val;
    else if (s == "sp") sp = val;
    else if (s == "ssp") ssp = val;
    else if (s == "usp") usp = val;
    else setSreg (n, len, val);
}

uint32_t Cpu::aluF (Fm1Pre::AluOp op, uint32_t a, uint32_t b) noexcept
{
    switch (op)
    {
        case Fm1Pre::Add:  return addFlags (a, b, 0, flags);
        case Fm1Pre::Sub:  return addFlags (a, ~b, 1, flags);
        case Fm1Pre::RSub: return addFlags (b, ~a, 1, flags);
        default:           return alu (op, a, b);
    }
}

int64_t Cpu::slot (const Line& l, int i)
{
    if (i >= l.entry->slotCount)
    {
        missingSlot = true;
        return 0;
    }
    return slotValue (l.entry->slots[i], l.raw);
}

bool Cpu::fail (Fault f, const Line* l)
{
    fault = f;
    faultPc = pc;
    faultName = l != nullptr && l->entry != nullptr ? l->entry->name : nullptr;
    faultRaw = l != nullptr ? l->raw : 0;
    return false;
}

#if defined(_MSC_VER)
#define FM1_INLINE __forceinline
#else
#define FM1_INLINE inline __attribute__ ((always_inline))
#endif

FM1_INLINE Cpu::Line* Cpu::fetch (Bus& bus, uint32_t at)
{
    if (icache.empty())
        icache.resize (kIcacheLines);
    auto& line = icache[icacheSlot (at)];
    const bool hit = line.pc == at && line.entry != nullptr;
    if (hit && at >= 0x02000000u && at < 0x04000000u)
        return &line;  // la XIP no cambia
    return fetchSlow (bus, at, line, hit);
}

Cpu::Line* Cpu::fetchSlow (Bus& bus, uint32_t at, Line& line, bool hit)
{
    const uint64_t win = ((uint64_t) bus.fetch32 (at + 4) << 32) | bus.fetch32 (at);
    if (hit)
    {
        // código en RAM: la línea vale mientras sus propios bytes no cambien
        const uint64_t mask = line.len >= 8 ? ~0ull : (1ull << (8 * line.len)) - 1;
        if (((line.win ^ win) & mask) == 0)
            return &line;
    }
    ++decodes;
    uint64_t raw = 0;
    const auto* e = decodeAny (win, raw);
    if (e == nullptr)
    {
        line.pc = 0xffffffffu;
        line.entry = nullptr;
        fault = Fault::Decode;
        faultPc = at;
        faultName = nullptr;
        faultRaw = win;
        return nullptr;
    }
    line.pc = at;
    line.len = e->len;
    line.win = win;
    line.raw = raw;
    line.entry = e;
    line.ifKnown = false;
    computePre (*e, raw, line.pre);
    return &line;
}

bool Cpu::step (Bus& bus) { return stepImpl (bus); }

FM1_INLINE bool Cpu::stepImpl (Bus& bus)
{
    fault = Fault::None;
    const auto* l = fetch (bus, pc);
    if (l == nullptr)
        return false;
    // (sin copia: solo fetch reemplaza líneas de la caché, y execute no llama a fetch; blockEnd decodifica aparte)
    const auto& line = *l;
    if (hist != nullptr)
    {
        ++(*hist)[line.entry];
        ++routeCount[fastPath && line.pre.fast != Fm1Pre::FastNone ? 255 : line.pre.route & 0xff];
        pairHeads += line.pre.pairHead ? 1 : 0;
    }
    if (pcHist != nullptr)
        ++(*pcHist)[pc];
    const auto nextPc = pc + line.len;
    if (line.pre.pairHead)
        std::memcpy (pairBefore, regs, sizeof regs);  // solo la cabeza de un par necesita los registros de antes
    const bool pending = pairPending;
    pairPending = false;
    const bool ok = execute (bus, line, nextPc);
    if (pending)
    {
        // confirma los resultados de la cabeza del par que la segunda instrucción no reemplazó
        for (int i = 0; i < 16; ++i)
            if (pairNew[i] != pairOld[i] && regs[i] == pairOld[i])
                regs[i] = pairNew[i];
    }
    if (line.pre.pairHead && ok)
    {
        std::memcpy (pairOld, pairBefore, sizeof regs);
        std::memcpy (pairNew, regs, sizeof regs);
        std::memcpy (regs, pairBefore, sizeof regs);
        pairPending = true;
    }
    return ok;
}

// ---- JIT (fase J2.0) ---------------------------------------------------------------------------------------------------
// Una instrucción del bloque: lo que haría la ráfaga con ella (su ciclo, execFast) y la parada tras un acceso con efectos
int Cpu::jitOp (JitCtx* c, uint32_t j, const Line* l)
{
    auto& cpu = *c->cpu;
    *c->cycles = c->now + j;
    cpu.fault = Fault::None;
    c->done = c->base + j;
    if (cpu.jitOpHist != nullptr)
    {
        // (en las crudas, el campo fmode lleva la subclase: dspRaw en la ruta 41, el byte de operación en la 21)
        const auto r = l->pre.route & 0xff;
        const uint32_t sub = l->pre.fast != Fm1Pre::FastExecRaw ? l->pre.fmode
                           : r == 41 ? (uint32_t) dspRaw (l->raw) : r == 21 ? (uint32_t) (l->raw & 0xff) : 0u;
        ++(*cpu.jitOpHist)[(uint32_t) l->pre.fast << 24 | r << 16 | (sub & 0xff) << 8 | (l->pre.fidx ? 0x80u : 0u)
                           | (l->pre.fcond & 0x7fu)];
    }
    if (! cpu.execFast (*c->bus, *l, l->pc + l->len))
    {
        c->status = 2;
        return 1;
    }
    c->done = c->base + j + 1;
    if (*c->sideEffects != c->side0)
    {
        c->status = 1;
        return 1;
    }
    return 0;
}

// Una instrucción de la FPU llamada desde el código nativo: la misma fpuD que el intérprete (exacta por construcción)
bool Cpu::pairWide (const Line& head, const Line& second) noexcept
{
    const auto calls = [] (const Line& x)
    {
        return (x.pre.fast == Fm1Pre::FastExecRaw && x.pre.route == kRouteFpu) || x.pre.fast == Fm1Pre::FastIcfgRd;
    };
    // (y una cabeza que escribe dos registros: el par estrecho solo guarda fd)
    return head.pre.fast == Fm1Pre::FastExecRaw || head.pre.fast == Fm1Pre::FastMovPair || head.pre.fast == Fm1Pre::FastMovPairR
        || calls (head) || calls (second);
}

void Cpu::jitRepExit (Cpu* c, uint32_t start, uint32_t end)
{
    c->repEnd = end;
    if (c->pc == end)  // (hecha: el cuerpo no tiene saltos)
    {
        if (--c->repCount != 0)
            c->pc = start;
        else
            c->repEnd = 0;
    }
}

void Cpu::jitThenExit (Cpu* c, uint32_t thenEnd, uint32_t elseEnd, uint32_t thenStart)
{
    if (c->pc == thenEnd)
        c->pc = elseEnd;  // (como finishSlow tras la última de la parte then)
    else if (c->pc >= thenStart && c->pc < thenEnd)
        c->predSkips.push_back ({ thenEnd, elseEnd, thenStart });  // (como la ruta 14; el JIT exige predSkips vacío)
}

void Cpu::jitFpu (Cpu* c, uint32_t raw)
{
    uint8_t op, d, a, b;
    decodeFpu (raw, op, d, a, b);
    c->regs[d] = fpuD (op, c->regs[d], c->regs[a], c->regs[b]);
}

// ---- código nativo (x86-64; codificaciones del Intel SDM vol. 2) ----
// Registros del host: rbx = JitCtx*, r12 = Cpu* (los dos se conservan en las dos ABI); eax, ecx y r10/r11 de trabajo.
// Los registros del pi32v2 viven en el objeto Cpu ([r12 + desplazamiento]). Las instrucciones que se hacen en nativo
// acumulan lo que finish haría en cada una (insnCount, holdIrq = 0, pc) y se apunta junto antes de llamar a jitOp y al
// final del bloque, con el ciclo de la última; nada de eso se mira entre medias
namespace
{
// [r12 + disp32] con el campo reg (0 eax, 1 ecx): REX.B (+W), opcode, modrm 10 reg 100, SIB 0x24
void memOp (Emitter& e, std::initializer_list<uint8_t> op, int reg, uint32_t disp, bool w = false)
{
    e.u8 ((uint8_t) (0x41 | (w ? 0x08 : 0)));
    for (const auto x : op) e.u8 (x);
    e.u8 ((uint8_t) (0x80 | ((reg & 7) << 3) | 4));
    e.u8 (0x24);
    e.u32 (disp);
}

// banderas N C Z V de addFlags tras un add / sub de x86 con el resultado en eax (C = sin acarreo en la resta)
void packFlags (Emitter& e, bool sub, uint32_t flagsOff)
{
    e.bytes ({ 0x41, 0x0f, (uint8_t) (sub ? 0x93 : 0x92), 0xc2 });  // setae / setb r10b   (C)
    e.bytes ({ 0x41, 0x0f, 0x90, 0xc3 });                          // seto r11b            (V)
    e.bytes ({ 0x89, 0xc1 });                                      // mov ecx, eax
    e.bytes ({ 0xc1, 0xe9, 0x1f });                                // shr ecx, 31          (N)
    e.bytes ({ 0x45, 0x0f, 0xb6, 0xd2 });                          // movzx r10d, r10b
    e.bytes ({ 0x41, 0xd1, 0xe2 });                                // shl r10d, 1
    e.bytes ({ 0x44, 0x09, 0xd1 });                                // or ecx, r10d
    e.bytes ({ 0x85, 0xc0 });                                      // test eax, eax
    e.bytes ({ 0x41, 0x0f, 0x94, 0xc2 });                          // setz r10b            (Z)
    e.bytes ({ 0x45, 0x0f, 0xb6, 0xd2 });                          // movzx r10d, r10b
    e.bytes ({ 0x41, 0xc1, 0xe2, 0x02 });                          // shl r10d, 2
    e.bytes ({ 0x44, 0x09, 0xd1 });                                // or ecx, r10d
    e.bytes ({ 0x45, 0x0f, 0xb6, 0xdb });                          // movzx r11d, r11b
    e.bytes ({ 0x41, 0xc1, 0xe3, 0x03 });                          // shl r11d, 3
    e.bytes ({ 0x44, 0x09, 0xd9 });                                // or ecx, r11d
    memOp (e, { 0x89 }, 1, flagsOff);                              // mov [flags], ecx
}
} // namespace

// ¿Tiene la CPU POPCNT (CPUID.1:ECX bit 23)? Sin ella, popcnt va por jitOp. Las demás instrucciones que emite el JIT son
// de x86-64 base (SSE2 incluido)
bool hasPopcnt() noexcept
{
#if (defined(_WIN32) && defined(_M_X64))
    int r[4];
    __cpuid (r, 1);
    return ((r[2] >> 23) & 1) != 0;
#elif (defined(__linux__) && defined(__x86_64__))
    unsigned a, b, c, d;
    return __get_cpuid (1, &a, &b, &c, &d) != 0 && ((c >> 23) & 1) != 0;
#else
    return false;
#endif
}

// jcc de x86 (segundo byte de 0f 8x) tras cmp a, b para una condición entera; 0 si es de coma flotante
uint8_t jccOf (Cond c) noexcept
{
    switch (c)
    {
        case Cond::Eq:  return 0x84;
        case Cond::Ne:  return 0x85;
        case Cond::LtU: return 0x82;
        case Cond::GtU: return 0x87;
        case Cond::LeU: return 0x86;
        case Cond::GeU: return 0x83;
        case Cond::LtS: return 0x8c;
        case Cond::GtS: return 0x8f;
        case Cond::LeS: return 0x8e;
        case Cond::GeS: return 0x8d;
        default:        return 0;
    }
}

// Una instrucción en nativo, con la semántica de su caso en execFast; false si esta fase no la tiene (va por jitOp)
bool Cpu::jitNative (Emitter& e, const Line& l)
{
    const auto& p = l.pre;
    const auto R = [this] (int r) { return (uint32_t) ((const uint8_t*) &regs[r & 15] - (const uint8_t*) this); };
    const auto spOff = (uint32_t) ((const uint8_t*) &sp - (const uint8_t*) this);
    const auto flagsOff = (uint32_t) ((const uint8_t*) &flags - (const uint8_t*) this);
    // eax con el registro que la anterior acaba de escribir (jitEaxAt): si lo primero que emite esta es su carga, va como
    // mov eax, eax (deja a cero la mitad alta de rax, como la carga; sin la latencia de reenvío de un almacén a una carga).
    // Vale si nada salta a esa posición: los saltos internos de cada caso caen antes de su mov [rd], eax final
    struct EaxCache
    {
        Cpu& c;
        Emitter& em;
        size_t start, stAt = SIZE_MAX;
        bool reuse;
        uint32_t reuseOff, stOff = 0;
        EaxCache (Cpu& cc, Emitter& ee) : c (cc), em (ee), start (ee.pos()), reuse (cc.jitEaxEm == &ee && cc.jitEaxAt == ee.pos()),
                                          reuseOff (cc.jitEaxOff) {}
        ~EaxCache()
        {
            if (c.jitEaxEm != &em)
                return;
            c.jitEaxAt = stAt == em.pos() ? stAt : SIZE_MAX;
            c.jitEaxOff = stOff;
        }
    } cache { *this, e };
    const auto ldEax = [&] (uint32_t off)
    {
        if (cache.reuse && off == cache.reuseOff && e.pos() == cache.start)
            e.bytes ({ 0x89, 0xc0 });  // mov eax, eax
        else
            memOp (e, { 0x8b }, 0, off);
    };
    const auto stEax = [&] (uint32_t off)
    {
        memOp (e, { 0x89 }, 0, off);
        cache.stAt = e.pos();
        cache.stOff = off;
    };
    switch (p.fast)
    {
        case Fm1Pre::FastNop:
            return true;
        case Fm1Pre::FastIcfgRd:
            // R = icfg: llamada a jitIcfgRd (Cpu*); pisa los registros volátiles, como la FPU (pairWide). Medido con 12
            // notas: Melodee 3,9 M y GHOULBOX 1,2 M en 4 s por jitOp
#if defined(_WIN32)
            e.bytes ({ 0x4c, 0x89, 0xe1 });                                            // mov rcx, r12
#else
            e.bytes ({ 0x4c, 0x89, 0xe7 });                                            // mov rdi, r12
#endif
            e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) &Cpu::jitIcfgRd);  // mov rax, jitIcfgRd
            e.bytes ({ 0xff, 0xd0 });                                                  // call rax
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastMovPairR:
            memOp (e, { 0x8b }, 0, R ((int) p.fimm));     // mov eax, [sh]
            memOp (e, { 0x8b }, 1, R (p.fa));             // mov ecx, [sl]
            memOp (e, { 0x89 }, 0, R (p.fb));             // mov [dh], eax
            memOp (e, { 0x89 }, 1, R (p.fd));             // mov [dl], ecx
            return true;
        case Fm1Pre::FastMovPair:
            memOp (e, { 0xc7 }, 0, R (p.fd)); e.u32 (p.fimm);             // mov dword [rl], bajo
            memOp (e, { 0xc7 }, 0, R (p.fb)); e.u32 ((uint32_t) p.foff);  // mov dword [rh], alto
            return true;
        case Fm1Pre::FastMovI:
            memOp (e, { 0xc7 }, 0, R (p.fd));  // mov dword [rd], imm32
            e.u32 (p.fimm);
            return true;
        case Fm1Pre::FastMov:
            ldEax (R (p.fa));
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastNot:
            ldEax (R (p.fa));
            e.bytes ({ 0xf7, 0xd0 });  // not eax
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastAndNot:
            ldEax (R (p.fa));
            memOp (e, { 0x8b }, 1, R (p.fb));  // mov ecx, [rb]
            e.bytes ({ 0xf7, 0xd1 });          // not ecx
            e.bytes ({ 0x21, 0xc8 });          // and eax, ecx
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastSpAdd:
            memOp (e, { 0x81 }, 0, spOff);  // add dword [sp], imm32
            e.u32 (p.fimm);
            return true;
        case Fm1Pre::FastSpPlus:
            ldEax (spOff);
            e.u8 (0x05); e.u32 (p.fimm);  // add eax, imm32
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastPart:
            ldEax (R (p.fa));
            switch (p.fsh)
            {
                case 0:  e.bytes ({ 0x0f, 0xb6, 0xc0 }); break;                      // movzx eax, al
                case 1:  e.bytes ({ 0x0f, 0xbe, 0xc0 }); break;                      // movsx eax, al
                case 2:  e.bytes ({ 0x0f, 0xb7, 0xc0 }); break;                      // movzx eax, ax
                case 3:  e.bytes ({ 0x0f, 0xbf, 0xc0 }); break;                      // movsx eax, ax
                case 4:  e.bytes ({ 0xc1, 0xe8, 0x10 }); break;                      // shr eax, 16
                case 5:  e.bytes ({ 0xc1, 0xe8, 0x10, 0x0f, 0xbf, 0xc0 }); break;    // shr 16; movsx eax, ax
                case 6:  e.bytes ({ 0xc1, 0xe8, 0x08, 0x0f, 0xb6, 0xc0 }); break;    // shr 8; movzx eax, al
                case 7:  e.bytes ({ 0xc1, 0xe8, 0x10, 0x0f, 0xb6, 0xc0 }); break;    // shr 16; movzx eax, al
                default: e.bytes ({ 0xc1, 0xe8, 0x18 }); break;                      // shr eax, 24
            }
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastShift:
        {
            if (p.fcond > 2)
                return false;  // (qasl: jitOp)
            const uint8_t ext = p.fcond == 0 ? 0xe0 : p.fcond == 1 ? 0xe8 : 0xf8;  // shl / shr / sar
            if (p.fidx)
            {
                // cuenta en registro: R & 31 (execFast), lo mismo que toma x86 de cl
                ldEax (R (p.fa));
                memOp (e, { 0x8b }, 1, R (p.fb));  // mov ecx, [rb]
                e.bytes ({ 0xd3, ext });           // shl / shr / sar eax, cl
                stEax (R (p.fd));
                return true;
            }
            const auto c = p.fimm;
            if (c >= 32 && p.fcond != 2)
            {
                memOp (e, { 0xc7 }, 0, R (p.fd));  // << o >> 32 o más: 0
                e.u32 (0);
                return true;
            }
            ldEax (R (p.fa));
            e.bytes ({ 0xc1, ext, (uint8_t) (c >= 32 ? 31 : c) });  // shl / shr / sar eax, imm8
            stEax (R (p.fd));
            return true;
        }
        case Fm1Pre::FastExecRaw:
        {
            const auto raw = (uint64_t) (uint32_t) l.raw;
            if (p.route == kRouteFpu)
            {
                // + - * / y d +- a * b (el producto redondeado aparte, como fpuD: no es FMA) en SSE escalar, en el mismo
                // orden de operandos que fpuD (x op y; d op p). Medido con 12 notas: jitFpu + fpuD eran ~5 % del tiempo en
                // HYP-1 y FoMni. El resto (min / max, conversiones), por la llamada
                uint8_t op, fd, fa, fb;
                decodeFpu (raw, op, fd, fa, fb);
                if (op <= 3 || op == 7 || op == 8)
                {
                    const auto movd = [&] (uint8_t opc, int x, int r)  // movd xmm, [r] (6e) / [r], xmm (7e)
                    {
                        e.bytes ({ 0x66, 0x41, 0x0f, opc, (uint8_t) (0x84 | (x << 3)), 0x24 });
                        e.u32 (R (r));
                    };
                    static const uint8_t kOp[] = { 0x58, 0x5c, 0x59, 0x5e };  // addss, subss, mulss, divss
                    movd (0x6e, 0, fa);                                         // xmm0 = x
                    movd (0x6e, 1, fb);                                         // xmm1 = y
                    if (op <= 3)
                    {
                        e.bytes ({ 0xf3, 0x0f, kOp[op], 0xc1 });                // xmm0 = x op y
                        movd (0x7e, 0, fd);
                    }
                    else
                    {
                        e.bytes ({ 0xf3, 0x0f, 0x59, 0xc1 });                   // mulss xmm0, xmm1 (p)
                        movd (0x6e, 2, fd);                                     // xmm2 = d
                        e.bytes ({ 0xf3, 0x0f, (uint8_t) (op == 7 ? 0x58 : 0x5c), 0xd0 });  // xmm2 = d +- p
                        movd (0x7e, 2, fd);
                    }
                    return true;
                }
                // FPU: llamada a jitFpu (Cpu*, raw). Pisa los registros volátiles (eax, ecx, edx, r8-r11): nada vive en
                // ellos entre instrucciones salvo en un par de emisión doble, y jitAt no deja una así en un par
#if defined(_WIN32)
                e.bytes ({ 0x4c, 0x89, 0xe1 });                           // mov rcx, r12
                e.u8 (0xba); e.u32 ((uint32_t) raw);                      // mov edx, raw
#else
                e.bytes ({ 0x4c, 0x89, 0xe7 });                           // mov rdi, r12
                e.u8 (0xbe); e.u32 ((uint32_t) raw);                      // mov esi, raw
#endif
                e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) &Cpu::jitFpu);  // mov rax, jitFpu
                e.bytes ({ 0xff, 0xd0 });                                 // call rax
                return true;
            }
            if (p.route == 21)
            {
                // pares de 64 bits (execRaw, ruta 21): el par p son regs[2p] (bajo) y regs[2p + 1] (alto), contiguos: un
                // qword en little endian. d0 / d8: desplazamiento (op <= 1 izquierda, 2 lógico, 3 aritmético; cuenta de 6
                // bits, como el & 63 de x86 con 64 bits); f8 / fc / fe: producto 32 x 32 -> 64 (=, +=, -=). El resto
                // (rotaciones, saturados, división), jitOp. Medido con 12 notas: 50 M por jitOp en 4 s entre 10 firmwares
                const auto b0 = raw & 0xff;
                const auto pairOff = R (2 * (int) ((raw >> 29) & 7));
                if (b0 == 0xd0 || b0 == 0xd8)
                {
                    const bool byReg = b0 == 0xd8;
                    const auto op = byReg ? ((raw >> 16) & 3) : ((raw >> 26) & 3);
                    const uint8_t ext = op <= 1 ? 0xe0 : op == 2 ? 0xe8 : 0xf8;  // shl / shr / sar
                    memOp (e, { 0x8b }, 0, pairOff, true);                     // mov rax, [par]
                    if (byReg)
                    {
                        memOp (e, { 0x8b }, 1, R ((int) ((raw >> 24) & 0xf)));  // mov ecx, [rn]
                        e.bytes ({ 0x48, 0xd3, ext });                           // shl / shr / sar rax, cl
                    }
                    else
                    {
                        const auto n = (uint8_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 3) << 4));
                        e.bytes ({ 0x48, 0xc1, ext, n });                        // shl / shr / sar rax, n
                    }
                    memOp (e, { 0x89 }, 0, pairOff, true);                     // mov [par], rax
                    return true;
                }
                if (b0 == 0xf8 || b0 == 0xfc || b0 == 0xfe)
                {
                    const bool sgn = ((raw >> 28) & 1) != 0;
                    const auto ra = R ((int) ((raw >> 20) & 0xf)), rb = R ((int) ((raw >> 24) & 0xf));
                    if (sgn)
                    {
                        memOp (e, { 0x63 }, 0, ra, true);                      // movsxd rax, [ra]
                        memOp (e, { 0x63 }, 1, rb, true);                      // movsxd rcx, [rb]
                    }
                    else
                    {
                        memOp (e, { 0x8b }, 0, ra);                            // mov eax, [ra] (sin signo: a cero arriba)
                        memOp (e, { 0x8b }, 1, rb);                            // mov ecx, [rb]
                    }
                    e.bytes ({ 0x48, 0x0f, 0xaf, 0xc1 });                      // imul rax, rcx (los 64 bits bajos: exacto)
                    if (b0 == 0xfc)
                        memOp (e, { 0x03 }, 0, pairOff, true);                 // add rax, [par]
                    else if (b0 == 0xfe)
                    {
                        memOp (e, { 0x8b }, 1, pairOff, true);                 // mov rcx, [par]
                        e.bytes ({ 0x48, 0x29, 0xc1 });                        // sub rcx, rax
                        e.bytes ({ 0x48, 0x89, 0xc8 });                        // mov rax, rcx
                    }
                    memOp (e, { 0x89 }, 0, pairOff, true);                     // mov [par], rax
                    return true;
                }
                return false;
            }
            if (p.route == 22)
            {
                // rev8 / rev16 / revs / popcnt (execRaw, ruta 22). Medido con 12 notas: 2,7 M por jitOp en 4 s entre 17
                // firmwares
                const auto op = (raw >> 22) & 3;
                static const bool popcnt = hasPopcnt();
                if (op == 3 && ! popcnt)
                    return false;
                ldEax (R ((int) ((raw >> 24) & 0xf)));                     // mov eax, [rs]
                switch (op)
                {
                    case 0:  e.bytes ({ 0x0f, 0xc8 }); break;                                  // bswap eax
                    case 1:  e.bytes ({ 0x0f, 0xc8, 0xc1, 0xc0, 0x10 }); break;               // bswap eax; rol eax, 16
                    case 2:  e.bytes ({ 0x66, 0xc1, 0xc0, 0x08, 0x0f, 0xbf, 0xc0 }); break;  // rol ax, 8; movsx eax, ax
                    default: e.bytes ({ 0xf3, 0x0f, 0xb8, 0xc0 }); break;                      // popcnt eax, eax
                }
                stEax (R ((int) ((raw >> 28) & 0xf)));
                return true;
            }
            if (p.route == 36)
            {
                // clz (ruta 36) con bsr, sin LZCNT: 31 - índice del bit más alto = índice ^ 31; con 0, 63 ^ 31 = 32
                memOp (e, { 0x0f, 0xbd }, 0, R ((int) ((raw >> 24) & 0xf)));  // bsr eax, [rs] (ZF = 1 si es 0)
                e.bytes ({ 0xb9, 63, 0, 0, 0 });                                // mov ecx, 63
                e.bytes ({ 0x0f, 0x44, 0xc1 });                                 // cmovz eax, ecx
                e.bytes ({ 0x83, 0xf0, 31 });                                   // xor eax, 31
                stEax (R ((int) ((raw >> 28) & 0xf)));
                return true;
            }
            // ruta 41, min / max (execRaw con el raw de 32 bits): cmp y cmov, que con iguales deja x como std::max / min
            if (p.route != 41 || dspRaw (raw) != Dsp::MinMax)
                return false;
            const bool isMin = (raw & 1) != 0, sgn = ((raw >> 16) & 1) != 0;
            ldEax (R ((int) ((raw >> 20) & 0xf)));                         // mov eax, [ra]
            memOp (e, { 0x8b }, 1, R ((int) ((raw >> 24) & 0xf)));         // mov ecx, [rb]
            e.bytes ({ 0x39, 0xc8 });                                       // cmp eax, ecx
            // max: si x < y, y (cmovl / cmovb); min: si x > y, y (cmovg / cmova)
            e.bytes ({ 0x0f, (uint8_t) (isMin ? (sgn ? 0x4f : 0x47) : (sgn ? 0x4c : 0x42)), 0xc1 });
            stEax (R ((int) ((raw >> 28) & 0xf)));
            return true;
        }
        case Fm1Pre::FastIe:
            // sti / cli (sti cierra el bloque: puede dejar lista una interrupción, y la salida mira JitCtx::irqWatch)
            memOp (e, { 0xc6 }, 0, (uint32_t) ((const uint8_t*) &ie - (const uint8_t*) this));  // mov byte [ie], fimm
            e.u8 (p.fimm != 0 ? 1 : 0);
            return true;
        case Fm1Pre::FastIcfgWr:
        {
            // icfg = R (Cpu::setIcfg): sregStore[0] = R; ie = bit 9. Cierra el bloque, como sti
            const auto sOff = (uint32_t) ((const uint8_t*) &sregStore[0] - (const uint8_t*) this);
            memOp (e, { 0x8b }, 0, R (p.fd));                         // mov eax, [rd]
            memOp (e, { 0x89 }, 0, sOff);                             // mov [sregStore], eax
            e.u8 (0xa9); e.u32 (0x200);                               // test eax, 0x200
            e.bytes ({ 0x0f, 0x95, 0xc0 });                           // setne al
            memOp (e, { 0x88 }, 0, (uint32_t) ((const uint8_t*) &ie - (const uint8_t*) this));  // mov [ie], al
            return true;
        }
        case Fm1Pre::FastCnum:
            memOp (e, { 0x8b }, 0, (uint32_t) ((const uint8_t*) &coreId - (const uint8_t*) this));  // mov eax, [coreId]
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastAbs:
            // (int32_t) x < 0 ? -x : x, con INT32_MIN en INT32_MIN: neg y, si sale negativo, el original
            ldEax (R (p.fa));
            e.bytes ({ 0x89, 0xc1 });        // mov ecx, eax
            e.bytes ({ 0xf7, 0xd8 });        // neg eax
            e.bytes ({ 0x0f, 0x48, 0xc1 });  // cmovs eax, ecx
            stEax (R (p.fd));
            return true;
        case Fm1Pre::FastField:
        {
            // uextra / sextra / insert (execFast); una posición o longitud de 32 o más va por jitOp
            const uint32_t pos = p.fsh, ln = p.fw;
            if (pos >= 32 || ln >= 32 || p.fcond > 2)
                return false;
            const uint32_t mask = ln == 0 ? 0xffffffffu : (1u << ln) - 1;
            ldEax (R (p.fa));
            if (p.fcond == 2)
            {
                if (ln != 0) { e.u8 (0x25); e.u32 (mask); }                   // and eax, mask
                if (pos != 0) e.bytes ({ 0xc1, 0xe0, (uint8_t) pos });       // shl eax, pos
                memOp (e, { 0x8b }, 1, R (p.fd));                             // mov ecx, [rd]
                e.bytes ({ 0x81, 0xe1 }); e.u32 (~(mask << pos));             // and ecx, ~(mask << pos)
                e.bytes ({ 0x09, 0xc8 });                                     // or eax, ecx
            }
            else
            {
                if (pos != 0) e.bytes ({ 0xc1, 0xe8, (uint8_t) pos });       // shr eax, pos
                if (ln != 0 && p.fcond == 0) { e.u8 (0x25); e.u32 (mask); }  // and eax, mask
                if (ln != 0 && p.fcond == 1)                                  // shl 32 - ln; sar 32 - ln
                    e.bytes ({ 0xc1, 0xe0, (uint8_t) (32 - ln), 0xc1, 0xf8, (uint8_t) (32 - ln) });
            }
            stEax (R (p.fd));
            return true;
        }
        case Fm1Pre::FastDiv:
        {
            // entre 0 = 0; con signo y divisor -1, -a y resto 0 (INT32_MIN / -1 = INT32_MIN, sin la excepción de idiv).
            // edx se guarda en r9d: en un par de emisión doble lleva el registro de antes de la cabeza (jitEmit)
            const bool sgn = (p.fcond & 1) != 0, rem = (p.fcond & 2) != 0;
            const auto jmp8 = [&] (uint8_t opc) { e.bytes ({ opc, 0 }); return e.pos(); };
            const auto land = [&] (size_t at) { e.b[at - 1] = (uint8_t) (e.pos() - at); };
            e.bytes ({ 0x41, 0x89, 0xd1 });             // mov r9d, edx
            ldEax (R (p.fa));
            memOp (e, { 0x8b }, 1, R (p.fb));           // mov ecx, [rb]
            e.bytes ({ 0x85, 0xc9 });                   // test ecx, ecx
            const auto toZero = jmp8 (0x74);            // jz cero
            size_t toEnd2 = 0;
            if (sgn)
            {
                e.bytes ({ 0x83, 0xf9, 0xff });         // cmp ecx, -1
                const auto toDiv = jmp8 (0x75);         // jne división
                if (rem) e.bytes ({ 0x31, 0xc0 });      // xor eax, eax
                else e.bytes ({ 0xf7, 0xd8 });          // neg eax
                toEnd2 = jmp8 (0xeb);                   // jmp fin
                land (toDiv);
                e.u8 (0x99);                            // cdq
                e.bytes ({ 0xf7, 0xf9 });               // idiv ecx
            }
            else
            {
                e.bytes ({ 0x31, 0xd2 });               // xor edx, edx
                e.bytes ({ 0xf7, 0xf1 });               // div ecx
            }
            if (rem) e.bytes ({ 0x89, 0xd0 });          // mov eax, edx
            const auto toEnd = jmp8 (0xeb);             // jmp fin
            land (toZero);
            e.bytes ({ 0x31, 0xc0 });                   // cero: xor eax, eax
            land (toEnd);
            if (toEnd2 != 0)
                land (toEnd2);
            e.bytes ({ 0x44, 0x89, 0xca });             // fin: mov edx, r9d
            stEax (R (p.fd));
            return true;
        }
        case Fm1Pre::FastAluI:
        case Fm1Pre::FastAluR:
        {
            const bool reg = p.fast == Fm1Pre::FastAluR;
            if (reg && p.fidx)
            {
                // R = R op (1 << (rB & 31)), op |, ^, &, &~ (sin banderas, como alu)
                memOp (e, { 0x8b }, 1, R (p.fb));                     // mov ecx, [rb]
                e.bytes ({ 0x41, 0xba, 1, 0, 0, 0 });                 // mov r10d, 1
                e.bytes ({ 0x41, 0xd3, 0xe2 });                       // shl r10d, cl
                ldEax (R (p.fa));
                switch ((Fm1Pre::AluOp) p.fcond)
                {
                    case Fm1Pre::Or:     e.bytes ({ 0x44, 0x09, 0xd0 }); break;                     // or eax, r10d
                    case Fm1Pre::Xor:    e.bytes ({ 0x44, 0x31, 0xd0 }); break;                     // xor eax, r10d
                    case Fm1Pre::And:    e.bytes ({ 0x44, 0x21, 0xd0 }); break;                     // and eax, r10d
                    case Fm1Pre::AndNot: e.bytes ({ 0x41, 0xf7, 0xd2, 0x44, 0x21, 0xd0 }); break;   // not r10d; and
                    default: return false;
                }
                stEax (R (p.fd));
                return true;
            }
            const auto op = (Fm1Pre::AluOp) p.fcond;
            // la segunda fuente: un registro ([rb]) o el inmediato
            const auto rhsOp = [&] (uint8_t memOpc, uint8_t immOpc)
            {
                if (reg) memOp (e, { memOpc }, 0, R (p.fb));
                else { e.u8 (immOpc); e.u32 (p.fimm); }
            };
            switch (op)
            {
                case Fm1Pre::Add: ldEax (R (p.fa)); rhsOp (0x03, 0x05); packFlags (e, false, flagsOff); break;
                case Fm1Pre::Sub: ldEax (R (p.fa)); rhsOp (0x2b, 0x2d); packFlags (e, true, flagsOff); break;
                case Fm1Pre::RSub:  // b - a
                    if (reg) ldEax (R (p.fb));
                    else { e.u8 (0xb8); e.u32 (p.fimm); }  // mov eax, imm32
                    memOp (e, { 0x2b }, 0, R (p.fa));      // sub eax, [ra]
                    packFlags (e, true, flagsOff);
                    break;
                case Fm1Pre::And: ldEax (R (p.fa)); rhsOp (0x23, 0x25); break;
                case Fm1Pre::Or:  ldEax (R (p.fa)); rhsOp (0x0b, 0x0d); break;
                case Fm1Pre::Xor: ldEax (R (p.fa)); rhsOp (0x33, 0x35); break;
                case Fm1Pre::AndNot:
                    ldEax (R (p.fa));
                    if (reg)
                    {
                        memOp (e, { 0x8b }, 1, R (p.fb));
                        e.bytes ({ 0xf7, 0xd1, 0x21, 0xc8 });  // not ecx; and eax, ecx
                    }
                    else { e.u8 (0x25); e.u32 (~p.fimm); }
                    break;
                case Fm1Pre::Mul:
                    ldEax (R (p.fa));
                    if (reg) memOp (e, { 0x0f, 0xaf }, 0, R (p.fb));   // imul eax, [rb]
                    else { e.bytes ({ 0x69, 0xc0 }); e.u32 (p.fimm); } // imul eax, eax, imm32
                    break;
                case Fm1Pre::Shl:
                case Fm1Pre::Shr:
                case Fm1Pre::Sar:
                {
                    const uint8_t ext = op == Fm1Pre::Shl ? 0xe0 : op == Fm1Pre::Shr ? 0xe8 : 0xf8;
                    ldEax (R (p.fa));
                    if (reg)
                    {
                        memOp (e, { 0x8b }, 1, R (p.fb));  // mov ecx, [rb] (x86 toma cl & 31, como alu)
                        e.bytes ({ 0xd3, ext });
                    }
                    else
                        e.bytes ({ 0xc1, ext, (uint8_t) (p.fimm & 31) });
                    break;
                }
                default: return false;
            }
            stEax (R (p.fd));
            return true;
        }
        default:
            return false;
    }
}

// Cargas y almacenamientos con la RAM en línea, como Soc::read* / write* en su ruta de RAM: palabra en cualquier
// dirección, media en addr & ~1 (Soc::read16 toma la media de la palabra alineada), byte. Solo si el desplazamiento cabe
// con 4 bytes (la condición de Soc::read32; más estricta que la de las demás). Una carga fuera de la RAM prueba la XIP
// (Soc::read32 la mira después). Almacenar además pide, como Ram::wrote, que la palabra no sea código ni haya apuntado
// de escrituras, y una media en dirección par. Formas: FastLd, FastSt, FastLdX (incrementos previos y posteriores) y
// FastStX (todos sus direccionamientos y fuentes, también lectura-modificación-escritura), con la semántica de su caso
// en execFast: el incremento previo antes del acceso (el valor de un store se lee después), el posterior al final con el
// incremento leído antes. Nada cambia hasta pasar las comprobaciones: lo demás va por la ruta lenta, donde lo pendiente
// se apunta, jitOp hace la instrucción entera (el bus, los efectos, la parada) y, si sigue el bloque, se vuelve a la
// cuenta de pendientes de la ruta rápida (insnCount menos pend + 1: jitOp y el apunte la habían sumado)
bool Cpu::jitMem (Emitter& e, const Line& l, uint32_t j, uint32_t pend, uint32_t pendPc, std::vector<size_t>& exits)
{
    if (l.pre.fast == Fm1Pre::FastPushList || l.pre.fast == Fm1Pre::FastPushRets || l.pre.fast == Fm1Pre::FastPopList)
        return jitList (e, l, j, pend, pendPc, exits);
    if (l.pre.fast == Fm1Pre::FastBlock)
        return jitBlock (e, l, j, pend, pendPc, exits);
    // Rutas crudas 18 y 19 (un registro con actualización de la base, execRaw): la forma equivalente de FastLd / FastSt
    // (sin actualización), FastLdX / FastStX con MemPreImm (previa) o MemPostImm (posterior). La posterior de execRaw
    // deja en la base base + inc calculado antes del acceso; la de FastLdX suma inc después: en una carga sobre la propia
    // base (d == b) difieren, y esa va por jitOp. La ruta lenta sigue siendo la línea original (execRaw)
    Fm1Pre conv;
    const bool raw1819 = l.pre.fast == Fm1Pre::FastExecRaw && (l.pre.route == 18 || l.pre.route == 19);
    if (raw1819)
    {
        const auto m = decodeIncMem ((uint8_t) l.pre.route, (uint64_t) (uint32_t) l.raw);
        if ((m.post && ! m.store && m.d == m.b) || (m.pre && m.post))
            return false;
        conv = l.pre;
        conv.fa = (uint8_t) m.b;
        conv.fd = (uint8_t) m.d;
        conv.fw = m.w;
        conv.fsign = m.sign;
        conv.fimm = (uint32_t) m.inc;
        conv.fsp = false;
        conv.fidx = false;
        conv.fsrc = Fm1Pre::SrcReg;
        conv.fcond = Fm1Pre::OpSet;
        conv.fmode = m.pre ? Fm1Pre::MemPreImm : Fm1Pre::MemPostImm;
        conv.fast = ! m.pre && ! m.post ? (m.store ? Fm1Pre::FastSt : Fm1Pre::FastLd)
                  : m.store ? Fm1Pre::FastStX : Fm1Pre::FastLdX;
    }
    // Ruta cruda 32 ([++rB=rI] / [rB++=rI], execRaw): FastLdX / FastStX con MemPreR o MemPostR (el incremento rI se lee
    // antes del acceso en las dos). Salvo d == b (la ruta 32 escribe la base después del acceso; MemPreR antes) y el
    // almacén de la mitad alta (rD >> 16): jitOp. Medido con 12 notas: 37 M por jitOp en 4 s entre 14 firmwares
    const bool raw32 = l.pre.fast == Fm1Pre::FastExecRaw && l.pre.route == 32;
    if (raw32)
    {
        IdxInc m;
        if (! idxInc ((uint64_t) (uint32_t) l.raw, m) || m.high || m.d == m.b)
            return false;
        conv = l.pre;
        conv.fa = (uint8_t) m.b;
        conv.fb = (uint8_t) m.i;
        conv.fd = (uint8_t) m.d;
        conv.fw = m.w;
        conv.fsign = m.sign;
        conv.fsh = 0;
        conv.fsp = false;
        conv.fidx = false;
        conv.fsrc = Fm1Pre::SrcReg;
        conv.fcond = Fm1Pre::OpSet;
        conv.fmode = m.pre ? Fm1Pre::MemPreR : Fm1Pre::MemPostR;
        conv.fast = m.store ? Fm1Pre::FastStX : Fm1Pre::FastLdX;
    }
    const auto& p = raw1819 || raw32 ? conv : l.pre;
    const bool ldx = p.fast == Fm1Pre::FastLdX, stx = p.fast == Fm1Pre::FastStX;
    if (! jitRamOk || (p.fast != Fm1Pre::FastLd && p.fast != Fm1Pre::FastSt && ! ldx && ! stx) || (p.fw != 1 && p.fw != 2 && p.fw != 4))
        return false;
    if (stx && p.fcond > Fm1Pre::OpAndNot)
        return false;
    if (stx && (p.fcond == Fm1Pre::OpShl || p.fcond == Fm1Pre::OpShr || p.fcond == Fm1Pre::OpSar) && p.fsrc != Fm1Pre::SrcImm)
        return false;  // (los desplazamientos, solo con cuenta inmediata)
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    const auto R = [&] (int r) { return off (&regs[r & 15]); };
    const bool store = p.fast == Fm1Pre::FastSt || stx;
    // dirección -> eax; el incremento posterior -> edx (carga) o r8d (store); el registro que recibe la base nueva
    bool post = false, pre = false;
    uint32_t preAt = 0;
    const auto addImm = [&] (uint32_t v) { if (v != 0) { e.u8 (0x05); e.u32 (v); } };  // add eax, imm32
    const auto incImm = [&] (uint32_t v)
    {
        if (ldx) { e.u8 (0xba); e.u32 (v); }                                    // mov edx, imm32
        else { e.bytes ({ 0x41, 0xb8 }); e.u32 (v); }                           // mov r8d, imm32
    };
    const auto incReg = [&] (int r)
    {
        if (ldx) memOp (e, { 0x8b }, 2, R (r));                                  // mov edx, [r]
        else { e.bytes ({ 0x45, 0x8b, 0x84, 0x24 }); e.u32 (R (r)); }           // mov r8d, [r]
    };
    const auto idx = [&]
    {
        memOp (e, { 0x8b }, 0, R (p.fb));
        if (p.fsh != 0) e.bytes ({ 0xc1, 0xe0, p.fsh });                        // shl eax, fsh
        memOp (e, { 0x03 }, 0, R (p.fa));                                       // add eax, [ra]
    };
    if (! ldx && ! stx)
    {
        if (p.fsp) { memOp (e, { 0x8b }, 0, off (&sp)); e.u8 (0x05); e.u32 (p.fimm); }
        else if (p.fidx) idx();
        else { memOp (e, { 0x8b }, 0, R (p.fa)); addImm (p.fimm); }
    }
    else
    {
        auto mode = (Fm1Pre::MemMode) p.fmode;
        if (ldx && mode != Fm1Pre::MemPostImm && mode != Fm1Pre::MemPostR && mode != Fm1Pre::MemPreImm)
            mode = Fm1Pre::MemPreR;  // (el default de FastLdX en execFast)
        switch (mode)
        {
            case Fm1Pre::MemRImm:    memOp (e, { 0x8b }, 0, R (p.fa)); addImm (p.fimm); break;
            case Fm1Pre::MemSpImm:   memOp (e, { 0x8b }, 0, off (&sp)); addImm (p.fimm); break;
            case Fm1Pre::MemSp:      memOp (e, { 0x8b }, 0, off (&sp)); break;
            case Fm1Pre::MemRR:
            case Fm1Pre::MemRRShl:   idx(); break;
            case Fm1Pre::MemPostImm: memOp (e, { 0x8b }, 0, R (p.fa)); incImm (p.fimm); post = true; break;
            case Fm1Pre::MemPostR:   memOp (e, { 0x8b }, 0, R (p.fa)); incReg (p.fb); post = true; break;
            case Fm1Pre::MemPreImm:  memOp (e, { 0x8b }, 0, R (p.fa)); addImm (p.fimm); pre = true; preAt = R (p.fa); break;
            case Fm1Pre::MemPreR:    memOp (e, { 0x8b }, 0, R (p.fa)); memOp (e, { 0x03 }, 0, R (p.fb)); pre = true; preAt = R (p.fa); break;
            default:                 memOp (e, { 0x8b }, 0, off (&sp)); e.bytes ({ 0x83, 0xe8, 0x04 }); pre = true; preAt = off (&sp); break;  // sp -= 4
        }
    }
    const auto preUpdate = [&] { if (pre) memOp (e, { 0x89 }, 0, preAt); };  // mov [base], eax (la dirección)
    const auto postUpdate = [&]
    {
        if (! post) return;
        if (ldx) memOp (e, { 0x01 }, 2, R (p.fa));                               // add [ra], edx
        else { e.bytes ({ 0x45, 0x01, 0x84, 0x24 }); e.u32 (R (p.fa)); }        // add [ra], r8d
    };
    const auto loadAt = [&] (bool sign)  // eax = [r11 + rcx], con el ancho y la extensión de ldW
    {
        if (p.fw == 4) e.bytes ({ 0x41, 0x8b, 0x04, 0x0b });                                         // mov eax, [r11 + rcx]
        else if (p.fw == 2) e.bytes ({ 0x41, 0x0f, (uint8_t) (sign ? 0xbf : 0xb7), 0x04, 0x0b });   // movsx/movzx eax, word
        else e.bytes ({ 0x41, 0x0f, (uint8_t) (sign ? 0xbe : 0xb6), 0x04, 0x0b });                   // movsx/movzx eax, byte
    };
    std::vector<size_t> slow;
    const auto jcc = [&] (uint8_t cc) { e.bytes ({ 0x0f, cc }); slow.push_back (e.pos()); e.u32 (0); };
    e.bytes ({ 0x89, 0xc1 });                                       // mov ecx, eax
    e.bytes ({ 0x81, 0xe9 }); e.u32 (jitRam.base);                  // sub ecx, base
    e.bytes ({ 0x81, 0xf9 }); e.u32 (jitRam.size - 4);              // cmp ecx, size - 4
    // (una carga fuera de la RAM prueba antes la XIP: tablas constantes de la flash)
    size_t toXip = 0;
    if (! store && jitXipOk)
    {
        e.bytes ({ 0x0f, 0x87 });                                   // ja XIP
        toXip = e.pos();
        e.u32 (0);
    }
    else
        jcc (0x87);                                                 // ja lenta
    if (p.fw == 2 && store)
    {
        e.bytes ({ 0xa8, 0x01 });                                   // test al, 1
        jcc (0x85);                                                 // jnz lenta (media impar: Soc lo hace por palabra)
    }
    if (p.fw == 2 && ! store)
        e.bytes ({ 0x83, 0xe1, 0xfe });                             // and ecx, ~1
    e.bytes ({ 0x49, 0xbb }); e.u64 ((uint64_t) (uintptr_t) jitRam.data);  // mov r11, RAM
    if (store)
    {
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.code);  // mov r10, marcas de código
        e.bytes ({ 0x89, 0xca, 0xc1, 0xea, 0x02 });                 // mov edx, ecx; shr edx, 2
        e.bytes ({ 0x41, 0x80, 0x3c, 0x12, 0x00 });                 // cmp byte [r10 + rdx], 0
        jcc (0x85);                                                 // jne lenta (código: Ram::wrote cuenta)
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.log);   // mov r10, &Ram::log
        e.bytes ({ 0x49, 0x83, 0x3a, 0x00 });                       // cmp qword [r10], 0
        jcc (0x85);                                                 // jne lenta (se apuntan escrituras)
        preUpdate();
        // el valor -> edx
        if (stx && p.fsrc == Fm1Pre::SrcRets) memOp (e, { 0x8b }, 2, off (&rets));          // mov edx, [rets]
        else if (stx && p.fsrc == Fm1Pre::SrcImm) { e.u8 (0xba); e.u32 ((uint32_t) p.foff); }  // mov edx, imm32
        else memOp (e, { 0x8b }, 2, R (p.fd));                                              // mov edx, [rd]
        if (stx && p.fcond != Fm1Pre::OpSet)
        {
            // lectura-modificación-escritura: ldW sin signo en la misma dirección (la media, par)
            loadAt (false);
            switch (p.fcond)
            {
                case Fm1Pre::OpOr:  e.bytes ({ 0x09, 0xd0 }); break;  // or eax, edx
                case Fm1Pre::OpAnd: e.bytes ({ 0x21, 0xd0 }); break;  // and eax, edx
                case Fm1Pre::OpXor: e.bytes ({ 0x31, 0xd0 }); break;  // xor eax, edx
                case Fm1Pre::OpAdd: e.bytes ({ 0x01, 0xd0 }); break;  // add eax, edx
                case Fm1Pre::OpShl: e.bytes ({ 0xc1, 0xe0, (uint8_t) (p.foff & 31) }); break;  // shl eax, n
                case Fm1Pre::OpShr: e.bytes ({ 0xc1, 0xe8, (uint8_t) (p.foff & 31) }); break;  // shr eax, n
                case Fm1Pre::OpSar: e.bytes ({ 0xc1, 0xf8, (uint8_t) (p.foff & 31) }); break;  // sar eax, n
                case Fm1Pre::OpAndNot: e.bytes ({ 0xf7, 0xd2, 0x21, 0xd0 }); break;            // not edx; and eax, edx
                default:            e.bytes ({ 0x29, 0xd0 }); break;  // sub eax, edx
            }
            e.bytes ({ 0x89, 0xc2 });                               // mov edx, eax
        }
        if (p.fw == 4) e.bytes ({ 0x41, 0x89, 0x14, 0x0b });        // mov [r11 + rcx], edx
        else if (p.fw == 2) e.bytes ({ 0x66, 0x41, 0x89, 0x14, 0x0b });
        else e.bytes ({ 0x41, 0x88, 0x14, 0x0b });
    }
    else
    {
        preUpdate();
        loadAt (p.fsign);
        memOp (e, { 0x89 }, 0, R (p.fd));                           // mov [rd], eax
    }
    postUpdate();
    e.u8 (0xe9);                                                    // jmp sigue
    const auto cont = e.pos();
    e.u32 (0);
    size_t cont2 = 0;
    if (toXip != 0)
    {
        // carga de la XIP, como Soc::read32 / read16 / read8 (palabra en cualquier dirección con 4 bytes dentro; media
        // en addr & ~1; byte): eax sigue con la dirección
        e.patch32 (toXip, (uint32_t) (e.pos() - (toXip + 4)));
        e.bytes ({ 0x89, 0xc1 });                                   // mov ecx, eax
        e.bytes ({ 0x81, 0xe9 }); e.u32 (jitXip.base);              // sub ecx, base
        e.bytes ({ 0x81, 0xf9 }); e.u32 (jitXip.size - 4);          // cmp ecx, size - 4
        jcc (0x87);                                                 // ja lenta
        if (p.fw == 2)
            e.bytes ({ 0x83, 0xe1, 0xfe });                         // and ecx, ~1
        e.bytes ({ 0x49, 0xbb }); e.u64 ((uint64_t) (uintptr_t) jitXip.data);  // mov r11, XIP
        preUpdate();
        loadAt (p.fsign);
        memOp (e, { 0x89 }, 0, R (p.fd));                           // mov [rd], eax
        postUpdate();
        e.u8 (0xe9);                                                // jmp sigue
        cont2 = e.pos();
        e.u32 (0);
    }
    // (sin actualización de la base ni línea convertida: la ruta lenta ligera, con la dirección de eax)
    jitSlow (e, l, j, pend, pendPc, exits, slow, { cont, cont2 }, ! pre && ! post && ! raw1819 && ! raw32);
    return true;
}

// La ruta lenta de jitMem / jitList: los saltos de slow llegan aquí; lo pendiente se apunta, jitOp hace la instrucción
// entera y, si sigue el bloque, se vuelve a la cuenta de la ruta rápida; conts: los jmp de la ruta rápida (0: ninguno)
void Cpu::jitSlow (Emitter& e, const Line& l, uint32_t j, uint32_t pend, uint32_t pendPc, std::vector<size_t>& exits,
                   const std::vector<size_t>& slow, std::initializer_list<size_t> conts, bool memSlow)
{
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    const auto slowAt = e.pos();
    for (const auto x : slow)
        e.patch32 (x, (uint32_t) (slowAt - (x + 4)));
    if (memSlow)
    {
        // (la dirección, en eax en todos los saltos a la lenta: cuarto / cuarto argumento de jitMemSlow)
#if defined(_WIN32)
        e.bytes ({ 0x41, 0x89, 0xc1 });  // mov r9d, eax
#else
        e.bytes ({ 0x89, 0xc1 });        // mov ecx, eax
#endif
    }
    if (pend > 0)
    {
        memOp (e, { 0x81 }, 0, off (&insnCount), true); e.u32 (pend);  // add qword [insnCount], pend
        memOp (e, { 0xc7 }, 0, off (&holdIrq)); e.u32 (0);              // mov dword [holdIrq], 0
        memOp (e, { 0xc7 }, 0, off (&pc)); e.u32 (pendPc);              // mov dword [pc], siguiente
    }
    else
    {
        memOp (e, { 0xc7 }, 0, off (&pc)); e.u32 (l.pc);                // (pc ya es el de esta si no hay pendientes)
    }
#if defined(_WIN32)
    e.bytes ({ 0x48, 0x89, 0xd9 });  // mov rcx, rbx
    e.u8 (0xba); e.u32 (j);          // mov edx, j
    e.bytes ({ 0x49, 0xb8 });        // mov r8, línea
#else
    e.bytes ({ 0x48, 0x89, 0xdf });  // mov rdi, rbx
    e.u8 (0xbe); e.u32 (j);          // mov esi, j
    e.bytes ({ 0x48, 0xba });        // mov rdx, línea
#endif
    e.u64 ((uint64_t) (uintptr_t) &l);
    e.bytes ({ 0x48, 0xb8 });        // mov rax, jitOp (o jitMemSlow)
    e.u64 (memSlow ? (uint64_t) (uintptr_t) &Cpu::jitMemSlow : (uint64_t) (uintptr_t) &Cpu::jitOp);
    e.bytes ({ 0xff, 0xd0 });        // call rax
    e.bytes ({ 0x85, 0xc0 });        // test eax, eax
    e.bytes ({ 0x0f, 0x85 });        // jnz salida
    exits.push_back (e.pos());
    e.u32 (0);
    // sigue el bloque: otra vez pendientes (esta incluida), como en la ruta rápida
    memOp (e, { 0x81 }, 5, off (&insnCount), true); e.u32 (pend + 1);  // sub qword [insnCount], pend + 1
    for (const auto c : conts)
        if (c != 0)
            e.patch32 (c, (uint32_t) (e.pos() - (c + 4)));
}

// [--sp] = {R*N} (FastPushList), [--sp] = {rets, R*N} (FastPushRets) y {R*N} = [sp++] (FastPopList) con la RAM en línea,
// como su caso en execFast con Soc::read32 / write32 palabra a palabra: en la pila, de la dirección menor a la mayor, los
// registros de menor a mayor índice y, en FastPushRets, rets arriba. Solo con sp alineado y todas las palabras en la RAM;
// al guardar, además, ninguna marcada como código ni apuntado de escrituras (como jitMem). Lo demás, la ruta lenta
bool Cpu::jitList (Emitter& e, const Line& l, uint32_t j, uint32_t pend, uint32_t pendPc, std::vector<size_t>& exits)
{
    const auto& p = l.pre;
    const bool push = p.fast != Fm1Pre::FastPopList, withRets = p.fast == Fm1Pre::FastPushRets;
    std::vector<uint32_t> slots;  // desplazamientos en el objeto, de la dirección menor a la mayor
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    for (int i = 0; i < 16; ++i)
        if (((p.fimm >> i) & 1) != 0)
            slots.push_back (off (&regs[i]));
    if (withRets)
        slots.push_back (off (&rets));
    const auto bytes = (uint32_t) (4 * slots.size());
    if (! jitRamOk || slots.empty() || bytes > jitRam.size)
        return false;
    std::vector<size_t> slow;
    const auto jcc = [&] (uint8_t cc) { e.bytes ({ 0x0f, cc }); slow.push_back (e.pos()); e.u32 (0); };
    memOp (e, { 0x8b }, 0, off (&sp));                              // mov eax, [sp]
    if (push)
    {
        e.u8 (0x2d); e.u32 (bytes);                                 // sub eax, bytes (la dirección menor: el sp nuevo)
    }
    e.bytes ({ 0xa8, 0x03 });                                       // test al, 3
    jcc (0x85);                                                     // jnz lenta
    e.bytes ({ 0x89, 0xc1 });                                       // mov ecx, eax
    e.bytes ({ 0x81, 0xe9 }); e.u32 (jitRam.base);                  // sub ecx, base
    e.bytes ({ 0x81, 0xf9 }); e.u32 (jitRam.size - bytes);          // cmp ecx, size - bytes
    jcc (0x87);                                                     // ja lenta
    e.bytes ({ 0x49, 0xbb }); e.u64 ((uint64_t) (uintptr_t) jitRam.data);  // mov r11, RAM
    if (push)
    {
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.code);  // mov r10, marcas de código
        e.bytes ({ 0x89, 0xca, 0xc1, 0xea, 0x02 });                 // mov edx, ecx; shr edx, 2
        for (size_t k = 0; k < slots.size(); ++k)
        {
            e.bytes ({ 0x41, 0x80, 0x7c, 0x12, (uint8_t) k, 0x00 });  // cmp byte [r10 + rdx + k], 0
            jcc (0x85);                                                // jne lenta
        }
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.log);   // mov r10, &Ram::log
        e.bytes ({ 0x49, 0x83, 0x3a, 0x00 });                       // cmp qword [r10], 0
        jcc (0x85);                                                 // jne lenta
        for (size_t k = 0; k < slots.size(); ++k)
        {
            memOp (e, { 0x8b }, 2, slots[k]);                                       // mov edx, [registro]
            e.bytes ({ 0x41, 0x89, 0x54, 0x0b, (uint8_t) (4 * k) });                // mov [r11 + rcx + 4k], edx
        }
        memOp (e, { 0x89 }, 0, off (&sp));                          // mov [sp], eax
    }
    else
    {
        for (size_t k = 0; k < slots.size(); ++k)
        {
            e.bytes ({ 0x41, 0x8b, 0x54, 0x0b, (uint8_t) (4 * k) });                // mov edx, [r11 + rcx + 4k]
            memOp (e, { 0x89 }, 2, slots[k]);                                       // mov [registro], edx
        }
        e.u8 (0x05); e.u32 (bytes);                                 // add eax, bytes
        memOp (e, { 0x89 }, 0, off (&sp));                          // mov [sp], eax
    }
    e.u8 (0xe9);                                                    // jmp sigue
    const auto cont = e.pos();
    e.u32 (0);
    jitSlow (e, l, j, pend, pendPc, exits, slow, { cont });
    return true;
}

// FastBlock con la RAM en línea, como su caso en execFast: la dirección de partida desde la base (menos 4n hacia abajo),
// alineada y dentro de la RAM; en un store, sin palabras de código ni registro de escrituras (como jitList); los registros
// de la máscara de menor a mayor y, con wb, la base nueva al final. Si no, jitOp (jitSlow)
bool Cpu::jitBlock (Emitter& e, const Line& l, uint32_t j, uint32_t pend, uint32_t pendPc, std::vector<size_t>& exits)
{
    const auto& p = l.pre;
    const bool store = (p.fcond & 1) != 0, wb = (p.fcond & 2) != 0, down = (p.fcond & 4) != 0;
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    std::vector<uint32_t> slots;
    for (int i = 0; i < 16; ++i)
        if (((p.fimm >> i) & 1) != 0)
            slots.push_back (off (&regs[i]));
    const auto bytes = (uint32_t) (4 * slots.size());
    if (! jitRamOk || slots.empty() || bytes > jitRam.size)
        return false;
    const auto baseOff = off (&regs[p.fa & 15]);
    std::vector<size_t> slow;
    const auto jcc = [&] (uint8_t cc) { e.bytes ({ 0x0f, cc }); slow.push_back (e.pos()); e.u32 (0); };
    memOp (e, { 0x8b }, 0, baseOff);                                // mov eax, [base]
    if (down)
    {
        e.u8 (0x2d); e.u32 (bytes);                                 // sub eax, bytes (la dirección de partida)
    }
    e.bytes ({ 0xa8, 0x03 });                                       // test al, 3
    jcc (0x85);                                                     // jnz lenta
    e.bytes ({ 0x89, 0xc1 });                                       // mov ecx, eax
    e.bytes ({ 0x81, 0xe9 }); e.u32 (jitRam.base);                  // sub ecx, base
    e.bytes ({ 0x81, 0xf9 }); e.u32 (jitRam.size - bytes);          // cmp ecx, size - bytes
    jcc (0x87);                                                     // ja lenta
    e.bytes ({ 0x49, 0xbb }); e.u64 ((uint64_t) (uintptr_t) jitRam.data);  // mov r11, RAM
    if (store)
    {
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.code);  // mov r10, marcas de código
        e.bytes ({ 0x89, 0xca, 0xc1, 0xea, 0x02 });                 // mov edx, ecx; shr edx, 2
        for (size_t k = 0; k < slots.size(); ++k)
        {
            e.bytes ({ 0x41, 0x80, 0x7c, 0x12, (uint8_t) k, 0x00 });  // cmp byte [r10 + rdx + k], 0
            jcc (0x85);                                                // jne lenta
        }
        e.bytes ({ 0x49, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitRam.log);   // mov r10, &Ram::log
        e.bytes ({ 0x49, 0x83, 0x3a, 0x00 });                       // cmp qword [r10], 0
        jcc (0x85);                                                 // jne lenta
        for (size_t k = 0; k < slots.size(); ++k)
        {
            memOp (e, { 0x8b }, 2, slots[k]);                                       // mov edx, [registro]
            e.bytes ({ 0x41, 0x89, 0x54, 0x0b, (uint8_t) (4 * k) });                // mov [r11 + rcx + 4k], edx
        }
    }
    else
        for (size_t k = 0; k < slots.size(); ++k)
        {
            e.bytes ({ 0x41, 0x8b, 0x54, 0x0b, (uint8_t) (4 * k) });                // mov edx, [r11 + rcx + 4k]
            memOp (e, { 0x89 }, 2, slots[k]);                                       // mov [registro], edx
        }
    if (wb)
    {
        if (! down)
        {
            e.u8 (0x05); e.u32 (bytes);                             // add eax, bytes (la dirección tras la última)
        }
        memOp (e, { 0x89 }, 0, baseOff);                            // mov [base], eax
    }
    e.u8 (0xe9);                                                    // jmp sigue
    const auto cont = e.pos();
    e.u32 (0);
    jitSlow (e, l, j, pend, pendPc, exits, slow, { cont });
    return true;
}

// pc = [sp++] (FastPopPc; medido con 12 notas: 20 M por jitOp en 4 s entre 17 firmwares) y
// {pc, R*N} = [sp++] (FastPopRetPc, ruta 28) al final del bloque, como su caso en execFast y finish: los registros de la
// máscara de menor a mayor, luego pc, desde la RAM interna con sp alineado; si no, jitOp (jitSlow). Medido, Melodee con 12
// notas: 13,4 M por jitOp en 4 s (el 27 % de lo que hacía por jitOp)
bool Cpu::jitPopRet (Emitter& e, const Line& l, uint32_t j, uint32_t pend, uint32_t pendPc, std::vector<size_t>& exits)
{
    const auto& p = l.pre;
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    std::vector<uint32_t> slots;  // desplazamientos en el objeto, de la dirección menor a la mayor (pc la última)
    for (int i = 0; i < 16 && p.fast == Fm1Pre::FastPopRetPc; ++i)  // (pc = [sp++], FastPopPc: solo pc)
        if (((p.fimm >> i) & 1) != 0)
            slots.push_back (off (&regs[i]));
    slots.push_back (off (&pc));
    const auto bytes = (uint32_t) (4 * slots.size());
    if (! jitRamOk || bytes > jitRam.size || 4 * slots.size() > 124)
        return false;
    std::vector<size_t> slow;
    const auto jcc = [&] (uint8_t cc) { e.bytes ({ 0x0f, cc }); slow.push_back (e.pos()); e.u32 (0); };
    memOp (e, { 0x8b }, 0, off (&sp));                              // mov eax, [sp]
    e.bytes ({ 0xa8, 0x03 });                                       // test al, 3
    jcc (0x85);                                                     // jnz lenta
    e.bytes ({ 0x89, 0xc1 });                                       // mov ecx, eax
    e.bytes ({ 0x81, 0xe9 }); e.u32 (jitRam.base);                  // sub ecx, base
    e.bytes ({ 0x81, 0xf9 }); e.u32 (jitRam.size - bytes);          // cmp ecx, size - bytes
    jcc (0x87);                                                     // ja lenta
    e.bytes ({ 0x49, 0xbb }); e.u64 ((uint64_t) (uintptr_t) jitRam.data);  // mov r11, RAM
    for (size_t k = 0; k < slots.size(); ++k)
    {
        e.bytes ({ 0x41, 0x8b, 0x54, 0x0b, (uint8_t) (4 * k) });                // mov edx, [r11 + rcx + 4k]
        memOp (e, { 0x89 }, 2, slots[k]);                                       // mov [registro / pc], edx
    }
    e.u8 (0x05); e.u32 (bytes);                                     // add eax, bytes
    memOp (e, { 0x89 }, 0, off (&sp));                              // mov [sp], eax
    e.u8 (0xe9);                                                    // jmp sigue
    const auto cont = e.pos();
    e.u32 (0);
    // la lenta: jitOp la hace entera (pc incluido) y deja insnCount como antes de las pendientes; las dos siguen aquí
    jitSlow (e, l, j, pend, pendPc, exits, slow, { cont });
    memOp (e, { 0x81 }, 0, off (&insnCount), true); e.u32 (pend + 1);  // add qword [insnCount], pend + 1
    memOp (e, { 0xc7 }, 0, off (&holdIrq)); e.u32 (0);                // mov dword [holdIrq], 0
    return true;
}

// El salto que cierra un bloque (FastBrI, FastBrR, FastDecBr, FastGoto, FastCall, FastRts, FastCallR), como su caso en execFast y
// finish: lo pendiente más esta instrucción apuntados, el pc de destino o el siguiente, y loopHint donde execFast lo pone
bool Cpu::jitBranch (Emitter& e, const Line& l, uint32_t pend)
{
    const auto& p = l.pre;
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    const auto R = [&] (int r) { return off (&regs[r & 15]); };
    const auto nextPc = l.pc + l.len;
    const auto target = (uint32_t) ((int64_t) nextPc + p.foff);
    const bool cond = p.fast == Fm1Pre::FastBrI || p.fast == Fm1Pre::FastBrR || p.fast == Fm1Pre::FastDecBr;
    const bool bit = p.fast == Fm1Pre::FastBitBr;
    uint8_t jcc = 0;  // jcc de x86 tras cmp a, b (o test, en BitBr; o ucomiss, en coma flotante)
    bool fl = false, swap = false;
    int fEq = 0;      // 1: == (jp antes, al no tomado); 2: != (jp antes, al tomado)
    if (cond && (jcc = jccOf ((Cond) p.fcond)) == 0)
    {
        // coma flotante (fcond): ucomiss a, b deja CF = ZF = 1 si no están ordenados, así que ja / jae (CF = 0) son las
        // ordenadas > y >= (falso con NaN) y jbe / jb sus negaciones (cierto con NaN); < y <= con los operandos
        // cambiados. Medido con 12 notas: ~30 M por jitOp en 4 s entre 7 firmwares. == salta con ZF = 1 y PF = 0 (jp por
        // encima de je); != (no ordenada), con PF = 1 o ZF = 0 (jp y jne al mismo destino): 0,3 M en 4 s entre 5
        if (p.fast == Fm1Pre::FastDecBr)
            return false;
        switch ((Cond) p.fcond)
        {
            case Cond::FGt:  jcc = 0x87; break;
            case Cond::FUle: jcc = 0x86; break;
            case Cond::FGe:  jcc = 0x83; break;
            case Cond::FUlt: jcc = 0x82; break;
            case Cond::FLt:  jcc = 0x87; swap = true; break;
            case Cond::FUge: jcc = 0x86; swap = true; break;
            case Cond::FLe:  jcc = 0x83; swap = true; break;
            case Cond::FUgt: jcc = 0x82; swap = true; break;
            case Cond::FEq:  jcc = 0x84; fEq = 1; break;
            case Cond::FUne: jcc = 0x85; fEq = 2; break;
            default:         return false;
        }
        fl = true;
    }
    else if (bit)
        jcc = p.fcond != 0 ? 0x85 : 0x84;  // salta si ((a & m) != 0) == (fcond != 0)
    else if (! cond && p.fast != Fm1Pre::FastGoto && p.fast != Fm1Pre::FastCall && p.fast != Fm1Pre::FastRts
             && p.fast != Fm1Pre::FastCallR)
        return false;
    memOp (e, { 0x81 }, 0, off (&insnCount), true); e.u32 (pend + 1);  // add qword [insnCount], pend + 1
    memOp (e, { 0xc7 }, 0, off (&holdIrq)); e.u32 (0);                // mov dword [holdIrq], 0
    const auto setPc = [&] (uint32_t v) { memOp (e, { 0xc7 }, 0, off (&pc)); e.u32 (v); };
    switch (p.fast)
    {
        case Fm1Pre::FastGoto: setPc (target); return true;
        case Fm1Pre::FastCall:
            memOp (e, { 0xc7 }, 0, off (&rets)); e.u32 (nextPc);  // rets = siguiente
            setPc (target);
            return true;
        case Fm1Pre::FastRts:
            memOp (e, { 0x8b }, 0, off (&rets));                   // mov eax, [rets]
            memOp (e, { 0x89 }, 0, off (&pc));                     // mov [pc], eax
            return true;
        case Fm1Pre::FastCallR:
            // call R: el destino antes de escribir rets (R puede ser cualquiera; rets no es un registro de regs)
            memOp (e, { 0x8b }, 0, R (p.fa));                      // mov eax, [ra]
            memOp (e, { 0xc7 }, 0, off (&rets)); e.u32 (nextPc);  // rets = siguiente
            memOp (e, { 0x89 }, 0, off (&pc));                     // mov [pc], eax
            return true;
        default: break;
    }
    if (p.fast == Fm1Pre::FastDecBr)
    {
        memOp (e, { 0x81 }, 5, R (p.fa)); e.u32 (1);              // sub dword [ra], 1
    }
    if (bit)
    {
        // m: el registro fb, el inmediato o 1 << (fb & 31), según fmode (execFast)
        if (p.fmode == Fm1Pre::RhsImm)
        {
            memOp (e, { 0xf7 }, 0, R (p.fa)); e.u32 (p.fimm);       // test dword [ra], imm32
        }
        else
        {
            if (p.fmode == Fm1Pre::RhsReg)
                memOp (e, { 0x8b }, 0, R (p.fb));                  // mov eax, [rb]
            else
            {
                memOp (e, { 0x8b }, 1, R (p.fb));                  // mov ecx, [rb]
                e.bytes ({ 0xb8, 1, 0, 0, 0, 0xd3, 0xe0 });        // mov eax, 1; shl eax, cl
            }
            memOp (e, { 0x85 }, 0, R (p.fa));                      // test [ra], eax
        }
    }
    else if (fl)
    {
        e.bytes ({ 0x66, 0x41, 0x0f, 0x6e, 0x84, 0x24 }); e.u32 (R (p.fa));        // movd xmm0, [ra]
        if (p.fast == Fm1Pre::FastBrR)
        {
            e.bytes ({ 0x66, 0x41, 0x0f, 0x6e, 0x8c, 0x24 }); e.u32 (R (p.fb));    // movd xmm1, [rb]
        }
        else
        {
            e.u8 (0xb8); e.u32 (p.fimm);                                            // mov eax, imm32
            e.bytes ({ 0x66, 0x0f, 0x6e, 0xc8 });                                   // movd xmm1, eax
        }
        e.bytes ({ 0x0f, 0x2e, (uint8_t) (swap ? 0xc8 : 0xc1) });                   // ucomiss xmm0, xmm1 (o xmm1, xmm0)
    }
    else if (p.fast == Fm1Pre::FastBrR)
    {
        memOp (e, { 0x8b }, 0, R (p.fa));                          // mov eax, [ra]
        memOp (e, { 0x3b }, 0, R (p.fb));                          // cmp eax, [rb]
    }
    else
    {
        memOp (e, { 0x81 }, 7, R (p.fa)); e.u32 (p.fimm);         // cmp dword [ra], imm32
    }
    size_t takenP = SIZE_MAX;
    if (fEq == 1)
        e.bytes ({ 0x7a, 0x06 });                                   // jp +6 (sobre el je: no ordenados, no tomado)
    else if (fEq == 2)
    {
        e.bytes ({ 0x0f, 0x8a });                                   // jp tomado (no ordenados)
        takenP = e.pos();
        e.u32 (0);
    }
    e.bytes ({ 0x0f, jcc });                                        // jcc tomado
    const auto taken = e.pos();
    e.u32 (0);
    setPc (nextPc);
    e.u8 (0xe9);                                                   // jmp fin
    const auto end = e.pos();
    e.u32 (0);
    e.patch32 (taken, (uint32_t) (e.pos() - (taken + 4)));
    if (takenP != SIZE_MAX)
        e.patch32 (takenP, (uint32_t) (e.pos() - (takenP + 4)));
    setPc (target);
    // loopHint, como execFast: "!=" hacia atrás y "<" hacia atrás hasta 32 B (BrI); "<" hacia atrás corto, hasta 16 B (BrR)
    const bool hint = (p.fast == Fm1Pre::FastBrI && p.foff < 0
                       && ((Cond) p.fcond == Cond::Ne
                           || (p.foff >= -32 && ((Cond) p.fcond == Cond::LtU || (Cond) p.fcond == Cond::LtS))))
                   || (p.fast == Fm1Pre::FastBrR && p.foff < 0 && p.foff >= -16
                       && ((Cond) p.fcond == Cond::LtU || (Cond) p.fcond == Cond::LtS));
    if (hint)
    {
        memOp (e, { 0xc7 }, 0, off (&loopHint)); e.u32 (target);
    }
    e.patch32 (end, (uint32_t) (e.pos() - (end + 4)));
    return true;
}

// El código de un bloque: prólogo, cada instrucción en nativo (jitNative) o como llamada a jitOp, epílogo
size_t Cpu::jitEmit (Emitter& e, const std::vector<const Line*>& lines, bool inRam, uint64_t slotMask, std::vector<JitLink*>& links)
{
    static_assert (offsetof (JitCtx, why) < 128 && offsetof (JitCtx, irqWatch) < 128, "JitCtx: desplazamientos de 8 bits");
    const auto off = [this] (const void* f) { return (uint32_t) ((const uint8_t*) f - (const uint8_t*) this); };
    const auto insnOff = off (&insnCount), holdOff = off (&holdIrq), pcOff = off (&pc);
    const auto C = [] (size_t o) { return (uint8_t) o; };  // desplazamiento en JitCtx (disp8 sobre rbx)
    const auto n = (uint32_t) lines.size();
    const uint32_t first = lines.front()->pc, last = lines.back()->pc, span = last - first;
    std::vector<size_t> exits;   // saltos al epílogo (rel32)
    const auto toEpilogue = [&] (std::initializer_list<uint8_t> jcc) { e.bytes (jcc); exits.push_back (e.pos()); e.u32 (0); };
    // la caché de eax de jitNative, solo con este emisor y mientras dura
    struct EaxScope
    {
        Cpu& c;
        EaxScope (Cpu& cc, const Emitter& em) : c (cc) { c.jitEaxEm = &em; c.jitEaxAt = SIZE_MAX; }
        ~EaxScope() { c.jitEaxEm = nullptr; }
    } eaxScope { *this, e };

    // entrada desde C++
    e.bytes ({ 0x53 });                    // push rbx
    e.bytes ({ 0x41, 0x54 });              // push r12
    e.bytes ({ 0x48, 0x83, 0xec, 0x28 });  // sub rsp, 40 (sombra de 32 B de Windows; pila alineada a 16)
#if defined(_WIN32)
    e.bytes ({ 0x48, 0x89, 0xcb });        // mov rbx, rcx
#else
    e.bytes ({ 0x48, 0x89, 0xfb });        // mov rbx, rdi
#endif
    e.bytes ({ 0x4c, 0x8b, 0x23 });        // mov r12, [rbx] (JitCtx::cpu)
    e.u8 (0xe9);                           // jmp cuerpo
    const auto toBody = e.pos();
    e.u32 (0);

    // entrada encadenada (desde otro bloque, en el mismo marco): lo que la ráfaga miraría antes de cada instrucción del
    // bloque; si algo no vale, al epílogo (el bloque anterior ya dejó pc, done y el ciclo)
    const auto entryB = e.pos();
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 1 });      // mov byte [why], 1 (si no pasa las comprobaciones)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });         // mov eax, [base]
    e.u8 (0x05); e.u32 (n);                                         // add eax, n
    e.bytes ({ 0x3b, 0x43, C (offsetof (JitCtx, budget)) });       // cmp eax, [budget]
    toEpilogue ({ 0x0f, 0x87 });                                    // ja
    // las comprobaciones fijas de la cadena, solo si este bloque no las pasó ya en esta época (Cpu::jitEpoch)
    jitEpochSlots.push_back (0);
    const auto epochSlot = (uint64_t) (uintptr_t) &jitEpochSlots.back();
    e.bytes ({ 0x49, 0x8b, 0x84, 0x24 }); e.u32 (off (&jitEpoch));  // mov rax, [jitEpoch]
    e.bytes ({ 0x48, 0xb9 }); e.u64 (epochSlot);                    // mov rcx, hueco del bloque
    e.bytes ({ 0x48, 0x3b, 0x01 });                                 // cmp rax, [rcx]
    e.bytes ({ 0x0f, 0x84 });                                       // je pasadas
    const auto toPassed = e.pos();
    e.u32 (0);
    // el bloque dentro de una de las ventanas de pc (las guardas: como pcEnter en la ráfaga)
    // (why: cada grupo de comprobaciones apunta el suyo al empezar; los saltos cortos de un grupo caen al principio del
    // siguiente, que es donde va su apunte)
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 11 });     // mov byte [why], 11 (ventanas)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, win)) });          // mov eax, [win0 bajo]      (3)
    e.u8 (0x3d); e.u32 (first);                                     // cmp eax, primero          (5)
    e.bytes ({ 0x77, 0x0a });                                       // ja ventana 1              (2)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, win) + 4) });      // mov eax, [win0 alto]      (3)
    e.u8 (0x3d); e.u32 (last);                                      // cmp eax, último           (5)
    e.bytes ({ 0x73, 0x1c });                                       // jae dentro (salta 28)     (2)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, win) + 8) });      // mov eax, [win1 bajo]      (3)
    e.u8 (0x3d); e.u32 (first);                                     //                           (5)
    toEpilogue ({ 0x0f, 0x87 });                                    // ja fuera                  (6)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, win) + 12) });     // mov eax, [win1 alto]      (3)
    e.u8 (0x3d); e.u32 (last);                                      //                           (5)
    toEpilogue ({ 0x0f, 0x82 });                                    // jb fuera                  (6)
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 12 });     // mov byte [why], 12 (stopA / stopB)
    for (const auto f : { offsetof (JitCtx, stopA), offsetof (JitCtx, stopB) })
    {
        e.bytes ({ 0x8b, 0x43, C (f) });                            // mov eax, [stop]
        e.u8 (0x2d); e.u32 (first);                                 // sub eax, primer pc
        e.u8 (0x3d); e.u32 (span);                                  // cmp eax, último - primero
        toEpilogue ({ 0x0f, 0x86 });                                // jbe (dentro del bloque)
    }
    // [avoidLo, avoidHi] solapa [primero, último]?
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 13 });     // mov byte [why], 13 (avoid)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, avoidLo)) });      // mov eax, [avoidLo]
    e.u8 (0x3d); e.u32 (last);                                      // cmp eax, último
    e.bytes ({ 0x77, 0x0e });                                       // ja +14 (no solapa)
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, avoidHi)) });      // mov eax, [avoidHi]   (3)
    e.u8 (0x3d); e.u32 (first);                                     // cmp eax, primero     (5)
    toEpilogue ({ 0x0f, 0x83 });                                    // jae                  (6)
    // pasadas: la época, en el hueco del bloque
    e.bytes ({ 0x49, 0x8b, 0x84, 0x24 }); e.u32 (off (&jitEpoch));  // mov rax, [jitEpoch]
    e.bytes ({ 0x48, 0xb9 }); e.u64 (epochSlot);                    // mov rcx, hueco del bloque
    e.bytes ({ 0x48, 0x89, 0x01 });                                 // mov [rcx], rax
    e.patch32 (toPassed, (uint32_t) (e.pos() - (toPassed + 4)));
    // con el salto de bucles: loopHint (lo cambian los saltos de la cadena) dentro del bloque
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 14 });     // mov byte [why], 14 (loopHint)
    e.bytes ({ 0x80, 0x7b, C (offsetof (JitCtx, loopEnabled)), 0 });  // cmp byte [loopEnabled], 0
    e.bytes ({ 0x74, 0x00 });                                       // je fin de bucles
    const auto skipLoops = e.pos();
    memOp (e, { 0x8b }, 0, off (&loopHint));                        // mov eax, [loopHint]
    e.bytes ({ 0x89, 0xc1 });                                       // mov ecx, eax
    e.u8 (0x2d); e.u32 (first);
    e.u8 (0x3d); e.u32 (span);
    e.bytes ({ 0x77, 0x17 });                                       // ja fuera del bloque (23 bytes)
    // dentro: solo si no está entre los no contados (Cpu::counted: notCounted[(pc >> 1) & 4095] != pc)
    static_assert (Cpu::kNotCounted == 4096, "JIT: el índice de notCounted (and eax, 0xfff)");
    e.bytes ({ 0x89, 0xc8, 0xd1, 0xe8, 0x25 }); e.u32 (Cpu::kNotCounted - 1);  // mov eax, ecx; shr eax, 1; and eax, 0xfff  (9)
    e.bytes ({ 0x41, 0x3b, 0x8c, 0x84 }); e.u32 (off (notCounted)); // cmp ecx, [r12 + rax*4 + notCounted]  (8)
    toEpilogue ({ 0x0f, 0x85 });                                    // jne (contado: la ráfaga pararía)    (6)
    // y una entrada de la tabla en alguno de sus pc
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 15 });     // mov byte [why], 15 (tabla de bucles)
    e.bytes ({ 0x48, 0x8b, 0x43, C (offsetof (JitCtx, loopsMask)) });  // mov rax, [loopsMask]
    e.bytes ({ 0x48, 0xb9 }); e.u64 (slotMask);                     // mov rcx, máscara del bloque
    e.bytes ({ 0x48, 0x85, 0xc8 });                                 // test rax, rcx
    toEpilogue ({ 0x0f, 0x85 });                                    // jnz
    e.b[skipLoops - 1] = (uint8_t) (e.pos() - skipLoops);
    if (inRam)
    {
        e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 7 });  // mov byte [why], 7 (código en RAM reescrito)
        e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) jitRam.codeWrites);  // mov rax, &Ram::codeWrites
        e.bytes ({ 0x48, 0x8b, 0x00 });                                     // mov rax, [rax]
        e.bytes ({ 0x48, 0x3b, 0x43, C (offsetof (JitCtx, ramCw)) });      // cmp rax, [ramCw]
        toEpilogue ({ 0x0f, 0x85 });                                        // jne (código en RAM reescrito)
    }
    if (jitOpHist != nullptr)
    {
        memOp (e, { 0x81 }, 0, off (&jitChained), true); e.u32 (1);  // add qword [jitChained], 1 (--jitprofile)
    }
    const auto entryExits = exits.size();  // (las de la entrada encadenada: al epílogo por advanced, abajo)
    e.patch32 (toBody, (uint32_t) (e.pos() - (toBody + 4)));

    // cuerpo
    uint32_t pend = 0, pendPc = 0;
    // lo que finish haría en las instrucciones nativas pendientes
    const auto sync = [&]
    {
        if (pend == 0)
            return;
        memOp (e, { 0x81 }, 0, insnOff, true);  // add qword [insnCount], pend
        e.u32 (pend);
        memOp (e, { 0xc7 }, 0, holdOff);        // mov dword [holdIrq], 0
        e.u32 (0);
        memOp (e, { 0xc7 }, 0, pcOff);          // mov dword [pc], siguiente
        e.u32 (pendPc);
        pend = 0;
    };
    // if con else en curso (jitAt): al llegar la parte then a thenEnd, el pc sigue en elseEnd (finishSlow)
    uint32_t ifThenEnd = 0, ifElseEnd = 0, ifThenStart = 0, endsInThen = 0;
    // las salidas al epílogo desde dentro de una parte then (índices en exits): pasan antes por jitThenExit
    struct ThenExits { size_t from, to; uint32_t thenEnd, elseEnd, thenStart; };
    std::vector<ThenExits> thenExits;
    // las salidas desde la segunda de un par ancho (índices en exits): antes, la fusión de los registros del par
    std::vector<std::pair<size_t, size_t>> pairExits;
    // las salidas desde la última instrucción del cuerpo de un rep: antes, jitRepExit (Cpu*, repStart, repEnd)
    struct RepExits { size_t from, to; uint32_t start, end; };
    std::vector<RepExits> repExits;
    // tras la instrucción j (que acaba en endPc): si cierra la parte then, el pc sigue en elseEnd
    const auto thenDone = [&] (uint32_t j, uint32_t endPc) -> bool
    {
        if (ifThenEnd == 0 || endPc != ifThenEnd)
            return false;
        thenExits.back() = { thenExits.back().from, exits.size(), ifThenEnd, ifElseEnd, ifThenStart };  // (la abierta)
        ifThenEnd = 0;
        if (j + 1 == n)
            endsInThen = ifElseEnd;
        return true;
    };
    // la fusión de un par ancho: donde la segunda no cambió el registro (regs == pairBefore), el de la cabeza (pairNew); si
    // la cabeza tampoco lo cambió, pairNew == pairBefore == regs: lo mismo. SSE2, de 4 en 4
    const auto mergePair = [&] (Emitter& em)
    {
        const auto xmm = [&] (uint8_t opc, int x, uint32_t disp)  // movdqu xmm, [r12 + disp] (6f) / [r12 + disp], xmm (7f)
        {
            em.bytes ({ 0xf3, 0x41, 0x0f, opc, (uint8_t) (0x80 | (x << 3) | 4), 0x24 });
            em.u32 (disp);
        };
        const auto rOff = off (&regs[0]), bOff = off (&pairBefore[0]), nOff = off (&pairNew[0]);
        for (uint32_t k = 0; k < 64; k += 16)
        {
            xmm (0x6f, 0, rOff + k);                  // xmm0 = regs
            xmm (0x6f, 1, bOff + k);                  // xmm1 = antes
            em.bytes ({ 0x66, 0x0f, 0x76, 0xc8 });    // pcmpeqd xmm1, xmm0 (la segunda no lo cambió)
            xmm (0x6f, 2, nOff + k);                  // xmm2 = el de la cabeza
            em.bytes ({ 0x66, 0x0f, 0xdb, 0xd1 });    // pand xmm2, xmm1
            em.bytes ({ 0x66, 0x0f, 0xdf, 0xc8 });    // pandn xmm1, xmm0
            em.bytes ({ 0x66, 0x0f, 0xeb, 0xca });    // por xmm1, xmm2
            xmm (0x7f, 1, rOff + k);
        }
    };
    // la instrucción j por jitOp (lo pendiente apuntado antes); si devuelve != 0, al epílogo
    const auto callJitOp = [&] (uint32_t j)
    {
        sync();
#if defined(_WIN32)
        e.bytes ({ 0x48, 0x89, 0xd9 });    // mov rcx, rbx
        e.u8 (0xba); e.u32 (j);            // mov edx, j
        e.bytes ({ 0x49, 0xb8 });          // mov r8, línea
#else
        e.bytes ({ 0x48, 0x89, 0xdf });    // mov rdi, rbx
        e.u8 (0xbe); e.u32 (j);            // mov esi, j
        e.bytes ({ 0x48, 0xba });          // mov rdx, línea
#endif
        e.u64 ((uint64_t) (uintptr_t) lines[j]);
        e.bytes ({ 0x48, 0xb8 });          // mov rax, jitOp
        e.u64 ((uint64_t) (uintptr_t) &Cpu::jitOp);
        e.bytes ({ 0xff, 0xd0 });          // call rax
        e.bytes ({ 0x85, 0xc0 });          // test eax, eax
        toEpilogue ({ 0x0f, 0x85 });       // jnz (jitOp ya dejó done, status y el ciclo)
    };
    for (uint32_t j = 0; j < n; ++j)
    {
        const auto& l = *lines[j];
        if (l.pre.fast == Fm1Pre::FastNone && l.pre.route == 29)
        {
            // rep N {..} (ruta 29 de execRoute) con su cuerpo de B instrucciones detrás (jitAt: ifThenEnd = B, ifElseEnd =
            // repEnd). repStart, repEnd y repCount se llevan en la Cpu como el intérprete: si el bloque sale a mitad del
            // cuerpo (ruta lenta, acceso con efectos), la ráfaga sigue con el rep a medias. El descuento de cada vuelta es
            // este: la última del cuerpo corre con repEnd = 0 (por la ruta lenta, su finish no descuenta) y sus salidas
            // pasan por jitRepExit. Cada vuelta más suma B a base y now (los índices estáticos j siguen valiendo) y mira
            // antes el presupuesto de la cadena; sin él, a la ráfaga en repStart (why 8)
            const auto raw = (uint64_t) (uint32_t) l.raw;
            const auto start = l.pc + l.len, end = l.ifElseEnd, body = l.ifThenEnd;
            const auto rsOff = off (&repStart), reOff = off (&repEnd), rcOff = off (&repCount);
            const bool byReg = l.pre.nameKind == 1;  // rep N rR {: la cuenta del registro, que queda a 0
            if (byReg)
            {
                const auto rr = off (&regs[raw & 0xf]);
                memOp (e, { 0x8b }, 0, rr);                    // mov eax, [rR]
                memOp (e, { 0xc7 }, 0, rr); e.u32 (0);         // mov dword [rR], 0
                memOp (e, { 0x89 }, 0, rcOff);                 // mov [repCount], eax
            }
            else
            {
                memOp (e, { 0xc7 }, 0, rcOff); e.u32 ((uint32_t) ((raw >> 8) & 0x1f) + 1);  // mov dword [repCount], k + 1
            }
            memOp (e, { 0xc7 }, 0, rsOff); e.u32 (start);      // mov dword [repStart], start
            memOp (e, { 0xc7 }, 0, reOff); e.u32 (end);        // mov dword [repEnd], end
            ++pend;
            pendPc = start;
            sync();
            size_t toZero = 0;
            if (byReg)
            {
                memOp (e, { 0x83 }, 7, rcOff); e.u8 (0);       // cmp dword [repCount], 0
                e.bytes ({ 0x0f, 0x84 });                      // je cero vueltas
                toZero = e.pos();
                e.u32 (0);
            }
            const auto loopTop = e.pos();
            for (uint32_t k = 1; k <= body; ++k)
            {
                const auto& t = *lines[j + k];
                const auto x0 = exits.size();
                if (k == body)
                {
                    memOp (e, { 0xc7 }, 0, reOff); e.u32 (0);  // mov dword [repEnd], 0 (la última)
                }
                if (jitMem (e, t, j + k, pend, pendPc, exits) || jitNative (e, t))
                {
                    ++pend;
                    pendPc = t.pc + t.len;
                }
                else
                    callJitOp (j + k);
                if (k == body)
                {
                    repExits.push_back ({ x0, exits.size(), start, end });
                    memOp (e, { 0xc7 }, 0, reOff); e.u32 (end);  // mov dword [repEnd], end
                }
            }
            sync();                                             // (pc = repEnd)
            memOp (e, { 0x83 }, 5, rcOff); e.u8 (1);           // sub dword [repCount], 1
            e.bytes ({ 0x0f, 0x84 });                          // jz fin
            const auto toDone = e.pos();
            e.u32 (0);
            e.bytes ({ 0x81, 0x43, C (offsetof (JitCtx, base)) }); e.u32 (body);        // add dword [base], B
            e.bytes ({ 0x48, 0x81, 0x43, C (offsetof (JitCtx, now)) }); e.u32 (body);  // add qword [now], B
            e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });                      // mov eax, [base]
            e.u8 (0x05); e.u32 (n);                                                      // add eax, n
            e.bytes ({ 0x3b, 0x43, C (offsetof (JitCtx, budget)) });                   // cmp eax, [budget]
            e.bytes ({ 0x0f, 0x86 });                                                    // jbe otra vuelta
            e.u32 ((uint32_t) (loopTop - (e.pos() + 4)));
            // sin presupuesto: hechas base + j + 1, la última en now + j; el rep sigue en la ráfaga desde repStart
            memOp (e, { 0xc7 }, 0, pcOff); e.u32 (start);                                // mov dword [pc], repStart
            e.bytes ({ 0x48, 0x8b, 0x43, C (offsetof (JitCtx, now)) });                  // mov rax, [now]
            e.bytes ({ 0x48, 0x05 }); e.u32 (j);                                          // add rax, j
            e.bytes ({ 0x48, 0x8b, 0x4b, C (offsetof (JitCtx, cycles)) });               // mov rcx, [cycles]
            e.bytes ({ 0x48, 0x89, 0x01 });                                               // mov [rcx], rax
            e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });                       // mov eax, [base]
            e.u8 (0x05); e.u32 (j + 1);                                                   // add eax, j + 1
            e.bytes ({ 0x89, 0x43, C (offsetof (JitCtx, done)) });                       // mov [done], eax
            e.bytes ({ 0x48, 0xc7, 0x43, C (offsetof (JitCtx, lastLink)) }); e.u32 (0);  // mov qword [lastLink], 0
            e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 8 });                     // mov byte [why], 8
            toEpilogue ({ 0xe9 });
            size_t toAfter = 0;
            if (byReg)
            {
                // cero vueltas: el cuerpo no corre (como la ruta 29: a repEnd y repEnd = 0); sus B no cuentan
                e.patch32 (toZero, (uint32_t) (e.pos() - (toZero + 4)));
                memOp (e, { 0xc7 }, 0, reOff); e.u32 (0);                                // mov dword [repEnd], 0
                e.bytes ({ 0x81, 0x6b, C (offsetof (JitCtx, base)) }); e.u32 (body);     // sub dword [base], B
                e.bytes ({ 0x48, 0x81, 0x6b, C (offsetof (JitCtx, now)) }); e.u32 (body);  // sub qword [now], B
                memOp (e, { 0xc7 }, 0, pcOff); e.u32 (end);                               // mov dword [pc], repEnd
                e.u8 (0xe9);                                                               // jmp después
                toAfter = e.pos();
                e.u32 (0);
            }
            e.patch32 (toDone, (uint32_t) (e.pos() - (toDone + 4)));
            memOp (e, { 0xc7 }, 0, reOff); e.u32 (0);                                    // fin: mov dword [repEnd], 0
            if (toAfter != 0)
                e.patch32 (toAfter, (uint32_t) (e.pos() - (toAfter + 4)));
            j += body;
            continue;
        }
        if (l.pre.fast == Fm1Pre::FastNone && l.pre.route == 14)
        {
            // if (a <op> rhs) { then } else { ... } (ruta 14 de execRoute): si no se cumple, sale del bloque a thenEnd con
            // esta instrucción apuntada (su ciclo, done = j + 1); si se cumple, sigue con la parte then
            const auto& p = l.pre;
            const auto R = [&] (int r) { return off (&regs[r & 15]); };
            uint8_t jcc;
            if (p.cbFam == 2)
            {
                // prueba de bits: se cumple si ((a & rhs) != 0) == alt
                if (p.ibRhs.kind == Fm1Pre::RhsImm)
                {
                    memOp (e, { 0xf7 }, 0, R (p.cbA)); e.u32 (p.ibRhs.v);    // test dword [ra], imm32
                }
                else
                {
                    if (p.ibRhs.kind == Fm1Pre::RhsReg)
                        memOp (e, { 0x8b }, 0, R ((int) p.ibRhs.v));         // mov eax, [rb]
                    else
                    {
                        memOp (e, { 0x8b }, 1, R ((int) p.ibRhs.v));         // mov ecx, [rn]
                        e.bytes ({ 0xb8, 1, 0, 0, 0, 0xd3, 0xe0 });          // mov eax, 1; shl eax, cl (1 << (rn & 31))
                    }
                    memOp (e, { 0x85 }, 0, R (p.cbA));                       // test [ra], eax
                }
                jcc = p.cbAlt ? 0x85 : 0x84;
            }
            else
            {
                if (p.ibRhs.kind == Fm1Pre::RhsImm)
                {
                    memOp (e, { 0x81 }, 7, R (p.cbA)); e.u32 (p.ibRhs.v);    // cmp dword [ra], imm32
                }
                else
                {
                    memOp (e, { 0x8b }, 0, R (p.cbA));                       // mov eax, [ra]
                    memOp (e, { 0x3b }, 0, R ((int) p.ibRhs.v));             // cmp eax, [rb]
                }
                jcc = jccOf (condOfFam (p.cbFam, p.cbAlt));  // (jitAt solo deja familias enteras y rhs de registro o inmediato)
            }
            e.bytes ({ 0x0f, jcc });                                         // jcc se cumple
            const auto taken = e.pos();
            e.u32 (0);
            memOp (e, { 0x81 }, 0, insnOff, true); e.u32 (pend + 1);         // add qword [insnCount], pend + 1
            memOp (e, { 0xc7 }, 0, holdOff); e.u32 (0);                      // mov dword [holdIrq], 0
            memOp (e, { 0xc7 }, 0, pcOff); e.u32 (l.ifThenEnd);              // mov dword [pc], thenEnd
            e.bytes ({ 0x48, 0x8b, 0x43, C (offsetof (JitCtx, now)) });      // mov rax, [now]
            e.bytes ({ 0x48, 0x05 }); e.u32 (j);                              // add rax, j
            e.bytes ({ 0x48, 0x8b, 0x4b, C (offsetof (JitCtx, cycles)) });   // mov rcx, [cycles]
            e.bytes ({ 0x48, 0x89, 0x01 });                                   // mov [rcx], rax
            e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });           // mov eax, [base]
            e.u8 (0x05); e.u32 (j + 1);                                       // add eax, j + 1
            e.bytes ({ 0x89, 0x43, C (offsetof (JitCtx, done)) });           // mov [done], eax
            e.bytes ({ 0x48, 0xc7, 0x43, C (offsetof (JitCtx, lastLink)) }); e.u32 (0);  // mov qword [lastLink], 0
            e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 6 });         // mov byte [why], 6
            toEpilogue ({ 0xe9 });                                            // jmp epílogo
            e.patch32 (taken, (uint32_t) (e.pos() - (taken + 4)));
            ifThenEnd = l.ifThenEnd;
            ifElseEnd = l.ifElseEnd;
            ifThenStart = l.pc + l.len;
            thenExits.push_back ({ exits.size(), exits.size(), 0, 0, 0 });  // (abierta: se cierra en thenDone)
            ++pend;
            pendPc = l.pc + l.len;
            continue;
        }
        Emitter probe;
        if (l.pre.pairHead && (pairWide (l, *lines[j + 1]) || ! jitNative (probe, *lines[j + 1])))
        {
            // par con una cruda de cabeza (el registro que escribe va en el raw) o la FPU de segunda (una llamada, que pisa
            // los registros volátiles): como stepImpl con los 16 registros. pairBefore = regs; la cabeza; pairNew = regs y
            // regs = pairBefore; la segunda; y donde la segunda no cambió el registro (regs == pairBefore), el de la cabeza
            // (si la cabeza tampoco lo cambió, pairNew == pairBefore == regs: lo mismo). Con SSE2, de 4 en 4. Medido, AMB-1
            // con 12 notas: 6 M pares de la FPU interpretados en 4 s
            const auto& s = *lines[j + 1];
            const auto xmm = [&] (uint8_t opc, int x, uint32_t disp)  // movdqu xmm, [r12 + disp] (6f) / [r12 + disp], xmm (7f)
            {
                e.bytes ({ 0xf3, 0x41, 0x0f, opc, (uint8_t) (0x80 | (x << 3) | 4), 0x24 });
                e.u32 (disp);
            };
            const auto rOff = off (&regs[0]), bOff = off (&pairBefore[0]), nOff = off (&pairNew[0]);
            for (uint32_t k = 0; k < 64; k += 16)
            {
                xmm (0x6f, 0, rOff + k);
                xmm (0x7f, 0, bOff + k);
            }
            jitNative (e, l);
            for (uint32_t k = 0; k < 64; k += 16)
            {
                xmm (0x6f, 0, rOff + k);
                xmm (0x7f, 0, nOff + k);
                xmm (0x6f, 1, bOff + k);
                xmm (0x7f, 1, rOff + k);
            }
            // la segunda: en nativo o por jitMem (con la cabeza pendiente de apuntar; si sale, tras hacerla: a la fusión)
            if (! jitNative (e, s))
            {
                const auto x0 = exits.size();
                jitMem (e, s, j + 1, pend + 1, s.pc, exits);
                pairExits.push_back ({ x0, exits.size() });
            }
            mergePair (e);
            pend += 2;
            pendPc = s.pc + s.len;
            ++j;
            continue;
        }
        if (l.pre.pairHead)
        {
            // par de emisión doble (jitAt: las dos en nativo). Como stepImpl: la cabeza escribe como mucho su registro
            // fd (nop y sp += no escriben ninguno); se guarda su resultado (r8d) y se deja el de antes (edx) para la
            // segunda; después, si la segunda no cambió ese registro (sigue con el de antes), queda el de la cabeza
            const auto& s = *lines[j + 1];
            const int d = l.pre.fast == Fm1Pre::FastNop || l.pre.fast == Fm1Pre::FastSpAdd ? -1 : l.pre.fd;
            const auto rd = off (&regs[d & 15]);
            if (d >= 0)
                memOp (e, { 0x8b }, 2, rd);                        // mov edx, [rd]
            jitNative (e, l);
            if (d >= 0)
            {
                e.bytes ({ 0x45, 0x8b, 0x84, 0x24 }); e.u32 (rd);  // mov r8d, [r12 + rd]
                memOp (e, { 0x89 }, 2, rd);                        // mov [rd], edx
            }
            jitNative (e, s);
            if (d >= 0)
            {
                memOp (e, { 0x39 }, 2, rd);                        // cmp [rd], edx
                e.bytes ({ 0x75, 0x08 });                          // jne +8
                e.bytes ({ 0x45, 0x89, 0x84, 0x24 }); e.u32 (rd);  // mov [r12 + rd], r8d  (8 bytes)
            }
            pend += 2;
            pendPc = s.pc + s.len;
            ++j;
            if (const auto elseEnd = ifElseEnd; thenDone (j, pendPc))
                pendPc = elseEnd;  // (un par que cierra la parte then)
            continue;
        }
        if (j + 1 == n && (l.pre.fast == Fm1Pre::FastPopRetPc || l.pre.fast == Fm1Pre::FastPopPc ? jitPopRet (e, l, j, pend, pendPc, exits)
                                                                                                  : jitBranch (e, l, pend)))
        {
            pend = 0;  // (apuntado con el salto)
            continue;
        }
        if (jitMem (e, l, j, pend, pendPc, exits) || jitNative (e, l))
        {
            ++pend;
            pendPc = l.pc + l.len;
            if (const auto elseEnd = ifElseEnd; thenDone (j, pendPc))
                pendPc = elseEnd;  // (fin de la parte then)
            continue;
        }
        callJitOp (j);
        if (const auto elseEnd = ifElseEnd; thenDone (j, l.pc + l.len))
        {
            memOp (e, { 0xc7 }, 0, pcOff); e.u32 (elseEnd);  // mov dword [pc], elseEnd (jitOp lo dejó en thenEnd)
        }
    }
    sync();
    // El ciclo de la última instrucción y done no se escriben al enlazar: se sacan de base y now al salir a la ráfaga.
    // Al final del bloque sin enlace (endExit): done = base + n, ciclo now + n - 1; ya pasado (base y now sumados: un
    // enlace sin enlazar, linkExit, o un fallo de la entrada encadenada del siguiente, advanced): done = base, ciclo now - 1.
    // Medido con 12 notas: 4-5 instrucciones por bloque recorrido, y el final escribía 6 campos en cada uno
    std::vector<size_t> toEndExit;
    size_t irqJump = 0;
    const auto jumpEndExit = [&] (std::initializer_list<uint8_t> jcc) { e.bytes (jcc); toEndExit.push_back (e.pos()); e.u32 (0); };
    // salidas estáticas: el pc siguiente conocido (destino y continuación del salto, o la siguiente instrucción) por su
    // enlace. Las dinámicas (rts, retorno de pila, tablas, rti) y las que cambian el estado de interrupciones, al epílogo
    const auto& l = *lines.back();
    const auto f = l.pre.fast;
    const auto nextPc = endsInThen != 0 ? endsInThen : l.pc + l.len;  // (la parte then de un if con else: sigue en elseEnd)
    const auto target = (uint32_t) ((int64_t) nextPc + l.pre.foff);
    std::vector<uint32_t> outs;
    // sti / icfg = R: la siguiente instrucción por su enlace si la cadena no vigila ninguna interrupción (JitCtx::irqWatch);
    // medido, Melodee con 12 notas: el 43 % de las salidas a la ráfaga (secciones críticas cli ... sti y icfg guardado / repuesto)
    const bool irqEnd = (f == Fm1Pre::FastIe && l.pre.fimm != 0) || f == Fm1Pre::FastIcfgWr;
    if (irqEnd)
        outs = { nextPc };
    else if (f == Fm1Pre::FastBrI || f == Fm1Pre::FastBrR || f == Fm1Pre::FastDecBr || f == Fm1Pre::FastBitBr)
        outs = { target, nextPc };
    else if (f == Fm1Pre::FastGoto || f == Fm1Pre::FastCall)
        outs = { target };
    else if (! (f == Fm1Pre::FastRts || f == Fm1Pre::FastTb || f == Fm1Pre::FastCallR || f == Fm1Pre::FastRti || f == Fm1Pre::FastPopPc
                || f == Fm1Pre::FastPopRetPc || (f == Fm1Pre::FastIe && l.pre.fimm != 0) || f == Fm1Pre::FastIcfgWr
                || (f == Fm1Pre::FastSregList && l.pre.fcond != 0)))
        outs = { nextPc };
    if (irqEnd)
    {
        e.bytes ({ 0x80, 0x7b, C (offsetof (JitCtx, irqWatch)), 0 });  // cmp byte [irqWatch], 0
        e.bytes ({ 0x0f, 0x85 });                                     // jne fin sin enlace (con su motivo)
        irqJump = e.pos();
        e.u32 (0);
    }
    for (const auto o : outs)
    {
        memOp (e, { 0x8b }, 0, pcOff);                               // mov eax, [pc]
        e.u8 (0x3d); e.u32 (o);                                      // cmp eax, o
        e.bytes ({ 0x0f, 0x85 });                                    // jne siguiente salida
        const auto skip = e.pos();
        e.u32 (0);
        jitLinks.push_back ({ nullptr, nullptr, o });
        links.push_back (&jitLinks.back());
        e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) &jitLinks.back());  // mov rax, enlace (linkExit lo apunta)
        e.bytes ({ 0x81, 0x43, C (offsetof (JitCtx, base)) }); e.u32 (n);        // add dword [base], n
        e.bytes ({ 0x48, 0x81, 0x43, C (offsetof (JitCtx, now)) }); e.u32 (n);   // add qword [now], n
        e.bytes ({ 0xff, 0x20 });                                    // jmp [rax] (JitLink::to)
        e.patch32 (skip, (uint32_t) (e.pos() - (skip + 4)));
    }
    if ((f == Fm1Pre::FastRts || f == Fm1Pre::FastPopPc || f == Fm1Pre::FastPopRetPc || f == Fm1Pre::FastCallR
         || f == Fm1Pre::FastTb) && ! jitItab.empty())
    {
        // destino calculado: su bloque por la itab, a la entrada encadenada (que lo comprueba todo); si no está, al epílogo.
        // rti, sti/cli e icfg = R no: cambian lo que miran las interrupciones, y la ráfaga tiene que verlo
        memOp (e, { 0x8b }, 0, pcOff);                                        // mov eax, [pc]
        e.bytes ({ 0x89, 0xc1, 0xd1, 0xe9 });                                 // mov ecx, eax; shr ecx, 1
        e.bytes ({ 0x81, 0xe1 }); e.u32 ((1u << kItabBits) - 1);              // and ecx, 2^14 - 1
        e.bytes ({ 0x48, 0xc1, 0xe1, 0x04 });                                 // shl rcx, 4
        e.bytes ({ 0x48, 0xba }); e.u64 ((uint64_t) (uintptr_t) jitItab.data());  // mov rdx, itab
        e.bytes ({ 0x3b, 0x04, 0x0a });                                       // cmp eax, [rdx + rcx] (JitItab::pc)
        e.bytes ({ 0x0f, 0x85 });                                             // jne no está
        const auto toMiss = e.pos();
        e.u32 (0);
        e.bytes ({ 0x48, 0x8b, 0x44, 0x0a, 0x08 });                           // mov rax, [rdx + rcx + 8] (body)
        e.bytes ({ 0x81, 0x43, C (offsetof (JitCtx, base)) }); e.u32 (n);     // add dword [base], n
        e.bytes ({ 0x48, 0x81, 0x43, C (offsetof (JitCtx, now)) }); e.u32 (n);  // add qword [now], n
        e.bytes ({ 0xff, 0xe0 });                                             // jmp rax
        e.patch32 (toMiss, (uint32_t) (e.pos() - (toMiss + 4)));
        e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 3 });             // no está: mov byte [why], 3
        jumpEndExit ({ 0xe9 });
    }
    // fin sin enlace (lo que cae aquí y los saltos de arriba): el motivo, done = base + n y el ciclo now + n - 1
    if (irqJump != 0)
        e.patch32 (irqJump, (uint32_t) (e.pos() - (irqJump + 4)));
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), (uint8_t) (16 + f) });  // mov byte [why], 16 + fast (--exit: el final)
    const auto endExit = e.pos();
    e.bytes ({ 0x48, 0x8b, 0x43, C (offsetof (JitCtx, now)) });     // mov rax, [now]
    e.bytes ({ 0x48, 0x05 }); e.u32 (n - 1);                         // add rax, n - 1
    e.bytes ({ 0x48, 0x8b, 0x4b, C (offsetof (JitCtx, cycles)) });  // mov rcx, [cycles]
    e.bytes ({ 0x48, 0x89, 0x01 });                                  // mov [rcx], rax
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });          // mov eax, [base]
    e.u8 (0x05); e.u32 (n);                                          // add eax, n
    e.bytes ({ 0x89, 0x43, C (offsetof (JitCtx, done)) });          // mov [done], eax
    toEpilogue ({ 0xe9 });
    for (const auto x : toEndExit)
        e.patch32 (x, (uint32_t) (endExit - (x + 4)));
    // un enlace sin enlazar (rax = el enlace): lastLink para enlazarlo, why = 2
    const auto linkExit = e.pos();
    e.bytes ({ 0x48, 0x89, 0x43, C (offsetof (JitCtx, lastLink)) });  // mov [lastLink], rax
    e.bytes ({ 0xc6, 0x43, C (offsetof (JitCtx, why)), 2 });          // mov byte [why], 2
    // ya pasado (base y now sumados por el enlace): done = base, ciclo now - 1
    const auto advanced = e.pos();
    e.bytes ({ 0x48, 0x8b, 0x43, C (offsetof (JitCtx, now)) });     // mov rax, [now]
    e.bytes ({ 0x48, 0xff, 0xc8 });                                  // dec rax
    e.bytes ({ 0x48, 0x8b, 0x4b, C (offsetof (JitCtx, cycles)) });  // mov rcx, [cycles]
    e.bytes ({ 0x48, 0x89, 0x01 });                                  // mov [rcx], rax
    e.bytes ({ 0x8b, 0x43, C (offsetof (JitCtx, base)) });          // mov eax, [base]
    e.bytes ({ 0x89, 0x43, C (offsetof (JitCtx, done)) });          // mov [done], eax
    toEpilogue ({ 0xe9 });
    // las salidas desde las partes then: jitThenExit (Cpu*, thenEnd, elseEnd, thenStart) y al epílogo (en el mismo marco que
    // las llamadas a jitOp: pila alineada y sombra reservada)
    std::vector<bool> redirected (exits.size(), false);
    for (const auto& t : repExits)
    {
        if (t.from == t.to)
            continue;
        const auto stub = e.pos();
        for (auto x = t.from; x < t.to; ++x)
        {
            e.patch32 (exits[x], (uint32_t) (stub - (exits[x] + 4)));
            redirected[x] = true;
        }
#if defined(_WIN32)
        e.bytes ({ 0x4c, 0x89, 0xe1 });                    // mov rcx, r12
        e.u8 (0xba); e.u32 (t.start);                      // mov edx, repStart
        e.bytes ({ 0x41, 0xb8 }); e.u32 (t.end);           // mov r8d, repEnd
#else
        e.bytes ({ 0x4c, 0x89, 0xe7 });                    // mov rdi, r12
        e.u8 (0xbe); e.u32 (t.start);                      // mov esi, repStart
        e.u8 (0xba); e.u32 (t.end);                        // mov edx, repEnd
#endif
        e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) &Cpu::jitRepExit);  // mov rax, jitRepExit
        e.bytes ({ 0xff, 0xd0 });                          // call rax
        toEpilogue ({ 0xe9 });                             // jmp epílogo
    }
    for (const auto& [from, to] : pairExits)
    {
        if (from == to)
            continue;
        const auto stub = e.pos();
        for (auto x = from; x < to; ++x)
        {
            e.patch32 (exits[x], (uint32_t) (stub - (exits[x] + 4)));
            redirected[x] = true;
        }
        mergePair (e);
        toEpilogue ({ 0xe9 });                             // jmp epílogo
    }
    for (const auto& t : thenExits)
    {
        if (t.from == t.to)
            continue;
        const auto stub = e.pos();
        for (auto x = t.from; x < t.to; ++x)
        {
            e.patch32 (exits[x], (uint32_t) (stub - (exits[x] + 4)));
            redirected[x] = true;
        }
#if defined(_WIN32)
        e.bytes ({ 0x4c, 0x89, 0xe1 });                    // mov rcx, r12
        e.u8 (0xba); e.u32 (t.thenEnd);                    // mov edx, thenEnd
        e.bytes ({ 0x41, 0xb8 }); e.u32 (t.elseEnd);       // mov r8d, elseEnd
        e.bytes ({ 0x41, 0xb9 }); e.u32 (t.thenStart);     // mov r9d, thenStart
#else
        e.bytes ({ 0x4c, 0x89, 0xe7 });                    // mov rdi, r12
        e.u8 (0xbe); e.u32 (t.thenEnd);                    // mov esi, thenEnd
        e.u8 (0xba); e.u32 (t.elseEnd);                    // mov edx, elseEnd
        e.u8 (0xb9); e.u32 (t.thenStart);                  // mov ecx, thenStart
#endif
        e.bytes ({ 0x48, 0xb8 }); e.u64 ((uint64_t) (uintptr_t) &Cpu::jitThenExit);  // mov rax, jitThenExit
        e.bytes ({ 0xff, 0xd0 });                          // call rax
        toEpilogue ({ 0xe9 });                             // jmp epílogo
    }
    const auto epilogue = e.pos();
    for (size_t x = 0; x < exits.size(); ++x)
        if (x < entryExits)
            e.patch32 (exits[x], (uint32_t) (advanced - (exits[x] + 4)));  // (las de la entrada encadenada)
        else if (x >= redirected.size() || ! redirected[x])
            e.patch32 (exits[x], (uint32_t) (epilogue - (exits[x] + 4)));
    e.bytes ({ 0x48, 0x83, 0xc4, 0x28 });  // add rsp, 40
    e.bytes ({ 0x41, 0x5c });              // pop r12
    e.bytes ({ 0x5b });                    // pop rbx
    e.bytes ({ 0xc3 });                    // ret
    for (auto* k : links)
        k->unlinked = (void*) (uintptr_t) linkExit;  // (desplazamiento: jitAt lo hace dirección)
    return entryB;
}

void Cpu::jitEpochFor (const JitCtx& c) noexcept
{
    const uint32_t key[8] = { c.stopA, c.stopB, c.avoidLo, c.avoidHi, c.win[0], c.win[1], c.win[2], c.win[3] };
    if (std::memcmp (key, jitEpochKey, sizeof key) != 0)
    {
        std::memcpy (jitEpochKey, key, sizeof key);
        ++jitEpoch;
    }
}

void Cpu::jitUnlinkAll() noexcept
{
    for (auto& k : jitLinks)
        k.to = k.unlinked;
    jitPending = nullptr;
    jitItabClear();
}

void Cpu::jitItabClear() noexcept
{
    static_assert (sizeof (JitItab) == 16, "JitItab: el código nativo la lee de 16 en 16 bytes");
    for (auto& t : jitItab)
        t = { 0xffffffffu, 0, nullptr };  // (ningún pc de instrucción es impar)
}

// El bloque que empieza en at (XIP), compilado la primera vez; nullptr si tiene menos de 2 instrucciones o no hay JIT.
// Código (x86-64): prólogo, por instrucción "jitOp (ctx, j, línea); si devuelve != 0, salir", epílogo
const Cpu::JitBlock* Cpu::jitAt (Bus& bus, uint32_t at)
{
    if (jitIndex.empty())
    {
        jitRamOk = bus.ramView (jitRam) && jitRam.size >= 8;
        jitXipOk = jitRamOk && bus.xipView (jitXip) && jitXip.size >= 8;
        jitIoOk = bus.ioView (jitIo);
        jitIndex.assign (kJitSpan / 2, 0);
        jitIndexRam.assign (jitRamOk ? jitRam.size / 2 : 0, 0);
        jitRamCw = bus.codeWrites();
        jitCode = std::make_unique<CodeBuffer>();
        jitItab.resize ((size_t) 1 << kItabBits);  // (no cambia de tamaño después: el código nativo guarda su dirección)
        jitItabClear();
        if (! jitCode->init ((size_t) 16 << 20))
            jitFailed = true;
    }
    // XIP (no cambia) o RAM (vale mientras no se escriba ninguna palabra marcada como código: codeWrites)
    const uint32_t o = at - 0x02000000u;
    const bool inRam = o >= kJitSpan;
    if (inRam)
    {
        if (! jitRamOk || at - jitRam.base >= jitRam.size)
            return nullptr;
        if (const auto cw = bus.codeWrites(); cw != jitRamCw)
        {
            std::fill (jitIndexRam.begin(), jitIndexRam.end(), 0u);  // (sus bloques quedan sin usar en el búfer)
            jitUnlinkAll();  // (ningún enlace puede llevar ya a ellos)
            jitRamCw = cw;
            ++jitRamFlushes;
        }
    }
    auto& slot = inRam ? jitIndexRam[(at - jitRam.base) >> 1] : jitIndex[o >> 1];
    if (slot >= 2)
        return &jitBlocks[slot - 2];
    if (slot == 1 || jitFailed)
        return nullptr;
    slot = 1;  // (hasta que se compile)
    // (KoniFm1Run) el tiempo real que se va en compilar, por todas las salidas de aquí abajo
    struct CompileClock
    {
        uint64_t& ns;
        std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
        ~CompileClock() { ns += (uint64_t) std::chrono::duration_cast<std::chrono::nanoseconds> (std::chrono::steady_clock::now() - t0).count(); }
    } compileClock { jitCompileNs };
    std::vector<const Line*> lines;
    uint32_t a = at;
    uint32_t codeHi = 0;  // (RAM) hasta dónde depende el bloque del código: los thenEnd / elseEnd de sus if
    // cambian el flujo, o lo que miran irqReady / inIsr: la última del bloque
    const auto endsBlock = [] (const Fm1Pre& p)
    {
        const auto f = p.fast;
        return f == Fm1Pre::FastBrI || f == Fm1Pre::FastBrR || f == Fm1Pre::FastGoto || f == Fm1Pre::FastCall || f == Fm1Pre::FastRts
            || f == Fm1Pre::FastTb || f == Fm1Pre::FastCallR || f == Fm1Pre::FastRti || f == Fm1Pre::FastPopPc || f == Fm1Pre::FastDecBr
            || (f == Fm1Pre::FastIe && p.fimm != 0) || f == Fm1Pre::FastIcfgWr || f == Fm1Pre::FastPopRetPc || f == Fm1Pre::FastBitBr
            || (f == Fm1Pre::FastSregList && p.fcond != 0);
    };
    const auto inSpan = [&] (uint32_t x) { return inRam ? x - jitRam.base + 8 <= jitRam.size : x - 0x02000000u < kJitSpan; };
    const auto decodeAt = [&] (uint32_t x, Line& l)
    {
        l.win = ((uint64_t) bus.fetch32 (x + 4) << 32) | bus.fetch32 (x);
        l.entry = decodeAny (l.win, l.raw);
        if (l.entry == nullptr)
            return false;
        l.pc = x;
        l.len = l.entry->len;
        computePre (*l.entry, l.raw, l.pre);
        return true;
    };
    while (lines.size() < kJitMax && inSpan (a))
    {
        Line l;
        if (! decodeAt (a, l))
            break;
        if (l.pre.pairHead)
        {
            // par de emisión doble (como stepImpl: la segunda lee los registros de antes de la cabeza): solo con las dos
            // en nativo (de registros, sin memoria ni salto) y la segunda sin ser cabeza; jitEmit hace la confirmación
            Line s;
            Emitter probe;
            if (lines.size() + 2 > kJitMax || ! inSpan (a + l.len) || ! decodeAt (a + l.len, s) || s.pre.pairHead)
                break;
            const bool nl = jitNative (probe, l), ns = jitNative (probe, s);
            // el par ancho de jitEmit (por los 16 registros): la cabeza en nativo y la segunda en nativo o un acceso a memoria
            // de jitMem, que solo sale tras hacerla. Para una cruda de cabeza o la FPU de segunda, y para los de memoria que
            // no pueden ir como dos seguidas
            std::vector<size_t> probeExits;
            const bool wideOk = nl && (ns || jitMem (probe, s, 0, 1, s.pc, probeExits));
            if (pairWide (l, s))
            {
                if (! wideOk)
                    break;
            }
            else if (! nl || ! ns)
            {
                // Con un acceso a memoria (FastLd, FastSt, FastLdX, FastStX) en el par: si la segunda no lee ni escribe
                // ningún registro que escriba la cabeza, el par es lo mismo que las dos seguidas (stepImpl solo cambia qué
                // registros lee la segunda y confirma los de la cabeza que ella no cambió), y van como dos instrucciones
                // normales: sin pairHead en la copia del bloque. Registros por exceso: fa, fb y fd de cada una (las de
                // memoria escriben fd o la base fa). Medido: GHOULBOX, HYP-1 y DUB-1 interpretaban 13-20 M de pares así
                const auto mem = [] (const Line& x)
                {
                    const auto f = x.pre.fast;
                    return f == Fm1Pre::FastLd || f == Fm1Pre::FastSt || f == Fm1Pre::FastLdX || f == Fm1Pre::FastStX;
                };
                const auto regsOf = [] (const Line& x) { return 1u << (x.pre.fa & 15) | 1u << (x.pre.fb & 15) | 1u << (x.pre.fd & 15); };
                const auto headWrites = ! nl ? regsOf (l)
                                      : l.pre.fast == Fm1Pre::FastNop || l.pre.fast == Fm1Pre::FastSpAdd ? 0u : 1u << (l.pre.fd & 15);
                if (! (nl || mem (l)) || ! (ns || mem (s)) || s.pre.fast == Fm1Pre::FastExecRaw || (headWrites & regsOf (s)) != 0)
                {
                    if (! wideOk)
                        break;
                }
                else
                    l.pre.pairHead = false;
            }
            jitLines.push_back (l);
            lines.push_back (&jitLines.back());
            jitLines.push_back (s);
            lines.push_back (&jitLines.back());
            a += l.len + s.len;
            continue;
        }
        if (l.pre.fast == Fm1Pre::FastNone && l.pre.route == 29)
        {
            // rep N {..} con su cuerpo en línea (jitEmit): el cuerpo son los N bytes tras ella, instrucciones con micro-op
            // sin saltos, pares, if ni nada que cierre un bloque, acabando justo en repEnd. Medido
            // con 12 notas: V15, V16 y FM1 Open interpretaban ~11 M instrucciones en 4 s dentro de bloques rep
            const auto raw = (uint64_t) (uint32_t) l.raw;
            const auto start = a + l.len, end = start + 2 * ((uint32_t) ((raw >> 4) & 0xf) + 1);
            std::vector<Line> body;
            bool fit = inSpan (end);
            for (uint32_t x = start; fit && x < end;)
            {
                Line t;
                fit = lines.size() + 2 + body.size() < kJitMax && decodeAt (x, t) && t.pre.fast != Fm1Pre::FastNone
                      && ! t.pre.pairHead && ! endsBlock (t.pre);
                if (fit)
                {
                    x += t.len;
                    body.push_back (t);
                    fit = x <= end;
                }
            }
            if (! fit || body.empty())
                break;
            l.ifThenEnd = (uint32_t) body.size();
            l.ifElseEnd = end;
            codeHi = std::max (codeHi, end);
            jitLines.push_back (l);
            lines.push_back (&jitLines.back());
            for (const auto& t : body)
            {
                jitLines.push_back (t);
                lines.push_back (&jitLines.back());
            }
            a = end;
            continue;
        }
        if (l.pre.fast == Fm1Pre::FastNone && l.pre.route == 14 && l.pre.ibElse > 0)
        {
            // if con else: la parte then en línea y el bloque sigue en elseEnd (jitEmit). La parte then, sin saltos, pares,
            // otro if ni nada que cierre un bloque, y acabando justo en thenEnd; si el bloque sale a mitad (un acceso con
            // efectos, la ruta lenta), jitThenExit deja el salto pendiente en predSkips como el intérprete. Mientras dura,
            // predSkips no está vacío (sin interrupciones ni paradas del estado plano en la ráfaga); dentro de un bloque no
            // se mira nada de eso. Familias enteras; en las comparaciones, rhs de registro o inmediato. En la RAM, el código
            // marcado llega hasta elseEnd (codeHi). Medido con 12 notas: AMB-1 interpretaba 25 M instrucciones en 4 s por
            // partes then con memoria
            const auto& p = l.pre;
            const auto nextPc = a + l.len;
            const auto thenEnd = blockEnd (bus, nextPc, p.ibThen);
            const auto elseEnd = blockEnd (bus, thenEnd, p.ibElse);
            bool fit = (p.cbFam == 2 || (p.cbFam < 8 && p.ibRhs.kind != Fm1Pre::RhsBit && jccOf (condOfFam (p.cbFam, p.cbAlt)) != 0))
                    && thenEnd > nextPc && elseEnd > thenEnd && inSpan (elseEnd);
            std::vector<Line> part;
            for (uint32_t x = nextPc; fit && x < thenEnd;)
            {
                Line t;
                fit = lines.size() + 1 + part.size() < kJitMax && decodeAt (x, t) && t.pre.fast != Fm1Pre::FastNone
                      && ! endsBlock (t.pre);
                if (fit && t.pre.pairHead)
                {
                    // un par estrecho (las dos en nativo, sin llamadas: no sale a mitad), como en el cuerpo del bloque
                    Emitter probe;
                    Line s;
                    fit = lines.size() + 2 + part.size() < kJitMax && decodeAt (x + t.len, s) && ! s.pre.pairHead
                          && s.pre.fast != Fm1Pre::FastNone && ! endsBlock (s.pre) && ! pairWide (t, s)
                          && jitNative (probe, t) && jitNative (probe, s);
                    if (fit)
                    {
                        x += t.len + s.len;
                        part.push_back (t);
                        part.push_back (s);
                        fit = x <= thenEnd;
                    }
                    continue;
                }
                if (fit)
                {
                    x += t.len;
                    part.push_back (t);
                    fit = x <= thenEnd;
                }
            }
            if (! fit || part.empty())
                break;
            l.ifThenEnd = thenEnd;
            l.ifElseEnd = elseEnd;
            l.ifKnown = true;
            codeHi = std::max (codeHi, elseEnd);
            jitLines.push_back (l);
            lines.push_back (&jitLines.back());
            for (const auto& t : part)
            {
                jitLines.push_back (t);
                lines.push_back (&jitLines.back());
            }
            a = elseEnd;
            continue;
        }
        if (l.pre.fast == Fm1Pre::FastNone && l.pre.route == 14 && l.pre.ibElse == 0)
        {
            // bloque predicado sin else: "si no se cumple, a thenEnd" (execRoute, ruta 14; sin predSkips ni rep, que el JIT
            // exige vacíos, finish no hace nada más). Como salto hacia delante con la condición negada: condOfFam (fam,
            // !alt) es la negación de condOfFam (fam, alt) en todas las familias (cmpCond). En la RAM, el código marcado
            // llega hasta thenEnd (codeHi)
            const auto nextPc = a + l.len;
            const auto thenEnd = blockEnd (bus, nextPc, l.pre.ibThen);
            codeHi = std::max (codeHi, thenEnd);
            auto& p = l.pre;
            const auto rk = p.ibRhs.kind;
            p.foff = (int64_t) thenEnd - (int64_t) nextPc;
            p.fa = p.cbA;
            if (p.cbFam == 2)
            {
                // prueba de bits: se cumple si ((a & rhs) != 0) == alt; FastBitBr salta si ((a & m) != 0) == (fcond != 0)
                p.fast = Fm1Pre::FastBitBr;
                p.fmode = (uint8_t) rk;
                p.fb = (uint8_t) (p.ibRhs.v & 15);
                p.fimm = p.ibRhs.v;
                p.fcond = p.cbAlt ? 0 : 1;
            }
            else if (rk == Fm1Pre::RhsImm)
            {
                p.fast = Fm1Pre::FastBrI;
                p.fimm = p.ibRhs.v;
                p.fcond = (uint8_t) condOfFam (p.cbFam, ! p.cbAlt);
            }
            else if (rk == Fm1Pre::RhsReg)
            {
                p.fast = Fm1Pre::FastBrR;
                p.fb = (uint8_t) (p.ibRhs.v & 15);
                p.fcond = (uint8_t) condOfFam (p.cbFam, ! p.cbAlt);
            }
        }
        const auto f = l.pre.fast;
        if (f == Fm1Pre::FastNone)
            break;
        jitLines.push_back (l);
        lines.push_back (&jitLines.back());
        a += l.len;
        if (endsBlock (l.pre))
            break;
        // (cli no cierra el bloque: con las interrupciones deshabilitadas no se acepta ninguna nueva; medido, sti y cli eran
        // el 28-38 % de lo que HYP-1 y DUB-1 hacían por jitOp, y cada una cortaba el bloque)
    }
    // (también de una instrucción: el salto que sigue a otro o a una sin micro-op; medido, GHOULBOX 2.4 -7 % de tiempo)
    if (lines.empty())
        return nullptr;
    uint64_t slotMask = 0;
    for (const auto* q : lines)
        slotMask |= 1ull << ((q->pc >> 1) & 63);
    Emitter e;
    std::vector<JitLink*> links;
    const auto entryB = jitEmit (e, lines, inRam, slotMask, links);
    void* fn = jitCode->add (e.b.data(), e.b.size());
    if (fn == nullptr && jitCode->used() > 0)
    {
        // búfer lleno (16 MiB; p. ej. código en RAM reescrito muchas veces): se vacía todo y se vuelve a empezar. Nada
        // de lo anterior se está ejecutando (se compila fuera del código nativo); el bloque se compila en la próxima visita
        std::fill (jitIndex.begin(), jitIndex.end(), 0u);
        std::fill (jitIndexRam.begin(), jitIndexRam.end(), 0u);
        jitBlocks.clear();
        jitLines.clear();
        jitLinks.clear();
        jitPending = nullptr;
        jitItabClear();
        jitCode->reset();
        ++jitResets;
        return nullptr;
    }
    if (fn == nullptr)
    {
        jitFailed = true;  // sin memoria ejecutable: lo que queda, interpretado
        return nullptr;
    }
    if (inRam)
    {
        bus.markCode (at, std::max (lines.back()->pc + lines.back()->len, codeHi));
        jitRamCw = bus.codeWrites();
    }
    for (auto* k : links)
        k->to = k->unlinked = (uint8_t*) fn + (uintptr_t) k->unlinked;
    ++jitCompiled;
    JitBlock b;
    b.pc = at;
    b.fn = (JitFn) fn;
    b.entryB = (uint8_t*) fn + entryB;
    b.slotMask = slotMask;
    b.n = (uint32_t) lines.size();
    b.last = lines.back()->pc;
    jitBlocks.push_back (b);
    slot = (uint32_t) jitBlocks.size() + 1;
    jitItab[(at >> 1) & ((1u << kItabBits) - 1)] = { at, 0, b.entryB };
    return &jitBlocks.back();
}

uint32_t Cpu::runJit (Bus& bus, uint32_t maxN, uint32_t avoidA, uint32_t avoidB, uint32_t avoidLo, uint32_t avoidHi,
                      const uint64_t* side, bool& ok)
{
    ok = true;
    if (! jitOn || ! jitSupported() || ! fastPath || hist != nullptr || pcHist != nullptr || pairPending || ! predSkips.empty()
        || repEnd != 0)
        return 0;
    const auto* b = jitAt (bus, pc);
    if (b == nullptr)
        return 0;
    const uint32_t n = b->n, lo = pc + 1, hi = b->last;
    const auto inside = [lo, hi] (uint32_t x) { return x >= lo && x <= hi; };
    if (n > maxN || inside (avoidA) || inside (avoidB) || (avoidLo <= hi && avoidHi >= lo))
        return 0;
    uint64_t cycles = 0;  // (cpu1 no lleva el reloj de periféricos)
    JitCtx c { this, &bus, 0, &cycles, side, *side };
    c.budget = maxN;
    c.stopA = avoidA;
    c.stopB = avoidB;
    c.avoidLo = avoidLo;
    c.avoidHi = avoidHi;
    c.ramCw = jitRamCw;
    if (jitPending != nullptr && jitPending->pc == pc && jitPending->to == jitPending->unlinked)
    {
        jitPending->to = b->entryB;
        ++jitLinked;
    }
    jitEpochFor (c);
    b->fn (&c);
    jitPending = c.status == 0 ? (JitLink*) c.lastLink : nullptr;
    ++jitRuns;
    jitInsns += c.done;
    if (c.status == 2)
        ok = false;
    return c.done;
}

uint32_t Cpu::burst (Bus& bus, const BurstStop& s, bool& ok, bool& trip)
{
    ok = true;
    trip = false;
    uint32_t k = 0;
    for (;; ++k)
    {
        // (el mismo orden que el while de Machine::runBlocks y Machine::burstStop)
        if (*s.sideEffects != s.side0 || k >= s.room)
            break;
        const uint32_t room = s.room - k;
        const uint64_t now = *s.cycles + 1;
        if (now >= s.due || pc == s.stopA || pc == s.stopB)
            break;
        // Arriba solo se sondea un bucle con la CPU en un estado plano (Cpu::plainState: fuera de una ISR, sin par, bloque
        // predicado, rep ni retención de interrupciones); si no, probeLoop vuelve sin hacer nada. Pararse para eso daba una
        // instrucción por ráfaga mientras dura la ISR (GHOULBOX sintetiza en ella: 3,6 M paradas en 4 s con 12 notas)
        const bool plain = irqLevels.empty() && holdIrq == 0 && ! pairPending && predSkips.empty() && repEnd == 0;
        if ((s.loopEnabled || s.hintEnabled) && pc == loopHint && counted (pc))
            break;
        if (s.loopEnabled)
        {
            // (room >= probeKnown && now >= nextTry && (loops[...] == pc || (room >= probeMin && now >= backoffUntil)),
            // con probeMin >= probeKnown: en dos partes)
            if (plain && now >= s.probeAnyAt && room >= s.probeMin)
                break;
            if (plain && s.anyLoops && room >= s.probeKnown && now >= s.nextTry && s.loops[(pc >> 1) & 63] == pc)
                break;
        }
        if (s.blockedPrio >= 0 && irqReady ((uint8_t) s.blockedPrio))
            break;
        // un bloque del JIT, si ninguna parada de arriba puede saltar dentro de él (ver jitOn)
        // (--stepprofile) por qué esta va por el intérprete: 1 estado, 2 sin bloque; no cabe: 3 room o evento, 4 stopA/B,
        // 5 loopHint dentro, 6 hueco de sondeo, 7 tabla de bucles, 8 ventanas de pc
        uint32_t why = 1;
        if (jitOn && jitSupported() && fastPath && hist == nullptr && pcHist == nullptr && ! pairPending && predSkips.empty()
            && repEnd == 0)
        {
            why = 2;
            if (const auto* b = jitAt (bus, pc); b != nullptr)
            {
                why = 3;
                const uint32_t n = b->n, lo = pc + 1, hi = b->last;
                const auto inside = [lo, hi] (uint32_t x) { return x >= lo && x <= hi; };
                bool fits = n <= room && now + n - 1 < s.due && ! inside (s.stopA) && ! inside (s.stopB);
                if (! fits && stepHist != nullptr)
                    why = n > room || now + n - 1 >= s.due ? 3 : 4;
                if (fits && (s.loopEnabled || s.hintEnabled))
                {
                    // (sondeo y tabla, solo en estado plano: dentro del bloque no cambia; rti, que lo cambia, lo cierra)
                    // (loopHint solo para la ráfaga si no está entre los no contados: counted)
                    const bool hintIn = inside (loopHint) && counted (loopHint);
                    fits = ! hintIn && ! (s.loopEnabled && plain && now + n - 1 >= s.probeAnyAt && room >= s.probeMin);
                    if (! fits)
                        why = hintIn ? 5 : 6;
                    else
                        why = 7;
                    // la tabla de bucles solo puede parar donde room >= probeKnown y now >= nextTry (arriba): con el
                    // bloque entero antes de nextTry, o sin room para eso, no hace falta mirarla (HYP-1 y DUB-1 la tienen
                    // con un reintento lejano: 71 y 56 M instrucciones interpretadas en 4 s por esto)
                    if (fits && s.loopEnabled && plain && s.anyLoops && room >= s.probeKnown && now + n - 1 >= s.nextTry)
                        fits = (b->slotMask & s.loopsMask) == 0 || [&]
                        {
                            for (uint32_t a = lo + 1; a <= hi; a += 2)  // (las instrucciones empiezan en media palabra)
                                if (s.loops[(a >> 1) & 63] == a)
                                    return false;
                            return true;
                        }();
                }
                if (fits && hasPcWin)
                {
                    why = 8;
                    fits = (pcWin[0][0] <= pc && hi <= pcWin[0][1]) || (pcWin[1][0] <= pc && hi <= pcWin[1][1]);
                }
                if (fits)
                {
                    *s.inIsr = ! irqLevels.empty();  // (solo la última, rti, lo cambia)
                    pcOut = false;
                    JitCtx c { this, &bus, now, s.cycles, s.sideEffects, s.side0 };
                    // la cadena: cuántas instrucciones caben sin que salte ninguna parada que no dependa del pc
                    uint64_t budget = std::min<uint64_t> (room, s.due - now);
                    // (la cadena no cruza un rti, que sale al epílogo: el estado plano de ahora vale para toda ella)
                    if (plain && s.loopEnabled && room >= s.probeMin)
                        budget = std::min<uint64_t> (budget, s.probeAnyAt > now ? s.probeAnyAt - now : 0);
                    c.budget = (uint32_t) budget;
                    c.stopA = s.stopA;
                    c.stopB = s.stopB;
                    c.loopEnabled = s.loopEnabled || s.hintEnabled ? 1 : 0;  // (la tabla solo con loopEnabled: loopsMask)
                    c.irqWatch = s.blockedPrio >= 0 ? 1 : 0;
                    // (los bloques encadenados, igual: toda la cadena antes de nextTry, o sin room para la tabla, no la miran)
                    c.loopsMask = s.loopEnabled && plain && s.anyLoops && room >= s.probeKnown && now + budget > s.nextTry ? s.loopsMask : 0;
                    if (hasPcWin)
                        std::memcpy (c.win, pcWin, sizeof c.win);
                    c.ramCw = jitRamCw;
                    if (jitPending != nullptr && jitPending->pc == pc && jitPending->to == jitPending->unlinked)
                    {
                        jitPending->to = b->entryB;
                        ++jitLinked;
                    }
                    // (otra que compartía su hueco de la itab pudo quitarle el sitio: se lo devuelve la próxima vez)
                    jitItab[(pc >> 1) & ((1u << kItabBits) - 1)] = { pc, 0, b->entryB };
                    jitEpochFor (c);
                    b->fn (&c);
                    jitPending = c.status == 0 ? (JitLink*) c.lastLink : nullptr;
                    ++jitExits[c.status != 0 ? 8 + (c.status & 7) : c.why & 63];
                    if (stepHist != nullptr && c.status == 0 && c.why == 2)
                        ++(*stepHist)[9u << 28 | (pc & 0x0fffffffu)];  // (--stepprofile) el destino de un enlace sin bloque
                    if (stepHist != nullptr && c.status == 1)
                        ++(*stepHist)[10u << 28 | (pc & 0x0fffffffu)];  // (--stepprofile) tras un acceso con efectos
                    ++jitRuns;
                    jitInsns += c.done;
                    if (c.status == 2)
                    {
                        ok = false;
                        return k + c.done;
                    }
                    k += c.done - 1;  // (más el ++k del for)
                    continue;
                }
            }
        }
        if (stepHist != nullptr)
            ++(*stepHist)[why << 28 | (pc & 0x0fffffffu)];
        *s.cycles = now;
        *s.inIsr = ! irqLevels.empty();
        bool t = false;
        if (hasPcWin)
            t = pcEnter (pc);
        else
            pcOut = false;  // (pcEnter sin ventanas)
        if (! stepImpl (bus))
        {
            ok = false;
            return k;
        }
        if (t)
        {
            trip = true;
            return k + 1;
        }
    }
    return k;
}

// Dirección justo después de units instrucciones desde pc; un if predicado cuenta como una unidad con sus partes y un
// rep incluye su bloque (como cuentan los nibbles de tamaño de "if (...) {", 2057 bloques del corpus según fm1-emu)
uint32_t Cpu::blockEnd (Bus& bus, uint32_t at, uint32_t units) const
{
    for (uint32_t u = 0; u < units; ++u)
    {
        uint64_t raw = 0;
        const auto* e = decodeAny (((uint64_t) bus.fetch32 (at + 4) << 32) | bus.fetch32 (at), raw);
        if (e == nullptr)
            return at;
        at += e->len;
        sv syn (e->syntax);
        while (! syn.empty() && syn.back() == ' ') syn.remove_suffix (1);
        if (syn.ends_with ('#'))
        {
            // un par de emisión doble (cabeza " #" + la siguiente) es una unidad
            uint64_t raw2 = 0;
            if (const auto* second = decodeAny (((uint64_t) bus.fetch32 (at + 4) << 32) | bus.fetch32 (at), raw2))
                at += second->len;
            continue;
        }
        const sv name (e->name);
        IfBlock b;
        if (e->len == 4 && name.starts_with ("if") && ! has (name, "goto"))
        {
            if (decodeIfBlock (raw, b))
            {
                at = blockEnd (bus, at, b.thenUnits);
                at = blockEnd (bus, at, b.elseUnits);
            }
        }
        else if (name == "rep_i_r" || name == "rep_i_i")
            at += 2 * ((uint32_t) ((raw >> 4) & 0xf) + 1);
    }
    return at;
}

static uint32_t ldW (Bus& bus, uint8_t w, bool sign, uint32_t a)
{
    if (w == 1) return sign ? sx8 (bus.read8 (a)) : bus.read8 (a);
    if (w == 2) return sign ? sx16 (bus.read16 (a)) : bus.read16 (a);
    return bus.read32 (a);
}

static void stW (Bus& bus, uint8_t w, uint32_t a, uint32_t val)
{
    if (w == 1) bus.write8 (a, (uint8_t) val);
    else if (w == 2) bus.write16 (a, (uint16_t) val);
    else bus.write32 (a, val);
}

// FastStX: lo que se escribe en addr (OpSet: val; el resto lee antes la memoria, sin signo)
static uint32_t stxValue (Bus& bus, const Fm1Pre& pre, uint32_t addr, uint32_t val)
{
    switch (pre.fcond)
    {
        case Fm1Pre::OpSet:    return val;
        case Fm1Pre::OpOr:     return ldW (bus, pre.fw, false, addr) | val;
        case Fm1Pre::OpAnd:    return ldW (bus, pre.fw, false, addr) & val;
        case Fm1Pre::OpXor:    return ldW (bus, pre.fw, false, addr) ^ val;
        case Fm1Pre::OpAdd:    return ldW (bus, pre.fw, false, addr) + val;
        case Fm1Pre::OpShl:    return ldW (bus, pre.fw, false, addr) << (val & 31);
        case Fm1Pre::OpShr:    return ldW (bus, pre.fw, false, addr) >> (val & 31);
        case Fm1Pre::OpSar:    return (uint32_t) ((int32_t) ldW (bus, pre.fw, false, addr) >> (val & 31));
        case Fm1Pre::OpAndNot: return ldW (bus, pre.fw, false, addr) & ~val;
        default:               return ldW (bus, pre.fw, false, addr) - val;
    }
}

int Cpu::jitMemSlow (JitCtx* c, uint32_t j, const Line* l, uint32_t addr)
{
    auto& cpu = *c->cpu;
    const auto& pre = l->pre;
    *c->cycles = c->now + j;
    cpu.fault = Fault::None;
    c->done = c->base + j;
    if (cpu.jitOpHist != nullptr)
        ++(*cpu.jitOpHist)[(uint32_t) pre.fast << 24 | (uint32_t) (pre.route & 0xff) << 16 | (uint32_t) (pre.fmode & 0xff) << 8
                           | (pre.fidx ? 0x80u : 0u) | (pre.fcond & 0x7fu)];
    if (cpu.jitSlowPages != nullptr)
        ++(*cpu.jitSlowPages)[addr >> 8 | (pre.fast == Fm1Pre::FastLd || pre.fast == Fm1Pre::FastLdX ? 0u : 1u << 31)];
    // Las palabras de algunos periféricos (Bus::ioView, solo cpu0: el contador del TIMER4 y el P33) sin el camino general
    // del bus: un adaptador que las prueba antes (cargas, almacenamientos y lectura-modificación-escritura). En código
    // nativo en cada carga, el código crecía ~110 B por carga y V15 llenaba el búfer de 16 MiB
    struct IoBus final : Bus
    {
        Bus& b;
        const Bus::IoView& io;
        IoBus (Bus& bb, const Bus::IoView& v) : b (bb), io (v) {}
        uint8_t read8 (uint32_t a) override { return b.read8 (a); }
        uint16_t read16 (uint32_t a) override { return b.read16 (a); }
        uint32_t read32 (uint32_t a) override { uint32_t v; return io.load (io.ctx, a, v) ? v : b.read32 (a); }
        void write8 (uint32_t a, uint8_t v) override { b.write8 (a, v); }
        void write16 (uint32_t a, uint16_t v) override { b.write16 (a, v); }
        void write32 (uint32_t a, uint32_t v) override { if (! io.store (io.ctx, a, v)) b.write32 (a, v); }
    } ioBus { *c->bus, cpu.jitIo };
    auto& bus = cpu.jitIoOk ? (Bus&) ioBus : *c->bus;
    if (pre.fast == Fm1Pre::FastLd || pre.fast == Fm1Pre::FastLdX)
        cpu.regs[pre.fd] = ldW (bus, pre.fw, pre.fsign, addr);
    else if (pre.fast == Fm1Pre::FastSt)
        stW (bus, pre.fw, addr, cpu.regs[pre.fd]);
    else
    {
        const uint32_t val = pre.fsrc == Fm1Pre::SrcReg ? cpu.regs[pre.fd] : pre.fsrc == Fm1Pre::SrcRets ? cpu.rets : (uint32_t) pre.foff;
        stW (bus, pre.fw, addr, stxValue (bus, pre, addr, val));
    }
    cpu.finish (false, 0, l->pc + l->len);
    c->done = c->base + j + 1;
    if (*c->sideEffects != c->side0)
    {
        c->status = 1;
        return 1;
    }
    return 0;
}

// Ruta rápida: las formas comunes de exec_syntax con sus operandos ya resueltos (misma semántica, ver computeFast). En
// línea en step y en la ráfaga; el resto (rutas crudas, exec_syntax) en execRoute, fuera de línea: su marco de pila es
// mucho mayor y no lo paga cada instrucción
#if defined(_MSC_VER)
__declspec(noinline)
#endif
bool Cpu::execFast (Bus& bus, const Line& l, uint32_t nextPc)
{
    const auto raw = l.raw;
    const auto& pre = l.pre;
    bool jumped = false;
    uint32_t target = 0;
    const auto jumpTo = [&] (uint32_t t) { jumped = true; target = t; };
    const auto rhsVal = [this] (Rhs x) -> uint32_t
    {
        switch (x.kind)
        {
            case Fm1Pre::RhsReg: return regs[x.v & 15];
            case Fm1Pre::RhsImm: return x.v;
            default:             return 1u << (regs[x.v & 15] & 31);
        }
    };
    (void) raw;
    {
        switch (pre.fast)
        {
            case Fm1Pre::FastLd:
            {
                const auto addr = pre.fsp ? sp + pre.fimm : pre.fidx ? regs[pre.fa] + (regs[pre.fb] << pre.fsh) : regs[pre.fa] + pre.fimm;
                regs[pre.fd] = ldW (bus, pre.fw, pre.fsign, addr);
                break;
            }
            case Fm1Pre::FastSt:
            {
                const auto addr = pre.fsp ? sp + pre.fimm : pre.fidx ? regs[pre.fa] + (regs[pre.fb] << pre.fsh) : regs[pre.fa] + pre.fimm;
                stW (bus, pre.fw, addr, regs[pre.fd]);
                break;
            }
            case Fm1Pre::FastBrI:
                if (condEval ((Cond) pre.fcond, regs[pre.fa], pre.fimm))
                {
                    jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff));
                    // quizá un bucle de retardo contado (skipCountedLoop) o, "<" hacia atrás corto (hasta 32 B), una espera
                    // con el contador del TIMER4 (Machine::LoopSkip::waitOk)
                    if (pre.foff < 0 && ((Cond) pre.fcond == Cond::Ne
                                         || (pre.foff >= -32 && ((Cond) pre.fcond == Cond::LtU || (Cond) pre.fcond == Cond::LtS))))
                        loopHint = target;
                }
                break;
            case Fm1Pre::FastBrR:
                if (condEval ((Cond) pre.fcond, regs[pre.fa], regs[pre.fb]))
                {
                    jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff));
                    // un salto atrás corto con "<": quizá un retardo con el contador en memoria (skipCountedLoop). Solo
                    // cuerpos de hasta 16 B, para no mirar en cada vuelta los bucles de DSP
                    if (pre.foff < 0 && pre.foff >= -16 && ((Cond) pre.fcond == Cond::LtU || (Cond) pre.fcond == Cond::LtS))
                        loopHint = target;
                }
                break;
            case Fm1Pre::FastAluI: regs[pre.fd] = aluF ((Fm1Pre::AluOp) pre.fcond, regs[pre.fa], pre.fimm); break;
            case Fm1Pre::FastAluR:
                regs[pre.fd] = aluF ((Fm1Pre::AluOp) pre.fcond, regs[pre.fa], pre.fidx ? 1u << (regs[pre.fb] & 31) : regs[pre.fb]);
                break;
            case Fm1Pre::FastMov: regs[pre.fd] = regs[pre.fa]; break;
            case Fm1Pre::FastMovI: regs[pre.fd] = pre.fimm; break;
            case Fm1Pre::FastGoto: jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff)); break;
            case Fm1Pre::FastCall: rets = nextPc; jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff)); break;
            case Fm1Pre::FastRts: jumpTo (rets); break;
            case Fm1Pre::FastPart:
            {
                const auto x = regs[pre.fa];
                uint32_t y;
                switch (pre.fsh)
                {
                    case 0:  y = x & 0xff; break;
                    case 1:  y = sx8 (x); break;
                    case 2:  y = x & 0xffff; break;
                    case 3:  y = sx16 (x); break;
                    case 4:  y = x >> 16; break;
                    case 5:  y = sx16 (x >> 16); break;
                    case 6:  y = (x >> 8) & 0xff; break;
                    case 7:  y = (x >> 16) & 0xff; break;
                    default: y = x >> 24; break;
                }
                regs[pre.fd] = y;
                break;
            }
            case Fm1Pre::FastLdX:
            {
                uint32_t addr, inc = 0;
                bool post = false;
                switch (pre.fmode)
                {
                    case Fm1Pre::MemPostImm: addr = regs[pre.fa]; inc = pre.fimm; post = true; break;
                    case Fm1Pre::MemPostR:   addr = regs[pre.fa]; inc = regs[pre.fb]; post = true; break;
                    case Fm1Pre::MemPreImm:  regs[pre.fa] += pre.fimm; addr = regs[pre.fa]; break;
                    default:                 regs[pre.fa] += regs[pre.fb]; addr = regs[pre.fa]; break;
                }
                regs[pre.fd] = ldW (bus, pre.fw, pre.fsign, addr);
                if (post)
                    regs[pre.fa] += inc;
                break;
            }
            case Fm1Pre::FastStX:
            {
                uint32_t addr, inc = 0;
                bool post = false;
                switch (pre.fmode)
                {
                    case Fm1Pre::MemRImm:    addr = regs[pre.fa] + pre.fimm; break;
                    case Fm1Pre::MemSpImm:   addr = sp + pre.fimm; break;
                    case Fm1Pre::MemSp:      addr = sp; break;
                    case Fm1Pre::MemRR:
                    case Fm1Pre::MemRRShl:   addr = regs[pre.fa] + (regs[pre.fb] << pre.fsh); break;
                    case Fm1Pre::MemPostImm: addr = regs[pre.fa]; inc = pre.fimm; post = true; break;
                    case Fm1Pre::MemPostR:   addr = regs[pre.fa]; inc = regs[pre.fb]; post = true; break;
                    case Fm1Pre::MemPreImm:  regs[pre.fa] += pre.fimm; addr = regs[pre.fa]; break;
                    case Fm1Pre::MemPreR:    regs[pre.fa] += regs[pre.fb]; addr = regs[pre.fa]; break;
                    default:                 sp -= 4; addr = sp; break;
                }
                const uint32_t val = pre.fsrc == Fm1Pre::SrcReg ? regs[pre.fd] : pre.fsrc == Fm1Pre::SrcRets ? rets : (uint32_t) pre.foff;
                stW (bus, pre.fw, addr, stxValue (bus, pre, addr, val));
                if (post)
                    regs[pre.fa] += inc;
                break;
            }
            case Fm1Pre::FastSpAdd: sp += pre.fimm; break;
            case Fm1Pre::FastSpPlus: regs[pre.fd] = sp + pre.fimm; break;
            case Fm1Pre::FastCnum: regs[pre.fd] = coreId; break;
            case Fm1Pre::FastField:
            {
                const auto src = regs[pre.fa];
                const uint32_t p = pre.fsh, ln = pre.fw;
                const auto mask = ln == 0 ? 0xffffffffu : (1u << ln) - 1;
                if (pre.fcond == 0) regs[pre.fd] = (src >> p) & mask;
                else if (pre.fcond == 1) regs[pre.fd] = ln == 0 ? (src >> p) : (uint32_t) ((int32_t) ((src >> p) << (32 - ln)) >> (32 - ln));
                else regs[pre.fd] = (regs[pre.fd] & ~(mask << p)) | ((src & mask) << p);
                break;
            }
            case Fm1Pre::FastAdc: regs[pre.fd] = addFlags (regs[pre.fa], regs[pre.fb], (flags & kFlagC) != 0 ? 1u : 0u, flags); break;
            case Fm1Pre::FastIe: ie = pre.fimm != 0; break;
            case Fm1Pre::FastIcfgRd: regs[pre.fd] = icfg(); break;
            case Fm1Pre::FastIcfgWr: setIcfg (regs[pre.fd]); break;
            case Fm1Pre::FastAndNot: regs[pre.fd] = regs[pre.fa] & ~regs[pre.fb]; break;
            case Fm1Pre::FastShift:
            {
                const auto x = regs[pre.fa];
                const uint32_t c = pre.fidx ? (regs[pre.fb] & 31) : pre.fimm;
                uint32_t y;
                switch (pre.fcond)
                {
                    case 0:  y = c >= 32 ? 0 : x << c; break;
                    case 1:  y = c >= 32 ? 0 : x >> c; break;
                    case 2:  y = c >= 32 ? (uint32_t) ((int32_t) x >> 31) : (uint32_t) ((int32_t) x >> c); break;
                    default: y = qasl (x, c); break;
                }
                regs[pre.fd] = y;
                break;
            }
            case Fm1Pre::FastDecBr:
                regs[pre.fa] -= 1;
                if (condEval ((Cond) pre.fcond, regs[pre.fa], pre.fimm))
                    jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff));
                break;
            case Fm1Pre::FastPopPc:
            {
                const auto t = bus.read32 (sp);
                sp += 4;
                jumpTo (t);
                break;
            }
            case Fm1Pre::FastDiv:
            {
                // división entre 0 = 0 (como fm1-emu); INT32_MIN / -1 da INT32_MIN (wrapping_div) y su resto 0
                const auto a = regs[pre.fa], b = regs[pre.fb];
                const bool sgn = (pre.fcond & 1) != 0, rem = (pre.fcond & 2) != 0;
                uint32_t y;
                if (b == 0) y = 0;
                else if (! sgn) y = rem ? a % b : a / b;
                else if ((int32_t) a == INT32_MIN && (int32_t) b == -1) y = rem ? 0u : a;
                else y = rem ? (uint32_t) ((int32_t) a % (int32_t) b) : (uint32_t) ((int32_t) a / (int32_t) b);
                regs[pre.fd] = y;
                break;
            }
            case Fm1Pre::FastAbs: { const auto x = regs[pre.fa]; regs[pre.fd] = (int32_t) x < 0 ? 0u - x : x; break; }
            case Fm1Pre::FastNot: regs[pre.fd] = ~regs[pre.fa]; break;
            case Fm1Pre::FastTb:
            {
                const auto idx = regs[pre.fa];
                const auto e = pre.fw == 1 ? (uint32_t) bus.read8 (nextPc + idx) : (uint32_t) bus.read16 (nextPc + idx);
                jumpTo (nextPc + 2 * e);
                break;
            }
            case Fm1Pre::FastCallR: { const auto t = regs[pre.fa]; rets = nextPc; jumpTo (t); break; }
            case Fm1Pre::FastRti: jumpTo (doRti()); break;
            case Fm1Pre::FastPushList:
                for (int i = 15; i >= 0; --i)
                    if (((pre.fimm >> i) & 1) != 0)
                    {
                        sp -= 4;
                        bus.write32 (sp, regs[i]);
                    }
                break;
            case Fm1Pre::FastPopList:
                for (int i = 0; i < 16; ++i)
                    if (((pre.fimm >> i) & 1) != 0)
                    {
                        regs[i] = bus.read32 (sp);
                        sp += 4;
                    }
                break;
            case Fm1Pre::FastPushRets:  // (ruta 26)
                sp -= 4;
                bus.write32 (sp, rets);
                for (int i = 15; i >= 0; --i)
                    if (((pre.fimm >> i) & 1) != 0)
                    {
                        sp -= 4;
                        bus.write32 (sp, regs[i]);
                    }
                break;
            case Fm1Pre::FastPopRetPc:  // (ruta 28)
            {
                for (int i = 0; i < 16; ++i)
                    if (((pre.fimm >> i) & 1) != 0)
                    {
                        regs[i] = bus.read32 (sp);
                        sp += 4;
                    }
                const auto t = bus.read32 (sp);
                sp += 4;
                jumpTo (t);
                break;
            }
            case Fm1Pre::FastBitBr:  // (ruta 0)
            {
                const auto m = pre.fmode == Fm1Pre::RhsReg ? regs[pre.fb] : pre.fmode == Fm1Pre::RhsImm ? pre.fimm
                                                                                                       : 1u << (regs[pre.fb] & 31);
                if (((regs[pre.fa] & m) != 0) == (pre.fcond != 0))
                    jumpTo ((uint32_t) ((int64_t) nextPc + pre.foff));
                break;
            }
            case Fm1Pre::FastNop: break;
            case Fm1Pre::FastMovPair: regs[pre.fd] = pre.fimm; regs[pre.fb] = (uint32_t) pre.foff; break;
            case Fm1Pre::FastMovPairR:
            {
                const auto a = regs[pre.fimm & 15], b = regs[pre.fa];
                regs[pre.fb] = a;
                regs[pre.fd] = b;
                break;
            }
            case Fm1Pre::FastSregList: sregList (bus, l.entry->canon); break;
            case Fm1Pre::FastBlock:
            {
                const bool store = (pre.fcond & 1) != 0, wb = (pre.fcond & 2) != 0, down = (pre.fcond & 4) != 0;
                const auto n = (uint32_t) std::popcount (pre.fimm);
                const auto start = down ? regs[pre.fa] - 4u * n : regs[pre.fa];
                auto addr = start;
                for (int i = 0; i < 16; ++i)
                    if (((pre.fimm >> i) & 1) != 0)
                    {
                        if (store) bus.write32 (addr, regs[i]);
                        else regs[i] = bus.read32 (addr);
                        addr += 4;
                    }
                if (wb)
                    regs[pre.fa] = down ? start : addr;
                break;
            }
            case Fm1Pre::FastExecRaw: execRaw (bus, (uint8_t) pre.route, (uint32_t) raw); break;
            case Fm1Pre::FastNone: break;
        }
        finish (jumped, target, nextPc);
        return true;
    }
}

FM1_INLINE bool Cpu::execute (Bus& bus, const Line& l, uint32_t nextPc)
{
    if (fastPath && l.pre.fast != Fm1Pre::FastNone)
        return execFast (bus, l, nextPc);
    return execRoute (bus, l, nextPc);
}

bool Cpu::execRoute (Bus& bus, const Line& l, uint32_t nextPc)
{
    const auto raw = l.raw;
    const auto& pre = l.pre;
    bool jumped = false;
    uint32_t target = 0;
    const auto jumpTo = [&] (uint32_t t) { jumped = true; target = t; };
    const auto rhsVal = [this] (Rhs x) -> uint32_t
    {
        switch (x.kind)
        {
            case Fm1Pre::RhsReg: return regs[x.v & 15];
            case Fm1Pre::RhsImm: return x.v;
            default:             return 1u << (regs[x.v & 15] & 31);
        }
    };

    // (lo que unas rutas leían del nombre está en pre.nameKind: strlen en cada instrucción era el 9 % del tiempo)
    switch (pre.route)
    {
        case 0:
            if (((regs[pre.btReg] & rhsVal (pre.btMask)) != 0) == pre.btNe)
                jumpTo ((uint32_t) ((int64_t) nextPc + pre.btOff));
            break;
        case 1:
        {
            const auto rhs = rhsVal (pre.aluRhs);
            const auto lhs = regs[pre.aluSrc];
            if (! pre.aluDstMem)
            {
                const bool arith = pre.aluOp == Fm1Pre::Add || pre.aluOp == Fm1Pre::Sub || pre.aluOp == Fm1Pre::RSub;
                regs[pre.aluDst] = arith ? aluF (pre.aluOp, lhs, rhs) : alu (pre.aluOp, lhs, rhs);
            }
            else
            {
                const auto addr = (uint32_t) ((int64_t) regs[pre.aluSrc] + pre.aluMemOff);
                bus.write32 (addr, alu (pre.aluOp, bus.read32 (addr), rhs));
            }
            break;
        }
        case 2: break;
        case 3:
            // lockset / lockclr: el cerrojo hardware que comparten los núcleos; si lo tiene el otro, se reintenta
            if (! bus.hwLock (coreId, pre.nameKind == 1))
                jumpTo (pc);
            break;
        case 4:
        {
            // reg = bits(0,2) | bit7 << 3; imm = concat((8,12), (3,5)); la familia c0 14 es "rN = 0" según el corpus
            const auto rr = (int) ((raw & 7) | (((raw >> 7) & 1) << 3));
            uint32_t imm = 0;
            if (! ((raw & 0xc0) == 0xc0 && ((raw >> 8) & 0xff) == 0x14))
                imm = (uint32_t) ((raw >> 8) & 0x1f) | ((uint32_t) ((raw >> 3) & 7) << 5);
            regs[rr] = imm;
            break;
        }
        case 5: sp = (uint32_t) (raw >> 16); break;
        case 6: ssp = (uint32_t) (raw >> 16); break;
        case 7: usp = (uint32_t) (raw >> 16); break;
        case 8: regs[(raw >> 28) & 0xf] = composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff)); break;
        case 9:
        {
            // [R(base)+off] |=/&= R(src): base = b3 >> 4; src = b3 & 0xf; off = b1
            const auto addr = regs[(raw >> 28) & 0xf] + (uint32_t) ((raw >> 8) & 0xff);
            const auto cur = bus.read32 (addr);
            const auto src = regs[(raw >> 24) & 0xf];
            bus.write32 (addr, pre.nameKind == 1 ? (cur & src) : (cur | src));
            break;
        }
        case 10:
        {
            // R = R <op> #i de 2 bytes (máscara e088): dst (0,2), src (4,6), cuenta (8,12), 0 = 32
            const auto d = (int) (raw & 7);
            auto shc = (uint32_t) ((raw >> 8) & 0x1f);
            if (shc == 0) shc = 32;
            const auto x = regs[(raw >> 4) & 7];
            if (pre.nameKind == 1) regs[d] = shc >= 32 ? 0 : x >> shc;
            else if (pre.nameKind == 2) regs[d] = (uint32_t) ((int32_t) x >> std::min<uint32_t> (shc, 31));
            else regs[d] = shc >= 32 ? 0 : x << shc;
            break;
        }
        case 11:
        {
            // if[s] (rN <op> #imm) goto #off de 4 bytes (5302 muestras según fm1-emu): reg bits(0,3); byte1 la familia,
            // bit7 la op; imm = bits(25,31) | bits(4,6) << 7, 10 bits, con signo en ==/!= y en las familias con signo;
            // las sin signo comparan con extensión de ceros (supuesto (fm1-emu): imm >= 512); off = 2·sext9 desde pc + 4
            const auto rv = regs[raw & 0xf];
            const auto fam = (raw >> 8) & 0xff;
            const bool alt = (raw & 0x80) != 0;
            const auto imm10 = (uint32_t) (((raw >> 25) & 0x7f) | (((raw >> 4) & 7) << 7));
            const auto immS = (imm10 & 0x200) != 0 ? (imm10 | ~0x3ffu) : imm10;
            const auto f = (int64_t) (((raw >> 16) & 0xff) | (((raw >> 24) & 1) << 8));
            const auto off = 2 * ((f & 0x100) != 0 ? f - 0x200 : f);
            bool taken;
            if (fam == 0xf8) taken = alt ? rv != immS : rv == immS;
            else if (fam == 0xf9) taken = alt ? rv < imm10 : rv >= imm10;
            else if (fam == 0xfc) taken = alt ? rv <= imm10 : rv > imm10;
            else if (fam == 0xfd) taken = alt ? (int32_t) rv < (int32_t) immS : (int32_t) rv >= (int32_t) immS;
            else if (fam == 0xfe && ! alt) taken = (int32_t) rv > (int32_t) immS;
            else taken = (int32_t) rv <= (int32_t) immS;
            if (taken)
                jumpTo ((uint32_t) ((int64_t) pc + 4 + off));
            break;
        }
        case 12:
        {
            // if[s] (rN <op> #imm) goto #off de 6 bytes (xx ff): bit0 de byte0 = alt, bits(1,3) = familia, bit5 = tipo de
            // inmediato: 0 sext12(bits(16,27)) (ceros en las familias sin signo), 1 compuesto; reg = bits(28,31);
            // off = 2·sext16(bits(32,47))
            const auto b0 = raw & 0xff;
            const auto fam = (b0 >> 1) & 7;
            uint32_t imm;
            if ((b0 & 0x20) != 0)
                imm = composedImm ((uint32_t) ((raw >> 24) & 0xf), (uint32_t) ((raw >> 16) & 0xff));
            else
            {
                imm = (uint32_t) ((raw >> 16) & 0xfff);
                if ((imm & 0x800) != 0 && ! (fam == 1 || fam == 4)) imm |= ~0xfffu;
            }
            if (cmpCond (fam, (b0 & 1) != 0, regs[(raw >> 28) & 0xf], imm))
                jumpTo ((uint32_t) ((int64_t) nextPc + 2 * (int64_t) (int16_t) (uint16_t) (raw >> 32)));
            break;
        }
        case 13:
        {
            // (decodificada en computePre)
            const auto fam = (uint64_t) pre.cbFam;
            const bool alt = pre.cbAlt;
            const auto off = pre.cbOff;
            if (cmpCond (fam, alt, regs[pre.cbA], regs[pre.cbB]))
            {
                jumpTo ((uint32_t) ((int64_t) nextPc + off));
                // salto atrás corto con "<": quizá un retardo con el contador en memoria (skipCountedLoop); solo cuerpos de
                // hasta 16 B, para no mirar en cada vuelta los bucles de DSP
                if (off < 0 && off >= -16 && (fam == 1 || fam == 5) && alt)
                    loopHint = target;
            }
            break;
        }
        case 14:
        {
            // bloque predicado if (rA <op> x) { then... } [else { ... }] (decodificado en computePre)
            const auto a = regs[pre.cbA];
            const auto b = rhsVal (pre.ibRhs);
            const bool taken = pre.cbFam == 2 ? (((a & b) != 0) == pre.cbAlt) : cmpCond (pre.cbFam, pre.cbAlt, a, b);
            uint32_t thenEnd, elseEnd;
            if (l.ifKnown)
            {
                thenEnd = l.ifThenEnd;
                elseEnd = l.ifElseEnd;
            }
            else
            {
                thenEnd = blockEnd (bus, nextPc, pre.ibThen);
                elseEnd = blockEnd (bus, thenEnd, pre.ibElse);
                if (l.pc >= 0x02000000u && l.pc < 0x04000000u)  // (en la XIP el código no cambia, como supone fetch)
                {
                    l.ifThenEnd = thenEnd;
                    l.ifElseEnd = elseEnd;
                    l.ifKnown = true;
                }
            }
            if (taken)
            {
                if (pre.ibElse > 0)
                {
                    std::erase_if (predSkips, [thenEnd] (const PredSkip& p) { return p.thenEnd == thenEnd; });
                    if (predSkips.size() >= kMaxPred)
                        return fail (Fault::PredOverflow, &l);
                    predSkips.push_back ({ thenEnd, elseEnd, nextPc });
                }
            }
            else
                jumpTo (thenEnd);
            break;
        }
        case 15:
        {
            // R = R.b0|.l (u|s) (xx 17): d = bits(0,2), s = bits(4,6), bit3 = con signo, bit7 = media palabra
            const auto x = regs[(raw >> 4) & 7];
            const bool sign = (raw & 8) != 0;
            if ((raw & 0x80) == 0) regs[raw & 7] = sign ? sx8 (x) : (x & 0xff);
            else regs[raw & 7] = sign ? sx16 (x) : (x & 0xffff);
            break;
        }
        case 16: case 18: case 19: case 21: case 22: case 32: case 33: case 34: case 35: case 36: case 37: case 38:
        case 39: case 40: case 41:
            execRaw (bus, (uint8_t) pre.route, (uint32_t) raw);
            break;
        case 27:
            execRaw (bus, l.len == 4 ? kRawPopRetsMask : (uint8_t) 27, (uint32_t) raw);
            break;
        case 17:
        {
            // 50..57 ec/ed/ee: R = [rB+#i] / [rB+#i] = R con variantes b/h y sin actualizar la base. Palabra/media:
            // store = bit16, off = sext10(f & ~1 | bit0 << 8 | bit1 << 9), bit2 = con signo; byte: store = bit1,
            // con signo = bit2, off = bit0 ? sext8(f) : f
            const uint8_t w = ((raw >> 8) & 0xff) == 0xec ? 4 : ((raw >> 8) & 0xff) == 0xed ? 2 : 1;
            const auto d = (int) ((raw >> 28) & 0xf), b = (int) ((raw >> 20) & 0xf);
            const auto f = (uint32_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 0xf) << 4));
            bool store, sign;
            int32_t off;
            if (w == 1)
            {
                off = (raw & 1) != 0 ? (int32_t) f - 256 : (int32_t) f;
                store = ((raw >> 1) & 1) != 0;
                sign = ((raw >> 2) & 1) != 0;
            }
            else
            {
                const auto x = (f & ~1u) | ((uint32_t) (raw & 1) << 8) | ((uint32_t) ((raw >> 1) & 1) << 9);
                off = (x & 0x200) != 0 ? (int32_t) x - 0x400 : (int32_t) x;
                store = ((raw >> 16) & 1) != 0;
                sign = w == 2 && ((raw >> 2) & 1) != 0;
            }
            const auto addr = regs[b] + (uint32_t) off;
            if (store) stW (bus, w, addr, regs[d]);
            else regs[d] = ldW (bus, w, sign, addr);
            break;
        }
        case 20:
        {
            // [rB + rI << s] indexados (d8 ec/ed/ee): dato bits(28,31), base bits(20,23), índice bits(24,27); subop
            // bits(16,19): ec 2 ld, 3 st, a/b con << 2; ed 0 ld u, 1 st, 2 ld s, 8/9/a con << 1; ee 0 ld u, 1 st, 2 ld s
            const auto kind = (raw >> 8) & 0xff;
            const auto sub = (raw >> 16) & 0xf;
            const auto d = (int) ((raw >> 28) & 0xf);
            const auto shift = (sub & 8) != 0 ? (kind == 0xec ? 2 : 1) : 0;
            const auto addr = regs[(raw >> 20) & 0xf] + (regs[(raw >> 24) & 0xf] << shift);
            const auto op = sub & 3;
            if (kind == 0xec && op == 2) regs[d] = bus.read32 (addr);
            else if (kind == 0xec && op == 3) bus.write32 (addr, regs[d]);
            else if (kind == 0xed && op == 0) regs[d] = bus.read16 (addr);
            else if (kind == 0xed && op == 1) bus.write16 (addr, (uint16_t) regs[d]);
            else if (kind == 0xed && op == 2) regs[d] = sx16 (bus.read16 (addr));
            else if (kind == 0xee && op == 0) regs[d] = bus.read8 (addr);
            else if (kind == 0xee && op == 1) bus.write8 (addr, (uint8_t) regs[d]);
            else if (kind == 0xee && op == 2) regs[d] = sx8 (bus.read8 (addr));
            else return fail (Fault::Unsupported, &l);
            break;
        }
        case 23:
        {
            // testset b[rN]: prueba y marca atómica de un byte. Supuesto (fm1-emu): cc = (viejo != 0) ("ocupado"),
            // byte |= 0x80; el SDK espera con "testset; ifeq goto reintento"
            const auto addr = regs[raw & 0xf];
            const auto old = bus.read8 (addr);
            cc = old != 0;
            bus.write8 (addr, (uint8_t) (old | 0x80));
            if (old != 0 && bus.fetch32 (nextPc) == 0xfffde840u)  // 40 e8 fd ff: el cerrojo de byte del SDK
                bus.spin (coreId, addr);
            break;
        }
        case 24:
            // ifeq/ifne goto #off (40/41 e8): off = 2·sext16(bits(16,31))
            if (cc == ((raw & 1) == 0))
                jumpTo ((uint32_t) ((int64_t) nextPc + 2 * (int64_t) (int16_t) (uint16_t) (raw >> 16)));
            break;
        case 25:
        {
            const auto val = (uint32_t) slot (l, 0);
            const bool cond = pre.nameKind == 1 ? rets != val : rets == val;
            if (cond)
            {
                const auto off = slot (l, 1);
                jumpTo ((uint32_t) ((int64_t) pc + l.len + off));
            }
            break;
        }
        case 26:
            if (l.len == 4)
            {
                // d9 e8 <máscara>: [--sp] = {rets, registros de la máscara}, rets primero (dirección más alta)
                const auto mask = (uint32_t) ((raw >> 16) & 0xffff);
                sp -= 4;
                bus.write32 (sp, rets);
                for (int i = 15; i >= 0; --i)
                    if (((mask >> i) & 1) != 0)
                    {
                        sp -= 4;
                        bus.write32 (sp, regs[i]);
                    }
            }
            else
            {
                // [--sp] = {rets, rN..rB}: n = bits(0,3); lista = rets, [max(n,3)..min(n,4)] descendente
                const auto n = (int) (raw & 0xf);
                const int top = std::max (n, 3), bot = std::min (n, 4);
                sp -= 4;
                bus.write32 (sp, rets);
                for (int i = top; i >= bot; --i)
                {
                    sp -= 4;
                    bus.write32 (sp, regs[i]);
                }
            }
            break;
        case 28:
            if (l.len == 4)
            {
                // d5 e8 <máscara>: {pc, registros} = [sp++], los registros de menor a mayor, luego pc
                const auto mask = (uint32_t) ((raw >> 16) & 0xffff);
                for (int i = 0; i < 16; ++i)
                    if (((mask >> i) & 1) != 0)
                    {
                        regs[i] = bus.read32 (sp);
                        sp += 4;
                    }
            }
            else
            {
                // {pc, rN..rB} = [sp++]: [min(n,4)..max(n,3)] ascendente y luego pc
                const auto n = (int) (raw & 0xf);
                for (int i = std::min (n, 4); i <= std::max (n, 3); ++i)
                {
                    regs[i] = bus.read32 (sp);
                    sp += 4;
                }
            }
            jumpTo (bus.read32 (sp));
            sp += 4;
            break;
        case 29:
        {
            // rep N rR { (03 xx): reg = bits(0,3), N = 2·(bits(4,7) + 1); rep N #k { (8x xx): k = bits(8,12) + 1.
            // El bloque son los N bytes tras la instrucción. La cuenta se fija aquí: la forma registro deja el
            // registro a 0. Una cuenta 0 se salta el bloque (supuesto (fm1-emu), pendiente de confirmar en el aparato).
            const auto n = 2 * ((uint32_t) ((raw >> 4) & 0xf) + 1);
            repStart = nextPc;
            repEnd = nextPc + n;
            if (pre.nameKind == 1)  // rep_i_r
            {
                repCount = regs[raw & 0xf];
                regs[raw & 0xf] = 0;
            }
            else
                repCount = (uint32_t) ((raw >> 8) & 0x1f) + 1;
            if (repCount == 0)
            {
                jumpTo (repEnd);
                repEnd = 0;
            }
            break;
        }
        case kRouteFpu:
        {
            uint8_t op, d, a, b;
            decodeFpu (raw, op, d, a, b);
            regs[d] = fpuD (op, regs[d], regs[a], regs[b]);
            break;
        }
        case kRouteSyntax:
        {
            if (synHist != nullptr)
                ++(*synHist)[l.entry];
            missingSlot = false;
            bool hasJump = false;
            uint32_t j = 0;
            const bool ok = execSyntax (bus, l, nextPc, hasJump, j);
            if (! ok || missingSlot)
                return fail (Fault::Unsupported, &l);
            if (hasJump)
                jumpTo (j);
            break;
        }
        default:
            return fail (Fault::Unsupported, &l);
    }
    if (missingSlot)
        return fail (Fault::Unsupported, &l);
    finish (jumped, target, nextPc);
    return true;
}

void Cpu::execRaw (Bus& bus, uint8_t route, uint32_t raw32)
{
    const auto raw = (uint64_t) raw32;
    switch (route)
    {
        case kRouteFpu:
        {
            // la FPU (como su caso en execRoute)
            uint8_t op, d, a, b;
            decodeFpu (raw, op, d, a, b);
            regs[d] = fpuD (op, regs[d], regs[a], regs[b]);
            break;
        }
        case 16:
        {
            // pares de 64 bits rH_rL = d[...] / d[...] = rH_rL (decode_pair_mem); el bajo en la dirección menor
            const auto m = decodePairMem (raw);
            const int hi = 2 * m.pair + 1, lo = 2 * m.pair;
            const auto base = m.base >= 0 ? regs[m.base] : sp;
            const auto step = m.index >= 0 ? regs[m.index] : (uint32_t) m.off;
            const auto addr = m.post ? base : base + step;
            if (m.base >= 0 && (m.pre || m.post))
                regs[m.base] = base + step;  // la actualización lee el índice antes de que una carga lo pise
            if (m.store)
            {
                bus.write32 (addr, regs[lo]);
                bus.write32 (addr + 4, regs[hi]);
            }
            else
            {
                regs[lo] = bus.read32 (addr);
                regs[hi] = bus.read32 (addr + 4);
            }
            break;
        }
        case 18: case 19:
        {
            // un registro con actualización de la base: el preincremento antes del acceso, el postincremento después
            const auto m = decodeIncMem (route, raw);
            const auto base = regs[m.b];
            const auto next = base + (uint32_t) m.inc;
            const auto a = m.post ? base : next;
            if (m.pre) regs[m.b] = next;
            if (m.store) stW (bus, m.w, a, regs[m.d]);
            else regs[m.d] = ldW (bus, m.w, m.sign, a);
            if (m.post) regs[m.b] = next;
            break;
        }
        case 35:
        {
            HalfMem m;
            halfMem (raw, m);
            const auto a = regs[m.b] + (uint32_t) m.off;
            if (m.pre) regs[m.b] = a;
            if (m.store) bus.write16 (a, (uint16_t) (regs[m.d] >> (m.flag ? 16 : 0)));
            else
            {
                const auto x = bus.read16 (a);
                regs[m.d] = m.flag ? sx16 (x) : x;
            }
            break;
        }
        case 36: regs[(raw >> 28) & 0xf] = (uint32_t) std::countl_zero (regs[(raw >> 24) & 0xf]); break;
        case 37:
        {
            SpMem m;
            spMemRaw (raw, m);
            const auto a = sp + m.off;
            if (m.store) bus.write16 (a, (uint16_t) regs[m.d]);
            else regs[m.d] = ldW (bus, m.w, m.sign, a);
            break;
        }
        case 38:
        {
            const auto d = (int) (raw & 0xe), s = (int) ((raw >> 4) & 0xe);
            const auto lo = regs[s], hi = regs[s + 1];
            regs[d] = lo;
            regs[d + 1] = hi;
            break;
        }
        case 34:
        {
            uint8_t d, s; bool sign;
            sat16Raw (raw, d, s, sign);
            const auto x = (int32_t) regs[s];
            regs[d] = (uint32_t) (sign ? std::clamp (x, -32768, 32767) : std::clamp (x, 0, 65535));
            break;
        }
        case 33:
        {
            // d4 e9: una palabra en sp + off, carga o store
            const auto rr = (int) ((raw >> 28) & 0xf);
            const auto addr = sp + (uint32_t) ((raw >> 16) & 0xffe);
            if ((raw & 0x10000) != 0) bus.write32 (addr, regs[rr]);
            else regs[rr] = bus.read32 (addr);
            break;
        }
        case 32:
        {
            // [++rB=rI] / [rB++=rI]; una carga en el propio registro base deja la base incrementada (como la ruta 19)
            IdxInc m;
            if (! idxInc (raw, m)) return;
            const auto base = regs[m.b];
            const auto next = base + regs[m.i];
            const auto addr = m.pre ? next : base;
            if (m.store) stW (bus, m.w, addr, m.high ? regs[m.d] >> 16 : regs[m.d]);
            else regs[m.d] = ldW (bus, m.w, m.sign, addr);
            regs[m.b] = next;
            break;
        }
        case 21:
        {
            // operaciones de pares de 64 bits (campos de fm1-core, exec_raw ruta 21): d0/d8 desplazamientos, d4/dc
            // rotaciones, de/df desplazamiento saturado a un registro, f8/fc/fe productos (=, +=, -=), f6 división
            const auto p = (int) ((raw >> 29) & 7);
            const int hi = 2 * p + 1, lo = 2 * p;
            const bool sign = ((raw >> 28) & 1) != 0;
            const auto pairOf = [this] (int q) { return ((uint64_t) regs[2 * q + 1] << 32) | regs[2 * q]; };
            const auto setPair = [this, hi, lo] (uint64_t y) { regs[lo] = (uint32_t) y; regs[hi] = (uint32_t) (y >> 32); };
            const auto nImm = (uint32_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 3) << 4));
            const auto sat = [] (uint64_t x, uint32_t n, bool s) -> uint32_t
            {
                if (s)
                    return (uint32_t) (int32_t) std::clamp<int64_t> ((int64_t) x >> n, INT32_MIN, INT32_MAX);
                return (uint32_t) std::min<uint64_t> (x >> n, UINT32_MAX);
            };
            switch (raw & 0xff)
            {
                case 0xd4: case 0xdc:
                {
                    const auto n = (raw & 0xff) == 0xdc ? (regs[(raw >> 24) & 0xf] & 63) : nImm;
                    setPair (std::rotr (pairOf (p), (int) n));
                    break;
                }
                case 0xdf:
                {
                    const auto x = pairOf ((int) ((raw >> 21) & 7));
                    regs[(raw >> 28) & 0xf] = sat (x, regs[(raw >> 24) & 0xf] & 63, (raw & 0x10000) != 0);
                    break;
                }
                case 0xde:
                    // saturado: solo lo usa el ensamblador DSP (FM1 Open: r3 = r7_r6 >> 29 (s))
                    regs[(raw >> 28) & 0xf] = sat (pairOf ((int) ((raw >> 21) & 7)), nImm, (raw & 0x08000000) != 0);
                    break;
                case 0xd0: case 0xd8:
                {
                    const bool byReg = (raw & 0xff) == 0xd8;
                    const auto n = byReg ? (regs[(raw >> 24) & 0xf] & 63) : nImm;
                    const auto op = byReg ? ((raw >> 16) & 3) : ((raw >> 26) & 3);
                    const auto x = pairOf (p);
                    setPair (op <= 1 ? (x << n) : op == 2 ? (x >> n) : (uint64_t) ((int64_t) x >> n));
                    break;
                }
                case 0xf8: case 0xfc: case 0xfe:
                {
                    const auto a = regs[(raw >> 20) & 0xf], b = regs[(raw >> 24) & 0xf];
                    auto y = sign ? (uint64_t) ((int64_t) (int32_t) a * (int64_t) (int32_t) b) : (uint64_t) a * b;
                    const auto acc = pairOf (p);
                    if ((raw & 0xff) == 0xfc) y = acc + y;
                    else if ((raw & 0xff) == 0xfe) y = acc - y;
                    setPair (y);
                    break;
                }
                default:
                {
                    const auto x = pairOf ((int) ((raw >> 21) & 7));
                    const auto b = regs[(raw >> 24) & 0xf];
                    uint64_t y = 0;
                    if (b != 0)
                    {
                        if (sign)
                        {
                            const auto xs = (int64_t) x, bs = (int64_t) (int32_t) b;
                            y = (xs == INT64_MIN && bs == -1) ? (uint64_t) xs : (uint64_t) (xs / bs);  // wrapping_div
                        }
                        else
                            y = x / b;
                    }
                    setPair (y);
                    break;
                }
            }
            break;
        }
        case 22:
        {
            // 70 e0 00 rev8; 40 rev16 (bytes de cada mitad); 80 revs(rS.l) con signo; c0 popcnt
            const auto x = regs[(raw >> 24) & 0xf];
            uint32_t y;
            switch ((raw >> 22) & 3)
            {
                case 0:  y = bswap32 (x); break;
                case 1:  y = ((x & 0x00ff00ffu) << 8) | ((x >> 8) & 0x00ff00ffu); break;
                case 2:  y = sx16 ((uint32_t) (((x & 0xff) << 8) | ((x >> 8) & 0xff))); break;
                default: y = (uint32_t) std::popcount (x); break;
            }
            regs[(raw >> 28) & 0xf] = y;
            break;
        }
        case 27:
        {
            // {rets, rN..rB} = [sp++] (3n 04): como los pops de pc pero la última restaura rets
            const auto n = (int) (raw & 0xf);
            for (int i = std::min (n, 4); i <= std::max (n, 3); ++i)
            {
                regs[i] = bus.read32 (sp);
                sp += 4;
            }
            rets = bus.read32 (sp);
            sp += 4;
            break;
        }
        case 41:
        {
            const auto d = (int) ((raw >> 28) & 0xf), a = (int) ((raw >> 20) & 0xf), b = (int) ((raw >> 24) & 0xf);
            switch (dspRaw (raw))
            {
                case Dsp::QaslImm:
                {
                    auto n = (uint32_t) (((raw >> 16) & 0xf) | (((raw >> 24) & 1) << 4));
                    regs[d] = qasl (regs[a], n == 0 ? 32 : n);
                    break;
                }
                case Dsp::QaslReg: regs[d] = qasl (regs[a], regs[b] & 31); break;
                case Dsp::Cls:
                {
                    // supuesto (fm1-emu): cls cuenta los bits iguales al signo sin contar el propio signo (clrsb)
                    const auto x = regs[b];
                    regs[d] = (uint32_t) std::countl_zero ((int32_t) x < 0 ? ~x : x) - 1;
                    break;
                }
                case Dsp::MinMax:
                {
                    const auto x = regs[a], y = regs[b];
                    const bool isMin = (raw & 1) != 0, sgn = ((raw >> 16) & 1) != 0;
                    if (! isMin) regs[d] = sgn ? (uint32_t) std::max ((int32_t) x, (int32_t) y) : std::max (x, y);
                    else regs[d] = sgn ? (uint32_t) std::min ((int32_t) x, (int32_t) y) : std::min (x, y);
                    break;
                }
                case Dsp::BrevAdd:
                    // supuesto (fm1-emu): suma con el acarreo de bit 31 a bit 0 (direccionamiento de FFT)
                    regs[d] = brev32 (brev32 (regs[d]) + brev32 (regs[b]));
                    break;
                case Dsp::None: break;
            }
            break;
        }
        case 39:
        {
            // 39 e4|f4 AO DB: rD = rA +|- rB (ssat), resta con bit 19
            const auto a = (int64_t) (int32_t) regs[(raw >> 20) & 0xf], b = (int64_t) (int32_t) regs[(raw >> 24) & 0xf];
            regs[(raw >> 28) & 0xf] = (uint32_t) (int32_t) std::clamp<int64_t> ((raw & 0x80000) != 0 ? a - b : a + b, INT32_MIN, INT32_MAX);
            break;
        }
        case 40:
        {
            // 20 e0 II DN: el byte N (bits 26,27) de rD (bits 28,31) = II
            const auto d = (int) ((raw >> 28) & 0xf);
            const auto k = 8u * (uint32_t) ((raw >> 26) & 3);
            regs[d] = (regs[d] & ~(0xffu << k)) | ((uint32_t) ((raw >> 16) & 0xff) << k);
            break;
        }
        case kRawPopRetsMask:
        {
            // d1 e8 <máscara>: {rets, registros} = [sp++], los registros de menor a mayor y luego rets
            const auto mask = (uint32_t) ((raw >> 16) & 0xffff);
            for (int i = 0; i < 16; ++i)
                if (((mask >> i) & 1) != 0)
                {
                    regs[i] = bus.read32 (sp);
                    sp += 4;
                }
            rets = bus.read32 (sp);
            sp += 4;
            break;
        }
        default: break;
    }
}

// Retira una instrucción: pc siguiente, saltos de bloques predicados y bucles rep
FM1_INLINE void Cpu::finish (bool hasJump, uint32_t jump, uint32_t nextPc)
{
    ++insnCount;
    holdIrq = 0;
    const auto at = pc;
    pc = hasJump ? jump : nextPc;
    if (! predSkips.empty() || repEnd != 0)
        finishSlow (hasJump, at, nextPc);
}

void Cpu::finishSlow (bool hasJump, uint32_t at, uint32_t nextPc)
{
    if (! predSkips.empty())
    {
        for (size_t i = 0; i < predSkips.size(); ++i)
            if (predSkips[i].thenEnd == pc)
            {
                pc = predSkips[i].elseEnd;
                predSkips.erase (predSkips.begin() + (std::ptrdiff_t) i);
                break;
            }
        // un salto fuera de la construcción abandona su salto pendiente: más allá de su parte then, o un goto desde
        // dentro de ella hacia atrás y fuera (predLeftBack)
        const auto npc = pc;
        const auto rr = rets;
        std::erase_if (predSkips, [&] (const PredSkip& p)
        {
            return ! (npc <= p.thenEnd && ! (hasJump && p.thenStart <= at && at < p.thenEnd && predLeftBack (npc, p.thenStart, nextPc, rr)));
        });
    }
    if (repEnd != 0 && ! hasJump && pc == repEnd)
    {
        // salió por el final de un bloque rep: descuenta, repite o termina
        --repCount;
        if (repCount != 0)
            pc = repStart;
        else
            repEnd = 0;
    }
}

// ---- exec_syntax --------------------------------------------------------------------------------------------------------
namespace
{
bool isNamedSreg (sv t) noexcept
{
    return t == "psr" || t == "rets" || t == "reti" || t == "retx" || t == "rete" || t == "sr4" || t == "icfg" || t == "sp"
        || t == "ssp" || t == "usp";
}

// "{a, b, ..}" de registros especiales con nombre (hasta 10)
int namedList (sv list, sv out[10]) noexcept
{
    if (! stripPrefix (list, "{") || ! stripSuffix (list, "}"))
        return -1;
    int n = 0;
    while (true)
    {
        const auto i = list.find (", ");
        const auto t = list.substr (0, i);
        if (n == 10 || ! isNamedSreg (t))
            return -1;
        out[n++] = t;
        if (i == sv::npos)
            break;
        list.remove_prefix (i + 2);
    }
    return n;
}

// "rH_rL" literal (r1_r0, r3_r2...)
bool pairOf (sv t, int& h, int& l) noexcept
{
    if (! stripPrefix (t, "r"))
        return false;
    sv a, b;
    if (! split2 (t, "_r", a, b))
        return false;
    const auto num = [] (sv s, int& v)
    {
        if (s.empty() || s.size() > 2) return false;
        v = 0;
        for (char c : s)
        {
            if (c < '0' || c > '9') return false;
            v = v * 10 + (c - '0');
        }
        return v < 16;
    };
    return num (a, h) && num (b, l);
}

bool widthOf (sv t, uint8_t& w, sv& rest) noexcept
{
    rest = t;
    if (stripPrefix (rest, "b[")) { w = 1; return true; }
    if (stripPrefix (rest, "h[")) { w = 2; return true; }
    if (stripPrefix (rest, "[")) { w = 4; return true; }
    return false;
}

bool isSregGet (sv n) noexcept
{
    return n == "rets" || n == "sp" || n == "ssp" || n == "usp" || n == "psr" || n == "icfg" || n == "reti" || n == "retx"
        || n == "rete" || n == "sspn" || n == "cnum";
}
} // namespace

// Registros especiales a / desde la pila (envoltorios de ISR, prólogos, cambios de contexto): se apilan en el orden impreso
// (el primero en la dirección más alta) y se desapilan en ascendente asignando la lista al revés
bool Cpu::sregList (Bus& bus, sv s)
{
    sv list = s, names[10];
    if (stripPrefix (list, "[--sp] = "))
    {
        const int n = namedList (list, names);
        if (n > 0)
        {
            for (int i = 0; i < n; ++i)
                if (names[i] == "reti") nestOk = true;
            for (int i = 0; i < n; ++i)
            {
                const auto val = sregNamed (names[i].data(), names[i].size());
                sp -= 4;
                bus.write32 (sp, val);
            }
            return true;
        }
    }
    list = s;
    if (stripSuffix (list, " = [sp++]"))
    {
        const int n = namedList (list, names);
        if (n > 0)
        {
            for (int i = 0; i < n; ++i)
                if (names[i] == "reti") nestOk = false;
            for (int i = n - 1; i >= 0; --i)
            {
                const auto val = bus.read32 (sp);
                sp += 4;
                setSregNamed (names[i].data(), names[i].size(), val);
            }
            return true;
        }
    }
    return false;
}

bool Cpu::execSyntax (Bus& bus, const Line& l, uint32_t nextPc, bool& hasJump, uint32_t& jump)
{
    const sv s (l.entry->canon);
    const auto raw = l.raw;
    const auto len = l.len;
    const auto J = [&] (uint32_t t) { hasJump = true; jump = t; return true; };

    // ---- registros especiales a / desde la pila (sregList)
    if (sregList (bus, s))
        return true;

    // ---- saltos: if[s] (<cond>) goto #i
    if ((s.starts_with ("if (") || s.starts_with ("ifs (")) && s.ends_with (") goto #i"))
    {
        const bool sgn = s.starts_with ("ifs");
        const auto open = s.find ('(');
        sv cond = s.substr (open + 1, s.size() - sv (") goto #i").size() - (open + 1));
        uint32_t lhs, rhs;
        sv op;
        int nslots;
        sv rest = cond;
        if (stripPrefix (rest, "(R & "))
        {
            // (R & x) OP #i: ranuras r, máscara, comparación, desplazamiento
            sv mask, opRhs;
            if (! split2 (rest, ") ", mask, opRhs)) { missingSlot = true; return true; }
            const auto m = mask == "R" ? regs[r (l, 1)] : v (l, 1);
            op = opRhs.substr (0, opRhs.find (' '));
            lhs = regs[r (l, 0)] & m;
            rhs = v (l, 2);
            nslots = 4;
        }
        else if (rest = cond, stripPrefix (rest, "--R "))
        {
            const auto rr = r (l, 0);
            regs[rr] -= 1;
            op = rest.substr (0, rest.find (' '));
            lhs = regs[rr];
            rhs = v (l, 1);
            nslots = 3;
        }
        else if (rest = cond, stripPrefix (rest, "R "))
        {
            const auto sp1 = rest.find (' ');
            op = rest.substr (0, sp1);
            const sv rhsTxt = sp1 == sv::npos ? sv() : rest.substr (sp1 + 1);
            rhs = rhsTxt == "R" ? regs[r (l, 1)] : v (l, 1);
            lhs = regs[r (l, 0)];
            nslots = 3;
        }
        else
            return false;
        bool taken;
        if (op == "==") taken = lhs == rhs;
        else if (op == "!=") taken = lhs != rhs;
        else if (op == "<") taken = sgn ? (int32_t) lhs < (int32_t) rhs : lhs < rhs;
        else if (op == ">") taken = sgn ? (int32_t) lhs > (int32_t) rhs : lhs > rhs;
        else if (op == "<=") taken = sgn ? (int32_t) lhs <= (int32_t) rhs : lhs <= rhs;
        else if (op == ">=") taken = sgn ? (int32_t) lhs >= (int32_t) rhs : lhs >= rhs;
        else return false;
        const auto off = slot (l, nslots - 1);
        if (taken)
            return J ((uint32_t) ((int64_t) nextPc + off));
        return true;
    }

    // ---- cargas: R = <mem> [(u)|(s)]
    {
        sv rhsS = s;
        if (stripPrefix (rhsS, "R = "))
        {
            bool sgn = false;
            if (stripSuffix (rhsS, " (s)")) sgn = true;
            else stripSuffix (rhsS, " (u)");
            uint8_t w;
            sv inner;
            if (widthOf (rhsS, w, inner))
            {
                const auto d = r (l, 0);
                if (! stripSuffix (inner, "]")) { missingSlot = true; return true; }
                uint32_t addr;
                int postB = -1;
                uint32_t postInc = 0;
                if (inner == "R+#i") addr = regs[r (l, 1)] + v (l, 2);
                else if (inner == "sp+#i") addr = sp + v (l, 1);
                else if (inner == "sp") addr = sp;
                else if (inner == "R+R") addr = regs[r (l, 1)] + regs[r (l, 2)];
                else if (inner == "R+R<<#i") addr = regs[r (l, 1)] + (regs[r (l, 2)] << (v (l, 3) & 31));
                else if (inner == "R++=#i") { postB = r (l, 1); addr = regs[postB]; postInc = v (l, 2); }
                else if (inner == "R++=R") { postB = r (l, 1); addr = regs[postB]; postInc = regs[r (l, 2)]; }
                else if (inner == "++R=#i") { const auto b = r (l, 1); regs[b] += v (l, 2); addr = regs[b]; }
                else if (inner == "++R=R") { const auto b = r (l, 1); regs[b] += regs[r (l, 2)]; addr = regs[b]; }
                else return false;
                if (missingSlot) return true;
                regs[d] = ldW (bus, w, sgn, addr);
                if (postB >= 0)
                    regs[postB] += postInc;
                return true;
            }
        }
    }

    // ---- stores / lectura-modificación-escritura: <mem> op= x
    {
        uint8_t w;
        sv inner;
        if (widthOf (s, w, inner))
        {
            sv addrTxt, rest;
            if (split2 (inner, "] ", addrTxt, rest))
            {
                const auto spc = rest.find (' ');
                if (spc == sv::npos) { missingSlot = true; return true; }
                const sv op = rest.substr (0, spc), src = rest.substr (spc + 1);
                // las direcciones desconocidas (movimientos de bloque [R+]...) siguen a los manejadores de abajo
                const bool known = (addrTxt == "R+#i" || addrTxt == "sp+#i" || addrTxt == "sp" || addrTxt == "R+R"
                                    || addrTxt == "R+R<<#i" || addrTxt == "R++=#i" || addrTxt == "R++=R" || addrTxt == "++R=#i"
                                    || addrTxt == "++R=R" || addrTxt == "--sp")
                                && (src == "R" || src == "#i" || src == "#h" || src == "rets");
                if (known)
                {
                    int n = 0, postB = -1;
                    uint32_t addr, postInc = 0;
                    if (addrTxt == "R+#i") { n = 2; addr = regs[r (l, 0)] + v (l, 1); }
                    else if (addrTxt == "sp+#i") { n = 1; addr = sp + v (l, 0); }
                    else if (addrTxt == "sp") addr = sp;
                    else if (addrTxt == "R+R") { n = 2; addr = regs[r (l, 0)] + regs[r (l, 1)]; }
                    else if (addrTxt == "R+R<<#i") { n = 3; addr = regs[r (l, 0)] + (regs[r (l, 1)] << (v (l, 2) & 31)); }
                    else if (addrTxt == "R++=#i") { n = 2; postB = r (l, 0); addr = regs[postB]; postInc = v (l, 1); }
                    else if (addrTxt == "R++=R") { n = 2; postB = r (l, 0); addr = regs[postB]; postInc = regs[r (l, 1)]; }
                    else if (addrTxt == "++R=#i") { n = 2; const auto b = r (l, 0); regs[b] += v (l, 1); addr = regs[b]; }
                    else if (addrTxt == "++R=R") { n = 2; const auto b = r (l, 0); regs[b] += regs[r (l, 1)]; addr = regs[b]; }
                    else { sp -= 4; addr = sp; }
                    uint32_t val;
                    if (src == "R") val = regs[r (l, n)];
                    else if (src == "rets") val = rets;
                    else val = v (l, n);
                    if (missingSlot) return true;
                    uint32_t newv;
                    if (op == "=") newv = val;
                    else if (op == "|=") newv = ldW (bus, w, false, addr) | val;
                    else if (op == "&=") newv = ldW (bus, w, false, addr) & val;
                    else if (op == "^=") newv = ldW (bus, w, false, addr) ^ val;
                    else if (op == "+=") newv = ldW (bus, w, false, addr) + val;
                    else if (op == "-=") newv = ldW (bus, w, false, addr) - val;
                    else return false;
                    stW (bus, w, addr, newv);
                    if (postB >= 0)
                        regs[postB] += postInc;
                    return true;
                }
            }
        }
    }

    // ---- pares de registros: rH_rL = d[...] / d[...] = rH_rL (el bajo en la dirección menor)
    {
        sv lhs, rhs;
        if (split2 (s, " = ", lhs, rhs))
        {
            int hi = 0, lo = 0;
            bool isPair = false, isLoad = false;
            sv mem;
            if (pairOf (lhs, hi, lo)) { isPair = true; isLoad = true; mem = rhs; }
            else if (pairOf (rhs, hi, lo)) { isPair = true; mem = lhs; }
            sv inner = mem;
            if (isPair && stripPrefix (inner, "d[") && stripSuffix (inner, "]"))
            {
                uint32_t addr;
                int postB = -1;
                uint32_t postInc = 0;
                if (inner == "R+#i") addr = regs[r (l, 0)] + v (l, 1);
                else if (inner == "sp+#i") addr = sp + v (l, 0);
                else if (inner == "sp") addr = sp;
                else if (inner == "++R=#i") { const auto b = r (l, 0); regs[b] += v (l, 1); addr = regs[b]; }
                else if (inner == "R++=#i") { postB = r (l, 0); addr = regs[postB]; postInc = v (l, 1); }
                else return false;
                if (missingSlot) return true;
                if (isLoad)
                {
                    regs[lo] = bus.read32 (addr);
                    regs[hi] = bus.read32 (addr + 4);
                }
                else
                {
                    bus.write32 (addr, regs[lo]);
                    bus.write32 (addr + 4, regs[hi]);
                }
                if (postB >= 0)
                    regs[postB] += postInc;
                return true;
            }
        }
    }

    // ---- movimientos de pares / aritmética de 64 bits
    {
        sv lhs, rhs;
        int dh, dl;
        if (split2 (s, " = ", lhs, rhs) && pairOf (lhs, dh, dl))
        {
            int sh, sl;
            if (pairOf (rhs, sh, sl))
            {
                const auto a = regs[sh], b = regs[sl];
                regs[dh] = a;
                regs[dl] = b;
                return true;
            }
            if (rhs == "#i")
            {
                // operandos impresos rH, rL, #i: el inmediato es la ranura 2
                const auto imm = slot (l, 2);
                regs[dl] = (uint32_t) imm;
                regs[dh] = (uint32_t) (imm >> 32);
                return true;
            }
            if (rhs == "R * R (s)" || rhs == "R * R (u)")
            {
                const auto a = regs[r (l, 0)], b = regs[r (l, 1)];
                const auto p = rhs.ends_with ("(s)") ? (uint64_t) ((int64_t) (int32_t) a * (int64_t) (int32_t) b) : (uint64_t) a * b;
                regs[dl] = (uint32_t) p;
                regs[dh] = (uint32_t) (p >> 32);
                return true;
            }
        }
        if (split2 (s, " += ", lhs, rhs) && pairOf (lhs, dh, dl) && (rhs == "R * R (s)" || rhs == "R * R (u)"))
        {
            const auto a = regs[r (l, 0)], b = regs[r (l, 1)];
            const auto p = rhs.ends_with ("(s)") ? (uint64_t) ((int64_t) (int32_t) a * (int64_t) (int32_t) b) : (uint64_t) a * b;
            const auto acc = (((uint64_t) regs[dh] << 32) | regs[dl]) + p;
            regs[dl] = (uint32_t) acc;
            regs[dh] = (uint32_t) (acc >> 32);
            return true;
        }
        // Desplazamiento de un par de 64 bits (">>=" tomado como lógico: pendiente de probar en el aparato según
        // fm1-emu). Se conserva tal cual el emparejamiento de fm1-core, que asocia " >>= #i" al desplazamiento a la
        // izquierda: candidato a nuestras pruebas (las formas d0/d8 e1 van por la ruta 21, no por aquí).
        for (int k = 0; k < 2; ++k)
        {
            sv lh = s;
            const bool left = k == 0;
            if (stripSuffix (lh, k == 0 ? sv (" >>= #i") : sv (" <<= #i")) && pairOf (lh, dh, dl))
            {
                const auto n = v (l, 0) & 63;
                const auto x = ((uint64_t) regs[dh] << 32) | regs[dl];
                const auto y = n == 0 ? x : left ? (x << n) : (x >> n);
                regs[dl] = (uint32_t) y;
                regs[dh] = (uint32_t) (y >> 32);
                return true;
            }
        }
    }

    // ---- movimientos de bloque con base registro (eb 00 / eb 20 ...): base = bits(0,3), máscara de 16 registros en
    // bits(16,31); el registro menor en la dirección menor. [rN++] avanza la base; [-rN] / [--rN]: el bloque acaba en
    // la base. Que [rN+] y [-rN] no actualicen la base: supuesto (fm1-emu).
    {
        bool store, wb, down;
        if (len == 4 && ((raw >> 8) & 0xff) == 0xeb && blockForm (s, store, wb, down))
        {
            const auto base = (int) (raw & 0xf);
            int list[16], n = 0;
            for (int i = 0; i < 16; ++i)
                if (((raw >> (16 + i)) & 1) != 0)
                    list[n++] = i;
            const auto start = down ? regs[base] - 4u * (uint32_t) n : regs[base];
            auto addr = start;
            for (int k = 0; k < n; ++k)
            {
                if (store) bus.write32 (addr, regs[list[k]]);
                else regs[list[k]] = bus.read32 (addr);
                addr += 4;
            }
            if (wb)
                regs[base] = down ? start : addr;
            return true;
        }
    }

    // ---- rotación a la derecha R = R <> #i (c4 e1): d = bits(28,31), s = bits(20,23), n = bits(16,19) | bit24 << 4
    if (s == "R = R <> #i" && len == 4)
    {
        const auto n = (int) (((raw >> 16) & 0xf) | (((raw >> 24) & 1) << 4));
        regs[(raw >> 28) & 0xf] = std::rotr (regs[(raw >> 20) & 0xf], n);
        return true;
    }

    // ---- saltos por tabla, push/pop de bloques sin rets, operaciones de caché
    if (s == "tbb [R]" || s == "tbh [R]")
    {
        // tabla justo después de la instrucción: pc = nextPc + 2·tabla[R] (tbb: bytes, R = índice; tbh: medias
        // palabras, R = 2·índice)
        const auto idx = regs[r (l, 0)];
        const auto e = s.starts_with ("tbb") ? (uint32_t) bus.read8 (nextPc + idx) : (uint32_t) bus.read16 (nextPc + idx);
        return J (nextPc + 2 * e);
    }
    if (s == "[--sp] = {R*2}" || s == "{R*2} = [sp++]" || s == "[--sp] = {R*1}" || s == "{R*1} = [sp++]")
    {
        // 2 bytes 6n 04 / 4n 04 con la lista [max(n,3) .. min(n,4)]; 4 bytes d8 e8 / d4 e8 con máscara en bits 16-31
        int list[16], n = 0;
        if (len == 2)
        {
            const auto m = (int) (raw & 0xf);
            for (int i = std::max (m, 3); i >= std::min (m, 4); --i)
                list[n++] = i;
        }
        else
            for (int i = 15; i >= 0; --i)
                if (((raw >> (16 + i)) & 1) != 0)
                    list[n++] = i;
        if (s.starts_with ("[--sp]"))
            for (int k = 0; k < n; ++k)
            {
                sp -= 4;
                bus.write32 (sp, regs[list[k]]);
            }
        else
            for (int k = n - 1; k >= 0; --k)
            {
                regs[list[k]] = bus.read32 (sp);
                sp += 4;
            }
        return true;
    }
    if (s == "ssync" || s == "btbclr" || s == "iflush [R]" || s == "flush [R]" || s == "flushinv [R]")
        return true;
    if (s == "cc = #i") { cc = v (l, 0) != 0; return true; }
    if (s == "callns R") { rets = nextPc; return J (regs[r (l, 0)]); }
    if (s == "rti")
        return J (doRti());
    if (s == "R = sextra(R, p:#i, l:#i)")
    {
        const auto d = r (l, 0);
        const auto src = regs[r (l, 1)];
        const auto p = v (l, 2) & 31, ln = v (l, 3) & 31;
        regs[d] = ln == 0 ? (src >> p) : (uint32_t) ((int32_t) ((src >> p) << (32 - ln)) >> (32 - ln));
        return true;
    }
    if (s == "R.l = #i" || s == "R.h = #i")
    {
        const auto d = r (l, 0);
        const auto imm = v (l, 1) & 0xffff;
        regs[d] = s.starts_with ("R.l") ? ((regs[d] & 0xffff0000u) | imm) : ((regs[d] & 0xffffu) | (imm << 16));
        return true;
    }
    if (s == "R <<= R" || s == "R >>= R" || s == "R >>>= R" || s == "R <<= #i" || s == "R >>= #i" || s == "R >>>= #i")
    {
        const auto d = r (l, 0);
        const auto n = s.ends_with ('R') ? (regs[r (l, 1)] & 31) : v (l, 1);
        const auto kind = s.substr (2, s.find ('=') - 2);
        const auto x = regs[d];
        if (kind == "<<") regs[d] = n >= 32 ? 0 : x << n;
        else if (kind == ">>") regs[d] = n >= 32 ? 0 : x >> n;
        else regs[d] = (uint32_t) ((int32_t) x >> std::min<uint32_t> (n, 31));
        return true;
    }
    if (s == "R = R & ~R") { const auto d = r (l, 0); regs[d] = regs[r (l, 1)] & ~regs[r (l, 2)]; return true; }
    if (s == "R = R & ~(#i << R)" || s == "R = R | (#i << R)")
    {
        const auto d = r (l, 0);
        const auto a = regs[r (l, 1)];
        const auto m = v (l, 2) << (regs[r (l, 3)] & 31);
        regs[d] = has (s, "~") ? (a & ~m) : (a | m);
        return true;
    }
    if (s == "[R+#i] &= ~(#i << R)" || s == "[R+#i] |= #i << R" || s == "[R+#i] &= ~R" || s == "[R+#i] |= R << #i")
    {
        const auto addr = regs[r (l, 0)] + v (l, 1);
        uint32_t m;
        if (s == "[R+#i] &= ~R") m = regs[r (l, 2)];
        else if (s == "[R+#i] |= R << #i") m = regs[r (l, 2)] << (v (l, 3) & 31);
        else m = v (l, 2) << (regs[r (l, 3)] & 31);
        if (missingSlot) return true;
        const auto cur = bus.read32 (addr);
        bus.write32 (addr, has (s, "&=") ? (cur & ~m) : (cur | m));
        return true;
    }

    // ---- registros especiales: psr (bits bajos = banderas), icfg / reti / retx / rete almacenamiento simple
    {
        sv lhs, rhs;
        if (split2 (s, " = ", lhs, rhs))
        {
            if (lhs == "R" && rhs.find (' ') == sv::npos && rhs != "R" && ! rhs.starts_with ('#') && isSregGet (rhs))
            {
                regs[r (l, 0)] = sregNamed (rhs.data(), rhs.size());
                return true;
            }
            if (lhs != "R" && lhs.find_first_of ("[{._") == sv::npos
                && (rhs == "R" || rhs == "#i" || rhs == "#h" || isSregGet (rhs)))
            {
                uint32_t val;
                if (rhs == "R") val = regs[r (l, 0)];
                else if (rhs.starts_with ('#') && len == 6 && ((raw >> 8) & 0xff) == 0xff)
                    val = (uint32_t) (raw >> 16);  // <sreg> = #imm32 de 6 bytes (e0..ef ff <imm32-le>)
                else if (rhs.starts_with ('#')) val = v (l, 0);
                else val = sregNamed (rhs.data(), rhs.size());
                if (lhs == "rets") rets = val;
                else if (lhs == "sp") sp = val;
                else if (lhs == "ssp") ssp = val;
                else if (lhs == "usp") usp = val;
                else if (lhs == "psr" || lhs == "icfg" || lhs == "reti" || lhs == "retx" || lhs == "rete" || lhs == "sspn")
                    setSreg (lhs.data(), lhs.size(), val);
                else return false;
                return true;
            }
        }
    }

    // ---- campos de bits, min/max, unarias
    if (s == "R <= insert(R, p:#i, l:#i)")
    {
        const auto d = r (l, 0);
        const auto src = regs[r (l, 1)];
        const auto p = v (l, 2) & 31, ln = v (l, 3) & 31;
        const auto mask = ln == 0 ? 0xffffffffu : (1u << ln) - 1;
        regs[d] = (regs[d] & ~(mask << p)) | ((src & mask) << p);
        return true;
    }
    if (s == "R = uextra(R, p:#i, l:#i)")
    {
        const auto d = r (l, 0);
        const auto src = regs[r (l, 1)];
        const auto p = v (l, 2) & 31, ln = v (l, 3) & 31;
        const auto mask = ln == 0 ? 0xffffffffu : (1u << ln) - 1;
        regs[d] = (src >> p) & mask;
        return true;
    }
    if (s == "R = smin(R, R)" || s == "R = smax(R, R)" || s == "R = umin(R, R)" || s == "R = umax(R, R)")
    {
        // e4 y su gemela f4: d bits 28-31, a bits 20-23, b bits 24-27
        int d;
        uint32_t a, b;
        if (len == 4 && (((raw >> 8) & 0xff) == 0xe4 || ((raw >> 8) & 0xff) == 0xf4))
        {
            d = (int) ((raw >> 28) & 0xf);
            a = regs[(raw >> 20) & 0xf];
            b = regs[(raw >> 24) & 0xf];
        }
        else
        {
            d = r (l, 0);
            a = regs[r (l, 1)];
            b = regs[r (l, 2)];
        }
        const auto f = s.substr (4, 4);
        if (f == "smin") regs[d] = (uint32_t) std::min ((int32_t) a, (int32_t) b);
        else if (f == "smax") regs[d] = (uint32_t) std::max ((int32_t) a, (int32_t) b);
        else if (f == "umin") regs[d] = std::min (a, b);
        else regs[d] = std::max (a, b);
        return true;
    }
    if (s == "R = abs(R)")
    {
        const auto d = r (l, 0);
        const auto x = regs[r (l, 1)];
        regs[d] = (int32_t) x < 0 ? 0u - x : x;  // wrapping_abs
        return true;
    }
    if (s == "R = clz(R)") { const auto d = r (l, 0); regs[d] = (uint32_t) std::countl_zero (regs[r (l, 1)]); return true; }
    if (s == "R = rev8(R)") { const auto d = r (l, 0); regs[d] = bswap32 (regs[r (l, 1)]); return true; }
    if (s == "R = R + R + c")
    {
        const auto d = r (l, 0);
        regs[d] = addFlags (regs[r (l, 1)], regs[r (l, 2)], (flags & kFlagC) != 0 ? 1u : 0u, flags);
        return true;
    }
    if (s == "R = R - R - !c")
    {
        const auto d = r (l, 0);
        regs[d] = addFlags (regs[r (l, 1)], ~regs[r (l, 2)], (flags & kFlagC) != 0 ? 1u : 0u, flags);
        return true;
    }
    if (s == "R = R + R (ssat)")
    {
        const auto d = r (l, 0);
        const auto sum = (int64_t) (int32_t) regs[r (l, 1)] + (int64_t) (int32_t) regs[r (l, 2)];
        regs[d] = (uint32_t) (int32_t) std::clamp<int64_t> (sum, INT32_MIN, INT32_MAX);
        return true;
    }

    // ---- todo lo demás
    const auto sh = [] (uint32_t x, uint32_t n, sv kind) -> uint32_t
    {
        if (kind == "<<") return n >= 32 ? 0 : x << n;
        if (kind == "<<<") return qasl (x, n);
        if (kind == ">>") return n >= 32 ? 0 : x >> n;
        return n >= 32 ? (uint32_t) ((int32_t) x >> 31) : (uint32_t) ((int32_t) x >> n);
    };
    if (s == "nop" || s == "csync" || s == "pfetch [R]" || s == "sti R" || s == "cli R" || s == "trigger")
        return true;  // trigger congela el historial de PC de la unidad de traza: aquí no hay traza
    if (s == "idle") { bus.idle (coreId); return true; }
    if (s == "sti") { ie = true; return true; }
    if (s == "cli") { ie = false; return true; }
    if (s == "R = R") { const auto d = r (l, 0); regs[d] = regs[r (l, 1)]; return true; }
    if (s == "R = #i" || s == "R = #h") { const auto d = r (l, 0); regs[d] = v (l, 1); return true; }
    if (s == "R = cnum") { regs[r (l, 0)] = coreId; return true; }
    if (s == "R = sp") { regs[r (l, 0)] = sp; return true; }
    if (s == "R = sp + #i") { const auto d = r (l, 0); regs[d] = sp + v (l, 1); return true; }
    if (s == "sp += #i")
    {
        // f0 e8 <imm> de 4 bytes: sext13(bits(16,28))
        uint32_t imm;
        if (len == 4 && (raw & 0xffff) == 0xe8f0)
        {
            const auto f = (uint32_t) ((raw >> 16) & 0x1fff);
            imm = (f & 0x1000) != 0 ? (f | ~0x1fffu) : f;
        }
        else
            imm = v (l, 0);
        sp += imm;
        return true;
    }
    if (s == "sp = R") { sp = regs[r (l, 0)]; return true; }
    if (s == "R = R + #i" || s == "R = R + #h" || s == "R = R - #i" || s == "R = R & #h" || s == "R = R | #h"
        || s == "R = R ^ #h" || s == "R = R * #h" || s == "R = R & #i" || s == "R = R | #i" || s == "R = R ^ #i")
    {
        const auto d = r (l, 0);
        const auto a = regs[r (l, 1)], b = v (l, 2);
        switch (s[6])
        {
            case '+': regs[d] = aluF (Fm1Pre::Add, a, b); break;
            case '-': regs[d] = aluF (Fm1Pre::Sub, a, b); break;
            case '&': regs[d] = a & b; break;
            case '|': regs[d] = a | b; break;
            case '^': regs[d] = a ^ b; break;
            default:  regs[d] = a * b; break;
        }
        return true;
    }
    if (s == "R = #h - R" || s == "R = #i - R")
    {
        const auto d = r (l, 0);
        const auto a = v (l, 1), b = regs[r (l, 2)];
        regs[d] = aluF (Fm1Pre::Sub, a, b);
        return true;
    }
    if (s == "R = R + R" || s == "R = R - R" || s == "R = R & R" || s == "R = R | R" || s == "R = R ^ R" || s == "R = R * R"
        || s == "R = R / R (s)" || s == "R = R / R (u)" || s == "R = R % R (s)" || s == "R = R % R (u)")
    {
        const auto d = r (l, 0);
        const auto a = regs[r (l, 1)], b = regs[r (l, 2)];
        const bool sgn = s.ends_with ("(s)");
        // división entre 0 = 0 (como fm1-emu); INT32_MIN / -1 da INT32_MIN (wrapping_div) y su resto 0
        const auto sdiv = [] (uint32_t x, uint32_t y) { return ((int32_t) x == INT32_MIN && (int32_t) y == -1) ? x : (uint32_t) ((int32_t) x / (int32_t) y); };
        const auto srem = [] (uint32_t x, uint32_t y) { return ((int32_t) x == INT32_MIN && (int32_t) y == -1) ? 0u : (uint32_t) ((int32_t) x % (int32_t) y); };
        switch (s[6])
        {
            case '+': regs[d] = aluF (Fm1Pre::Add, a, b); break;
            case '-': regs[d] = aluF (Fm1Pre::Sub, a, b); break;
            case '&': regs[d] = a & b; break;
            case '|': regs[d] = a | b; break;
            case '^': regs[d] = a ^ b; break;
            case '*': regs[d] = a * b; break;
            case '/': regs[d] = b == 0 ? 0 : sgn ? sdiv (a, b) : a / b; break;
            default:  regs[d] = b == 0 ? 0 : sgn ? srem (a, b) : a % b; break;
        }
        return true;
    }
    if (s == "R += #i" || s == "R -= #i" || s == "R |= #i" || s == "R &= #i" || s == "R ^= #i" || s == "R *= #i"
        || s == "R += R" || s == "R -= R" || s == "R |= R" || s == "R &= R" || s == "R ^= R" || s == "R *= R")
    {
        const auto d = r (l, 0);
        const auto b = s.ends_with ('R') ? regs[r (l, 1)] : v (l, 1);
        const auto a = regs[d];
        switch (s[2])
        {
            case '+': regs[d] = aluF (Fm1Pre::Add, a, b); break;
            case '-': regs[d] = aluF (Fm1Pre::Sub, a, b); break;
            case '|': regs[d] = a | b; break;
            case '&': regs[d] = a & b; break;
            case '^': regs[d] = a ^ b; break;
            default:  regs[d] = a * b; break;
        }
        return true;
    }
    if (s == "R = R << #i" || s == "R = R >> #i" || s == "R = R >>> #i" || s == "R = R <<< #i" || s == "R = R << R"
        || s == "R = R >> R" || s == "R = R >>> R")
    {
        const auto d = r (l, 0);
        const auto a = regs[r (l, 1)];
        // una cuenta inmediata va de 1 a 32, 32 codificado como 0 (el rango del ensamblador del fabricante)
        uint32_t n;
        if (s.ends_with ('R')) n = regs[r (l, 2)] & 31;
        else { n = v (l, 2); if (n == 0) n = 32; }
        const auto tail = s.substr (6);
        regs[d] = sh (a, n, tail.substr (0, tail.find (' ')));
        return true;
    }
    if (s == "R <<<= R" && len == 2)
    {
        // SD 1a con bit 3: rD <<<= rS, d = bits(0,2), s = bits(4,7)
        const auto d = (int) (raw & 7);
        regs[d] = qasl (regs[d], regs[(raw >> 4) & 0xf] & 31);
        return true;
    }
    if (s == "R = -R") { const auto d = r (l, 0); regs[d] = 0u - regs[r (l, 1)]; return true; }
    if (s == "R = ~R") { const auto d = r (l, 0); regs[d] = ~regs[r (l, 1)]; return true; }
    if (s == "R = R.b0 (u)" || s == "R = R.b0 (s)" || s == "R = R.l (u)" || s == "R = R.l (s)" || s == "R = R.h (u)"
        || s == "R = R.h (s)" || s == "R = R.b1 (u)" || s == "R = R.b2 (u)" || s == "R = R.b3 (u)")
    {
        const auto d = r (l, 0);
        const auto x = regs[r (l, 1)];
        const bool sgn = s.ends_with ("(s)");
        const auto part = s.substr (6, 2);
        if (part == "b0") regs[d] = sgn ? sx8 (x) : (x & 0xff);
        else if (part == "b1") regs[d] = (x >> 8) & 0xff;
        else if (part == "b2") regs[d] = (x >> 16) & 0xff;
        else if (part == "b3") regs[d] = x >> 24;
        else if (part == "l ") regs[d] = sgn ? sx16 (x) : (x & 0xffff);
        else regs[d] = sgn ? sx16 (x >> 16) : (x >> 16);
        return true;
    }
    if (s == "goto #i") return J ((uint32_t) ((int64_t) nextPc + slot (l, 0)));
    if (s == "goto R") return J (regs[r (l, 0)]);
    if (s == "call #i") { rets = nextPc; return J ((uint32_t) ((int64_t) nextPc + slot (l, 0))); }
    if (s == "call R") { const auto t = regs[r (l, 0)]; rets = nextPc; return J (t); }
    if (s == "rts") return J (rets);
    if (s == "pc = [sp++]") { const auto t = bus.read32 (sp); sp += 4; return J (t); }
    if (s == "rets = [sp++]") { rets = bus.read32 (sp); sp += 4; return true; }
    return false;
}

// ---- micro-ops (ruta rápida) --------------------------------------------------------------------------------------------
// Las formas más ejecutadas que van por exec_syntax (perfil de la V15: cargas R = [R+#i], comparar y saltar, sumas), con
// los mismos operandos de las mismas ranuras que exec_syntax y la misma semántica. Una forma sin las ranuras que necesita
// se queda en exec_syntax (que la marca como no soportada). La prueba diferencial (KoniFm1Run --reference) compara la
// ejecución con y sin esta ruta.
static void computeFast (const Fm1IsaEntry& e, uint64_t raw, Fm1Pre& p) noexcept
{
    const sv s (e.canon);
    const int n = e.slotCount;
    const auto sl = [&] (int i) { return slotValue (e.slots[i], raw); };
    const auto rg = [&] (int i) { return (uint8_t) (sl (i) & 0xf); };

    // [R+#i] &= ~R (como exec_syntax: palabra; medido con 12 notas: 2 M interpretadas en 4 s entre 7 firmwares)
    if (s == "[R+#i] &= ~R" && n >= 3)
    {
        p.fast = Fm1Pre::FastStX;
        p.fmode = Fm1Pre::MemRImm;
        p.fa = rg (0);
        p.fimm = (uint32_t) sl (1);
        p.fd = rg (2);
        p.fsrc = Fm1Pre::SrcReg;
        p.fcond = Fm1Pre::OpAndNot;
        p.fw = 4;
        return;
    }

    // movimientos de bloque con base registro (como exec_syntax; medido con 12 notas: ~3,8 M interpretadas en 4 s entre
    // 18 firmwares, y cada una cortaba un bloque)
    {
        bool store, wb, down;
        if (e.len == 4 && ((raw >> 8) & 0xff) == 0xeb && blockForm (s, store, wb, down))
        {
            p.fast = Fm1Pre::FastBlock;
            p.fa = (uint8_t) (raw & 0xf);
            p.fimm = (uint32_t) ((raw >> 16) & 0xffff);
            p.fcond = (uint8_t) ((store ? 1 : 0) | (wb ? 2 : 0) | (down ? 4 : 0));
            return;
        }
    }

    // registros especiales a / desde la pila (como exec_syntax, Cpu::sregList). Cierran el bloque los que pueden dejar lista
    // una interrupción: con icfg (ie) o un push con reti (nestOk = true); un pop con reti solo la quita
    {
        sv list = s, names[10];
        const bool push = stripPrefix (list, "[--sp] = ");
        if (! push)
            list = s;
        if ((push || stripSuffix (list, " = [sp++]")))
            if (const int count = namedList (list, names); count > 0)
            {
                bool ends = false;
                for (int i = 0; i < count; ++i)
                    ends = ends || names[i] == "icfg" || (push && names[i] == "reti");
                p.fast = Fm1Pre::FastSregList;
                p.fcond = ends ? 1 : 0;
                return;
            }
    }

    // rH_rL = rH_rL (como exec_syntax: las dos leídas antes de escribir)
    {
        sv lhs, rhs;
        int dh, dl, srcH, srcL;
        if (split2 (s, " = ", lhs, rhs) && pairOf (lhs, dh, dl) && pairOf (rhs, srcH, srcL))
        {
            p.fast = Fm1Pre::FastMovPairR;
            p.fd = (uint8_t) dl;
            p.fb = (uint8_t) dh;
            p.fa = (uint8_t) srcL;
            p.fimm = (uint32_t) srcH;
            return;
        }
    }

    // rH_rL = #i (como exec_syntax: el inmediato de 64 bits es la ranura 2; primero el bajo, luego el alto)
    {
        sv lhs, rhs;
        int dh, dl;
        if (split2 (s, " = ", lhs, rhs) && rhs == "#i" && pairOf (lhs, dh, dl) && n >= 3)
        {
            const auto imm = (uint64_t) sl (2);
            p.fast = Fm1Pre::FastMovPair;
            p.fd = (uint8_t) dl;
            p.fb = (uint8_t) dh;
            p.fimm = (uint32_t) imm;
            p.foff = (int64_t) (uint32_t) (imm >> 32);
            return;
        }
    }

    // cargas: R = <mem> [(u)|(s)]
    {
        sv rest = s;
        if (stripPrefix (rest, "R = "))
        {
            bool sgn = false;
            if (stripSuffix (rest, " (s)")) sgn = true;
            else stripSuffix (rest, " (u)");
            uint8_t w;
            sv inner;
            if (widthOf (rest, w, inner) && stripSuffix (inner, "]"))
            {
                if (inner == "R+#i" && n >= 3) { p.fd = rg (0); p.fa = rg (1); p.fimm = (uint32_t) sl (2); }
                else if (inner == "sp+#i" && n >= 2) { p.fd = rg (0); p.fsp = true; p.fimm = (uint32_t) sl (1); }
                else if (inner == "sp" && n >= 1) { p.fd = rg (0); p.fsp = true; p.fimm = 0; }
                else if (inner == "R+R" && n >= 3) { p.fd = rg (0); p.fidx = true; p.fa = rg (1); p.fb = rg (2); p.fsh = 0; }
                else if (inner == "R+R<<#i" && n >= 4) { p.fd = rg (0); p.fidx = true; p.fa = rg (1); p.fb = rg (2); p.fsh = (uint8_t) (sl (3) & 31); }
                else if (n >= 3 && (inner == "R++=#i" || inner == "R++=R" || inner == "++R=#i" || inner == "++R=R"))
                {
                    // con incremento de la base: R++= después de leer (con el incremento de antes), ++R= antes
                    p.fd = rg (0);
                    p.fa = rg (1);
                    if (inner.ends_with ('R')) p.fb = rg (2);
                    else p.fimm = (uint32_t) sl (2);
                    p.fmode = inner == "R++=#i" ? Fm1Pre::MemPostImm : inner == "R++=R" ? Fm1Pre::MemPostR
                            : inner == "++R=#i" ? Fm1Pre::MemPreImm : Fm1Pre::MemPreR;
                    p.fw = w;
                    p.fsign = sgn;
                    p.fast = Fm1Pre::FastLdX;
                    return;
                }
                else return;
                p.fw = w;
                p.fsign = sgn;
                p.fast = Fm1Pre::FastLd;
                return;
            }
        }
    }
    // stores simples: <mem> = R
    {
        uint8_t w;
        sv inner, addrTxt, rest;
        // (otros direccionamientos: el bloque general de abajo)
        if (widthOf (s, w, inner) && split2 (inner, "] ", addrTxt, rest) && rest == "= R"
            && (addrTxt == "R+#i" || addrTxt == "sp+#i" || addrTxt == "sp" || addrTxt == "R+R" || addrTxt == "R+R<<#i"))
        {
            if (addrTxt == "R+#i" && n >= 3) { p.fa = rg (0); p.fimm = (uint32_t) sl (1); p.fd = rg (2); }
            else if (addrTxt == "sp+#i" && n >= 2) { p.fsp = true; p.fimm = (uint32_t) sl (0); p.fd = rg (1); }
            else if (addrTxt == "sp" && n >= 1) { p.fsp = true; p.fimm = 0; p.fd = rg (0); }
            else if (addrTxt == "R+R" && n >= 3) { p.fidx = true; p.fa = rg (0); p.fb = rg (1); p.fsh = 0; p.fd = rg (2); }
            else if (addrTxt == "R+R<<#i" && n >= 4) { p.fidx = true; p.fa = rg (0); p.fb = rg (1); p.fsh = (uint8_t) (sl (2) & 31); p.fd = rg (3); }
            else return;  // (le falta una ranura)
            p.fw = w;
            p.fast = Fm1Pre::FastSt;
            return;
        }
    }
    // el resto de <mem> op= x: los direccionamientos y fuentes que exec_syntax conoce ("known"), en su mismo orden
    {
        uint8_t w;
        sv inner, addrTxt, rest;
        // (sin "[--sp] = {..}": esas son listas, más abajo; antes este caso las dejaba sin micro-op. Medido con 12 notas:
        // 0,76 M bloques que no podían empezar en 4 s entre 16 firmwares)
        if (! s.starts_with ("[--sp] = {") && widthOf (s, w, inner) && split2 (inner, "] ", addrTxt, rest))
        {
            const auto spc = rest.find (' ');
            if (spc == sv::npos)
                return;
            const sv op = rest.substr (0, spc), src = rest.substr (spc + 1);
            int k;  // ranuras de la dirección
            Fm1Pre::MemMode mode;
            if (addrTxt == "R+#i") { k = 2; mode = Fm1Pre::MemRImm; }
            else if (addrTxt == "sp+#i") { k = 1; mode = Fm1Pre::MemSpImm; }
            else if (addrTxt == "sp") { k = 0; mode = Fm1Pre::MemSp; }
            else if (addrTxt == "R+R") { k = 2; mode = Fm1Pre::MemRR; }
            else if (addrTxt == "R+R<<#i") { k = 3; mode = Fm1Pre::MemRRShl; }
            else if (addrTxt == "R++=#i") { k = 2; mode = Fm1Pre::MemPostImm; }
            else if (addrTxt == "R++=R") { k = 2; mode = Fm1Pre::MemPostR; }
            else if (addrTxt == "++R=#i") { k = 2; mode = Fm1Pre::MemPreImm; }
            else if (addrTxt == "++R=R") { k = 2; mode = Fm1Pre::MemPreR; }
            else if (addrTxt == "--sp") { k = 0; mode = Fm1Pre::MemPushSp; }
            else return;
            Fm1Pre::MemSrc from;
            if (src == "R") from = Fm1Pre::SrcReg;
            else if (src == "#i" || src == "#h") from = Fm1Pre::SrcImm;
            else if (src == "rets") from = Fm1Pre::SrcRets;
            else return;
            Fm1Pre::MemOp mop;
            if (op == "=") mop = Fm1Pre::OpSet;
            else if (op == "|=") mop = Fm1Pre::OpOr;
            else if (op == "&=") mop = Fm1Pre::OpAnd;
            else if (op == "^=") mop = Fm1Pre::OpXor;
            else if (op == "+=") mop = Fm1Pre::OpAdd;
            else if (op == "-=") mop = Fm1Pre::OpSub;
            else return;
            if (n < k + (from == Fm1Pre::SrcRets ? 0 : 1))
                return;  // (le falta una ranura: exec_syntax falla)
            switch (mode)
            {
                case Fm1Pre::MemRImm:    p.fa = rg (0); p.fimm = (uint32_t) sl (1); break;
                case Fm1Pre::MemSpImm:   p.fimm = (uint32_t) sl (0); break;
                case Fm1Pre::MemRR:      p.fa = rg (0); p.fb = rg (1); p.fsh = 0; break;
                case Fm1Pre::MemRRShl:   p.fa = rg (0); p.fb = rg (1); p.fsh = (uint8_t) (sl (2) & 31); break;
                case Fm1Pre::MemPostImm:
                case Fm1Pre::MemPreImm:  p.fa = rg (0); p.fimm = (uint32_t) sl (1); break;
                case Fm1Pre::MemPostR:
                case Fm1Pre::MemPreR:    p.fa = rg (0); p.fb = rg (1); break;
                default: break;
            }
            if (from == Fm1Pre::SrcReg) p.fd = rg (k);
            else if (from == Fm1Pre::SrcImm) p.foff = (int64_t) (uint32_t) sl (k);
            p.fmode = mode;
            p.fsrc = from;
            p.fcond = mop;
            p.fw = w;
            p.fast = Fm1Pre::FastStX;
            return;
        }
    }
    // salto con decremento: if[s] (--R <op> #i) goto #i (el registro baja antes de comparar)
    if ((s.starts_with ("if (--R ") || s.starts_with ("ifs (--R ")) && s.ends_with (") goto #i") && n >= 3)
    {
        const bool sgn = s.starts_with ("ifs");
        sv cond = s.substr (s.find ("--R ") + 4);
        cond.remove_suffix (sv (") goto #i").size());
        const sv op = cond.substr (0, cond.find (' '));
        if (cond.substr (op.size()) != " #i")
            return;
        Cond c;
        if (op == "==") c = Cond::Eq;
        else if (op == "!=") c = Cond::Ne;
        else if (op == "<") c = sgn ? Cond::LtS : Cond::LtU;
        else if (op == ">") c = sgn ? Cond::GtS : Cond::GtU;
        else if (op == "<=") c = sgn ? Cond::LeS : Cond::LeU;
        else if (op == ">=") c = sgn ? Cond::GeS : Cond::GeU;
        else return;
        p.fcond = (uint8_t) c;
        p.fa = rg (0);
        p.fimm = (uint32_t) sl (1);
        p.foff = sl (2);
        p.fast = Fm1Pre::FastDecBr;
        return;
    }
    // saltos: if[s] (R <op> R|#x) goto #i
    if ((s.starts_with ("if (R ") || s.starts_with ("ifs (R ")) && s.ends_with (") goto #i") && n >= 3)
    {
        const bool sgn = s.starts_with ("ifs");
        sv cond = s.substr (s.find ('(') + 3, s.size() - sv (") goto #i").size() - (s.find ('(') + 3));
        const auto sp1 = cond.find (' ');
        if (sp1 == sv::npos)
            return;
        const sv op = cond.substr (0, sp1), rhs = cond.substr (sp1 + 1);
        Cond c;
        if (op == "==") c = Cond::Eq;
        else if (op == "!=") c = Cond::Ne;
        else if (op == "<") c = sgn ? Cond::LtS : Cond::LtU;
        else if (op == ">") c = sgn ? Cond::GtS : Cond::GtU;
        else if (op == "<=") c = sgn ? Cond::LeS : Cond::LeU;
        else if (op == ">=") c = sgn ? Cond::GeS : Cond::GeU;
        else return;
        p.fcond = (uint8_t) c;
        p.fa = rg (0);
        if (rhs == "R") { p.fb = rg (1); p.fast = Fm1Pre::FastBrR; }
        else { p.fimm = (uint32_t) sl (1); p.fast = Fm1Pre::FastBrI; }
        p.foff = sl (2);
        return;
    }
    const auto aluOf = [] (char c, Fm1Pre::AluOp& op)
    {
        switch (c)
        {
            case '+': op = Fm1Pre::Add; return true;
            case '-': op = Fm1Pre::Sub; return true;
            case '&': op = Fm1Pre::And; return true;
            case '|': op = Fm1Pre::Or; return true;
            case '^': op = Fm1Pre::Xor; return true;
            case '*': op = Fm1Pre::Mul; return true;
            default: return false;
        }
    };
    Fm1Pre::AluOp op;
    // R op= #i / R op= R: exactamente las formas de exec_syntax (+= -= |= &= ^= *=, sin #h)
    if ((s.size() == 6 || s.size() == 7) && s.starts_with ("R ") && s[3] == '=' && s[4] == ' ' && aluOf (s[2], op) && n >= 2)
    {
        const sv rhs = s.substr (5);
        if (rhs == "#i") { p.fd = p.fa = rg (0); p.fimm = (uint32_t) sl (1); p.fast = Fm1Pre::FastAluI; }
        else if (rhs == "R") { p.fd = p.fa = rg (0); p.fb = rg (1); p.fast = Fm1Pre::FastAluR; }
        else return;
        p.fcond = (uint8_t) op;
        return;
    }
    // R = R op #x: la lista de exec_syntax
    static const char* const aluImm[] = { "R = R + #i", "R = R + #h", "R = R - #i", "R = R & #h", "R = R | #h", "R = R ^ #h",
                                          "R = R * #h", "R = R & #i", "R = R | #i", "R = R ^ #i" };
    for (const auto* f : aluImm)
        if (s == f && n >= 3 && aluOf (s[6], op))
        {
            p.fd = rg (0);
            p.fa = rg (1);
            p.fimm = (uint32_t) sl (2);
            p.fcond = (uint8_t) op;
            p.fast = Fm1Pre::FastAluI;
            return;
        }
    // R = R op R (sin divisiones ni restos)
    static const char* const aluReg[] = { "R = R + R", "R = R - R", "R = R & R", "R = R | R", "R = R ^ R", "R = R * R" };
    for (const auto* f : aluReg)
        if (s == f && n >= 3 && aluOf (s[6], op))
        {
            p.fd = rg (0);
            p.fa = rg (1);
            p.fb = rg (2);
            p.fcond = (uint8_t) op;
            p.fast = Fm1Pre::FastAluR;
            return;
        }
    if (s == "R = R" && n >= 2) { p.fd = rg (0); p.fa = rg (1); p.fast = Fm1Pre::FastMov; return; }
    if ((s == "R = #i" || s == "R = #h") && n >= 2) { p.fd = rg (0); p.fimm = (uint32_t) sl (1); p.fast = Fm1Pre::FastMovI; return; }
    if (s == "goto #i" && n >= 1) { p.foff = sl (0); p.fast = Fm1Pre::FastGoto; return; }
    if (s == "call #i" && n >= 1) { p.foff = sl (0); p.fast = Fm1Pre::FastCall; return; }
    if (s == "rts") { p.fast = Fm1Pre::FastRts; return; }
    static const char* const parts[] = { "R = R.b0 (u)", "R = R.b0 (s)", "R = R.l (u)", "R = R.l (s)", "R = R.h (u)", "R = R.h (s)",
                                         "R = R.b1 (u)", "R = R.b2 (u)", "R = R.b3 (u)" };
    for (uint8_t k = 0; k < 9; ++k)
        if (s == parts[k] && n >= 2)
        {
            p.fd = rg (0);
            p.fa = rg (1);
            p.fsh = k;
            p.fast = Fm1Pre::FastPart;
            return;
        }
    // segunda tanda: la cola de exec_syntax con la V15 (sp += #i, R = cnum, campos de bits, desplazamientos...)
    if (s == "R = cnum" && n >= 1) { p.fd = rg (0); p.fast = Fm1Pre::FastCnum; return; }
    // icfg: la guarda de interrupciones de GHOULBOX (motion_guard) la lee y la escribe millones de veces por segundo
    if (s == "R = icfg" && n >= 1) { p.fd = rg (0); p.fast = Fm1Pre::FastIcfgRd; return; }
    if (s == "icfg = R" && n >= 1) { p.fd = rg (0); p.fast = Fm1Pre::FastIcfgWr; return; }
    // tercera tanda (misma semántica que sus manejadores de exec_syntax)
    if ((s == "R <<= R" || s == "R >>= R" || s == "R >>>= R" || s == "R <<= #i" || s == "R >>= #i" || s == "R >>>= #i") && n >= 2)
    {
        // R op= x es R = R op x con la cuenta del registro & 31 o el inmediato tal cual (FastShift: 0 <<, 1 >>, 2 >>>)
        p.fd = p.fa = rg (0);
        p.fcond = s.starts_with ("R <<") ? 0 : s.starts_with ("R >>>") ? 2 : 1;
        p.fidx = s.ends_with ('R');
        if (p.fidx) p.fb = rg (1);
        else p.fimm = (uint32_t) sl (1);
        p.fast = Fm1Pre::FastShift;
        return;
    }
    if ((s == "R = R / R (u)" || s == "R = R / R (s)" || s == "R = R % R (u)" || s == "R = R % R (s)") && n >= 3)
    {
        p.fd = rg (0);
        p.fa = rg (1);
        p.fb = rg (2);
        p.fcond = (uint8_t) ((s[6] == '%' ? 2 : 0) + (s.ends_with ("(s)") ? 1 : 0));
        p.fast = Fm1Pre::FastDiv;
        return;
    }
    if (s == "R = abs(R)" && n >= 2) { p.fd = rg (0); p.fa = rg (1); p.fast = Fm1Pre::FastAbs; return; }
    if (s == "R = ~R" && n >= 2) { p.fd = rg (0); p.fa = rg (1); p.fast = Fm1Pre::FastNot; return; }
    if ((s == "tbb [R]" || s == "tbh [R]") && n >= 1) { p.fa = rg (0); p.fw = s[2] == 'b' ? 1 : 2; p.fast = Fm1Pre::FastTb; return; }
    if (s == "call R" && n >= 1) { p.fa = rg (0); p.fast = Fm1Pre::FastCallR; return; }
    if (s == "rti") { p.fast = Fm1Pre::FastRti; return; }
    if (s == "[--sp] = {R*2}" || s == "{R*2} = [sp++]" || s == "[--sp] = {R*1}" || s == "{R*1} = [sp++]")
    {
        // 2 bytes 6n 04 / 4n 04 con la lista [max(n,3) .. min(n,4)]; 4 bytes d8 e8 / d4 e8 con máscara en bits 16-31
        uint32_t mask = 0;
        if (e.len == 2)
        {
            const auto m = (int) (raw & 0xf);
            for (int i = std::max (m, 3); i >= std::min (m, 4); --i)
                mask |= 1u << i;
        }
        else
            mask = (uint32_t) ((raw >> 16) & 0xffff);
        p.fimm = mask;
        p.fast = s.starts_with ("[--sp]") ? Fm1Pre::FastPushList : Fm1Pre::FastPopList;
        return;
    }
    if (s == "sp += #i")
    {
        if (e.len == 4 && (raw & 0xffff) == 0xe8f0)
        {
            const auto f = (uint32_t) ((raw >> 16) & 0x1fff);  // f0 e8 <imm> de 4 bytes: sext13(bits(16,28))
            p.fimm = (f & 0x1000) != 0 ? (f | ~0x1fffu) : f;
        }
        else if (n >= 1)
            p.fimm = (uint32_t) sl (0);
        else
            return;
        p.fast = Fm1Pre::FastSpAdd;
        return;
    }
    if (s == "R = sp + #i" && n >= 2) { p.fd = rg (0); p.fimm = (uint32_t) sl (1); p.fast = Fm1Pre::FastSpPlus; return; }
    if ((s == "R = uextra(R, p:#i, l:#i)" || s == "R = sextra(R, p:#i, l:#i)" || s == "R <= insert(R, p:#i, l:#i)") && n >= 4)
    {
        p.fd = rg (0);
        p.fa = rg (1);
        p.fsh = (uint8_t) (sl (2) & 31);
        p.fw = (uint8_t) (sl (3) & 31);
        p.fcond = s[4] == 'u' ? 0 : s[4] == 's' ? 1 : 2;
        p.fast = Fm1Pre::FastField;
        return;
    }
    if (s == "R = R + R + c" && n >= 3) { p.fd = rg (0); p.fa = rg (1); p.fb = rg (2); p.fast = Fm1Pre::FastAdc; return; }
    if (s == "sti" || s == "cli") { p.fimm = s == "sti" ? 1u : 0u; p.fast = Fm1Pre::FastIe; return; }
    if (s == "R = R & ~R" && n >= 3) { p.fd = rg (0); p.fa = rg (1); p.fb = rg (2); p.fast = Fm1Pre::FastAndNot; return; }
    if ((s == "R = R << #i" || s == "R = R >> #i" || s == "R = R >>> #i" || s == "R = R <<< #i" || s == "R = R << R"
         || s == "R = R >> R" || s == "R = R >>> R") && n >= 3)
    {
        p.fd = rg (0);
        p.fa = rg (1);
        if (s.ends_with ('R')) { p.fidx = true; p.fb = rg (2); }
        else { p.fimm = (uint32_t) sl (2); if (p.fimm == 0) p.fimm = 32; }  // la cuenta inmediata 0 es 32
        const sv kind = s.substr (6, s.find (' ', 6) - 6);
        p.fcond = kind == "<<" ? 0 : kind == ">>" ? 1 : kind == ">>>" ? 2 : 3;
        p.fast = Fm1Pre::FastShift;
        return;
    }
    if (s == "pc = [sp++]") { p.fast = Fm1Pre::FastPopPc; return; }
}
} // namespace fm1

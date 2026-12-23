// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Includes material from the VL1 emulator by PolyValens (CC0/MIT); that material keeps its own copyright and licence (see THIRD-PARTY-NOTICES.txt)
// Extraído de KoniSynth.cpp: se incluye desde allí, tras Engines/VL1.h, dentro de la misma unidad de compilación.
// No es una cabecera independiente.
#pragma once

// Calculadora del Casio VL-1 (selector en CAL). Portada de calculator.cpp y Vl1String.cpp del emulador de PolyValens
// (2006, CC0/MIT, github.com/linuxmao-org/VL1-emulator): 8 cifras, error por encima de 99 999 999 (se muestra el número
// dividido por 10^8 con la E), constante K al repetir el operador, %, √ y memoria. El manual disponible omite el capítulo de
// la calculadora (cap. XII "omitted"): el comportamiento es el de la referencia, sin contraste con el aparato.
// Cambios respecto a la referencia: un 0 a la izquierda se sustituye al teclear la cifra siguiente (la referencia mostraba
// "05") y un segundo punto decimal se ignora (la referencia lo añadía y atof lo cortaba). Vive en el hilo de mensajes.
struct VL1Calculator
{
    // Teclas: 0-16 las blancas del teclado (VL1::calcKeyFor) y la botonera del panel con su función en CAL
    enum Key { plusMinus = 0, dot, digit0, digit9 = digit0 + 9, divide, multiply, subtract, add, equals,
               keyReset /* AC */, keyDel /* C */, keyTempoUp /* √ */, keyTempoDown /* % */, keyRhythm, keyMlc /* MC */,
               keyMusic /* MR */, keyAutoPlay /* M- */, keyOneKey /* M+ */, numKeys };

    // Número como en la pantalla: signo (' ' o '-') y cifras con punto opcional. empty = cadena vacía de la referencia
    // (distinta de 0); fresh = tras Zero(): la cifra siguiente sustituye al 0
    struct Number
    {
        char sign = ' ';
        std::string body;
        bool empty = true, fresh = false;

        void clear() { sign = ' '; body.clear(); empty = true; fresh = false; }
        void zero() { sign = ' '; body = "0"; empty = false; fresh = true; }
        bool isZero() const { return value() == 0.0; }
        int lengthWithoutDot() const // la referencia cuenta el signo: 8 cifras como máximo
        {
            if (empty) return 0;
            int n = 1;
            for (auto ch : body) n += ch != '.' ? 1 : 0;
            return n;
        }
        void addChar (char ch)
        {
            if (empty) zero();
            if (fresh)
            {
                body = ch == '.' ? std::string ("0.") : std::string (1, ch);
                fresh = false;
            }
            else if (ch == '.')
            {
                if (body.find ('.') == std::string::npos) body += '.';
            }
            else if (body == "0")
                body = std::string (1, ch);
            else
                body += ch;
        }
        void invertSign() { sign = sign == '-' ? ' ' : '-'; if (empty) { body = "0"; empty = false; } }
        double value() const // sin strtod: no depende del locale
        {
            double v = 0.0, scale = 0.0;
            for (auto ch : body)
            {
                if (ch == '.') { scale = 1.0; continue; }
                v = v * 10.0 + (ch - '0');
                if (scale > 0.0) scale *= 10.0;
            }
            if (scale > 0.0) v /= scale;
            return sign == '-' ? -v : v;
        }
        // SetFromDouble: sprintf("% 0*.*f", 9, 9 - cifras enteras) y se quita el último carácter (trunca a 8 cifras). Las
        // cifras enteras se cuentan con >= (la referencia usa >: con 1, 10, 100... salían 9 cifras, una más de las que caben)
        void setFromDouble (double d, bool stripZeroes = true)
        {
            int digits = 0;
            if (std::abs (d) < 1.0) digits = 1;
            else for (double d2 = 1.0; std::abs (d) >= d2; d2 *= 10.0) ++digits;
            char buf[64];
            const auto n = std::snprintf (buf, sizeof (buf), "% 0*.*f", 9, juce::jmax (0, 9 - digits), d);
            std::string s (buf, (size_t) juce::jlimit (0, (int) sizeof (buf) - 1, n));
            if (! s.empty()) s.pop_back();
            for (auto& ch : s) if (ch == ',') ch = '.'; // locale con coma decimal
            sign = ! s.empty() && s[0] == '-' ? '-' : ' ';
            body = s.size() > 1 ? s.substr (1) : std::string ("0");
            empty = false;
            fresh = false;
            if (stripZeroes) stripTrailingZeroes();
        }
        void stripTrailingZeroes()
        {
            if (body.find ('.') == std::string::npos) return;
            while (! body.empty() && body.back() == '0') body.pop_back();
            if (! body.empty() && body.back() == '.') body.pop_back();
            if (body.empty()) body = "0";
        }
    };

    VL1Calculator() { clearAll (true); shown = str1; }

    // Pantalla: el número que la referencia devuelve en cada pulsación, la E, la M (memoria distinta de 0), la K y el
    // operador en curso ('+', '-', '*', '/' o 0)
    const Number& display() const { return shown; }
    bool error() const { return bError; }
    bool memory() const { return ! strM.empty && ! strM.isZero(); }
    double memoryValue() const { return strM.empty ? 0.0 : strM.value(); } // el código ADSR sale de aquí (manual, cap. IX)
    bool constant() const { return bK; }
    char op() const { return bK ? operatorK : Operator; }

    void input (int key)
    {
        shown = inputImpl (key);
    }

private:
    enum Mode { enterNumber1, enterOperator, enterNumber2, percentMode };
    Number str1, str2, strK, strM, strPerc, shown;
    char Operator = 0, operatorK = 0, operatorPerc = 0;
    Mode mode = enterNumber1;
    bool bK = false, bError = false, bPendingClear = false, bPendingStrip = false;

    void clearAll (bool clearK)
    {
        str1.clear();
        str1.zero();
        str2.clear();
        strPerc.clear();
        Operator = 0;
        mode = enterNumber1;
        bError = false;
        bPendingClear = false;
        bPendingStrip = false;
        if (clearK) { strK.clear(); bK = false; operatorK = 0; }
    }

    bool check (double& n)
    {
        if (std::abs (n) > 99999999.0)
        {
            n /= 100000000.0;
            bError = true;
        }
        return bError;
    }

    // Operandos de = y %: con K, el último resultado y la constante; sin segundo número, + y - suman 0 y × ÷ usan el primero
    void operands (double& n1, double& n2) const
    {
        n1 = bK && ! str2.empty ? str2.value() : str1.value();
        if (bK) n2 = strK.value();
        else if (str2.empty) n2 = (Operator == '-' || Operator == '+') ? 0.0 : str1.value();
        else n2 = str2.value();
    }

    // keepZeroesOnError: = conserva los ceros si hay error (SetFromDouble(n1, !bError), tras Check); % siempre los quita
    void finish (double n1, bool clearK, bool keepZeroesOnError)
    {
        check (n1);
        str1.setFromDouble (n1, ! (keepZeroesOnError && bError));
        if (clearK) bK = false;
        if (bK) str2.setFromDouble (n1);
        else { str2.clear(); strK.clear(); bK = false; operatorK = 0; Operator = 0; }
        mode = enterNumber1;
    }

    const Number& calculate (bool clearK = true)
    {
        if (str1.empty) { str1.zero(); return str1; }
        double n1, n2;
        operands (n1, n2);
        switch (bK ? operatorK : Operator)
        {
            case '+': n1 += n2; break;
            case '-': n1 -= n2; break;
            case '*': n1 *= n2; break;
            case '/': if (n2 != 0.0) n1 /= n2; else { n1 = 0.0; bError = true; } break;
            default: break;
        }
        finish (n1, clearK, true);
        return str1;
    }

    const Number& calculatePercentage()
    {
        if (str1.empty) { str1.zero(); return str1; }
        double n1, n2;
        operands (n1, n2);
        switch (bK ? operatorK : Operator)
        {
            case '+': n1 /= (1.0 - n2 / 100.0); break;       // margen sobre el precio de venta
            case '-': n1 = 100.0 * (n1 - n2) / n2; break;    // variación porcentual
            case '*': n1 *= 0.01 * n2; break;
            case '/': if (n2 != 0.0) n1 /= 0.01 * n2; else { n1 = 0.0; bError = true; } break;
            default: break;
        }
        if (! std::isfinite (n1)) { n1 = 0.0; bError = true; } // (la referencia no lo trata: - con 0 da inf)
        finish (n1, false, false);
        return str1;
    }

    bool squareRoot (Number& s)
    {
        if (s.empty) { s.zero(); return false; }
        const auto n = s.value();
        if (n < 0.0) bError = true;
        s.setFromDouble (std::sqrt (std::abs (n)));
        return ! bError;
    }

    bool addToMemory (double sign)
    {
        auto n = strM.value() + sign * str1.value();
        if (check (n)) return false;
        strM.setFromDouble (n);
        return true;
    }

    const Number& addChar (char ch)
    {
        const auto isNumber = ch == '.' || (ch >= '0' && ch <= '9');
        if (isNumber)
        {
            if (mode == percentMode) mode = enterNumber1;
            if (mode == enterNumber1)
            {
                if (bPendingClear && ! bError) clearAll (false);
                if (str1.empty) str1.zero();
                if (str1.lengthWithoutDot() <= 8 || str1.fresh) str1.addChar (ch);
                return str1;
            }
            if (mode == enterOperator)
            {
                str2.clear();
                mode = enterNumber2;
            }
            if (str2.empty) str2.zero();
            if (str2.lengthWithoutDot() <= 8 || str2.fresh) str2.addChar (ch);
            return str2;
        }

        switch (mode)
        {
            case percentMode:
                mode = enterOperator;
                if (operatorPerc == '*' && (ch == '+' || ch == '-'))
                {
                    str2 = strPerc;
                    if (ch == '-') str1.invertSign();
                    Operator = '+';
                    return calculate();
                }
                if (operatorPerc == '+' && ch == '-')
                {
                    str2 = strPerc;
                    Operator = ch;
                    return calculate();
                }
                break;
            case enterNumber1:
                bK = false;
                mode = enterOperator;
                break;
            case enterNumber2:
                calculate();
                mode = enterOperator;
                break;
            case enterOperator:
                if (ch == Operator)
                {
                    bK = ! bK;
                    if (bK) { strK = str1; operatorK = Operator; }
                    else str2 = strK;
                }
                else
                    bK = false;
                break;
        }
        Operator = ch;
        if (mode == enterNumber2) return str2;
        if (bPendingStrip)
        {
            // Tras borrar un error con C: 123456 × 741852 = E 915.86080; C -> 915.86080; un operador -> 915.8608
            bPendingStrip = false;
            str1.stripTrailingZeroes();
        }
        return str1;
    }

    const Number& inputImpl (int key)
    {
        if (bError && key != keyReset && key != keyDel) return str1;
        if (key >= digit0 && key <= digit9) return addChar ((char) ('0' + key - digit0));
        switch (key)
        {
            case plusMinus:
                if (mode == enterNumber1 || mode == enterOperator) { str1.invertSign(); return str1; }
                if (mode == enterNumber2) { str2.invertSign(); return str2; }
                return str1;
            case dot:      return addChar ('.');
            case divide:   return addChar ('/');
            case multiply: return addChar ('*');
            case subtract: return addChar ('-');
            case add:      return addChar ('+');
            case equals:
                bPendingClear = true;
                return calculate (false);
            case keyReset: // AC
                clearAll (true);
                str1.zero();
                break;
            case keyDel:   // C
                if (bError) { bError = false; bPendingStrip = true; }
                else if (mode == enterNumber1) { str1.zero(); return str1; }
                else if (mode == enterNumber2) { str2.zero(); return str2; }
                break;
            case keyTempoUp: // √
                if (mode == enterNumber1) { bPendingClear = true; squareRoot (str1); }
                else if (mode == enterOperator && str2.empty) { str2 = str1; squareRoot (str2); return str2; }
                else if (mode == enterNumber2) { squareRoot (str2); return str2; }
                break;
            case keyTempoDown: // %
                if (mode == enterOperator) str2 = str1;
                if (mode != enterNumber1)
                {
                    strPerc = str1;
                    operatorPerc = Operator;
                    bPendingClear = true;
                    calculatePercentage();
                    mode = percentMode;
                }
                break;
            case keyMlc: // MC
                strM.clear();
                break;
            case keyMusic: // MR
                if (strM.empty) strM.zero();
                if (mode == enterNumber1) { bPendingClear = true; str1 = strM; }
                else if (mode == enterOperator || mode == enterNumber2) { str2 = strM; return str2; }
                return str1;
            case keyAutoPlay: // M-
            case keyOneKey:   // M+
                bPendingClear = true;
                calculate();
                if (! bError && ! addToMemory (key == keyOneKey ? 1.0 : -1.0)) str1.zero();
                break;
            default:
                break;
        }
        return str1;
    }
};

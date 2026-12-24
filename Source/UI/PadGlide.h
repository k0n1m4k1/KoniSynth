// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde UI/PadControls.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Una coordenada que va sola hacia su destino. Son dos muelles con amortiguamiento crítico encadenados: el primero lleva la mira
// hasta el destino y el segundo, la mano hasta la mira. Arranca y frena suave, y si el destino cambia a medio camino conserva
// velocidad y aceleración: gira en curva, sin esquinas
struct GlidingAxis
{
    struct Spring
    {
        float position = 0.0f, velocity = 0.0f; // 0..1 y 1/s

        void advance (float seconds, float stiffness, float target)
        {
            const auto decay = std::exp (-stiffness * seconds);
            const auto distance = position - target;
            const auto drift = (velocity + stiffness * distance) * seconds;
            velocity = (velocity - stiffness * drift) * decay;
            position = target + (distance + drift) * decay;
        }
    };

    Spring aim, hand;
    float target = 0.0f;

    void jumpTo (float place)
    {
        aim = { place, 0.0f };
        hand = aim;
        target = place;
    }

    void advance (float seconds, float travelTime) // travelTime: lo que tarda en recorrer el 99 % desde parada
    {
        constexpr float settling = 10.05f; // (1 + k + k^2/2 + k^3/6) e^-k = 0,01
        const auto stiffness = settling / travelTime;
        aim.advance (seconds, stiffness, target);
        hand.advance (seconds, stiffness, aim.position);
    }

    template <typename Convert>
    void convert (const Convert& toNewScale, float ratio) // cambia la escala de la coordenada sin mover la mano
    {
        for (auto* spring : { &aim, &hand })
        {
            spring->position = toNewScale (spring->position);
            spring->velocity *= ratio;
        }
        target = toNewScale (target);
    }

    bool hasArrived() const
    {
        constexpr float near = 0.0005f, slow = 0.005f; // 0,04 semitonos con el rango de C1 a C7
        return std::abs (aim.position - target) < near && std::abs (hand.position - target) < near && std::abs (hand.velocity) < slow;
    }
};

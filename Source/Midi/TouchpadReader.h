// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Toques de un panel táctil de precisión, dedo a dedo. Lo implementa Source/TouchpadReader.cpp, una unidad aparte para
// que windows.h no entre en la del plugin. Solo biblioteca estándar: lo usan el plugin y KoniBench
#pragma once

#include <memory>
#include <string>
#include <vector>

namespace Touchpad
{
// Un dedo en un barrido del panel. Posición de 0 a 1 desde la esquina superior izquierda. Un dedo apoyado repite isDown
// en cada barrido (7 ms en el panel medido); al levantarse llega una vez con isDown a false
struct Touch
{
    int finger = 0; // número que le da el panel mientras está apoyado
    bool isDown = false;
    float x = 0.0f, y = 0.0f;
};

struct Device
{
    std::string id;   // fabricante y modelo: el mismo panel en otro puerto USB conserva el suyo
    std::string name; // para mostrar
};

// Recibe los toques en el hilo del lector: no puede esperar al hilo de mensajes
class Listener
{
public:
    virtual ~Listener() = default;
    virtual void touchChanged (const Touch& touch) = 0;
    virtual void touchesLost() = 0; // panel desconectado: los dedos apoyados ya no se levantarán
};

bool isSupported(); // de momento, solo Windows
std::vector<Device> connectedDevices();

// Windows mueve el puntero con el panel salvo que «Dejar activado el panel táctil cuando hay un mouse conectado» esté
// sin marcar y haya un ratón. Los toques llegan en los dos casos [medido en Windows 11]
bool movesPointer();
void openSystemSettings();

// Lector único por proceso, porque Windows solo admite un destinatario de estos datos en cada uno. Su hilo vive
// mientras alguien conserve el objeto
class Reader
{
public:
    static std::shared_ptr<Reader> shared();
    ~Reader();

    void add (Listener& listener, const std::string& deviceId);
    void remove (Listener& listener); // al volver, el oyente ya no recibe nada

private:
    Reader();
    class Implementation;
    std::unique_ptr<Implementation> implementation;
};
} // namespace Touchpad

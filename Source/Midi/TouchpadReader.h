// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Toques de un panel táctil de precisión, dedo a dedo. Lo implementan Source/TouchpadReader.cpp (Windows),
// TouchpadReaderLinux.cpp y TouchpadReaderMac.mm, unidades aparte para que los ficheros del sistema no entren en la del
// plugin. Solo biblioteca estándar: lo usan el plugin y KoniBench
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
    bool isReadable = true; // en Linux hace falta permiso
};

// Recibe los toques en el hilo del lector: no puede esperar al hilo de mensajes
class Listener
{
public:
    virtual ~Listener() = default;
    virtual void touchChanged (const Touch& touch) = 0;
    virtual void touchesLost() = 0; // panel desconectado: los dedos apoyados ya no se levantarán
};

bool isSupported();
std::vector<Device> connectedDevices();

// Windows mueve el puntero con el panel salvo que «Dejar activado el panel táctil cuando hay un mouse conectado» esté
// sin marcar y haya un ratón. Los toques llegan en los dos casos [medido en Windows 11]
bool movesPointer();
void openSystemSettings();

// macOS y Linux: el panel solo toca mientras el lector retiene el puntero (Reader::takePointer)
bool holdsPointer();

// Lector único por proceso, porque Windows solo admite un destinatario de estos datos en cada uno. Su hilo vive
// mientras alguien conserve el objeto
class Reader
{
public:
    static std::shared_ptr<Reader> shared();
    ~Reader();

    void add (Listener& listener, const std::string& deviceId);
    void remove (Listener& listener); // al volver, el oyente ya no recibe nada

    // Donde holdsPointer() es verdadero; desde el hilo de mensajes. nativeView: la vista de la ventana (macOS)
    bool takePointer (void* nativeView, const std::string& deviceId);
    void releasePointer();
    bool hasPointer() const; // falso también si el panel se ha desconectado

private:
    Reader();
    class Implementation;
    std::unique_ptr<Implementation> implementation;
};
} // namespace Touchpad

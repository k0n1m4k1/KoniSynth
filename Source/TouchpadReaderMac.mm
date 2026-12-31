// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Lector del panel táctil en macOS (Midi/TouchpadReader.h), con los toques públicos de AppKit (NSTouch). Llegan a la
// ventana que está bajo el puntero, y con ellos se movería el puntero: mientras se toca, se queda quieto y oculto y los
// clics no llegan a nadie. Todo ocurre en el hilo de mensajes. Se compila con ARC. Sin probar en un Mac.
//
// Límite: los gestos del sistema con tres o cuatro dedos (Mission Control, cambiar de escritorio) siguen activos
#import <AppKit/AppKit.h>

#include <vector>

#include "Midi/TouchpadListeners.h"

namespace Touchpad
{
namespace
{
constexpr const char* trackpadId = "trackpad"; // macOS no dice de cuál viene cada toque: todos son uno

constexpr NSEventMask touchEvents = NSEventMaskGesture | NSEventMaskBeginGesture | NSEventMaskEndGesture | NSEventMaskMagnify
                                    | NSEventMaskRotate | NSEventMaskSwipe | NSEventMaskSmartMagnify | NSEventMaskPressure;
constexpr NSEventMask pointerEvents = NSEventMaskMouseMoved | NSEventMaskScrollWheel | NSEventMaskLeftMouseDragged
                                      | NSEventMaskRightMouseDragged | NSEventMaskOtherMouseDragged;
constexpr NSEventMask buttonDownEvents = NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown | NSEventMaskOtherMouseDown;
constexpr NSEventMask buttonUpEvents = NSEventMaskLeftMouseUp | NSEventMaskRightMouseUp | NSEventMaskOtherMouseUp;

bool isOneOf (NSEvent* event, NSEventMask mask) { return (NSEventMaskFromType (event.type) & mask) != 0; }

//==============================================================================
// Los objetos con que AppKit distingue los dedos, convertidos en números
class FingerNumbers
{
public:
    int numberOf (id identity)
    {
        for (size_t index = 0; index < identities.size(); ++index)
            if ([identities[index] isEqual: identity])
                return (int) index;
        for (size_t index = 0; index < identities.size(); ++index)
        {
            if (identities[index] == nil)
            {
                identities[index] = identity;
                return (int) index;
            }
        }
        identities.push_back (identity);
        return (int) identities.size() - 1;
    }

    void forget (int number) { identities[(size_t) number] = nil; }

private:
    std::vector<id> identities;
};
} // namespace

//==============================================================================
bool isSupported() { return true; }
bool holdsPointer() { return true; }
bool movesPointer() { return false; } // solo toca cuando el puntero ya está quieto
void openSystemSettings() {}
std::vector<Device> connectedDevices() { return { { trackpadId, "Trackpad" } }; }

//==============================================================================
class Reader::Implementation
{
public:
    ~Implementation() { release(); }

    bool take (NSView* newView)
    {
        release();
        if (newView == nil)
            return false;
        view = newView;
        typesBefore = view.allowedTouchTypes;
        wantedRestingBefore = view.wantsRestingTouches;
        view.allowedTouchTypes = NSTouchTypeMaskIndirect;
        view.wantsRestingTouches = YES; // un dedo quieto es una nota mantenida

        const auto events = touchEvents | pointerEvents | buttonDownEvents | buttonUpEvents;
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask: events
                                                        handler: ^NSEvent* (NSEvent* event) { return filter (event); }];
        CGAssociateMouseAndMouseCursorPosition (false);
        [NSCursor hide];
        return true;
    }

    void release()
    {
        if (monitor == nil)
            return;
        [NSEvent removeMonitor: monitor];
        monitor = nil;
        CGAssociateMouseAndMouseCursorPosition (true);
        [NSCursor unhide]; // una vez por cada hide: AppKit los cuenta
        view.allowedTouchTypes = typesBefore;
        view.wantsRestingTouches = wantedRestingBefore;
        view = nil;
        buttonsSwallowed = 0;
        fingers = {};
        listeners.lose (trackpadId);
    }

    bool hasPointer() const { return monitor != nil; }

    Listeners listeners;

private:
    // Lo que se devuelve sigue su camino; nil lo detiene
    NSEvent* filter (NSEvent* event)
    {
        if (isOneOf (event, touchEvents))
        {
            readTouches (event);
            return nil;
        }
        if (isOneOf (event, buttonUpEvents))
            return releaseButton (event);
        if (isOneOf (event, buttonDownEvents))
            ++buttonsSwallowed;
        return nil;
    }

    NSEvent* releaseButton (NSEvent* event) // el que se pulsó antes de quedarse con el puntero tiene que llegar
    {
        if (buttonsSwallowed == 0)
            return event;
        --buttonsSwallowed;
        return nil;
    }

    void readTouches (NSEvent* event)
    {
        if (! isOneOf (event, NSEventMaskGesture)) // los demás gestos no llevan los dedos
            return;
        for (NSTouch* touch in [event touchesMatchingPhase: NSTouchPhaseAny inView: view])
            deliver (touch);
    }

    void deliver (NSTouch* source)
    {
        const auto isUp = (source.phase & (NSTouchPhaseEnded | NSTouchPhaseCancelled)) != 0;
        const auto place = source.normalizedPosition; // desde la esquina inferior izquierda
        Touch touch;
        touch.finger = fingers.numberOf (source.identity);
        touch.isDown = ! isUp;
        touch.x = (float) place.x;
        touch.y = 1.0f - (float) place.y;
        listeners.deliver (trackpadId, touch);
        if (isUp)
            fingers.forget (touch.finger);
    }

    NSView* view = nil;
    id monitor = nil;
    NSTouchTypeMask typesBefore = 0;
    BOOL wantedRestingBefore = NO;
    int buttonsSwallowed = 0;
    FingerNumbers fingers;
};

Reader::Reader() : implementation (std::make_unique<Implementation>()) {}
Reader::~Reader() = default;
void Reader::add (Listener& listener, const std::string& deviceId) { implementation->listeners.add (listener, deviceId); }
void Reader::remove (Listener& listener) { implementation->listeners.remove (listener); }
bool Reader::takePointer (void* view, const std::string&) { return implementation->take ((__bridge NSView*) view); }
void Reader::releasePointer() { implementation->release(); }
bool Reader::hasPointer() const { return implementation->hasPointer(); }
} // namespace Touchpad

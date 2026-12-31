// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Lector de paneles táctiles en Linux (Midi/TouchpadReader.h), por evdev. El escritorio usa el panel como puntero, así
// que mientras se toca se le quita (EVIOCGRAB); el núcleo se lo devuelve solo si el proceso muere. Hace falta permiso
// para abrir /dev/input/eventN: lo da la regla udev de Resources/linux
#include "Midi/TouchpadReader.h"

#if defined (__linux__)
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <array>
#include <atomic>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <thread>

#include "Midi/TouchpadListeners.h"
#include "Midi/TouchpadSlots.h"

namespace Touchpad
{
namespace
{
namespace fs = std::filesystem;

struct Node // un panel en /sys/class/input
{
    Device device;
    std::string path; // /dev/input/eventN
};

std::string readLine (const fs::path& file)
{
    std::ifstream stream (file);
    std::string line;
    std::getline (stream, line);
    return line;
}

// Las máscaras de /sys son palabras hexadecimales de un long, de la más alta a la más baja
bool hasBit (const std::string& mask, int bit)
{
    constexpr int wordBits = (int) (8 * sizeof (unsigned long));
    std::istringstream stream (mask);
    std::vector<unsigned long> words;
    for (std::string word; stream >> word;)
        words.push_back (std::strtoul (word.c_str(), nullptr, 16));
    const auto fromLowest = (size_t) (bit / wordBits);
    if (fromLowest >= words.size())
        return false;
    return ((words[words.size() - 1 - fromLowest] >> (bit % wordBits)) & 1UL) != 0;
}

// Con ranuras y sin ser una pantalla
bool isTouchpad (const fs::path& device)
{
    const auto properties = readLine (device / "properties");
    const auto axes = readLine (device / "capabilities" / "abs");
    const auto isIndirect = hasBit (properties, INPUT_PROP_POINTER) && ! hasBit (properties, INPUT_PROP_DIRECT);
    return isIndirect && hasBit (axes, ABS_MT_SLOT) && hasBit (axes, ABS_MT_POSITION_X) && hasBit (axes, ABS_MT_POSITION_Y);
}

std::vector<Node> listNodes()
{
    std::vector<Node> nodes;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator ("/sys/class/input", error))
    {
        const auto file = entry.path().filename().string();
        const auto device = entry.path() / "device";
        if (file.rfind ("event", 0) != 0 || ! isTouchpad (device))
            continue;
        const auto path = "/dev/input/" + file;
        const auto name = readLine (device / "name");
        const auto id = readLine (device / "id" / "vendor") + ":" + readLine (device / "id" / "product") + " " + name;
        nodes.push_back ({ { id, name, access (path.c_str(), R_OK) == 0 }, path });
    }
    return nodes;
}

//==============================================================================
class FileDescriptor
{
public:
    explicit FileDescriptor (int newDescriptor = -1) : descriptor (newDescriptor) {}
    ~FileDescriptor()
    {
        if (descriptor >= 0)
            close (descriptor);
    }
    FileDescriptor (const FileDescriptor&) = delete;
    FileDescriptor& operator= (const FileDescriptor&) = delete;

    int get() const { return descriptor; }
    bool isOpen() const { return descriptor >= 0; }

private:
    int descriptor;
};

//==============================================================================
// Un panel abierto. Se queda con él en cuanto no hay ningún dedo ni botón pulsado: antes, el escritorio no vería
// levantarse el dedo que ha hecho clic en la tecla y lo daría por apoyado
class OpenTouchpad
{
public:
    explicit OpenTouchpad (const std::string& path) : file (open (path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC))
    {
        input_absinfo slotInfo {}, x {}, y {};
        const auto hasAxes = file.isOpen() && ioctl (file.get(), EVIOCGABS (ABS_MT_SLOT), &slotInfo) >= 0
                             && ioctl (file.get(), EVIOCGABS (ABS_MT_POSITION_X), &x) >= 0
                             && ioctl (file.get(), EVIOCGABS (ABS_MT_POSITION_Y), &y) >= 0;
        if (! hasAxes || slotInfo.maximum < 0)
            return;
        numSlots = (size_t) slotInfo.maximum + 1;
        slots.emplace (numSlots, Slots::Axis { x.minimum, x.maximum }, Slots::Axis { y.minimum, y.maximum });
        readState();
    }

    ~OpenTouchpad()
    {
        if (isGrabbed)
            ioctl (file.get(), EVIOCGRAB, 0);
    }

    bool isUsable() const { return slots.has_value(); }
    int descriptor() const { return file.get(); }

    bool grabWhenFree() // falso: otro programa lo tiene
    {
        if (isGrabbed || slots->hasFingers() || hasButtonDown())
            return true;
        isGrabbed = ioctl (file.get(), EVIOCGRAB, 1) == 0;
        return isGrabbed;
    }

    // Lee lo que haya. Falso: el panel ya no está. Hasta quedarse con él no cuenta nada
    template <typename Deliver>
    bool readEvents (const Deliver& deliver)
    {
        const auto deliverIfOwned = [this, &deliver] (const Touch& touch)
        {
            if (isGrabbed)
                deliver (touch);
        };
        std::array<input_event, 64> events;
        for (;;)
        {
            const auto numBytes = read (file.get(), events.data(), sizeof (events));
            if (numBytes < 0 && errno == EINTR)
                continue;
            if (numBytes < 0)
                return errno == EAGAIN;
            if (numBytes == 0)
                return false;
            const auto count = (size_t) numBytes / sizeof (input_event);
            for (size_t index = 0; index < count; ++index)
                slots->handle (events[index].type, events[index].code, events[index].value, deliverIfOwned);
            if (slots->wantsState())
            {
                readState();
                slots->deliverChanges (deliverIfOwned);
            }
        }
    }

private:
    void readState()
    {
        const auto tracking = valuesOf (ABS_MT_TRACKING_ID);
        const auto x = valuesOf (ABS_MT_POSITION_X), y = valuesOf (ABS_MT_POSITION_Y);
        std::vector<Slots::Slot> state (numSlots);
        for (size_t index = 0; index < numSlots; ++index)
            state[index] = { tracking[index], x[index], y[index] };
        input_absinfo slotInfo {};
        ioctl (file.get(), EVIOCGABS (ABS_MT_SLOT), &slotInfo);
        slots->setAll (state, slotInfo.value);
    }

    std::vector<int> valuesOf (int code) const // uno por ranura; si no se puede leer, libres
    {
        std::vector<__s32> request (numSlots + 1, Slots::noFinger); // el primero es el código que se pide
        request[0] = code;
        ioctl (file.get(), EVIOCGMTSLOTS (request.size() * sizeof (__s32)), request.data());
        return { request.begin() + 1, request.end() };
    }

    bool hasButtonDown() const
    {
        std::array<unsigned char, KEY_MAX / 8 + 1> keys {};
        if (ioctl (file.get(), EVIOCGKEY (keys.size()), keys.data()) < 0)
            return false;
        const auto isDown = [&keys] (int code) { return ((keys[(size_t) code / 8] >> (code % 8)) & 1) != 0; };
        return isDown (BTN_LEFT) || isDown (BTN_RIGHT) || isDown (BTN_MIDDLE);
    }

    FileDescriptor file;
    size_t numSlots = 0;
    std::optional<Slots> slots;
    bool isGrabbed = false;
};
} // namespace

//==============================================================================
bool isSupported() { return true; }
bool holdsPointer() { return true; }
bool movesPointer() { return false; } // solo toca cuando el puntero ya está quieto
void openSystemSettings() {}

std::vector<Device> connectedDevices()
{
    std::vector<Device> devices;
    for (const auto& node : listNodes())
        devices.push_back (node.device);
    return devices;
}

//==============================================================================
// El hilo y el panel abierto solo existen mientras se tiene el puntero
class Reader::Implementation
{
public:
    ~Implementation() { release(); }

    bool take (const std::string& deviceId)
    {
        release();
        for (const auto& node : listNodes())
        {
            if (node.device.id != deviceId)
                continue;
            touchpad = std::make_unique<OpenTouchpad> (node.path);
            if (touchpad->isUsable())
                return start (deviceId);
        }
        touchpad.reset();
        return false;
    }

    void release()
    {
        if (thread.joinable())
        {
            const char stop = 0;
            [[maybe_unused]] const auto written = write (stopPipe[1], &stop, 1);
            thread.join();
            close (stopPipe[0]);
            close (stopPipe[1]);
        }
        touchpad.reset();
        isRunning = false;
    }

    bool hasPointer() const { return isRunning.load(); }

    Listeners listeners;

private:
    bool start (const std::string& deviceId)
    {
        if (pipe2 (stopPipe, O_CLOEXEC) != 0)
        {
            touchpad.reset();
            return false;
        }
        isRunning = true;
        thread = std::thread ([this, deviceId] { run (deviceId); });
        return true;
    }

    void run (const std::string& deviceId)
    {
        const auto deliver = [this, &deviceId] (const Touch& touch) { listeners.deliver (deviceId, touch); };
        std::array<pollfd, 2> waits { pollfd { touchpad->descriptor(), POLLIN, 0 }, pollfd { stopPipe[0], POLLIN, 0 } };
        while (touchpad->grabWhenFree())
        {
            const auto numReady = poll (waits.data(), waits.size(), -1);
            const auto wasInterrupted = numReady < 0 && errno == EINTR;
            if (wasInterrupted)
                continue;
            if (numReady < 0 || waits[1].revents != 0 || ! touchpad->readEvents (deliver))
                break;
        }
        listeners.lose (deviceId);
        isRunning = false;
    }

    std::unique_ptr<OpenTouchpad> touchpad; // con el hilo en marcha, solo lo usa él
    std::thread thread;
    std::atomic<bool> isRunning { false };
    int stopPipe[2] { -1, -1 };
};

Reader::Reader() : implementation (std::make_unique<Implementation>()) {}
Reader::~Reader() = default;
void Reader::add (Listener& listener, const std::string& deviceId) { implementation->listeners.add (listener, deviceId); }
void Reader::remove (Listener& listener) { implementation->listeners.remove (listener); }
bool Reader::takePointer (void*, const std::string& deviceId) { return implementation->take (deviceId); }
void Reader::releasePointer() { implementation->release(); }
bool Reader::hasPointer() const { return implementation->hasPointer(); }
} // namespace Touchpad
#endif

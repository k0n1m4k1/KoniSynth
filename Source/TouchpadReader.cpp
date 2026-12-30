// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Lector de paneles táctiles de precisión en Windows (Midi/TouchpadReader.h). Usa Raw Input: entrega los informes HID
// del panel aunque Windows no lo use como puntero, y no necesita permisos ni controladores. En otros sistemas no hace
// nada.
//
// Los usos HID (contacto, número de dedo, contactos del barrido) son los de «Windows Precision Touchpad Collection»:
// https://learn.microsoft.com/windows-hardware/design/component-guidelines/touchpad-windows-precision-touchpad-collection
#include "Midi/TouchpadReader.h"

#if defined (_WIN32)
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <hidsdi.h>
 #include <shellapi.h>

 #include <algorithm>
 #include <cwctype>
 #include <future>
 #include <map>
 #include <mutex>
 #include <thread>
#endif

namespace Touchpad
{
#if defined (_WIN32)
namespace
{
constexpr USAGE genericPage = 0x01, digitizerPage = 0x0D;
constexpr USAGE touchpadUsage = 0x05, tipUsage = 0x42, contactIdUsage = 0x51, contactCountUsage = 0x54;
constexpr USAGE xUsage = 0x30, yUsage = 0x31;
constexpr wchar_t windowClassName[] = L"KoniSynthTouchpadReader";

std::string narrow (const std::wstring& text)
{
    const auto size = WideCharToMultiByte (CP_UTF8, 0, text.data(), (int) text.size(), nullptr, 0, nullptr, nullptr);
    std::string result ((size_t) size, '\0');
    WideCharToMultiByte (CP_UTF8, 0, text.data(), (int) text.size(), result.data(), size, nullptr, nullptr);
    return result;
}

// Ruta de un dispositivo: \\?\HID#VID_05AC&PID_0265&MI_01&Col02#7&b35586b&0&0001#{...}
std::wstring pathOf (HANDLE device)
{
    UINT length = 0; // en letras
    GetRawInputDeviceInfoW (device, RIDI_DEVICENAME, nullptr, &length);
    std::wstring path (length, L'\0');
    if (length == 0 || GetRawInputDeviceInfoW (device, RIDI_DEVICENAME, path.data(), &length) == (UINT) -1)
        return {};
    path.resize (wcsnlen (path.c_str(), path.size()));
    return path;
}

// Lo que va entre las dos primeras almohadillas: fabricante, modelo y colección, sin el puerto
std::wstring modelOf (const std::wstring& path)
{
    const auto start = path.find (L'#');
    if (start == std::wstring::npos)
        return path;
    return path.substr (start + 1, path.find (L'#', start + 1) - start - 1);
}

// Aparato físico: el modelo sin la interfaz ni la colección, que cambian entre sus funciones de panel y de ratón
std::wstring hardwareOf (const std::wstring& path)
{
    auto model = modelOf (path);
    for (auto& letter : model)
        letter = (wchar_t) std::towupper (letter);
    const auto cut = std::min (model.find (L"&MI_"), model.find (L"&COL"));
    return model.substr (0, cut);
}

std::wstring productName (const std::wstring& path)
{
    // Sin pedir acceso: Windows tiene el panel abierto en exclusiva, y así aún deja preguntar por su nombre
    constexpr DWORD sharing = FILE_SHARE_READ | FILE_SHARE_WRITE;
    const auto file = CreateFileW (path.c_str(), 0, sharing, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return {};
    wchar_t text[127] {}; // el máximo de una cadena USB
    const auto isRead = HidD_GetProductString (file, text, sizeof (text) - sizeof (wchar_t));
    CloseHandle (file);
    return isRead ? std::wstring (text) : std::wstring();
}

bool isTouchpad (HANDLE device)
{
    RID_DEVICE_INFO info {};
    info.cbSize = sizeof (info);
    UINT size = sizeof (info);
    if (GetRawInputDeviceInfoW (device, RIDI_DEVICEINFO, &info, &size) == (UINT) -1)
        return false;
    return info.dwType == RIM_TYPEHID && info.hid.usUsagePage == digitizerPage && info.hid.usUsage == touchpadUsage;
}

std::vector<RAWINPUTDEVICELIST> listDevices()
{
    UINT count = 0;
    GetRawInputDeviceList (nullptr, &count, sizeof (RAWINPUTDEVICELIST));
    std::vector<RAWINPUTDEVICELIST> devices (count);
    const auto numRead = count > 0 ? GetRawInputDeviceList (devices.data(), &count, sizeof (RAWINPUTDEVICELIST)) : 0;
    devices.resize (numRead == (UINT) -1 ? 0 : numRead);
    return devices;
}

//==============================================================================
// Cómo se leen los informes de un panel, según su descriptor HID
class ReportParser
{
public:
    explicit ReportParser (HANDLE device)
    {
        UINT size = 0;
        GetRawInputDeviceInfoW (device, RIDI_PREPARSEDDATA, nullptr, &size);
        descriptor.resize (size);
        if (size == 0 || GetRawInputDeviceInfoW (device, RIDI_PREPARSEDDATA, descriptor.data(), &size) == (UINT) -1)
            return;
        findFingers();
    }

    // Llama a deliver con cada dedo del informe
    template <typename Deliver>
    void read (char* report, ULONG length, const Deliver& deliver)
    {
        const auto numFingers = fingersIn (report, length);
        for (size_t index = 0; index < numFingers; ++index)
        {
            const auto& finger = fingers[index];
            Touch touch;
            touch.finger = (int) valueOf (digitizerPage, contactIdUsage, finger.collection, report, length);
            touch.isDown = isTouching (finger.collection, report, length);
            touch.x = finger.x.normalise (valueOf (genericPage, xUsage, finger.collection, report, length));
            touch.y = finger.y.normalise (valueOf (genericPage, yUsage, finger.collection, report, length));
            deliver (touch);
        }
    }

private:
    struct Axis
    {
        LONG lowest = 0, highest = 0;
        bool isValid() const { return highest > lowest; }
        float normalise (ULONG value) const
        {
            const auto position = ((float) value - (float) lowest) / (float) (highest - lowest);
            return std::clamp (position, 0.0f, 1.0f);
        }
    };
    struct Finger
    {
        USHORT collection = 0; // la colección del descriptor con los datos de un dedo
        Axis x, y;
    };

    PHIDP_PREPARSED_DATA preparsed() { return reinterpret_cast<PHIDP_PREPARSED_DATA> (descriptor.data()); }

    void findFingers()
    {
        HIDP_CAPS capabilities {};
        if (HidP_GetCaps (preparsed(), &capabilities) != HIDP_STATUS_SUCCESS)
            return;
        auto count = capabilities.NumberInputValueCaps;
        std::vector<HIDP_VALUE_CAPS> values (count);
        if (count == 0 || HidP_GetValueCaps (HidP_Input, values.data(), &count, preparsed()) != HIDP_STATUS_SUCCESS)
            return;

        std::map<USHORT, Finger> byCollection; // en el orden del descriptor
        for (USHORT index = 0; index < count; ++index)
        {
            const auto& value = values[index];
            if (value.UsagePage != genericPage)
                continue;
            const auto usage = value.IsRange ? value.Range.UsageMin : value.NotRange.Usage;
            auto& finger = byCollection[value.LinkCollection];
            finger.collection = value.LinkCollection;
            if (usage == xUsage)
                finger.x = { value.LogicalMin, value.LogicalMax };
            else if (usage == yUsage)
                finger.y = { value.LogicalMin, value.LogicalMax };
        }
        for (const auto& [collection, finger] : byCollection)
            if (finger.x.isValid() && finger.y.isValid())
                fingers.push_back (finger);
    }

    // Un barrido con más dedos de los que caben en un informe se reparte en varios: el primero dice cuántos son y los
    // demás llevan un cero. Los huecos que sobran no son dedos. Si solo cabe uno, cada informe trae siempre el suyo
    size_t fingersIn (char* report, ULONG length)
    {
        if (fingers.size() <= 1)
            return fingers.size();
        if (const auto announced = valueOf (digitizerPage, contactCountUsage, 0, report, length); announced > 0)
            fingersLeft = announced;
        const auto count = std::min (fingersLeft, fingers.size());
        fingersLeft -= count;
        return count;
    }

    ULONG valueOf (USAGE page, USAGE usage, USHORT collection, char* report, ULONG length)
    {
        ULONG value = 0;
        HidP_GetUsageValue (HidP_Input, page, collection, usage, &value, preparsed(), report, length);
        return value;
    }

    bool isTouching (USHORT collection, char* report, ULONG length)
    {
        USAGE pressed[16] {};
        ULONG count = (ULONG) std::size (pressed);
        const auto status = HidP_GetUsages (HidP_Input, digitizerPage, collection, pressed, &count, preparsed(),
                                            report, length);
        return status == HIDP_STATUS_SUCCESS && std::find (pressed, pressed + count, tipUsage) != pressed + count;
    }

    std::vector<char> descriptor;
    std::vector<Finger> fingers;
    size_t fingersLeft = 0; // del barrido en curso
};
} // namespace

//==============================================================================
bool isSupported() { return true; }

std::vector<Device> connectedDevices()
{
    std::vector<Device> found;
    for (const auto& item : listDevices())
    {
        if (! isTouchpad (item.hDevice))
            continue;
        const auto path = pathOf (item.hDevice);
        const auto id = narrow (modelOf (path));
        const auto isListed = std::any_of (found.begin(), found.end(), [&id] (const Device& other)
        {
            return other.id == id;
        });
        if (isListed)
            continue;
        const auto product = narrow (productName (path));
        found.push_back ({ id, product.empty() ? "Touchpad " + narrow (hardwareOf (path)) : product });
    }
    return found;
}

bool movesPointer()
{
    DWORD staysOn = 1, size = sizeof (staysOn); // sin el valor en el registro, Windows lo deja activado
    constexpr auto* key = L"Software\\Microsoft\\Windows\\CurrentVersion\\PrecisionTouchPad";
    RegGetValueW (HKEY_CURRENT_USER, key, L"LeaveOnWithMouse", RRF_RT_REG_DWORD, nullptr, &staysOn, &size);
    if (staysOn != 0)
        return true;

    // El panel también aparece como ratón: hace falta otro aparato
    const auto devices = listDevices();
    std::vector<std::wstring> touchpads;
    for (const auto& item : devices)
        if (isTouchpad (item.hDevice))
            touchpads.push_back (hardwareOf (pathOf (item.hDevice)));
    return std::none_of (devices.begin(), devices.end(), [&touchpads] (const RAWINPUTDEVICELIST& item)
    {
        if (item.dwType != RIM_TYPEMOUSE)
            return false;
        const auto hardware = hardwareOf (pathOf (item.hDevice));
        return std::find (touchpads.begin(), touchpads.end(), hardware) == touchpads.end();
    });
}

void openSystemSettings()
{
    ShellExecuteW (nullptr, L"open", L"ms-settings:devices-touchpad", nullptr, nullptr, SW_SHOWNORMAL);
}

//==============================================================================
// Un hilo con una ventana invisible, que es a quien Windows manda los informes
class Reader::Implementation
{
public:
    Implementation()
    {
        std::promise<HWND> ready;
        auto created = ready.get_future();
        thread = std::thread ([this, &ready] { run (ready); });
        window = created.get();
    }

    ~Implementation()
    {
        if (window != nullptr)
            PostMessageW (window, WM_CLOSE, 0, 0);
        thread.join();
    }

    void add (Listener& listener, const std::string& deviceId)
    {
        const std::lock_guard<std::mutex> guard (listenersLock);
        listeners[&listener] = deviceId;
    }

    void remove (Listener& listener)
    {
        const std::lock_guard<std::mutex> guard (listenersLock);
        listeners.erase (&listener);
    }

private:
    struct Source
    {
        std::string id;
        ReportParser parser;
    };

    // El módulo que contiene este código (el plugin, no el DAW), dueño de la clase de ventana
    static HINSTANCE thisModule()
    {
        HMODULE module = nullptr;
        GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR> (&windowProcedure), &module);
        return module;
    }

    void run (std::promise<HWND>& ready)
    {
        const auto module = thisModule();
        WNDCLASSW windowClass {};
        windowClass.lpfnWndProc = &windowProcedure;
        windowClass.hInstance = module;
        windowClass.lpszClassName = windowClassName;
        RegisterClassW (&windowClass);

        const auto created = CreateWindowExW (0, windowClassName, nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE,
                                              nullptr, module, nullptr);
        if (created != nullptr)
        {
            SetWindowLongPtrW (created, GWLP_USERDATA, reinterpret_cast<LONG_PTR> (this));
            // INPUTSINK: también sin el foco. Si toca o no con otro programa delante, lo decide quien escucha
            const RAWINPUTDEVICE request { digitizerPage, touchpadUsage, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, created };
            RegisterRawInputDevices (&request, 1, sizeof (request));
        }
        ready.set_value (created);
        if (created != nullptr)
            dispatchMessages();
        UnregisterClassW (windowClassName, module);
    }

    static void dispatchMessages()
    {
        MSG message {};
        while (GetMessageW (&message, nullptr, 0, 0) > 0)
            DispatchMessageW (&message);
    }

    static LRESULT CALLBACK windowProcedure (HWND target, UINT message, WPARAM first, LPARAM second)
    {
        auto* reader = reinterpret_cast<Implementation*> (GetWindowLongPtrW (target, GWLP_USERDATA));
        if (reader != nullptr && message == WM_INPUT)
            reader->readInput (reinterpret_cast<HRAWINPUT> (second));
        else if (reader != nullptr && message == WM_INPUT_DEVICE_CHANGE && first == GIDC_REMOVAL)
            reader->forget (reinterpret_cast<HANDLE> (second));
        else if (message == WM_DESTROY)
            stopReading();
        return DefWindowProcW (target, message, first, second); // con WM_CLOSE, destruye la ventana
    }

    static void stopReading()
    {
        const RAWINPUTDEVICE request { digitizerPage, touchpadUsage, RIDEV_REMOVE, nullptr };
        RegisterRawInputDevices (&request, 1, sizeof (request));
        PostQuitMessage (0);
    }

    void readInput (HRAWINPUT handle)
    {
        UINT size = 0;
        GetRawInputData (handle, RID_INPUT, nullptr, &size, sizeof (RAWINPUTHEADER));
        inputData.resize (size);
        if (size == 0 || GetRawInputData (handle, RID_INPUT, inputData.data(), &size, sizeof (RAWINPUTHEADER)) != size)
            return;
        auto& input = *reinterpret_cast<RAWINPUT*> (inputData.data());
        if (input.header.dwType != RIM_TYPEHID)
            return;

        auto& source = sourceOf (input.header.hDevice);
        const auto length = input.data.hid.dwSizeHid;
        for (DWORD index = 0; index < input.data.hid.dwCount; ++index)
        {
            auto* report = reinterpret_cast<char*> (input.data.hid.bRawData) + index * length;
            source.parser.read (report, length, [this, &source] (const Touch& touch) { deliver (source.id, touch); });
        }
    }

    Source& sourceOf (HANDLE device)
    {
        const auto known = sources.find (device);
        if (known != sources.end())
            return known->second;
        Source added { narrow (modelOf (pathOf (device))), ReportParser (device) };
        return sources.emplace (device, std::move (added)).first->second;
    }

    void deliver (const std::string& deviceId, const Touch& touch)
    {
        const std::lock_guard<std::mutex> guard (listenersLock);
        for (const auto& [listener, wanted] : listeners)
            if (wanted == deviceId)
                listener->touchChanged (touch);
    }

    void forget (HANDLE device)
    {
        const auto known = sources.find (device);
        if (known == sources.end())
            return;
        const auto lostId = known->second.id;
        sources.erase (known);
        const std::lock_guard<std::mutex> guard (listenersLock);
        for (const auto& [listener, wanted] : listeners)
            if (wanted == lostId)
                listener->touchesLost();
    }

    std::mutex listenersLock;
    std::map<Listener*, std::string> listeners; // cada uno, con el panel que escucha
    std::map<HANDLE, Source> sources;           // solo las usa el hilo del lector, como inputData
    std::vector<char> inputData;
    HWND window = nullptr;
    std::thread thread;
};

std::shared_ptr<Reader> Reader::shared()
{
    static std::mutex lock;
    static std::weak_ptr<Reader> current;
    const std::lock_guard<std::mutex> guard (lock);
    auto reader = current.lock();
    if (reader == nullptr)
    {
        reader.reset (new Reader());
        current = reader;
    }
    return reader;
}

Reader::Reader() : implementation (std::make_unique<Implementation>()) {}
Reader::~Reader() = default;
void Reader::add (Listener& listener, const std::string& deviceId) { implementation->add (listener, deviceId); }
void Reader::remove (Listener& listener) { implementation->remove (listener); }

#else
// Linux y macOS: sin lector todavía (User/UI/Touchpad/RESEARCH-macos-linux.md)
bool isSupported() { return false; }
std::vector<Device> connectedDevices() { return {}; }
bool movesPointer() { return false; }
void openSystemSettings() {}

class Reader::Implementation {};
std::shared_ptr<Reader> Reader::shared() { return std::shared_ptr<Reader> (new Reader()); }
Reader::Reader() = default;
Reader::~Reader() = default;
void Reader::add (Listener&, const std::string&) {}
void Reader::remove (Listener&) {}
#endif
} // namespace Touchpad

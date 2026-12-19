// 00a22660 / 00a22bf0: own the DirectInput devices for Main's lifetime.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include "fnv_native_devices.h"

#include "fnv_native_controls.h"
#include "fnv_setting_globals.h"
#include "fnv_startup_state.h"

extern char DAT_01202fa0[260]; // Initialized by PrepareProfilePaths.

#include "fnv_native_bindings.inl"

namespace FnvInput {

namespace {
struct DeviceMask {
    unsigned axes = 0;
    unsigned buttons = 0;
};
struct RumbleEvent {
    unsigned start = 0, pattern = 2, duration = 0, end = 0, repeat = 0;
    unsigned short levels[4]{};
    unsigned period = 0;
    unsigned short strength[2]{};
};
struct Rumble {
    unsigned index = 0;
    RumbleEvent* events[2]{};
    unsigned channel[2][5]{};
    unsigned reserved = 0;
    DWORD ticks = GetTickCount();
};

// 00a24a30: axes and button presence masks, not counts.
BOOL CALLBACK IdentifyObject(const DIDEVICEOBJECTINSTANCEA* object, void* context) {
    auto& mask = *static_cast<DeviceMask*>(context);
    const GUID* axes[] = {&GUID_XAxis, &GUID_YAxis, &GUID_ZAxis, &GUID_RxAxis, &GUID_RyAxis, &GUID_RzAxis};
    for (unsigned bit = 0; bit < 6; ++bit)
        if (object->guidType == *axes[bit])
            mask.axes |= 1u << bit;
    const unsigned button = DIDFT_GETINSTANCE(object->dwType);
    if ((object->dwType & DIDFT_BUTTON) && button < 32)
        mask.buttons |= 1u << button;
    return DIENUM_CONTINUE;
}

using Detail::ReleaseDevice;
}

class Controls {
public:
    bool controllerDisabled = false;
    unsigned flags = 0;
    IDirectInput8A* input = nullptr;
    IDirectInputDevice8A* devices[8]{};
    IDirectInputDevice8A* keyboard = nullptr;
    IDirectInputDevice8A* mouse = nullptr;
    DIJOYSTATE joystick[8][2]{};
    DIDEVICEINSTANCEA instances[8]{};
    DIDEVCAPS capabilities[8]{};
    DeviceMask masks[8]{};
    unsigned count = 0;
    unsigned char keyboardState[2][256]{};
    DIDEVCAPS mouseCaps{};
    DIMOUSESTATE2 mouseState[2]{};
    int swapped = 0;
    unsigned char sensitivity = 6;
    unsigned doubleClick = 0;
    unsigned char clicks[8]{};
    unsigned char clickState[32]{};
    Rumble* rumble = nullptr;
    RumbleEvent* initial = nullptr;
    bool rumbleEnabled = true;
    unsigned char reserved2[7]{};
    unsigned char mode = 0;
    unsigned char previousMode = 0;
    unsigned short status = 0;
    Bindings bindings;

    Controls(void* instance, HWND window, bool useJoystick, bool backgroundKeyboard, bool backgroundMouse);
    Controls(const Controls&) = delete;
    Controls& operator=(const Controls&) = delete;
    ~Controls();
    struct Enumeration { Controls& owner; HWND window; };
    static BOOL CALLBACK AddJoystick(const DIDEVICEINSTANCEA*, void*);
};

static_assert(sizeof(RumbleEvent) == 0x24, "rumble request");
static_assert(sizeof(DIJOYSTATE) == 80 && sizeof(DIMOUSESTATE2) == 20, "PC device packet sizes");
static_assert(offsetof(Controls, bindings) == (sizeof(void*) == 4 ? 0x1b94 : 0x1bcc), "key bindings");
static_assert(sizeof(Controls) == (sizeof(void*) == 4 ? 0x1c04 : 0x1c40), "controls storage");

// 00a24830, 00a236f0, 00a23740. Configure at most eight physical controllers.
BOOL CALLBACK Controls::AddJoystick(const DIDEVICEINSTANCEA* instance, void* context) {
    const auto& enumeration = *static_cast<Enumeration*>(context);
    auto& owner = enumeration.owner;
    const auto type = GET_DIDEVICE_TYPE(instance->dwDevType);
    if (type != DI8DEVTYPE_JOYSTICK && type != DI8DEVTYPE_GAMEPAD)
        return DIENUM_CONTINUE;
    if (owner.count >= 8)
        return DIENUM_STOP;
    IDirectInputDevice8A* device = nullptr;
    if (FAILED(owner.input->CreateDevice(instance->guidInstance, &device, nullptr)))
        return DIENUM_CONTINUE;
    if (FAILED(device->SetCooperativeLevel(enumeration.window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND)) ||
        FAILED(device->SetDataFormat(&c_dfDIJoystick))) {
        ReleaseDevice(device);
        return DIENUM_CONTINUE;
    }
    unsigned index = owner.count++;
    owner.devices[index] = device;
    owner.instances[index] = *instance;
    owner.capabilities[index].dwSize = sizeof(DIDEVCAPS);
    device->GetCapabilities(&owner.capabilities[index]);
    device->EnumObjects(IdentifyObject, &owner.masks[index], DIDFT_ALL);
    DIPROPRANGE range{{sizeof(DIPROPRANGE), sizeof(DIPROPHEADER), 0, DIPH_DEVICE}, -100, 100};
    device->SetProperty(DIPROP_RANGE, &range.diph);
    DIPROPDWORD zone{{sizeof(DIPROPDWORD), sizeof(DIPROPHEADER), 0, DIPH_DEVICE}, 1000};
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    return owner.count < 8 ? DIENUM_CONTINUE : DIENUM_STOP;
}

Controls::Controls(void* instance, HWND window, bool useJoystick, bool backgroundKeyboard, bool backgroundMouse) {
    // Complete fallible allocations before acquiring any COM resources.
    auto channels = std::make_unique<Rumble>();
    auto idle = std::make_unique<RumbleEvent>();
    // These are queries only; the original temporarily swapped system mouse buttons.
    swapped = GetSystemMetrics(SM_SWAPBUTTON);
    int speed;
    if (SystemParametersInfoA(SPI_GETMOUSESPEED, 0, &speed, 0))
        sensitivity = static_cast<unsigned char>(speed);
    doubleClick = GetDoubleClickTime();
    mouseCaps.dwSize = sizeof(mouseCaps);
    if (SUCCEEDED(DirectInput8Create(static_cast<HINSTANCE>(instance), DIRECTINPUT_VERSION,
                                    IID_IDirectInput8A, reinterpret_cast<void**>(&input), nullptr))) {
        if (useJoystick) {
            Enumeration enumeration{*this, window};
            input->EnumDevices(DI8DEVCLASS_GAMECTRL, AddJoystick, &enumeration, DIEDFL_ATTACHEDONLY);
            if (count)
                flags |= 1;
        }
        if (SUCCEEDED(input->CreateDevice(GUID_SysKeyboard, &keyboard, nullptr))) {
            keyboard->SetCooperativeLevel(window, DISCL_NOWINKEY | DISCL_FOREGROUND |
                                                  (backgroundKeyboard ? DISCL_NONEXCLUSIVE : DISCL_EXCLUSIVE));
            if (SUCCEEDED(keyboard->SetDataFormat(&c_dfDIKeyboard))) {
                flags |= 4;
                DIPROPDWORD size{{sizeof(DIPROPDWORD), sizeof(DIPROPHEADER), 0, DIPH_DEVICE}, 32};
                keyboard->SetProperty(DIPROP_BUFFERSIZE, &size.diph);
            } else
                ReleaseDevice(keyboard);
        }
        Detail::ReplaceMouse(*this, window, backgroundMouse);
    }
    bindings.Defaults(4, count != 0);
    // Both idle channels begin on the same event (00a262d0, 00a26310).
    rumble = channels.release();
    initial = idle.release();
    rumble->events[0] = rumble->events[1] = initial;
}

Controls::~Controls() {
    for (auto*& device : devices)
        ReleaseDevice(device);
    ReleaseDevice(keyboard);
    ReleaseDevice(mouse);
    if (input)
        input->Release();
    delete initial;
    delete rumble;
}

namespace {
Controls* controls;
Detail::Gamepad gamepad;
// The interface snapshots the physical connection independently from the
// game's input frames. Reading it must not consume a gameplay button edge.
Detail::Gamepad uiPad;
// Dialogs on worker threads can change the mouse while Main polls input.
std::mutex deviceLock;

bool PreferencesPath(char (&path)[260]) {
    const auto length = strnlen_s(DAT_01202fa0, sizeof(DAT_01202fa0));
    if (!length || length > sizeof(path) - sizeof(FnvStartup::PrefsIniName))
        return false;
    return strcpy_s(path, DAT_01202fa0) == 0 &&
           strcat_s(path, FnvStartup::PrefsIniName) == 0;
}
}

Controls* Instance() noexcept {
    std::lock_guard guard(deviceLock);
    return controls;
}
bool MouseNonExclusive() {
    std::lock_guard guard(deviceLock);
    return controls && (controls->flags & 8u);
}
bool RecreateMouse(void* window, bool nonExclusive) {
    std::lock_guard guard(deviceLock);
    return controls && controls->mouse &&
           Detail::ReplaceMouse(*controls, static_cast<HWND>(window), nonExclusive);
}
void Poll() {
    std::lock_guard guard(deviceLock);
    if (controls)
        Detail::Poll(*controls, gamepad, XInputGetState);
}
void ClearActions() {
    std::lock_guard guard(deviceLock);
    if (controls)
        Detail::ClearActions(*controls, gamepad);
}
void ResetOnActivation() {
    std::lock_guard guard(deviceLock);
    if (controls)
        Detail::ResetOnActivation(*controls, gamepad, XInputGetState);
}
bool Key(int key, int query) {
    std::lock_guard guard(deviceLock);
    return controls && Detail::Key(*controls, key, query);
}
bool Mouse(int button, int query) {
    std::lock_guard guard(deviceLock);
    return controls && Detail::Mouse(*controls, button, query);
}
int Action(int action, int query) {
    std::lock_guard guard(deviceLock);
    return controls ? Detail::Action(*controls, gamepad, action, query) : 0;
}
bool Bind(unsigned action, unsigned device, unsigned char key) {
    std::lock_guard guard(deviceLock);
    return controls && controls->bindings.Bind(action, device, key);
}
unsigned char Binding(unsigned action, unsigned device) {
    std::lock_guard guard(deviceLock);
    if (!controls || action >= Bindings::Count || device >= 4)
        return 0xff;
    return controls->bindings.keys[device * Bindings::Count + action];
}
void Unbind(unsigned action, unsigned device) {
    std::lock_guard guard(deviceLock);
    if (controls && action < Bindings::Count && device < 4)
        controls->bindings.keys[device * Bindings::Count + action] = 0xff;
}
void ResetBindings(int device) {
    std::lock_guard guard(deviceLock);
    if (controls)
        controls->bindings.Defaults(device, controls->count != 0);
}
void EnableRumble(bool enabled) {
    std::lock_guard guard(deviceLock);
    if (controls)
        controls->rumbleEnabled = enabled;
}
void DisableController(bool disabled) {
    std::lock_guard guard(deviceLock);
    *g_011d8c4c.Bool() = disabled;
    if (controls)
        controls->controllerDisabled = disabled;
}
bool RefreshControllerConnection() {
    std::lock_guard guard(deviceLock);
    return uiPad.Read(XInputGetState, false);
}
bool ControllerDisabled() { return g_011d8c4c.GetBoolValue(); }
bool ControllerAvailable() {
    std::lock_guard guard(deviceLock);
    return uiPad.active && !ControllerDisabled();
}
bool RumblePreference() { return g_011e0850.GetBoolValue(); }
void SetRumblePreference(bool enabled) {
    *g_011e0850.Bool() = enabled;
    EnableRumble(enabled);
}
int DeviceCount(int device) {
    std::lock_guard guard(deviceLock);
    if (controls) {
        switch (device) {
        case 0: return controls->keyboard != nullptr;
        case 1: return controls->mouse != nullptr;
        case 2: return static_cast<int>(controls->count);
        }
    }
    return 0;
}
int MouseButtonCount() {
    std::lock_guard guard(deviceLock);
    return controls && controls->mouse ? static_cast<int>((std::min)(controls->mouseCaps.dwButtons, 8ul)) : 0;
}
int JoystickButtonCount(unsigned index) {
    std::lock_guard guard(deviceLock);
    if (!controls || index >= controls->count)
        return 0;
    return static_cast<int>((std::min)(controls->capabilities[index].dwButtons, 32ul));
}
int JoystickHatCount(unsigned index) {
    std::lock_guard guard(deviceLock);
    if (!controls || index >= controls->count)
        return 0;
    return static_cast<int>((std::min)(controls->capabilities[index].dwPOVs, 4ul));
}
bool JoystickButton(unsigned index, unsigned key, int query) {
    std::lock_guard guard(deviceLock);
    if (!controls || index >= controls->count || key >= 32)
        return false;
    const auto& frames = controls->joystick[index];
    return Detail::Button(frames[0].rgbButtons[key] & 0x80, frames[1].rgbButtons[key] & 0x80, query);
}
int JoystickHat(unsigned index, unsigned hat) {
    std::lock_guard guard(deviceLock);
    if (!controls || index >= controls->count || hat >= 4)
        return -1;
    const auto angle = controls->joystick[index][0].rgdwPOV[hat];
    return angle >= 36000 ? -1 : 32 + static_cast<int>(angle / 4500);
}
int ControllerAxis(int axis) {
    std::lock_guard guard(deviceLock);
    if (gamepad.active) {
        const auto& state = gamepad.current.Gamepad;
        switch (axis) {
        case 7: return state.sThumbLX;
        case 8: return state.sThumbLY;
        case 9: return state.sThumbRX;
        case 10: return state.sThumbRY;
        }
    }
    return 0;
}
void Create(void* instance, void* window) {
    Destroy();
    std::lock_guard guard(deviceLock);
    controls = new Controls(instance, static_cast<HWND>(window), *g_011f35d0.Bool(),
                            *g_011f35dc.Bool(), *g_011f35e8.Bool());
    controls->controllerDisabled = ControllerDisabled();
    controls->rumbleEnabled = RumblePreference();
}
void Load() {
    std::lock_guard guard(deviceLock);
    char path[260];
    if (controls && PreferencesPath(path))
        controls->bindings.Load(path);
}
void Save() {
    std::lock_guard guard(deviceLock);
    char path[260];
    if (controls && PreferencesPath(path))
        controls->bindings.Save(path);
}
void Destroy() noexcept {
    std::lock_guard guard(deviceLock);
    gamepad = {};
    uiPad = {};
    delete controls;
    controls = nullptr;
}
}

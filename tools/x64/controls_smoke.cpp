// Exercise native device transitions without opening DirectInput or touching
// system input settings. Each fake supplies only the SDK calls under test.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <cassert>
#include <cstdio>
#include "fnv_native_devices.h"
#include "fnv_native_bindings.inl"
#include "fnv_native_option_list.h"

namespace {
using namespace FnvInput;
namespace D = FnvInput::Detail;

struct Device {
    HRESULT cooperative = S_OK, format = S_OK, capabilities = S_OK;
    HRESULT acquire = S_OK, read = S_OK;
    unsigned releases = 0, drops = 0, polls = 0, drains = 0;
    DWORD mode = 0, bytes = 0;
    const void* packet = nullptr;

    HRESULT SetCooperativeLevel(HWND window, DWORD flags) {
        assert(window);
        mode = flags;
        return cooperative;
    }
    HRESULT SetDataFormat(const DIDATAFORMAT* data) {
        assert(data == &c_dfDIMouse2);
        return format;
    }
    HRESULT GetCapabilities(DIDEVCAPS* caps) {
        assert(caps->dwSize == sizeof(*caps));
        caps->dwButtons = 5;
        return capabilities;
    }
    void Release() { ++releases; }
    void Unacquire() { ++drops; }
    HRESULT Acquire() { return acquire; }
    void Poll() { ++polls; }
    HRESULT GetDeviceState(DWORD size, void* dst) {
        assert(bytes == size);
        std::memcpy(dst, packet, bytes);
        return read;
    }
    void GetDeviceData(DWORD size, DIDEVICEOBJECTDATA* dst, DWORD* count, DWORD flags) {
        assert(size == sizeof(DIDEVICEOBJECTDATA) && !dst && *count == INFINITE && !flags);
        ++drains;
    }
};
struct Driver {
    Device* next = nullptr;
    HRESULT CreateDevice(REFGUID guid, Device** dst, void* outer) {
        assert(guid == GUID_SysMouse && !outer);
        *dst = next;
        return next ? S_OK : E_FAIL;
    }
};

struct Owner {
    Driver* input = nullptr;
    Device* mouse = nullptr;
    Device* keyboard = nullptr;
    Device* devices[2]{};
    unsigned flags = 0, count = 0;
    DIDEVCAPS mouseCaps{};
    DIMOUSESTATE2 mouseState[2]{};
    unsigned char keyboardState[2][256]{};
    unsigned char clicks[8]{};
    DIJOYSTATE joystick[2][2]{};
    bool controllerDisabled = false;
    bool swapped = false;
    unsigned short status = 0;
    Bindings bindings;
};

void MouseReplacement() {
    Owner owner;
    Driver driver;
    Device original, shared, exclusive;
    HWND window = reinterpret_cast<HWND>(&driver);
    owner.input = &driver;
    owner.flags = 5;
    assert(!D::ReplaceMouse(owner, window, false) && !owner.mouse && owner.flags == 5);
    driver.next = &original;
    assert(!D::ReplaceMouse(owner, nullptr, false));
    assert(D::ReplaceMouse(owner, window, false));
    assert(original.mode == (DISCL_FOREGROUND | DISCL_EXCLUSIVE) && owner.flags == 7);
    owner.mouseCaps.dwButtons = 3;
    for (int stage = 0; stage < 4; ++stage) {
        Device failed;
        driver.next = stage ? &failed : nullptr;
        if (stage == 1) failed.cooperative = E_FAIL;
        if (stage == 2) failed.format = E_FAIL;
        if (stage == 3) failed.capabilities = E_FAIL;
        assert(!D::ReplaceMouse(owner, window, true));
        assert(owner.mouse == &original && owner.flags == 7 && owner.mouseCaps.dwButtons == 3);
        assert(!original.drops && !original.releases && failed.releases == unsigned(stage != 0));
    }
    driver.next = &shared;
    assert(D::ReplaceMouse(owner, window, true));
    assert(original.drops == 1 && original.releases == 1 && owner.mouseCaps.dwButtons == 5);
    assert(shared.mode == (DISCL_FOREGROUND | DISCL_NONEXCLUSIVE) && owner.flags == 15);
    driver.next = &exclusive;
    assert(D::ReplaceMouse(owner, window, false) && owner.flags == 7);
    assert(shared.drops == 1 && shared.releases == 1);
    D::ReleaseDevice(owner.mouse);
    D::ReleaseDevice(owner.mouse);
    assert(!owner.mouse && exclusive.drops == 1 && exclusive.releases == 1);
}

void FrameTransitions() {
    Owner owner;
    D::Gamepad pad;
    Device mouse, keyboard, first, second;
    unsigned char keys[256]{};
    DIMOUSESTATE2 pointer{};
    DIJOYSTATE sticks[2]{};
    owner.keyboard = &keyboard;
    keyboard.packet = keys;
    keyboard.bytes = sizeof(keys);
    owner.mouse = &mouse;
    mouse.packet = &pointer;
    mouse.bytes = sizeof(pointer);
    owner.devices[0] = &first;
    owner.devices[1] = &second;
    owner.count = 2;
    first.packet = &sticks[0];
    second.packet = &sticks[1];
    first.bytes = second.bytes = sizeof(DIJOYSTATE);
    owner.bindings.Defaults(4, true);
    auto disconnected = [](DWORD, XINPUT_STATE*) { return ERROR_DEVICE_NOT_CONNECTED; };
    keys[DIK_W] = keys[DIK_ESCAPE] = keys[DIK_SYSRQ] = keys[DIK_GRAVE] = 0x80;
    pointer.rgbButtons[0] = 0x80;
    pointer.lZ = 12;
    pointer.lX = 12345;
    sticks[0].lX = -2;
    sticks[1].lX = 9;
    second.acquire = S_FALSE;
    D::Poll(owner, pad, disconnected);
    assert(!pad.active && D::Action(owner, pad, 0, 1) && D::Action(owner, pad, 4, 1));
    for (int action = 28; action <= 30; ++action)
        assert(D::Action(owner, pad, action, 0));
    assert(D::Mouse(owner, 8, 1) && !D::Mouse(owner, 9, 1));
    owner.swapped = true;
    assert(!D::Mouse(owner, 0, 0) && D::Mouse(owner, 1, 1));
    owner.swapped = false;
    owner.clicks[0] = 1;
    assert(D::Mouse(owner, 0, 4));
    sticks[0].lX = 1;
    sticks[1].lX = -4;
    D::Poll(owner, pad, disconnected);
    assert(!D::Mouse(owner, 0, 4) && !D::Action(owner, pad, 0, 1) && D::Action(owner, pad, 0, 0));
    assert(owner.joystick[0][1].lX == -2 && owner.joystick[1][1].lX == 9);
    assert(owner.joystick[0][0].lX == 1 && owner.joystick[1][0].lX == -4);
    keyboard.acquire = E_FAIL;
    mouse.read = E_FAIL;
    D::Poll(owner, pad, disconnected);
    assert(keyboard.polls == 2 && D::Key(owner, DIK_W, 2) && D::Key(owner, DIK_W, 3));
    assert(D::Mouse(owner, 0, 2) && !D::Mouse(owner, 0, 0));
    keyboard.acquire = mouse.read = S_OK;
    owner.bindings.keys[Bindings::Count] = 8;
    sticks[0].rgbButtons[9] = 0x80;
    D::Poll(owner, pad, disconnected);
    D::ResetOnActivation(owner, pad, disconnected);
    assert(keyboard.drains == 1 && !D::Key(owner, DIK_W, 0) && D::Key(owner, DIK_ESCAPE, 0));
    assert(!D::Mouse(owner, 0, 0) && !D::Mouse(owner, 8, 1) && owner.mouseState[1].lX == 12345);
    assert(!owner.joystick[0][0].rgbButtons[9] && owner.joystick[0][1].rgbButtons[9]);
}

void MenuDefaults() {
    struct Option { virtual ~Option() = default; };
    struct Setting : Option {
        int iVal = 2, iDefaultVal = 5;
        void (*pfChangeFn)(Setting*) = nullptr;
        int stage = 0;
    };
    struct Item { int* pTile; Option* data; };
    struct Node {
        Item* m_item = nullptr;
        Node* m_pkNext = nullptr;
        ~Node() { delete m_pkNext; }
    } list;
    Option plain, absent;
    Setting changed, passive, same;
    same.iVal = same.iDefaultVal;
    changed.pfChangeFn = [](Setting* setting) {
        assert(setting->stage == 1 && setting->iVal == 5);
        setting->stage = 2;
    };
    int keys[] = {3, 2, 2, 4};
    Item items[] = {{keys, &plain}, {keys + 1, &changed}, {keys + 2, &passive}, {keys + 3, &same}};
    using Compare = int (*)(Item*, Item*);
    const Compare compare = [](Item* a, Item* b) { return *a->pTile - *b->pTile; };
    for (int i = 0; i < 3; ++i)
        FnvOptions::Insert(list, items + i, compare);
    FnvOptions::Insert(list, items + 3, Compare{});
    assert(FnvOptions::FindTile(list, &changed) == keys + 1);
    assert(!FnvOptions::FindTile(list, &absent));
    int index = 0, displayed = 0, dirty = 0;
    const int order[] = {2, 1, 0, 3};
    FnvOptions::ForEach(list, [&](int* tile, Option* option) {
        assert(index < 4 && tile == keys + order[index]);
        assert(option == items[order[index++]].data);
        FnvOptions::RestoreDefault<Setting>(option, [&](Setting* s) {
            assert(s->iVal == s->iDefaultVal && !s->stage);
            s->stage = 1;
            ++displayed;
        }, [&] {
            assert(changed.stage == 2);
            ++dirty;
        });
    });
    assert(index == 4 && displayed == 2 && dirty == 1);
    assert(changed.stage == 2 && passive.stage == 1 && !same.stage);
}

void ActionRouting() {
    Owner owner;
    D::Gamepad pad;
    owner.bindings.Defaults(4, false);
    assert(!owner.bindings.Bind(28, 0, DIK_W) && !owner.bindings.Bind(0, 4, DIK_W));
    assert(!owner.bindings.Bind(0, 0, DIK_ESCAPE) && !owner.bindings.Bind(0, 3, 6));
    assert(owner.bindings.Bind(0, 0, DIK_S));
    assert(owner.bindings.keys[0] == DIK_S && owner.bindings.keys[1] == DIK_W);
    assert(owner.bindings.Bind(0, 1, 3));
    owner.bindings.Defaults(0, false);
    assert(owner.bindings.keys[0] == DIK_W && owner.bindings.keys[Bindings::Count] == 3);
    assert(owner.bindings.Bind(0, 0, DIK_S));
    owner.keyboardState[0][DIK_S] = 0x80;
    owner.mouseState[0].rgbButtons[3] = 0x80;
    assert(D::Action(owner, pad, 0, 1) == 2);
    assert(!D::Action(owner, pad, -1, 0) && !D::Action(owner, pad, 31, 0));
    assert(!D::Mouse(owner, 255, 0) && !D::Key(owner, 256, 0));
    owner.status = 9;
    owner.keyboardState[0][DIK_TAB] = 0x80;
    assert(!D::Action(owner, pad, 14, 1) && owner.status == 9);
    owner.keyboardState[1][DIK_TAB] = 0x80;
    owner.keyboardState[0][DIK_TAB] = 0;
    assert(!D::Action(owner, pad, 14, 2) && owner.status == 1);

    auto connected = [](DWORD player, XINPUT_STATE* packet) {
        assert(player == 0);
        packet->Gamepad.wButtons = XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_DPAD_RIGHT;
        packet->Gamepad.bLeftTrigger = 9;
        packet->Gamepad.sThumbLX = -8000;
        return ERROR_SUCCESS;
    };
    D::Poll(owner, pad, connected);
    assert(pad.active && D::Action(owner, pad, 28, 0) && D::Action(owner, pad, 2, 0));
    D::Gamepad ui;
    assert(ui.Read(connected, true) && !ui.active);
    assert(ui.Read(connected, false) && ui.active);
    assert(!ui.Read([](DWORD, XINPUT_STATE*) { return ERROR_DEVICE_NOT_CONNECTED; }, false));
    assert(!ui.active && ui.current.Gamepad.wButtons == 0 && ui.previous.Gamepad.wButtons != 0);
    assert(D::Action(owner, pad, 28, 0)); // UI polling did not consume Start.
    assert(D::Controller(pad, 4, 1) && !D::Controller(pad, 5, 1));
    assert(D::Controller(pad, 16, 1) && D::Controller(pad, 16, 3));
    pad.current.Gamepad.bLeftTrigger = 4;
    D::Poll(owner, pad, connected);
    assert(!D::Controller(pad, 16, 1) && D::Controller(pad, 16, 3));
    assert(!D::Action(owner, pad, 28, 1));
    D::ClearActions(owner, pad);
    assert(D::Controller(pad, 16, 2) && D::Controller(pad, 4, 2));
    owner.controllerDisabled = true;
    D::Poll(owner, pad, connected);
    assert(!pad.active && !D::Controller(pad, 4, 0));
}
}

int main() {
    MouseReplacement();
    FrameTransitions();
    ActionRouting();
    MenuDefaults();
    std::puts("mouse replacement + rollback, frame pairs, activation, controller, bindings, menu defaults: OK");
}

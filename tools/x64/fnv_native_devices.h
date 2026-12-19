#pragma once

// SDK device operations used by both Windows builds. The templates also let
// tests drive the real transitions without taking focus or acquiring hardware.
#include <dinput.h>
#include <xinput.h>
#include <cstring>
#include "fnv_native_controls.h"

namespace FnvInput::Detail {

template<class Device>
void ReleaseDevice(Device*& device) {
    if (device) {
        device->Unacquire();
        device->Release();
        device = nullptr;
    }
}

// 00a23c00. Keep the old reference and mode through fallible setup. The
// original freed the previous device even when CreateDevice failed.
template<class Owner>
bool ReplaceMouse(Owner& owner, HWND window, bool nonExclusive) {
    if (!window || !owner.input)
        return false;
    decltype(owner.mouse) next = nullptr;
    if (FAILED(owner.input->CreateDevice(GUID_SysMouse, &next, nullptr)) || !next)
        return false;
    DIDEVCAPS caps{};
    caps.dwSize = sizeof(caps);
    const DWORD mode = DISCL_FOREGROUND | (nonExclusive ? DISCL_NONEXCLUSIVE : DISCL_EXCLUSIVE);
    if (FAILED(next->SetCooperativeLevel(window, mode)) ||
        FAILED(next->SetDataFormat(&c_dfDIMouse2)) || FAILED(next->GetCapabilities(&caps))) {
        next->Release();
        return false;
    }
    ReleaseDevice(owner.mouse);
    owner.mouse = next;
    owner.mouseCaps = caps;
    owner.flags = (owner.flags & ~8u) | 2u | (nonExclusive ? 8u : 0u);
    return true;
}

struct Gamepad {
    XINPUT_STATE current{};
    XINPUT_STATE previous{};
    bool active = false;

    template<class GetState>
    bool Read(GetState readPad, bool disabled) {
        previous = current;
        const bool connected = readPad(0, &current) == ERROR_SUCCESS;
        if (!connected)
            current = {};
        active = connected && !disabled;
        return connected;
    }
};

template<class Device, class Packet>
void ReadDevice(Device* device, Packet (&frames)[2]) {
    std::memcpy(&frames[1], &frames[0], sizeof(Packet));
    if (device) {
        const HRESULT result = device->Acquire();
        if (result == DI_OK || result == S_FALSE) {
            device->Poll();
            if (SUCCEEDED(device->GetDeviceState(sizeof(Packet), &frames[0])))
                return;
        }
    }
    std::memset(&frames[0], 0, sizeof(Packet));
}

// 00a23010. Each physical joystick has its own pair of consecutive frames.
template<class Owner, class GetState>
void Poll(Owner& owner, Gamepad& pad, GetState readPad) {
    pad.Read(readPad, owner.controllerDisabled);
    for (unsigned i = 0; i < owner.count; ++i)
        ReadDevice(owner.devices[i], owner.joystick[i]);
    ReadDevice(owner.keyboard, owner.keyboardState);
    std::memset(owner.clicks, 0, sizeof(owner.clicks));
    ReadDevice(owner.mouse, owner.mouseState);
}

// 00a253d0 / 00a25410. Do not erase unmapped keys, the previous frame or
// the binding table. Wheel directions 8 and 9 are not rgbButtons indices.
template<class Owner>
void ClearActions(Owner& owner, Gamepad& pad) {
    for (unsigned i = 0; i < Bindings::Count; ++i) {
        const auto* key = owner.bindings.keys + i;
        if (key[0] != 0xff)
            owner.keyboardState[0][key[0]] = 0;
        const unsigned mouse = key[Bindings::Count];
        if (mouse < 8)
            owner.mouseState[0].rgbButtons[mouse] = 0;
        else if (mouse == 8 || mouse == 9)
            owner.mouseState[0].lZ = 0;
        const unsigned joystick = key[2 * Bindings::Count];
        if (joystick < 32)
            owner.joystick[0][0].rgbButtons[joystick] = 0;
        else if (joystick != 0xff)
            owner.joystick[0][0].rgdwPOV[0] = 0;
    }
    pad.current.Gamepad = {};
}

template<class Owner, class GetState>
void ResetOnActivation(Owner& owner, Gamepad& pad, GetState readPad) {
    if (owner.keyboard) {
        DWORD count = INFINITE;
        owner.keyboard->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), nullptr, &count, 0);
    }
    Poll(owner, pad, readPad);
    ClearActions(owner, pad);
}

// Queries 0..3 are held, pressed, released, changed. Treat a trigger
// pressure change as a change even when both samples are nonzero.
inline bool Button(unsigned current, unsigned previous, int query) {
    switch (query) {
    case 0: return current != 0;
    case 1: return current != 0 && !previous;
    case 2: return !current && previous != 0;
    case 3: return current != previous;
    default: return false;
    }
}

template<class Owner>
bool Key(const Owner& owner, int key, int query) {
    return key >= 0 && key < 256 &&
           Button(owner.keyboardState[0][key] & 0x80, owner.keyboardState[1][key] & 0x80, query);
}

template<class Owner>
bool Mouse(const Owner& owner, int button, int query) {
    const auto& now = owner.mouseState[0];
    if (button == 8 || button == 9)
        return button == 8 ? now.lZ > 0 : now.lZ < 0;
    if (button < 0 || button >= 8)
        return false;
    if (owner.swapped && button < 2)
        button ^= 1;
    if (query == 4)
        return owner.clicks[button] != 0;
    return Button(now.rgbButtons[button] & 0x80, owner.mouseState[1].rgbButtons[button] & 0x80, query);
}

// 00a23e10 / 00a24080. In the game's binding table right is 4 and
// left is 5; those are not the XInput bit indices.
inline bool Controller(const Gamepad& pad, int button, int query) {
    if (!pad.active)
        return false;
    const auto& a = pad.current.Gamepad;
    const auto& b = pad.previous.Gamepad;
    switch (button) {
    case 16: return Button(a.bLeftTrigger, b.bLeftTrigger, query);
    case 17: return Button(a.bRightTrigger, b.bRightTrigger, query);
    case 19: return a.sThumbLY > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    case 20: return a.sThumbLY < -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    case 22: return a.sThumbLX > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    case 23: return a.sThumbLX < -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    }
    constexpr WORD masks[] = {0, 1, 2, 0, 8, 4, 16, 32, 64, 128, 0x1000, 0x2000, 0x4000, 0x8000, 0x200, 0x100};
    if (button < 0 || button >= 16)
        return false;
    return Button(a.wButtons & masks[button], b.wButtons & masks[button], query);
}

// 00a24660. The final three actions are hard-wired edge queries, not
// entries past the end of the preference rows.
template<class Owner>
int Action(Owner& owner, const Gamepad& pad, int action, int query) {
    if (action < 0)
        return 0;
    if (action == 28)
        return pad.active ? Controller(pad, 6, 1) : Key(owner, DIK_ESCAPE, 1);
    if (action == 29 || action == 30)
        return !pad.active && Key(owner, action == 29 ? DIK_GRAVE : DIK_SYSRQ, 1);
    if (action >= static_cast<int>(Bindings::Count))
        return 0;
    const auto* key = owner.bindings.keys + action;
    int result;
    if (pad.active)
        result = Controller(pad, key[3 * Bindings::Count], query);
    else
        result = (key[0] != 0xff && Key(owner, key[0], query)) +
                 Mouse(owner, key[Bindings::Count], query);
    if (action == 14 && result && (owner.status & 8)) {
        if (query != 0 && query != 1)
            owner.status &= ~8;
        return 0;
    }
    return result;
}
}

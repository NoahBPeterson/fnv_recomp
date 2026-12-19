// 00a24b70 / 00a22ef0 / 00a22e10: the preference format has no native addresses.
#include "fnv_native_controls.h"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace FnvInput {
namespace {
// PC 011a7e60, in action order (not hotkey numeric order).
constexpr const char* Actions[] = {
    "Forward", "Back", "Slide Left", "Slide Right", "Use", "Activate", "Block", "Ready Item",
    "Crouch/Sneak", "Run", "Always Run", "Auto Move", "Jump", "Toggle POV", "Menu Mode", "Rest",
    "Vats", "Hotkey1", "Ammo Swap", "Hotkey3", "Hotkey4", "Hotkey5", "Hotkey6", "Hotkey7",
    "Hotkey8", "QuickSave", "QuickLoad", "Grab"
};
static_assert(sizeof(Actions) / sizeof(*Actions) == Bindings::Count, "INI keys");
// 00a24b70: keyboard, mouse, joystick, controller. ff means unbound.
constexpr unsigned char DefaultsByDevice[4][Bindings::Count] = {
    {0x11, 0x1f, 0x1e, 0x20, 0xff, 0x12, 0x38, 0x13, 0x1d, 0x2a, 0x3a, 0x10, 0x39, 0x21,
     0x0f, 0x14, 0x2f, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x3f, 0x43, 0x2c},
    {0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02,
     0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff},
    {0xff, 0xff, 0xff, 0xff, 0x09, 0x03, 0x08, 0x02, 0x00, 0xff, 0xff, 0xff, 0x01, 0x05,
     0x04, 0x0a, 0xff, 0x21, 0x20, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0xff, 0xff, 0x07},
    {0x13, 0x14, 0x17, 0x16, 0x11, 0x0a, 0x10, 0x0c, 0x08, 0xff, 0xff, 0xff, 0x0d, 0x0f,
     0x0b, 0x07, 0x0e, 0xff, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x09},
};
}

void Bindings::Defaults(int device, bool joystick) {
    for (int row = 0; row < 4; ++row) {
        if (device != row && device != 4)
            continue;
        if (row == 2 && !joystick)
            std::memset(keys + row * Count, 0xff, Count);
        else
            std::memcpy(keys + row * Count, DefaultsByDevice[row], Count);
    }
}

// 00a24f10 and 00a24f60. 0xff0000 is a mask, not a relocated address.
// 00a24fc0. The menu swaps with the first duplicate in the same row.
bool Bindings::Bind(unsigned action, unsigned device, unsigned char key) {
    if (action >= Count || device >= 4)
        return false;
    if (device == 0 && ((key >= 1 && key <= 9) || key == 0x29 || key == 0xb7 ||
                        (key >= 0x3b && key <= 0x3e) || key == 0xc7 || key == 0x2b))
        return false;
    if (device == 3 && (key < 7 || key > 17))
        return false;
    auto* row = keys + device * Count;
    for (unsigned i = 0; i < Count; ++i) {
        if (row[i] == key) {
            row[i] = row[action];
            break;
        }
    }
    row[action] = key;
    return true;
}

unsigned Bindings::Get(unsigned action) const {
    if (action >= Count)
        return 0xffffffu;
    return (unsigned(keys[action]) << 16) | (unsigned(keys[Count + action]) << 8) |
           keys[3 * Count + action];
}
void Bindings::Set(unsigned action, unsigned packed) {
    if (action >= Count)
        return;
    keys[action] = static_cast<unsigned char>(packed >> 16);
    keys[Count + action] = static_cast<unsigned char>(packed >> 8);
    keys[3 * Count + action] = static_cast<unsigned char>(packed);
}

bool Bindings::Load(const char* filename) {
    bool loaded = false;
    for (unsigned i = 0; i < Count; ++i) {
        char text[64];
        const DWORD n = GetPrivateProfileStringA("Controls", Actions[i], "", text, sizeof(text), filename);
        if (!n || n >= sizeof(text) - 1)
            continue;
        char* end;
        auto value = std::strtoul(text, &end, 16);
        if (end != text && !*end && value <= 0xffffffu) {
            Set(i, value);
            loaded = true;
        }
    }
    return loaded;
}

bool Bindings::Save(const char* filename) const {
    for (unsigned i = 0; i < Count; ++i) {
        char text[9];
        sprintf_s(text, "%08X", Get(i));
        if (!WritePrivateProfileStringA("Controls", Actions[i], text, filename))
            return false;
    }
    return true;
}

} // namespace FnvInput

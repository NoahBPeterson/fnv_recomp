// PC 004DAF89 and 007D1B40: changing the option must not update a running renderer.
#include "fnv_native_menu_options.h"
#include "NiD3DTextureMips.h"
#include "INISettingCollection.h"
#include "fnv_setting_globals.h"
#include "fnv_startup_settings.h"
#include <cassert>
#include <cstddef>
#include <cstdio>

#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 layout and active assertions
#endif

static_assert(offsetof(StartMenu, uiFlags) == 0x1a8);
static_assert(offsetof(StartMenu::UserOption, iVal) == 0x14);
static_assert(offsetof(StartMenu::UserOption, iDefaultVal) == 0x18);

StartMenu* DAT_011daac0 = nullptr;
#include "mip_settings_bodies.inl"

static void CheckDDS(unsigned expected)
{
    using namespace NiD3DX;
    ImageInfo info{8, 8, 1, 4, 0, 3, 4};
    unsigned words[32 + 7 * 2]{};
    words[7] = 4;
    words[20] = 4;
    words[21] = 0x31545844; // DXT1
    assert(SelectTextureMips(reinterpret_cast<unsigned char*>(words), sizeof(words), info,
                             static_cast<unsigned>(activeMipSkip), static_cast<unsigned>(activeMipMinimum)));
    assert(words[7] == expected);
}

int main(int argc, char** argv)
{
    using namespace NiD3DX;
    assert(argc == 2 && !activeMipSkip && !activeMipMinimum);
    auto& display = FnvStartup::RendererSettings();
    assert(display.GetPtr("iTexMipMapSkip:Display") == &g_011c779c);
    assert(display.GetPtr("iTexMipMapMinimum:Display") == &g_011c7254);
    display.j_ReadSettingsFromFile_SettingCollection_VSetting_QEAA_NPEBD_Z(argv[1]);
    CaptureDisplaySettings();
    assert(activeMipSkip == 1 && activeMipMinimum == 2);
    StartMenu::UserOption option{};
    option.pfChangeFn = SettingsMenu_TextureSize;
    option.iVal = option.iDefaultVal = 91;
    option.pfChangeFn(&option);
    assert(option.iVal == 1 && !option.iDefaultVal);

    // Only the nonvirtual flag routines access this aligned menu image.
    alignas(StartMenu) unsigned char record[sizeof(StartMenu)]{};
    auto* menu = reinterpret_cast<StartMenu*>(record);
    DAT_011daac0 = menu;
    menu->uiFlags = StartMenu::FLAG_OPTIONS_DIRTY;
    option.iVal = option.iDefaultVal = 92;
    option.pfChangeFn(&option);
    assert(option.iVal == 1 && !option.iDefaultVal && menu->uiFlags == StartMenu::FLAG_OPTIONS_DIRTY);
    menu->SetFlag(StartMenu::FLAG_SAVE_OPTIONS, true);
    option.iDefaultVal = 93;
    const unsigned base = StartMenu::FLAG_SAVE_OPTIONS | StartMenu::FLAG_OPTIONS_DIRTY;
    const int values[] = {3, 1, -1};
    for (int value : values)
    {
        option.iVal = value;
        option.pfChangeFn(&option);
        assert(option.iVal == value && option.iDefaultVal == 93);
        assert(*g_011c779c.Int() == value && *g_011c7254.Int() == 2);
        assert(menu->uiFlags == (base | (value != 1 ? StartMenu::FLAG_RESTART_REQUIRED : 0)));
        assert(activeMipSkip == 1 && activeMipMinimum == 2);
        CheckDDS(3);
    }
    DAT_011daac0 = nullptr;
    CaptureDisplaySettings();
    assert(activeMipSkip == -1 && activeMipMinimum == 2);
    CheckDDS(2);
    *g_011c7254.Int() = 0;
    CaptureDisplaySettings();
    CheckDDS(0);
    std::puts("Win32 mip settings: prefs, active snapshot, menu read/save/restart and DDS counts passed.");
}

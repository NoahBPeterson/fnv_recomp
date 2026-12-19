// Exercise the actual native menu types, without opening a window or reading
// player settings. No engine objects or string values are owned by the test.
#include "fnv_native_menu_options.h"
#include "fnv_native_option_list.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <type_traits>

static unsigned calls;
static void Choose() { ++calls; }
static void Change(StartMenu::UserOption* option)
{
    assert(option->iVal == 2 && option->iDefaultVal == 2);
    ++calls;
}

int main()
{
    using namespace FnvOptions;
    static_assert(std::is_same_v<decltype(StartMenu::rumbleTile), Tile*>);
    static_assert(std::is_same_v<decltype(StartMenu::brightnessOption), SettingOption*>);
    static_assert(std::is_same_v<decltype(StartMenu::selectedSave), BGSSaveLoadFileEntry*>);
    static_assert(sizeof(StartMenu::optionTrait) == 4);
    static_assert(sizeof(StartMenu::m_pTiles) == 23 * sizeof(Tile*));
    const char first[] = "one", second[] = "two", third[] = "three";
#ifdef NEGATIVE_LABEL_COUNT
    AddSetting<0, 3>("Invalid", Change, 8, 0, first, second);
#endif
    for (unsigned pass = 0; pass < 4; ++pass) {
        calls = 0;
        AddChoice("Continue", Choose, 3);
        AddSetting<0, 3>("Toggle", Change, 8, 0x55, first, second, third);
        auto* toggle = Settings().front().get();
        for (int n = 0; n < 32; ++n)
            AddSetting<2, 16>("Slider", nullptr, 16, 0);
        assert(Choices().size() == 1 && Settings().size() == 33);
        assert(Settings()[0].get() == toggle && !toggle->pfChooseFn);
        assert(toggle->iNumSettings == 3 && toggle->iArrowSpacing == 0x55);
        assert(toggle->pValueStrings[0] == first && toggle->pValueStrings[1] == second);
        assert(toggle->pValueStrings[2] == third && !std::strcmp(toggle->pTemplate, "lb_toggle_template"));
        assert(!Settings()[1]->pValueStrings && !std::strcmp(Settings()[1]->pTemplate, "lb_meter_template"));
        assert(Choices()[0]->IsForModes(1) && Choices()[0]->IsForModes(2) && !Choices()[0]->IsForModes(4));
        assert(toggle->IsForModes(8) && !toggle->IsForModes(16));
        Choices()[0]->pfChooseFn();
        unsigned updates = 0;
        auto display = [&](SettingOption* option) { assert(option == toggle && option->iVal == 2); ++updates; };
        auto mark = [&] { assert(calls == 2); ++updates; };
        RestoreDefault<SettingOption>(Choices()[0].get(), display, mark);
        toggle->iDefaultVal = 2;
        RestoreDefault<SettingOption>(static_cast<Choice*>(toggle), display, mark);
        RestoreDefault<SettingOption>(static_cast<Choice*>(toggle), display, mark);
        assert(updates == 2 && calls == 2);
        Choices().clear();
        Settings().clear();
    }
    std::puts("native options: choices, modes, labels, callbacks, slider, four rebuilds: OK");
}

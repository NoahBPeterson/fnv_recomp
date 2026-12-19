#pragma once

#include "StartMenu.h"
#include <memory>
#include <vector>

inline StartMenu::Option::~Option() = default;
// 007d64d0: the strings themselves belong to their game settings.
inline StartMenu::UserOption::~UserOption() { delete[] pValueStrings; }
inline bool StartMenu::Option::IsForModes(unsigned modes) { return (iModes & modes) != 0; }

namespace FnvOptions {
using Choice = StartMenu::Option;
using SettingOption = StartMenu::UserOption;

// 011dab88 and 011dab50. Only the user options own a table of labels.
// Local statics also avoid the ordering of unrelated game initializers.
inline auto& Choices()
{
    static std::vector<std::unique_ptr<Choice>> values;
    return values;
}

inline auto& Settings()
{
    static std::vector<std::unique_ptr<SettingOption>> values;
    return values;
}

inline void AddChoice(const char* text, void (__cdecl* choose)(), unsigned modes)
{
    auto entry = std::make_unique<Choice>();
    entry->pDisplayText = text;
    entry->pfChooseFn = choose;
    entry->iModes = modes;
    Choices().push_back(std::move(entry));
}

// 007d6350. Labels are borrowed and must be passed as native pointers, not
// recovered by walking four-byte slots after the last named argument.
template<unsigned Type, unsigned Count, class... Text>
void AddSetting(const char* title, void (__cdecl* change)(SettingOption*),
                unsigned modes, unsigned spacing, Text... labels)
{
    static_assert(Type <= 2 && Count > 0);
    static_assert(Type == 2 ? sizeof...(Text) == 0 : sizeof...(Text) == Count,
                  "StartMenu option label count mismatch");
    auto entry = std::make_unique<SettingOption>();
    entry->pDisplayText = title;
    entry->pfChooseFn = nullptr;
    entry->iModes = modes;
    entry->iVal = entry->iDefaultVal = 0;
    entry->eType = Type;
    entry->iNumSettings = Count;
    entry->iArrowSpacing = spacing;
    entry->pfChangeFn = change;
    if constexpr (Type == 2) {
        entry->pTemplate = "lb_meter_template";
        entry->pValueStrings = nullptr;
    } else {
        entry->pTemplate = "lb_toggle_template";
        entry->pValueStrings = new const char*[Count]{labels...};
    }
    Settings().push_back(std::move(entry));
}
}

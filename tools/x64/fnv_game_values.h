#pragma once

#include "SettingT.h"

namespace FnvGame {
// The zeroes in these tokens are part of the original address, not
// octal literals. Only the indexed table needs a numeric slot ID.
#define FNV_GAME_STRING FNV_GAME_INT
#define FNV_GAME_INT(address, key, initial) extern SettingT<GameSettingCollection> Value_##address;
#define FNV_GAME_EXISTING(address, key, initial)
#define FNV_GAME_INDEXED(address, key, initial)
#include "fnv_game_values.inl"
#undef FNV_GAME_STRING
#undef FNV_GAME_INT
#undef FNV_GAME_EXISTING
#undef FNV_GAME_INDEXED

// Original slots are four bytes apart. Preserve sparse keycodes while
// storing native pointers on both Windows targets.
constexpr unsigned LabelFirst = 0x011d5128;
constexpr unsigned LabelEnd = 0x011d5740;
extern Setting* Labels[(LabelEnd - LabelFirst) / 4];
int MatchAction(const char* text);

template<unsigned Address>
constexpr Setting** LabelTable()
{
    static_assert(Address >= LabelFirst && Address < LabelEnd && Address % 4 == 0);
    return Labels + (Address - LabelFirst) / 4;
}
}

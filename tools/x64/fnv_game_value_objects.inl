#include "fnv_game_values.h"
#include "fnv_game_settings.h"
#include <cstring>

// Some matching callers reference the default string data directly.
// Keep it independent of the live, replaceable setting value.
#define FNV_GAME_INT(address, key, initial) extern const char g_##address##_arg0[] = key;
#define FNV_GAME_STRING(address, key, initial) \
    FNV_GAME_INT(address, key, initial) \
    extern const char g_##address##_arg1[] = initial;
#define FNV_GAME_EXISTING FNV_GAME_STRING
#define FNV_GAME_INDEXED(address, key, initial)
#include "fnv_game_values.inl"
#undef FNV_GAME_INT
#undef FNV_GAME_STRING
#undef FNV_GAME_EXISTING
#undef FNV_GAME_INDEXED

namespace FnvGame {
Setting* Labels[(LabelEnd - LabelFirst) / 4]{};

namespace {
class IndexedLabel : public SettingT<GameSettingCollection> {
public:
    IndexedLabel(Setting*& slot, const char* key, const char* value)
        : SettingT(key, value) { slot = this; }
};
}
#define FNV_GAME_INT(address, key, initial) \
    SettingT<GameSettingCollection> Value_##address(g_##address##_arg0, initial);
#define FNV_GAME_STRING(address, key, initial) \
    FNV_GAME_INT(address, key, g_##address##_arg1)
#define FNV_GAME_EXISTING(address, key, initial)
#define FNV_GAME_INDEXED(address, key, initial) \
    static IndexedLabel Label_##address(*LabelTable<0x##address>(), key, initial);
#include "fnv_game_values.inl"
#undef FNV_GAME_INT
#undef FNV_GAME_STRING
#undef FNV_GAME_EXISTING
#undef FNV_GAME_INDEXED
}

// 00707330 first compares identity, then the localized display label.
int FnvGame::MatchAction(const char* text)
{
    constexpr int count = 28;
    if (!text)
        return count;
    auto** actions = LabelTable<0x011d51d0>();
    auto* value = GameSettingCollection::Instance()->SettingCollectionMap_Setting_GetPtr(text);
    if (value)
        for (int i = 0; i < count; ++i)
            if (actions[i] == value)
                return i;
    for (int i = 0; i < count; ++i) {
        const char* label = actions[i] ? actions[i]->String() : nullptr;
        if (label && !std::strcmp(label, text))
            return i;
    }
    return count;
}

// Compiled in the original 00f36a40.. setting initializer unit. Keep
// the public literal constants too: other functions use them directly.
#include "fnv_game_settings.h"
#include "fnv_setting_globals.h"
#include "fnv_game_value_objects.inl"

#define FNV_GAME_FLOAT(id, address, key, initial) \
    extern const float runtimeFloatSettingDefault##id = initial; \
    extern const char runtimeFloatSettingKey##id[] = key;
#define FNV_SHARED_FLOAT FNV_GAME_FLOAT
#include "fnv_game_floats.inl"
#undef FNV_SHARED_FLOAT
#undef FNV_GAME_FLOAT

namespace FnvGame {
#define FNV_GAME_FLOAT(id, address, key, initial) \
    SettingT<GameSettingCollection> Float##id(runtimeFloatSettingKey##id, runtimeFloatSettingDefault##id);
#define FNV_SHARED_FLOAT(id, address, key, initial) Setting& Float##id = ::g_##address;
#include "fnv_game_floats.inl"
#undef FNV_SHARED_FLOAT
#undef FNV_GAME_FLOAT
}

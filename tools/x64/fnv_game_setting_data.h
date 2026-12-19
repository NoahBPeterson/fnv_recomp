#pragma once
#include "fnv_game_settings.h"
#include <cstring>
#include <vector>

namespace FnvGame {
// 004f8860: only i, f and s/S settings carry GMST DATA in this reader.
// Read into temporaries so a truncated record can't alter the live setting.
template<class File>
bool ReadValue(File& file, Setting& setting)
{
    if (!file.NextChunk() || file.GetChunkID() != 0x41544144u)
        return false;
    const unsigned size = file.GetChunkSize();
    switch (setting.Setting_DataType()) {
    case 3: {
        int value;
        if (size != sizeof(value) || !file.GetChunkData(&value))
            return false;
        setting.uValue.i = value;
        return true;
    }
    case 5: {
        float value;
        if (size != sizeof(value) || !file.GetChunkData(&value))
            return false;
        setting.uValue.f = value;
        return true;
    }
    case 6: {
        if (!size || size > 0x1000000)
            return false;
        std::vector<char> value(size);
        if (!file.GetChunkData(value.data(), 0) || value.back() != 0)
            return false;
        const auto* old = setting.pKey;
        setting.SetStringAndPromoteKeyOwnership(value.data());
        return setting.pKey != old;
    }
    default:
        return false;
    }
}

template<class File, class Apply>
bool ReadRecord(File& file, Apply apply)
{
    if (file.GetChunkID() != 0x44494445u)
        return false;
    const unsigned size = file.GetChunkSize();
    if (size < 2 || size > 0x10000)
        return false;
    std::vector<char> key(size);
    if (!file.GetChunkData(key.data(), 0) || key.back() != 0 ||
        std::memchr(key.data(), 0, size - 1))
        return false;
    return apply(file, key.data());
}

template<class File>
bool ReadRecord(File& file)
{
    return ReadRecord(file, [](File& current, const char* key) {
        return GameSettingCollection::Instance()->ReadSetting(&current, key);
    });
}
}

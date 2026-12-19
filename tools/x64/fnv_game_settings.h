#pragma once

#include "SettingT.h"

// This is the game-setting registry, not any of the INI collections.
// The matching declarations for the class contain an incomplete 32-bit
// map and ten guessed virtual signatures. All native clients call the
// typed operations below directly.
class TESFile;
class SettingT_GameSettingCollection_;

class GameSettingCollection
{
public:
    static GameSettingCollection* Instance();
    bool Add(Setting*);
    void Remove(Setting*) noexcept;
    Setting* SettingCollectionMap_Setting_GetPtr(const char*);
    bool GetSetting(const char*, Setting**);
    bool ReadSetting(TESFile*, const char*);
    bool ReadSetting(Setting&);
    bool Open(bool);
    bool Close();
    // Unported x86 callers of the folded +0x108 accessor aren't settings.
    TESFile* GameSettingCollection_File();
    SETTING_VALUE* Bool();
    SETTING_VALUE* Int();
    float* Float();
    static SettingT_GameSettingCollection_ iLockLevelMaxVeryEasy;
    static SettingT_GameSettingCollection_ iLockLevelMaxEasy;
    static SettingT_GameSettingCollection_ iLockLevelMaxAverage;
    static SettingT_GameSettingCollection_ iLockLevelMaxHard;
    static SettingT_GameSettingCollection_ iLockLevelMaxVeryHard;
    static SettingT_GameSettingCollection_ iLockLevelMaxImpossible;

protected:
    TESFile* pFile = nullptr;
};

namespace FnvGame {
#define FNV_GAME_FLOAT(id, address, key, initial) extern SettingT<GameSettingCollection> Float##id;
#define FNV_SHARED_FLOAT(id, address, key, initial) extern Setting& Float##id;
#include "fnv_game_floats.inl"
#undef FNV_SHARED_FLOAT
#undef FNV_GAME_FLOAT
}

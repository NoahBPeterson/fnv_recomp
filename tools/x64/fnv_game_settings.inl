// Shared, process-lifetime GameSettingCollection. Each entry owns its key:
// Setting may replace both pKey and the string when a plugin overrides it.
#include "fnv_game_settings.h"
#include <map>
#include <string>

namespace {
struct SettingOrder {
    using is_transparent = void;
    static const char* key(const std::string& s) { return s.c_str(); }
    static const char* key(const char* s) { return s; }
    template<class A, class B> bool operator()(const A& a, const B& b) const {
        return _stricmp(key(a), key(b)) < 0;
    }
};

auto& GameSettingMap()
{
    static std::map<std::string, Setting*, SettingOrder> settings;
    return settings;
}
}

GameSettingCollection* GameSettingCollection::Instance()
{
    static GameSettingCollection collection;
    return &collection;
}

bool GameSettingCollection::Add(Setting* setting)
{
    if (!setting || !setting->pKey || !*setting->pKey)
        return false;
    // 00404de0 leaves a previously registered key in place.
    return GameSettingMap().emplace(setting->pKey, setting).second;
}

void GameSettingCollection::Remove(Setting* setting) noexcept
{
    if (setting && setting->pKey) {
        auto& settings = GameSettingMap();
        auto found = settings.find(setting->pKey);
        if (found != settings.end() && found->second == setting)
            settings.erase(found);
    }
}

Setting* GameSettingCollection::SettingCollectionMap_Setting_GetPtr(const char* name)
{
    if (!name || !*name)
        return nullptr;
    auto& settings = GameSettingMap();
    auto found = settings.find(name);
    return found == settings.end() ? nullptr : found->second;
}

bool GameSettingCollection::GetSetting(const char* key, Setting** result)
{
    if (!result)
        return false;
    *result = SettingCollectionMap_Setting_GetPtr(key);
    return *result != nullptr;
}

GameSettingCollection* SettingT<GameSettingCollection>::GetCollection()
{
    return GameSettingCollection::Instance();
}

SettingT<GameSettingCollection>::SettingT(const char* key, float value) : Setting(key, value)
{
    GetCollection()->Add(this);
}
SettingT<GameSettingCollection>::SettingT(const char* key, int value) : Setting(key, value)
{
    GetCollection()->Add(this);
}
SettingT<GameSettingCollection>::SettingT(const char* key, const char* value) : Setting(key, value)
{
    GetCollection()->Add(this);
}
SettingT<GameSettingCollection>::SettingT(const char* key, char* value)
    : SettingT(key, static_cast<const char*>(value)) {}
SettingT<GameSettingCollection>::~SettingT() { GetCollection()->Remove(this); }
float SettingT<GameSettingCollection>::GetFloatValue() { return *Float(); }

unsigned Setting::Setting_DataType()
{
    // 004f8940 delegates to 00c33090.
    if (pKey)
        switch (*pKey) {
        case 'b': return 0;
        case 'c': return 1;
        case 'h': return 2;
        case 'i': return 3;
        case 'u': return 4;
        case 'f': return 5;
        case 'S':
        case 's': return 6;
        case 'r': return 7;
        case 'a': return 8;
        }
    return 9;
}

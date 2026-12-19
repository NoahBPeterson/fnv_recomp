#pragma once

#include "BSSimpleList.h"
#include "BSSoundHandle.h"
#include <stddef.h>

struct TESWeather;

// 0x00639bf0: handle, weather, type, form ID and a packed flag/timer.
// Neither the form ID nor the timer is an address.
#pragma pack(push, 8)
class SkySound
{
public:
    BSSoundHandle hSound;
    TESWeather* m_pWeatherObject;
    unsigned eType;
    unsigned iSoundFormID;
    unsigned uiData;

    SkySound(const BSSoundHandle& handle, TESWeather* weather, unsigned type, unsigned id)
        : hSound(handle), m_pWeatherObject(weather), eType(type), iSoundFormID(id), uiData(0) {}

    bool SkySound_IsFlaggedToBeKilled() const { return (uiData & 0x80000000u) != 0; }
    void SkySound_FlagToKill() { uiData |= 0x80000000u; }
    unsigned SkySound_GetNextCheck() const { return uiData & 0x7fffffffu; }
    void SkySound_SetNextCheck(unsigned tick)
    {
        uiData = (uiData & 0x80000000u) | (tick & 0x7fffffffu);
    }
    bool SkySound_HandleCheckTime(unsigned);
    void SkySound_Play(float);
};
#pragma pack(pop)

static_assert(sizeof(BSSoundHandle) == 12, "sound handle layout");
static_assert(sizeof(SkySound) == (sizeof(void*) == 4 ? 28 : 40), "weather sound layout");
static_assert(offsetof(SkySound, m_pWeatherObject) == (sizeof(void*) == 4 ? 12 : 16), "weather pointer");
static_assert(offsetof(SkySound, uiData) == (sizeof(void*) == 4 ? 24 : 32), "flags and timer");

namespace FnvSky {
using Sounds = BSSimpleList<SkySound*>;
extern unsigned char thunderCount;  // 0x011ccb74
extern bool pendingRemoval;        // 0x011ccd04

template<class Random>
bool ThunderDue(unsigned interval, unsigned count, Random random)
{
    const unsigned divisor = interval * count;
    return divisor != 0 && random() % divisor == 0;
}
}

// The first node is also the list head. List operations own links, not sounds.
template<> inline BSSimpleList<SkySound*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> inline BSSimpleList<SkySound*>::~BSSimpleList();
template<> inline void FnvSky::Sounds::RemoveAll()
{
    m_item = nullptr;
    while (m_pkNext) {
        auto* node = m_pkNext;
        m_pkNext = node->m_pkNext;
        node->m_pkNext = nullptr;
        delete node;
    }
}
template<> inline BSSimpleList<SkySound*>::~BSSimpleList() { RemoveAll(); }
template<> inline void FnvSky::Sounds::AddHead(SkySound* const& item)
{
    if (m_item) {
        auto* next = new FnvSky::Sounds;
        next->m_item = m_item;
        next->m_pkNext = m_pkNext;
        m_pkNext = next;
    }
    m_item = item;
}
template<> inline void FnvSky::Sounds::AddHead(SkySound*& item)
{
    AddHead(static_cast<SkySound* const&>(item));
}
template<> inline void FnvSky::Sounds::RemoveHead()
{
    auto* next = m_pkNext;
    m_item = next ? next->m_item : nullptr;
    if (next) {
        m_pkNext = next->m_pkNext;
        next->m_pkNext = nullptr;
        delete next;
    }
}

#pragma once
#include "BSSimpleList.h"
#include "TESWeather__WeatherSoundList.h"
#include <stdlib.h>

// TESWeather reads one complete SNAM record into this type on both targets.
class TESWeather__WeatherSound
{
public:
    unsigned int formID;
    unsigned int type;
    TESWeather__WeatherSound() : formID(0), type(0) {}
    void TwoValues_Endian()
    {
        formID = _byteswap_ulong(formID);
        type = _byteswap_ulong(type);
    }
};
static_assert(sizeof(TESWeather__WeatherSound) == 8, "weather sound record");

namespace FnvSky {
using Records = BSSimpleList<TESWeather__WeatherSound*>;

// Read into a value first: a partial or oversized chunk must not create an
// entry, and remapping occurs only once the record is in native byte order.
template<class File, class Remap>
bool ReadSound(TESWeather__WeatherSoundList& list, File& file, Remap remap)
{
    TESWeather__WeatherSound value;
    if (file.GetChunkSize() != sizeof(value) || !file.GetChunkData(&value, sizeof(value)))
        return false;
    if (file.IsEndianConversionRequired())
        value.TwoValues_Endian();
    remap(value.formID, &file);
    auto* entry = new TESWeather__WeatherSound(value);
    list.AddTail(entry);
    return true;
}
}

template<> inline BSSimpleList<TESWeather__WeatherSound*>::BSSimpleList()
    : m_item(nullptr), m_pkNext(nullptr) {}
template<> inline BSSimpleList<TESWeather__WeatherSound*>::~BSSimpleList();
template<> inline void FnvSky::Records::RemoveAll()
{
    m_item = nullptr;
    while (m_pkNext) {
        auto* link = m_pkNext;
        m_pkNext = link->m_pkNext;
        link->m_pkNext = nullptr;
        delete link;
    }
}
template<> inline BSSimpleList<TESWeather__WeatherSound*>::~BSSimpleList() { RemoveAll(); }
template<> inline TESWeather__WeatherSound*& FnvSky::Records::GetItem() { return m_item; }
template<> inline FnvSky::Records* FnvSky::Records::GetNext() { return m_pkNext; }
template<> inline void FnvSky::Records::AddTail(TESWeather__WeatherSound*& item)
{
    auto* tail = this;
    while (tail->m_pkNext)
        tail = tail->m_pkNext;
    if (tail->m_item)
        tail = tail->m_pkNext = new FnvSky::Records;
    tail->m_item = item;
}
inline TESWeather__WeatherSoundList::TESWeather__WeatherSoundList() = default;
inline void TESWeather__WeatherSoundList::ClearWeatherSounds()
{
    for (FnvSky::Records* link = this; link; link = link->m_pkNext)
        delete link->m_item;
    RemoveAll();
}

namespace FnvSky {
inline void CopySounds(TESWeather__WeatherSoundList& dest, const TESWeather__WeatherSoundList& src)
{
    if (&dest == &src)
        return;
    dest.ClearWeatherSounds();
    for (const Records* link = &src; link && link->m_item; link = link->m_pkNext) {
        auto* copy = new TESWeather__WeatherSound(*link->m_item);
        dest.AddTail(copy);
    }
}
}

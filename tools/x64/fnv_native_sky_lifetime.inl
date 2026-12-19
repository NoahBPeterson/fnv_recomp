// Included once in the native Sky unit. The matching source had separate
// classes for allocation, 0x0063a0b0 and the 0x0086be30 singleton owner.
#include "fnv_startup_world.h"
#include "fnv_native_sky_sound.h"
#include "Sky.h"
#include "Clouds.h"
#include "Precipitation.h"

Sky* Sky::pInstance = nullptr;
unsigned char FnvSky::thunderCount = 0;
bool FnvSky::pendingRemoval = false;

// The matching recipe also uses some of these tiny accessors for unrelated
// classes with the same x86 field offset. Keep the native receiver typed.
TESWeather* Sky::GetAudioBackendData() { return pCurrentWeather; } // 0x0044edb0
float Sky::GetFieldEC() { return fCurrentGameHour; }               // 0x00966a20
float Sky::GetFieldCC() { return fWindSpeed; }                     // 0x004536e0
int Sky::Sky_GetMode() { return static_cast<int>(eMode); }        // 0x00476c90
float Sky::Sky_GetCurrentWeatherPct() { return fCurrentWeatherPct; } // 0x006447d0
float Sky::Sky_GetFlash() { return fFlash; }                      // 0x00644950
int Clouds::GetOffset58() { return usNumLayers; }                 // 0x00634830

void FnvStartup::DestroyWorldSky(Sky*& worldSky)
{
    if (!worldSky || worldSky != Sky::pInstance)
        return;
    Sky* owned = worldSky;
    worldSky = nullptr;
    Sky::pInstance = nullptr;
    delete owned;
    FnvSky::thunderCount = 0;
    FnvSky::pendingRemoval = false;
}

Sky::~Sky()
{
    delete pAtmosphere;
    delete pStars;
    delete pClouds;
    delete pSun;
    delete pMasser;
    delete pSecunda;
    delete pPrecip;

    spMoonsRoot = static_cast<NiAVObject*>(nullptr);
    auto* root = spRoot.m_pObject;
    if (root && root->m_pkParent)
        root->m_pkParent->RemoveObject(root);
    spRoot = static_cast<NiAVObject*>(nullptr);

    for (auto* node = pSkySoundList; node; node = node->m_pkNext)
        delete node->m_item;
    delete pSkySoundList;
}

bool Sky::FindSkySound(unsigned formID, TESWeather* weather) const
{
    for (auto* node = pSkySoundList; node && node->m_item; node = node->m_pkNext) {
        const auto* sound = node->m_item;
        if (sound->iSoundFormID == formID && sound->m_pWeatherObject == weather)
            return true;
    }
    return false;
}

void Sky::StopPlayingAllWeatherSounds()
{
    for (auto* node = pSkySoundList; node && node->m_item; node = node->m_pkNext)
        node->m_item->hSound.Stop();
}

void Sky::ClearWeatherSounds()
{
    while (pSkySoundList && pSkySoundList->m_item) {
        auto* sound = pSkySoundList->m_item;
        if (sound->hSound.IsPlaying())
            sound->hSound.Stop();
        sound->hSound.Release();
        delete sound;
        pSkySoundList->RemoveHead();
    }
    FnvSky::thunderCount = 0;
    FnvSky::pendingRemoval = false;
}

// 0x0063d5e0 rebuilds the list with AddHead: survivors change order and
// retain their handles. Only flagged entries release a sound here.
void Sky::PruneWeatherSounds()
{
    if (!FnvSky::pendingRemoval)
        return;
    auto* saved = new FnvSky::Sounds;
    for (auto* node = pSkySoundList; node && node->m_item; node = node->m_pkNext) {
        auto* const sound = node->m_item;
        if (sound->SkySound_IsFlaggedToBeKilled()) {
            if (sound->eType == 3 && FnvSky::thunderCount)
                --FnvSky::thunderCount;
            sound->hSound.Release();
            delete sound;
        } else {
            saved->AddHead(sound);
        }
    }
    delete pSkySoundList;
    pSkySoundList = saved;
    FnvSky::pendingRemoval = false;
}

#pragma once

#include "../../include/BSAudioManager.h"
#include <cstddef>

// Common prefix read at 00adc7d0, 00adc8b0, 00adc9a0, 00adc830 and 00adc910.
struct AudioSoundInfo
{
    unsigned int soundID;
    unsigned int unknown04;
    float volume;
    int soundType;
    int duration;
    bool playing;
};

static_assert(offsetof(AudioSoundInfo, volume) == 8 && offsetof(AudioSoundInfo, soundType) == 12 &&
              offsetof(AudioSoundInfo, duration) == 16 && offsetof(AudioSoundInfo, playing) == 20,
              "PC audio state fields");

static_assert(sizeof(void*) != 4 || (sizeof(BSUIntPointerMap) == 16 &&
    sizeof(BSUIntPointerMap::Entry) == 12 && offsetof(BSAudioManager, SoundStateMap) == 0x64 &&
    offsetof(BSAudioManager, StateUpdateMap) == 0x74 && offsetof(BSAudioManager, StateCritSection) == 0xc4 &&
    offsetof(BSAudioManager, pUpdateThread) == 0x13c),
    "Win32 sound map layout");

static_assert(sizeof(void*) != 4 || (sizeof(AudioPauseEntry) == 8 &&
    offsetof(BSAudioManager, FreeMessages) == 0x24 && offsetof(BSAudioManager, FreeQueueMessages) == 0x34 &&
    offsetof(BSAudioManager, GarbageMessages) == 0x44 && offsetof(BSAudioManager, iWeatherFlags) == 0xa4 &&
    offsetof(BSAudioManager, fMasterVolume) == 0x140 && offsetof(BSAudioManager, fRadioVolume) == 0x154 &&
    offsetof(BSAudioManager, fMasterSecondaryVolume) == 0x158 &&
    offsetof(BSAudioManager, fRadioSecondaryVolume) == 0x16c &&
    offsetof(BSAudioManager, pPauseEntries) == 0x178 && offsetof(BSAudioManager, iPauseListSize) == 0x17c),
    "Win32 audio startup layout");

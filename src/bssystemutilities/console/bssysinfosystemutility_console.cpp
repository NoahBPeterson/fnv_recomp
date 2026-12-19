
// bssystemutilities/console/bssysinfosystemutility_console.cpp: BSSysInfoSystemUtility (1 function)
#include "../../../include/BSSysInfoSystemUtility.h"
#include "fnv_setting_globals.h"
#include <cstring>

// 0x011a7ed0 starts unset. These PC string-table indices are not the
// LANGUAGE enum (English is zero here). Unknown names must be retried.
unsigned int gCachedLanguage = 0xffffffffu;

// @fnv 0x00a22cb0
// Keep the existing symbol for callers outside the utility module.
unsigned int BSSysInfoSystemUtility::GetRandomGenerator()
{
    if (gCachedLanguage != 0xffffffffu)
        return gCachedLanguage;

    const char* name = g_011c3cb4.String();
    if (!name)
        return gCachedLanguage;
    if (!_strnicmp(name, "ENGLISH", 7))
        gCachedLanguage = 0;
    else if (!_strnicmp(name, "FRENCH", 6))
        gCachedLanguage = 2;
    else if (!_strnicmp(name, "ITALIAN", 7))
        gCachedLanguage = 4;
    else if (!_strnicmp(name, "GERMAN", 6))
        gCachedLanguage = 1;
    else if (!_strnicmp(name, "SPANISH", 7))
        gCachedLanguage = 3;
    return gCachedLanguage;
}

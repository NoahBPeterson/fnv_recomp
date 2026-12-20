#pragma once
#include "NiImagePath.h"
#include "NiFixedString.h"
#include "NiFilename.h"
#include "NiPath.h"
#include <string.h>

// PC A57500 and A76960 intern the replacement before releasing the old
// reference. This must also balance when the two strings intern identically.
static void ReplaceImageName(NiFixedString& dest, const char* value)
{
    auto next = NiGlobalStringTable::AddString(value);
    NiGlobalStringTable::DecRefCount(dest.m_kHandle);
    dest.m_kHandle = next;
}

// @fnv 0x00a57500
void __cdecl NiStandardizeFilePath(NiFixedString* name)
{
    char path[260];
    strcpy_s(path, sizeof(path), name->m_kHandle);
    NiPath_Standardize(path);
    ReplaceImageName(*name, path);
}

// @fnv 0x00a76960
void NiImagePath::ConvertFilenameToPlatformSpecific(const NiFixedString& name, NiFixedString& platformName)
{
    if (platformDirectory && name.m_kHandle)
    {
        NiFilename parts(name.m_kHandle);
        parts.SetPlatformSubDir(platformDirectory);
        char path[260]{};
        if (parts.GetFullPath(path, sizeof(path)))
            ReplaceImageName(platformName, path);
        return;
    }

    auto next = name.m_kHandle;
    if (platformName.m_kHandle == next)
        return;
    NiGlobalStringTable::IncRefCount(next);
    NiGlobalStringTable::DecRefCount(platformName.m_kHandle);
    platformName.m_kHandle = next;
}

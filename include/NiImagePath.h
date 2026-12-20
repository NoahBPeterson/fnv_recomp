#pragma once

class NiFixedString;
void __cdecl NiStandardizeFilePath(NiFixedString* name);

namespace NiImagePath
{
    extern char* platformDirectory;
    void ConvertFilenameToPlatformSpecific(const NiFixedString& name, NiFixedString& platformName);
    // Returns an AA1070 buffer owned by the caller (PC A768B0).
    char* CreatePlatformPath(const char* path);
}

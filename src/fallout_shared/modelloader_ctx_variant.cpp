
// PC 0043C150: the worker owns a texture, not a scene node.
#include "../../include/AutoMemContext.h"
#include "../../include/BSFile.h"
#include "../../include/BSFileEntry.h"
#include "../../include/BSShaderTextureDefaults.h"
#include "../../include/BSTexturePalette.h"
#include "../../include/NiSourceCubeMap.h"
#include "../../include/QueuedTexture.h"
#include <cstring>

NiRenderer* NiXenonRenderer_GetRenderer();
void FNV_Warning(const char*, ...);

// @fnv 0x0043c150
void QueuedTexture::Run()
{
    AutoMemContext memContext(static_cast<int>(eContext), true,
                              "D:\\_Fallout3\\Platforms\\Common\\Code\\Fallout Shared\\ModelLoader.cpp", 695);

    if (auto* entry = GetFileEntry())
        FindTextureByEntry(entry, spTexture);
    else if (const char* path = GetFileName())
        FindTextureByPath(path, &spTexture.m_pObject);

    if (spTexture.m_pObject)
    {
        flags |= Cached;
        if (spTexture->NiTexture_GetTextureQualityLevel() == 3 && !GetLoadDegraded())
            spTexture->Unk_23();
        return;
    }

    if (NiFile* file = GetFile(1, 2))
    {
        const char* path = file->FileName();
        const unsigned int prior = NiTexture_GetLoadMethod();
        if (GetLoadDegraded())
            NiTexture_SetLoadMethod(1);
        if (std::strstr(path, "_e.dd"))
            spTexture = NiSourceCubeMap_Create(NiFixedString(path), file, NiXenonRenderer_GetRenderer(), DAT_011a9598);
        else
            spTexture = NiSourceTexture::Create(file, path, DAT_011a9598, true);
        NiTexture_SetLoadMethod(prior);
    }
    else if (auto* entry = GetFileEntry())
    {
        FNV_Warning("MODELS: Could not get file for texture with file entry offset %i and size %i.",
                    entry->Offset(), entry->Size());
    }
    else if (const char* path = GetFileName())
        FNV_Warning("MODELS: Could not get file for texture %s.", path);
}

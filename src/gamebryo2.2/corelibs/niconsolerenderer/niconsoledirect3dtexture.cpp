
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiTexture.h"
#include "../../../../include/NiPersistentSrcTextureRendererData.h"
#include "../../../../include/NiColorA.h"

#include "../../../../include/NiNoInterpKeys.h"

// @fnv 0x00a299c0
bool __cdecl NiNoInterp::EqualColor(const void* left, const void* right)
{
    return EqualPrefix<5>(left, right);
}

void __fastcall NiTexture_RemoveTextureFromList(void*);
void __fastcall DestroyFogProperty(void*);
void __cdecl _delete(void*, unsigned int);
extern int DAT_0109b944;
// @fnv 0x00a60120
void* NiTexture::Destroy(unsigned int flags)
{
    *(void**)this = (void*)&DAT_0109b944;
    delete m_pkRendererData;
    NiTexture_RemoveTextureFromList(this);
    DestroyFogProperty(this);
    if (flags & 1)
        _delete(this, 0x30);
    return this;
}

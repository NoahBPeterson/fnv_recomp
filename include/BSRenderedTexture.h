#pragma once

#include <windows.h>
#include "NiObject.h"
#include "NiPointer.h"

class NiRenderTargetGroup;
class NiRenderedTexture;
class NiRenderer;
class NiDepthStencilBuffer;

// PC BSRenderedTexture owns six face groups and four texture slots.
class BSRenderedTexture : public NiObject
{
  public:
    NiPointer<NiRenderTargetGroup> spGroup[6];
    NiPointer<NiRenderTargetGroup> spPreRestoreGroup, spRestoreGroup, spPostRestoreGroup;
    int iAliasedType = -1;
    NiPointer<NiRenderedTexture> spTexture[4];

    BSRenderedTexture(NiRenderer&, NiRenderedTexture*, bool cube, bool needsDepth, NiDepthStencilBuffer*);
    ~BSRenderedTexture() override;
    NiRenderTargetGroup* GetGroup() const;
    NiRenderedTexture* GetTexture(unsigned slot) const { return slot < 4 ? spTexture[slot].m_pObject : nullptr; }
    unsigned GetWidth(unsigned) const;
    unsigned GetHeight(unsigned) const;
    static void __cdecl EndAllAndResetRendererState();
    void ClearRenderedTextures();
    static void EndAll();
    void* BSRenderedTexture_GetTexture();
    void __thiscall TESMain_DrawWorld_StopRenderTarget(int, int);
};

#if defined(_M_IX86)
static_assert(sizeof(BSRenderedTexture) == 0x40);
static_assert(offsetof(BSRenderedTexture, spGroup) == 0x08);
static_assert(offsetof(BSRenderedTexture, spTexture) == 0x30);
#endif

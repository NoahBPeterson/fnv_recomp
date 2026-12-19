#pragma once

class FOVATSEffectManager;
class BSRenderedTexture;
class NiRenderedTexture;
class BSTextureManager;
class BGSDecalManager;
class InterfaceManager;
class RenderQuery;

BSTextureManager* BSShaderManager_GetTextureManager();

namespace FnvStartup {
// The three PC globals at 0x011ded3c, 0x011dec64 and 0x011deb38 own
// different render targets, in this order during WinMain shutdown.
enum class MainTarget { MenuBackground, RenderedMenu, Vats };
BSRenderedTexture* GetMainTarget(MainTarget);
NiRenderedTexture* GetMenuBGTexture();
void SetMainTarget(MainTarget, BSRenderedTexture*);
void ReturnMainTarget(MainTarget);
void ReturnMainTargets();
BSRenderedTexture* BorrowMainTarget(MainTarget, int kind);
void ClearDecalQueries();
void UpdateDecals();
FOVATSEffectManager* GetVatsEffect();
void ClearVatsQueries();

template<class Query>
void DiscardQuery(Query*& query)
{
    if (query)
    {
        unsigned unused = 0;
        query->GetResult(unused, true);
        delete query;
        query = nullptr;
    }
}

// 0x008026b0: the constructor zeros 16 elements, but this operation
// handles only indices 0..14. Do not repurpose the remaining slot.
template<class Query>
void ClearTargetQueries(bool (&pending)[16], Query* (&first)[16], Query* (&second)[16])
{
    for (unsigned i = 0; i < 15; ++i)
    {
        pending[i] = false;
        DiscardQuery(first[i]);
        DiscardQuery(second[i]);
    }
}
} // namespace FnvStartup

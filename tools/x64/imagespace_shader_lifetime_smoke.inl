#include <cassert>
#include <cstdio>

#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif

void CheckShaderLifetime(NiTexture* texture)
{
    using Param = ImageSpaceShaderParam;
    const auto refs = texture->GetRefCount();
    for (unsigned run = 0; run < 3; ++run)
    {
        auto* param = new Param;
        assert(FnvMemory::Size(param) >= 0x88);
        auto empty = [](const auto& a) {
            assert(!a.m_pBase && !a.m_usSize && !a.m_usMaxSize && !a.m_usESize && a.m_usGrowBy == 1);
        };
        empty(param->m_kTextureTypes);
        empty(param->m_kFilterModes);
        empty(param->m_kShaderTextures);
        empty(param->m_kTextureFilterModes);
        assert(!param->m_eShaderFilterMode && !param->m_eClearFlags);
        const auto& c = param->m_eTextureClampMode;
        assert(!c.r && !c.g && !c.b && !c.a);
        assert(!param->m_pfVertexShaderConstants && !param->m_iVertexShaderConstantCount);
        assert(!param->m_pfPixelShaderConstants && !param->m_iPixelShaderConstantCount);
        assert(!param->m_pPixelShaderConstantMap.m_pObject && !param->m_pVertexShaderConstantMap.m_pObject);
        for (bool flag : param->m_bTextureFlags) assert(!flag);

        auto& map = param->m_kRenderStateMap;
        auto** buckets = map.m_ppkHashTable;
        assert(map.m_uiHashSize == 37 && !map.m_kItemCount.m_uiCount);
        assert(buckets && FnvMemory::Size(buckets) >= 37 * sizeof(*buckets));
        for (unsigned i = 0; i < 37; ++i) assert(!buckets[i]);
        param->SetRenderState(168, 15);
        param->SetRenderState(205, 0);
        param->SetRenderState(168, run);
        auto* head = buckets[168 % 37];
        assert(head && head->m_key == 205 && head->m_val == 0);
        auto* next = head->m_pkNext;
        assert(next && next->m_key == 168 && next->m_val == run && !next->m_pkNext);
        assert(map.m_kItemCount.m_uiCount == 2);

        param->m_kShaderTextures.SetSize(2);
        param->m_kShaderTextures.m_pBase[1] = texture;
        assert(texture->GetRefCount() == refs + 1);
        auto* vertex = param->m_pfVertexShaderConstants = static_cast<float*>(g_memoryManager.Allocate(48));
        auto* pixel = param->m_pfPixelShaderConstants = static_cast<float*>(g_memoryManager.Allocate(16));
        assert(vertex && pixel);
        if (run == 1) {
            param->ClearConstantGroups();
            assert(!param->m_pfVertexShaderConstants && !param->m_pfPixelShaderConstants);
        }
        ImageSpaceEffectParam* base = param;
        delete base;
        assert(!FnvMemory::Size(vertex) && !FnvMemory::Size(pixel));
        assert(!FnvMemory::Size(head) && !FnvMemory::Size(next));
        assert(!FnvMemory::Size(buckets) && !FnvMemory::Size(param));
        assert(texture->GetRefCount() == refs);
    }
    std::puts("Win32 shader parameters: 37 buckets, collisions, replacements and virtual cleanup passed.");
}

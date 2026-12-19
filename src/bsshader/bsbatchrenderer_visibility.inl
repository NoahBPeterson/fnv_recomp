// 0x00b9af60 merges the ordinary alpha pass queue and the sorted geometry
// groups. Only the group nodes go back to the shared pool immediately.
namespace
{
using AlphaPassNode = NiTListItem<BSBatchPass::RenderPass*>;

void CacheAlphaHead(BSBatchRenderer__GeometryGroup& group)
{
    auto& list = group.PassTextureSlotCollection;
    auto* node = static_cast<AlphaPassNode*>(list.pHead);
    if (!node)
        return;
    --group.m_usPassCountLocal;
    if (node == list.pTail)
        list.pTail = nullptr;
    list.pHead = node->m_pkNext;
    if (node->m_pkNext)
        node->m_pkNext->m_pkPrev = nullptr;
    auto* cached = static_cast<AlphaPassNode*>(list.m_pCachedListItems);
    if (cached)
        cached->m_pkPrev = node;
    node->m_pkNext = cached;
    list.m_pCachedListItems = node;
    --list.Allocator.ItemUpdateArray;
}

void DrawAlphaPass(BSBatchPass::RenderPass* pass)
{
    auto* property = static_cast<BSShaderProperty*>(pass->m_pShaderGeometry->m_PropertyState.m_aspProps[3]);
    if (!property || (DAT_011f91b8 == 9 &&
        (property->iShaderPropertyType == 0x15 || property->iShaderPropertyType == 0x11)))
        return;

    const bool biased = (property->ulFlags[0] & 0x0c000000u) != 0;
    if (biased)
    {
        const float bias = DAT_011ad80f ? DAT_01200458 : 0.0f;
        BSRenderState_SetZWriteEnable(0, 1);
        BSRenderState_SetDepthBias(bias, 1);
    }
    BSBatchRenderer_RenderPassImmediately(pass, pass->m_usShaderPassType, true, true, true);
    if (biased)
    {
        --DAT_011ff9d8[1];
        BSRenderState_SetZWriteEnable(1, 0);
        --DAT_011ff9d8[3];
        BSRenderState_SetDepthBias(0.0f, 0);
    }
}
}

// @fnv 0x00b9af60
void BSBatchRenderer::UpdateVisibility(int side, const NiCamera* camera, bool closest, float cutoff)
{
    const auto& r = camera->m_kWorld.m_Rotate.m_pEntry;
    const float x = r[0][0], y = r[1][0], z = r[2][0];
    auto& groups = AlphaGroupList[side];
    auto getGroup = [&] {
        return groups.m_kItemCount.m_uiCount ? groups.m_pkHead->m_element : nullptr;
    };
    float depth = 0.0f;
    auto getPass = [&]() -> BSBatchPass::RenderPass* {
        auto* node = static_cast<AlphaPassNode*>(pAlphaGroupA[side]->PassTextureSlotCollection.pHead);
        if (!node || !node->m_element)
            return nullptr;
        const NiGeometry* geometry = node->m_element->m_pShaderGeometry;
        const NiBound& bound = geometry->GetBoundingVolume();
        depth = x * bound.m_kCenter.x + y * bound.m_kCenter.y + z * bound.m_kCenter.z;
        if (closest)
            depth -= bound.m_fRadius;
        return node->m_element;
    };

    auto* pass = getPass();
    auto* group = getGroup();
    cutoff = static_cast<float>(static_cast<double>(cutoff) - static_cast<double>(0.001f));
    do
    {
        // Equal depth is deliberately won by the ordinary pass.
        while (group && (!pass || group->m_fProjectionDepth > depth) && group->m_fProjectionDepth >= cutoff)
        {
            if (group->m_ucEntryType & 1)
                ClearPassList(&group->PassTextureSlotCollection, 1);
            else if (group->m_pGroupRenderer)
                group->m_pGroupRenderer->RenderBatches(1, 0x2f1, true);

            if (group->m_pGroupRenderer)
                group->m_pGroupRenderer->kActivePassIndexList.RemoveAll();
            group->m_usPassCountLocal = 0;
            delete group;
            auto* item = groups.m_pkHead;
            groups.m_pkHead = item->m_pkNext;
            if (groups.m_pkHead)
                groups.m_pkHead->m_pkPrev = nullptr;
            else
                groups.m_pkTail = nullptr;
            BSAlphaPool::FreeItem(item);
            --groups.m_kItemCount.m_uiCount;
            group = getGroup();
        }
        if (pass && depth >= cutoff)
        {
            DrawAlphaPass(pass);
            CacheAlphaHead(*pAlphaGroupA[side]);
            pass = getPass();
        }
    } while (((pass && depth >= cutoff) || (group && group->m_fProjectionDepth >= cutoff)) && !_isnan(depth));
}
